#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// Placement CPU contract sharing signed offset negation with semantic C.
namespace kofxi {
inline void call_creation_placement(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b1370u; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-12));
    m.write32_at(0x8c0b1372u, c.r[15] + 8u, c.r[4]);
    m.write32_at(0x8c0b1374u, c.r[15] + 4u, c.r[5]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0b13f4; }
    c.r[3] = m.read32(c.r[15] + 4u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c0b13f4; }
    c.r[0] = m.read32(c.r[15] + 4u);
    c.r[1] = static_cast<std::uint32_t>(140);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[1] + c.r[0]))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 2u) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0b139a; }
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[2] = static_cast<std::uint32_t>(1516);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[2] + c.r[0]))));
    m.write16_at(0x8c0b1394u, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.cycles += 6;
    {
        /* nop */
        goto L_8c0b13a4;
    }
L_8c0b139a:
    c.r[0] = m.read32(c.r[15] + 8u);
    c.r[2] = static_cast<std::uint32_t>(1516);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[2] + c.r[0]))));
    c.r[0] = uni_placement_orient_word(c.r[0],0u);
    m.write16_at(0x8c0b13a2u, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.cycles += 5;
L_8c0b13a4:
    c.r[0] = m.read32(c.r[15] + 4u);
    c.r[1] = static_cast<std::uint32_t>(140);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[1] + c.r[0]))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 1u) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0b13c2; }
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(1518);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[2] + c.r[0]))));
    m.write16_at(0x8c0b13b6u, c.r[15], static_cast<std::uint16_t>(c.r[3]));
    c.cycles += 6;
    {
        /* nop */
        goto L_8c0b13cc;
    }
L_8c0b13c2:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = static_cast<std::uint32_t>(1518);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[3] + c.r[0]))));
    c.r[2] = uni_placement_orient_word(c.r[2],0u);
    m.write16_at(0x8c0b13cau, c.r[15], static_cast<std::uint16_t>(c.r[2]));
    c.cycles += 5;
L_8c0b13cc:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 2u))));
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[2]))));
    c.r[0] += c.r[2];
    m.write16_at(0x8c0b13d6u, c.r[3], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = m.read32(c.r[15] + 4u);
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15]))));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0] + 2u))));
    c.r[0] += c.r[2];
    m.write16_at(0x8c0b13e2u, c.r[3] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(72);
    m.write32_at(0x8c0b13eau, c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(76);
    m.write32_at(0x8c0b13f2u, c.r[3] + c.r[0], c.r[2]);
    c.cycles += 20;
L_8c0b13f4:
    c.r[15] += static_cast<std::uint32_t>(12);
    c.cycles += 3;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
