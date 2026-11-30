#pragma once
#include "uni_action_abi.h"

namespace kofxi {
inline void call_cancel_classification_runtime(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_cancel_classification(ctx, memory, true);
}

// 0x8C07E94C. Both resource checks and both transition calls remain observable.
// Not registered in production until differential integration is accepted.
inline void call_command_resources_available(dream::sh4::Ctx& ctx,
                                             dream::Memory& memory,
                                             bool runtime_frames = false) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C07E94Cu;
        dream::sh4::deliver_irq(ctx, memory);
    }
    const auto sp = ctx.r[15], frame = sp - 36u;
    memory.write32_at(0x8C07E94Cu, sp - 4u, ctx.pr);
    memory.write32_at(0x8C07E950u, frame + 28u, ctx.r[4]);
    memory.write32_at(0x8C07E952u, frame + 24u, ctx.r[5]);
    memory.write32_at(0x8C07E956u, frame + 12u, 0u);
    memory.write8_at(0x8C07E95Au, frame + 7u, 0u);
    memory.write32_at(0x8C07E95Eu, frame, 0u);
    ctx.r[15] = frame;
    ctx.r[1] = 220u;
    ctx.r[0] = (memory.read32(memory.read32(frame + 28u) + 220u) & 12u) >> 2u;
    memory.write32_at(0x8C07E96Au, frame + 20u, ctx.r[0]);
    for (unsigned index = 0; index != 2u; ++index) {
        ctx.r[4] = memory.read32(frame + 20u);
        ctx.r[5] = index;
        ctx.r[3] = 0x8C0A5A50u;
        ctx.cycles += index == 0u ? 21u : 6u;
        ctx.pr = index == 0u ? 0x8C07E976u : 0x8C07E982u;
        if (runtime_frames) {
            ctx.pc = index == 0u ? 0x8C07E972u : 0x8C07E97Eu;
            dream::sh4::call_guest_direct(ctx, memory, 0x8C0A5A50u, &call_team_resource_raw);
        } else call_team_resource_raw(ctx, memory);
        memory.write16_at(index == 0u ? 0x8C07E976u : 0x8C07E982u,
                          frame + 8u + index * 2u, static_cast<std::uint16_t>(ctx.r[0]));
    }
    for (unsigned index = 0; index != 2u; ++index) {
        if (index == 1u) memory.write32_at(0x8C07EA3Cu, frame, 0u);
        ctx.r[0] = 42u;
        ctx.r[2] = memory.read8(memory.read32(frame + 24u) + 42u);
        ctx.r[3] = 1u;
        ctx.t = ctx.r[2] > 1u;
        ctx.cycles += index == 0u ? 8u : 9u;
        if (ctx.t) ctx.cycles += 1u;
        else {
            const auto actor = memory.read32(frame + 28u);
            const auto descriptor = memory.read32(frame + 24u);
            ctx.r[1] = actor;
            ctx.r[2] = memory.read32(actor + 248u);
            ctx.r[15] = frame - 4u;
            memory.write32_at(index == 0u ? 0x8C07E998u : 0x8C07EA52u, ctx.r[15], ctx.r[2]);
            ctx.r[7] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(descriptor))));
            ctx.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(actor + 236u))));
            ctx.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(memory.read8(actor + 247u))));
            ctx.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(actor + 234u))));
            ctx.r[0] = 234u;
            ctx.cycles += 17u;
            ctx.pr = index == 0u ? 0x8C07E9B4u : 0x8C07EA6Eu;
            if (runtime_frames) {
                ctx.pc = index == 0u ? 0x8C07E9B0u : 0x8C07EA6Au;
                dream::sh4::call_guest_direct(ctx, memory, 0x8C07EE94u, &call_cancel_classification_runtime);
            } else call_cancel_classification(ctx, memory);
            ctx.r[15] = frame;
            memory.write8_at(index == 0u ? 0x8C07E9B6u : 0x8C07EA70u, frame + 7u, static_cast<std::uint8_t>(ctx.r[0]));
            const auto classification = ctx.r[0] & 255u;
            ctx.cycles += 5u;
            if (classification & 1u) {
                ctx.r[2] = index == 0u ? 0u : 112u;
                memory.write32_at(index == 0u ? 0x8C07E9D4u : 0x8C07EA7Au, frame, ctx.r[2]);
                ctx.cycles += index == 0u ? 6u : 4u;
            } else {
                ctx.cycles += 1u + 4u;
                if (classification & 2u) {
                    ctx.r[2] = index == 0u ? 0u : 112u;
                    memory.write32_at(index == 0u ? 0x8C07E9E4u : 0x8C07EA92u, frame, ctx.r[2]);
                    ctx.cycles += 4u;
                } else {
                    ctx.cycles += 1u + 4u;
                    if (classification & 4u) {
                        ctx.r[2] = 0u;
                        memory.write32_at(index == 0u ? 0x8C07E9F4u : 0x8C07EAA2u, frame, 0u);
                        ctx.cycles += 2u;
                    } else ctx.cycles += 1u;
                }
            }
        }
        const auto descriptor = memory.read32(frame + 24u);
        const auto flags = memory.read8(descriptor + 34u + index);
        const auto high = 112u * ((flags >> 2u) & 7u);
        auto cost = memory.read32(frame) + high;
        memory.write32_at(index == 0u ? 0x8C07EA0Cu : 0x8C07EABAu, frame, cost);
        ctx.macl = 112u * (flags & 3u);
        cost += ctx.macl >> 2u;
        ctx.r[1] = cost;
        memory.write32_at(index == 0u ? 0x8C07EA2Au : 0x8C07EADAu, frame, cost);
        ctx.cycles += index == 0u ? 22u : 23u;
        ctx.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(frame + 8u + 2u * index))));
        ctx.t = static_cast<std::int32_t>(ctx.r[0]) >= static_cast<std::int32_t>(cost);
        ctx.cycles += index == 0u ? 9u : 8u;
        if (ctx.t) {
            memory.write32_at(index == 0u ? 0x8C07EA38u : 0x8C07EAE6u, frame + 12u, memory.read32(frame + 12u) + 1u);
            ctx.cycles += 3u;
        } else ctx.cycles += 1u;
    }
    ctx.r[2] = 35u;
    ctx.r[3] = 112u;
    ctx.t = memory.read32(frame + 12u) == 2u;
    ctx.r[0] = ctx.t ? 1u : 0u;
    ctx.cycles += ctx.t ? 8u : 9u;
    ctx.pr = memory.read32(sp - 4u);
    ctx.r[15] = sp;
}
} // namespace kofxi
