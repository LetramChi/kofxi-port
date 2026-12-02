#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// CPU contract with shared semantic C stages; HAL and m must share guest RAM.
namespace kofxi {
inline void call_creation_counter(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c08d170u; deliver_irq(c, m); }
    c.r[15] += static_cast<std::uint32_t>((-16));
    m.write32_at(0x8c08d172u, c.r[15] + 12u, c.r[4]);
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(11);
    m.write8_at(0x8c08d178u, c.r[2], static_cast<std::uint8_t>(c.r[5]));
    c.r[2] = c.r[15];
    c.r[2] += static_cast<std::uint32_t>(11);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[2]))));
    c.r[0] &= 127u;
    m.write8_at(0x8c08d182u, c.r[15] + 9u, static_cast<std::uint8_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 11u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[3] = static_cast<std::uint32_t>((-7));
    c.r[0] = shld(c.r[0], c.r[3]);
    c.r[0] &= 1u;
    m.write8_at(0x8c08d18eu, c.r[15] + 7u, static_cast<std::uint8_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 9u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = c.r[0] == static_cast<std::uint32_t>(10);
    c.cycles += 20;
    if (!c.t) { c.cycles += 1; goto L_8c08d1a0; }
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write8_at(0x8c08d19au, c.r[15] + 10u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 4;
    {
        /* nop */
        goto L_8c08d1cc;
    }
L_8c08d1a0:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 9u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = c.r[0] == static_cast<std::uint32_t>(9);
    c.cycles += 4;
    if (!c.t) { c.cycles += 1; goto L_8c08d1b0; }
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write8_at(0x8c08d1aau, c.r[15] + 10u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 4;
    {
        /* nop */
        goto L_8c08d1cc;
    }
L_8c08d1b0:
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[0] &= 12u;
    c.r[0] >>= 2;
    c.r[3] = c.r[0];
    c.t = c.r[0] >> 31; c.r[0] <<= 1;
    c.r[0] += c.r[3];
    c.r[2] = 0x8c217f2cu;
    c.r[2] += c.r[0];
    c.r[0] = m.read32(c.r[15] + 12u);
    c.r[0] &= 48u;
    c.r[0] >>= 2;
    c.r[0] >>= 2;
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_creation_offset_row(c.r[4],c.r[5]&127u))));
    m.write8_at(0x8c08d1cau, c.r[15] + 10u, static_cast<std::uint8_t>(c.r[0]));
    c.cycles += 14;
L_8c08d1cc:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 10u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[3] = static_cast<std::uint32_t>(22);
    c.macl = (c.r[0] & 0xffffu) * (c.r[3] & 0xffffu);
    c.r[0] = c.macl;
    c.r[2] = 0x8c217f45u;
    c.r[2] += c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 9u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = c.r[0] >> 31; c.r[0] <<= 1;
    c.r[0] += c.r[2];
    c.r[2] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 7u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_creation_counter_take(c.r[2] + c.r[0]))));
    c.r[0] = c.r[1];
    m.write8_at(0x8c08d1f2u, c.r[15] + 8u, static_cast<std::uint8_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 7u))));
    c.t = (c.r[0] & c.r[0]) == 0;
    c.cycles += 23;
    if (c.t) { c.cycles += 1; goto L_8c08d22a; }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 8u))));
    c.r[2] = c.r[0];
    c.r[2] = c.r[2] & 0xffu;
    c.fpul = c.r[2];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = 0x8c08d268u;
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[0])); } else { c.fr[2] = uni_creation_offset_factor(); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] = uni_creation_offset_scale(c.fpul,c.fr[2]); }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[15], fmov_pair_store(c, 3)); } else { m.write32_at(0x8c08d20au, c.r[15], f2u(c.fr[3])); }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 10u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[2] = static_cast<std::uint32_t>(44);
    c.macl = (c.r[0] & 0xffffu) * (c.r[2] & 0xffffu);
    c.r[0] = c.macl;
    c.r[1] = 0x8c12aae4u;
    c.r[1] += c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 9u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[0] <<= 2;
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 1, read_pair(m, c.r[1] + c.r[0])); } else { c.fr[1] = uni_creation_offset_base(c.macl/44u,c.r[0]/4u); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 0, get_dr(c, 0) - get_dr(c, 2)); } else { c.fr[1] = uni_creation_offset_combine(1u,c.fr[1],c.fr[3]); }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[15], fmov_pair_store(c, 1)); } else { m.write32_at(0x8c08d224u, c.r[15], f2u(c.fr[1])); }
    c.cycles += 24;
    {
        /* nop */
        goto L_8c08d256;
    }
L_8c08d22a:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 8u))));
    c.r[2] = c.r[0];
    c.r[2] = c.r[2] & 0xffu;
    c.fpul = c.r[2];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = 0x8c08d268u;
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[0])); } else { c.fr[2] = uni_creation_offset_factor(); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] = uni_creation_offset_scale(c.fpul,c.fr[2]); }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[15], fmov_pair_store(c, 3)); } else { m.write32_at(0x8c08d23au, c.r[15], f2u(c.fr[3])); }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 10u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[2] = static_cast<std::uint32_t>(44);
    c.macl = (c.r[0] & 0xffffu) * (c.r[2] & 0xffffu);
    c.r[0] = c.macl;
    c.r[1] = 0x8c12aae4u;
    c.r[1] += c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 9u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[0] <<= 2;
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 1, read_pair(m, c.r[1] + c.r[0])); } else { c.fr[1] = uni_creation_offset_base(c.macl/44u,c.r[0]/4u); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 0, get_dr(c, 0) + get_dr(c, 2)); } else { c.fr[1] = uni_creation_offset_combine(0u,c.fr[1],c.fr[3]); }
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[15], fmov_pair_store(c, 1)); } else { m.write32_at(0x8c08d254u, c.r[15], f2u(c.fr[1])); }
    c.cycles += 22;
L_8c08d256:
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 0, read_pair(m, c.r[15])); } else { c.fr[0] = u2f(m.read32(c.r[15])); }
    c.r[15] += static_cast<std::uint32_t>(16);
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
}
