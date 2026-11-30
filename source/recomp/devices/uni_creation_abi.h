#pragma once
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"

// CPU adapters derived from the translated SH-4 instruction contracts.
// The callee callback owns the creation helper's CPU contract and IRQ polls.
// These adapters do not yet replace that helper with the semantic C body.
namespace kofxi {
template<class Callee>
inline void call_sec4_a002(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c097ea0u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c097ea0u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-24));
    m.write32_at(0x8c097ea4u, c.r[15] + 20u, c.r[4]);
    m.write32_at(0x8c097ea6u, c.r[15] + 16u, c.r[5]);
    m.write32_at(0x8c097ea8u, c.r[15] + 12u, c.r[6]);
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[1] = static_cast<std::uint32_t>(1080);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[1] + c.r[0]))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 2u) == 0;
    c.cycles += 11;
    if (c.t) { c.cycles += 1; goto L_8c097f42; }
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097ebau, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097ec0u, c.r[15] + 10u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097ec6u, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097eccu, c.r[15] + 8u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097ed2u, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097ed8u, c.r[15] + 6u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097edeu, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    c.r[3] = c.r[3] & 0xffffu;
    c.fpul = c.r[3];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[2] = static_cast<std::uint32_t>(144);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[2] = u2f(m.read32(c.r[2] + c.r[0])); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] *= c.fr[2]; }
    if (c.fpscr & FPSCR_PR) { c.fpul = ftrc(get_dr(c, 2)); } else { c.fpul = ftrc(c.fr[3]); }
    c.r[0] = c.fpul;
    m.write16_at(0x8c097ef6u, c.r[15] + 4u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097efcu, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    c.r[3] = c.r[3] & 0xffffu;
    c.fpul = c.r[3];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[2] = static_cast<std::uint32_t>(148);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[2] = u2f(m.read32(c.r[2] + c.r[0])); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] *= c.fr[2]; }
    if (c.fpscr & FPSCR_PR) { c.fpul = ftrc(get_dr(c, 2)); } else { c.fpul = ftrc(c.fr[3]); }
    c.r[0] = c.fpul;
    c.cycles += 49;
    {
        /* nop */
        goto L_8c097f1e;
    }
L_8c097f1e:
    m.write16_at(0x8c097f1eu, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[15] -= 4; m.write32_at(0x8c097f22u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 6u))));
    c.r[2] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c097f28u, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 12u))));
    c.r[7] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[6] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 16u))));
    c.r[5] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 18u))));
    c.r[4] = c.r[0];
    c.r[3] = 0x8c0967f0u;
    c.cycles += 17;
    {
        c.pr = 0x8c097f40u;
        /* nop */
        c.pc = 0x8c097f3cu; callee(c, m, 0x8c0967f0u);
    }
    c.r[15] += static_cast<std::uint32_t>(8);
    c.cycles += 1;
L_8c097f42:
    c.r[0] = static_cast<std::uint32_t>(5);
    c.r[15] += static_cast<std::uint32_t>(24);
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
inline void call_sec4_a003(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c097f58u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c097f58u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-24));
    m.write32_at(0x8c097f5cu, c.r[15] + 20u, c.r[4]);
    m.write32_at(0x8c097f5eu, c.r[15] + 16u, c.r[5]);
    m.write32_at(0x8c097f60u, c.r[15] + 12u, c.r[6]);
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[1] = static_cast<std::uint32_t>(1080);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[1] + c.r[0]))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 2u) == 0;
    c.cycles += 11;
    if (c.t) { c.cycles += 1; goto L_8c09800c; }
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097f72u, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097f78u, c.r[15] + 10u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097f7eu, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097f84u, c.r[15] + 8u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097f8au, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    m.write16_at(0x8c097f90u, c.r[15] + 6u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097f96u, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    c.r[3] = c.r[3] & 0xffffu;
    c.fpul = c.r[3];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[2] = static_cast<std::uint32_t>(144);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[2] = u2f(m.read32(c.r[2] + c.r[0])); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] *= c.fr[2]; }
    if (c.fpscr & FPSCR_PR) { c.fpul = ftrc(get_dr(c, 2)); } else { c.fpul = ftrc(c.fr[3]); }
    c.r[0] = c.fpul;
    m.write16_at(0x8c097faeu, c.r[15] + 4u, static_cast<std::uint16_t>(c.r[0]));
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097fb4u, c.r[15] + 20u, c.r[0]);
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[0]))));
    c.r[3] = c.r[3] & 0xffffu;
    c.fpul = c.r[3];
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, static_cast<double>(static_cast<std::int32_t>(c.fpul))); } else { c.fr[3] = static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0] = m.read32(c.r[15] + 16u);
    c.r[2] = static_cast<std::uint32_t>(148);
    if (c.fpscr & FPSCR_SZ) { fmov_pair_load(c, 2, read_pair(m, c.r[2] + c.r[0])); } else { c.fr[2] = u2f(m.read32(c.r[2] + c.r[0])); }
    if (c.fpscr & FPSCR_PR) { set_dr(c, 2, get_dr(c, 2) * get_dr(c, 2)); } else { c.fr[3] *= c.fr[2]; }
    if (c.fpscr & FPSCR_PR) { c.fpul = ftrc(get_dr(c, 2)); } else { c.fpul = ftrc(c.fr[3]); }
    c.r[0] = c.fpul;
    c.cycles += 49;
    {
        /* nop */
        goto L_8c097fd6;
    }
L_8c097fd6:
    m.write16_at(0x8c097fd6u, c.r[15] + 2u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[3] += static_cast<std::uint32_t>(2);
    m.write32_at(0x8c097fdcu, c.r[15] + 20u, c.r[3]);
    c.r[3] += static_cast<std::uint32_t>((-2));
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[3]))));
    m.write16_at(0x8c097fe2u, c.r[15], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 16u);
    c.r[15] -= 4; m.write32_at(0x8c097fe6u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 4u))));
    c.r[2] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c097fecu, c.r[15], c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 10u))));
    c.r[3] = c.r[0];
    c.r[15] -= 4; m.write32_at(0x8c097ff2u, c.r[15], c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 16u))));
    c.r[7] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 18u))));
    c.r[6] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 20u))));
    c.r[5] = c.r[0];
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 22u))));
    c.r[4] = c.r[0];
    c.r[3] = 0x8c096ab0u;
    c.cycles += 26;
    {
        c.pr = 0x8c09800au;
        /* nop */
        c.pc = 0x8c098006u; callee(c, m, 0x8c096ab0u);
    }
    c.r[15] += static_cast<std::uint32_t>(12);
    c.cycles += 1;
L_8c09800c:
    c.r[0] = static_cast<std::uint32_t>(6);
    c.r[15] += static_cast<std::uint32_t>(24);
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
