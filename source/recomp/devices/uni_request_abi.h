#pragma once
#include <cstdint>
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"

namespace kofxi {
// CPU adapter for 0x8C04B3D4 (request consumer), taken from the generated unit
// (gen/kofxi_part_03.cpp, fn_8c04b3d4, 236 bytes). It mirrors the original block by block:
//   prologue    eight pushes (r14..r8, pr) plus a 12-byte frame, the SR mask raised to 15 with
//               the old (sr>>4)&15 saved at frame+8, r12 = r13 = 0
//   guards      *(0x8C13E044) == 0 -> return 0x0D000001 (25 + 3 cycles); capacity == 0 -> exit
//   state call  cycles += 5 and 0x8C04BE14(*(system+152), sp) with pr 0x8C04B424; a non-zero
//               status byte at sp or queue+28 == 1 -> return 0x0B000003 (3 + 3 + 3)
//   loop        queue+28 = 1; per iteration cycles += 1 (first only) then cursor = queue+24,
//               queue+24 = cursor + 1, wrap to 0 at capacity, entry = queue+8 + cursor*32,
//               cycles += 12 (+1) for the two compares, and for an entry word == 1 the transfer
//               0x8C055784(entry) is called through r8 with pr 0x8C04B468 and cycles += 2;
//               after it cycles += 3 (+1) on failure, +1 per successful transfer, stop at 32
//               transfers or when the transferred count reaches the stored initial count, then
//               cycles += 4 (+1) / 3 (+1) for the two stop compares, and cycles += 3 on the
//               back edge, which also polls for interrupts
//   send        cycles += 3 then 0x8C05567C() with pr 0x8C04B488, then 2 cycles
//   epilogue    restore SR from frame+8, cycles += 11 (+1) and, on a non-zero status, the
//               0x8C0336A8 report with r4 = 0x8C04B3D4, r5 = status, pr 0x8C04B4AA and 4 cycles;
//               r0 = status, frame dropped, pops pr, r8..r13, 11 cycles, rts (r14 popped in the
//               delay slot)
// The bridge only dispatches the four guest calls; every cycle charge is here.
template <class Bridge>
inline void call_request_consumer(dream::sh4::Ctx& c, dream::Memory& m, Bridge&& bridge) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c04b3d4u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c04b3d4u, c.r[15], c.r[14]);
    c.r[15] -= 4; m.write32_at(0x8c04b3d6u, c.r[15], c.r[13]);
    c.r[15] -= 4; m.write32_at(0x8c04b3d8u, c.r[15], c.r[12]);
    c.r[15] -= 4; m.write32_at(0x8c04b3dau, c.r[15], c.r[11]);
    c.r[15] -= 4; m.write32_at(0x8c04b3dcu, c.r[15], c.r[10]);
    c.r[15] -= 4; m.write32_at(0x8c04b3deu, c.r[15], c.r[9]);
    c.r[15] -= 4; m.write32_at(0x8c04b3e0u, c.r[15], c.r[8]);
    c.r[15] -= 4; m.write32_at(0x8c04b3e2u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>(-12);
    c.r[0] = read_sr(c);
    c.r[3] = 0xffffff0fu;
    c.r[12] = 0u;
    c.r[13] = c.r[12];
    c.r[0] >>= 2;
    c.r[0] >>= 2;
    c.r[0] &= 15u;
    m.write32_at(0x8c04b3f4u, c.r[15] + 8u, c.r[0]);
    c.r[0] = read_sr(c);
    c.r[0] &= c.r[3];
    c.r[0] |= 240u;
    write_sr(c, c.r[0]);
    c.r[2] = 0x8c13e044u;
    c.r[10] = m.read32(c.r[2]);
    c.t = c.r[10] == 0u;
    c.cycles += 25;
    if (!c.t) {
        c.cycles += 1;
        goto queue;
    }
    c.r[13] = 0x0d000001u;
    c.cycles += 3;
    goto finish;
queue:
    c.r[14] = c.r[10];
    c.r[14] += 8u;
    c.r[11] = m.read32(c.r[14] + 12u);
    c.r[2] = m.read32(c.r[14] + 16u);
    c.t = c.r[11] == 0u;
    c.cycles += 7;
    m.write32_at(0x8c04b418u, c.r[15] + 4u, c.r[2]);
    if (c.t) goto finish;
    c.r[3] = 0x8c04be14u;
    c.r[5] = c.r[15];
    c.r[0] = 152u;
    c.cycles += 5;
    c.pr = 0x8c04b424u;
    c.r[4] = m.read32(c.r[10] + c.r[0]);
    c.pc = 0x8c04b420u;
    bridge.state();
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15]))));
    c.t = c.r[2] == 0u;
    c.cycles += 3;
    if (!c.t) {
        c.cycles += 1;
        goto busy;
    }
    c.r[0] = m.read32(c.r[14] + 28u);
    c.t = c.r[0] == 1u;
    c.cycles += 3;
    if (!c.t) {
        c.cycles += 1;
        goto scanning;
    }
busy:
    c.r[13] = 0x0b000003u;
    c.cycles += 3;
    goto finish;
scanning:
    c.r[2] = 1u;
    c.t = static_cast<std::int32_t>(c.r[11]) > 0;
    c.r[10] = c.r[12];
    m.write32_at(0x8c04b43cu, c.r[14] + 28u, c.r[2]);
    c.cycles += 6;
    c.r[9] = c.r[12];
    if (!c.t) goto send;
    c.r[8] = 0x8c055784u;
    c.cycles += 1;
entry:
    c.r[4] = m.read32(c.r[14] + 24u);
    c.r[4] += 1u;
    m.write32_at(0x8c04b448u, c.r[14] + 24u, c.r[4]);
    c.r[4] += static_cast<std::uint32_t>(-1);
    c.r[4] <<= 2;
    c.r[3] = m.read32(c.r[14] + 8u);
    c.r[2] = m.read32(c.r[14] + 24u);
    c.r[4] <<= 2;
    c.r[4] <<= 1;
    c.t = c.r[2] == c.r[11];
    c.r[4] += c.r[3];
    c.cycles += 12;
    if (!c.t) {
        c.cycles += 1;
        goto examine;
    }
    m.write32_at(0x8c04b45cu, c.r[14] + 24u, c.r[12]);
    c.cycles += 1;
examine:
    c.r[0] = m.read32(c.r[4]);
    c.t = c.r[0] == 1u;
    c.cycles += 3;
    if (!c.t) {
        c.cycles += 1;
        goto next;
    }
    c.cycles += 2;
    c.pr = 0x8c04b468u;
    c.pc = 0x8c04b464u;
    bridge.transfer();
    c.r[13] = c.r[0];
    c.t = c.r[13] == 0u;
    c.cycles += 3;
    if (!c.t) {
        c.cycles += 1;
        goto finish;
    }
    c.r[10] += 1u;
    c.r[0] = c.r[10];
    c.t = c.r[0] == 32u;
    c.cycles += 4;
    if (c.t) {
        c.cycles += 1;
        goto send;
    }
    c.r[2] = m.read32(c.r[15] + 4u);
    c.t = c.r[10] == c.r[2];
    c.cycles += 3;
    if (c.t) {
        c.cycles += 1;
        goto send;
    }
next:
    c.r[9] += 1u;
    c.t = static_cast<std::int32_t>(c.r[9]) >= static_cast<std::int32_t>(c.r[11]);
    c.cycles += 3;
    if (!c.t) {
        c.cycles += 1;
        if (c.cycles >= c.next_event) { c.pc = 0x8c04b444u; deliver_irq(c, m); }
        goto entry;
    }
send:
    c.r[2] = 0x8c05567cu;
    c.cycles += 3;
    c.pr = 0x8c04b488u;
    c.pc = 0x8c04b484u;
    bridge.send();
    c.r[13] = c.r[0];
    c.t = c.r[13] == 0u;
    c.cycles += 2;
finish:
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[3] = read_sr(c);
    c.r[2] = 0xffffff0fu;
    c.r[0] &= 15u;
    c.r[0] <<= 2;
    c.r[3] &= c.r[2];
    c.r[0] <<= 2;
    c.r[0] |= c.r[3];
    write_sr(c, c.r[0]);
    c.t = c.r[13] == 0u;
    c.cycles += 11;
    if (c.t) {
        c.cycles += 1;
        goto epilogue;
    }
    c.r[3] = 0x8c0336a8u;
    c.r[4] = 0x8c04b3d4u;
    c.cycles += 4;
    c.pr = 0x8c04b4aau;
    c.r[5] = c.r[13];
    c.pc = 0x8c04b4a6u;
    bridge.report();
epilogue:
    c.r[0] = c.r[13];
    c.r[15] += 12u;
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[9] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[10] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[11] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[12] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[13] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 11;
    const std::uint32_t rts_target = c.pr;
    c.r[14] = m.read32(c.r[15]); c.r[15] += 4;
    c.pc = 0x8c04b4bcu;
    if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
}
// CPU adapter for 0x8C05567C (request send), taken from the generated unit
// (gen/kofxi_part_04.cpp, fn_8c05567c, 116 bytes). It mirrors the original block by block,
// including its four interleaved reads of the system pointer, the queue word it pushes and
// every cycle charge:
//   prologue   poll IRQ, push r14 (r14 = 0x8C13E044), push r13, push pr, count = *(system+12)
//   empty      count == 0 jumps to the shared tail with r13 = 0, without either call
//   parity     odd count bumps system+12 and costs 6 cycles, an even count costs 4
//   transfer   cycles += 14 and the five-argument call to 0x8C01BB58: r4 = *(system+48),
//              r5 = *(system+8), r6 = count*16, r7 = 0x8C0556F0, and r3 = system+8 PUSHED
//   after      bf.s: 4 cycles with the pushed word popped in its delay slot
//   second     cycles += 7 and 0x8C0320DC(*(system+48), *(system+160)); its success path
//              bumps system+40 with 4 more cycles
//   tail       tst/bt 2 cycles (+1 taken); on a non-zero status the 0x8C0336A8 report with
//              r4 = 0x8C05567C, r5 = status and 4 cycles (r6/r7 keep their live values)
//   epilogue   pop pr, r0 = r13, pop r13, 5 cycles, rts with r14 popped in the delay slot
// The bridge only dispatches the three guest calls; the cycle accounting is all here.
template <class Bridge>
inline void call_request_send(dream::sh4::Ctx& c, dream::Memory& m, Bridge&& bridge) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c05567cu; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c05567cu, c.r[15], c.r[14]);
    c.r[14] = 0x8c13e044u;
    c.r[15] -= 4; m.write32_at(0x8c055680u, c.r[15], c.r[13]);
    c.r[15] -= 4; m.write32_at(0x8c055682u, c.r[15], c.pr);
    c.r[4] = m.read32(c.r[14]);
    c.r[3] = m.read32(c.r[4] + 12u);
    c.t = c.r[3] == 0u;
    c.cycles += 9;
    c.r[13] = 0u;
    if (!c.t) {
        c.r[0] = m.read32(c.r[4] + 12u);
        c.t = (c.r[0] & 1u) == 0u;
        c.cycles += 3;
        if (c.t) {
            c.cycles += 1;
        } else {
            c.r[3] = m.read32(c.r[4] + 12u);
            c.r[3] += 1u;
            m.write32_at(0x8c055698u, c.r[4] + 12u, c.r[3]);
            c.cycles += 3;
        }
        c.r[3] = m.read32(c.r[14]);
        c.r[7] = 0x8c0556f0u;
        c.r[3] += 8u;
        c.r[15] -= 4; m.write32_at(0x8c0556a0u, c.r[15], c.r[3]);
        c.r[6] = m.read32(c.r[14]);
        c.r[5] = m.read32(c.r[14]);
        c.r[6] = m.read32(c.r[6] + 12u);
        c.r[4] = m.read32(c.r[14]);
        c.r[5] = m.read32(c.r[5] + 8u);
        c.r[6] <<= 2;
        c.r[6] <<= 2;
        c.cycles += 14;
        c.pr = 0x8c0556b6u;
        c.r[4] = m.read32(c.r[4] + 48u);
        c.pc = 0x8c0556b2u;
        bridge.transfer();
        c.r[13] = c.r[0];
        c.t = c.r[13] == 0u;
        c.cycles += 4;
        c.r[15] += 4;
        if (!c.t) goto tail;
        c.r[0] = 160u;
        c.r[5] = m.read32(c.r[14]);
        c.r[4] = m.read32(c.r[14]);
        c.r[5] = m.read32(c.r[5] + c.r[0]);
        c.cycles += 7;
        c.pr = 0x8c0556ccu;
        c.r[4] = m.read32(c.r[4] + 48u);
        c.pc = 0x8c0556c8u;
        bridge.second();
        c.r[13] = c.r[0];
        c.t = c.r[13] == 0u;
        c.cycles += 3;
        if (!c.t) {
            c.cycles += 1;
            goto tail;
        }
        c.r[2] = m.read32(c.r[14]);
        c.r[3] = m.read32(c.r[2] + 40u);
        c.r[3] += 1u;
        m.write32_at(0x8c0556d8u, c.r[2] + 40u, c.r[3]);
        c.cycles += 4;
    }
tail:
    c.t = c.r[13] == 0u;
    c.cycles += 2;
    if (c.t) {
        c.cycles += 1;
    } else {
        c.r[3] = 0x8c0336a8u;
        c.r[4] = 0x8c05567cu;
        c.cycles += 4;
        c.pr = 0x8c0556e6u;
        c.r[5] = c.r[13];
        c.pc = 0x8c0556e2u;
        bridge.report();
    }
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[0] = c.r[13];
    c.r[13] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    const std::uint32_t rts_target = c.pr;
    c.r[14] = m.read32(c.r[15]); c.r[15] += 4;
    c.pc = 0x8c0556ecu;
    if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
}
// CPU adapter for 0x8C0556F0 (request confirmation), taken from the generated unit
// (gen/kofxi_part_*.cpp, fn_8c0556f0, 112 bytes). It differs from 0x8C055784 in two ways that
// the recovered body cannot express on its own: the original runs inside a critical section
// (SR interrupt mask raised to 15, saved on the stack and restored) and polls for interrupts
// on every clearing-loop back-edge. Contract:
//   prologue  poll IRQ, push r14, pr, sp -= 4; save (sr >> 4) & 15 on the stack; raise the mask
//   notify    cycles += 24, then the reporter-style call to 0x8C058D0C with (*(system+152), 1)
//   loop      per iteration: cycles += 4 test, +1 taken, poll, then clear the opcode byte
//             of record base + index*16 and cycles += 8
//   finish    zero system+12 and system+36, restore SR from the saved mask, sp += 4, pop pr
//   epilogue  cycles += 17, rts with nonlocal_return
template <class Bridge>
inline void call_request_confirm(dream::sh4::Ctx& c, dream::Memory& m, Bridge&& bridge) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0556f0u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c0556f0u, c.r[15], c.r[14]);
    c.r[15] -= 4; m.write32_at(0x8c0556f2u, c.r[15], c.pr);
    c.r[15] -= 4;
    const std::uint32_t saved_mask = (read_sr(c) >> 4) & 15u;
    m.write32_at(0x8c055700u, c.r[15], saved_mask);
    // `stc sr`/`ldc sr` go through read_sr/write_sr: they merge and refresh the cached T, and
    // touching IMASK forces an interrupt poll. Reading c.sr directly would desync T.
    write_sr(c, (read_sr(c) & 0xffffff0fu) | 0xf0u);  // raise the mask: the section is critical
    c.r[14] = 0x8c13e044u;
    c.r[5] = 1u;
    c.r[0] = 152u;
    const std::uint32_t system = m.read32(c.r[14]);
    const std::uint32_t counter = m.read32(system + 44u) + 1u;
    m.write32_at(0x8c055716u, system + 44u, counter);
    c.r[2] = system;
    c.r[3] = counter;
    c.cycles += 24;
    // The original loads the system pointer again for the call argument (`mov.l @r14,r4`),
    // so this is a second read of the global, not a reuse of the value above.
    const std::uint32_t notifier_system = m.read32(c.r[14]);
    bridge.notify(m.read32(notifier_system + 152u), 1u, 0x8c055720u);
    c.r[5] = 0u;
    c.cycles += 3;
    std::uint32_t index = 0u;
    for (;;) {
        const std::uint32_t pointer = m.read32(c.r[14]);
        const std::uint32_t total = m.read32(pointer + 12u);
        c.r[2] = pointer;
        c.r[3] = total;
        c.cycles += 4;
        c.t = static_cast<std::int32_t>(index) >= static_cast<std::int32_t>(total);
        if (c.t)
            break;
        c.cycles += 1;
        if (c.cycles >= c.next_event) { c.pc = 0x8c055726u; deliver_irq(c, m); }
        const std::uint32_t base = m.read32(m.read32(c.r[14]) + 8u);
        c.r[2] = index * 16u;
        c.r[4] = index + 1u;
        c.r[2] += base;
        m.write8_at(0x8c055734u, c.r[2], static_cast<std::uint8_t>(c.r[5]));
        c.cycles += 8;
        index += 1u;
    }
    c.r[2] = read_sr(c);
    c.r[1] = m.read32(c.r[14]);
    m.write32_at(0x8c055742u, c.r[1] + 12u, c.r[5]);
    c.r[3] = m.read32(c.r[14]);
    m.write32_at(0x8c055746u, c.r[3] + 36u, c.r[5]);
    c.r[0] = m.read32(c.r[15]);
    c.r[3] = 0xffffff0fu;  // the mask constant loaded for the AND below
    c.r[0] = (c.r[0] & 15u) << 4;
    c.r[2] &= c.r[3];
    c.r[0] |= c.r[2];
    write_sr(c, c.r[0]);
    c.r[15] += 4;
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 17;
    const std::uint32_t rts_target = c.pr;
    c.r[14] = m.read32(c.r[15]); c.r[15] += 4;
    c.pc = 0x8c05575cu;  // the rts instruction
    if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
}

// (gen/kofxi_part_04.cpp, fn_8c055784, 102 bytes). The original delegates the 14-byte
// copy to the real libc_memmove at 0x8C0FC7E0, so Ctx equivalence requires calling it:
// its leftovers in r0..r7, its cycles and its IRQ polls are part of the contract. The
// copy therefore happens exactly once, at the original call site, through `bridge`.
//
// The recovered semantics stay in the C stages the body already used: `begin` (full-queue
// check, index bump, opcode byte) and `finish` (clear the entry, drop one pending). They
// are called around the single copy, in the original order: opcode byte, copy, bookkeeping.
//
// Contract, with the branch charge shared by both paths:
//   prologue  poll IRQ at 0x8C055784, push r14/r13/r12/pr (16-byte frame)
//   branch    r2 = 32, r1 = pending, T = (int32)pending >= 32, r14 = 0, cycles += 12
//   full      r14 = 0x0A000001, report through the bridge (pr = 0x8C0557DE), 3 + 2 + 4
//   success   cycles += 17, memmove call site (pr = 0x8C0557C4), then 7 + 2 + 1
//   epilogue  pop pr, r0 = r14, pop r12, r13, cycles += 6, rts with nonlocal_return
//
// Still unvalidated until the Ctx differential harness runs (success / error / IRQ): the
// live context receives the callee's r0..r7 and cycles, but not its other side effects.
template <class Bridge>
inline void call_request_transfer(dream::sh4::Ctx& c, dream::Memory& m, Bridge&& bridge) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c055784u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c055784u, c.r[15], c.r[14]);
    c.r[15] -= 4; m.write32_at(0x8c05578au, c.r[15], c.r[13]);
    c.r[15] -= 4; m.write32_at(0x8c05578eu, c.r[15], c.r[12]);
    c.r[15] -= 4; m.write32_at(0x8c055790u, c.r[15], c.pr);
    const std::uint32_t entry = c.r[4];
    c.r[13] = entry;
    // The stages return the values they already read: rebuilding the context from them keeps
    // the ordered access trace identical to the original's, with no duplicated reads.
    std::uint32_t destination = 0u, system = 0u, pending = 0u;
    const std::uint32_t status = bridge.begin(entry, &destination, &system, &pending);
    const bool full = status != 0u;
    c.r[1] = pending;
    c.r[2] = 32u;
    c.r[3] = 0x8c13e044u;
    c.r[14] = 0;
    c.cycles += 12;  // the branch instruction, on both paths

    if (full) {
        c.r[2] = 0x8c0336a8u;  // loaded at the reporter call site
        c.r[14] = status;
        c.cycles += 3 + 2 + 4;  // bra, bt and the jsr charge precede the call
        bridge.report(c.r[14]);
    } else {
        c.cycles += 17;  // jsr charge before the transfer call
        bridge.memmove(destination + 2u, entry + 12u, 14u);
        std::uint32_t finish_system = 0u, finish_count = 0u;
        (void)bridge.finish(entry, &finish_system, &finish_count);
        // The original reloads these three after the transfer call.
        c.r[1] = 0x8c13e044u;
        c.r[2] = finish_count;
        c.r[3] = finish_system;
        c.cycles += 7 + 2 + 1;
    }
    c.pr = m.read32(c.r[15]);    c.r[15] += 4;
    c.r[0] = c.r[14];
    c.r[12] = m.read32(c.r[15]); c.r[15] += 4;
    c.r[13] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 6;
    const std::uint32_t rts_target = c.pr;
    c.r[14] = m.read32(c.r[15]); c.r[15] += 4;
    c.pc = 0x8c0557e6u;  // the rts instruction: where the original leaves pc
    if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
}
}  // namespace kofxi
