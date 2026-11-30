#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// CPU instruction contracts for final creation updates. Internal callees remain explicit.
namespace kofxi {
template<class Callee>
inline void call_effect_action_update(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c06eddcu; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c06eddcu, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-40));
    m.write32_at(0x8c06ede0u, c.r[15] + 36u, c.r[4]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06ede4u, c.r[15] + 32u, c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write16_at(0x8c06ede8u, c.r[15] + 26u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(25);
    m.write8_at(0x8c06edeeu, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(24);
    m.write8_at(0x8c06edf4u, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06edf8u, c.r[15] + 20u, c.r[3]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06edfcu, c.r[15] + 16u, c.r[2]);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06ee00u, c.r[15] + 8u, c.r[3]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06ee04u, c.r[15] + 4u, c.r[2]);
    c.r[0] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>(240);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[1] + c.r[0]))));
    m.write16_at(0x8c06ee0cu, c.r[15] + 26u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>(788);
    c.r[2] += c.r[3];
    m.write32_at(0x8c06ee14u, c.r[15] + 28u, c.r[2]);
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a3806u;
    c.cycles += 35;
    {
        c.pr = 0x8c06ee22u;
        /* nop */
        c.pc = 0x8c06ee1eu; callee(c, m, 0x8c0a3806u);
    }
    m.write32_at(0x8c06ee22u, c.r[15] + 4u, c.r[0]);
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a3836u;
    c.cycles += 7;
    {
        c.pr = 0x8c06ee30u;
        /* nop */
        c.pc = 0x8c06ee2cu; callee(c, m, 0x8c0a3836u);
    }
    m.write32_at(0x8c06ee30u, c.r[15] + 8u, c.r[0]);
    c.r[6] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(247);
    c.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[6] + c.r[0]))));
    c.r[5] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0bc976u;
    c.cycles += 13;
    {
        c.pr = 0x8c06ee4au;
        /* nop */
        c.pc = 0x8c06ee46u; callee(c, m, 0x8c0bc976u);
    }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c06ee64;
    }
L_8c06ee64:
    m.write32_at(0x8c06ee64u, c.r[15] + 20u, c.r[0]);
    c.r[3] = m.read32(c.r[0]);
    m.write32_at(0x8c06ee68u, c.r[15] + 16u, c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.r[3] = m.read32(c.r[15] + 16u);
    c.t = c.r[0] >= c.r[3];
    c.cycles += 8;
    if (c.t) { c.cycles += 1; goto L_8c06eea2; }
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(4);
    m.write32_at(0x8c06ee78u, c.r[15] + 20u, c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.r[0] <<= 2;
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[3] += c.r[0];
    m.write32_at(0x8c06ee84u, c.r[15] + 20u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c06ee8au, c.r[15] + 20u, c.r[2]);
    c.r[2] += static_cast<std::uint32_t>((-1));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[2]))));
    c.r[0] = static_cast<std::uint32_t>(25);
    m.write8_at(0x8c06ee92u, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c06ee98u, c.r[15] + 20u, c.r[2]);
    c.r[2] += static_cast<std::uint32_t>((-1));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[2]))));
    c.r[0] = static_cast<std::uint32_t>(24);
    m.write8_at(0x8c06eea0u, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.cycles += 23;
L_8c06eea2:
    c.r[2] = m.read32(c.r[15] + 28u);
    c.r[0] = m.read32(c.r[15] + 28u);
    c.r[1] = static_cast<std::uint32_t>(139);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_action_refresh_byte(c.r[0]-0x314u))));
    c.r[0] |= 63u;
    c.r[3] = static_cast<std::uint32_t>(139);
    c.r[3] += c.r[2];

    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(624);
    c.r[2] = static_cast<std::uint32_t>(1536);
    c.r[1] = uni_action_retain_state_flags(c.r[3]);
    c.r[1] &= c.r[2];

    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[3] = 0x8c095d36u;
    c.cycles += 18;
    {
        c.pr = 0x8c06eec6u;
        /* nop */
        c.pc = 0x8c06eec2u; callee(c, m, 0x8c095d36u);
    }
    c.r[2] = m.read32(c.r[15] + 36u);
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(236);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[3] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(238);
    m.write16_at(0x8c06eed0u, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[1] = static_cast<std::uint32_t>(236);
    c.r[1] += c.r[3];
    m.write16_at(0x8c06eedau, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(240);
    m.write16_at(0x8c06eee2u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(242);
    m.write16_at(0x8c06eeeau, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(244);
    c.cycles += 24;
    {
        /* nop */
        goto L_8c06ef10;
    }
L_8c06ef10:
    m.write16_at(0x8c06ef10u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(1176);
    c.r[0] = uni_action_mark_changed(c.r[3]);
    c.r[0] |= 32u;
    c.r[1] = static_cast<std::uint32_t>(1176);
    c.r[1] += c.r[3];

    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[1] = uni_action_clear_state_bit(c.r[3],1u);
    c.r[1] &= c.r[2];
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>((-3));
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[0] = uni_action_clear_state_bit(c.r[3],2u);
    c.r[0] &= c.r[1];
    c.r[2] = static_cast<std::uint32_t>(1168);
    c.r[2] += c.r[3];
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(1004);
    m.write8_at(0x8c06ef44u, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[15] += static_cast<std::uint32_t>(40);
    c.pr = m.read32(c.r[15]); c.r[15] += 4;
    c.cycles += 31;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

template<class Callee>
inline void call_projectile_action_update(dream::sh4::Ctx& c, dream::Memory& m, Callee&& callee) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c06eae4u; deliver_irq(c, m); }
    c.r[15] -= 4; m.write32_at(0x8c06eae4u, c.r[15], c.r[8]);
    c.r[15] -= 4; m.write32_at(0x8c06eae6u, c.r[15], c.pr);
    c.r[15] += static_cast<std::uint32_t>((-40));
    m.write32_at(0x8c06eaeau, c.r[15] + 36u, c.r[4]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06eaeeu, c.r[15] + 32u, c.r[2]);
    c.r[0] = static_cast<std::uint32_t>(0);
    m.write16_at(0x8c06eaf2u, c.r[15] + 26u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(25);
    m.write8_at(0x8c06eaf8u, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = static_cast<std::uint32_t>(0);
    c.r[0] = static_cast<std::uint32_t>(24);
    m.write8_at(0x8c06eafeu, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06eb02u, c.r[15] + 20u, c.r[3]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06eb06u, c.r[15] + 16u, c.r[2]);
    c.r[3] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06eb0au, c.r[15] + 8u, c.r[3]);
    c.r[2] = static_cast<std::uint32_t>(0);
    m.write32_at(0x8c06eb0eu, c.r[15] + 4u, c.r[2]);
    c.r[0] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>(240);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[1] + c.r[0]))));
    m.write16_at(0x8c06eb16u, c.r[15] + 26u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>(788);
    c.r[2] += c.r[3];
    m.write32_at(0x8c06eb1eu, c.r[15] + 28u, c.r[2]);
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a3806u;
    c.cycles += 36;
    {
        c.pr = 0x8c06eb2cu;
        /* nop */
        c.pc = 0x8c06eb28u; callee(c, m, 0x8c0a3806u);
    }
    m.write32_at(0x8c06eb2cu, c.r[15] + 4u, c.r[0]);
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0a3836u;
    c.cycles += 7;
    {
        c.pr = 0x8c06eb3au;
        /* nop */
        c.pc = 0x8c06eb36u; callee(c, m, 0x8c0a3836u);
    }
    m.write32_at(0x8c06eb3au, c.r[15] + 8u, c.r[0]);
    c.r[6] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(247);
    c.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[6] + c.r[0]))));
    c.r[5] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[3] = 0x8c0bc976u;
    c.cycles += 13;
    {
        c.pr = 0x8c06eb54u;
        /* nop */
        c.pc = 0x8c06eb50u; callee(c, m, 0x8c0bc976u);
    }
    c.cycles += 2;
    {
        /* nop */
        goto L_8c06eb70;
    }
L_8c06eb70:
    m.write32_at(0x8c06eb70u, c.r[15] + 20u, c.r[0]);
    c.r[3] = m.read32(c.r[0]);
    m.write32_at(0x8c06eb74u, c.r[15] + 16u, c.r[3]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.r[3] = m.read32(c.r[15] + 16u);
    c.t = c.r[0] >= c.r[3];
    c.cycles += 8;
    if (c.t) { c.cycles += 1; goto L_8c06ebae; }
    c.r[0] = m.read32(c.r[15] + 20u);
    c.r[0] += static_cast<std::uint32_t>(4);
    m.write32_at(0x8c06eb84u, c.r[15] + 20u, c.r[0]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[0] = c.r[0] & 0xffffu;
    c.r[0] <<= 2;
    c.r[3] = m.read32(c.r[15] + 20u);
    c.r[3] += c.r[0];
    m.write32_at(0x8c06eb90u, c.r[15] + 20u, c.r[3]);
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c06eb96u, c.r[15] + 20u, c.r[2]);
    c.r[2] += static_cast<std::uint32_t>((-1));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[2]))));
    c.r[0] = static_cast<std::uint32_t>(25);
    m.write8_at(0x8c06eb9eu, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.r[2] = m.read32(c.r[15] + 20u);
    c.r[2] += static_cast<std::uint32_t>(1);
    m.write32_at(0x8c06eba4u, c.r[15] + 20u, c.r[2]);
    c.r[2] += static_cast<std::uint32_t>((-1));
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[2]))));
    c.r[0] = static_cast<std::uint32_t>(24);
    m.write8_at(0x8c06ebacu, c.r[15] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.cycles += 23;
L_8c06ebae:
    c.r[2] = m.read32(c.r[15] + 28u);
    c.r[0] = m.read32(c.r[15] + 28u);
    c.r[1] = static_cast<std::uint32_t>(139);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_action_refresh_byte(c.r[0]-0x314u))));
    c.r[0] |= 63u;
    c.r[3] = static_cast<std::uint32_t>(139);
    c.r[3] += c.r[2];

    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(624);
    c.r[2] = static_cast<std::uint32_t>(1536);
    c.r[1] = uni_action_retain_state_flags(c.r[3]);
    c.r[1] &= c.r[2];

    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[3] = 0x8c095d36u;
    c.cycles += 18;
    {
        c.pr = 0x8c06ebd2u;
        /* nop */
        c.pc = 0x8c06ebceu; callee(c, m, 0x8c095d36u);
    }
    c.r[2] = m.read32(c.r[15] + 36u);
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(236);
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[3] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(238);
    m.write16_at(0x8c06ebdcu, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[1] = static_cast<std::uint32_t>(236);
    c.r[1] += c.r[3];
    m.write16_at(0x8c06ebe6u, c.r[1], static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(240);
    m.write16_at(0x8c06ebeeu, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(242);
    m.write16_at(0x8c06ebf6u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = 0x0000ffffu;
    c.r[0] = static_cast<std::uint32_t>(244);
    c.cycles += 24;
    {
        /* nop */
        goto L_8c06ec1c;
    }
L_8c06ec1c:
    m.write16_at(0x8c06ec1cu, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(1176);
    c.r[0] = uni_action_mark_changed(c.r[3]);
    c.r[0] |= 32u;
    c.r[1] = static_cast<std::uint32_t>(1176);
    c.r[1] += c.r[3];

    c.r[3] = static_cast<std::uint32_t>(1);
    c.r[15] -= 4; m.write32_at(0x8c06ec2eu, c.r[15], c.r[3]);
    c.r[7] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(236);
    c.r[7] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[7] + c.r[0]))));
    c.r[6] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(247);
    c.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[6] + c.r[0]))));
    c.r[5] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[2] = 0x8c0bd116u;
    c.cycles += 25;
    {
        c.pr = 0x8c06ec4eu;
        /* nop */
        c.pc = 0x8c06ec4au; callee(c, m, 0x8c0bd116u);
    }
    c.r[15] += static_cast<std::uint32_t>(4);
    c.r[0] = c.r[0] & 0xffu;
    m.write16_at(0x8c06ec52u, c.r[15] + 14u, static_cast<std::uint16_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[8] = static_cast<std::uint32_t>(1242);
    c.r[8] += c.r[3];
    c.r[6] = static_cast<std::uint32_t>(10);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[4] + c.r[0]))));
    c.r[3] = 0x8c0bcfeeu;
    c.cycles += 15;
    {
        c.pr = 0x8c06ec6cu;
        /* nop */
        c.pc = 0x8c06ec68u; callee(c, m, 0x8c0bcfeeu);
    }
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[8]))));
    c.r[2] += c.r[0];
    m.write16_at(0x8c06ec70u, c.r[8], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = m.read32(c.r[15] + 8u);
    c.r[8] = static_cast<std::uint32_t>(1242);
    c.r[8] += c.r[3];
    c.r[6] = static_cast<std::uint32_t>(12);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[4] + c.r[0]))));
    c.r[3] = 0x8c0bcfeeu;
    c.cycles += 15;
    {
        c.pr = 0x8c06ec8au;
        /* nop */
        c.pc = 0x8c06ec86u; callee(c, m, 0x8c0bcfeeu);
    }
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[8]))));
    c.r[2] += c.r[0];
    m.write16_at(0x8c06ec8eu, c.r[8], static_cast<std::uint16_t>(c.r[2]));
    c.r[3] = static_cast<std::uint32_t>(0);
    c.r[15] -= 4; m.write32_at(0x8c06ec92u, c.r[15], c.r[3]);
    c.r[7] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(236);
    c.r[7] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[7] + c.r[0]))));
    c.r[6] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(247);
    c.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[6] + c.r[0]))));
    c.r[5] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[5] + c.r[0]))));
    c.r[4] = m.read32(c.r[15] + 40u);
    c.r[0] = static_cast<std::uint32_t>(220);
    c.r[4] = m.read32(c.r[4] + c.r[0]);
    c.r[2] = 0x8c0bd116u;
    c.cycles += 20;
    {
        c.pr = 0x8c06ecb2u;
        /* nop */
        c.pc = 0x8c06ecaeu; callee(c, m, 0x8c0bd116u);
    }
    c.r[15] += static_cast<std::uint32_t>(4);
    m.write8_at(0x8c06ecb4u, c.r[15] + 3u, static_cast<std::uint8_t>(c.r[0]));
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>((-3073));
    c.r[0] = static_cast<std::uint32_t>(1180);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.r[1] &= c.r[2];
    c.r[0] = static_cast<std::uint32_t>(1180);
    m.write32_at(0x8c06ecc2u, c.r[3] + c.r[0], c.r[1]);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 3u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 1u) == 0;
    c.cycles += 13;
    if (c.t) { c.cycles += 1; goto L_8c06ecdc; }
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>(1024);
    c.r[0] = static_cast<std::uint32_t>(1180);
    c.r[0] = m.read32(c.r[3] + c.r[0]);
    c.r[0] |= c.r[1];
    c.r[2] = static_cast<std::uint32_t>(1180);
    c.r[2] += c.r[3];
    m.write32_at(0x8c06ecdau, c.r[2], c.r[0]);
    c.cycles += 8;
L_8c06ecdc:
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 3u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 2u) == 0;
    c.cycles += 5;
    {
        /* nop */
        goto L_8c06ed00;
    }
L_8c06ed00:
    c.cycles += 1;
    if (c.t) { c.cycles += 1; goto L_8c06ed10; }
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>(2048);
    c.r[0] = static_cast<std::uint32_t>(1180);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.r[1] |= c.r[2];
    c.r[0] = static_cast<std::uint32_t>(1180);
    m.write32_at(0x8c06ed0eu, c.r[3] + c.r[0], c.r[1]);
    c.cycles += 7;
L_8c06ed10:
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 3u))));
    c.r[0] = c.r[0] & 0xffu;
    c.r[0] >>= 2;
    c.r[0] >>= 2;
    c.t = c.r[0] & 1u; c.r[0] >>= 1;
    c.r[0] &= 7u;
    c.r[1] = static_cast<std::uint32_t>(1258);
    c.r[1] += c.r[3];
    m.write8_at(0x8c06ed22u, c.r[1], static_cast<std::uint8_t>(c.r[0]));
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[15] + 3u))));
    c.r[0] = c.r[0] & 0xffu;
    c.t = (c.r[0] & 8u) == 0;
    c.cycles += 14;
    if (c.t) { c.cycles += 1; goto L_8c06ed46; }
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[0] = m.read32(c.r[3] + c.r[0]);
    c.r[0] |= 1u;
    c.r[1] = static_cast<std::uint32_t>(1168);
    c.r[1] += c.r[3];
    m.write32_at(0x8c06ed38u, c.r[1], c.r[0]);
    c.cycles += 9;
    {
        /* nop */
        goto L_8c06ed54;
    }
L_8c06ed46:
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>((-2));
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.r[1] &= c.r[2];
    c.r[0] = static_cast<std::uint32_t>(1168);
    m.write32_at(0x8c06ed52u, c.r[3] + c.r[0], c.r[1]);
    c.cycles += 7;
L_8c06ed54:
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[0] = static_cast<std::uint32_t>(1168);
    c.r[0] = m.read32(c.r[3] + c.r[0]);
    c.r[0] |= 2u;
    c.r[1] = static_cast<std::uint32_t>(1168);
    c.r[1] += c.r[3];
    m.write32_at(0x8c06ed60u, c.r[1], c.r[0]);
    c.r[0] = m.read32(c.r[15] + 36u);
    c.r[1] = static_cast<std::uint32_t>(1184);
    c.r[0] = m.read32(c.r[1] + c.r[0]);
    c.t = (c.r[0] & 32u) == 0;
    c.cycles += 12;
    if (c.t) { c.cycles += 1; goto L_8c06ed78; }
    c.r[2] = m.read32(c.r[15] + 36u);
    c.r[3] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(1004);
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8(c.r[3] + c.r[0]))));
    c.r[0] = static_cast<std::uint32_t>(1004);
    m.write8_at(0x8c06ed76u, c.r[2] + c.r[0], static_cast<std::uint8_t>(c.r[3]));
    c.cycles += 6;
L_8c06ed78:
    c.r[3] = m.read32(c.r[15] + 36u);
    c.r[2] = static_cast<std::uint32_t>((-33));
    c.r[0] = static_cast<std::uint32_t>(1184);
    c.r[1] = m.read32(c.r[3] + c.r[0]);
    c.r[1] &= c.r[2];
    c.r[0] = static_cast<std::uint32_t>(1184);
    m.write32_at(0x8c06ed84u, c.r[3] + c.r[0], c.r[1]);
    c.r[6] = static_cast<std::uint32_t>(14);
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 14u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 4u);
    c.r[0] = static_cast<std::uint32_t>(234);
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[4] + c.r[0]))));
    c.r[3] = 0x8c0bcfeeu;
    c.cycles += 16;
    {
        c.pr = 0x8c06ed98u;
        /* nop */
        c.pc = 0x8c06ed94u; callee(c, m, 0x8c0bcfeeu);
    }
    c.r[5] = static_cast<std::uint32_t>(100);
    c.macl = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(c.r[0])) * static_cast<std::int32_t>(static_cast<std::int16_t>(c.r[5])));
    c.r[5] = c.macl;
    c.r[0] = m.read32(c.r[15] + 4u);
    c.r[1] = static_cast<std::uint32_t>(220);
    c.r[0] = m.read32(c.r[1] + c.r[0]);
    c.r[0] &= 12u;
    c.r[4] = c.r[0];
    c.r[4] >>= 2;
    c.r[2] = 0x8c0a5e94u;
    c.cycles += 12;
    {
        c.pr = 0x8c06edb0u;
        /* nop */
        c.pc = 0x8c06edacu; callee(c, m, 0x8c0a5e94u);
    }
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16(c.r[15] + 26u))));
    c.r[5] = c.r[0];
    c.r[4] = m.read32(c.r[15] + 36u);
    c.r[3] = 0x8c079176u;
    c.cycles += 6;
    {
        c.pr = 0x8c06edbcu;
        /* nop */
        c.pc = 0x8c06edb8u; callee(c, m, 0x8c079176u);
    }
    c.r[15] += static_cast<std::uint32_t>(40);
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
