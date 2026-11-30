#pragma once
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"

// CPU contract adapters for the creation helper bodies. Internal callees are
// explicit callbacks; this file does not activate the semantic C allocators.
// Derived from translated instruction contracts and checked against SH-4.
namespace kofxi {
template<class Callee>
inline void call_creation_effect(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0967f0u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c0967f0u, c.r[15], c.r[8]);
    c.r[15] -= 4; m.write32_at(0x8c0967f2u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-20));
    c.r[3] = c.r[15];
    c.r[3] += static_cast<std::uint32_t>(18);
    m.write16_at(0x8c0967fau, c.r[3], static_cast<std::uint16_t>(c.r[4]));
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(16);
    m.write16_at(0x8c096800u, c.r[2], static_cast<std::uint16_t>(c.r[5]));
    c.r[3] = c.r[15];
    c.r[3] += static_cast<std::uint32_t>(14);
    m.write16_at(0x8c096806u, c.r[3], static_cast<std::uint16_t>(c.r[6]));
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(12);
    m.write16_at(0x8c09680cu, c.r[2], static_cast<std::uint16_t>(c.r[7]));
    c.r[3] = m.read32(c.r[15] + 32u);
    c.r[2] = 0x01e08000u;
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.t = (c.r[1] & c.r[2]) == 0;
    c.cycles += 21;
    if (c.t) { c.cycles += 1; goto L_8c096892; }
    c.r[5] = m.read32(c.r[15] + 32u);
    c.r[0] = static_cast<std::uint32_t>(1521);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 32u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0d0c60u;
    c.cycles += 9;
    {
        c.pr = 0x8c09682cu;
        /* nop */
        c.pc = 0x8c096828u; callee(c, m, 0x8c0d0c60u);
    }
    m.write32_at(0x8c09682cu, c.r[15], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 16u))));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c096870; }
    c.r[3] = m.read32(c.r[15] + 32u);
    c.r[15] -= 4; m.write32_at(0x8c096836u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c09683cu, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.r[7] = c.r[0];
    c.r[6] = 0x8c096074u;
    c.r[5] = 0x01000000u;
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[3] = 0x8c0b16d4u;
    c.cycles += 13;
    {
        c.pr = 0x8c09684eu;
        /* nop */
        c.pc = 0x8c09684au; callee(c, m, 0x8c0b16d4u);
    }
    c.r[15] += static_cast<std::uint32_t>(8);
    m.write32_at(0x8c096850u, c.r[15] + 8u, c.r[0]);
    c.cycles += 4;
    {
        /* nop */
        goto L_8c09688e;
    }
L_8c096870:
    c.r[2] = m.read32(c.r[15] + 32u);
    c.r[15] -= 4; m.write32_at(0x8c096872u, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c096878u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.r[7] = c.r[0];
    c.r[6] = 0x8c096074u;
    c.r[5] = 0x00800000u;
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[3] = 0x8c0b16d4u;
    c.cycles += 13;
    {
        c.pr = 0x8c09688au;
        /* nop */
        c.pc = 0x8c096886u; callee(c, m, 0x8c0b16d4u);
    }
    c.r[15] += static_cast<std::uint32_t>(8);
    m.write32_at(0x8c09688cu, c.r[15] + 8u, c.r[0]);
    c.cycles += 2;
L_8c09688e:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c0968fa;
    }
L_8c096892:
    c.r[4] = m.read32(c.r[15] + 32u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a377au;
    c.cycles += 6;
    {
        c.pr = 0x8c09689eu;
        /* nop */
        c.pc = 0x8c09689au; callee(c, m, 0x8c0a377au);
    }
    m.write32_at(0x8c09689eu, c.r[15], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 16u))));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c0968dc; }
    c.r[3] = m.read32(c.r[15] + 32u);
    c.r[15] -= 4; m.write32_at(0x8c0968a8u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c0968aeu, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.r[7] = c.r[0];
    c.r[6] = 0x8c096074u;
    c.r[5] = static_cast<std::uint32_t>(8192);
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[3] = 0x8c0b16d4u;
    c.cycles += 13;
    {
        c.pr = 0x8c0968c0u;
        /* nop */
        c.pc = 0x8c0968bcu; callee(c, m, 0x8c0b16d4u);
    }
    c.r[15] += static_cast<std::uint32_t>(8);
    m.write32_at(0x8c0968c2u, c.r[15] + 8u, c.r[0]);
    c.cycles += 4;
    {
        /* nop */
        goto L_8c0968fa;
    }
L_8c0968dc:
    c.r[2] = m.read32(c.r[15] + 32u);
    c.r[15] -= 4; m.write32_at(0x8c0968deu, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c0968e4u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.r[7] = c.r[0];
    c.r[6] = 0x8c096074u;
    c.r[5] = static_cast<std::uint32_t>(4096);
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[3] = 0x8c0b16d4u;
    c.cycles += 13;
    {
        c.pr = 0x8c0968f6u;
        /* nop */
        c.pc = 0x8c0968f2u; callee(c, m, 0x8c0b16d4u);
    }
    c.r[15] += static_cast<std::uint32_t>(8);
    m.write32_at(0x8c0968f8u, c.r[15] + 8u, c.r[0]);
    c.cycles += 2;
L_8c0968fa:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c096904; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096a90;
    }
L_8c096904:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[2] = m.read32(c.r[3] + 16u);
    m.write32_at(0x8c096908u, c.r[15] + 4u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 18u))));
    c.r[1] = static_cast<std::uint32_t>(240);
    c.r[1] += c.r[3];
    m.write16_at(0x8c096912u, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 12u))));
    c.r[1] = static_cast<std::uint32_t>(1008);
    c.r[1] += c.r[3];
    m.write32_at(0x8c09691cu, c.r[1], c.r[0]);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 28u))));
    c.r[1] = static_cast<std::uint32_t>(1012);
    c.r[1] += c.r[3];
    m.write32_at(0x8c096926u, c.r[1], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.t = c.r[0] == static_cast<std::uint32_t>(0);
    c.cycles += 22;
    if (c.t) { c.cycles += 1; goto L_8c09694c; }
    c.t = c.r[0] == static_cast<std::uint32_t>(1);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c09699e; }
    c.t = c.r[0] == static_cast<std::uint32_t>(2);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c0969dc; }
    c.t = c.r[0] == static_cast<std::uint32_t>(3);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096a0c; }
    c.t = c.r[0] == static_cast<std::uint32_t>(4);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096a30; }
    c.t = c.r[0] == static_cast<std::uint32_t>(5);
    c.cycles += 2;
    if (!c.t) { c.cycles += 1; goto L_8c096948; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096a54;
    }
L_8c096948:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096a78;
    }
L_8c09694c:
    c.r[3] = m.read32(c.r[15] + 32u);
    c.r[2] = static_cast<std::uint32_t>(768);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.t = (c.r[1] & c.r[2]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c096978; }
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(1);
    m.write8_at(0x8c09695cu, c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
    {
        /* nop */
        goto L_8c096980;
    }
L_8c096978:
    c.r[1] = m.read32(c.r[15] + 4u);
    c.r[0] = m.read32(c.r[15] + 32u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[0] + 8u))));
    m.write8_at(0x8c09697eu, c.r[1] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 4;
L_8c096980:
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 12;
    {
        c.pr = 0x8c096998u;
        /* nop */
        c.pc = 0x8c096994u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096998u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c09699e:
    c.r[2] = m.read32(c.r[15] + 32u);
    c.r[3] = static_cast<std::uint32_t>(768);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[2] + c.r[0]);
    c.t = (c.r[1] & c.r[3]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0969b4; }
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(130);
    m.write8_at(0x8c0969aeu, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
    {
        /* nop */
        goto L_8c0969be;
    }
L_8c0969b4:
    c.r[1] = m.read32(c.r[15] + 4u);
    c.r[0] = m.read32(c.r[15] + 32u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[0] + 8u))));
    c.r[0] |= 128u;
    m.write8_at(0x8c0969bcu, c.r[1] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
L_8c0969be:
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 12;
    {
        c.pr = 0x8c0969d6u;
        /* nop */
        c.pc = 0x8c0969d2u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c0969d6u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c0969dc:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(3);
    m.write8_at(0x8c0969e0u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c0969fau;
        /* nop */
        c.pc = 0x8c0969f6u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c0969fau, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c096a0c:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(4);
    m.write8_at(0x8c096a10u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096a2au;
        /* nop */
        c.pc = 0x8c096a26u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096a2au, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c096a30:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(5);
    m.write8_at(0x8c096a34u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096a4eu;
        /* nop */
        c.pc = 0x8c096a4au; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096a4eu, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c096a54:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(6);
    m.write8_at(0x8c096a58u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096a72u;
        /* nop */
        c.pc = 0x8c096a6eu; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096a72u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c096a78:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096a7c;
    }
L_8c096a7c:
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[3] = 0x8c06eddcu;
    c.cycles += 4;
    {
        c.pr = 0x8c096a84u;
        /* nop */
        c.pc = 0x8c096a80u; callee(c, m, 0x8c06eddcu);
    }
    c.r[0] = static_cast<std::uint32_t>(1);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c096a90:
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(20);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
template<class Callee>
inline void call_creation_projectile(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c096ab0u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c096ab0u, c.r[15], c.r[8]);
    c.r[15] -= 4; m.write32_at(0x8c096ab2u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-24));
    c.r[3] = c.r[15];
    c.r[3] += static_cast<std::uint32_t>(22);
    m.write16_at(0x8c096abau, c.r[3], static_cast<std::uint16_t>(c.r[4]));
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(20);
    m.write16_at(0x8c096ac0u, c.r[2], static_cast<std::uint16_t>(c.r[5]));
    c.r[3] = c.r[15];
    c.r[3] += static_cast<std::uint32_t>(18);
    m.write16_at(0x8c096ac6u, c.r[3], static_cast<std::uint16_t>(c.r[6]));
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(16);
    m.write16_at(0x8c096accu, c.r[2], static_cast<std::uint16_t>(c.r[7]));
    c.r[3] = m.read32(c.r[15] + 40u);
    c.r[2] = 0x01e08000u;
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.t = (c.r[1] & c.r[2]) == 0;
    c.cycles += 21;
    if (c.t) { c.cycles += 1; goto L_8c096b5e; }
    c.r[5] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(1521);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0d0c60u;
    c.cycles += 9;
    {
        c.pr = 0x8c096aecu;
        /* nop */
        c.pc = 0x8c096ae8u; callee(c, m, 0x8c0d0c60u);
    }
    m.write32_at(0x8c096aecu, c.r[15], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c096b38; }
    c.r[3] = m.read32(c.r[15] + 40u);
    c.r[15] -= 4; m.write32_at(0x8c096af6u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(36);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c096afcu, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 24u))));
    c.r[3] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c096b02u, c.r[15], c.r[3]);
    c.r[7] = 0x8c096074u;
    c.r[6] = 0x8c095aa0u;
    c.r[5] = 0x00400000u;
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x8c0b13fcu;
    c.cycles += 15;
    {
        c.pr = 0x8c096b12u;
        /* nop */
        c.pc = 0x8c096b0eu; callee(c, m, 0x8c0b13fcu);
    }
    c.r[15] += static_cast<std::uint32_t>(12);
    m.write32_at(0x8c096b14u, c.r[15] + 12u, c.r[0]);
    c.cycles += 4;
    {
        /* nop */
        goto L_8c096b5a;
    }
L_8c096b38:
    c.r[2] = m.read32(c.r[15] + 40u);
    c.r[15] -= 4; m.write32_at(0x8c096b3au, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(36);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c096b40u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 24u))));
    c.r[2] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c096b46u, c.r[15], c.r[2]);
    c.r[7] = 0x8c096074u;
    c.r[6] = 0x8c095aa0u;
    c.r[5] = 0x00200000u;
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x8c0b13fcu;
    c.cycles += 15;
    {
        c.pr = 0x8c096b56u;
        /* nop */
        c.pc = 0x8c096b52u; callee(c, m, 0x8c0b13fcu);
    }
    c.r[15] += static_cast<std::uint32_t>(12);
    m.write32_at(0x8c096b58u, c.r[15] + 12u, c.r[0]);
    c.cycles += 2;
L_8c096b5a:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096bd2;
    }
L_8c096b5e:
    c.r[4] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a377au;
    c.cycles += 6;
    {
        c.pr = 0x8c096b6au;
        /* nop */
        c.pc = 0x8c096b66u; callee(c, m, 0x8c0a377au);
    }
    m.write32_at(0x8c096b6au, c.r[15], c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 4;
    if (c.t) { c.cycles += 1; goto L_8c096bb0; }
    c.r[3] = m.read32(c.r[15] + 40u);
    c.r[15] -= 4; m.write32_at(0x8c096b74u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(36);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c096b7au, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 24u))));
    c.r[3] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c096b80u, c.r[15], c.r[3]);
    c.r[7] = 0x8c096074u;
    c.r[6] = 0x8c095aa0u;
    c.r[5] = static_cast<std::uint32_t>(2048);
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x8c0b13fcu;
    c.cycles += 15;
    {
        c.pr = 0x8c096b90u;
        /* nop */
        c.pc = 0x8c096b8cu; callee(c, m, 0x8c0b13fcu);
    }
    c.r[15] += static_cast<std::uint32_t>(12);
    m.write32_at(0x8c096b92u, c.r[15] + 12u, c.r[0]);
    c.cycles += 4;
    {
        /* nop */
        goto L_8c096bd2;
    }
L_8c096bb0:
    c.r[2] = m.read32(c.r[15] + 40u);
    c.r[15] -= 4; m.write32_at(0x8c096bb2u, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(36);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[15] -= 4; m.write32_at(0x8c096bb8u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 24u))));
    c.r[2] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c096bbeu, c.r[15], c.r[2]);
    c.r[7] = 0x8c096074u;
    c.r[6] = 0x8c095aa0u;
    c.r[5] = static_cast<std::uint32_t>(1024);
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x8c0b13fcu;
    c.cycles += 15;
    {
        c.pr = 0x8c096bceu;
        /* nop */
        c.pc = 0x8c096bcau; callee(c, m, 0x8c0b13fcu);
    }
    c.r[15] += static_cast<std::uint32_t>(12);
    m.write32_at(0x8c096bd0u, c.r[15] + 12u, c.r[0]);
    c.cycles += 2;
L_8c096bd2:
    c.r[3] = m.read32(c.r[15] + 12u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c096bdc; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096dac;
    }
L_8c096bdc:
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[3] + 16u);
    m.write32_at(0x8c096be0u, c.r[15] + 8u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 22u))));
    c.r[1] = static_cast<std::uint32_t>(240);
    c.r[1] += c.r[3];
    m.write16_at(0x8c096beau, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 16u))));
    c.r[1] = static_cast<std::uint32_t>(1008);
    c.r[1] += c.r[3];
    m.write32_at(0x8c096bf4u, c.r[1], c.r[0]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(32);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + c.r[0]))));
    c.r[1] = static_cast<std::uint32_t>(1012);
    c.r[1] += c.r[3];
    m.write32_at(0x8c096c00u, c.r[1], c.r[0]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(36);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1520);
    m.write8_at(0x8c096c0au, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 18u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.t = c.r[0] == static_cast<std::uint32_t>(0);
    c.cycles += 28;
    if (c.t) { c.cycles += 1; goto L_8c096c48; }
    c.t = c.r[0] == static_cast<std::uint32_t>(1);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096c84; }
    c.t = c.r[0] == static_cast<std::uint32_t>(2);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096cc2; }
    c.t = c.r[0] == static_cast<std::uint32_t>(3);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096cf0; }
    c.t = c.r[0] == static_cast<std::uint32_t>(4);
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c096d14; }
    c.t = c.r[0] == static_cast<std::uint32_t>(5);
    c.cycles += 2;
    if (!c.t) { c.cycles += 1; goto L_8c096c2c; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096d38;
    }
L_8c096c2c:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096d5c;
    }
L_8c096c48:
    c.r[3] = m.read32(c.r[15] + 40u);
    c.r[2] = static_cast<std::uint32_t>(768);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.t = (c.r[1] & c.r[2]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c096c5e; }
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(1);
    m.write8_at(0x8c096c58u, c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
    {
        /* nop */
        goto L_8c096c66;
    }
L_8c096c5e:
    c.r[1] = m.read32(c.r[15] + 8u);
    c.r[0] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[0] + 8u))));
    m.write8_at(0x8c096c64u, c.r[1] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 4;
L_8c096c66:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 12;
    {
        c.pr = 0x8c096c7eu;
        /* nop */
        c.pc = 0x8c096c7au; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096c7eu, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096c84:
    c.r[2] = m.read32(c.r[15] + 40u);
    c.r[3] = static_cast<std::uint32_t>(768);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = m.read32(c.r[2] + c.r[0]);
    c.t = (c.r[1] & c.r[3]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c096c9a; }
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(130);
    m.write8_at(0x8c096c94u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
    {
        /* nop */
        goto L_8c096ca4;
    }
L_8c096c9a:
    c.r[1] = m.read32(c.r[15] + 8u);
    c.r[0] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[0] + 8u))));
    c.r[0] |= 128u;
    m.write8_at(0x8c096ca2u, c.r[1] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 5;
L_8c096ca4:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 12;
    {
        c.pr = 0x8c096cbcu;
        /* nop */
        c.pc = 0x8c096cb8u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096cbcu, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096cc2:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(3);
    m.write8_at(0x8c096cc6u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096ce0u;
        /* nop */
        c.pc = 0x8c096cdcu; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096ce0u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096cf0:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(4);
    m.write8_at(0x8c096cf4u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096d0eu;
        /* nop */
        c.pc = 0x8c096d0au; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096d0eu, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096d14:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(5);
    m.write8_at(0x8c096d18u, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096d32u;
        /* nop */
        c.pc = 0x8c096d2eu; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096d32u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096d38:
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(6);
    m.write8_at(0x8c096d3cu, c.r[2] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 15;
    {
        c.pr = 0x8c096d56u;
        /* nop */
        c.pc = 0x8c096d52u; callee(c, m, 0x8c08d170u);
    }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c096d56u, c.r[8], f2u(c.fr[0])); }
    c.cycles += 3;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096d5c:
    c.cycles += 2;
    {
        /* nop */
        goto L_8c096d60;
    }
L_8c096d60:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(1184);
    c.r[0] = m.read32(c.r[3] + c.r[0]);
    c.r[0] |= 32u;
    c.r[1] = static_cast<std::uint32_t>(1184);
    c.r[1] += c.r[3];
    m.write32_at(0x8c096d6cu, c.r[1], c.r[0]);
    c.r[4] = m.read32(c.r[15] + 8u);
    c.r[3] = 0x8c06eae4u;
    c.cycles += 11;
    {
        c.pr = 0x8c096d76u;
        /* nop */
        c.pc = 0x8c096d72u; callee(c, m, 0x8c06eae4u);
    }
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(1000);
    m.write8_at(0x8c096d7cu, c.r[2] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15]);
    c.r[3] = m.read32(c.r[2] + 16u);
    m.write32_at(0x8c096d82u, c.r[15] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(1000);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[3] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1001);
    m.write8_at(0x8c096d8eu, c.r[2] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[0] = static_cast<std::uint32_t>(1);
    c.r[15] += static_cast<std::uint32_t>(24);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 19;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c096dac:
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(24);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
