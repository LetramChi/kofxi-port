#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
// Task lifecycle CPU instruction contracts; explicit internal callees.
namespace kofxi {
template<class Callee>
inline void call_task_creation(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c079918u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c079918u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-32));
    m.write32_at(0x8c07991cu, c.r[15] + 28u, c.r[4]);
    m.write32_at(0x8c07991eu, c.r[15] + 24u, c.r[5]);
    m.write32_at(0x8c079920u, c.r[15] + 20u, c.r[6]);
    m.write32_at(0x8c079922u, c.r[15] + 16u, c.r[7]);
    c.r[1] = static_cast<std::uint32_t>(256);
    c.r[0] = m.read32(c.r[15] + 20u);
    c.t = static_cast<std::int32_t>(c.r[0]) >= static_cast<std::int32_t>(c.r[1]);
    c.cycles += 10;
    if (!c.t) { c.cycles += 1; goto L_8c079936; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(32);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c079936:
    c.cycles += 2;
    {
        c.pr = 0x8c07993au;
        /* nop */
        c.pc = 0x8c079936u; callee(c,m,0x8c079c7cu);
    }
    m.write32_at(0x8c07993au, c.r[15] + 12u, c.r[0]);
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c07994a; }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(32);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c07994a:
    c.r[2] = m.read32(c.r[15] + 16u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 3;
    if (c.t) { c.cycles += 1; goto L_8c079984; }
    c.r[4] = m.read32(c.r[15] + 16u);
    c.cycles += 3;
    {
        c.pr = 0x8c079956u;
        /* nop */
        c.pc = 0x8c079952u; callee(c,m,0x8c079cd8u);
    }
    m.write32_at(0x8c079956u, c.r[15], c.r[0]);
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c07996e; }
    c.r[4] = m.read32(c.r[15] + 12u);
    c.cycles += 3;
    {
        c.pr = 0x8c079962u;
        /* nop */
        c.pc = 0x8c07995eu; callee(c,m,0x8c079cb4u);
    }
    c.r[0] = static_cast<std::uint32_t>(0);
    c.r[15] += static_cast<std::uint32_t>(32);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c07996e:
    c.r[6] = m.read32(c.r[15] + 16u);
    c.r[5] = static_cast<std::uint32_t>(0);
    c.r[4] = m.read32(c.r[15]);
    c.r[3] = 0x8c022be0u;
    c.cycles += 6;
    {
        c.pr = 0x8c07997au;
        /* nop */
        c.pc = 0x8c079976u; callee(c,m,0x8c022be0u);
    }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c079988;
    }
L_8c079984:
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079986u, c.r[15], c.r[3]);
    c.cycles += 2;
L_8c079988:
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[0] = 0x8c18f444u;
    c.r[3] = m.read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c079992u, c.r[15] + 8u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[0] = 0x8c18f448u;
    c.r[3] = m.read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c07999eu, c.r[15] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0799a4u, c.r[2], c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 28u);
    m.write32_at(0x8c0799aau, c.r[2] + 8u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0799b0u, c.r[2] + 12u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15]);
    m.write32_at(0x8c0799b6u, c.r[2] + 16u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 36u);
    m.write32_at(0x8c0799bcu, c.r[2] + 28u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 20u);
    m.write32_at(0x8c0799c2u, c.r[2] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(32);
    m.write16_at(0x8c0799cau, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[3]));
    c.r[6] = static_cast<std::uint32_t>(15);
    c.r[5] = m.read32(c.r[15] + 24u);
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[4] += static_cast<std::uint32_t>(34);
    c.r[3] = 0x8c0fc9f4u;
    c.cycles += 41;
    {
        c.pr = 0x8c0799dau;
        /* nop */
        c.pc = 0x8c0799d6u; callee(c,m,0x8c0fc9f4u);
    }
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(49);
    m.write8_at(0x8c0799e0u, c.r[2] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15] + 8u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 7;
    if (!c.t) { c.cycles += 1; goto L_8c079a0c; }
    c.r[2] = m.read32(c.r[15] + 12u);
    m.write32_at(0x8c0799eau, c.r[15] + 8u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0799f0u, c.r[3] + 20u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0799f6u, c.r[3] + 24u, c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    m.write32_at(0x8c0799fau, c.r[15] + 4u, c.r[3]);
    c.cycles += 12;
    {
        /* nop */
        goto L_8c079a22;
    }
L_8c079a0c:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079a10u, c.r[1] + 20u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 4u);
    m.write32_at(0x8c079a16u, c.r[2] + 24u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 12u);
    m.write32_at(0x8c079a1cu, c.r[2] + 20u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    m.write32_at(0x8c079a20u, c.r[15] + 4u, c.r[2]);
    c.cycles += 11;
L_8c079a22:
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[3] <<= 2;
    c.t = c.r[3] >> 31; c.r[3] <<= 1;
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[0] = 0x8c18f444u;
    m.write32_at(0x8c079a2cu, c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[3] <<= 2;
    c.t = c.r[3] >> 31; c.r[3] <<= 1;
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[0] = 0x8c18f448u;
    m.write32_at(0x8c079a38u, c.r[3] + c.r[0], c.r[2]);
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[15] += static_cast<std::uint32_t>(32);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 17;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

template<class Callee>
inline void call_task_destruction(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c079a54u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c079a54u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-16));
    m.write32_at(0x8c079a58u, c.r[15] + 12u, c.r[4]);
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[1] = static_cast<std::uint32_t>(32);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[1] + c.r[0]))));
    c.t = c.r[0] == static_cast<std::uint32_t>((-1));
    c.cycles += 8;
    if (c.t) { c.cycles += 1; goto L_8c079b24; }
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[2] + 4u);
    m.write32_at(0x8c079a68u, c.r[15], c.r[3]);
    c.r[2] = m.read32(c.r[15]);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[0] = 0x8c18f444u;
    c.r[3] = m.read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c079a74u, c.r[15] + 8u, c.r[3]);
    c.r[2] = m.read32(c.r[15]);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[0] = 0x8c18f448u;
    c.r[3] = m.read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c079a80u, c.r[15] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[2] + 16u);
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 19;
    if (c.t) { c.cycles += 1; goto L_8c079a92; }
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[4] = m.read32(c.r[4] + 16u);
    c.cycles += 4;
    {
        c.pr = 0x8c079a92u;
        /* nop */
        c.pc = 0x8c079a8eu; callee(c,m,0x8c079e08u);
    }
L_8c079a92:
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = m.read32(c.r[15] + 8u);
    c.t = c.r[3] == c.r[2];
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c079ab0; }
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079a9cu, c.r[15] + 8u, c.r[3]);
    c.r[1] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079aa0u, c.r[15] + 4u, c.r[1]);
    c.cycles += 6;
    {
        /* nop */
        goto L_8c079af2;
    }
L_8c079ab0:
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[1] = m.read32(c.r[15] + 12u);
    c.t = c.r[1] == c.r[3];
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c079ac8; }
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[1] + 20u);
    m.write32_at(0x8c079abcu, c.r[15] + 8u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 8u);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079ac2u, c.r[2] + 24u, c.r[3]);
    c.cycles += 8;
    {
        /* nop */
        goto L_8c079af2;
    }
L_8c079ac8:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.t = c.r[1] == c.r[2];
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; goto L_8c079ade; }
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[1] + 24u);
    m.write32_at(0x8c079ad2u, c.r[15] + 4u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 4u);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c079ad8u, c.r[2] + 20u, c.r[3]);
    c.cycles += 8;
    {
        /* nop */
        goto L_8c079af2;
    }
L_8c079ade:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[1] + 24u);
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[1] = m.read32(c.r[2] + 20u);
    m.write32_at(0x8c079ae6u, c.r[3] + 20u, c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[3] + 20u);
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[1] + 24u);
    m.write32_at(0x8c079af0u, c.r[2] + 24u, c.r[3]);
    c.cycles += 10;
L_8c079af2:
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>((-1));
    c.r[0] = static_cast<std::uint32_t>(32);
    m.write16_at(0x8c079af8u, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15]);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[0] = 0x8c18f444u;
    m.write32_at(0x8c079b04u, c.r[2] + c.r[0], c.r[3]);
    c.r[2] = m.read32(c.r[15]);
    c.r[2] <<= 2;
    c.t = c.r[2] >> 31; c.r[2] <<= 1;
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = 0x8c18f448u;
    m.write32_at(0x8c079b10u, c.r[2] + c.r[0], c.r[3]);
    c.r[4] = m.read32(c.r[15] + 12u);
    c.cycles += 19;
    {
        c.pr = 0x8c079b18u;
        /* nop */
        c.pc = 0x8c079b14u; callee(c,m,0x8c079cb4u);
    }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c079b2a;
    }
L_8c079b24:
    c.r[3] = 0x8c0950eeu;
    c.cycles += 3;
    {
        c.pr = 0x8c079b2au;
        /* nop */
        c.pc = 0x8c079b26u; callee(c,m,0x8c0950eeu);
    }
L_8c079b2a:
    c.r[15] += static_cast<std::uint32_t>(16);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
