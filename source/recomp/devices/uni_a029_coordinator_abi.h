#pragma once
/* Composition of the 0x8C078F80 cell callee.
 *
 * The selector/timer dispatcher calls 0x8C0CF610 from each of its 13 braf
 * cases. The verified transcription of that unit (`uni_8c0cf610`) is run here
 * on the caller's live register file and stack, with the same contract the
 * runtime override uses: the transcribed body keeps the caller's GPRs, T, PR,
 * MACH/MACL and FPU state untouched, charges its own 12 cycles, and polls once
 * at its entry (the emitted prologue does, the transcription drops the line).
 * `uni_8c0cf610` reads guest RAM through hal_mem_*, so the live RAM base is
 * pinned for the duration of the call.
 *
 * The body makes no guest calls and no mid-body polls, so no UniSec4Calls
 * bridge is needed; passing null documents that (and would abort entry if a
 * future transcription used one, instead of silently running on garbage).
 *
 * 0x8C079130 (the deferred reset) is NOT composed: it stays an original route
 * through `calls->invoke_regs`/`Original`.
 */
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}
#include <cstring>

namespace kofxi {

/* The composed cell callee and the original routes the coordinator keeps.
 * A verifier derives `cell_c` and `original_callees` from these arrays instead
 * of repeating the numbers. */
inline constexpr std::uint32_t kA029CellComposedTargets[] = {0x8c0cf610u};
inline constexpr std::uint32_t kA029Coordinator078f80OriginalTargets[] = {0x8c079130u};

struct A029CellCounters {
    std::uint64_t entries{};
    std::uint64_t returns{};
    /* Live context captured at the last composed entry, before the entry poll
     * and before the body touches memory: it must equal the context the
     * emitted call delivered to the original callee. */
    dream::sh4::Ctx entry{};
    std::uint32_t entry_pc{};
    bool have_entry{};
};
inline A029CellCounters a029_cell_counters;

inline void call_a029_cell_0cf610(dream::sh4::Ctx& c, dream::Memory& m) {
    ++a029_cell_counters.entries;
    a029_cell_counters.entry = c;
    a029_cell_counters.entry_pc = c.pc;
    a029_cell_counters.have_entry = true;
    hal_mem_set_ram(static_cast<dream::mem::DcMemory&>(m).ram());
    // The emitted unit polls at its entry; the transcription drops that line.
    if (c.cycles >= c.next_event) {
        c.pc = 0x8c0cf610u;
        dream::sh4::deliver_irq(c, m);
    }
    UniSec4Regs regs{};
    std::memcpy(regs.r, c.r, sizeof(regs.r));
    regs.t = c.t;
    regs.pr = c.pr;
    regs.mach = c.mach;
    regs.macl = c.macl;
    const std::uint32_t entry_pr = c.pr;
    const std::uint32_t result = uni_8c0cf610(&regs, nullptr);
    std::memcpy(c.r, regs.r, sizeof(regs.r));
    c.t = regs.t;
    c.pr = regs.pr;
    c.mach = regs.mach;
    c.macl = regs.macl;
    c.cycles += regs.cycles;
    c.r[0] = result;
    // An IRQ taken inside the cell may change PR; continuing the parent frame
    // would then be a false return, exactly as the runtime adapter treats it.
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
    ++a029_cell_counters.returns;
}

inline void call_a029_cell_guest(dream::sh4::Ctx& c, dream::Memory& m) {
    call_a029_cell_0cf610(c, m);
}

} // namespace kofxi
