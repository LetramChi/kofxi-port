#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// Normal-entry CPU contracts; external heap word accesses share semantic C stages.
// Bind HAL to the same RAM. Private stack accesses retain the original order.
namespace kofxi {
inline void call_task_heap_take(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c079cd8u; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-20));
    m.write32_at(0x8c079cdau, c.r[15] + 16u, c.r[4]);
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079cdeu, c.r[15], c.r[0]);
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] += static_cast<std::uint32_t>(3);
    c.t = static_cast<std::int32_t>(c.r[2]) >= 0;
    c.cycles += 8;
    if (c.t) { c.cycles += 1; goto L_8c079cea; }
    c.r[2] += static_cast<std::uint32_t>(3);
    c.cycles += 1;
L_8c079cea:
    c.t = c.r[2] & 1u; c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(c.r[2]) >> 1);
    c.t = c.r[2] & 1u; c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(c.r[2]) >> 1);
    m.write32_at(0x8c079ceeu, c.r[15] + 16u, c.r[2]);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c079cfc; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079cfc:
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] <<= 2;
    c.r[2] += static_cast<std::uint32_t>(8);
    m.write32_at(0x8c079d02u, c.r[15] + 16u, c.r[2]);
    c.r[1] = 0x8c213c50u;
    c.r[3] = uni_heap_word_read(c.r[1]);
    m.write32_at(0x8c079d08u, c.r[15] + 8u, c.r[3]);
    m.write32_at(0x8c079d0au, c.r[15] + 12u, c.r[3]);
    c.cycles += 10;
    {
        /* nop */
        goto L_8c079dfe;
    }
L_8c079d14:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[1] + 4u);
    c.r[2] = m.read32(c.r[15] + 16u);
    c.t = static_cast<std::int32_t>(c.r[2]) > static_cast<std::int32_t>(c.r[3]);
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c079dde; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3] + 4u);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.t = c.r[1] == c.r[2];
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c079d5a; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] = 0u - c.r[2];
    uni_heap_word_write(c.r[3] + 4u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[1] = uni_heap_word_read(c.r[3]);
    c.t = c.r[1] == c.r[2];
    c.cycles += 9;
    if (!c.t) { c.cycles += 1; goto L_8c079d40; }
    c.r[3] = m.read32(c.r[15]);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c079d3eu, c.r[15], c.r[3]);
    c.cycles += 3;
L_8c079d40:
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x8c193448u;
    c.r[1] = uni_heap_word_read(c.r[2]);
    c.t = c.r[1] >= c.r[3];
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c079d50; }
    c.r[0] = m.read32(c.r[15]);
    c.r[0] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c079d4eu, c.r[15], c.r[0]);
    c.cycles += 3;
L_8c079d50:
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[0] += static_cast<std::uint32_t>(8);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079d5a:
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] += static_cast<std::uint32_t>(8);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = uni_heap_word_read(c.r[3] + 4u);
    c.t = c.r[2] > c.r[1];
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c079dde; }
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[2] += c.r[3];
    m.write32_at(0x8c079d6cu, c.r[15] + 4u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = uni_heap_word_read(c.r[3]);
    c.t = (c.r[1] & c.r[1]) == 0;
    c.cycles += 8;
    if (!c.t) { c.cycles += 1; goto L_8c079d84; }
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = static_cast<std::uint32_t>(0);
    uni_heap_word_write(c.r[2], c.r[3]);
    c.cycles += 5;
    {
        /* nop */
        goto L_8c079d8c;
    }
L_8c079d84:
    c.r[1] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3]);
    uni_heap_word_write(c.r[1], c.r[2]);
    c.cycles += 4;
L_8c079d8c:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[1] = m.read32(c.r[15] + 12u);
    c.t = c.r[1] == c.r[3];
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c079d9a; }
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 4u);
    uni_heap_word_write(c.r[2], c.r[3]);
    c.cycles += 3;
L_8c079d9a:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.r[3] = uni_heap_word_read(c.r[3] + 4u);
    c.r[3] -= c.r[1];
    uni_heap_word_write(c.r[2] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 4u);
    uni_heap_word_write(c.r[2], c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] = 0u - c.r[3];
    uni_heap_word_write(c.r[2] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = uni_heap_word_read(c.r[2]);
    c.t = c.r[1] == c.r[3];
    c.cycles += 18;
    if (!c.t) { c.cycles += 1; goto L_8c079dc4; }
    c.r[2] = m.read32(c.r[15]);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c079dc2u, c.r[15], c.r[2]);
    c.cycles += 3;
L_8c079dc4:
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = 0x8c193448u;
    c.r[1] = uni_heap_word_read(c.r[3]);
    c.t = c.r[1] >= c.r[2];
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c079dd4; }
    c.r[0] = m.read32(c.r[15]);
    c.r[0] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c079dd2u, c.r[15], c.r[0]);
    c.cycles += 3;
L_8c079dd4:
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[0] += static_cast<std::uint32_t>(8);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079dde:
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3]);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c079df4; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079df4:
    c.r[3] = m.read32(c.r[15] + 12u);
    m.write32_at(0x8c079df6u, c.r[15] + 8u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[2]);
    m.write32_at(0x8c079dfcu, c.r[15] + 12u, c.r[3]);
    c.cycles += 5;
L_8c079dfe:
    c.cycles += 2;
    {
        /* nop */
        if (c.cycles >= c.next_event) { c.pc = 0x8c079d14u; deliver_irq(c, m); } goto L_8c079d14;
    }
}

inline void call_task_heap_release(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c079e08u; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-16));
    m.write32_at(0x8c079e0au, c.r[15] + 12u, c.r[4]);
    c.r[1] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079e0eu, c.r[15], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 7;
    if (!c.t) { c.cycles += 1; goto L_8c079e1c; }
    c.r[15] += static_cast<std::uint32_t>(16);
    c.cycles += 3;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079e1c:
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[3] += static_cast<std::uint32_t>((-8));
    m.write32_at(0x8c079e20u, c.r[15] + 12u, c.r[3]);
    c.r[1] = 0x8c213c50u;
    c.r[2] = uni_heap_word_read(c.r[1]);
    m.write32_at(0x8c079e26u, c.r[15] + 4u, c.r[2]);
    m.write32_at(0x8c079e28u, c.r[15] + 8u, c.r[2]);
    c.cycles += 9;
    {
        /* nop */
        goto L_8c079e5a;
    }
L_8c079e34:
    c.r[1] = m.read32(c.r[15] + 8u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.t = c.r[3] == c.r[1];
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c079e40; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c079e5e;
    }
L_8c079e40:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[3] = uni_heap_word_read(c.r[2]);
    c.r[1] = m.read32(c.r[15] + 8u);
    c.t = c.r[1] == c.r[3];
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c079e50; }
    c.r[3] = m.read32(c.r[15]);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c079e4eu, c.r[15], c.r[3]);
    c.cycles += 3;
L_8c079e50:
    c.r[2] = m.read32(c.r[15] + 8u);
    m.write32_at(0x8c079e52u, c.r[15] + 4u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[2] = uni_heap_word_read(c.r[3]);
    m.write32_at(0x8c079e58u, c.r[15] + 8u, c.r[2]);
    c.cycles += 5;
L_8c079e5a:
    c.cycles += 2;
    {
        /* nop */
        if (c.cycles >= c.next_event) { c.pc = 0x8c079e34u; deliver_irq(c, m); } goto L_8c079e34;
    }
L_8c079e5e:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[1] + 4u);
    c.t = static_cast<std::int32_t>(c.r[3]) >= 0;
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c079e70; }
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3] + 4u);
    c.r[2] = 0u - c.r[2];
    uni_heap_word_write(c.r[1] + 4u, c.r[2]);
    c.cycles += 5;
L_8c079e70:
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[3] = uni_heap_word_read(c.r[3] + 4u);
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[2] += c.r[3];
    c.r[1] = m.read32(c.r[15] + 12u);
    c.t = c.r[2] == c.r[1];
    c.cycles += 7;
    if (!c.t) { c.cycles += 1; goto L_8c079e9e; }
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = uni_heap_word_read(c.r[2] + 4u);
    c.t = static_cast<std::int32_t>(c.r[3]) > 0;
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c079e9e; }
    c.r[1] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3]);
    uni_heap_word_write(c.r[1], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[2] + 4u);
    c.r[1] = uni_heap_word_read(c.r[3] + 4u);
    c.r[1] += c.r[2];
    uni_heap_word_write(c.r[3] + 4u, c.r[1]);
    c.r[3] = m.read32(c.r[15] + 4u);
    m.write32_at(0x8c079e9cu, c.r[15] + 12u, c.r[3]);
    c.cycles += 12;
L_8c079e9e:
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[2] + 4u);
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[1] += c.r[3];
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[2]);
    c.t = c.r[1] == c.r[3];
    c.cycles += 8;
    if (!c.t) { c.cycles += 1; goto L_8c079ed2; }
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[1]);
    c.r[2] = uni_heap_word_read(c.r[3] + 4u);
    c.t = static_cast<std::int32_t>(c.r[2]) > 0;
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c079ed2; }
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = uni_heap_word_read(c.r[3]);
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[3] = uni_heap_word_read(c.r[0] + 4u);
    c.r[2] = uni_heap_word_read(c.r[2] + 4u);
    c.r[2] += c.r[3];
    uni_heap_word_write(c.r[1] + 4u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[1] = uni_heap_word_read(c.r[2]);
    c.r[0] = uni_heap_word_read(c.r[1]);
    uni_heap_word_write(c.r[3], c.r[0]);
    c.cycles += 13;
L_8c079ed2:
    c.r[15] += static_cast<std::uint32_t>(16);
    c.cycles += 3;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

}
