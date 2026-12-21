// Texture upload and caching (WP2.3 step 4). A guest texture is identified by the two hardware
// words that describe it plus the palette window it uses; the cache decodes it once, uploads it,
// and hands back a descriptor set the renderer can bind.
//
// Invalidation is deliberately coarse for now: the whole cache is dropped when the guest changes
// palette memory or when the caller says video memory has moved on. Tracking which texels a write
// touched is a later optimisation, and doing it wrong shows as textures that fail to update, which
// is a far worse failure than decoding one again.
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "dream/render/texture.h"
#include "dream/render/vk/context.h"
#include "dream/render/vk/resources.h"

#include <vulkan/vulkan.h>

namespace dream::render::vk {

class TextureCache {
public:
    TextureCache() = default;
    ~TextureCache();
    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;

    bool create(Context& ctx, VkDescriptorSetLayout layout);
    void destroy();

    // Points the cache at the guest's video and palette memory. Both are borrowed, not copied.
    void set_memory(const std::uint8_t* vram, std::size_t vram_size,
                    const std::uint32_t* palette_ram, PaletteFormat palette_format);
    // Host override for the guest's TSP FilterMode bits (13-14). The Dreamcast port's bilinear-off
    // patch clears those bits in the guest; forcing point sampling here gets the same look without
    // changing guest state, so it cannot touch input, cancels or meter logic. It is opt-in and
    // part of the sampler key, so toggling it while the window is open builds the other sampler.
    void set_force_point_sampling(bool on) noexcept { force_point_sampling_ = on; }
    bool force_point_sampling() const noexcept { return force_point_sampling_; }
    // Drops everything, for instance after the guest rewrites palette memory.
    void invalidate();
    // Before recording a frame: retire entries backed by guest-modified VRAM pages.
    // All CPU, DMA and SQ writers are covered by comparing the physical VRAM bytes.
    void invalidate_changed_vram();
    std::uint32_t guest_updates = 0;
    double vram_tracking_ms = 0.0, texture_get_ms = 0.0;
    double decode_ms = 0.0, upload_ms = 0.0;
    std::uint64_t render_serial = 0;
    // Re-reads palette memory and drops everything only if it actually changed. A title rewrites
    // the palette registers far more often than it changes what is in them, and dropping the cache
    // every frame would decode every texture every frame. Returns true when it invalidated.
    bool set_palette(const std::uint32_t* palette_ram, PaletteFormat format);
    // Drops the textures whose pixels lie in [begin, end) of video memory. This is what makes a
    // render to texture work: the frame the renderer just wrote back into video memory has to
    // replace whatever the cache decoded from those bytes before. It is also the test that tells a
    // render to texture apart from ordinary double buffering, because a double-buffered title
    // never samples the buffer it just wrote. Returns the number dropped.
    std::size_t invalidate_range(std::uint32_t begin, std::uint32_t end);

    // The descriptor set for a polygon's texture, or VK_NULL_HANDLE when it cannot be decoded.
    // `cmd` is a command buffer outside a render pass, used for the upload.
    //
    // `tiled` is whether any polygon in the frame actually samples this texture outside the unit
    // square (dream::render::polygon_tiles). A texture that is only ever mapped once across its
    // polygons is addressed clamp-to-edge whatever its TSP word says, because above the guest's
    // resolution repeat addressing wraps the outermost half-texel to the opposite edge and outlines
    // every quad. It is part of the key: the same texture can be tiled by one polygon and not by
    // another, and the two need different samplers.
    VkDescriptorSet get(VkCommandBuffer cmd, std::uint32_t tcw, std::uint32_t tsp, bool tiled);
    // 0.9.28: antes de los get() de un cuadro, decodifica en los nucleos libres las texturas que esos get()
    // tendrian que decodificar (nuevas o cambiadas). get() usa ese resultado, que es el mismo que daria
    // decodificarla ahi. Con KOFXI_RENDER_THREADS=1, o un solo nucleo, no hace nada.
    struct Want {
        std::uint32_t tcw = 0, tsp = 0;
        bool tiled = false;
    };
    void predecode(const std::vector<Want>& wants);
    void drop_predecoded() { predecoded_.clear(); }
    std::uint64_t predecoded_used = 0, predecode_batches = 0;

    // A 1x1 opaque white texture, bound when a polygon's own texture could not be decoded. The
    // shader is told not to sample, but Vulkan still wants a valid set bound, and a white texel
    // means a stray sample changes nothing.
    VkDescriptorSet fallback(VkCommandBuffer cmd);

    std::size_t size() const noexcept { return entries_.size(); }
    std::uint32_t decoded = 0, failed = 0, hits = 0;
    // Samplers built with the host point-sampling override while the guest asked for a filtered
    // mode. Diagnostic for the regression test; zero in a normal run.
    std::uint32_t forced_point_samplers = 0;
    // Diagnostic key history: repeated decoding can follow valid source writes or eviction.
    // Counts alone do not establish a cache bug, source identity or the cost of decoding.
    std::uint32_t new_decodes = 0, redecodes = 0;
    std::uint32_t resource_allocations = 0, reused_uploads = 0;
    std::uint32_t recycled_keys = 0, budget_evictions = 0;
    // Imagenes ubicadas en bloques compartidos y subidas que pasaron por el anillo (o no cupieron).
    std::uint32_t pooled_images = 0, ring_uploads = 0, ring_fallbacks = 0;
    // Soft device-image budget: required clean/current-frame entries are never
    // rejected or freed. Staging buffers and driver-private storage are excluded.
    std::uint64_t retained_image_budget_bytes = 64ull * 1024 * 1024;
    std::uint64_t live_image_bytes = 0, peak_image_bytes = 0;
    // Textures dropped because the renderer wrote over them: a non-zero count means the title
    // really is rendering to a texture rather than merely double buffering.
    std::uint32_t overwritten = 0;
    const std::string& error() const noexcept { return error_; }

private:
    struct Predecoded {
        TextureInfo info;
        bool ok = false;
        std::vector<std::uint32_t> pixels;
    };
    std::unordered_map<std::uint64_t, Predecoded> predecoded_;
    // HostBuffer owns a mapping, so an Entry moves but never copies.
    struct Entry {
        Entry() = default;
        Entry(Entry&&) noexcept = default;
        Entry& operator=(Entry&&) noexcept = default;
        Entry(const Entry&) = delete;
        Entry& operator=(const Entry&) = delete;

        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        VkDescriptorSet set = VK_NULL_HANDLE;
        HostBuffer staging;  // solo si el anillo compartido no alcanzo (o sin bloques)
        TextureInfo info;
        bool dirty = false;
        std::uint64_t image_bytes = 0;
        int block = -1;  // bloque de memoria compartido; -1 = memoria propia (`memory`)
        VkDeviceSize block_offset = 0, block_size = 0;
    };

    // Memoria de GPU por bloques: en vez de una vkAllocateMemory por textura (una llamada al
    // kernel del driver, lenta, y cientos de ellas cuando una escena carga texturas de golpe), se
    // reservan bloques grandes una sola vez y cada imagen ocupa un tramo.
    struct MemoryBlock {
        VkDeviceMemory memory = VK_NULL_HANDLE;
        std::uint32_t type = 0;
        VkDeviceSize size = 0;
        std::vector<std::pair<VkDeviceSize, VkDeviceSize>> free;  // (inicio, tamano), ordenado
    };
    bool bind_pooled(Entry& e, const VkMemoryRequirements& req, std::uint32_t type);
    void release_image_memory(Entry& e);

    void free_entry(Entry& e);
    void track_source_pages(const TextureInfo& info, bool adding);
    VkSampler sampler_for(std::uint32_t tsp, bool tiled);
    bool upload(VkCommandBuffer cmd, Entry& entry, const std::vector<std::uint32_t>& pixels);

    Context* ctx_ = nullptr;
    VkDescriptorSetLayout layout_ = VK_NULL_HANDLE;
    VkDescriptorPool pool_ = VK_NULL_HANDLE;
    std::unordered_map<std::uint64_t, Entry> entries_;
    std::unordered_set<std::uint64_t> seen_;
    std::unordered_map<std::uint32_t, VkSampler> samplers_;
    // When true, the sampler ignores TSP FilterMode and always uses nearest-neighbour sampling.
    bool force_point_sampling_ = false;
    Entry fallback_{};
    const std::uint8_t* vram_ = nullptr;
    std::size_t vram_size_ = 0;
    static constexpr std::size_t kPageBytes = 4096;
    std::vector<std::uint32_t> page_users_;
    std::vector<std::uint8_t> vram_snapshot_;
    std::vector<std::uint8_t> page_changed_;  // 0.9.28: resultado de la revision por pagina (en paralelo)
    std::uint32_t palette_[1024]{};
    std::vector<MemoryBlock> blocks_;
    bool pool_enabled_ = true;
    // Anillo de subida compartido: se reinicia cada cuadro (render_serial), porque el cuadro
    // anterior ya termino en la GPU (Offscreen::render espera su fence antes de seguir).
    HostBuffer ring_;
    VkDeviceSize ring_offset_ = 0;
    std::uint64_t ring_serial_ = ~0ull;
    std::string error_;
};

}  // namespace dream::render::vk
