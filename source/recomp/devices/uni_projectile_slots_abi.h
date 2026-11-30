#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// CPU loop/register/stack contract sharing semantic C slot reads.
namespace kofxi {
inline void call_projectile_slot_count(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b114cu; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-12));
    m.write32_at(0x8c0b114eu, c.r[15] + 8u, c.r[4]);
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[0] &= 12u;
    c.r[0] >>= 2;
    m.write8_at(0x8c0b1156u, c.r[15] + 1u, static_cast<std::uint8_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write16_at(0x8c0b115au, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0b115eu, c.r[15] + 4u, c.r[3]);
    c.cycles += 12;
    {
        /* nop */
        goto L_8c0b118a;
    }
L_8c0b1164:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 1u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[3] = static_cast<std::uint32_t>(504);
    c.macl = (c.r[0] & 0xffffu) * (c.r[3] & 0xffffu);
    c.r[0] = c.macl;
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[2] <<= 2;
    c.r[1] = 0x8c27cc54u;
    c.r[0] += c.r[1];
    c.r[2] += c.r[0];
    c.r[2] = uni_projectile_slot_read(c.macl/504u,(c.r[2]-0x8C27CC54u-c.macl)/4u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 13;
    if (!c.t) { c.cycles += 1; goto L_8c0b1184; }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 2u))));
    c.r[0] += static_cast<std::uint32_t>(1);
    m.write16_at(0x8c0b1182u, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.cycles += 3;
L_8c0b1184:
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c0b1188u, c.r[15] + 4u, c.r[3]);
    c.cycles += 3;
L_8c0b118a:
    c.r[2] = static_cast<std::uint32_t>(8);
    c.r[1] = m.read32(c.r[15] + 4u);
    c.t = static_cast<std::int32_t>(c.r[1]) >= static_cast<std::int32_t>(c.r[2]);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0b1164u; deliver_irq(c, m); } goto L_8c0b1164; }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 2u))));
    c.r[15] += static_cast<std::uint32_t>(12);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

inline void call_projectile_first_slot(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b11a6u; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-12));
    m.write32_at(0x8c0b11a8u, c.r[15] + 8u, c.r[4]);
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[0] &= 12u;
    c.r[0] >>= 2;
    m.write8_at(0x8c0b11b0u, c.r[15] + 3u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0b11b4u, c.r[15] + 4u, c.r[3]);
    c.cycles += 10;
    {
        /* nop */
        goto L_8c0b11e2;
    }
L_8c0b11ba:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 3u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[3] = static_cast<std::uint32_t>(504);
    c.macl = (c.r[0] & 0xffffu) * (c.r[3] & 0xffffu);
    c.r[0] = c.macl;
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[2] <<= 2;
    c.r[1] = 0x8c27cc54u;
    c.r[0] += c.r[1];
    c.r[2] += c.r[0];
    c.r[2] = uni_projectile_slot_read(c.macl/504u,(c.r[2]-0x8C27CC54u-c.macl)/4u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 13;
    if (!c.t) { c.cycles += 1; goto L_8c0b11dc; }
    c.r[0] = m.read32(c.r[15] + 4u);
    c.r[15] += static_cast<std::uint32_t>(12);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0b11dc:
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c0b11e0u, c.r[15] + 4u, c.r[3]);
    c.cycles += 3;
L_8c0b11e2:
    c.r[2] = static_cast<std::uint32_t>(8);
    c.r[1] = m.read32(c.r[15] + 4u);
    c.t = static_cast<std::int32_t>(c.r[1]) >= static_cast<std::int32_t>(c.r[2]);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0b11bau; deliver_irq(c, m); } goto L_8c0b11ba; }
    c.r[0] = static_cast<std::uint32_t>((-1));
    c.r[15] += static_cast<std::uint32_t>(12);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
