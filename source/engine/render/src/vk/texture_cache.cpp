// See texture_cache.h.
#include "dream/render/vk/texture_cache.h"

#include <cstring>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "dream/render/tsp.h"

namespace dream::render::vk {

namespace {

// 0.9.28: un ayudante en otro nucleo para el trabajo del cuadro que se puede repartir (revisar la memoria de
// video y decodificar texturas). run() reparte los indices 0..n-1 entre este hilo y el ayudante y vuelve
// cuando estan todos; cada indice escribe solo lo suyo, asi el resultado no depende del reparto. Sin un
// segundo nucleo, o con KOFXI_RENDER_THREADS=1, todo corre en este hilo como antes.
class WorkPool {
public:
    static WorkPool& get() {
        static WorkPool* pool = new WorkPool();  // nunca se destruye: el ayudante vive lo que el proceso
        return *pool;
    }
    bool helper() const noexcept { return helper_; }
    void run(std::size_t n, const std::function<void(std::size_t)>& fn) {
        if (!helper_ || n < 2) {
            for (std::size_t i = 0; i < n; ++i) fn(i);
            return;
        }
        Job job;
        job.n = n;
        job.fn = &fn;
        {
            std::lock_guard<std::mutex> lock(m_);
            job_ = &job;
            done_ = false;
            ++generation_;
        }
        start_.notify_one();
        work(job);
        std::unique_lock<std::mutex> lock(m_);
        finished_.wait(lock, [&] { return done_; });
        job_ = nullptr;
    }

private:
    struct Job {
        std::size_t n = 0;
        std::atomic<std::size_t> next{0};
        const std::function<void(std::size_t)>* fn = nullptr;
    };
    WorkPool() {
        const char* v = std::getenv("KOFXI_RENDER_THREADS");
        if (std::thread::hardware_concurrency() < 2 || (v && std::strcmp(v, "1") == 0)) return;
        try {
            std::thread([this] { loop(); }).detach();
            helper_ = true;
        } catch (...) {
            helper_ = false;
        }
    }
    static void work(Job& job) {
        for (;;) {
            const std::size_t i = job.next.fetch_add(1, std::memory_order_relaxed);
            if (i >= job.n) return;
            (*job.fn)(i);
        }
    }
    void loop() {
        std::uint64_t seen = 0;
        for (;;) {
            Job* job = nullptr;
            {
                std::unique_lock<std::mutex> lock(m_);
                start_.wait(lock, [&] { return generation_ != seen; });
                seen = generation_;
                job = job_;
            }
            if (job) work(*job);
            {
                std::lock_guard<std::mutex> lock(m_);
                done_ = true;
            }
            finished_.notify_one();
        }
    }
    bool helper_ = false;
    std::mutex m_;
    std::condition_variable start_, finished_;
    Job* job_ = nullptr;
    std::uint64_t generation_ = 0;
    bool done_ = true;
};

bool same_texture(const TextureInfo& a, const TextureInfo& b) {
    return a.address == b.address && a.width == b.width && a.height == b.height && a.format == b.format &&
           a.twiddled == b.twiddled && a.vq == b.vq && a.mipmapped == b.mipmapped && a.stride == b.stride &&
           a.palette_base == b.palette_base;
}

struct AccumulateMillis {
    double& total;
    std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now();
    ~AccumulateMillis() {
        total += std::chrono::duration<double, std::milli>(
                     std::chrono::steady_clock::now() - started)
                     .count();
    }
};

// Diagnostic only, off unless DREAM_TEXTURE_STATS is set. Counts decode_texture calls and
// classifies each by whether it reproduced pixels identical to the previous decode of the same
// key (redundant work), plus the invalidation events that force re-decodes. Counters only.
struct TextureStats {
    std::uint64_t decodes = 0, first = 0, redundant = 0, changed = 0;
    std::uint64_t dirty_refresh = 0, new_key = 0, failed = 0;
    std::uint64_t full_invalidations = 0, palette_changes = 0;
    std::uint64_t range_calls = 0, range_dirtied = 0;
    std::uint64_t vram_tracking_calls = 0, vram_changed_ranges = 0, vram_entries_dirtied = 0;
};
TextureStats g_texture_stats;
bool g_texture_stats_on = false;
bool g_texture_stats_init = false;
std::unordered_map<std::uint64_t, std::uint64_t> g_texture_stats_last_hash;

std::uint64_t texture_stats_hash(const std::vector<std::uint32_t>& pixels) {
    std::uint64_t h = 0xcbf29ce484222325ull;
    const std::uint8_t* b = reinterpret_cast<const std::uint8_t*>(pixels.data());
    for (std::size_t i = 0, n = pixels.size() * sizeof(std::uint32_t); i != n; ++i) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

void texture_stats_record(std::uint64_t key, const std::vector<std::uint32_t>& pixels,
                          bool dirty_path) {
    if (!g_texture_stats_on)
        return;
    ++g_texture_stats.decodes;
    if (dirty_path)
        ++g_texture_stats.dirty_refresh;
    else
        ++g_texture_stats.new_key;
    const std::uint64_t h = texture_stats_hash(pixels);
    auto it = g_texture_stats_last_hash.find(key);
    if (it == g_texture_stats_last_hash.end())
        ++g_texture_stats.first;
    else if (it->second == h)
        ++g_texture_stats.redundant;
    else
        ++g_texture_stats.changed;
    g_texture_stats_last_hash[key] = h;
}

void texture_stats_init() {
    if (g_texture_stats_init)
        return;
    g_texture_stats_init = true;
    const char* v = std::getenv("DREAM_TEXTURE_STATS");
    if (!v || !*v || *v == '0')
        return;
    g_texture_stats_on = true;
    std::atexit([] {
        const TextureStats& s = g_texture_stats;
        std::fprintf(stderr,
                     "texture stats: decodes=%llu first=%llu redundant=%llu changed=%llu\n"
                     "  by path: dirty_refresh=%llu new_key=%llu; failed=%llu\n"
                     "  invalidations: full=%llu palette_changes=%llu range_calls=%llu "
                     "range_dirtied=%llu\n"
                     "  vram tracking: calls=%llu changed_ranges=%llu entries_dirtied=%llu\n",
                     (unsigned long long)s.decodes, (unsigned long long)s.first,
                     (unsigned long long)s.redundant, (unsigned long long)s.changed,
                     (unsigned long long)s.dirty_refresh, (unsigned long long)s.new_key,
                     (unsigned long long)s.failed, (unsigned long long)s.full_invalidations,
                     (unsigned long long)s.palette_changes, (unsigned long long)s.range_calls,
                     (unsigned long long)s.range_dirtied,
                     (unsigned long long)s.vram_tracking_calls,
                     (unsigned long long)s.vram_changed_ranges,
                     (unsigned long long)s.vram_entries_dirtied);
    });
}

constexpr std::uint32_t kMaxTextures = 2048;

// Repeat and mirror only describe what happens outside the unit square. A polygon that never goes
// there cannot tell them apart from clamping at the guest's own resolution, and above it clamping
// is the only one that does not fetch the far edge of the texture for the outermost half-texel.
VkSamplerAddressMode address_mode(bool clamp, bool flip, bool tiled) {
    if (clamp || !tiled)
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    return flip ? VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT : VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

}  // namespace

TextureCache::~TextureCache() {
    destroy();
}

bool TextureCache::create(Context& ctx, VkDescriptorSetLayout layout) {
    // KOFXI_TEXTURE_POOL=0 vuelve a una reserva de memoria por textura (para comparar).
    if (const char* v = std::getenv("KOFXI_TEXTURE_POOL"); v && std::strcmp(v, "0") == 0)
        pool_enabled_ = false;
    texture_stats_init();
    ctx_ = &ctx;
    layout_ = layout;
    VkDescriptorPoolSize size{};
    size.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    size.descriptorCount = kMaxTextures;
    VkDescriptorPoolCreateInfo dpci{};
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = kMaxTextures;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes = &size;
    dpci.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    if (vkCreateDescriptorPool(ctx.device(), &dpci, nullptr, &pool_) != VK_SUCCESS) {
        error_ = "vkCreateDescriptorPool failed";
        return false;
    }
    return true;
}

void TextureCache::set_memory(const std::uint8_t* vram, std::size_t vram_size,
                              const std::uint32_t* palette_ram, PaletteFormat palette_format) {
    invalidate();
    vram_ = vram;
    vram_size_ = vram_size;
    vram_snapshot_.resize(vram_size_);
    page_users_.assign((vram_size_ + kPageBytes - 1) / kPageBytes, 0);
    if (palette_ram)
        unpack_palette(palette_ram, palette_format, palette_);
}

void TextureCache::invalidate() {
    if (!ctx_ || !ctx_->device())
        return;
    if (g_texture_stats_on)
        ++g_texture_stats.full_invalidations;
    for (auto& [key, e] : entries_) free_entry(e);
    entries_.clear();
}

// Baseline a page when its first cached texture is decoded. Other entries on that page
// must keep the earlier snapshot until all overlapping textures have checked their bytes.
void TextureCache::track_source_pages(const TextureInfo& info, bool adding) {
    if (!vram_ || !info.size_bytes()) return;
    for (unsigned r = 0; r < info.decoded_range_count(); ++r) {
        std::uint32_t begin, end;
        info.decoded_range(r, begin, end);
        const auto limit = std::min<std::size_t>(end, vram_size_);
        if (begin >= limit) continue;
        for (std::size_t page = begin / kPageBytes; page <= (limit - 1) / kPageBytes; ++page) {
            auto& users = page_users_[page];
            if (!adding) { --users; continue; }
            if (users++ == 0) {
                const auto offset = page * kPageBytes;
                const auto bytes = std::min(kPageBytes, vram_size_ - offset);
                std::memcpy(vram_snapshot_.data() + offset, vram_ + offset, bytes);
            }
        }
    }
}

void TextureCache::invalidate_changed_vram() {
    AccumulateMillis timing{vram_tracking_ms};
    if (!vram_ || !vram_size_)
        return;
    if (g_texture_stats_on)
        ++g_texture_stats.vram_tracking_calls;
    // 0.9.28: las paginas se comparan en tramos de 32 repartidos entre los nucleos; los tramos cambiados se
    // juntan despues en orden, igual que antes.
    constexpr std::size_t kChunk = 32;
    const std::size_t pages = page_users_.size();
    page_changed_.assign(pages, 0);
    WorkPool::get().run((pages + kChunk - 1) / kChunk, [&](std::size_t chunk) {
        const std::size_t end_page = std::min(pages, (chunk + 1) * kChunk);
        for (std::size_t page = chunk * kChunk; page < end_page; ++page) {
            if (!page_users_[page]) continue;
            const auto begin = page * kPageBytes;
            const auto size = std::min(kPageBytes, vram_size_ - begin);
            page_changed_[page] = std::memcmp(vram_ + begin, vram_snapshot_.data() + begin, size) != 0;
        }
    });
    std::vector<std::pair<std::size_t, std::size_t>> changed;
    for (std::size_t page = 0; page < pages; ++page) {
        if (!page_changed_[page]) continue;
        const auto begin = page * kPageBytes;
        const auto size = std::min(kPageBytes, vram_size_ - begin);
        if (!changed.empty() && changed.back().second == begin)
            changed.back().second = begin + size;
        else
            changed.emplace_back(begin, begin + size);
    }
    if (changed.empty())
        return;
    if (g_texture_stats_on)
        g_texture_stats.vram_changed_ranges += changed.size();
    // 0.9.28: cada textura revisa sus bytes en paralelo (solo lee); la lista de las que cambiaron sale en el
    // orden de entries_, igual que antes.
    std::vector<std::pair<std::uint64_t, const Entry*>> all;
    all.reserve(entries_.size());
    for (const auto& [key, e] : entries_) all.emplace_back(key, &e);
    std::vector<std::uint8_t> dirty_flag(all.size(), 0);
    constexpr std::size_t kEntryChunk = 16;
    WorkPool::get().run((all.size() + kEntryChunk - 1) / kEntryChunk, [&](std::size_t chunk) {
        const std::size_t end_i = std::min(all.size(), (chunk + 1) * kEntryChunk);
        for (std::size_t i = chunk * kEntryChunk; i < end_i; ++i) {
            const Entry& e = *all[i].second;
            // Retire an entry only when changed bytes overlap the data this decoder reads. The size
            // includes a mip chain, and stride width is reflected in the TextureInfo used to decode.
            // Failed decodes with a known size are retried when their own source bytes change.
            if (!e.info.size_bytes())
                continue;
            bool dirty = false;
            const unsigned ranges = e.info.decoded_range_count();
            for (unsigned r = 0; r < ranges && !dirty; ++r) {
                std::uint32_t range_begin = 0, range_end = 0;
                e.info.decoded_range(r, range_begin, range_end);
                const std::size_t lo = range_begin, hi = range_end;
                for (const auto& [begin, end] : changed) {
                    const auto overlap_begin = std::max(lo, begin);
                    const auto overlap_end = std::min(hi, end);
                    if (overlap_begin < overlap_end &&
                        std::memcmp(vram_ + overlap_begin,
                                    vram_snapshot_.data() + overlap_begin,
                                    overlap_end - overlap_begin) != 0) {
                        dirty = true;
                        break;
                    }
                }
            }
            dirty_flag[i] = dirty;
        }
    });
    std::vector<std::uint64_t> doomed;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (dirty_flag[i])
            doomed.push_back(all[i].first);
    // Keep the old snapshot until every entry has checked its own overlapping
    // bytes: unrelated textures may share a changed page. Clamp all reads to
    // the backing memory via the changed ranges (including rejected decodes).
    for (const auto& [begin, end] : changed)
        std::memcpy(vram_snapshot_.data() + begin, vram_ + begin, end - begin);
    if (doomed.empty())
        return;
    if (g_texture_stats_on)
        g_texture_stats.vram_entries_dirtied += doomed.size();
    // Offscreen::render waits on its fence before returning to the guest, so no
    // previous frame can still reference these resources when this runs. A
    // device-wide idle here serialized every frame that rewrote texture memory.
    for (auto key : doomed) {
        auto it = entries_.find(key);
        if (it->second.set) {
            it->second.dirty = true;
        } else {
            free_entry(it->second);
            entries_.erase(it);
        }
    }
    guest_updates += static_cast<std::uint32_t>(doomed.size());
}

bool TextureCache::bind_pooled(Entry& e, const VkMemoryRequirements& req, std::uint32_t type) {
    const VkDeviceSize align = std::max<VkDeviceSize>(req.alignment, 1);
    auto try_block = [&](int bi) -> bool {
        MemoryBlock& b = blocks_[static_cast<std::size_t>(bi)];
        if (b.type != type) return false;
        for (std::size_t i = 0; i < b.free.size(); ++i) {
            const VkDeviceSize start = b.free[i].first, len = b.free[i].second;
            const VkDeviceSize at = (start + align - 1) / align * align;
            if (at + req.size > start + len) continue;
            if (vkBindImageMemory(ctx_->device(), e.image, b.memory, at) != VK_SUCCESS) return false;
            // Lo que sobra despues de la imagen sigue libre; el relleno de alineacion va con ella.
            const VkDeviceSize tail_start = at + req.size, tail_len = start + len - tail_start;
            if (tail_len > 0) {
                b.free[i] = {tail_start, tail_len};
            } else {
                b.free.erase(b.free.begin() + static_cast<std::ptrdiff_t>(i));
            }
            e.block = bi;
            e.block_offset = start;
            e.block_size = tail_start - start;
            return true;
        }
        return false;
    };
    for (int bi = 0; bi < static_cast<int>(blocks_.size()); ++bi)
        if (try_block(bi)) return true;
    constexpr VkDeviceSize kBlockBytes = 32ull << 20;
    MemoryBlock nb;
    nb.type = type;
    nb.size = std::max(kBlockBytes, (req.size + align - 1) / align * align);
    VkMemoryAllocateInfo mai{};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = nb.size;
    mai.memoryTypeIndex = type;
    if (vkAllocateMemory(ctx_->device(), &mai, nullptr, &nb.memory) != VK_SUCCESS) return false;
    ++resource_allocations;
    nb.free.emplace_back(0, nb.size);
    blocks_.push_back(std::move(nb));
    return try_block(static_cast<int>(blocks_.size()) - 1);
}

void TextureCache::release_image_memory(Entry& e) {
    if (e.block >= 0) {
        auto& fl = blocks_[static_cast<std::size_t>(e.block)].free;
        auto it = std::lower_bound(fl.begin(), fl.end(), std::make_pair(e.block_offset, VkDeviceSize{0}));
        it = fl.insert(it, {e.block_offset, e.block_size});
        // Une con los tramos libres vecinos para que el bloque no se fragmente.
        if (it + 1 != fl.end() && it->first + it->second == (it + 1)->first) {
            it->second += (it + 1)->second;
            fl.erase(it + 1);
        }
        if (it != fl.begin() && (it - 1)->first + (it - 1)->second == it->first) {
            (it - 1)->second += it->second;
            fl.erase(it);
        }
        live_image_bytes -= e.image_bytes;
        e.image_bytes = 0;
        e.block = -1;
        return;
    }
    if (e.memory) {
        vkFreeMemory(ctx_->device(), e.memory, nullptr);
        e.memory = VK_NULL_HANDLE;
        live_image_bytes -= e.image_bytes;
        e.image_bytes = 0;
    }
}

void TextureCache::free_entry(Entry& e) {
    track_source_pages(e.info, false);
    if (e.set)
        vkFreeDescriptorSets(ctx_->device(), pool_, 1, &e.set);
    if (e.view)
        vkDestroyImageView(ctx_->device(), e.view, nullptr);
    if (e.image)
        vkDestroyImage(ctx_->device(), e.image, nullptr);
    release_image_memory(e);
    e.staging.destroy();
}

bool TextureCache::set_palette(const std::uint32_t* palette_ram, PaletteFormat format) {
    if (!palette_ram)
        return false;
    std::uint32_t unpacked[1024]{};
    unpack_palette(palette_ram, format, unpacked);
    if (std::memcmp(unpacked, palette_, sizeof palette_) == 0)
        return false;
    std::memcpy(palette_, unpacked, sizeof palette_);
    // Direct-color textures do not depend on palette RAM. Keep them cached when
    // the guest updates a palette, and retire only indexed textures; the caller
    // reaches this point after the preceding offscreen render fence has completed.
    for (auto it = entries_.begin(); it != entries_.end();) {
        if (!it->second.info.indexed()) {
            ++it;
            continue;
        }
        if (it->second.set) {
            it->second.dirty = true;
            ++it;
        } else {
            free_entry(it->second);
            it = entries_.erase(it);
        }
    }
    if (g_texture_stats_on)
        ++g_texture_stats.palette_changes;
    return true;
}

std::size_t TextureCache::invalidate_range(std::uint32_t begin, std::uint32_t end) {
    if (!ctx_ || !ctx_->device() || end <= begin)
        return 0;
    std::vector<std::uint64_t> doomed;
    for (const auto& [key, e] : entries_) {
        // An entry the decoder rejected has no pixels and no size; it is kept so the failure is
        // not retried every frame, and a write cannot make it stale.
        if (e.info.size_bytes() == 0)
            continue;
        bool hit = false;
        const unsigned ranges = e.info.decoded_range_count();
        for (unsigned r = 0; r < ranges && !hit; ++r) {
            std::uint32_t lo = 0, hi = 0;
            e.info.decoded_range(r, lo, hi);
            if (lo < end && begin < hi)
                hit = true;
        }
        if (hit)
            doomed.push_back(key);
    }
    if (doomed.empty())
        return 0;
    for (std::uint64_t key : doomed) {
        auto it = entries_.find(key);
        if (it == entries_.end())
            continue;
        if (it->second.set) {
            it->second.dirty = true;
        } else {
            free_entry(it->second);
            entries_.erase(it);
        }
    }
    overwritten += static_cast<std::uint32_t>(doomed.size());
    if (g_texture_stats_on) {
        ++g_texture_stats.range_calls;
        g_texture_stats.range_dirtied += doomed.size();
    }
    return doomed.size();
}

VkSampler TextureCache::sampler_for(std::uint32_t tsp, bool tiled) {
    // The host override is part of the key: switching it creates the sampler for the other mode
    // instead of reusing one built while the setting was different.
    const std::uint32_t key = tsp_sampler_key(tsp) | (tiled ? 0x40u : 0u) |
                              (force_point_sampling_ ? 0x80u : 0u);
    if (auto it = samplers_.find(key); it != samplers_.end())
        return it->second;

    // Filter mode 0 is point sampling; anything else is bilinear (the hardware's trilinear modes
    // need mipmaps, which are decoded but not yet uploaded as a chain). The host override forces
    // mode 0 without changing the guest's TSP word, which is what the Dreamcast port's patch does
    // by clearing bits 13-14 in the guest.
    const bool bilinear = !force_point_sampling_ && tsp_filter_mode(tsp) != 0;
    if (force_point_sampling_ && tsp_filter_mode(tsp) != 0)
        ++forced_point_samplers;
    VkSamplerCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = bilinear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.minFilter = sci.magFilter;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = address_mode(tsp_clamp_u(tsp) != 0, tsp_flip_u(tsp) != 0, tiled);
    sci.addressModeV = address_mode(tsp_clamp_v(tsp) != 0, tsp_flip_v(tsp) != 0, tiled);
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    sci.maxLod = VK_LOD_CLAMP_NONE;
    VkSampler sampler = VK_NULL_HANDLE;
    vkCreateSampler(ctx_->device(), &sci, nullptr, &sampler);
    samplers_.emplace(key, sampler);
    return sampler;
}

bool TextureCache::upload(VkCommandBuffer cmd, Entry& e, const std::vector<std::uint32_t>& pixels) {
    AccumulateMillis timing{upload_ms};
    const VkDeviceSize bytes = pixels.size() * 4;
    // Subida por el anillo compartido cuando cabe; si no, el bufer propio de la entrada.
    VkBuffer src = VK_NULL_HANDLE;
    VkDeviceSize src_offset = 0;
    if (pool_enabled_) {
        constexpr VkDeviceSize kRingBytes = 32ull << 20;
        if (!ring_.handle()) ring_.ensure(*ctx_, kRingBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        if (ring_serial_ != render_serial) {
            ring_serial_ = render_serial;
            ring_offset_ = 0;
        }
        if (ring_.handle() && ring_offset_ + bytes <= ring_.capacity()) {
            ring_.write(pixels.data(), static_cast<std::size_t>(bytes), ring_offset_);
            src = ring_.handle();
            src_offset = ring_offset_;
            ring_offset_ = (ring_offset_ + bytes + 15) & ~VkDeviceSize{15};
            ++ring_uploads;
        } else {
            ++ring_fallbacks;
        }
    }
    if (!src) {
        if (!e.staging.ensure(*ctx_, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
            return false;
        e.staging.write(pixels.data(), static_cast<std::size_t>(bytes));
        src = e.staging.handle();
    }

    const bool reuse = e.set != VK_NULL_HANDLE;
    if (!reuse) {
        VkImageCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.format = VK_FORMAT_R8G8B8A8_UNORM;
        ici.extent = {e.info.width, e.info.height, 1};
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (vkCreateImage(ctx_->device(), &ici, nullptr, &e.image) != VK_SUCCESS)
            return false;
    
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(ctx_->device(), e.image, &req);
        const std::uint32_t type = find_memory_type(ctx_->physical_device(), req.memoryTypeBits,
                                                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (type == UINT32_MAX)
            return false;
        // Reclaim unused dirty images before allocating. Never evict clean
        // entries: they may already be referenced by this command buffer.
        for (auto it = entries_.begin();
             live_image_bytes + req.size > retained_image_budget_bytes && it != entries_.end();) {
            if (it->second.dirty) {
                free_entry(it->second);
                it = entries_.erase(it);
                ++budget_evictions;
            } else {
                ++it;
            }
        }
        if (pool_enabled_ && bind_pooled(e, req, type)) {
            ++pooled_images;
        } else {
            VkMemoryAllocateInfo mai{};
            mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            mai.allocationSize = req.size;
            mai.memoryTypeIndex = type;
            if (vkAllocateMemory(ctx_->device(), &mai, nullptr, &e.memory) != VK_SUCCESS)
                return false;
            vkBindImageMemory(ctx_->device(), e.image, e.memory, 0);
            ++resource_allocations;
        }
        e.image_bytes = req.size;
        live_image_bytes += req.size;
        peak_image_bytes = std::max(peak_image_bytes, live_image_bytes);
    }

    VkImageMemoryBarrier to_dst{};
    to_dst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_dst.oldLayout = reuse ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                             : VK_IMAGE_LAYOUT_UNDEFINED;
    to_dst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_dst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.image = e.image;
    to_dst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    to_dst.srcAccessMask = reuse ? VK_ACCESS_SHADER_READ_BIT : 0;
    to_dst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, reuse ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
                                    : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &to_dst);

    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {e.info.width, e.info.height, 1};
    copy.bufferOffset = src_offset;
    vkCmdCopyBufferToImage(cmd, src, e.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1, &copy);

    VkImageMemoryBarrier to_read = to_dst;
    to_read.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_read.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    to_read.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_read.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &to_read);

    if (reuse) return true;
    VkImageViewCreateInfo vci{};
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = e.image;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = VK_FORMAT_R8G8B8A8_UNORM;
    vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (vkCreateImageView(ctx_->device(), &vci, nullptr, &e.view) != VK_SUCCESS)
        return false;
    return true;
}

VkDescriptorSet TextureCache::get(VkCommandBuffer cmd, std::uint32_t tcw, std::uint32_t tsp,
                                  bool tiled) {
    AccumulateMillis timing{texture_get_ms};
    if (!vram_ || !ctx_)
        return VK_NULL_HANDLE;
    struct TraceFile {
        std::FILE* file = nullptr;
        TraceFile() {
            if (const auto* path = std::getenv("KOFXI_TEXTURE_TRACE")) {
                file = std::fopen(path, "wb");
                if (file) std::fputs("render,tcw,tsp,width,height,address,format,vq,mip,decoded,hits,decode_ms,upload_ms,total_ms\n", file);
                else std::fprintf(stderr, "texture trace: cannot open output\n");
            }
        }
        ~TraceFile() { if (file) std::fclose(file); }
    };
    static TraceFile trace;
    struct TraceGet {
        TextureCache& cache;
        std::FILE* file;
        std::uint32_t tcw, tsp, decodes, hits;
        double decode, upload;
        std::chrono::steady_clock::time_point start;
        ~TraceGet() {
            if (!file) return;
            TextureInfo info;
            describe_texture(tcw, tsp, 0, info);
            const auto total = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - start).count();
            std::fprintf(file, "%llu,%08x,%08x,%u,%u,%u,%u,%u,%u,%u,%u,%.6f,%.6f,%.6f\n",
                static_cast<unsigned long long>(cache.render_serial), tcw, tsp,
                info.width, info.height, info.address, static_cast<unsigned>(info.format),
                static_cast<unsigned>(info.vq), static_cast<unsigned>(info.mipmapped),
                cache.decoded - decodes, cache.hits - hits,
                cache.decode_ms - decode, cache.upload_ms - upload, total);
        }
    };
    TraceGet trace_get{*this, trace.file, tcw, tsp, decoded, hits, decode_ms, upload_ms,
                       std::chrono::steady_clock::now()};
    // The size lives in the TSP word, the rest in the TCW; together they identify the texture, and
    // the addressing the polygons need decides the sampler bound with it.
    const std::uint64_t key =
        (static_cast<std::uint64_t>(tcw) << 32) | (tsp & 0x3Fu) | (tiled ? 0x40u : 0u);
    const auto decode = [&](const TextureInfo& info, std::vector<std::uint32_t>& pixels) {
        // 0.9.28: si predecode() ya la decodifico (la misma textura, con la misma memoria), se usa eso.
        if (auto it = predecoded_.find(key); it != predecoded_.end() && same_texture(it->second.info, info)) {
            pixels = std::move(it->second.pixels);
            const bool ok = it->second.ok;
            predecoded_.erase(it);
            ++predecoded_used;
            return ok;
        }
        AccumulateMillis decode_timing{decode_ms};
        return decode_texture(info, vram_, vram_size_, palette_, pixels);
    };
    if (entries_.find(key) == entries_.end()) {
        TextureInfo info;
        // Every uploaded image is RGBA8 regardless of guest encoding. A dirty
        // image of identical dimensions can back this new key; dirty means it
        // has not been requested in this command buffer. Do not steal clean
        // images that the draw already references. Invalid/out-of-range sources
        // retain the original decode-failure path instead of taking a resource.
        if (describe_texture(tcw, tsp, 0, info) && info.size_bytes() &&
            info.format != PixelFormat::BumpMap &&
            static_cast<std::uint64_t>(info.address) + info.size_bytes() <= vram_size_) {
            for (auto it = entries_.begin(); it != entries_.end(); ++it) {
                if (it->second.dirty && it->second.set &&
                    it->second.info.width == info.width && it->second.info.height == info.height) {
                    auto node = entries_.extract(it);
                    node.key() = key;
                    track_source_pages(node.mapped().info, false);
                    node.mapped().info = info;
                    track_source_pages(info, true);
                    entries_.insert(std::move(node));
                    ++recycled_keys;
                    break;
                }
            }
        }
    }
    if (auto it = entries_.find(key); it != entries_.end()) {
        auto& e = it->second;
        if (e.dirty) {
            std::vector<std::uint32_t> pixels;
            // Only successful entries are retained when invalidated. Dimensions,
            // image/view/descriptor and sampler still belong to this exact key.
            if (!decode(e.info, pixels) ||
                !upload(cmd, e, pixels)) {
                ++failed;
                return VK_NULL_HANDLE;
            }
            // Sampler bits are not part of the image key. An invalidated
            // entry used to be recreated with the TSP of this new invocation.
            const auto sampler = sampler_for(tsp, tiled);
            if (sampler != e.sampler) {
                VkDescriptorImageInfo image{};
                image.sampler = sampler;
                image.imageView = e.view;
                image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                VkWriteDescriptorSet write{};
                write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                write.dstSet = e.set;
                write.descriptorCount = 1;
                write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                write.pImageInfo = &image;
                vkUpdateDescriptorSets(ctx_->device(), 1, &write, 0, nullptr);
                e.sampler = sampler;
            }
            texture_stats_record(key, pixels, true);
            e.dirty = false;
            ++decoded;
            ++redecodes;
            ++reused_uploads;
        } else {
            ++hits;
        }
        return e.set;
    }

    // A retained dirty entry may never be sampled again. Reclaim one before
    // allocating a new key so those entries cannot exhaust the descriptor pool.
    // Clean entries requested in this command buffer must never be evicted.
    if (entries_.size() >= kMaxTextures - 1) {
        for (auto it = entries_.begin(); it != entries_.end(); ++it) {
            if (it->second.dirty) {
                free_entry(it->second);
                entries_.erase(it);
                break;
            }
        }
    }
    Entry e;
    const bool described = describe_texture(tcw, tsp, 0, e.info);
    track_source_pages(e.info, true);  // Rejected decodes are cached and retried on source changes too.
    if (!described) {
        ++failed;
        entries_.emplace(key, std::move(e));  // remember the failure so it is not retried per frame
        return VK_NULL_HANDLE;
    }
    const bool seen_before = !seen_.insert(key).second;
    std::vector<std::uint32_t> pixels;
    if (!decode(e.info, pixels)) {
        ++failed;
        entries_.emplace(key, std::move(e));
        return VK_NULL_HANDLE;
    }
    if (!upload(cmd, e, pixels)) {
        ++failed;
        entries_.emplace(key, std::move(e));
        return VK_NULL_HANDLE;
    }
    texture_stats_record(key, pixels, false);
    e.sampler = sampler_for(tsp, tiled);

    VkDescriptorSetAllocateInfo dsai{};
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = pool_;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &layout_;
    if (vkAllocateDescriptorSets(ctx_->device(), &dsai, &e.set) != VK_SUCCESS) {
        ++failed;
        error_ = "the descriptor pool is exhausted";
        entries_.emplace(key, std::move(e));
        return VK_NULL_HANDLE;
    }
    VkDescriptorImageInfo image{};
    image.sampler = e.sampler;
    image.imageView = e.view;
    image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = e.set;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    vkUpdateDescriptorSets(ctx_->device(), 1, &write, 0, nullptr);

    ++decoded;
    if (seen_before) ++redecodes; else ++new_decodes;
    VkDescriptorSet set = e.set;
    entries_.emplace(key, std::move(e));
    return set;
}

void TextureCache::predecode(const std::vector<Want>& wants) {
    predecoded_.clear();
    if (!vram_ || !ctx_ || !WorkPool::get().helper())
        return;
    AccumulateMillis timing{texture_get_ms};
    // Las que get() decodificaria: sin entrada o con la entrada marcada como cambiada. La informacion es la
    // misma que get() va a usar (describe_texture de la misma TCW/TSP); get() la compara antes de usarla.
    std::vector<std::pair<std::uint64_t, Predecoded>> jobs;
    for (const Want& w : wants) {
        const std::uint64_t key =
            (static_cast<std::uint64_t>(w.tcw) << 32) | (w.tsp & 0x3Fu) | (w.tiled ? 0x40u : 0u);
        if (auto it = entries_.find(key); it != entries_.end() && !it->second.dirty) continue;
        Predecoded p;
        if (!describe_texture(w.tcw, w.tsp, 0, p.info)) continue;
        jobs.emplace_back(key, std::move(p));
    }
    if (jobs.size() < 2) return;  // una sola: no hay nada que repartir
    AccumulateMillis decode_timing{decode_ms};
    WorkPool::get().run(jobs.size(), [&](std::size_t i) {
        Predecoded& p = jobs[i].second;
        p.ok = decode_texture(p.info, vram_, vram_size_, palette_, p.pixels);
    });
    ++predecode_batches;
    for (auto& [key, p] : jobs) predecoded_.emplace(key, std::move(p));
}

VkDescriptorSet TextureCache::fallback(VkCommandBuffer cmd) {
    if (fallback_.set)
        return fallback_.set;
    fallback_.info = TextureInfo{};
    fallback_.info.width = 1;
    fallback_.info.height = 1;
    const std::vector<std::uint32_t> white{0xFFFFFFFFu};
    if (!upload(cmd, fallback_, white))
        return VK_NULL_HANDLE;
    fallback_.sampler = sampler_for(0, false);
    VkDescriptorSetAllocateInfo dsai{};
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = pool_;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &layout_;
    if (vkAllocateDescriptorSets(ctx_->device(), &dsai, &fallback_.set) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    VkDescriptorImageInfo image{};
    image.sampler = fallback_.sampler;
    image.imageView = fallback_.view;
    image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = fallback_.set;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    vkUpdateDescriptorSets(ctx_->device(), 1, &write, 0, nullptr);
    return fallback_.set;
}

void TextureCache::destroy() {
    if (!ctx_ || !ctx_->device())
        return;
    invalidate();
    if (fallback_.view)
        vkDestroyImageView(ctx_->device(), fallback_.view, nullptr);
    if (fallback_.image)
        vkDestroyImage(ctx_->device(), fallback_.image, nullptr);
    release_image_memory(fallback_);
    fallback_.staging.destroy();
    if (resource_allocations || pooled_images)
        std::fprintf(stderr,
                     "texture memory: %u reservas de memoria al driver, %u imagenes en %zu bloques, "
                     "%u subidas por el anillo, %u fuera del anillo\n",
                     resource_allocations, pooled_images, blocks_.size(), ring_uploads, ring_fallbacks);
    for (auto& b : blocks_) vkFreeMemory(ctx_->device(), b.memory, nullptr);
    blocks_.clear();
    ring_.destroy();
    fallback_.set = VK_NULL_HANDLE;
    fallback_.sampler = VK_NULL_HANDLE;
    for (auto& [key, sampler] : samplers_) vkDestroySampler(ctx_->device(), sampler, nullptr);
    samplers_.clear();
    if (pool_) {
        vkDestroyDescriptorPool(ctx_->device(), pool_, nullptr);
        pool_ = VK_NULL_HANDLE;
    }
    ctx_ = nullptr;
}

}  // namespace dream::render::vk
