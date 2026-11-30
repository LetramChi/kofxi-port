#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// Normal-entry actor initialization CPU contract, sharing external accesses with C.
// HAL and Memory must refer to the same RAM. SZ pair path retains original helpers.
namespace kofxi {
template<class Callee>
inline void call_actor_initialization(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0b0cccu; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c0b0cccu, c.r[15], c.r[8]);
    c.r[15] -= 4; m.write32_at(0x8c0b0cceu, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-32));
    m.write32_at(0x8c0b0cd2u, c.r[15] + 28u, c.r[4]);
    m.write32_at(0x8c0b0cd4u, c.r[15] + 24u, c.r[5]);
    m.write32_at(0x8c0b0cd6u, c.r[15] + 20u, c.r[6]);
    c.r[2] = m.read32(c.r[15] + 28u);
    c.r[3] = uni_actor_init_read32(c.r[2] + 16u);
    m.write32_at(0x8c0b0cdcu, c.r[15] + 12u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.t = (c.r[2] & c.r[2]) == 0;
    c.cycles += 12;
    if (!c.t) { c.cycles += 1; goto L_8c0b0ce8; }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c0b0ff0;
    }
L_8c0b0ce8:
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[1] = static_cast<std::uint32_t>(220);
    c.r[0] = uni_actor_init_read32(c.r[1] + c.r[0]);
    c.r[0] &= 63u;
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[0] |= c.r[3];
    m.write32_at(0x8c0b0cf4u, c.r[15] + 4u, c.r[0]);
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[2] = static_cast<std::uint32_t>(234);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[2] + c.r[0]))));
    m.write16_at(0x8c0b0cfcu, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[6] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 2u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[3] = 0x8c07961eu;
    c.cycles += 18;
    {
        c.pr = 0x8c0b0d0cu;
        /* nop */
        c.pc = 0x8c0b0d08u; callee(c, m, 0x8c07961eu);
    }
L_8c0b0d0c:;
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[1] = static_cast<std::uint32_t>(228);
    c.r[0] = uni_actor_init_read32(c.r[1] + c.r[0]);
    c.r[0] &= 63u;
    c.r[3] = static_cast<std::uint32_t>(228);
    c.r[3] += c.r[2];
    uni_actor_init_write32(c.r[3], c.r[0]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(228);
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[1] = uni_actor_init_read32(c.r[3] + c.r[0]);
    c.r[1] |= c.r[2];
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(1521);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1521);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.cycles += 24;
    {
        /* nop */
        goto L_8c0b0d48;
    }
L_8c0b0d48:
    c.r[0] = static_cast<std::uint32_t>(144);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 3, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[3] = u2f(uni_actor_init_read32(c.r[2] + c.r[0])); }
    c.r[0] = static_cast<std::uint32_t>(144);
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[3] + c.r[0], fmov_pair_store(c, 3)); } else { uni_actor_init_write32(c.r[3] + c.r[0], f2u(c.fr[3])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(148);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 3, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[3] = u2f(uni_actor_init_read32(c.r[2] + c.r[0])); }
    c.r[0] = static_cast<std::uint32_t>(148);
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[3] + c.r[0], fmov_pair_store(c, 3)); } else { uni_actor_init_write32(c.r[3] + c.r[0], f2u(c.fr[3])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(140);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(140);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(140);
    c.r[2] = static_cast<std::uint32_t>(60);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[3] + c.r[0]))));
    c.r[1] |= c.r[2];
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = m.read32(c.r[15] + 24u);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[1]))));
    uni_actor_init_write16(c.r[3], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[0] + 2u))));
    uni_actor_init_write16(c.r[3] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(72);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(76);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[1] = m.read32(c.r[15] + 24u);
    c.r[0] = 0x8c0b0e08u;
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 3, read_pair(m, c.r[0])); } else { c.fr[3] = u2f(uni_actor_init_read32(c.r[0])); }
    c.r[0] = static_cast<std::uint32_t>(4);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[1] + c.r[0])); } else { c.fr[2] = u2f(uni_actor_init_read32(c.r[1] + c.r[0])); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) + get_dr(c, 2)); } else { c.fr[2] += c.fr[3]; }
    c.r[0] = static_cast<std::uint32_t>(4);
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[3] + c.r[0], fmov_pair_store(c, 2)); } else { uni_actor_init_write32(c.r[3] + c.r[0], f2u(c.fr[2])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(1);
    uni_actor_init_write8(c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = uni_actor_init_read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 62;
    {
        c.pr = 0x8c0b0dc4u;
        /* nop */
        c.pc = 0x8c0b0dc0u; callee(c, m, 0x8c08d170u);
    }
L_8c0b0dc4:;
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { uni_actor_init_write32(c.r[8], f2u(c.fr[0])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(1506);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1506);
    uni_actor_init_write16(c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(156);
    c.r[1] = uni_actor_init_read32(c.r[2] + c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(156);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(160);
    c.r[1] = uni_actor_init_read32(c.r[2] + c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(160);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(164);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.cycles += 26;
    {
        /* nop */
        goto L_8c0b0e10;
    }
L_8c0b0e10:
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(168);
    c.r[1] = uni_actor_init_read32(c.r[2] + c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(168);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0b0e1cu, c.r[15] + 16u, c.r[3]);
    c.cycles += 9;
    {
        /* nop */
        goto L_8c0b0e62;
    }
L_8c0b0e24:
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] <<= 2;
    c.r[2] = static_cast<std::uint32_t>(180);
    c.r[2] += c.r[0];
    c.r[3] += c.r[2];
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] <<= 2;
    c.r[1] = static_cast<std::uint32_t>(180);
    c.r[0] += c.r[1];
    c.r[2] += c.r[0];
    c.r[2] = uni_actor_init_read32(c.r[2]);
    uni_actor_init_write32(c.r[3], c.r[2]);
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] <<= 2;
    c.r[2] = static_cast<std::uint32_t>(196);
    c.r[0] += c.r[2];
    c.r[3] += c.r[0];
    c.r[0] = m.read32(c.r[15] + 24u);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.r[1] <<= 2;
    c.r[2] = static_cast<std::uint32_t>(196);
    c.r[0] += c.r[2];
    c.r[1] += c.r[0];
    c.r[1] = uni_actor_init_read32(c.r[1]);
    uni_actor_init_write32(c.r[3], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c0b0e60u, c.r[15] + 16u, c.r[3]);
    c.cycles += 31;
L_8c0b0e62:
    c.r[2] = static_cast<std::uint32_t>(4);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.t = static_cast<std::int32_t>(c.r[1]) >= static_cast<std::int32_t>(c.r[2]);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0b0e24u; deliver_irq(c, m); } goto L_8c0b0e24; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(172);
    c.r[1] = uni_actor_init_read32(c.r[2] + c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(172);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(212);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(212);
    uni_actor_init_write16(c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(214);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(214);
    uni_actor_init_write16(c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(216);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(216);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(217);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[2] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(217);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[1]));
    c.r[4] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = uni_actor_init_read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0cf0d8u;
    c.cycles += 36;
    {
        c.pr = 0x8c0b0eb2u;
        /* nop */
        c.pc = 0x8c0b0eaeu; callee(c, m, 0x8c0cf0d8u);
    }
L_8c0b0eb2:;
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(652);
    c.r[4] += c.r[3];
    c.r[2] = 0x8c0cf110u;
    c.cycles += 7;
    {
        c.pr = 0x8c0b0ec0u;
        /* nop */
        c.pc = 0x8c0b0ebcu; callee(c, m, 0x8c0cf110u);
    }
L_8c0b0ec0:;
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0b0ec2u, c.r[15] + 16u, c.r[3]);
    c.cycles += 4;
    {
        /* nop */
        goto L_8c0b0f42;
    }
L_8c0b0ee4:
    c.r[5] = m.read32(c.r[15] + 24u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = c.r[3];
    c.r[3] <<= 2;
    c.r[3] += c.r[2];
    c.r[3] <<= 2;
    c.t = c.r[3] >> 31; c.r[3] <<= 1;
    c.r[1] = static_cast<std::uint32_t>(668);
    c.r[5] += c.r[1];
    c.r[5] += c.r[3];
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[2] = c.r[3];
    c.r[3] <<= 2;
    c.r[3] += c.r[2];
    c.r[3] <<= 2;
    c.t = c.r[3] >> 31; c.r[3] <<= 1;
    c.r[2] = static_cast<std::uint32_t>(668);
    c.r[4] += c.r[2];
    c.r[4] += c.r[3];
    c.r[3] = 0x8c08daaeu;
    c.cycles += 23;
    {
        c.pr = 0x8c0b0f12u;
        /* nop */
        c.pc = 0x8c0b0f0eu; callee(c, m, 0x8c08daaeu);
    }
L_8c0b0f12:;
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[1] = c.r[3];
    c.r[3] <<= 2;
    c.r[3] += c.r[1];
    c.r[3] <<= 2;
    c.t = c.r[3] >> 31; c.r[3] <<= 1;
    c.r[1] = static_cast<std::uint32_t>(668);
    c.r[2] += c.r[1];
    c.r[3] += c.r[2];
    c.r[0] = c.r[3];
    c.r[0] += static_cast<std::uint32_t>(24);
    c.r[15] -= 4; m.write32_at(0x8c0b0f2au, c.r[15], c.r[0]);
    c.r[7] = static_cast<std::uint32_t>(0);
    c.r[6] = static_cast<std::uint32_t>(0);
    c.r[5] = static_cast<std::uint32_t>(0);
    c.r[4] = static_cast<std::uint32_t>(1);
    c.r[3] = 0x8c084e28u;
    c.cycles += 20;
    {
        c.pr = 0x8c0b0f3au;
        /* nop */
        c.pc = 0x8c0b0f36u; callee(c, m, 0x8c084e28u);
    }
L_8c0b0f3a:;
    c.r[15] += static_cast<std::uint32_t>(4);
    c.r[2] = m.read32(c.r[15] + 16u);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c0b0f40u, c.r[15] + 16u, c.r[2]);
    c.cycles += 4;
L_8c0b0f42:
    c.r[3] = static_cast<std::uint32_t>(3);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.t = static_cast<std::int32_t>(c.r[1]) >= static_cast<std::int32_t>(c.r[3]);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0b0ee4u; deliver_irq(c, m); } goto L_8c0b0ee4; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = m.read32(c.r[15] + 24u);
    c.r[0] = static_cast<std::uint32_t>(1524);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = 0x01e03c00u;
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = uni_actor_init_read32(c.r[3] + c.r[0]);
    c.t = (c.r[1] & c.r[2]) == 0;
    c.cycles += 10;
    if (c.t) { c.cycles += 1; goto L_8c0b0f94; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(1506);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[3] + c.r[0]))));
    c.r[1] = c.r[1] & 0xffffu;
    c.r[3] = 0x00008000u;
    c.t = (c.r[1] & c.r[3]) == 0;
    c.cycles += 7;
    if (c.t) { c.cycles += 1; goto L_8c0b0f94; }
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[1] = static_cast<std::uint32_t>(1506);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(uni_actor_init_read16(c.r[1] + c.r[0]))));
    c.r[0] = c.r[0] & 0xffffu;
    c.r[0] &= 63u;
    m.write32_at(0x8c0b0f76u, c.r[15] + 4u, c.r[0]);
    c.cycles += 8;
    {
        /* nop */
        goto L_8c0b0fc0;
    }
L_8c0b0f94:
    c.r[1] = m.read32(c.r[15] + 12u);
    c.r[3] = 0x01e08000u;
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[2] = uni_actor_init_read32(c.r[1] + c.r[0]);
    c.t = (c.r[2] & c.r[3]) == 0;
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0b0fb8; }
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = uni_actor_init_read32(c.r[4] + c.r[0]);
    c.r[2] = 0x8c0a3806u;
    c.cycles += 6;
    {
        c.pr = 0x8c0b0facu;
        /* nop */
        c.pc = 0x8c0b0fa8u; callee(c, m, 0x8c0a3806u);
    }
L_8c0b0fac:;
    m.write32_at(0x8c0b0facu, c.r[15] + 8u, c.r[0]);
    c.r[2] = static_cast<std::uint32_t>(220);
    c.r[3] = uni_actor_init_read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c0b0fb2u, c.r[15] + 4u, c.r[3]);
    c.cycles += 6;
    {
        /* nop */
        goto L_8c0b0fc0;
    }
L_8c0b0fb8:
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[1] = uni_actor_init_read32(c.r[2] + c.r[0]);
    m.write32_at(0x8c0b0fbeu, c.r[15] + 4u, c.r[1]);
    c.cycles += 4;
L_8c0b0fc0:
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[3] = 0x8c0cf0d8u;
    c.cycles += 4;
    {
        c.pr = 0x8c0b0fc8u;
        /* nop */
        c.pc = 0x8c0b0fc4u; callee(c, m, 0x8c0cf0d8u);
    }
L_8c0b0fc8:;
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(652);
    c.r[4] += c.r[3];
    c.r[2] = 0x8c0cf110u;
    c.cycles += 7;
    {
        c.pr = 0x8c0b0fd6u;
        /* nop */
        c.pc = 0x8c0b0fd2u; callee(c, m, 0x8c0cf110u);
    }
L_8c0b0fd6:;
    c.cycles += 2;
    {
        /* nop */
        goto L_8c0b112a;
    }
L_8c0b0ff0:
    c.r[2] = 0x00010000u;
    m.write32_at(0x8c0b0ff2u, c.r[15] + 4u, c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(48);
    m.write16_at(0x8c0b0ff6u, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[6] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 2u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[3] = 0x8c07961eu;
    c.cycles += 11;
    {
        c.pr = 0x8c0b1006u;
        /* nop */
        c.pc = 0x8c0b1002u; callee(c, m, 0x8c07961eu);
    }
L_8c0b1006:;
    c.r[2] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(1521);
    uni_actor_init_write8(c.r[2] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15] + 12u);
    c.fr[3] = 1.0f;
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) + get_dr(c, 2)); } else { c.fr[3] += c.fr[3]; }
    c.r[0] = static_cast<std::uint32_t>(144);
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[2] + c.r[0], fmov_pair_store(c, 3)); } else { uni_actor_init_write32(c.r[2] + c.r[0], f2u(c.fr[3])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.fr[3] = 1.0f;
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) + get_dr(c, 2)); } else { c.fr[3] += c.fr[3]; }
    c.r[0] = static_cast<std::uint32_t>(148);
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[3] + c.r[0], fmov_pair_store(c, 3)); } else { uni_actor_init_write32(c.r[3] + c.r[0], f2u(c.fr[3])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(140);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(320);
    uni_actor_init_write16(c.r[3], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(240);
    uni_actor_init_write16(c.r[3] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(72);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(76);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(9);
    uni_actor_init_write8(c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[8] = c.r[3];
    c.r[8] += static_cast<std::uint32_t>(4);
    c.r[5] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_actor_init_read8(c.r[5] + 8u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = uni_actor_init_read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c08d170u;
    c.cycles += 47;
    {
        c.pr = 0x8c0b1064u;
        /* nop */
        c.pc = 0x8c0b1060u; callee(c, m, 0x8c08d170u);
    }
L_8c0b1064:;
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { uni_actor_init_write32(c.r[8], f2u(c.fr[0])); }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(38);
    c.r[0] = static_cast<std::uint32_t>(664);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(164);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = 0x8c12f154u;
    c.r[0] = static_cast<std::uint32_t>(160);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(156);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c0b1088u, c.r[15] + 16u, c.r[3]);
    c.cycles += 21;
    {
        /* nop */
        goto L_8c0b10da;
    }
L_8c0b10b4:
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] <<= 2;
    c.r[2] = static_cast<std::uint32_t>(180);
    c.r[2] += c.r[0];
    c.r[3] += c.r[2];
    c.r[1] = 0x00ffffffu;
    uni_actor_init_write32(c.r[3], c.r[1]);
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] <<= 2;
    c.r[2] = static_cast<std::uint32_t>(196);
    c.r[2] += c.r[0];
    c.r[3] += c.r[2];
    c.r[1] = static_cast<std::uint32_t>(0);
    uni_actor_init_write32(c.r[3], c.r[1]);
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[3] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c0b10d8u, c.r[15] + 16u, c.r[3]);
    c.cycles += 19;
L_8c0b10da:
    c.r[2] = static_cast<std::uint32_t>(4);
    c.r[1] = m.read32(c.r[15] + 16u);
    c.t = static_cast<std::int32_t>(c.r[1]) >= static_cast<std::int32_t>(c.r[2]);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0b10b4u; deliver_irq(c, m); } goto L_8c0b10b4; }
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(172);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(217);
    uni_actor_init_write8(c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(1);
    c.r[0] = static_cast<std::uint32_t>(168);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(668);
    c.r[4] += c.r[3];
    c.r[2] = 0x8c08da18u;
    c.cycles += 18;
    {
        c.pr = 0x8c0b1106u;
        /* nop */
        c.pc = 0x8c0b1102u; callee(c, m, 0x8c08da18u);
    }
L_8c0b1106:;
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(668);
    c.r[4] += c.r[3];
    c.r[4] += static_cast<std::uint32_t>(40);
    c.r[2] = 0x8c08da18u;
    c.cycles += 7;
    {
        c.pr = 0x8c0b1114u;
        /* nop */
        c.pc = 0x8c0b1110u; callee(c, m, 0x8c08da18u);
    }
L_8c0b1114:;
    c.r[4] = m.read32(c.r[15] + 12u);
    c.r[3] = static_cast<std::uint32_t>(668);
    c.r[4] += c.r[3];
    c.r[4] += static_cast<std::uint32_t>(80);
    c.r[2] = 0x8c08da18u;
    c.cycles += 7;
    {
        c.pr = 0x8c0b1122u;
        /* nop */
        c.pc = 0x8c0b111eu; callee(c, m, 0x8c08da18u);
    }
L_8c0b1122:;
    c.r[3] = m.read32(c.r[15] + 12u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(1524);
    uni_actor_init_write32(c.r[3] + c.r[0], c.r[2]);
    c.cycles += 4;
L_8c0b112a:
    c.r[15] += static_cast<std::uint32_t>(32);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.r[8] = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 5;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
