#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
// Allocator instruction contracts; explicit callees, not semantic C allocator binding.
namespace kofxi {
template<class Callee>
inline void call_effect_allocation(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b16d4u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c0b16d4u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-28));
    m.write32_at(0x8c0b16d8u, c.r[15] + 24u, c.r[4]);
    m.write32_at(0x8c0b16dau, c.r[15] + 20u, c.r[5]);
    m.write32_at(0x8c0b16dcu, c.r[15] + 16u, c.r[6]);
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(14);
    m.write16_at(0x8c0b16e2u, c.r[2], static_cast<std::uint16_t>(c.r[7]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 11;
    if (c.t) { c.cycles += 1; goto L_8c0b16fc; }
    c.r[0] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>(220);
    c.r[0] = m.read32(c.r[1] + c.r[0]);
    c.r[0] &= 12u;
    c.r[0] >>= 2;
    m.write8_at(0x8c0b16f4u, c.r[15] + 3u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 8;
    {
        /* nop */
        goto L_8c0b1700;
    }
L_8c0b16fc:
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write8_at(0x8c0b16feu, c.r[15] + 3u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 2;
L_8c0b1700:
    c.r[3] = m.read32(c.r[15] + 24u);
    c.r[15] -= 4; m.write32_at(0x8c0b1702u, c.r[15], c.r[3]);
    c.r[7] = static_cast<std::uint32_t>(1548);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 7u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[6] = c.r[0];
    c.r[6] += static_cast<std::uint32_t>(45);
    c.r[5] = 0x8c111628u;
    c.r[4] = m.read32(c.r[15] + 20u);
    c.r[3] = 0x8c079918u;
    c.cycles += 12;
    {
        c.pr = 0x8c0b1718u;
        /* nop */
        c.pc = 0x8c0b1714u; callee(c,m,0x8c079918u);
    }
    c.r[15] += static_cast<std::uint32_t>(4);
    m.write32_at(0x8c0b171au, c.r[15] + 8u, c.r[0]);
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c0b172a; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(28);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0b172a:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[3] = m.read32(c.r[2] + 16u);
    m.write32_at(0x8c0b172eu, c.r[15] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(1500);
    m.write32_at(0x8c0b1736u, c.r[2] + c.r[0], c.r[3]);
    c.r[6] = m.read32(c.r[15] + 20u);
    c.r[5] = m.read32(c.r[15] + 36u);
    c.r[4] = m.read32(c.r[15] + 8u);
    c.cycles += 12;
    {
        c.pr = 0x8c0b1742u;
        /* nop */
        c.pc = 0x8c0b173eu; callee(c,m,0x8c0b0cccu);
    }
    c.r[2] = m.read32(c.r[15] + 36u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b1764; }
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[1] = static_cast<std::uint32_t>(1516);
    c.r[1] += c.r[3];
    m.write16_at(0x8c0b1750u, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1518);
    m.write16_at(0x8c0b175au, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[5] = m.read32(c.r[15] + 36u);
    c.r[4] = m.read32(c.r[15] + 4u);
    c.cycles += 14;
    {
        c.pr = 0x8c0b1764u;
        /* nop */
        c.pc = 0x8c0b1760u; callee(c,m,0x8c0b1370u);
    }
L_8c0b1764:
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[15] += static_cast<std::uint32_t>(28);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

template<class Callee>
inline void call_projectile_allocation(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b13fcu; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c0b13fcu, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-48));
    m.write32_at(0x8c0b1400u, c.r[15] + 44u, c.r[4]);
    m.write32_at(0x8c0b1402u, c.r[15] + 40u, c.r[5]);
    m.write32_at(0x8c0b1404u, c.r[15] + 36u, c.r[6]);
    m.write32_at(0x8c0b1406u, c.r[15] + 32u, c.r[7]);
    c.r[3] = m.read32(c.r[15] + 60u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 9;
    if (c.t) { c.cycles += 1; goto L_8c0b143c; }
    c.r[0] = m.read32(c.r[15] + 60u);
    c.r[1] = static_cast<std::uint32_t>(220);
    c.r[0] = m.read32(c.r[1] + c.r[0]);
    c.r[0] &= 12u;
    c.r[0] >>= 2;
    m.write8_at(0x8c0b1418u, c.r[15] + 11u, static_cast<std::uint8_t>(c.r[0]));
    c.r[4] = m.read32(c.r[15] + 60u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.cycles += 11;
    {
        c.pr = 0x8c0b1424u;
        /* nop */
        c.pc = 0x8c0b1420u; callee(c,m,0x8c0b114cu);
    }
    m.write16_at(0x8c0b1424u, c.r[15] + 8u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(c.r[0])));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c0b1436; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(48);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0b1436:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c0b1440;
    }
L_8c0b143c:
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write8_at(0x8c0b143eu, c.r[15] + 11u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 2;
L_8c0b1440:
    c.r[3] = m.read32(c.r[15] + 44u);
    c.r[15] -= 4; m.write32_at(0x8c0b1442u, c.r[15], c.r[3]);
    c.r[7] = static_cast<std::uint32_t>(1548);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 15u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[6] = c.r[0];
    c.r[6] <<= 2;
    c.r[0] = 0x8c12c0f4u;
    c.r[6] = m.read32(c.r[6] + c.r[0]);
    c.r[5] = 0x8c111618u;
    c.r[4] = m.read32(c.r[15] + 40u);
    c.r[3] = 0x8c079918u;
    c.cycles += 14;
    {
        c.pr = 0x8c0b145cu;
        /* nop */
        c.pc = 0x8c0b1458u; callee(c,m,0x8c079918u);
    }
    c.r[15] += static_cast<std::uint32_t>(4);
    m.write32_at(0x8c0b145eu, c.r[15] + 28u, c.r[0]);
    c.r[3] = m.read32(c.r[15] + 44u);
    c.r[15] -= 4; m.write32_at(0x8c0b1462u, c.r[15], c.r[3]);
    c.r[7] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 15u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[6] = c.r[0];
    c.r[6] <<= 2;
    c.r[0] = 0x8c12c104u;
    c.r[6] = m.read32(c.r[6] + c.r[0]);
    c.r[5] = 0x8c111620u;
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[3] = 0x8c079918u;
    c.cycles += 16;
    {
        c.pr = 0x8c0b147cu;
        /* nop */
        c.pc = 0x8c0b1478u; callee(c,m,0x8c079918u);
    }
    c.r[15] += static_cast<std::uint32_t>(4);
    m.write32_at(0x8c0b147eu, c.r[15] + 24u, c.r[0]);
    c.r[3] = m.read32(c.r[15] + 28u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c0b148c; }
    c.r[3] = m.read32(c.r[15] + 24u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c0b14cc; }
L_8c0b148c:
    c.r[3] = m.read32(c.r[15] + 28u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b149a; }
    c.r[4] = m.read32(c.r[15] + 28u);
    c.r[3] = 0x8c079a54u;
    c.cycles += 4;
    {
        c.pr = 0x8c0b149au;
        /* nop */
        c.pc = 0x8c0b1496u; callee(c,m,0x8c079a54u);
    }
L_8c0b149a:
    c.r[2] = m.read32(c.r[15] + 24u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b14a8; }
    c.r[4] = m.read32(c.r[15] + 24u);
    c.r[3] = 0x8c079a54u;
    c.cycles += 4;
    {
        c.pr = 0x8c0b14a8u;
        /* nop */
        c.pc = 0x8c0b14a4u; callee(c,m,0x8c079a54u);
    }
L_8c0b14a8:
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(48);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0b14cc:
    c.r[2] = m.read32(c.r[15] + 60u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b1520; }
    c.r[4] = m.read32(c.r[15] + 60u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.cycles += 5;
    {
        c.pr = 0x8c0b14dcu;
        /* nop */
        c.pc = 0x8c0b14d8u; callee(c,m,0x8c0b11a6u);
    }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(c.r[0])));
    m.write32_at(0x8c0b14deu, c.r[15] + 12u, c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 11u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[3] = static_cast<std::uint32_t>(504);
    c.macl = (c.r[0] & 0xffffu) * (c.r[3] & 0xffffu);
    c.r[0] = c.macl;
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[2] <<= 2;
    c.r[1] = 0x8c27cc54u;
    c.r[0] += c.r[1];
    c.r[2] += c.r[0];
    c.r[0] = m.read32(c.r[15] + 28u);
    m.write32_at(0x8c0b14f6u, c.r[2], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 11u))));
    c.r[0] = c.r[0] & 0xffu;
    c.macl = (c.r[0] & 0xffffu) * (c.r[3] & 0xffffu);
    c.r[0] = c.macl;
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[2] <<= 2;
    c.r[3] = 0x8c27cc74u;
    c.r[0] += c.r[3];
    c.r[2] += c.r[0];
    c.r[3] = m.read32(c.r[15] + 24u);
    m.write32_at(0x8c0b150cu, c.r[2], c.r[3]);
    c.cycles += 27;
    {
        /* nop */
        goto L_8c0b1524;
    }
L_8c0b1520:
    c.r[1] = static_cast<std::uint32_t>((-1));
    m.write32_at(0x8c0b1522u, c.r[15] + 12u, c.r[1]);
    c.cycles += 2;
L_8c0b1524:
    c.r[3] = m.read32(c.r[15] + 24u);
    c.r[2] = m.read32(c.r[15] + 28u);
    c.r[1] = m.read32(c.r[2] + 16u);
    m.write32_at(0x8c0b152au, c.r[3] + 16u, c.r[1]);
    c.r[3] = m.read32(c.r[15] + 24u);
    c.r[2] = m.read32(c.r[3] + 16u);
    m.write32_at(0x8c0b1530u, c.r[15] + 16u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(1500);
    m.write32_at(0x8c0b1538u, c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(1508);
    m.write8_at(0x8c0b1540u, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(1504);
    m.write16_at(0x8c0b1548u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[6] = m.read32(c.r[15] + 40u);
    c.r[5] = m.read32(c.r[15] + 60u);
    c.r[4] = m.read32(c.r[15] + 24u);
    c.cycles += 24;
    {
        c.pr = 0x8c0b1554u;
        /* nop */
        c.pc = 0x8c0b1550u; callee(c,m,0x8c0b0cccu);
    }
    c.r[2] = m.read32(c.r[15] + 60u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b15c4; }
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[0] = static_cast<std::uint32_t>(52);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1516);
    m.write16_at(0x8c0b1562u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[0] = static_cast<std::uint32_t>(56);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1518);
    m.write16_at(0x8c0b156cu, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[5] = m.read32(c.r[15] + 60u);
    c.r[4] = m.read32(c.r[15] + 16u);
    c.cycles += 14;
    {
        c.pr = 0x8c0b1576u;
        /* nop */
        c.pc = 0x8c0b1572u; callee(c,m,0x8c0b1370u);
    }
    c.r[2] = m.read32(c.r[15] + 44u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b15c4; }
    c.r[3] = m.read32(c.r[15] + 44u);
    c.r[2] = m.read32(c.r[3] + 16u);
    m.write32_at(0x8c0b1580u, c.r[15] + 20u, c.r[2]);
    c.r[0] = m.read32(c.r[15] + 60u);
    c.r[1] = static_cast<std::uint32_t>(220);
    c.r[0] = m.read32(c.r[1] + c.r[0]);
    c.r[0] &= 63u;
    m.write32_at(0x8c0b158au, c.r[15], c.r[0]);
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[2] = static_cast<std::uint32_t>(220);
    c.r[0] = m.read32(c.r[2] + c.r[0]);
    c.cycles += 13;
    {
        /* nop */
        goto L_8c0b15a2;
    }
L_8c0b15a2:
    c.r[0] &= 63u;
    m.write32_at(0x8c0b15a4u, c.r[15] + 4u, c.r[0]);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = m.read32(c.r[15]);
    c.t = c.r[0] == c.r[3];
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0b15c4; }
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[0] = m.read32(c.r[15]);
    c.r[1] = static_cast<std::uint32_t>(1506);
    c.r[1] += c.r[3];
    m.write16_at(0x8c0b15b6u, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[0] = static_cast<std::uint32_t>(1506);
    c.r[1] = 0x00008000u;
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[3] + c.r[0]))));
    c.r[2] |= c.r[1];
    m.write16_at(0x8c0b15c2u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.cycles += 11;
L_8c0b15c4:
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[15] += static_cast<std::uint32_t>(48);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
