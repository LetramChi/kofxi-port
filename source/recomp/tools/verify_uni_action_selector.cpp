// Differential test for the input-to-action predicate dispatcher 0x8C0A4410.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_resource_abi.h"
#include "../devices/uni_action_abi.h"
#include "../devices/uni_resource_gate_abi.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("unexpected Sec4 bridge in action-selector verifier");
}

static std::map<std::string, std::map<long long, unsigned>> cycle_gaps;
static std::map<std::tuple<unsigned, unsigned, bool>,
    std::map<long long, unsigned>> selector_cycle_gaps;
static void record_cycle_gap(const char* name, const char* path,
    std::uint64_t original, std::uint64_t lifted)
{
    ++cycle_gaps[std::string(name) + " " + path][static_cast<long long>(original) -
        static_cast<long long>(lifted)];
}

static std::vector<std::uint8_t> load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error(std::string("cannot read ") + path);
    return {std::istreambuf_iterator<char>(file), {}};
}

static std::uint32_t parse_address(const char* text) {
    return static_cast<std::uint32_t>(std::stoul(text, nullptr, 0));
}

static dream::sh4::Ctx make_context(std::uint32_t actor, std::uint32_t sp) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0A4410u;
    ctx.pr = 0x8C00F000u;
    ctx.r[15] = sp;
    ctx.r[4] = actor;
    ctx.next_event = ~0ull;
    return ctx;
}

static std::uint32_t resolve_action_state(dream::mem::DcMemory& memory,
    std::uint32_t actor) {
    hal_mem_set_ram(memory.ram());
    auto ctx = make_context(memory.read32(actor + 0xDCu), 0x8C00D000u);
    ctx.pc = 0x8C0A36EAu;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    if (dream::devinterp::run(ctx, memory, ctx.pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("action-state resolver did not return");
    return ctx.r[0];
}

static void apply_state_flags_register_effects(dream::sh4::Ctx& ctx,
    std::uint32_t actor, std::uint32_t resolved_state, std::uint32_t result) {
    ctx.r[0] = result;
    if (hal_mem_read16(actor + 0xECu) == 0x4Eu) {
        ctx.r[1] = 0xECu;
    } else {
        ctx.r[1] = 0x16u;
        if ((hal_mem_read8(resolved_state + 0x16u) & 1u) != 0u)
            ctx.r[2] = 0x16u;
    }
}

static std::uint32_t run_sh4(dream::mem::DcMemory& memory, std::uint32_t actor,
    std::uint32_t sp, dream::sh4::Ctx* final_context = nullptr) {
    auto ctx = make_context(actor, sp);
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    dream::devinterp::Stats stats;
    const auto stop = dream::devinterp::run(ctx, memory, ctx.pr, options, &stats);
    if (stop != dream::devinterp::Stop::Returned) {
        char message[192];
        std::snprintf(message, sizeof message,
            "original selector stop=%u pc=%08x pr=%08x r4=%08x sp=%08x instructions=%llu",
            static_cast<unsigned>(stop), ctx.pc, ctx.pr, ctx.r[4], ctx.r[15],
            static_cast<unsigned long long>(stats.instructions));
        throw std::runtime_error(message);
    }
    if (final_context)
        *final_context = ctx;
    return ctx.r[0];
}

struct GuestCalls {
    dream::mem::DcMemory* memory;
    dream::sh4::Ctx ctx;
    std::uint32_t actor;
    bool use_state94_c = false;
};

static std::uint32_t invoke_guest_predicate_nested(void* opaque,
    std::uint32_t target, std::uint32_t actor, std::uint32_t callback_sp,
    std::uint32_t return_pc, std::uint32_t r0, std::uint32_t r1,
    std::uint32_t r2, std::uint32_t r3);
static std::uint32_t invoke_guest_predicate_action(void* opaque,
    std::uint32_t target, std::uint32_t actor, std::uint32_t callback_sp,
    std::uint32_t return_pc, std::uint32_t r0, std::uint32_t r1,
    std::uint32_t r2, std::uint32_t r3, std::uint32_t r5,
    std::uint32_t r6, std::uint32_t r7);

static std::uint32_t invoke_guest_predicate(void* opaque, std::uint32_t target,
    std::uint32_t actor, std::uint32_t callback_sp, std::uint32_t return_pc) {
    auto& calls = *static_cast<GuestCalls*>(opaque);
    if (calls.use_state94_c && target == 0x8C077AF4u) {
        const UniActionCandidateCalls candidate_calls{invoke_guest_predicate,
            &calls, invoke_guest_predicate_nested, invoke_guest_predicate_action};
        const auto result = static_cast<std::uint32_t>(
            uni_action_candidate_input_state_94(actor, callback_sp,
                &candidate_calls));
        calls.ctx.r[0] = result;
        if (result == 0x94u) {
            calls.ctx.r[1] = 0x16u;
            calls.ctx.r[2] = actor;
            calls.ctx.r[3] = 6u;
            calls.ctx.r[4] = actor + 0x268u;
        }
        calls.ctx.r[15] = callback_sp;
        calls.ctx.pr = return_pc;
        return result;
    }
    hal_mem_set_ram(calls.memory->ram());
    calls.ctx.pc = target;
    calls.ctx.pr = return_pc;
    calls.ctx.r[15] = callback_sp;
    calls.ctx.r[0] = target;
    calls.ctx.r[1] = hal_mem_read8(hal_mem_read32(0x8C0A44A8u));
    calls.ctx.r[2] = hal_mem_read32(callback_sp);
    calls.ctx.r[3] = hal_mem_read32(0x8C0A44A8u);
    calls.ctx.r[4] = actor;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    dream::devinterp::Stats stats;
    const auto stop = dream::devinterp::run(calls.ctx, *calls.memory,
        calls.ctx.pr, options, &stats);
    if (stop != dream::devinterp::Stop::Returned) {
        char message[192];
        std::snprintf(message, sizeof message,
            "predicate %08x stop=%u pc=%08x pr=%08x actor=%08x sp=%08x instructions=%llu",
            target, static_cast<unsigned>(stop), calls.ctx.pc, calls.ctx.pr,
            actor, calls.ctx.r[15], static_cast<unsigned long long>(stats.instructions));
        throw std::runtime_error(message);
    }
    return calls.ctx.r[0];
}

static std::uint32_t invoke_guest_predicate_action(void* opaque,
    std::uint32_t target, std::uint32_t actor, std::uint32_t callback_sp,
    std::uint32_t return_pc, std::uint32_t r0, std::uint32_t r1,
    std::uint32_t r2, std::uint32_t r3, std::uint32_t r5,
    std::uint32_t r6, std::uint32_t r7) {
    auto& calls = *static_cast<GuestCalls*>(opaque);
    hal_mem_set_ram(calls.memory->ram());
    calls.ctx.pc = target;
    calls.ctx.pr = return_pc;
    calls.ctx.r[15] = callback_sp;
    calls.ctx.r[0] = r0;
    calls.ctx.r[1] = r1;
    calls.ctx.r[2] = r2;
    calls.ctx.r[3] = r3;
    calls.ctx.r[4] = actor;
    calls.ctx.r[5] = r5;
    calls.ctx.r[6] = r6;
    calls.ctx.r[7] = r7;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    if (dream::devinterp::run(calls.ctx, *calls.memory, calls.ctx.pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("action guest predicate did not return");
    return calls.ctx.r[0];
}

static std::uint32_t invoke_guest_predicate_nested(void* opaque,
    std::uint32_t target, std::uint32_t actor, std::uint32_t callback_sp,
    std::uint32_t return_pc, std::uint32_t r0, std::uint32_t r1,
    std::uint32_t r2, std::uint32_t r3) {
    auto& calls = *static_cast<GuestCalls*>(opaque);
    hal_mem_set_ram(calls.memory->ram());
    calls.ctx.pc = target;
    calls.ctx.pr = return_pc;
    calls.ctx.r[15] = callback_sp;
    calls.ctx.r[0] = r0;
    calls.ctx.r[1] = r1;
    calls.ctx.r[2] = r2;
    calls.ctx.r[3] = r3;
    calls.ctx.r[4] = actor;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    dream::devinterp::Stats stats;
    const auto stop = dream::devinterp::run(calls.ctx, *calls.memory,
        calls.ctx.pr, options, &stats);
    if (stop != dream::devinterp::Stop::Returned)
        throw std::runtime_error("nested guest predicate did not return");
    return calls.ctx.r[0];
}

static std::uint32_t run_c(dream::mem::DcMemory& memory, std::uint32_t actor,
    std::uint32_t sp, dream::sh4::Ctx* final_context = nullptr,
    bool use_state94_c = false) {
    hal_mem_set_ram(memory.ram());
    const std::uint32_t frame_sp = sp - 24u;
    GuestCalls guest{&memory, make_context(actor, sp), actor, use_state94_c};
    const UniActionCandidateCalls calls{invoke_guest_predicate, &guest,
        invoke_guest_predicate_nested, invoke_guest_predicate_action};
    const std::uint32_t result = static_cast<std::uint32_t>(
        uni_select_input_action(actor, frame_sp, guest.ctx.pr, &calls));
    // The runtime override adapter restores the selector's own guest frame
    // after nested callback execution.
    guest.ctx.r[0] = result;
    if (result == 0xFFFFFFFFu) {
        const std::uint32_t count = memory.read32(frame_sp + 4u);
        guest.ctx.r[1] = count;
        guest.ctx.r[2] = count;
        guest.ctx.r[3] = count;
    }
    guest.ctx.r[15] = sp;
    guest.ctx.pr = 0x8C00F000u;
    if (final_context)
        *final_context = guest.ctx;
    return result;
}

using CandidateLeaf = std::int32_t (*)(std::uint32_t);

struct CandidateLeafCase {
    std::uint32_t target;
    std::uint32_t field_offset;
    CandidateLeaf invoke;
    const char* name;
};

// Traza del HAL: unico camino por el que se ven las escrituras de los cuerpos C, porque el HAL escribe
// directo en g_hal_mem_ram y no cruza on_ram_write. Las LECTURAS no se acumulan a proposito (su volumen
// es enorme; el comentario de hal_mem.h lo advierte).
namespace {
struct HalWrite { unsigned width; std::uint32_t addr; std::uint32_t value; };
std::vector<HalWrite> hal_writes;
}  // namespace
extern "C" void hal_mem_trace_read(std::uint8_t, std::uint32_t, std::uint32_t) {}
extern "C" void hal_mem_trace_write(std::uint8_t width, std::uint32_t addr, std::uint32_t value) {
    hal_writes.push_back({width, addr, value});
}

static void compare_candidate_leaf(const std::vector<std::uint8_t>& snapshot,
    std::uint32_t actor, bool disabled, std::uint16_t pending,
    const CandidateLeafCase& leaf)
{
    dream::mem::DcMemory original, lifted;
    std::memcpy(original.ram(), snapshot.data(), snapshot.size());
    std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
    for (auto* memory : {&original, &lifted}) {
        hal_mem_set_ram(memory->ram());
        std::uint32_t flags = hal_mem_read32(actor + 0x494u);
        flags = disabled ? (flags | 0x08000000u) : (flags & ~0x08000000u);
        hal_mem_write32(actor + 0x494u, flags);
        hal_mem_write16(actor + leaf.field_offset, pending);
    }

    constexpr std::uint32_t entry_sp = 0x8C00D000u;
    const std::uint32_t callback_table = hal_mem_read32(0x8C0A44A4u);
    const std::uint32_t selector_byte = hal_mem_read32(0x8C0A44A8u);
    auto ctx = make_context(actor, entry_sp);
    ctx.pc = leaf.target;
    ctx.pr = 0x8C0A4470u;
    ctx.r[0] = leaf.target;
    ctx.r[1] = leaf.target == 0x8C07794Cu ? 19u : 20u;
    ctx.r[2] = callback_table;
    ctx.r[3] = selector_byte;
    const auto pre_flags = original.read32(actor + 0x494u);
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 10000;
    // El interprete escribe por DcMemory, no por el HAL, asi que hay que trazar ese canal para el
    // camino traducido. Mismo contrato que hal_mem_trace_write: ancho en bits y valor enmascarado.
    // El filtro se limita a los campos semanticos del actor (accion +0xEC, pendiente +0xF0), no a pila.
    std::vector<HalWrite> sh4_writes;
    // DcMemory compara los limites del watch contra `addr & 0x1FFFFFFF`, asi que hay que enmascararlos
    // igual o el watch no dispara nunca (los 0x8C196F5C nunca son >= 0x0C196F5C).
    original.watch_lo = actor & 0x1FFFFFFFu;
    original.watch_hi = (actor + 0xF8u) & 0x1FFFFFFFu;
    original.on_watch_write = [&sh4_writes](std::uint32_t a, std::uint32_t v, unsigned n) {
        sh4_writes.push_back({n * 8u, a, v & (n == 1u ? 255u : n == 2u ? 65535u : ~0u)});
    };
    hal_writes.clear();
    if (dream::devinterp::run(ctx, original, ctx.pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original 0x8C07794C did not return");
    const std::uint32_t expected = ctx.r[0];
    const auto sh4_flags = original.read32(actor + 0x494u);
    const auto sh4_pending = original.read16(actor + leaf.field_offset);
    hal_mem_set_ram(lifted.ram());
    auto c_context = make_context(actor, entry_sp);
    c_context.pr = 0x8C0A4470u;
    c_context.r[0] = leaf.target;
    c_context.r[1] = leaf.target == 0x8C07794Cu ? 19u : 20u;
    c_context.r[2] = callback_table;
    c_context.r[3] = selector_byte;
    hal_writes.clear();
    const std::uint32_t actual = static_cast<std::uint32_t>(
        leaf.invoke(actor));
    const auto c_writes_all = hal_writes;
    // Mismo filtro de direcciones en las dos trazas: solo los campos semanticos del actor, no la pila.
    std::vector<HalWrite> c_writes;
    for (const auto& w : c_writes_all)
        if (w.addr >= actor && w.addr < actor + 0xF8u) c_writes.push_back(w);
    std::size_t common = 0;
    while (common < sh4_writes.size() && common < c_writes.size() &&
           sh4_writes[common].addr == c_writes[common].addr &&
           sh4_writes[common].width == c_writes[common].width &&
           sh4_writes[common].value == c_writes[common].value)
        ++common;
    if (common != sh4_writes.size() || common != c_writes.size()) {
        char detail[160];
        std::snprintf(detail, sizeof detail,
            " write trace mismatch: sh4=%zu c=%zu coinciden=%zu (sh4[%zu]=%u/%08x/%08x)",
            sh4_writes.size(), c_writes.size(), common, common,
            common < sh4_writes.size() ? sh4_writes[common].width : 0u,
            common < sh4_writes.size() ? sh4_writes[common].addr : 0u,
            common < sh4_writes.size() ? sh4_writes[common].value : 0u);
        throw std::runtime_error(std::string(leaf.name) + detail);
    }
    char cycle_path[80];
    std::snprintf(cycle_path, sizeof cycle_path, "disabled=%u pending=%04x",
        disabled ? 1u : 0u, pending);
    record_cycle_gap(leaf.name, cycle_path, ctx.cycles, c_context.cycles);
    const std::uint64_t expected_cycle_gap = disabled ? 13u :
        (pending == 0xFFFFu ? 20u : 26u);
    if (ctx.cycles - c_context.cycles != expected_cycle_gap)
        throw std::runtime_error(std::string(leaf.name) +
            " cycle cost changed for disabled/pending path");
    c_context.r[0] = actual;
    if (!disabled) {
        c_context.r[1] = pending == 0xFFFFu ? 0x0000FFFFu : leaf.field_offset;
        c_context.r[2] = 0x0000FFFFu;
    }
    if (!disabled) {
        c_context.r[3] = pending == 0xFFFFu ? 0x08000000u : actor;
    } else {
        c_context.r[1] = leaf.target == 0x8C07799Cu ?
            pre_flags : actor;
        c_context.r[2] = leaf.target == 0x8C07799Cu ?
            actor : pre_flags;
        c_context.r[3] = 0x08000000u;
    }
    if (expected != actual) {
        char message[192];
        std::snprintf(message, sizeof message,
            "%s gate=%u pending=%04x actor=%08x ctxr4=%08x pc=%08x sp=%08x flags=%08x/%08x state=%04x/%04x SH4=%08x C=%08x",
            leaf.name,
            disabled ? 1u : 0u, pending, actor, ctx.r[4], ctx.pc, ctx.r[15],
            pre_flags, sh4_flags, sh4_pending, original.read16(actor + leaf.field_offset),
            expected, actual);
        throw std::runtime_error(message);
    }
    for (std::size_t reg = 0; reg != 15u; ++reg) {
        if (ctx.r[reg] != c_context.r[reg]) {
            char message[192];
            std::snprintf(message, sizeof message,
                "%s output r%zu differs gate=%u pending=%04x SH4=0x%08x C=0x%08x",
                leaf.name, reg, disabled ? 1u : 0u, pending,
                ctx.r[reg], c_context.r[reg]);
            throw std::runtime_error(message);
        }
    }

    const auto stack_begin = static_cast<std::size_t>((0x8C00D000u - 0x200u) & 0xFFFFFFu);
    const auto stack_end = static_cast<std::size_t>((0x8C00D010u) & 0xFFFFFFu);
    for (std::size_t i = 0; i != snapshot.size(); ++i) {
        if (i >= stack_begin && i < stack_end) continue;
        if (original.ram()[i] != lifted.ram()[i])
            throw std::runtime_error(std::string(leaf.name) + " external RAM differs from SH-4");
    }
}

using InputLeafLift = std::int32_t (*)(std::uint32_t, std::uint32_t,
    const UniActionCandidateCalls*);

struct InputLeafCase {
    std::uint32_t target;
    InputLeafLift invoke;
    const char* name;
    std::uint32_t extra_gate_offset = 0u;
    std::uint32_t extra_gate_mask = 0u;
    int state94_flags = -1; // Diagnostic matrix; -1 preserves existing setup.
    int forced_helper_return = -2; // -2: original guest helper; -1/37: diagnostic stub.
};

static void compare_input_leaf(const std::vector<std::uint8_t>& snapshot,
    std::uint32_t actor, bool gate_enabled, bool extra_gate_enabled,
    const InputLeafCase& leaf)
{
    dream::mem::DcMemory original, lifted;
    std::memcpy(original.ram(), snapshot.data(), snapshot.size());
    std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
    for (auto* memory : {&original, &lifted}) {
        hal_mem_set_ram(memory->ram());
        std::uint32_t flags = hal_mem_read32(actor + 0x49Cu);
        flags = gate_enabled ? (flags | 0x08000100u) : (flags & ~0x08000100u);
        hal_mem_write32(actor + 0x49Cu, flags);
        if (leaf.extra_gate_mask != 0u) {
            std::uint32_t extra_flags = hal_mem_read32(actor + leaf.extra_gate_offset);
            extra_flags = extra_gate_enabled
                ? (extra_flags | leaf.extra_gate_mask)
                : (extra_flags & ~leaf.extra_gate_mask);
            hal_mem_write32(actor + leaf.extra_gate_offset, extra_flags);
        }
        if (leaf.target == 0x8C077AF4u) {
            hal_mem_write16(actor + 0xECu,
                leaf.state94_flags < 0 || gate_enabled ? 0x4Eu : 415u);
            hal_mem_write8(actor + 0x16u, 0u);
            hal_mem_write16(actor + 0x276u,
                leaf.state94_flags < 0 || extra_gate_enabled ? 0x80u : 0u);
            if (leaf.state94_flags >= 0) {
                const auto state = resolve_action_state(*memory, actor);
                hal_mem_write8(state + 0x16u, static_cast<std::uint8_t>(
                    (hal_mem_read8(state + 0x16u) & ~3u) | leaf.state94_flags));
            }
        }
        if (leaf.target == 0x8C077B92u) {
            const std::uint32_t state = resolve_action_state(*memory, actor);
            hal_mem_write16(actor + 0xECu, gate_enabled ? 0x4Eu : 0u);
            std::uint8_t state_flags = static_cast<std::uint8_t>(
                hal_mem_read8(state + 0x16u) & 0xFCu);
            if (leaf.extra_gate_offset == 0xB92u && extra_gate_enabled)
                state_flags |= 1u;
            if (leaf.extra_gate_offset == 0xB93u && extra_gate_enabled)
                state_flags |= 2u;
            if (leaf.extra_gate_offset == 0xB94u && extra_gate_enabled)
                state_flags |= 3u;
            hal_mem_write8(state + 0x16u, state_flags);
        }
        if (leaf.target == 0x8C078768u) {
            std::uint32_t flags_48c = hal_mem_read32(actor + 0x48Cu) & ~0x1F787FE1u;
            if (gate_enabled) flags_48c |= 8u;
            if (leaf.extra_gate_offset == 0x48Cu && extra_gate_enabled)
                flags_48c |= leaf.extra_gate_mask;
            hal_mem_write32(actor + 0x48Cu, flags_48c);
            std::uint32_t flags_490 = hal_mem_read32(actor + 0x490u) & ~3u;
            if (leaf.extra_gate_offset == 0x490u && extra_gate_enabled)
                flags_490 |= leaf.extra_gate_mask;
            hal_mem_write32(actor + 0x490u, flags_490);
            std::uint32_t flags_494 = hal_mem_read32(actor + 0x494u) & ~0x08000400u;
            if (leaf.extra_gate_offset == 0x494u && extra_gate_enabled)
                flags_494 |= leaf.extra_gate_mask;
            hal_mem_write32(actor + 0x494u, flags_494);
            const auto input_flags = hal_mem_read32(actor + 0x498u);
            hal_mem_write32(actor + 0x498u,
                leaf.extra_gate_offset == 0x498u && !extra_gate_enabled
                    ? input_flags & ~1u : input_flags | 1u);
        }
        if (leaf.forced_helper_return != -2) {
            const std::map<std::uint32_t, std::uint32_t> helpers{
                {0x8C077A44u, 0x8C080D84u}, {0x8C077A9Cu, 0x8C080D10u},
                {0x8C0779ECu, 0x8C080A6Cu}, {0x8C077BFCu, 0x8C080CD0u},
                {0x8C077C4Eu, 0x8C080842u}, {0x8C077D82u, 0x8C080DD0u},
                {0x8C077D12u, 0x8C080034u}, {0x8C077CB6u, 0x8C07FFD8u}};
            const auto helper = helpers.at(leaf.target);
            // Both interpreter memories receive the same six-byte stub.
            // This measures wrapper branches, not the original command rule.
            hal_mem_write16(helper, static_cast<std::uint16_t>(
                0xE000u | (static_cast<unsigned>(leaf.forced_helper_return) & 0xFFu)));
            hal_mem_write16(helper + 2u, 0x000Bu); // rts
            hal_mem_write16(helper + 4u, 0x0009u); // nop (delay slot)
        }
    }

    constexpr std::uint32_t sp = 0x8C00D000u;
    auto ctx = make_context(actor, sp);
    ctx.pc = leaf.target;
    if (leaf.target == 0x8C077B92u) {
        ctx.pr = 0x8C0A4470u;
        ctx.r[0] = leaf.target;
        ctx.r[1] = 7u;
        ctx.r[2] = original.read32(0x8C0A44A4u);
        ctx.r[3] = original.read32(0x8C0A44A8u);
    }
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 2000000;
    // Misma comparacion de trazas que en las hojas de candidato: canal del interprete para el camino
    // traducido (recordar la mascara 0x1FFFFFFF en los limites) y canal del HAL para el cuerpo C.
    std::vector<HalWrite> sh4_writes;
    const auto watch_lo = actor & 0x1FFFFFFFu;
    const auto watch_hi = watch_lo + 0x700u;
    original.watch_lo = watch_lo;
    original.watch_hi = watch_hi;
    original.on_watch_write = [&sh4_writes](std::uint32_t a, std::uint32_t v, unsigned n) {
        sh4_writes.push_back({n * 8u, a, v & (n == 1u ? 255u : n == 2u ? 65535u : ~0u)});
    };
    hal_writes.clear();
    if (dream::devinterp::run(ctx, original, ctx.pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error(std::string("original ") + leaf.name + " did not return");
    const std::uint32_t expected = ctx.r[0];

    hal_mem_set_ram(lifted.ram());
    const std::uint32_t frame_sp = sp;
    GuestCalls guest{&lifted, make_context(actor, sp), actor};
    if (leaf.target == 0x8C077B92u) {
        guest.ctx.pr = 0x8C0A4470u;
        guest.ctx.r[0] = leaf.target;
        guest.ctx.r[1] = 7u;
        guest.ctx.r[2] = lifted.read32(0x8C0A44A4u);
        guest.ctx.r[3] = lifted.read32(0x8C0A44A8u);
    }
    const UniActionCandidateCalls calls{invoke_guest_predicate, &guest,
        invoke_guest_predicate_nested, invoke_guest_predicate_action};
    hal_writes.clear();
    // El cuerpo C no escribe solo por el HAL: sus callbacks (invoke_guest_predicate) ejecutan el
    // interprete sobre `lifted`, asi que sus stores entran por el watch de esa memoria. Los dos canales
    // empujan al MISMO vector para que la traza quede intercalada en orden cronologico, con el mismo
    // contrato y filtro. El clear descarta las escrituras de preparacion del caso.
    lifted.watch_lo = watch_lo;
    lifted.watch_hi = watch_hi;
    lifted.on_watch_write = [](std::uint32_t a, std::uint32_t v, unsigned n) {
        hal_writes.push_back({n * 8u, a, v & (n == 1u ? 255u : n == 2u ? 65535u : ~0u)});
    };
    const std::uint32_t actual = static_cast<std::uint32_t>(
        leaf.invoke(actor, frame_sp, &calls));
    {
        std::vector<HalWrite> c_writes;
        for (const auto& w : hal_writes)
            if (w.addr >= actor && w.addr < actor + 0x700u) c_writes.push_back(w);
        std::size_t common = 0;
        while (common < sh4_writes.size() && common < c_writes.size() &&
               sh4_writes[common].addr == c_writes[common].addr &&
               sh4_writes[common].width == c_writes[common].width &&
               sh4_writes[common].value == c_writes[common].value)
            ++common;
        if (common != sh4_writes.size() || common != c_writes.size()) {
            char detail[200];
            std::snprintf(detail, sizeof detail,
                " write trace mismatch: sh4=%zu c=%zu coinciden=%zu (sh4[%zu]=%u/%08x/%08x)",
                sh4_writes.size(), c_writes.size(), common, common,
                common < sh4_writes.size() ? sh4_writes[common].width : 0u,
                common < sh4_writes.size() ? sh4_writes[common].addr : 0u,
                common < sh4_writes.size() ? sh4_writes[common].value : 0u);
            throw std::runtime_error(std::string(leaf.name) + detail);
        }
    }
    std::uint32_t callback_result_state = 0u;
    if (leaf.target == 0x8C077B92u) {
        callback_result_state = guest.ctx.r[0];
        apply_state_flags_register_effects(guest.ctx, actor,
            callback_result_state, actual);
        guest.ctx.r[15] = sp;
        guest.ctx.pr = 0x8C0A4470u;
    }
    if (leaf.target == 0x8C078768u || leaf.target == 0x8C077B92u) {
        guest.ctx.r[0] = actual;
        guest.ctx.r[15] = sp;
        if (leaf.target == 0x8C078768u)
            guest.ctx.pr = make_context(actor, sp).pr;
        for (std::size_t reg = 0; reg != 15u; ++reg) {
            if (ctx.r[reg] != guest.ctx.r[reg]) {
                char message[160];
                std::snprintf(message, sizeof message,
                    "%s register r%zu differs SH4=%08x C=%08x",
                    leaf.name, reg, ctx.r[reg], guest.ctx.r[reg]);
                throw std::runtime_error(message);
            }
        }
        if (ctx.pr != guest.ctx.pr || ctx.r[15] != guest.ctx.r[15]) {
            char message[160];
            std::snprintf(message, sizeof message,
                "%s PR/SP differs SH4 PR=%08x SP=%08x C PR=%08x SP=%08x",
                leaf.name, ctx.pr, ctx.r[15], guest.ctx.pr, guest.ctx.r[15]);
            throw std::runtime_error(message);
        }
    }
    if (leaf.forced_helper_return != -2 && !gate_enabled &&
        !(leaf.target == 0x8C077D12u && extra_gate_enabled)) {
        guest.ctx.r[0] = actual;
        guest.ctx.r[3] = 0xFFFFu;
        guest.ctx.t = actual == 0xFFFFFFFFu;
        if (leaf.target == 0x8C077C4Eu && actual != 0xFFFFFFFFu) {
            guest.ctx.r[2] = 0u;
            guest.ctx.r[3] = actor;
        }
        guest.ctx.r[15] = sp;
        guest.ctx.pr = make_context(actor, sp).pr;
        for (unsigned reg = 0; reg != 16u; ++reg)
            if (ctx.r[reg] != guest.ctx.r[reg])
                throw std::runtime_error(std::string(leaf.name) + " generic register effect differs");
        if (ctx.pr != guest.ctx.pr || ctx.t != guest.ctx.t)
            throw std::runtime_error(std::string(leaf.name) + " generic PR/T effect differs");
    }
    char cycle_path[80];
    std::snprintf(cycle_path, sizeof cycle_path, "gate=%u extra_gate=%u offset=%x",
        gate_enabled ? 1u : 0u, extra_gate_enabled ? 1u : 0u,
        leaf.extra_gate_offset);
    record_cycle_gap(leaf.name, cycle_path, ctx.cycles, guest.ctx.cycles);
    const unsigned state94_gate_cost = gate_enabled ? 21u :
        (leaf.state94_flags == 3 ? 34u : ((leaf.state94_flags & 1) ? 35u : 29u));
    const unsigned state94_outer_cost = !gate_enabled && leaf.state94_flags != 3
        ? 22u : (leaf.state94_flags == 3 ? 39u :
            (extra_gate_enabled ? 57u : 51u) + ((leaf.state94_flags & 1) ? 6u : 0u));
    const std::uint64_t expected_cycle_gap = leaf.target == 0x8C077AF4u ?
        (leaf.state94_flags < 0 ? 78u : state94_gate_cost + state94_outer_cost) :
        (leaf.target == 0x8C077B92u ?
         (gate_enabled ? 21u :
          ((lifted.read8(callback_result_state + 0x16u) & 3u) == 3u ? 34u :
           ((lifted.read8(callback_result_state + 0x16u) & 1u) != 0u ? 35u : 29u))) :
        (gate_enabled ? 14u : (leaf.target == 0x8C077D12u ?
            (extra_gate_enabled ? 20u : (actual == 0xFFFFFFFFu ? 30u : 31u)) :
            (actual == 0xFFFFFFFFu ? 24u :
                (leaf.target == 0x8C077C4Eu ? 33u : 25u)))));
    const std::uint64_t measured_cycle_gap = ctx.cycles - guest.ctx.cycles;
    const bool valid_078768_cycle_gap = leaf.target == 0x8C078768u &&
        (measured_cycle_gap == 14u || measured_cycle_gap == 22u || measured_cycle_gap == 37u ||
         measured_cycle_gap == 38u || measured_cycle_gap == 39u);
    if ((leaf.target == 0x8C078768u && !valid_078768_cycle_gap) ||
        (leaf.target != 0x8C078768u &&
         measured_cycle_gap != expected_cycle_gap)) {
        char message[192];
        std::snprintf(message, sizeof message,
            "%s cycle cost changed for gate path gate=%u extra_gate=%u SH4-C=%llu expected=%llu",
            leaf.name, gate_enabled ? 1u : 0u, extra_gate_enabled ? 1u : 0u,
            static_cast<unsigned long long>(measured_cycle_gap),
            static_cast<unsigned long long>(expected_cycle_gap));
        throw std::runtime_error(message);
    }
    if (expected != actual) {
        char message[160];
        std::snprintf(message, sizeof message,
            "%s gate=%u extra_gate=%u actor=%08x SH4=%08x C=%08x",
            leaf.name, gate_enabled ? 1u : 0u, extra_gate_enabled ? 1u : 0u,
            actor, expected, actual);
        throw std::runtime_error(message);
    }

    if (leaf.state94_flags >= 0)
        std::printf("{\"kind\":\"state94_cycles\",\"actor\":%u,\"action_4e\":%s,"
            "\"state_flags\":%d,\"input_bit_80\":%s,\"return\":%u,"
            "\"sh4_cycles\":%llu,\"callback_cycles\":%llu,\"gap\":%llu}\n",
            actor, gate_enabled ? "true" : "false", leaf.state94_flags,
            extra_gate_enabled ? "true" : "false", actual,
            static_cast<unsigned long long>(ctx.cycles),
            static_cast<unsigned long long>(guest.ctx.cycles),
            static_cast<unsigned long long>(measured_cycle_gap));
    if (leaf.target == 0x8C078768u && std::getenv("KOFXI_DIAG_INPUT078768_CYCLES"))
        std::printf("{\"kind\":\"input078768_cycles\",\"actor\":%u,"
            "\"action_bit8\":%s,\"extra_gate_offset\":%u,\"extra_gate_mask\":%u,"
            "\"extra_gate_enabled\":%s,\"return\":%u,\"sh4_cycles\":%llu,"
            "\"callback_cycles\":%llu,\"gap\":%llu}\n", actor,
            gate_enabled ? "true" : "false", leaf.extra_gate_offset,
            leaf.extra_gate_mask, extra_gate_enabled ? "true" : "false", actual,
            static_cast<unsigned long long>(ctx.cycles),
            static_cast<unsigned long long>(guest.ctx.cycles),
            static_cast<unsigned long long>(measured_cycle_gap));
    if (leaf.forced_helper_return != -2)
        std::printf("{\"kind\":\"generic_input_cycles\",\"target\":%u,"
            "\"primary_gate\":%s,\"secondary_gate\":%s,\"helper_return\":%d,"
            "\"return\":%u,\"sh4_cycles\":%llu,\"callback_cycles\":%llu,\"gap\":%llu}\n",
            leaf.target, gate_enabled ? "true" : "false",
            extra_gate_enabled ? "true" : "false", leaf.forced_helper_return, actual,
            static_cast<unsigned long long>(ctx.cycles),
            static_cast<unsigned long long>(guest.ctx.cycles),
            static_cast<unsigned long long>(measured_cycle_gap));

    const auto stack_begin = static_cast<std::size_t>((sp - 0x200u) & 0xFFFFFFu);
    const auto stack_end = static_cast<std::size_t>((sp + 16u) & 0xFFFFFFu);
    for (std::size_t i = 0; i != snapshot.size(); ++i) {
        if (i >= stack_begin && i < stack_end) continue;
        if (original.ram()[i] != lifted.ram()[i])
            throw std::runtime_error(std::string(leaf.name) + " external RAM differs from SH-4");
    }
}

static std::tuple<std::uint32_t, unsigned, std::uint8_t> compare(
    const std::vector<std::uint8_t>& snapshot, std::uint32_t actor,
    std::uint32_t sp, int forced_table_mode,
    std::uint32_t pending_offset = 0u, std::uint16_t pending_value = 0u,
    std::uint32_t forced_candidate_target = 0u,
    bool use_state94_c = false,
    std::uint32_t forced_candidate_index = 0xFFFFFFFFu) {
    dream::mem::DcMemory original, lifted;
    std::memcpy(original.ram(), snapshot.data(), snapshot.size());
    std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
    const std::uint32_t action_flags = 0x8C0A442Cu;
    // Optionally force a branch; otherwise preserve the captured actor state.
    if (forced_table_mode >= 0) for (dream::mem::DcMemory* memory : {&original, &lifted}) {
        hal_mem_set_ram(memory->ram());
        auto action = hal_mem_read32(actor + hal_mem_read16(action_flags));
        auto mode_state = hal_mem_read32(actor + hal_mem_read16(0x8C0A449Au));
        if (forced_table_mode == 0) {
            action |= 1u;
        } else {
            action &= ~1u;
            if (forced_table_mode == 1)
                mode_state |= hal_mem_read32(0x8C0A449Cu);
            else
                mode_state &= ~hal_mem_read32(0x8C0A449Cu);
        }
        hal_mem_write32(actor + hal_mem_read16(action_flags), action);
        hal_mem_write32(actor + hal_mem_read16(0x8C0A449Au), mode_state);
        if (forced_table_mode == 1 &&
            forced_candidate_target == 0x8C077AF4u) {
            hal_mem_write16(actor + 0xECu, 0x4Eu);
            hal_mem_write8(actor + 0x16u, 0u);
            hal_mem_write16(actor + 0x276u, 0x80u);
            hal_mem_write32(actor + 0x494u,
                hal_mem_read32(actor + 0x494u) | 0x08000000u);
        }
    }
    if (pending_offset != 0u) for (dream::mem::DcMemory* memory : {&original, &lifted}) {
        hal_mem_set_ram(memory->ram());
        std::uint32_t action = hal_mem_read32(actor + 0x494u);
        action &= ~(1u | 0x08000000u);
        hal_mem_write32(actor + 0x494u, action);
        std::uint32_t state = hal_mem_read32(actor + 0x48Cu);
        state &= ~hal_mem_read32(0x8C0A449Cu);
        hal_mem_write32(actor + 0x48Cu, state);
        hal_mem_write16(actor + pending_offset, pending_value);
    }
    if (forced_candidate_target != 0u) for (dream::mem::DcMemory* memory : {&original, &lifted}) {
        hal_mem_set_ram(memory->ram());
        const std::uint32_t table_address = forced_table_mode == 0 ?
            0x8C0A4430u : forced_table_mode == 1 ? 0x8C0A44A0u : 0x8C0A44A4u;
        const std::uint32_t table = hal_mem_read32(table_address);
        const std::uint32_t table_count = forced_table_mode == 0 ?
            6u : forced_table_mode == 1 ? 8u : 21u;
        if (forced_candidate_index < table_count) {
            for (std::uint32_t i = 0; i != table_count; ++i)
                hal_mem_write32(table + i * 4u, 0x8C07794Cu);
            hal_mem_write32(table + forced_candidate_index * 4u,
                forced_candidate_target);
            hal_mem_write16(actor + 0xF2u, 0xFFFFu);
            hal_mem_write16(actor + 0xF4u, 0x0080u);
            hal_mem_write32(actor + 0x494u,
                hal_mem_read32(actor + 0x494u) & ~0x08000000u);
        } else if (forced_table_mode == 1 &&
            forced_candidate_target == 0x8C077AF4u) {
            for (std::uint32_t i = 0; i != 5u; ++i)
                hal_mem_write32(table + i * 4u, 0x8C07794Cu);
            hal_mem_write32(table + 5u * 4u, forced_candidate_target);
        } else {
            for (std::uint32_t i = 0; i != table_count; ++i)
                hal_mem_write32(table + i * 4u, forced_candidate_target);
        }
    }
    dream::sh4::Ctx original_context{}, lifted_context{};
    const auto expected = run_sh4(original, actor, sp, &original_context);
    const auto actual = run_c(lifted, actor, sp, &lifted_context,
        use_state94_c);
    unsigned selected_table;
    hal_mem_set_ram(original.ram());
    if ((hal_mem_read32(actor + hal_mem_read16(action_flags)) & 1u) != 0u) {
        selected_table = 0u;
    } else if ((hal_mem_read32(actor + hal_mem_read16(0x8C0A449Au)) &
                hal_mem_read32(0x8C0A449Cu)) != 0u) {
        selected_table = 1u;
    } else {
        selected_table = 2u;
    }
    if (expected != actual) {
        char message[192];
        std::snprintf(message, sizeof message,
            "r0 differs table=%u SH4=0x%08x C=0x%08x",
            forced_table_mode < 0 ? selected_table : static_cast<unsigned>(forced_table_mode),
            expected, actual);
        throw std::runtime_error(message);
    }
    for (std::size_t reg = 0; reg != 15u; ++reg) {
        if (original_context.r[reg] != lifted_context.r[reg]) {
            char message[192];
            std::snprintf(message, sizeof message,
                "output r%zu differs table=%u SH4=0x%08x C=0x%08x",
                reg, forced_table_mode < 0 ? selected_table :
                    static_cast<unsigned>(forced_table_mode),
                original_context.r[reg], lifted_context.r[reg]);
            throw std::runtime_error(message);
        }
    }
    if (original_context.pr != lifted_context.pr) {
        char message[192];
        std::snprintf(message, sizeof message,
            "output PR differs table=%u SH4=0x%08x C=0x%08x",
            forced_table_mode < 0 ? selected_table :
                static_cast<unsigned>(forced_table_mode),
            original_context.pr, lifted_context.pr);
        throw std::runtime_error(message);
    }
    const auto stack_begin = static_cast<std::size_t>((sp - 0x200u) & 0xFFFFFFu);
    const auto stack_end = static_cast<std::size_t>((sp + 16u) & 0xFFFFFFu);
    for (std::size_t i = 0; i != snapshot.size(); ++i) {
        if (i >= stack_begin && i < stack_end) continue;
        if (original.ram()[i] != lifted.ram()[i]) {
            char message[192];
            std::snprintf(message, sizeof message,
                "external RAM differs table=%u at 0x%06zx",
                forced_table_mode < 0 ? selected_table : static_cast<unsigned>(forced_table_mode),
                i);
            throw std::runtime_error(message);
        }
    }
    hal_mem_set_ram(lifted.ram());
    const auto selected_index = hal_mem_read8(
        hal_mem_read32(0x8C0A44A8u));
    if (!use_state94_c) {
        const std::uint32_t entry_cost[] = {42u, 49u, 48u};
        const std::uint32_t expected_cycle_gap = entry_cost[selected_table] +
            static_cast<std::uint32_t>(selected_index) * 23u +
            (expected == 0xFFFFFFFFu ? 8u : 0u);
        const auto measured_cycle_gap = original_context.cycles -
            lifted_context.cycles;
        if (measured_cycle_gap != expected_cycle_gap) {
            char message[192];
            std::snprintf(message, sizeof message,
                "selector cycle gap differs table=%u index=%u rejected=%u SH4-C=%lld expected=%u",
                selected_table, selected_index, expected == 0xFFFFFFFFu ? 1u : 0u,
                static_cast<long long>(measured_cycle_gap), expected_cycle_gap);
            throw std::runtime_error(message);
        }
    }
    ++selector_cycle_gaps[{selected_table, selected_index,
        expected != 0xFFFFFFFFu}][static_cast<long long>(original_context.cycles) -
        static_cast<long long>(lifted_context.cycles)];
    return {expected, selected_table, selected_index};
}

class ClassificationPollAudit final : public dream::sh4::Hooks {
public:
    std::vector<dream::sh4::Ctx> polls;
    void on_poll(dream::sh4::Ctx& ctx, dream::Memory&) override {
        polls.push_back(ctx);
        ctx.next_event = ctx.cycles + 1u;
    }
    void on_trapa(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { throw std::runtime_error("unexpected trap"); }
    void on_rte(dream::sh4::Ctx&, dream::Memory&) override { throw std::runtime_error("unexpected RTE"); }
    void on_untranslated(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { throw std::runtime_error("unexpected guest call"); }
};

int main(int argc, char** argv) try {
    if (argc < 3 || argc % 2 == 0) {
        std::fprintf(stderr,
            "usage: verify_uni_action_selector snapshot.ram actor_address [snapshot.ram actor_address ...]\n");
        return 2;
    }
    if (std::getenv("KOFXI_DIAG_ACTION_CLASSIFICATION_VARIANTS")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto selector = source.read16(actor + 0xEAu);
            const auto row = source.read8(0x8C35B058u + selector);
            constexpr unsigned record = 0x8CF00000u;
            for (unsigned mode = 0; mode != 4u; ++mode)
                for (unsigned high = 0; high != 16u; ++high)
                    for (unsigned low = 0; low != 16u; ++low)
                        for (bool signed_table : {false, true}) {
                            dream::mem::DcMemory memory;
                            std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                            memory.write32(0x8C35B1FCu + row * 0x98u, mode == 0u ? 0u : record);
                            memory.write16(record, 0x20u);
                            memory.write16(record + 2u, mode == 2u ? 0xFFFFu : 0x40u);
                            memory.write16(record + 0x20u, 0x10u);
                            memory.write16(record + 0x40u, 0x10u);
                            const auto raw = static_cast<std::uint8_t>((high << 4u) | low);
                            memory.write8(record + 0x30u + 83u, raw);
                            memory.write8(record + 0x50u + 83u, raw);
                            if (signed_table)
                                memory.write8(0x8C111630u + high, static_cast<std::uint8_t>(0x80u + high));
                            const unsigned variant = mode == 3u ? 0x101u : 1u;
                            auto ctx = make_context(selector | 0x10000u, 0x8C00D000u);
                            ctx.pc = 0x8C0B6388u;
                            ctx.r[5] = variant;
                            ctx.r[6] = 0x10003u;
                            dream::mem::DcMemory recovered_memory;
                            std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                            auto recovered_context = ctx;
                            ClassificationPollAudit audit;
                            const bool audit_polls = std::getenv("KOFXI_DIAG_CLASSIFICATION_POLLS") != nullptr;
                            if (audit_polls) {
                                recovered_context.next_event = 0u;
                                dream::sh4::set_hooks(&audit);
                            }
                            kofxi::call_action_classification_isolated(recovered_context, recovered_memory);
                            if (audit_polls) {
                                dream::sh4::set_hooks(nullptr);
                                constexpr unsigned pcs[] = {0x8C0B6388u, 0x8C0FC658u, 0x8C0FC666u,
                                    0x8C0FC666u, 0x8C0FC666u, 0x8C0BCA26u};
                                constexpr unsigned ticks[] = {0u, 18u, 43u, 61u, 79u, 109u};
                                if (audit.polls.size() != 6u) throw std::runtime_error("classifier poll count differs");
                                for (unsigned poll = 0; poll != 6u; ++poll) {
                                    const auto& state = audit.polls[poll];
                                    const auto expected_pr = poll == 0u ? ctx.pr : poll == 5u ? 0x8C0B63BEu : 0x8C0B63ACu;
                                    const auto expected_sp = 0x8C00D000u - (poll == 0u ? 0u : poll >= 2u && poll <= 4u ? 64u : 52u);
                                    if (state.pc != pcs[poll] || state.cycles != ticks[poll] ||
                                        state.pr != expected_pr || state.r[15] != expected_sp)
                                        throw std::runtime_error("classifier poll context differs");
                                }
                            }
                            dream::devinterp::Options options;
                            options.call_translated = false;
                            options.max_instructions = 2000000;
                            if (dream::devinterp::run(ctx, memory, ctx.pr, options) != dream::devinterp::Stop::Returned)
                                throw std::runtime_error("native classifier variant did not return");
                            hal_mem_set_ram(memory.ram());
                            const auto actual = uni_action_classification(selector | 0x10000u, variant, 0x10003u);
                            const auto modeled_cycles = uni_action_classification_cycles(selector | 0x10000u, variant);
                            std::printf("{\"kind\":\"classification_variant\",\"mode\":%u,"
                                "\"high\":%u,\"low\":%u,\"signed_table\":%s,"
                                "\"native\":%u,\"c\":%u,\"cycles\":%llu,\"modeled_cycles\":%u}\n",
                                mode, high, low, signed_table ? "true" : "false",
                                ctx.r[0], actual, static_cast<unsigned long long>(ctx.cycles), modeled_cycles);
                            bool abi_equal = ctx.pr == recovered_context.pr &&
                                ctx.sr == recovered_context.sr && ctx.t == recovered_context.t &&
                                ctx.macl == recovered_context.macl && ctx.mach == recovered_context.mach &&
                                ctx.cycles == recovered_context.cycles;
                            for (unsigned reg = 0; reg != 16u; ++reg)
                                abi_equal = abi_equal && ctx.r[reg] == recovered_context.r[reg];
                            const bool ram_equal = std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) == 0;
                            if (!abi_equal || !ram_equal) {
                                std::fprintf(stderr, "classifier ABI mismatch: mode=%u high=%u low=%u abi=%d ram=%d\n",
                                    mode, high, low, abi_equal, ram_equal);
                                throw std::runtime_error("classifier ABI differs");
                            }
                            if (actual != ctx.r[0] || modeled_cycles != ctx.cycles)
                                throw std::runtime_error("classifier variant differs");
                        }
        }
        return 0;
    }
    if (const char* descriptor_text = std::getenv("KOFXI_DIAG_RESOURCE_GATE_VARIANTS")) {
        const auto descriptor = parse_address(descriptor_text);
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            for (unsigned side : {0u, 1u})
                for (unsigned mode : {0u, 1u, 2u, 255u})
                    for (unsigned field : {34u, 35u})
                        for (unsigned byte = 0; byte != 256u; ++byte) {
                            // Captured transition is 0x40 -> 0x50: second
                            // base cost is 112 unless mode skips classification.
                            const unsigned cost = 112u * ((byte >> 2u) & 7u) +
                                28u * (byte & 3u) +
                                (field == 35u && mode <= 1u ? 112u : 0u);
                            for (unsigned available : {cost == 0u ? 0u : cost - 1u,
                                    cost, cost + 1u, 65536u + cost, 32768u, 0xFFFFFFFFu}) {
                                dream::mem::DcMemory memory;
                                std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                                memory.write32(actor + 0xDCu,
                                    (memory.read32(actor + 0xDCu) & ~12u) | (side << 2u));
                                memory.write8(descriptor + 34u, static_cast<std::uint8_t>(field == 34u ? byte : 0x44u));
                                memory.write8(descriptor + 35u, static_cast<std::uint8_t>(field == 35u ? byte : 0u));
                                memory.write8(descriptor + 42u, static_cast<std::uint8_t>(mode));
                                memory.write32(0x8C27CBDCu + side * 0x1F8u,
                                    field == 34u ? available : 124u);
                                memory.write32(0x8C27CBE0u + side * 0x1F8u,
                                    field == 35u ? available : 224u);
                                auto ctx = make_context(actor, 0x8C00D000u);
                                ctx.pc = 0x8C07E94Cu;
                                ctx.r[5] = descriptor;
                                dream::mem::DcMemory recovered_memory;
                                std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                                auto recovered_context = ctx;
                                kofxi::call_command_resources_available(recovered_context, recovered_memory);
                                dream::devinterp::Options options;
                                options.call_translated = false;
                                options.max_instructions = 2000000;
                                if (dream::devinterp::run(ctx, memory, ctx.pr, options) !=
                                    dream::devinterp::Stop::Returned)
                                    throw std::runtime_error("native variant resource gate did not return");
                                hal_mem_set_ram(memory.ram());
                                const auto actual = uni_command_resources_available(actor, descriptor);
                                std::printf("{\"kind\":\"resource_gate_variant\",\"side\":%u,"
                                    "\"mode\":%u,\"field\":%u,\"byte\":%u,\"available\":%u,"
                                    "\"native\":%u,\"c\":%u}\n",
                                    side, mode, field, byte, available, ctx.r[0], actual);
                                bool abi_equal = ctx.pr == recovered_context.pr && ctx.sr == recovered_context.sr &&
                                    ctx.t == recovered_context.t && ctx.macl == recovered_context.macl &&
                                    ctx.mach == recovered_context.mach && ctx.cycles == recovered_context.cycles;
                                for (unsigned reg = 0; reg != 16u; ++reg)
                                    abi_equal = abi_equal && ctx.r[reg] == recovered_context.r[reg];
                                if (!abi_equal || std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) != 0) {
                                    std::fprintf(stderr, "gate variant ABI differs: side=%u mode=%u field=%u byte=%u resource=%u cycles=%llu/%llu\n",
                                        side, mode, field, byte, available, static_cast<unsigned long long>(ctx.cycles),
                                        static_cast<unsigned long long>(recovered_context.cycles));
                                    throw std::runtime_error("resource gate variant ABI differs");
                                }
                                if (actual != ctx.r[0])
                                    throw std::runtime_error("resource gate variant differs");
                            }
                        }
        }
        return 0;
    }
    if (const char* descriptor_text = std::getenv("KOFXI_DIAG_RESOURCE_GATE_CLASSES")) {
        const auto descriptor = parse_address(descriptor_text);
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto selector = source.read16(actor + 0xEAu);
            const auto variant = source.read8(actor + 0xF7u);
            const auto side = (source.read32(actor + 0xDCu) & 12u) >> 2u;
            hal_mem_set_ram(source.ram());
            std::map<unsigned, unsigned> representatives;
            for (unsigned action = 0; action != 512u; ++action)
                representatives.emplace(uni_action_classification(selector, variant, action) & 0xF0u, action);
            for (const auto& current : representatives)
                for (const auto& target : representatives)
                    for (unsigned flags : {0u,0x10u,0x00800000u,0x00800010u,1u})
                        for (unsigned mode : {0u,2u})
                            for (unsigned first : {0u,112u})
                                for (unsigned second : {0u,112u}) {
                                    dream::mem::DcMemory memory;
                                    std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                                    memory.write16(actor + 0xECu, static_cast<std::uint16_t>(current.second));
                                    memory.write32(actor + 0xF8u, flags);
                                    memory.write16(descriptor, static_cast<std::uint16_t>(target.second));
                                    memory.write8(descriptor + 34u, 0x44u);
                                    memory.write8(descriptor + 35u, 0u);
                                    memory.write8(descriptor + 42u, static_cast<std::uint8_t>(mode));
                                    memory.write32(0x8C27CBDCu + side * 0x1F8u, first);
                                    memory.write32(0x8C27CBE0u + side * 0x1F8u, second);
                                    auto ctx = make_context(actor, 0x8C00D000u);
                                    ctx.pc = 0x8C07E94Cu;
                                    ctx.r[5] = descriptor;
                                    auto recovered_context = ctx;
                                    dream::mem::DcMemory recovered_memory;
                                    std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                                    kofxi::call_command_resources_available(recovered_context, recovered_memory);
                                    dream::devinterp::Options options;
                                    options.call_translated = false;
                                    options.max_instructions = 2000000;
                                    if (dream::devinterp::run(ctx, memory, ctx.pr, options) != dream::devinterp::Stop::Returned)
                                        throw std::runtime_error("native class resource gate did not return");
                                    hal_mem_set_ram(memory.ram());
                                    const auto result = uni_command_resources_available(actor, descriptor);
                                    bool equal = result == ctx.r[0] && ctx.pr == recovered_context.pr &&
                                        ctx.sr == recovered_context.sr && ctx.t == recovered_context.t &&
                                        ctx.macl == recovered_context.macl && ctx.mach == recovered_context.mach &&
                                        ctx.cycles == recovered_context.cycles;
                                    for (unsigned reg = 0; reg != 16u; ++reg)
                                        equal = equal && ctx.r[reg] == recovered_context.r[reg];
                                    if (!equal || std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) != 0) {
                                        std::fprintf(stderr, "class gate differs: %u/%u flags=%u mode=%u resources=%u/%u cycles=%llu/%llu\n",
                                            current.first, target.first, flags, mode, first, second,
                                            static_cast<unsigned long long>(ctx.cycles), static_cast<unsigned long long>(recovered_context.cycles));
                                        throw std::runtime_error("class resource gate ABI differs");
                                    }
                                    std::printf("{\"kind\":\"class_resource_gate\",\"current_class\":%u,\"target_class\":%u,"
                                        "\"flags\":%u,\"mode\":%u,\"first\":%u,\"second\":%u,\"result\":%u,\"cycles\":%llu}\n",
                                        current.first,target.first,flags,mode,first,second,ctx.r[0],static_cast<unsigned long long>(ctx.cycles));
                                }
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_CANCEL_CLASSIFICATION")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            auto snapshot = load(argv[arg]);
            if (const char* unknown = std::getenv("KOFXI_DIAG_UNKNOWN_CANCEL_CLASS")) {
                const auto code = parse_address(unknown);
                if (code != 0x70u && code != 0x80u && code != 0xF0u)
                    throw std::runtime_error("unknown class diagnostic accepts 0x70/0x80/0xF0");
                if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                    throw std::runtime_error("expected a 16 MiB RAM snapshot");
                snapshot[0x111633u] = static_cast<std::uint8_t>(code);
            }
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto selector = source.read16(actor + 0xEAu);
            const auto variant = source.read8(actor + 0xF7u);
            hal_mem_set_ram(source.ram());
            std::map<unsigned, unsigned> representatives;
            for (unsigned action = 0; action != 512u; ++action)
                representatives.emplace(uni_action_classification(selector, variant, action) & 0xF0u, action);
            for (const auto& current : representatives)
                for (const auto& target : representatives)
                    for (unsigned flags : {0u, 0x10u, 0x00800000u, 0x00800010u, 1u}) {
                        dream::mem::DcMemory memory;
                        std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                        constexpr unsigned sp = 0x8C00D000u;
                        memory.write32(sp, flags);
                        auto ctx = make_context(selector, sp);
                        ctx.pc = 0x8C07EE94u;
                        ctx.r[5] = variant;
                        ctx.r[6] = current.second;
                        ctx.r[7] = target.second;
                        dream::mem::DcMemory recovered_memory;
                        std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                        auto recovered_context = ctx;
                        ClassificationPollAudit audit;
                        const bool audit_polls = std::getenv("KOFXI_DIAG_CLASSIFICATION_POLLS") != nullptr;
                        if (audit_polls) {
                            recovered_context.next_event = 0u;
                            dream::sh4::set_hooks(&audit);
                        }
                        kofxi::call_cancel_classification(recovered_context, recovered_memory);
                        if (audit_polls) {
                            dream::sh4::set_hooks(nullptr);
                            constexpr unsigned pcs[] = {0x8C07EE94u, 0x8C0B6388u, 0x8C0FC658u,
                                0x8C0FC666u, 0x8C0FC666u, 0x8C0FC666u, 0x8C0BCA26u,
                                0x8C0B6388u, 0x8C0FC658u, 0x8C0FC666u, 0x8C0FC666u,
                                0x8C0FC666u, 0x8C0BCA26u};
                            constexpr unsigned ticks[] = {0u,26u,44u,69u,87u,105u,135u,
                                217u,235u,260u,278u,296u,326u};
                            if (audit.polls.size() != 13u) throw std::runtime_error("cancel poll count differs");
                            for (unsigned poll = 0; poll != 13u; ++poll) {
                                const auto& state = audit.polls[poll];
                                const auto inner = poll == 0u ? 0u : (poll - 1u) % 6u;
                                const auto expected_pr = poll == 0u ? ctx.pr : inner == 0u ?
                                    (poll < 7u ? 0x8C07EEC8u : 0x8C07EEE2u) :
                                    inner == 5u ? 0x8C0B63BEu : 0x8C0B63ACu;
                                const auto expected_sp = sp - (poll == 0u ? 0u : inner == 0u ? 24u :
                                    inner >= 2u && inner <= 4u ? 88u : 76u);
                                if (state.pc != pcs[poll] || state.cycles != ticks[poll] ||
                                    state.pr != expected_pr || state.r[15] != expected_sp)
                                    throw std::runtime_error("cancel poll context differs");
                            }
                        }
                        dream::devinterp::Options options;
                        options.call_translated = false;
                        options.max_instructions = 2000000;
                        if (dream::devinterp::run(ctx, memory, ctx.pr, options) != dream::devinterp::Stop::Returned)
                            throw std::runtime_error("native cancel classifier did not return");
                        hal_mem_set_ram(memory.ram());
                        const auto actual = uni_action_cancel_classification(selector, variant,
                            current.second, target.second, flags);
                        std::printf("{\"kind\":\"cancel_classification\",\"current_class\":%u,"
                            "\"target_class\":%u,\"current_action\":%u,\"target_action\":%u,"
                            "\"flags\":%u,\"native\":%u,\"c\":%u,"
                            "\"cycles\":%llu,\"r1\":%u,\"r2\":%u,\"r3\":%u,\"t\":%s}\n",
                            current.first, target.first, current.second, target.second,
                            flags, ctx.r[0], actual, static_cast<unsigned long long>(ctx.cycles),
                            ctx.r[1], ctx.r[2], ctx.r[3], ctx.t ? "true" : "false");
                        bool abi_equal = ctx.pr == recovered_context.pr && ctx.sr == recovered_context.sr &&
                            ctx.t == recovered_context.t && ctx.macl == recovered_context.macl &&
                            ctx.mach == recovered_context.mach && ctx.cycles == recovered_context.cycles;
                        for (unsigned reg = 0; reg != 16u; ++reg)
                            abi_equal = abi_equal && ctx.r[reg] == recovered_context.r[reg];
                        if (!abi_equal || std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) != 0) {
                            std::fprintf(stderr, "cancel ABI differs: classes %u/%u flags %u cycles %llu/%llu\n",
                                current.first, target.first, flags, static_cast<unsigned long long>(ctx.cycles),
                                static_cast<unsigned long long>(recovered_context.cycles));
                            throw std::runtime_error("cancel ABI differs");
                        }
                        if (actual != ctx.r[0])
                            throw std::runtime_error("cancel classification differs");
                    }
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_ACTION_CLASSIFICATION")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto selector = source.read16(actor + 0xEAu);
            const auto variant = source.read8(actor + 0xF7u);
            for (unsigned action = 0; action != 512u; ++action) {
                dream::mem::DcMemory memory;
                std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                auto ctx = make_context(selector, 0x8C00D000u);
                ctx.pc = 0x8C0B6388u;
                ctx.r[5] = variant;
                ctx.r[6] = action;
                dream::devinterp::Options options;
                options.call_translated = false;
                options.max_instructions = 2000000;
                if (dream::devinterp::run(ctx, memory, ctx.pr, options) !=
                    dream::devinterp::Stop::Returned)
                    throw std::runtime_error("native action classifier did not return");
                hal_mem_set_ram(memory.ram());
                const auto actual = uni_action_classification(selector, variant, action);
                std::printf("{\"kind\":\"action_classification\",\"selector\":%u,"
                    "\"variant\":%u,\"action\":%u,\"native\":%u,\"c\":%u,"
                    "\"cycles\":%llu,\"r1\":%u,\"r2\":%u,\"r3\":%u,\"t\":%u}\n",
                    selector, variant, action, ctx.r[0], actual,
                    static_cast<unsigned long long>(ctx.cycles),
                    ctx.r[1], ctx.r[2], ctx.r[3], ctx.t ? 1u : 0u);
                if (actual != ctx.r[0])
                    throw std::runtime_error("action classification differs");
            }
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_TEAM_RESOURCE_READ")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            for (unsigned side : {0u, 1u})
                for (unsigned index : {0u, 1u})
                    for (std::uint32_t value : {0u, 112u, 32767u, 32768u,
                            65535u, 65536u, 0xFFFFFFFFu}) {
                        dream::mem::DcMemory memory;
                        std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                        memory.write32(0x8C27CBDCu + side * 0x1F8u + index * 4u, value);
                        auto ctx = make_context(side, 0x8C00D000u);
                        ctx.pc = 0x8C0A5A50u;
                        ctx.r[5] = index;
                        auto recovered_context = ctx;
                        dream::mem::DcMemory recovered_memory;
                        std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                        dream::devinterp::Options options;
                        options.call_translated = false;
                        options.max_instructions = 2000000;
                        if (dream::devinterp::run(ctx, memory, ctx.pr, options) !=
                            dream::devinterp::Stop::Returned)
                            throw std::runtime_error("native resource reader did not return");
                        hal_mem_set_ram(memory.ram());
                        const auto actual = uni_team_resource_raw(side, index);
                        kofxi::call_team_resource_raw(recovered_context, recovered_memory);
                        bool abi_equal = ctx.cycles == recovered_context.cycles &&
                            ctx.macl == recovered_context.macl && ctx.mach == recovered_context.mach &&
                            ctx.t == recovered_context.t && ctx.pr == recovered_context.pr &&
                            ctx.sr == recovered_context.sr;
                        for (unsigned i = 0; i != 16u; ++i)
                            abi_equal &= ctx.r[i] == recovered_context.r[i];
                        const bool ram_equal = std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) == 0;
                        std::printf("{\"kind\":\"team_resource_read\",\"side\":%u,"
                            "\"index\":%u,\"value\":%u,\"native\":%u,\"c\":%u,"
                            "\"cycles\":%llu,\"r1\":%u,\"r2\":%u,\"r3\":%u,\"macl\":%u,"
                            "\"integer_abi_equal\":%s,\"ram_equal\":%s}\n",
                            side, index, value, ctx.r[0], actual,
                            static_cast<unsigned long long>(ctx.cycles),
                            ctx.r[1], ctx.r[2], ctx.r[3], ctx.macl,
                            abi_equal ? "true" : "false", ram_equal ? "true" : "false");
                        if (actual != ctx.r[0] || actual != value || !abi_equal || !ram_equal)
                            throw std::runtime_error("resource reader return differs");
                    }
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_RESOURCE_SELECTOR_BOUNDARIES")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto side = (source.read32(actor + 0xDCu) & 12u) >> 2u;
            for (unsigned first : {0u, 111u, 112u, 113u, 124u})
                for (unsigned second : {0u, 111u, 112u, 113u, 224u}) {
                    dream::mem::DcMemory native, recovered;
                    for (auto* memory : {&native, &recovered}) {
                        std::memcpy(memory->ram(), snapshot.data(), snapshot.size());
                        memory->write32(0x8C27CBDCu + side * 0x1F8u, first);
                        memory->write32(0x8C27CBE0u + side * 0x1F8u, second);
                    }
                    const auto expected = run_sh4(native, actor, 0x8C00D000u);
                    const auto actual = run_c(recovered, actor, 0x8C00D000u);
                    bool fields_equal = true;
                    for (unsigned offset : {0xECu, 0xF0u, 0x288u, 0x3BAu,
                                            0x4DAu, 0x4E0u})
                        fields_equal &= native.read16(actor + offset) ==
                            recovered.read16(actor + offset);
                    unsigned actor_byte_differences = 0u;
                    for (unsigned offset = 0; offset != 0x600u; ++offset)
                        actor_byte_differences += native.read8(actor + offset) !=
                            recovered.read8(actor + offset) ? 1u : 0u;
                    std::printf("{\"kind\":\"resource_selector\",\"actor\":%u,"
                        "\"first\":%u,\"second\":%u,\"native_result\":%u,"
                        "\"c_result\":%u,\"selected_actor_fields_equal\":%s,"
                        "\"actor_byte_differences\":%u,"
                        "\"pending_first\":%d,\"pending_second\":%d}\n",
                        actor, first, second, expected, actual,
                        fields_equal ? "true" : "false",
                        actor_byte_differences,
                        static_cast<int>(static_cast<std::int16_t>(native.read16(actor + 0x4DAu))),
                        static_cast<int>(static_cast<std::int16_t>(native.read16(actor + 0x4E0u))));
                    if (expected != actual || !fields_equal || actor_byte_differences != 0u)
                        throw std::runtime_error("resource selector boundary differs");
                }
        }
        return 0;
    }
    if (const char* descriptor_text = std::getenv("KOFXI_DIAG_RESOURCE_GATE_DESCRIPTOR")) {
        const auto descriptor = parse_address(descriptor_text);
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            dream::mem::DcMemory source;
            std::memcpy(source.ram(), snapshot.data(), snapshot.size());
            const auto side = (source.read32(actor + 0xDCu) & 12u) >> 2u;
            // Deliberately perturb only the two raw resource fields. This is
            // an isolated native predicate experiment, not a playable replay
            // or evidence of C/global CPU equivalence.
            for (unsigned first : {0u, 111u, 112u, 113u, 124u})
                for (unsigned second : {0u, 111u, 112u, 113u, 224u}) {
                    dream::mem::DcMemory memory;
                    std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
                    memory.write32(0x8C27CBDCu + side * 0x1F8u, first);
                    memory.write32(0x8C27CBE0u + side * 0x1F8u, second);
                    auto ctx = make_context(actor, 0x8C00D000u);
                    ctx.pc = 0x8C07E94Cu;
                    ctx.r[5] = descriptor;
                    dream::mem::DcMemory recovered_memory;
                    std::memcpy(recovered_memory.ram(), memory.ram(), snapshot.size());
                    auto recovered_context = ctx;
                    ClassificationPollAudit audit;
                    const bool audit_polls = std::getenv("KOFXI_DIAG_CLASSIFICATION_POLLS") != nullptr;
                    if (audit_polls) {
                        if (memory.read16(actor + 0xEAu) != 2u || memory.read8(actor + 0xF7u) != 0u ||
                            memory.read16(actor + 0xECu) != 207u || memory.read16(descriptor) != 216u ||
                            memory.read8(descriptor + 34u) != 0x44u || memory.read8(descriptor + 35u) != 0u ||
                            memory.read8(descriptor + 42u) > 1u)
                            throw std::runtime_error("gate poll audit requires captured Shen 207->216 descriptor");
                        recovered_context.next_event = 0u;
                        dream::sh4::set_hooks(&audit);
                    }
                    kofxi::call_command_resources_available(recovered_context, recovered_memory);
                    if (audit_polls) {
                        dream::sh4::set_hooks(nullptr);
                        struct ExpectedPoll { unsigned pc, tick, pr, stack; };
                        constexpr unsigned sp = 0x8C00D000u;
                        std::vector<ExpectedPoll> expected = {
                            {0x8C07E94Cu,0u,ctx.pr,sp},
                            {0x8C0A5A50u,21u,0x8C07E976u,sp-36u},
                            {0x8C0A5A50u,44u,0x8C07E982u,sp-36u}};
                        auto append_cancel = [&](unsigned tick, unsigned pr) {
                            expected.push_back({0x8C07EE94u,tick,pr,sp-40u});
                            for (unsigned call = 0; call != 2u; ++call) {
                                const auto entry = tick + (call == 0u ? 26u : 217u);
                                expected.push_back({0x8C0B6388u,entry,call == 0u ? 0x8C07EEC8u : 0x8C07EEE2u,sp-64u});
                                expected.push_back({0x8C0FC658u,entry+18u,0x8C0B63ACu,sp-116u});
                                for (unsigned offset : {43u,61u,79u})
                                    expected.push_back({0x8C0FC666u,entry+offset,0x8C0B63ACu,sp-128u});
                                expected.push_back({0x8C0BCA26u,entry+109u,0x8C0B63BEu,sp-116u});
                            }
                        };
                        append_cancel(86u,0x8C07E9B4u);
                        append_cancel(first >= 112u ? 586u : 584u,0x8C07EA6Eu);
                        if (audit.polls.size() != expected.size()) throw std::runtime_error("gate poll count differs");
                        for (unsigned poll = 0; poll != expected.size(); ++poll) {
                            const auto& actual_poll = audit.polls[poll];
                            const auto& wanted = expected[poll];
                            if (actual_poll.pc != wanted.pc || actual_poll.cycles != wanted.tick ||
                                actual_poll.pr != wanted.pr || actual_poll.r[15] != wanted.stack)
                                throw std::runtime_error("gate poll context differs");
                        }
                    }

                    dream::devinterp::Options options;
                    options.call_translated = false;
                    options.max_instructions = 2000000;
                    const auto stop = dream::devinterp::run(ctx, memory, ctx.pr, options);
                    if (stop != dream::devinterp::Stop::Returned)
                        throw std::runtime_error("native resource gate did not return");
                    hal_mem_set_ram(memory.ram());
                    const auto actual = uni_command_resources_available(actor, descriptor);
                    std::printf("{\"kind\":\"resource_gate\",\"actor\":%u,\"descriptor\":%u,"
                        "\"side\":%u,\"first\":%u,\"second\":%u,\"result\":%u,\"c_result\":%u,\"cycles\":%llu}\n",
                        actor, descriptor, side, first, second, ctx.r[0], actual,
                        static_cast<unsigned long long>(ctx.cycles));
                    bool abi_equal = ctx.pr == recovered_context.pr && ctx.sr == recovered_context.sr &&
                        ctx.t == recovered_context.t && ctx.macl == recovered_context.macl &&
                        ctx.mach == recovered_context.mach && ctx.cycles == recovered_context.cycles;
                    for (unsigned reg = 0; reg != 16u; ++reg)
                        abi_equal = abi_equal && ctx.r[reg] == recovered_context.r[reg];
                    if (!abi_equal || std::memcmp(memory.ram(), recovered_memory.ram(), snapshot.size()) != 0) {
                        std::fprintf(stderr, "gate ABI differs: resources %u/%u cycles %llu/%llu\n", first, second,
                            static_cast<unsigned long long>(ctx.cycles), static_cast<unsigned long long>(recovered_context.cycles));
                        throw std::runtime_error("resource gate ABI differs");
                    }
                    if (actual != ctx.r[0])
                        throw std::runtime_error("resource availability C return differs");
                }
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_STATE94_CYCLES")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            const auto actor = parse_address(argv[arg + 1]);
            for (int flags = 0; flags != 4; ++flags)
                for (bool action4e : {false, true})
                    for (bool input : {false, true}) {
                        const InputLeafCase leaf{0x8C077AF4u,
                            uni_action_candidate_input_state_94,
                            "uni_action_candidate_input_state_94", 0u, 0u, flags};
                        compare_input_leaf(snapshot, actor, action4e, input, leaf);
                    }
        }
        return 0;
    }
    constexpr std::uint32_t sp = 0x8C00D000u;
    unsigned snapshots = 0u;
    unsigned cases = 0u;
    unsigned leaf_cases = 0u;
    unsigned input_leaf_cases = 0u;
    const CandidateLeafCase leaves[] = {
        {0x8C07794Cu, 0xF2u, uni_action_candidate_consume_pending_f2,
            "uni_action_candidate_consume_pending_f2"},
        {0x8C07799Cu, 0xF4u, uni_action_candidate_consume_pending_f4,
            "uni_action_candidate_consume_pending_f4"},
    };
    const InputLeafCase input_leaves[] = {
        {0x8C077A44u, uni_action_candidate_input_08000100,
            "uni_action_candidate_input_08000100"},
        {0x8C077A9Cu, uni_action_candidate_input_080d10,
            "uni_action_candidate_input_080d10"},
        {0x8C0779ECu, uni_action_candidate_input_080a6c,
            "uni_action_candidate_input_080a6c"},
        {0x8C077BFCu, uni_action_candidate_input_080cd0,
            "uni_action_candidate_input_080cd0"},
        {0x8C077C4Eu, uni_action_candidate_input_080842,
            "uni_action_candidate_input_080842"},
        {0x8C077D82u, uni_action_candidate_input_080dd0,
            "uni_action_candidate_input_080dd0"},
        {0x8C077B92u, uni_action_candidate_input_state_flags,
            "uni_action_candidate_input_state_flags", 0xB92u, 1u},
        {0x8C077B92u, uni_action_candidate_input_state_flags,
            "uni_action_candidate_input_state_flags", 0xB93u, 2u},
        {0x8C077B92u, uni_action_candidate_input_state_flags,
            "uni_action_candidate_input_state_flags", 0xB94u, 3u},
        {0x8C077D12u, uni_action_candidate_input_080034,
            "uni_action_candidate_input_080034", 0x494u, 1u},
        {0x8C077CB6u, uni_action_candidate_input_07ffd8,
            "uni_action_candidate_input_07ffd8"},
        {0x8C077AF4u, uni_action_candidate_input_state_94,
            "uni_action_candidate_input_state_94"},
        {0x8C078768u, uni_action_candidate_input_078768,
            "uni_action_candidate_input_078768", 0x48Cu, 1u},
        {0x8C078768u, uni_action_candidate_input_078768,
            "uni_action_candidate_input_078768", 0x490u, 1u},
        {0x8C078768u, uni_action_candidate_input_078768,
            "uni_action_candidate_input_078768", 0x494u, 0x400u},
        {0x8C078768u, uni_action_candidate_input_078768,
            "uni_action_candidate_input_078768", 0x494u, 0x08000000u},
        {0x8C078768u, uni_action_candidate_input_078768,
            "uni_action_candidate_input_078768", 0x498u, 1u},
    };
    if (std::getenv("KOFXI_DIAG_INPUT078768_CYCLES")) {
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            for (const auto& leaf : input_leaves) if (leaf.target == 0x8C078768u)
                for (bool action_bit8 : {false, true})
                    for (bool extra_enabled : {false, true})
                        compare_input_leaf(snapshot, parse_address(argv[arg + 1]),
                            action_bit8, extra_enabled, leaf);
        }
        return 0;
    }
    if (std::getenv("KOFXI_DIAG_GENERIC_INPUT_CYCLES")) {
        const std::set<std::uint32_t> generic{0x8C077A44u, 0x8C077A9Cu,
            0x8C0779ECu, 0x8C077BFCu, 0x8C077C4Eu, 0x8C077D82u,
            0x8C077D12u, 0x8C077CB6u};
        for (int arg = 1; arg + 1 < argc; arg += 2) {
            const auto snapshot = load(argv[arg]);
            if (snapshot.size() != dream::mem::DcMemory::kRamSize)
                throw std::runtime_error("expected a 16 MiB RAM snapshot");
            for (const auto& base_leaf : input_leaves) if (generic.count(base_leaf.target))
                for (int result : {-1, 37})
                    for (bool primary : {false, true})
                        for (bool secondary : {false, true}) {
                            if (base_leaf.extra_gate_mask == 0u && secondary) continue;
                            auto leaf = base_leaf;
                            leaf.forced_helper_return = result;
                            compare_input_leaf(snapshot, parse_address(argv[arg + 1]),
                                primary, secondary, leaf);
                        }
        }
        return 0;
    }
    for (int arg = 1; arg + 1 < argc; arg += 2) {
        const auto snapshot = load(argv[arg]);
        if (snapshot.size() != dream::mem::DcMemory::kRamSize)
            throw std::runtime_error(std::string("expected a 16 MiB live RAM snapshot: ") + argv[arg]);
        const auto actor = parse_address(argv[arg + 1]);
        for (const auto& input_leaf : input_leaves) {
            for (bool enabled : {false, true}) {
                if (input_leaf.extra_gate_mask != 0u) {
                    for (bool extra_enabled : {false, true}) {
                        compare_input_leaf(snapshot, actor, enabled,
                            extra_enabled, input_leaf);
                        ++input_leaf_cases;
                    }
                } else {
                    compare_input_leaf(snapshot, actor, enabled, false, input_leaf);
                    ++input_leaf_cases;
                }
            }
        }
        for (const auto& leaf : leaves) {
            for (bool disabled : {false, true}) {
                for (const std::uint16_t pending : {std::uint16_t{0}, std::uint16_t{1},
                         std::uint16_t{0x7FFFu}, std::uint16_t{0x8000u},
                         std::uint16_t{0xFFFFu}}) {
                    compare_candidate_leaf(snapshot, actor, disabled, pending, leaf);
                    ++leaf_cases;
                }
            }
        }
        const int first_mode = snapshots == 0u ? -1 : -2;
        if (snapshots == 0u) {
            const auto natural = compare(snapshot, actor, sp, first_mode);
            std::printf("%s: natural branch=%u return=0x%08x candidate=%u PASS\n",
                argv[arg], std::get<1>(natural), std::get<0>(natural), std::get<2>(natural));
            ++cases;
            for (int mode = 0; mode != 3; ++mode) {
                const auto forced = compare(snapshot, actor, sp, mode);
                std::printf("%s: forced branch=%d return=0x%08x candidate=%u PASS\n",
                    argv[arg], mode, std::get<0>(forced), std::get<2>(forced));
                ++cases;
            }
            struct PendingSelection {
                std::uint32_t offset, target;
                const char* name;
            };
            const PendingSelection pending_selections[] = {
                {0xF2u, 0x8C07794Cu, "+F2"},
                {0xF4u, 0x8C07799Cu, "+F4"},
            };
            for (const auto& selection : pending_selections) {
                for (const std::uint16_t value : {std::uint16_t{0},
                         std::uint16_t{1}, std::uint16_t{0x7FFFu},
                         std::uint16_t{0x8000u}}) {
                    const auto selected = compare(snapshot, actor, sp, 2,
                        selection.offset, value, selection.target);
                    std::printf("%s: forced %s=%04x return=0x%08x candidate=%u PASS\n",
                        argv[arg], selection.name, value,
                        std::get<0>(selected), std::get<2>(selected));
                    ++cases;
                }
            }
        } else {
            const auto natural = compare(snapshot, actor, sp, first_mode);
            std::printf("%s: natural branch=%u return=0x%08x candidate=%u PASS\n",
                argv[arg], std::get<1>(natural), std::get<0>(natural), std::get<2>(natural));
            ++cases;
        }
        if (snapshots < 4u) {
            const std::uint32_t table_counts[] = {6u, 8u, 21u};
            for (int mode = 0; mode != 3; ++mode) {
                for (std::uint32_t index = 0; index != table_counts[mode]; ++index) {
                    const auto forced_index = compare(snapshot, actor, sp, mode,
                        0u, 0u, 0x8C07799Cu, false, index);
                    if (std::get<2>(forced_index) != index ||
                        std::get<0>(forced_index) != 0x80u)
                        throw std::runtime_error(
                            "forced input-action table candidate index was not reached");
                    ++cases;
                }
            }
        }
        const auto state94 = compare(snapshot, actor, sp, 1, 0u, 0u,
            0x8C077AF4u, true);
        if (std::get<2>(state94) != 5u)
            throw std::runtime_error("forced table8 did not reach candidate index 5");
        std::printf("%s: forced table8 state94 C return=0x%08x PASS\n",
            argv[arg], std::get<0>(state94));
        ++cases;
        ++snapshots;
    }
    std::printf("uni_select_input_action: PASS (%u snapshots, %u comparisons; SH-4 return and external RAM equal)\n",
        snapshots, cases);
    for (const auto& [path, gaps] : selector_cycle_gaps) {
        std::printf("cycle-gap selector table=%u last_index=%u accepted=%u:",
            std::get<0>(path), std::get<1>(path), std::get<2>(path) ? 1u : 0u);
        for (const auto& [gap, count] : gaps)
            std::printf(" %lld:%u", gap, count);
        std::putchar('\n');
    }
    std::printf("candidate leafs: PASS (%u SH-4/C edge cases across %zu leaves)\n",
        leaf_cases, sizeof leaves / sizeof leaves[0]);
    std::printf("input-action candidate paths: PASS (%u SH-4/C gate cases across %zu configurations)\n",
        input_leaf_cases, sizeof input_leaves / sizeof input_leaves[0]);
    for (const auto& [name, gaps] : cycle_gaps) {
        auto first = gaps.begin()->first;
        auto last = gaps.rbegin()->first;
        std::printf("cycle-gap %s: range=%lld..%lld distinct=%zu cases=",
            name.c_str(), first, last, gaps.size());
        unsigned total = 0u;
        for (const auto& [gap, count] : gaps) { (void)gap; total += count; }
        std::printf("%u values=", total);
        for (const auto& [gap, count] : gaps)
            std::printf("%s%lld:%u", gap == first ? "" : ",", gap, count);
        std::putchar('\n');
    }
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_action_selector: %s\n", error.what());
    return 1;
}
