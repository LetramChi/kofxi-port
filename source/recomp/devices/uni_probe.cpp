#include "uni_probe.h"
#include "versus.h"
extern "C" {
#include "uni.h"
}
#include "dream/runtime/system.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Section {
    unsigned id;
    std::vector<unsigned char> bytes;
    std::vector<std::uint32_t> bases;
    std::size_t signature_offset = 0;
};
struct Probe {
    std::FILE* file = nullptr;
    std::vector<Section> sections;
    std::uint64_t first = 0, last = 0, previous_frame = ~0ull, sequence = 0, reads = 0;
    bool relative = false;
    bool action_selector_trace = false;
    bool state_index_trace = false;
    bool team_resource_trace = false;
    // Palabras del bloque de equipo que la traza vigila (por defecto los tres medidores conocidos:
    // super, DM/LDM y tag). `KOFXI_UNI_TEAM_RESOURCE_OFFSETS` amplia la lista para *buscar* un
    // recurso (skill bar) en vez de solo vigilar los conocidos.
    std::vector<std::uint32_t> team_resource_offsets{0x34u, 0x38u, 0x3Cu};
    // Palabras absolutas de la RAM que la traza vigila escritura a escritura
    // (`KOFXI_UNI_WATCH_WORDS`): es el instrumento para atribuir *quien* escribe una bandera
    // concreta, con PC, valor nuevo y valor anterior. Nace del lote de la rama de derrota, donde
    // faltaba saber que significa `0x8C27CA8A` / `0x8C27CA9C` para el router de resultado.
    std::vector<std::uint32_t> watch_words;
    bool scene_dispatch_trace = false;
    // Muestrea el reloj de ronda y su flag de fin por tiempo en cada frame.
    bool clock_trace = false;
    // Traza del lector de Sec4 (0x8C0BCC3A): dice con que descriptor se
    // consultó y con que flags, que es lo que decide si la animación se carga.
    bool sec4_trace = false;
    // Traza de la carga de animación (0x8C079176): dice por qué la animación de
    // un luchador se queda a cero.
    bool anim_trace = false;
    // Traza del selector de escena (0x8C0CD84C): de donde sale la transicion.
    bool selector_trace = false;
    // Traza del indice de registro Sec10: el parser 0x8C082D78 escribe
    // byte[record+24] en 0x8C083028 y lo usa para la tabla 0x8C12A850.
    bool extra_index_trace = false;
    std::uint32_t object_trace_offset = 0xFFFFFFFFu;
    // Optional raw read trace: reads inside [read_lo,read_hi) log their PC and call-site context.
    std::uint32_t read_lo = 0, read_hi = 0;
    std::uint64_t range_reads = 0;
    // Optional exact guest-call boundary capture for targets selected by
    // KOFXI_UNI_TRACE_CALLS. Per-target captures are deliberately bounded and
    // can be filtered by caller PC, r4 (optionally target-specific), and/or
    // non-null r5 so ABI/RAM pairs come from the same live call.
    unsigned call_snapshot_count = 0;
    std::map<std::uint32_t, unsigned> call_snapshots_taken;
    unsigned call_return_snapshot_count = 0;
    std::map<std::pair<std::uint32_t, std::uint32_t>, unsigned> call_return_snapshots_taken;
    bool call_snapshot_r5_nonzero = false;
    bool call_snapshot_r4_set = false;
    std::uint32_t call_snapshot_r4 = 0;
    bool call_snapshot_r4_target_set = false;
    std::uint32_t call_snapshot_r4_target = 0;
    std::vector<std::uint32_t> call_snapshot_callers;
    std::vector<std::uint32_t> call_return_callers;
    // Optional write trace: every RAM write of at least four bytes logs its PC, address and
    // value.  Sirve para el destino de las copias de datos (la de la pantalla de resultado copia
    // el Sec2+Sec3 del personaje) y para saber quien escribe un bloque concreto.
    bool write_trace = false;
    std::uint64_t writes = 0;
    std::uint64_t samples = 0, snapshot_every = 120;
    std::uint32_t object_bytes = 0x600;
    std::string snapshot_root;
    std::vector<std::uint32_t> entry_snapshot_pcs;
    std::map<std::uint32_t, unsigned> entry_snapshots_taken;
    unsigned entry_snapshot_count = 1u;
    std::vector<std::uint32_t> selector_actors;
    int timer = -1;
    ~Probe() { if (file) std::fclose(file); }
};
// Set by kofxi_install_uni_probe so the function overrides can record their own entry without
// holding a System reference themselves.
Probe* active_probe = nullptr;
dream::System* active_system = nullptr;
std::uint32_t word(const unsigned char* ram, std::uint32_t base, unsigned off, unsigned size) {
    std::uint32_t value = 0;
    std::memcpy(&value, ram + (base & 0xFFFFFFu) + off, size);
    return value;
}
// Traza del selector de escena: dice de donde sale el valor que decide la
// transicion (mascara de actividad, bits de lado o rango de lados).
std::FILE* selector_trace_file = nullptr;
dream::System* selector_trace_system = nullptr;
void note_scene_selector(std::uint32_t selected, std::uint32_t activity,
    std::uint32_t combined, std::uint32_t side_bits, std::uint32_t range) {
    if (!selector_trace_file || !selector_trace_system) return;
    std::fprintf(selector_trace_file, "{\"kind\":\"scene_selector\",\"frame\":%llu,"
        "\"selected\":%u,\"activity\":%u,\"combined\":%u,\"side_bits\":%u,"
        "\"range\":%u}\n",
        (unsigned long long)selector_trace_system->spg.frames(), selected, activity,
        combined, side_bits, range);
}

// Traza de la carga de animación: dice si la tabla de Sec4 salió vacía (la
// animación se queda a cero) y con qué descriptor se pidió.
std::FILE* anim_trace_file = nullptr;
dream::System* anim_trace_system = nullptr;
void note_anim_load(std::uint32_t actor, std::uint32_t action, std::uint32_t table,
    std::uint32_t descriptor, std::uint32_t selector, std::uint32_t variant) {
    if (!anim_trace_file || !anim_trace_system) return;
    std::fprintf(anim_trace_file, "{\"kind\":\"anim_load\",\"frame\":%llu,"
        "\"actor\":0x%X,\"action\":%u,\"table\":0x%X,\"descriptor\":0x%X,"
        "\"selector\":%u,\"variant\":%u,\"empty_table\":%s,"
        "\"action_fits\":%s}\n",
        (unsigned long long)anim_trace_system->spg.frames(), actor, action, table,
        descriptor, selector, variant, table == 0u ? "true" : "false",
        (table != 0u && (action & 0xFFFFu) < 0xFFFFu) ? "true" : "false");
}

// Traza del lector de Sec4: se escribe en el fichero de la sonda y lleva el
// frame actual, que se toma del sistema vivo.
std::FILE* sec4_trace_file = nullptr;
dream::System* sec4_trace_system = nullptr;
void note_sec4_lookup(std::uint32_t descriptor, std::uint32_t selector,
    std::uint32_t variant, std::uint32_t scratch_descriptor,
    std::uint32_t scratch_base, std::uint32_t scratch_row,
    std::uint32_t result, std::uint32_t entries) {
    if (!sec4_trace_file || !sec4_trace_system) return;
    std::fprintf(sec4_trace_file, "{\"kind\":\"sec4_lookup\",\"frame\":%llu,"
        "\"descriptor\":%u,\"selector\":%u,\"variant\":%u,"
        "\"scratch_descriptor\":%u,\"scratch_base\":%u,\"row\":%u,"
        "\"result\":%u,\"entries\":%u,\"blocked\":%s}\n",
        (unsigned long long)sec4_trace_system->spg.frames(), descriptor, selector, variant,
        scratch_descriptor, scratch_base, scratch_row, result, entries,
        (scratch_descriptor & 0x1803000u) ? "true" : "false");
}

void player(std::FILE* f, const unsigned char* ram, std::uint32_t base) {
    std::fprintf(f, "{\"object\":%u,\"char_selector\":%u,\"descriptor\":%u,"
        "\"actionID\":%u,\"previous_actionID\":%u,\"anim_data_ptr\":%u,"
        "\"frame_word\":%u,\"cursor_3f8\":%u,\"cursor_3fc\":%u,\"sel_5f1\":%u,"
        "\"x_raw\":%u,\"y_raw\":%u,\"facing\":%u,\"hitbox_mask_raw\":%u,\"hitbox_bytes\":\"",
        base, word(ram,base,0xEA,1), word(ram,base,0xDC,4),
        word(ram,base,0xEC,2), word(ram,base,0xEE,2), word(ram,base,0x200,4),
        word(ram,base,0x2A4,2), word(ram,base,0x3F8,4), word(ram,base,0x3FC,4),
        word(ram,base,0x5F1,1),
        word(ram,base,0,2),word(ram,base,2,2),word(ram,base,0x8C,2),word(ram,base,0x39E,2));
    for (unsigned off=0x314;off<0x35A;++off) std::fprintf(f,"%02x",ram[(base&0xFFFFFFu)+off]);
    std::fprintf(f,"\"}");
}
// Shared by the per-frame sample and the full-object snapshot so both agree on
// which actors are live.
std::vector<std::uint32_t> active_bases(const unsigned char* ram) {
    std::vector<std::uint32_t> bases;
    for (unsigned i = 0; i < 12; ++i) {
        const auto base = word(ram,0x8C217FD0u,4*i,4);
        if ((base & 0xFF000000u) != 0x8C000000u || (base & 0xFFFFFFu) > 0x1000000u-0x600u) continue;
        const auto descriptor = word(ram,base,0xDC,4);
        const auto facing = word(ram,base,0x8C,2);
        const auto anim = word(ram,base,0x200,4);
        // Preserve the descriptor-based versus probe and the animation-pointer
        // criterion used by the original full-object sampler (including P2).
        if (!(descriptor & 0x100u) && (anim >> 24) != 0x8Cu) continue;
        if (facing != 0 && facing != 2) continue;
        bases.push_back(base);
    }
    return bases;
}
void active_players(std::FILE* f, const unsigned char* ram) {
    bool comma = false;
    for (const auto base : active_bases(ram)) {
        if (comma) std::fputc(',',f);
        player(f,ram,base); comma = true;
    }
}
// Whole-object bytes, for feeding realistic state to functions that are being
// lifted. Emitted on a cadence rather than every sample: 1201 samples x 2 actors
// of hex would dwarf the rest of the trace for no extra information.
void object_snapshots(std::FILE* f, const unsigned char* ram, std::uint64_t frame,
                      std::uint32_t length) {
    for (const auto base : active_bases(ram)) {
        const auto offset = base & 0xFFFFFFu;
        const auto span = std::min<std::uint32_t>(length, dream::mem::DcMemory::kRamSize-offset);
        std::fprintf(f, "{\"kind\":\"object\",\"frame\":%llu,\"object\":%u,\"length\":%u,\"bytes\":\"",
            (unsigned long long)frame, base, span);
        for (std::uint32_t i = 0; i < span; ++i) std::fprintf(f,"%02x",ram[offset+i]);
        std::fprintf(f,"\"}\n");
    }
}
void snapshot_function_entry(Probe& probe, dream::System& sys, std::uint64_t frame,
                             std::uint32_t store_pc) {
    if (std::find(probe.entry_snapshot_pcs.begin(), probe.entry_snapshot_pcs.end(), store_pc) ==
        probe.entry_snapshot_pcs.end())
        return;
    // One capture per entry by default; KOFXI_UNI_ENTRY_SNAPSHOT_COUNT raises it so a differential
    // can run over several real entries of the same function.
    unsigned& taken = probe.entry_snapshots_taken[store_pc];
    if (taken >= probe.entry_snapshot_count)
        return;
    const unsigned index = taken++;

    char stem[48];
    std::snprintf(stem, sizeof stem, "entry-%08x-%u", store_pc - 2u, index);
    const std::string base = probe.snapshot_root + "/" + stem;
    const auto* ram = sys.memory.ram();
    std::ofstream image(base + ".ram", std::ios::binary);
    image.write(reinterpret_cast<const char*>(ram), dream::mem::DcMemory::kRamSize);
    image.close();
    if (!image)
        throw std::runtime_error("UNI probe: failed to write function-entry RAM image");

    std::ofstream context(base + ".json");
    const auto& c = sys.ctx;
    context << "{\n  \"function_entry\": " << (store_pc - 2u)
            << ",\n  \"first_store_pc\": " << store_pc
            << ",\n  \"frame\": " << frame
            << ",\n  \"entry_sp\": " << (c.r[15] + 24u)
            << ",\n  \"context\": {\n    \"r\": [";
    for (unsigned i = 0; i < 16; ++i) context << (i ? ", " : "") << c.r[i];
    context << "],\n    \"r_bank\": [";
    for (unsigned i = 0; i < 8; ++i) context << (i ? ", " : "") << c.r_bank[i];
    context << "],\n    \"pc\": " << c.pc << ",\n    \"pr\": " << c.pr
            << ",\n    \"gbr\": " << c.gbr << ",\n    \"sr\": " << c.sr
            << ",\n    \"fpul\": " << c.fpul << ",\n    \"fpscr\": " << c.fpscr
            << ",\n    \"fr_bits\": [";
    for (unsigned i = 0; i < 16; ++i) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &c.fr[i], sizeof bits);
        context << (i ? ", " : "") << bits;
    }
    context << "],\n    \"xf_bits\": [";
    for (unsigned i = 0; i < 16; ++i) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &c.xf[i], sizeof bits);
        context << (i ? ", " : "") << bits;
    }
    context << "],\n    \"cycles_at_first_store\": " << c.cycles
            << "\n  }\n}\n";
    context.close();
    if (!context)
        throw std::runtime_error("UNI probe: failed to write function-entry CPU context");

    std::fprintf(probe.file, "{\"kind\":\"function_entry_snapshot\",\"frame\":%llu,"
                 "\"function_entry\":%u,\"first_store_pc\":%u,\"ram\":\"%s.ram\","
                 "\"context\":\"%s.json\"}\n",
                 (unsigned long long)frame, store_pc - 2u, store_pc, stem, stem);
    std::fflush(probe.file);
    // counted in entry_snapshots_taken
}
}

void kofxi_uni_probe_note_entry(std::uint32_t address, const char* name) {
    if (!active_probe || !active_probe->file)
        return;
    std::fprintf(active_probe->file,
        "{\"kind\":\"override_entry\",\"frame\":%llu,\"cycles\":%llu,\"address\":%u,"
        "\"name\":\"%s\"}\n",
        (unsigned long long)active_system->spg.frames(),
        (unsigned long long)active_system->ctx.cycles, address, name);
    std::fflush(active_probe->file);
}

void kofxi_uni_probe_note_callee(std::uint32_t address, const char* name) {
    if (!active_probe || !active_probe->file)
        return;
    std::fprintf(active_probe->file,
        "{\"kind\":\"tramo_callee\",\"frame\":%llu,\"cycles\":%llu,\"address\":%u,"
        "\"name\":\"%s\"}\n",
        (unsigned long long)active_system->spg.frames(),
        (unsigned long long)active_system->ctx.cycles, address, name);
    std::fflush(active_probe->file);
}

void kofxi_install_uni_probe(dream::System& sys) {
    const char* dir = std::getenv("KOFXI_UNI_PROBE_DIR");
    const bool action_selector_trace =
        std::getenv("KOFXI_UNI_ACTION_SELECTOR_TRACE") != nullptr;
    const bool trace_only = (!dir || !*dir) && action_selector_trace;
    if ((!dir || !*dir) && !trace_only) return;
    auto p = std::make_shared<Probe>();
    if (const char* offset = std::getenv("KOFXI_UNI_OBJECT_TRACE_OFFSET")) {
        p->object_trace_offset = static_cast<std::uint32_t>(std::strtoul(offset, nullptr, 0));
        if (p->object_trace_offset >= 0x600u)
            throw std::runtime_error("UNI object trace offset must be below 0x600");
    }
    p->state_index_trace = std::getenv("KOFXI_UNI_STATE_INDEX_TRACE") != nullptr;
    p->write_trace = std::getenv("KOFXI_UNI_WRITE_TRACE") != nullptr;
    p->team_resource_trace = std::getenv("KOFXI_UNI_TEAM_RESOURCE_TRACE") != nullptr;
    if (const char* offsets = std::getenv("KOFXI_UNI_TEAM_RESOURCE_OFFSETS")) {
        p->team_resource_offsets.clear();
        for (const char* cursor = offsets; *cursor;) {
            char* end = nullptr;
            const auto value = std::strtoul(cursor, &end, 16);
            if (end == cursor || value > 0x600u)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TEAM_RESOURCE_OFFSETS");
            p->team_resource_offsets.push_back(static_cast<std::uint32_t>(value));
            cursor = *end == ',' ? end + 1 : end;
            if (*end && *end != ',')
                throw std::runtime_error("UNI probe: expected comma in KOFXI_UNI_TEAM_RESOURCE_OFFSETS");
        }
        if (p->team_resource_offsets.empty())
            throw std::runtime_error("UNI probe: empty KOFXI_UNI_TEAM_RESOURCE_OFFSETS");
    }
    // `KOFXI_UNI_WATCH_WORDS="8c27ca8a,8c27ca9c"`: palabras absolutas cuya escritura se registra con
    // PC, valor nuevo y valor anterior. Es lo que faltaba para atribuir quien escribe una bandera
    // (el router de resultado lee `0x8C27CA8A` y `0x8C27CA9C`).
    if (const char* words = std::getenv("KOFXI_UNI_WATCH_WORDS")) {
        for (const char* cursor = words; *cursor;) {
            if (*cursor == ',') { ++cursor; continue; }
            char* end = nullptr;
            const auto value = std::strtoul(cursor, &end, 16);
            if (end == cursor || value < 0x8C000000ul || value > 0x8DFFFFFCul)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_WATCH_WORDS");
            p->watch_words.push_back(static_cast<std::uint32_t>(value));
            cursor = end;
        }
        if (p->watch_words.empty())
            throw std::runtime_error("UNI probe: empty KOFXI_UNI_WATCH_WORDS");
    }
    // `KOFXI_UNI_TRACE_CALLS="8c079176,8c080e40"`: registra cada entrada a esos destinos con el PC
    // llamante, el PR y los registros. Sirve para atribuir *quien llama* a un cuerpo concreto -el
    // disparador de la confirmacion del lado CPU-, no para trazar todas las llamadas.
    if (const char* targets = std::getenv("KOFXI_UNI_TRACE_CALLS")) {
        std::vector<std::uint32_t> watched_targets;
        for (const char* cursor = targets; *cursor;) {
            if (*cursor == ',') { ++cursor; continue; }
            char* end = nullptr;
            const auto value = std::strtoul(cursor, &end, 16);
            if (end == cursor || value < 0x8C000000ul || value > 0x8DFFFFFCul)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TRACE_CALLS");
            watched_targets.push_back(static_cast<std::uint32_t>(value));
            cursor = end;
        }
        if (watched_targets.empty())
            throw std::runtime_error("UNI probe: empty KOFXI_UNI_TRACE_CALLS");
        if (const char* count = std::getenv("KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT"))
            p->call_snapshot_count = static_cast<unsigned>(std::strtoul(count, nullptr, 0));
        if (const char* count = std::getenv("KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT"))
            p->call_return_snapshot_count = static_cast<unsigned>(std::strtoul(count, nullptr, 0));
        p->call_snapshot_r5_nonzero =
            std::getenv("KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO") != nullptr;
        if (const char* r4 = std::getenv("KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4")) {
            char* end = nullptr;
            const auto value = std::strtoul(r4, &end, 0);
            if (end == r4 || *end || value > 0xFFFFFFFFul)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4");
            p->call_snapshot_r4 = static_cast<std::uint32_t>(value);
            p->call_snapshot_r4_set = true;
        }
        if (const char* target = std::getenv("KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET")) {
            char* end = nullptr;
            const auto value = std::strtoul(target, &end, 0);
            if (end == target || *end || value > 0xFFFFFFFFul)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET");
            p->call_snapshot_r4_target = static_cast<std::uint32_t>(value);
            p->call_snapshot_r4_target_set = true;
        }
        if (const char* callers = std::getenv("KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER")) {
            for (const char* cursor = callers; *cursor;) {
                char* end = nullptr;
                const auto value = std::strtoul(cursor, &end, 0);
                if (end == cursor || value > 0xFFFFFFFFul)
                    throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER");
                p->call_snapshot_callers.push_back(static_cast<std::uint32_t>(value));
                cursor = *end == ',' ? end + 1 : end;
                if (*end && *end != ',')
                    throw std::runtime_error("UNI probe: expected comma in KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER");
            }
            if (p->call_snapshot_callers.empty())
                throw std::runtime_error("UNI probe: empty KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER");
        }
        if (const char* callers = std::getenv("KOFXI_UNI_TRACE_CALL_RETURN_CALLER")) {
            for (const char* cursor = callers; *cursor;) {
                char* end = nullptr;
                const auto value = std::strtoul(cursor, &end, 0);
                if (end == cursor || value > 0xFFFFFFFFul)
                    throw std::runtime_error("UNI probe: invalid KOFXI_UNI_TRACE_CALL_RETURN_CALLER");
                p->call_return_callers.push_back(static_cast<std::uint32_t>(value));
                cursor = *end == ',' ? end + 1 : end;
                if (*end && *end != ',')
                    throw std::runtime_error("UNI probe: expected comma in KOFXI_UNI_TRACE_CALL_RETURN_CALLER");
            }
            if (p->call_return_callers.empty())
                throw std::runtime_error("UNI probe: empty KOFXI_UNI_TRACE_CALL_RETURN_CALLER");
        }
        const auto watched_returns = watched_targets;
        const bool return_only = std::getenv("KOFXI_UNI_TRACE_CALL_RETURN_ONLY") != nullptr;
        const bool metadata_only = std::getenv("KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY") != nullptr;
        dream::sh4::guest_call_hook = [p, &sys, watched = std::move(watched_targets), return_only](
                dream::sh4::Ctx& call, dream::Memory&, std::uint32_t target) {
            if (std::find(watched.begin(), watched.end(), target) == watched.end()) return;
            if (return_only) return;
            unsigned& target_snapshots_taken = p->call_snapshots_taken[target];
            const bool capture = target_snapshots_taken < p->call_snapshot_count &&
                (!p->call_snapshot_r5_nonzero || call.r[5] != 0u) &&
                (!p->call_snapshot_r4_set ||
                 (p->call_snapshot_r4_target_set
                     ? target != p->call_snapshot_r4_target || call.r[4] == p->call_snapshot_r4
                     : call.r[4] == p->call_snapshot_r4)) &&
                (p->call_snapshot_callers.empty() ||
                 std::find(p->call_snapshot_callers.begin(), p->call_snapshot_callers.end(), call.pc) !=
                     p->call_snapshot_callers.end());
            char stem[48]{};
            if (capture) {
                const unsigned index = target_snapshots_taken++;
                std::snprintf(stem, sizeof stem, "call-%08x-%08x-%u", target, call.pc, index);
                const std::string base = p->snapshot_root + "/" + stem;
                const auto* ram = sys.memory.ram();
                std::ofstream image(base + ".ram", std::ios::binary);
                image.write(reinterpret_cast<const char*>(ram), dream::mem::DcMemory::kRamSize);
                image.close();
                if (!image) throw std::runtime_error("UNI probe: failed to write guest-call RAM image");
                std::ofstream context(base + ".cpu.bin", std::ios::binary);
                context.write(reinterpret_cast<const char*>(&call), sizeof call);
                context.close();
                if (!context) throw std::runtime_error("UNI probe: failed to write guest-call CPU context");
                std::ofstream metadata(base + ".json");
                metadata << "{\n  \"target\": " << target
                         << ",\n  \"caller\": " << call.pc
                         << ",\n  \"pr\": " << call.pr
                         << ",\n  \"frame\": " << sys.spg.frames()
                         << ",\n  \"cycles\": " << call.cycles
                         << ",\n  \"r\": [";
                for (unsigned i = 0; i < 16; ++i) metadata << (i ? ", " : "") << call.r[i];
                metadata << "],\n  \"r_bank\": [";
                for (unsigned i = 0; i < 8; ++i) metadata << (i ? ", " : "") << call.r_bank[i];
                metadata << "],\n  \"sr\": " << call.sr << ",\n  \"fpscr\": " << call.fpscr
                         << ",\n  \"pc\": " << call.pc << ",\n  \"next_event\": " << call.next_event
                         << ",\n  \"ram\": \"" << stem << ".ram\",\n  \"cpu\": \"" << stem << ".cpu.bin\"\n}\n";
                metadata.close();
                if (!metadata) throw std::runtime_error("UNI probe: failed to write guest-call metadata");
            }
            std::fprintf(p->file, "{\"kind\":\"guest_call\",\"frame\":%llu,\"cycles\":%llu,"
                "\"target\":%u,\"caller\":%u,\"pr\":%u,\"r4\":%u,\"r5\":%u,\"r6\":%u,"
                "\"r7\":%u,\"sp\":%u,\"snapshot\":\"%s\"}\n",
                static_cast<unsigned long long>(sys.spg.frames()),
                static_cast<unsigned long long>(call.cycles), target, call.pc, call.pr,
                call.r[4], call.r[5], call.r[6], call.r[7], call.r[15], capture ? stem : "");
        };
        if (p->call_return_snapshot_count) {
            dream::sh4::guest_call_return_hook = [p, &sys, watched = watched_returns, metadata_only](
                    dream::sh4::Ctx& returned, dream::Memory&, std::uint32_t target,
                    std::uint32_t caller, std::uint32_t return_pc) {
                if (std::find(watched.begin(), watched.end(), target) == watched.end() ||
                    (!p->call_return_callers.empty() &&
                     std::find(p->call_return_callers.begin(), p->call_return_callers.end(), caller) ==
                         p->call_return_callers.end())) return;
                auto& taken = p->call_return_snapshots_taken[{target, caller}];
                const bool capture = taken < p->call_return_snapshot_count;
                char stem[56]{};
                if (capture) {
                    const unsigned index = taken++;
                    std::snprintf(stem, sizeof stem, "return-%08x-%08x-%u", target, caller, index);
                    const std::string base = p->snapshot_root + "/" + stem;
                    const auto* ram = sys.memory.ram();
                    if (!metadata_only) {
                        std::ofstream image(base + ".ram", std::ios::binary);
                        image.write(reinterpret_cast<const char*>(ram), dream::mem::DcMemory::kRamSize);
                        image.close();
                        if (!image) throw std::runtime_error("UNI probe: failed to write post-call RAM image");
                        std::ofstream context(base + ".cpu.bin", std::ios::binary);
                        context.write(reinterpret_cast<const char*>(&returned), sizeof returned);
                        context.close();
                        if (!context) throw std::runtime_error("UNI probe: failed to write post-call CPU context");
                    }
                    const auto guard_read = [ram](std::uint32_t address, std::uint32_t& value) {
                        if ((address & 0xE0000000u) == 0xE0000000u ||
                            (address & 0x1C000000u) != 0x0C000000u ||
                            (address & 0xFFFFFFu) > dream::mem::DcMemory::kRamSize - 4u) return false;
                        std::memcpy(&value, ram + (address & 0xFFFFFFu), sizeof value);
                        return true;
                    };
                    const std::uint32_t post_sp = returned.r[15];
                    std::uint32_t frame_anchor = post_sp;
                    if (const char* anchor = std::getenv("KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR")) {
                        char* end = nullptr;
                        const auto value = std::strtoul(anchor, &end, 0);
                        if (end != anchor && *end == '\0') frame_anchor = static_cast<std::uint32_t>(value);
                    }
                    std::uint32_t frame_word = 0, actor = 0, actor_1500 = 0;
                    const bool frame_word_valid = guard_read(frame_anchor + 24u, frame_word);
                    const bool actor_valid = guard_read(frame_anchor + 132u, actor);
                    const bool actor_1500_valid = actor_valid && guard_read(actor + 1500u, actor_1500);
                    std::ofstream metadata(base + ".json");
                    metadata << "{\n  \"target\": " << target << ",\n  \"caller\": " << caller
                             << ",\n  \"return_pc_at_entry\": " << return_pc
                             << ",\n  \"frame\": " << sys.spg.frames()
                             << ",\n  \"cycles\": " << returned.cycles
                             << ",\n  \"post_sp\": " << post_sp
                             << ",\n  \"frame_anchor\": " << frame_anchor
                             << ",\n  \"sp24\": " << frame_word
                             << ",\n  \"sp24_valid\": " << (frame_word_valid ? "true" : "false")
                             << ",\n  \"guard_08000000\": " << ((frame_word & 0x08000000u) != 0u ? "true" : "false")
                             << ",\n  \"guard_02000000\": " << ((frame_word & 0x02000000u) != 0u ? "true" : "false")
                             << ",\n  \"actor\": " << actor
                             << ",\n  \"actor_valid\": " << (actor_valid ? "true" : "false")
                             << ",\n  \"actor_1500\": " << actor_1500
                             << ",\n  \"actor_1500_valid\": " << (actor_1500_valid ? "true" : "false")
                             << ",\n  \"post_r\": [";
                    for (unsigned i = 0; i < 16; ++i) metadata << (i ? ", " : "") << returned.r[i];
                    const std::string ram_name = metadata_only ? "" : std::string(stem) + ".ram";
                    const std::string cpu_name = metadata_only ? "" : std::string(stem) + ".cpu.bin";
                    metadata << "],\n  \"ram\": \"" << ram_name
                             << "\",\n  \"cpu\": \"" << cpu_name
                             << "\"\n}\n";
                    metadata.close();
                    if (!metadata) throw std::runtime_error("UNI probe: failed to write post-call metadata");
                }
                std::fprintf(p->file,
                    "{\"kind\":\"guest_call_return\",\"frame\":%llu,\"cycles\":%llu,"
                    "\"target\":%u,\"caller\":%u,\"return_pc_at_entry\":%u,\"post_sp\":%u,"
                    "\"snapshot\":\"%s\"}\n",
                    static_cast<unsigned long long>(sys.spg.frames()),
                    static_cast<unsigned long long>(returned.cycles), target, caller, return_pc,
                    returned.r[15], capture ? stem : "");
            };
        }
    }
    // Snapshot cadence and span are tunable: 0 bytes disables the snapshots, and a
    // smaller cadence trades trace size for more sampled states.
    if (const char* e = std::getenv("KOFXI_UNI_OBJECT_BYTES"))
        p->object_bytes = static_cast<std::uint32_t>(std::strtoul(e,nullptr,0));
    if (const char* e = std::getenv("KOFXI_UNI_OBJECT_EVERY")) {
        const auto v = std::strtoull(e,nullptr,0);
        if (v) p->snapshot_every = v;
    }
    const char* output = std::getenv("KOFXI_VERSUS_OUT");
    if (trace_only && (!output || !*output))
        throw std::runtime_error("UNI selector trace: missing versus output directory");
    const std::string root = trace_only ? output : dir;
    p->snapshot_root = root;
    if (const char* count = std::getenv("KOFXI_UNI_ENTRY_SNAPSHOT_COUNT"))
        p->entry_snapshot_count = static_cast<unsigned>(std::strtoul(count, nullptr, 0));
    if (const char* e = std::getenv("KOFXI_UNI_ENTRY_SNAPSHOT_PC")) {
        for (const char* cursor = e; *cursor;) {
            char* end = nullptr;
            const auto value = std::strtoul(cursor, &end, 0);
            if (end == cursor || value > 0xFFFFFFFFul)
                throw std::runtime_error("UNI probe: invalid KOFXI_UNI_ENTRY_SNAPSHOT_PC");
            p->entry_snapshot_pcs.push_back(static_cast<std::uint32_t>(value));
            cursor = *end == ',' ? end + 1 : end;
            if (*end && *end != ',')
                throw std::runtime_error("UNI probe: expected comma in entry snapshot PCs");
        }
    }
    p->action_selector_trace = action_selector_trace;
    p->scene_dispatch_trace = std::getenv("KOFXI_SCENE_DISPATCH_TRACE") != nullptr;
    p->clock_trace = std::getenv("KOFXI_UNI_CLOCK_TRACE") != nullptr;
    p->sec4_trace = std::getenv("KOFXI_UNI_SEC4_TRACE") != nullptr;
    p->anim_trace = std::getenv("KOFXI_UNI_ANIM_TRACE") != nullptr;
    p->selector_trace = std::getenv("KOFXI_UNI_SELECTOR_TRACE") != nullptr;
    p->extra_index_trace = std::getenv("KOFXI_UNI_SEC10_INDEX_TRACE") != nullptr ||
                           std::getenv("KOFXI_UNI_EXTRA_INDEX_TRACE") != nullptr;
    // The scene dispatch is observed through the write hook.  Emitted code uses the direct
    // main-RAM path, which skips that hook, so the fast pointer is disabled for this run: a
    // scene store that is not observed would be invisible rather than absent.
    if (p->scene_dispatch_trace || p->extra_index_trace)
        sys.memory.set_fast_main_ram(nullptr);
    // KOFXI_UNI_READ_RANGE="lo:hi" (guest hex, e.g. 8c154f00:8c154f80): log every main-RAM read
    // inside the range with its PC. Bounds are normalised to RAM offsets because the observer
    // compares against addr & 0xFFFFFF. Emitted code uses the direct main-RAM path, which skips
    // the observable read hooks, so the fast pointer is disabled for this run: an unobserved read
    // would be invisible rather than absent.
    if (const char* range = std::getenv("KOFXI_UNI_READ_RANGE")) {
        char* end = nullptr;
        const auto lo = static_cast<std::uint32_t>(std::strtoul(range, &end, 16));
        if (!end || *end != ':')
            throw std::runtime_error("UNI probe: invalid KOFXI_UNI_READ_RANGE");
        const auto hi = static_cast<std::uint32_t>(std::strtoul(end + 1, &end, 16));
        if ((hi & 0xFFFFFFu) <= (lo & 0xFFFFFFu))
            throw std::runtime_error("UNI probe: empty KOFXI_UNI_READ_RANGE");
        p->read_lo = lo & 0xFFFFFFu;
        p->read_hi = hi & 0xFFFFFFu;
        sys.memory.set_fast_main_ram(nullptr);
    }
    p->relative = trace_only || std::getenv("KOFXI_UNI_RELATIVE") != nullptr;
    const bool calls_only = std::getenv("KOFXI_UNI_CALLS_ONLY") != nullptr;
    if (p->relative && !calls_only && !kofxi_versus_active())
        throw std::runtime_error("UNI probe: relative window requires versus");
    if (trace_only) {
        p->first = 0;
        p->last = ~std::uint64_t{0};
    } else {
        std::ifstream limits(root + "/window.txt");
        if (!(limits >> p->first >> p->last) || p->last <= p->first)
            throw std::runtime_error("UNI probe: invalid window.txt");
    }
    // Sec1/2/3 se observan igual que las demas: sus contratos de payload
    // (Sec2 con cuatro bloques, Sec3 con doce subtablas) solo se pueden cerrar
    // con lecturas en runtime.
    const unsigned section_ids[] = {1u, 2u, 3u, 4u, 5u, 10u, 11u, 19u};
    if (!trace_only) for (const unsigned id : section_ids) {
        std::ifstream input(root + "/sec" + std::to_string(id) + ".bin", std::ios::binary);
        if (!input) throw std::runtime_error("UNI probe: missing section file");
        Section s{id, std::vector<unsigned char>(std::istreambuf_iterator<char>(input), {}), {}};
        if (s.bytes.size() < 16 || s.bytes.size() > dream::mem::DcMemory::kRamSize)
            throw std::runtime_error("UNI probe: invalid section length");
        unsigned best = 0;
        for (std::size_t pos = 0; pos+16 <= std::min(s.bytes.size(),std::size_t{4096}); pos += 16) {
            bool seen[256]{};
            unsigned distinct = 0;
            for (unsigned i = 0; i < 16; ++i) {
                auto b = s.bytes[pos+i];
                if (!seen[b]) { seen[b] = true; ++distinct; }
            }
            if (distinct > best) { best = distinct; s.signature_offset = pos; }
        }
        p->sections.push_back(std::move(s));
    }
    const auto event_path = root + (trace_only ? "/action-selector-trace.ndjson" : "/events.ndjson");
    p->file = std::fopen(event_path.c_str(), "w");
    if (!p->file) throw std::runtime_error("UNI probe: cannot open event log");
    if (std::getenv("KOFXI_UNI_CALLS_ONLY")) {
        const char* targets = std::getenv("KOFXI_UNI_TRACE_CALLS");
        if (!targets || !*targets) throw std::runtime_error("UNI calls-only probe requires trace targets");
        std::fprintf(p->file, "{\"kind\":\"header\",\"sampling\":\"guest-call-hook\",\"scope\":\"all-session-direct-and-indirect-calls\"}\n");
        std::fprintf(stderr, "UNI probe: calls only, all-session trace, no scheduler/read/write observers\n");
        return;
    }
    if (trace_only && p->read_hi > p->read_lo) {
        sys.memory.on_ram_read = [p, &sys](std::uint32_t addr, std::uint64_t value,
                                           unsigned size) {
            const auto offset = addr & 0xFFFFFFu;
            if (offset < p->read_lo || offset >= p->read_hi) return;
            std::fprintf(p->file,
                "{\"kind\":\"read_range\",\"frame\":%llu,\"pc\":%u,"
                "\"address\":%u,\"size\":%u,\"value\":%llu}\n",
                static_cast<unsigned long long>(sys.spg.frames()),
                sys.memory.read_instruction_pc, addr, size,
                static_cast<unsigned long long>(value));
        };
    }
    // The overrides record their entries through kofxi_uni_probe_note_entry from now on.
    active_probe = p.get();
    active_system = &sys;
    std::fprintf(p->file, "{\"kind\":\"header\",\"pc_kind\":\"context-last-call-or-poll\","
        "\"sampling\":\"scheduler-on-frame-change\",\"read_pc\":\"exact-when-tagged-otherwise-zero\",\"read_limit\":200000}\n");
    if (p->selector_trace) {
        selector_trace_file = p->file;
        selector_trace_system = &sys;
        kofxi_scene_selector_trace = note_scene_selector;
    }
    if (p->anim_trace) {
        anim_trace_file = p->file;
        anim_trace_system = &sys;
        kofxi_anim_load_trace = note_anim_load;
    }
    if (p->sec4_trace) {
        // La traza vive en una funcion libre: el puntero es global y no puede
        // capturar el estado de la sonda.
        sec4_trace_file = p->file;
        sec4_trace_system = &sys;
        kofxi_sec4_lookup_trace = note_sec4_lookup;
    }
    if (!trace_only) {
    p->timer = sys.sched.add("kofxi-uni-probe", [p, &sys](std::uint64_t, std::uint64_t) {
        const auto frame = sys.spg.frames();
        // Con el muestreo del reloj la ventana es la de observacion; el reloj
        // se sigue aunque la ventana se agote, asi que su disparador es el frame
        // absoluto y no el relativo a la pelea.
        const auto window_frame = (p->relative && !p->clock_trace) ?
            (kofxi_versus_ready() ? frame - kofxi_versus_origin() : ~0ull) : frame;
        const auto* ram = sys.memory.ram();
        if (frame != p->previous_frame) {
            p->previous_frame = frame;
            // El reloj de ronda (0x8C27CB78) y su flag de fin por tiempo (bit 0x40000
            // de 0x8C35BF24) se muestrean por frame: son la unica forma de ver SI el
            // arranque de ronda inicializa el reloj y cuando lo hace, incluso antes
            // de que exista una pelea.
            if (p->clock_trace) {  // sin filtro de ventana: el arranque importa
                const auto clock = word(ram, 0x8C000000u, 0x27CB78u, 2u);
                const auto flags = word(ram, 0x8C000000u, 0x35BF24u, 4u);
                // El estado de los luchadores vivos: con el actionID y el
                // descriptor, para ver quien esta haciendo que en la escena 771
                // la ronda no arranca.
                std::string fighters;
                // Los luchadores vivos: el criterio del arnés (que ya sabe
                // distinguir a los dos lados y el punto activo del equipo).
                // El arnés expone el luchador vivo por lado; aqui se reimplementa
                // su criterio (descriptor con el bit de rol, lado y punto activo)
                // porque la sonda no enlaza contra el modulo del arnés.
                // La tabla de objetos viva: se recorren los doce punteros y se
                // publica cada luchador con su descriptor, sin filtrar por lado
                // (el filtro del arnés depende del punto activo del equipo, que
                // cambia durante la entrada).
                for (unsigned i = 0; i < 12; ++i) {
                    const auto ptr = word(ram, 0x8C217FD0u, 4u * i, 4u);
                    if ((ptr & 0xFF000000u) != 0x8C000000u) continue;
                    const auto base = ptr & 0xFFFFFFu;
                    if (base + 0x500u > 0x1000000u) continue;
                    const auto descriptor = word(ram, base, 0xDCu, 4u);
                    char buf[160];
                    std::snprintf(buf, sizeof buf,
                        "%s{\"actionID\":%u,\"char\":%u,\"descriptor\":0x%X,\"anim\":0x%X,"
                        "\"frame_word\":%u,\"cursor\":0x%X,\"x\":%d}",
                        fighters.empty() ? "" : ",", word(ram, base, 0x1A4u, 2u),
                        word(ram, base, 0x1A2u, 1u), descriptor,
                        word(ram, base, 0x200u, 4u), word(ram, base, 0x2A4u, 2u),
                        word(ram, base, 0x3F8u, 4u),
                        static_cast<int>(static_cast<std::int16_t>(word(ram, base, 0u, 2u))));
                    fighters += buf;
                }
                // Las tablas por personaje: la de clases (0x8C35B1FC), la de
                // parametros de combate (0x8C35B21C) y la de Sec4 (0x8C35B238).
                // Una vacia explica por que un personaje no carga animaciones.
                std::string tables;
                for (unsigned row = 0; row < 8u; ++row) {
                    char buf[128];
                    std::snprintf(buf, sizeof buf,
                        "%s{\"row\":%u,\"class\":%u,\"param\":%u,\"sec4\":%u}",
                        tables.empty() ? "" : ",", row,
                        word(ram, 0x8C000000u, 0x35B1FCu + row * 0x98u, 4u),
                        word(ram, 0x8C000000u, 0x35B21Cu + row * 0x98u, 4u),
                        word(ram, 0x8C000000u, 0x35B238u + row * 0x98u, 4u));
                    tables += buf;
                }
                std::fprintf(p->file, "{\"kind\":\"clock_sample\",\"frame\":%llu,\"fight_frame\":%lld,"
                    "\"clock_real\":%u,\"timeover\":%u,\"scene\":%u,\"sel_phase\":%u,\"order_phase\":%u,"
                    "\"tables\":[%s],\"fighters\":[%s]}\n",
                    (unsigned long long)frame,
                    (long long)(p->relative && !p->clock_trace ?
                        (kofxi_versus_ready() ? frame - kofxi_versus_origin() : -1) : frame),
                    clock, (flags >> 18) & 1u,
                    word(ram, 0x8C000000u, 0x27CB64u, 2u),
                    word(ram, 0x8C000000u, 0x18F184u, 1u),
                    word(ram, 0x8C000000u, 0x18F1FEu, 1u), tables.c_str(), fighters.c_str());
            }
            const bool in_window = window_frame >= p->first && window_frame <= p->last;
            const bool snapshot_due = in_window && p->object_bytes &&
                (p->samples % p->snapshot_every) == 0;
            // Map each section on the exact frame of every whole-object snapshot.
            // Periodic mappings remain useful between snapshots for read tracing.
            if (frame != 0 && (frame % 120 == 0 || snapshot_due)) {
                for (auto& s : p->sections) {
                    s.bases.clear();
                    const auto* end = ram + dream::mem::DcMemory::kRamSize;
                    const auto* cursor = ram;
                    while (cursor < end) {
                        const auto signature = s.bytes.begin()+static_cast<std::ptrdiff_t>(s.signature_offset);
                        const auto* found = std::search(cursor, end, signature, signature+16);
                        if (found == end) break;
                        const auto candidate = static_cast<std::size_t>(found-ram);
                        if (candidate >= s.signature_offset &&
                            dream::mem::DcMemory::kRamSize-(candidate-s.signature_offset) >= s.bytes.size() &&
                            std::memcmp(ram+candidate-s.signature_offset, s.bytes.data(), s.bytes.size()) == 0) {
                            const auto base = static_cast<std::uint32_t>(candidate-s.signature_offset);
                            s.bases.push_back(base);
                            std::fprintf(p->file, "{\"kind\":\"mapping\",\"frame\":%llu,"
                                "\"section\":%u,\"ram_offset\":%u,\"length\":%zu,\"match\":\"full-bytes\"}\n",
                                (unsigned long long)frame, s.id, base, s.bytes.size());
                        }
                        cursor = found+1;
                    }
                }
            }
            if (in_window) {
                std::fprintf(p->file, "{\"kind\":\"sample\",\"frame\":%llu,\"cycles\":%llu,\"players\":[",
                    (unsigned long long)frame, (unsigned long long)sys.ctx.cycles);
                active_players(p->file,ram); std::fprintf(p->file, "]}\n");
                if (snapshot_due)
                    object_snapshots(p->file,ram,frame,p->object_bytes);
                ++p->samples;
                std::fflush(p->file);
            }
        }
        // El muestreo del reloj tiene que seguir vivo aunque la ventana de
        // observaciones se agote: es lo que permite ver el arranque de ronda
        // (que ocurre en la fase de selección, antes de que exista pelea).
        if (p->clock_trace || (p->relative && !kofxi_versus_ready()) ||
            window_frame <= p->last)
            sys.sched.request(p->timer, 200000);
        else {
            sys.memory.on_ram_read = {};
            sys.memory.on_ram_write = {};
            std::fflush(p->file);
        }
    });
    sys.sched.request(p->timer, 200000);
    sys.memory.on_ram_read = [p, &sys](std::uint32_t addr, std::uint64_t value, unsigned size) {
        const auto frame = sys.spg.frames();
        if (p->relative && !kofxi_versus_ready()) return;
        const auto window_frame = p->relative ? frame - kofxi_versus_origin() : frame;
        if (window_frame < p->first || window_frame > p->last || p->reads >= 200000) return;
        const auto offset = addr & 0xFFFFFFu;
        if (p->read_hi > p->read_lo && offset >= p->read_lo && offset < p->read_hi) {
            if (p->range_reads < 200000) {
                ++p->range_reads;
                std::fprintf(p->file, "{\"kind\":\"read_range\",\"seq\":%llu,\"frame\":%llu,"
                    "\"read_pc\":%u,\"ctx_pc\":%u,\"pr\":%u,\"address\":%u,\"size\":%u,\"value\":%llu,"
                    "\"r4\":%u,\"r5\":%u,\"r6\":%u,\"r7\":%u}\n",
                    (unsigned long long)++p->sequence,(unsigned long long)frame,
                    sys.memory.read_instruction_pc, sys.ctx.pc, sys.ctx.pr, addr, size,
                    (unsigned long long)value, sys.ctx.r[4], sys.ctx.r[5], sys.ctx.r[6], sys.ctx.r[7]);
                std::fflush(p->file);
            }
            return;
        }
        for (const auto& s : p->sections) for (auto base : s.bases) {
            if (offset < base || static_cast<std::uint64_t>(offset)+size > base+s.bytes.size()) continue;
            if (sys.memory.read_instruction_pc == 0x8C082DB6u) {
                const auto sp = sys.ctx.r[15];
                if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u-0x58u) {
                    const auto* ram = sys.memory.ram();
                    std::fprintf(p->file, "{\"kind\":\"decoder_args\",\"frame\":%llu,"
                        "\"pc\":%u,\"record_address\":%u,\"section_offset\":%u,\"sp\":%u,"
                        "\"state\":%u,\"section10\":%u,\"descriptors\":%u,\"arg4\":%u,"
                        "\"boxes\":%u,\"extras\":%u,\"object\":%u}\n",
                        (unsigned long long)frame, sys.memory.read_instruction_pc, addr, offset-base, sp,
                        word(ram,sp,0x44,4),word(ram,sp,0x40,4),word(ram,sp,0x3C,4),
                        word(ram,sp,0x38,4),word(ram,sp,0x4C,4),word(ram,sp,0x50,4),word(ram,sp,0x54,4));
                }
            }
            std::fprintf(p->file, "{\"kind\":\"read\",\"seq\":%llu,\"frame\":%llu,"
                "\"cycles\":%llu,\"pc_context\":%u,\"read_pc\":%u,\"pr\":%u,\"address\":%u,"
                "\"size\":%u,\"value\":%llu,\"section\":%u,\"section_offset\":%u,"
                "\"r4\":%u,\"r5\":%u,\"r6\":%u,\"r7\":%u,\"players\":[",
                (unsigned long long)++p->sequence, (unsigned long long)frame,
                (unsigned long long)sys.ctx.cycles, sys.ctx.pc, sys.memory.read_instruction_pc, sys.ctx.pr, addr,
                size, (unsigned long long)value, s.id, offset-base,
                sys.ctx.r[4],sys.ctx.r[5],sys.ctx.r[6],sys.ctx.r[7]);
            active_players(p->file,sys.memory.ram()); std::fprintf(p->file,"]}\n");
            if (++p->reads == 200000) std::fprintf(p->file,"{\"kind\":\"truncated\",\"reason\":\"read-limit\"}\n");
            return;
        }
    };
    }
    sys.memory.on_ram_write = [p, &sys](std::uint32_t addr, std::uint64_t value, unsigned size) {
        const auto frame = sys.spg.frames();
        if (p->relative && !kofxi_versus_ready()) return;
        const auto window_frame = p->relative ? frame - kofxi_versus_origin() : frame;
        if (window_frame < p->first || window_frame > p->last) return;
        const auto* ram = sys.memory.ram();
        const auto offset = addr & 0xFFFFFFu;
        const auto store_pc=sys.memory.write_instruction_pc;
        if (p->write_trace && size >= 4u) {
            if (p->writes < 200000u) {
                ++p->writes;
                std::fprintf(p->file, "{\"kind\":\"write\",\"frame\":%llu,\"fight_frame\":%llu,"
                    "\"pc\":%u,\"address\":%u,\"size\":%u,\"value\":%llu}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(window_frame),
                    store_pc, addr, size, static_cast<unsigned long long>(value));
            } else if (p->writes == 200000u) {
                ++p->writes;
                std::fprintf(p->file, "{\"kind\":\"truncated\",\"reason\":\"write-limit\"}\n");
            }
        }
        if (p->extra_index_trace && store_pc == 0x8C083028u && size == 1u) {
            const auto sp = sys.ctx.r[15];
            const auto cursor = (sp >> 24) == 0x8Cu ? word(ram, sp, 52u, 4u) : 0u;
            const auto state = (sp >> 24) == 0x8Cu ? word(ram, sp, 68u, 4u) : 0u;
            const auto flags = (state >> 24) == 0x8Cu ? word(ram, state, 8u, 4u) : 0u;
            const auto record = addr >= 24u ? addr - 24u : 0u;
            const auto active = (record >> 24) == 0x8Cu ? word(ram, record, 17u, 1u) : 0u;
            std::fprintf(p->file, "{\"kind\":\"sec10_index\",\"frame\":%llu,"
                "\"fight_frame\":%llu,\"cycles\":%llu,\"pc\":%u,"
                "\"index\":%u,\"record\":%u,\"cursor\":%u,\"r5\":%u,"
                "\"active\":%u,\"state_flags\":%u,\"table\":\"%s\"}\n",
                static_cast<unsigned long long>(frame),
                static_cast<unsigned long long>(window_frame),
                static_cast<unsigned long long>(sys.ctx.cycles), store_pc,
                static_cast<unsigned>(value), record, cursor, sys.ctx.r[5],
                active, flags, (flags & 0x180u) ? "sec10" : "extra");
        }
        // En el fallback 0x8C080764, sp+6 guarda las banderas que eligen la
        // ruta del matcher y sp+3 el indice de tabla (0x8C07FEDA). Se registran
        // por actor para separar las ramas bit 1 / bit 2 / resto.
        if (p->state_index_trace &&
            ((store_pc == 0x8C080786u && size == 2u) ||
             (store_pc == 0x8C08078Eu && size == 1u))) {
            const auto sp = sys.ctx.r[15];
            if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u - 0x10u) {
                std::fprintf(p->file, "{\"kind\":\"fallback_flags\",\"frame\":%llu,"
                    "\"fight_frame\":%llu,\"cycles\":%llu,\"pc\":%u,\"actor\":%u,"
                    "\"value\":%u,\"width\":%u}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(window_frame),
                    static_cast<unsigned long long>(sys.ctx.cycles), store_pc,
                    word(ram, sp, 8u, 4u), static_cast<unsigned>(value), size);
            }
        }
        // `0x8C06E498` escribe sp+40 y `0x8C06E854` escribe sp+20: son los indices
        // que seleccionan la tabla de despacho 0x8C12950C. Se registran para atribuir
        // la transicion de estado por lado sin depender de actor+139.
        if (p->state_index_trace && size == 1u &&
            (store_pc == 0x8C06E498u || store_pc == 0x8C06E854u)) {
            const auto sp = sys.ctx.r[15];
            const unsigned expected = store_pc == 0x8C06E498u ? 40u : 20u;
            if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u - 0x40u &&
                addr == sp + expected) {
                // Solo 0x8C06E498 tiene el layout verificado (sp+30 = base del
                // record, sp+34 = record, seleccion en base+240). La ruta
                // 0x8C06E854 usa otros offsets; sus campos no se etiquetan como
                // record/seleccion hasta mapearla.
                const bool path_sp40 = store_pc == 0x8C06E498u;
                const auto record = path_sp40 ? word(ram, sp, 0x34u, 4u) : 0u;
                const auto selection_base = path_sp40 ? word(ram, sp, 0x30u, 4u) : 0u;
                const bool selection_valid = path_sp40 &&
                    (selection_base & 0xFF000000u) == 0x8C000000u &&
                    (selection_base & 0xFFFFFFu) <= 0x1000000u - 0x100u;
                std::fprintf(p->file, "{\"kind\":\"state_index_write\",\"frame\":%llu,"
                    "\"fight_frame\":%llu,\"cycles\":%llu,\"pc\":%u,\"sp\":%u,"
                    "\"layout\":\"%s\",\"index\":%u,\"w18\":%u,\"w20\":%u,\"w30\":%u,"
                    "\"w34\":%u,\"w38\":%u,\"record\":%u,\"selection_base\":%u,"
                    "\"selection_valid\":%s,\"selection\":%u}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(window_frame),
                    static_cast<unsigned long long>(sys.ctx.cycles), store_pc, sp,
                    path_sp40 ? "sp40" : "sp20",
                    static_cast<unsigned>(value & 0xFFu),
                    word(ram, sp, 0x18u, 4u), word(ram, sp, 0x20u, 4u),
                    selection_base, record,
                    word(ram, sp, 0x38u, 4u), record, selection_base,
                    selection_valid ? "true" : "false",
                    selection_valid ? word(ram, selection_base, 240u, 2u) : 0u);
            }
        }
        // `selection_base+240` es el action ID que consume el despacho de
        // 0x8C06E406. Se calcula por actor con la misma cadena que el juego:
        // descriptor = actor+0xDC, record = table[bank*504+slot*4],
        // selection_base = record+16.
        if (p->state_index_trace && size > 0u && size <= 4u) {
            struct ActionIdHit { std::uint32_t object, descriptor, record; unsigned aliases; };
            std::map<std::uint32_t, ActionIdHit> hits;
            for (unsigned index = 0u; index < 12u; ++index) {
                const auto object = word(ram, 0x8C217FD0u, index * 4u, 4u);
                if ((object & 0xFF000000u) != 0x8C000000u) continue;
                const auto descriptor = word(ram, object, 0xDCu, 4u);
                const auto bank = (descriptor & 12u) >> 2;
                const auto slot = (descriptor & 48u) >> 4;
                const auto record = word(ram, 0x8C27CC0Cu, bank * 504u + slot * 4u, 4u);
                if ((record & 0xFF000000u) != 0x8C000000u) continue;
                const auto selection_base = word(ram, record, 16u, 4u);
                if ((selection_base & 0xFF000000u) != 0x8C000000u) continue;
                const auto field = (selection_base & 0xFFFFFFu) + 240u;
                if (offset >= field + 2u || static_cast<std::uint64_t>(offset) + size <= field)
                    continue;
                // Varios slots pueden ser aliases del mismo objeto/registro y
                // resolver al mismo selection_base. Un store se registra una vez.
                auto& hit = hits[selection_base];
                if (hit.aliases++ == 0u) {
                    hit.object = object;
                    hit.descriptor = descriptor;
                    hit.record = record;
                }
            }
            for (const auto& item : hits) {
                const auto selection_base = item.first;
                const auto& hit = item.second;
                const auto field = (selection_base & 0xFFFFFFu) + 240u;
                const auto old_value = word(ram, 0x8C000000u, field, 2u);
                auto new_value = old_value;
                for (unsigned byte = 0u; byte < size; ++byte) {
                    const auto at = static_cast<std::uint64_t>(offset) + byte;
                    if (at < field || at >= field + 2u) continue;
                    const auto shift = static_cast<unsigned>((at - field) * 8u);
                    new_value = (new_value & ~(0xFFu << shift)) |
                        (static_cast<std::uint32_t>((value >> (byte * 8u)) & 0xFFu) << shift);
                }
                if (new_value == old_value) continue;
                std::fprintf(p->file, "{\"kind\":\"action_id_write\",\"frame\":%llu,"
                    "\"fight_frame\":%llu,\"cycles\":%llu,\"pc\":%u,\"object\":%u,"
                    "\"descriptor\":%u,\"record\":%u,\"selection_base\":%u,"
                    "\"old_value\":%u,\"new_value\":%u,\"store_size\":%u,"
                    "\"aliases\":%u}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(window_frame),
                    static_cast<unsigned long long>(sys.ctx.cycles), store_pc, hit.object,
                    hit.descriptor, hit.record, selection_base, old_value, new_value, size,
                    hit.aliases);
            }
        }
        if (p->scene_dispatch_trace) {
            const char* event = nullptr;
            if (store_pc == 0x8C0CD9C4u && size == 4u) event = "scene_dispatch_entry";
            if (store_pc == 0x8C0CDA06u && size == 2u) event = "scene_dispatch_selector";
            if (store_pc == 0x8C079B42u && size == 4u) event = "task_callback_register";
            if (store_pc == 0x8C079B5Au && size == 4u) event = "task_callback_restore";
            if (store_pc == 0x8C0D1D60u && size == 4u) event = "scene_continuation_entry";
            if (store_pc == 0x8C0950DAu && size == 2u) event = "scene_previous_store";
            if (store_pc == 0x8C0950E0u && size == 2u) event = "scene_current_store";
            if (store_pc == 0x8C0950E6u && size == 1u) event = "scene_gate_clear";
            if (store_pc == 0x8C031F24u && size == 4u) event = "request_enqueue_ready";
            if (store_pc == 0x8C04B3D4u && size == 4u) event = "request_consumer_entry";
            if (store_pc == 0x8C0557BCu && size == 1u) event = "request_packet_opcode_store";
            if (store_pc == 0x8C0557D0u && size == 4u) event = "request_pending_decrement";
            if (store_pc == 0x8C05567Cu && size == 4u) event = "request_sender_entry";
            if (store_pc == 0x8C0556D8u && size == 4u) event = "request_send_counter_store";
            if (store_pc == 0x8C0556F0u && size == 4u) event = "request_completion_entry";
            if (store_pc == 0x8C055716u && size == 4u) event = "request_completion_counter_store";
            if (store_pc == 0x8C055742u && size == 4u) event = "request_output_count_clear";
            if (event) {
                const auto system = word(ram, 0x8C13E044u, 0u, 4u);
                const bool system_valid = (system & 0xFF000000u) == 0x8C000000u &&
                    (system & 0xFFFFFFu) <= 0xFFFFD0u;
                const auto entry = store_pc == 0x8C031F24u ? sys.ctx.r[12] :
                    store_pc == 0x8C0557BCu ? sys.ctx.r[13] : 0u;
                const bool entry_valid = (entry & 0xFF000000u) == 0x8C000000u &&
                    (entry & 0xFFFFFFu) <= 0xFFFFF4u;
                std::fprintf(p->file, "{\"kind\":\"%s\",\"frame\":%llu,"
                    "\"cycles\":%llu,\"pc\":%u,\"caller_return\":%u,"
                    "\"address\":%u,\"width_bytes\":%u,\"value\":%u,"
                    "\"r4\":%u,\"r5\":%u,\"sp\":%u,\"scene_word\":%u,"
                    "\"system\":%u,\"system_valid\":%s,\"output_count_before_store\":%u,"
                    "\"pending_before_store\":%u,\"entry\":%u,\"entry_valid\":%s,\"opcode\":%u}\n",
                    event, (unsigned long long)frame, (unsigned long long)sys.ctx.cycles,
                    store_pc, sys.ctx.pr, addr, size, static_cast<unsigned>(value),
                    sys.ctx.r[4], sys.ctx.r[5], sys.ctx.r[15], word(ram,0x8C27CB64u,0u,2u),
                    system, system_valid ? "true" : "false",
                    system_valid ? word(ram, system, 12u, 4u) : 0u,
                    system_valid ? word(ram, system, 24u, 4u) : 0u,
                    entry, entry_valid ? "true" : "false", entry_valid ? word(ram, entry, 8u, 4u) : 0u);
            }
        }
        if (p->team_resource_trace && size > 0u && size <= 8u) {
            for (unsigned side = 0u; side < 2u; ++side) {
                const auto team = 0x8C27CBA4u + side * 0x1F8u;
                for (const auto relative : p->team_resource_offsets) {
                    const auto field = (team & 0xFFFFFFu) + relative;
                    if (offset >= field + 4u || static_cast<std::uint64_t>(offset) + size <= field)
                        continue;
                    const auto old_value = word(ram, team, relative, 4u);
                    auto new_value = old_value;
                    for (unsigned byte = 0u; byte < size; ++byte) {
                        const auto at = static_cast<std::uint64_t>(offset) + byte;
                        if (at < field || at >= field + 4u) continue;
                        const auto shift = static_cast<unsigned>((at - field) * 8u);
                        new_value = (new_value & ~(0xFFu << shift)) |
                            (static_cast<std::uint32_t>((value >> (byte * 8u)) & 0xFFu) << shift);
                    }
                    std::fprintf(p->file, "{\"kind\":\"team_resource_write\",\"frame\":%llu,"
                        "\"fight_frame\":%llu,\"cycles\":%llu,\"side\":%u,"
                        "\"field_offset\":%u,\"store_address\":%u,\"store_size\":%u,"
                        "\"old_value\":%u,\"new_value\":%u,\"pc\":%u}\n",
                        static_cast<unsigned long long>(frame),
                        static_cast<unsigned long long>(window_frame),
                        static_cast<unsigned long long>(sys.ctx.cycles), side + 1u,
                        relative, addr, size, old_value, new_value, store_pc);
                }
            }
        }
        if (!p->watch_words.empty() && size > 0u && size <= 8u) {
            for (const auto watched : p->watch_words) {
                const auto field = watched & 0xFFFFFFu;
                if (offset >= field + 4u || static_cast<std::uint64_t>(offset) + size <= field)
                    continue;
                auto new_value = word(ram, 0x8C000000u, field, 4u);
                const auto old_value = new_value;
                for (unsigned byte = 0u; byte < size; ++byte) {
                    const auto at = static_cast<std::uint64_t>(offset) + byte;
                    if (at < field || at >= field + 4u) continue;
                    const auto shift = static_cast<unsigned>((at - field) * 8u);
                    new_value = (new_value & ~(0xFFu << shift)) |
                        (static_cast<std::uint32_t>((value >> (byte * 8u)) & 0xFFu) << shift);
                }
                if (new_value == old_value) continue;      // solo los cambios: una reescritura no informa
                std::fprintf(p->file, "{\"kind\":\"watch_word_write\",\"frame\":%llu,"
                    "\"fight_frame\":%llu,\"cycles\":%llu,\"address\":%u,\"store_address\":%u,"
                    "\"store_size\":%u,\"old_value\":%u,\"new_value\":%u,\"pc\":%u,\"pr\":%u}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(window_frame),
                    static_cast<unsigned long long>(sys.ctx.cycles), watched, addr, size,
                    old_value, new_value, store_pc, sys.ctx.pr);
            }
        }
        if (p->object_trace_offset != 0xFFFFFFFFu && size > 0u && size <= 8u) {
            for (unsigned index = 0; index < 12; ++index) {
                const auto object = word(ram, 0x8C217FD0u, index * 4, 4);
                if ((object >> 24) != 0x8Cu) continue;
                const auto field = (object & 0xFFFFFFu) + p->object_trace_offset;
                if (field >= 0x1000000u || field < offset ||
                    field >= static_cast<std::uint64_t>(offset) + size) continue;
                const auto new_byte = static_cast<unsigned>((value >> ((field - offset) * 8u)) & 0xFFu);
                std::fprintf(p->file, "{\"kind\":\"live_object_byte_write\",\"frame\":%llu,"
                    "\"cycles\":%llu,\"scheduler_cycles\":%llu,"
                    "\"pc\":%u,\"object\":%u,\"field_offset\":%u,"
                    "\"store_size\":%u,\"old_value\":%u,\"new_value\":%u}\n",
                    static_cast<unsigned long long>(frame),
                    static_cast<unsigned long long>(sys.ctx.cycles),
                    static_cast<unsigned long long>(sys.sched.now()), store_pc, object,
                    p->object_trace_offset, size, ram[field], new_byte);
                break;
            }
        }
        snapshot_function_entry(*p, sys, frame, store_pc);
        if (p->action_selector_trace && size != 0u && size <= 8u) {
            for (const auto actor : p->selector_actors) {
                const auto field = ((actor & 0xFFFFFFu) + 0x48Cu) & 0xFFFFFFu;
                if (offset >= field + 4u ||
                    static_cast<std::uint64_t>(offset) + size <= field)
                    continue;
                const auto old_value = word(ram, actor, 0x48Cu, 4u);
                auto new_value = old_value;
                for (unsigned i = 0; i < size; ++i) {
                    const auto write_byte = static_cast<std::uint64_t>(offset) + i;
                    if (write_byte < field || write_byte >= field + 4u)
                        continue;
                    const auto shift = static_cast<unsigned>((write_byte - field) * 8u);
                    const auto byte_mask = 0xFFu << shift;
                    new_value = (new_value & ~byte_mask) |
                        (static_cast<std::uint32_t>((value >> (i * 8u)) & 0xFFu) << shift);
                }
                std::fprintf(p->file, "{\"kind\":\"action_state_flags_write\",\"frame\":%llu,"
                    "\"cycles\":%llu,\"actor\":%u,\"address\":%u,\"size\":%u,"
                    "\"old_value\":%u,\"new_value\":%u,\"pc\":%u,\"caller_return\":%u}\n",
                    (unsigned long long)frame, (unsigned long long)sys.ctx.cycles,
                    actor, addr, size, old_value, new_value, store_pc, sys.ctx.pr);
            }
            for (const auto actor : p->selector_actors) {
                for (const auto relative_field : {0x4B2u, 0x4CEu, 0x57Du}) {
                    const auto field = ((actor & 0xFFFFFFu) + relative_field) & 0xFFFFFFu;
                    if (offset >= field + 1u ||
                        static_cast<std::uint64_t>(offset) + size <= field)
                        continue;
                    const auto old_value = word(ram, actor, relative_field, 1u);
                    auto new_value = old_value;
                    for (unsigned i = 0; i < size; ++i) {
                        const auto write_byte = static_cast<std::uint64_t>(offset) + i;
                        if (write_byte != field)
                            continue;
                        new_value = static_cast<std::uint32_t>((value >> (i * 8u)) & 0xFFu);
                    }
                    std::fprintf(p->file, "{\"kind\":\"selector_actor_byte_write\",\"frame\":%llu,"
                        "\"cycles\":%llu,\"actor\":%u,\"field_offset\":%u,"
                        "\"address\":%u,\"size\":%u,\"old_value\":%u,"
                        "\"new_value\":%u,\"pc\":%u,\"caller_return\":%u}\n",
                        (unsigned long long)frame, (unsigned long long)sys.ctx.cycles,
                        actor, relative_field, addr, size, old_value, new_value,
                        store_pc, sys.ctx.pr);
                }
            }
        }
        // El indice que el selector va a usar se escribe en 0x8C3599C0 con `mov.b r1,@r3` en
        // 0x8C0A4460, dentro de 0x8C0A4410 y justo antes del `shll2` que indexa la tabla y del
        // `jsr` que llama al candidato. Dos detalles que costaron dos intentos: el actor esta en
        // `sp+16` (el prologo lo guarda ahi en 0x8C0A4414 y `r4` no se recarga hasta 0x8C0A446A),
        // y 0x8C0A43C0 es el mismo store pero en OTRA funcion.
        // Retorno de cada candidato: 0x8C0A4470 guarda el status que devolvio el candidato en
        // `mov.w r0,@(14,r15)`; el indice esta en sp+8 y el actor en sp+16. Con esto se mide que
        // valor devuelve el candidato que corta el recorrido, sin deducirlo del codigo.
        if (p->action_selector_trace && store_pc == 0x8C0A4470u && size == 2u) {
            const auto sp = sys.ctx.r[15];
            if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u - 0x18u) {
                std::fprintf(p->file, "{\"kind\":\"action_candidate_result\",\"frame\":%llu,"
                    "\"cycles\":%llu,\"actor\":%u,\"stored_index\":%u,\"status\":%u}\n",
                    (unsigned long long)frame, (unsigned long long)sys.ctx.cycles,
                    word(ram, sp, 0x10u, 4u), word(ram, sp, 0x8u, 4u),
                    static_cast<unsigned>(value & 0xFFFFu));
            }
        }
        if (p->action_selector_trace && store_pc == 0x8C0A4460u && size == 1u) {
            const auto actor = word(ram, sys.ctx.r[15], 0x10u, 4u);
            if ((actor & 0xFF000000u) == 0x8C000000u &&
                (actor & 0xFFFFFFu) <= dream::mem::DcMemory::kRamSize - 0x49Cu) {
                const auto action_flags = word(ram, actor, 0x494u, 4u);
                const auto state_offset = word(ram, 0x8C0A449Au, 0u, 2u);
                const auto state_flags = word(ram, actor, state_offset, 4u);
                const auto selector_mask = word(ram, 0x8C0A449Cu, 0u, 4u);
                const unsigned table_size = (action_flags & 1u) ? 6u :
                    ((state_flags & selector_mask) ? 8u : 21u);
                if (std::find(p->selector_actors.begin(), p->selector_actors.end(), actor) ==
                    p->selector_actors.end())
                    p->selector_actors.push_back(actor);
                std::fprintf(p->file, "{\"kind\":\"action_selector_entry\",\"frame\":%llu,"
                    "\"cycles\":%llu,\"actor\":%u,\"action_flags_494\":%u,"
                    "\"state_offset_449a\":%u,\"state_flags\":%u,"
                    "\"selector_mask_449c\":%u,\"candidate_table_size\":%u,"
                    "\"stored_index\":%u,\"store_addr\":%u,\"store_r1\":%u,\"store_r3\":%u,"
                    "\"caller_return\":%u}\n",
                    (unsigned long long)frame, (unsigned long long)sys.ctx.cycles,
                    actor, action_flags, state_offset, state_flags, selector_mask,
                    table_size, static_cast<unsigned>(value & 0xFFFFFFFFu), addr,
                    sys.ctx.r[1], sys.ctx.r[3], sys.ctx.pr);
            }
        }
        const auto stack_pointer=sys.ctx.r[15];
        if (store_pc>=0x8C0BD064u && store_pc<=0x8C0BD0FEu && size==2 &&
            addr==stack_pointer+2u && (stack_pointer>>24)==0x8Cu &&
            (stack_pointer&0xFFFFFFu)<=0x1000000u-0x18u) {
            std::fprintf(p->file,"{\"kind\":\"external_parameter_result\",\"frame\":%llu,"
                "\"pc\":%u,\"selector\":%u,\"record_index\":%u,\"field_index\":%u,"
                "\"record_address\":%u,\"value_u16\":%u,\"caller_return\":%u}\n",
                (unsigned long long)frame,store_pc,word(ram,stack_pointer,0x12,2),
                word(ram,stack_pointer,0x10,2),word(ram,stack_pointer,0xF,1),
                word(ram,stack_pointer,8,4),static_cast<unsigned>(value&0xFFFFu),
                word(ram,stack_pointer,0x14,4));
        }
        if (sys.memory.write_instruction_pc == 0x8C0B476Cu ||
            sys.memory.write_instruction_pc == 0x8C0B4D10u) {
            const bool queued=sys.memory.write_instruction_pc==0x8C0B4D10u;
            const auto sp=sys.ctx.r[15];
            const bool stack_valid=(sp>>24)==0x8Cu && (sp&0xFFFFFFu)<=0x1000000u-0x18u;
            const auto a=queued ? (stack_valid ? word(ram,sp,0x14,4) : 0u) : sys.ctx.r[4];
            const auto b=queued ? (stack_valid ? word(ram,sp,0x10,4) : 0u) : sys.ctx.r[5];
            if ((a>>24)==0x8Cu && (b>>24)==0x8Cu &&
                (a&0xFFFFFFu)<=0x1000000u-10u && (b&0xFFFFFFu)<=0x1000000u-10u) {
                std::fprintf(p->file,"{\"kind\":\"%s\",\"frame\":%llu,"
                    "\"pc\":%u,\"pr\":%u,\"box1\":%u,\"box2\":%u,\"box1_bytes\":\"",
                    queued ? "collision_queue_args" : "collision_callback_args",
                    (unsigned long long)frame,sys.memory.write_instruction_pc,sys.ctx.pr,a,b);
                for (unsigned j=0;j<10;++j) std::fprintf(p->file,"%02x",ram[(a&0xFFFFFFu)+j]);
                std::fprintf(p->file,"\",\"box2_bytes\":\"");
                for (unsigned j=0;j<10;++j) std::fprintf(p->file,"%02x",ram[(b&0xFFFFFFu)+j]);
                std::fprintf(p->file,"\",\"players\":[");
                active_players(p->file,ram); std::fprintf(p->file,"]}\n");
            }
        }
        if (offset<0x27CB54u+0x1F8u+0x150u+2u*0x20u+12u &&
            static_cast<std::uint64_t>(offset)+size>0x27CB54u+0x154u)
        for (unsigned side=0;side<2;++side) for (unsigned slot=0;slot<3;++slot) {
            const auto extra=0x27CB54u+side*0x1F8u+0x150u+slot*0x20u;
            const unsigned fields[]={4,8,10};
            const char* names[]={"health","stun","guard"};
            for (unsigned field=0;field<3;++field) {
                const auto target=extra+fields[field];
                if (offset>=target+2 || static_cast<std::uint64_t>(offset)+size<=target) continue;
                std::fprintf(p->file,"{\"kind\":\"combat_counter_write\",\"frame\":%llu,"
                    "\"pc\":%u,\"pr\":%u,\"side\":%u,\"slot\":%u,\"field\":\"%s\","
                    "\"field_address\":%u,\"old_value\":%u,\"address\":%u,\"size\":%u,"
                    "\"value\":%llu,\"r4\":%u,\"r5\":%u,\"r6\":%u,\"r7\":%u}\n",
                    (unsigned long long)frame,sys.memory.write_instruction_pc,sys.ctx.pr,side,slot,names[field],
                    0x8C000000u+target,word(ram,0x8C000000u+target,0,2),addr,size,
                    (unsigned long long)value,sys.ctx.r[4],sys.ctx.r[5],sys.ctx.r[6],sys.ctx.r[7]);
            }
        }
        if (sys.memory.write_instruction_pc == 0x8C07FF98u) {
            const auto sp = sys.ctx.r[15];
            if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u-0x10u) {
                const auto table = word(ram,sp,4,4);
                const auto column = word(ram,sp,3,1);
                if ((table >> 24) == 0x8Cu && column < 4 &&
                    (table & 0xFFFFFFu) <= 0x1000000u-8u) {
                    const auto threshold = word(ram,table,column*2,2)*2u;
                    std::fprintf(p->file, "{\"kind\":\"distance_predicate\",\"frame\":%llu,"
                        "\"pc\":%u,\"object\":%u,\"buttons\":%u,\"table\":%u,\"column\":%u,"
                        "\"distance\":%u,\"threshold\":%u,\"far\":%s}\n",
                        (unsigned long long)frame,sys.memory.write_instruction_pc,word(ram,sp,0xC,4),
                        word(ram,sp,0xA,2),table,column,static_cast<unsigned>(value & 0xFFFFu),threshold,
                        (value & 0xFFFFu) >= threshold ? "true" : "false");
                }
            }
        }
        for (unsigned i = 0; i < 12; ++i) {
            const auto actor = word(ram, 0x8C217FD0u, 4*i, 4);
            if ((actor >> 24) != 0x8Cu || (actor & 0xFFFFFFu) > 0x1000000u-0x600u) continue;
            // El opcode A01C del script de Sec4 deja el registro de dano en
            // object+0x442.  Vigilar esa palabra dice que acciones lo fijan
            // por script (y con que valor), que es la pieza que faltaba para
            // derivar el mapa completo.  Ver
            // docs/research/runtime/hitbox-damage-record-2026-10-22.md.
            {
                const auto target = (actor & 0xFFFFFFu) + 0x442u;
                if (offset>=target+2 || static_cast<std::uint64_t>(offset)+size<=target) continue;
                if (offset!=target || size!=2) continue;
                std::fprintf(p->file,"{\"kind\":\"damage_record_write\",\"frame\":%llu,"
                    "\"pc\":%u,\"pr\":%u,\"object\":%u,\"old_value\":%u,\"value\":%u,"
                    "\"actionID\":%u}\n",
                    (unsigned long long)frame,store_pc,sys.ctx.pr,actor,
                    word(ram,actor,0x442u,2),(unsigned)(value&0xFFFFu),
                    word(ram,actor,0xECu,2));
            }
            const unsigned accumulators[]={0x4A8u,0x4BCu,0x4C4u};
            const char* accumulator_names[]={"health","stun","guard"};
            for (unsigned field=0;field<3;++field) {
                const auto target=(actor&0xFFFFFFu)+accumulators[field];
                if (offset>=target+2 || static_cast<std::uint64_t>(offset)+size<=target) continue;
                const auto old=word(ram,actor,accumulators[field],2);
                if (offset==target && size==2 && (value&0xFFFFu)==old) continue;
                std::fprintf(p->file,"{\"kind\":\"combat_accumulator_write\",\"frame\":%llu,"
                    "\"pc\":%u,\"pr\":%u,\"object\":%u,\"field\":\"%s\","
                    "\"field_address\":%u,\"old_value\":%u,\"address\":%u,\"size\":%u,\"value\":%llu",
                    (unsigned long long)frame,store_pc,sys.ctx.pr,actor,accumulator_names[field],
                    actor+accumulators[field],old,addr,size,(unsigned long long)value);
                if ((store_pc==0x8C0A59D2u || store_pc==0x8C0A59E2u || store_pc==0x8C0A59F2u) &&
                    (stack_pointer>>24)==0x8Cu &&
                    (stack_pointer&0xFFFFFFu)<=0x1000000u-0x3Cu) {
                    // El marco de pila es el del dispatcher de combate
                    // (0x8C0A55A4): r4 (el actor) queda en +0x38 y el
                    // descriptor del ataque (*(actor+0x518)) en +0x30.
                    // Ojo: la clave "source_object" de "formula_context" es
                    // en realidad el descriptor (el marco +0x30), no el
                    // atacante; se conserva el nombre por compatibilidad.
                    const auto actor = word(ram, stack_pointer, 0x38u, 4u);
                    const auto descriptor = word(ram, stack_pointer, 0x30u, 4u);
                    std::fprintf(p->file,",\"formula_context\":{\"receiver\":%u,\"source_object\":%u,"
                        "\"mode\":%u,\"parameter_index\":%u,\"health_u16\":%u,\"stun_u16\":%u,\"guard_u16\":%u}",
                        actor, descriptor,
                        word(ram,stack_pointer,0x37,1),word(ram,stack_pointer,0x14,4),
                        word(ram,stack_pointer,0x2A,2),word(ram,stack_pointer,0x28,2),
                        word(ram,stack_pointer,0x26,2));
                    std::fprintf(p->file,",\"actor\":%u,\"descriptor\":%u",actor,descriptor);
                    // El bloque donde vive el registro: descriptor+454, con
                    // una ventana alrededor para ver de dónde sale.
                    if ((descriptor>>24)==0x8Cu &&
                        (descriptor&0xFFFFFFu)<=0x1000000u-0x200u) {
                        std::fprintf(p->file,",\"descriptor_record_window\":\"");
                        for (unsigned j=0;j<48u;++j)
                            std::fprintf(p->file,"%02x",ram[(descriptor&0xFFFFFFu)+216u+j]);
                        std::fprintf(p->file,"\",\"descriptor_head\":\"");
                        for (unsigned j=0;j<32u;++j)
                            std::fprintf(p->file,"%02x",ram[(descriptor&0xFFFFFFu)+j]);
                        std::fprintf(p->file,"\"");
                    }
                }
                std::fprintf(p->file,"}\n");
            }
            const auto target = (actor & 0xFFFFFFu) + 0xECu;
            const auto pending_target = target + 4u;
            const bool action_store = offset < target+2 && static_cast<std::uint64_t>(offset)+size > target;
            const bool pending_store = offset < pending_target+2 && static_cast<std::uint64_t>(offset)+size > pending_target;
            if (!action_store && !pending_store) continue;
            std::fprintf(p->file, "{\"kind\":\"action_selection_context\",\"frame\":%llu,"
                "\"pc\":%u,\"object\":%u,\"dispatch_index\":%u,\"pending_actionID\":%u,"
                "\"flags_494\":%u,\"flags_48c\":%u}\n",
                (unsigned long long)frame,sys.memory.write_instruction_pc,actor,
                word(ram,0x8C3599C0u,0,1),word(ram,actor,0xF0,2),
                word(ram,actor,0x494,4),word(ram,actor,0x48C,4));
            if (sys.memory.write_instruction_pc == 0x8C06E538u) {
                const auto sp = sys.ctx.r[15];
                if ((sp >> 24) == 0x8Cu && (sp & 0xFFFFFFu) <= 0x1000000u-0x40u)
                    std::fprintf(p->file, "{\"kind\":\"action_commit_args\",\"frame\":%llu,"
                        "\"pc\":%u,\"object\":%u,\"pending_actionID\":%u,\"selected_actionID\":%u,"
                        "\"controller\":%u,\"caller_return\":%u}\n",
                        (unsigned long long)frame,sys.memory.write_instruction_pc,actor,
                        word(ram,actor,0xF0,2),word(ram,sp,0x2A,2),word(ram,sp,0x38,4),word(ram,sp,0x3C,4));
            }
            // Observer executes before the store: players and old_actionID are pre-write.
            std::fprintf(p->file, "{\"kind\":\"%s\",\"frame\":%llu,"
                "\"write_pc\":%u,\"pc_context\":%u,\"pr\":%u,\"object\":%u,"
                "\"address\":%u,\"size\":%u,\"value\":%llu,\"old_actionID\":%u,"
                "\"r4\":%u,\"r5\":%u,\"r6\":%u,\"r7\":%u,\"players\":[",
                action_store ? "action_write" : "pending_action_write",
                (unsigned long long)frame, sys.memory.write_instruction_pc, sys.ctx.pc, sys.ctx.pr,
                actor, addr, size, (unsigned long long)value, word(ram,actor,0xEC,2),
                sys.ctx.r[4],sys.ctx.r[5],sys.ctx.r[6],sys.ctx.r[7]);
            active_players(p->file,ram); std::fprintf(p->file,"]}\n");
            break;
        }
    };
    std::fprintf(stderr,"UNI probe: frames %llu..%llu, output %s/events.ndjson\n",
        (unsigned long long)p->first,(unsigned long long)p->last,dir);
}
