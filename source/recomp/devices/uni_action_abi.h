#pragma once
#include "uni_resource_abi.h"

namespace kofxi {
// Fixed 16-byte invocation of 0x8C0FC658, preserving generated loop polls.
// ABI: r0=16, r1=destination, r2=source. No translated guest call.
inline void copy_classification_table(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C0FC658u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    ctx.r[15] -= 4u; memory.write32_at(0x8C0FC658u, ctx.r[15], ctx.r[2]);
    ctx.r[15] -= 4u; memory.write32_at(0x8C0FC65Au, ctx.r[15], ctx.r[3]);
    ctx.r[15] -= 4u; memory.write32_at(0x8C0FC65Cu, ctx.r[15], ctx.r[4]);
    ctx.t = false;
    ctx.cycles += 5u;
    ctx.r[4] = ctx.r[2] + 16u;
    ctx.cycles += 2u;
    constexpr std::uint32_t writes[] = {0x8C0FC668u, 0x8C0FC670u, 0x8C0FC678u, 0x8C0FC680u};
    for (unsigned group = 0; group != 4u; ++group) {
        for (unsigned byte = 0; byte != 4u; ++byte) {
            const auto value = memory.read8(ctx.r[2]++);
            ctx.r[0] = value < 128u ? value : value | 0xFFFFFF00u;
            memory.write8_at(writes[byte], ctx.r[1] + byte, value);
            ctx.t = ctx.r[4] > ctx.r[2];
            ctx.cycles += byte == 3u ? 5u : 4u;
        }
        ctx.r[1] += 4u;
        if (ctx.t) {
            ctx.cycles += 1u;
            if (ctx.cycles >= ctx.next_event) {
                ctx.pc = 0x8C0FC666u;
                dream::sh4::deliver_irq(ctx, memory);
            }
        }
    }
    ctx.r[4] = memory.read32(ctx.r[15]); ctx.r[15] += 4u;
    ctx.r[3] = memory.read32(ctx.r[15]); ctx.r[15] += 4u;
    ctx.cycles += 4u;
    ctx.r[2] = memory.read32(ctx.r[15]); ctx.r[15] += 4u;
}

inline void resolve_classification_record(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C0BCA26u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    ctx.r[15] -= 4u;
    ctx.r[2] = ctx.r[15] + 2u;
    memory.write16_at(0x8C0BCA2Cu, ctx.r[2], static_cast<std::uint16_t>(ctx.r[4]));
    ctx.r[0] = memory.read16(ctx.r[15] + 2u);
    ctx.r[1] = 0x8C35B058u;
    const auto row = memory.read8(ctx.r[1] + ctx.r[0]);
    memory.write8_at(0x8C0BCA36u, ctx.r[15] + 1u, row);
    ctx.r[3] = 152u;
    ctx.macl = row * 152u;
    ctx.r[2] = 0x8C35B1FCu;
    ctx.r[0] = memory.read32(ctx.r[2] + ctx.macl);
    ctx.r[15] += 4u;
    ctx.cycles += 19u;
}

// Shared ABI reconstruction of 0x8C0B6388. runtime_frames retains the
// scheduler call frames; production activation is experimental and opt-in.
inline void call_action_classification_isolated(dream::sh4::Ctx& ctx,
                                                dream::Memory& memory, bool runtime_frames = false) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C0B6388u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    hal_mem_set_ram(dc.ram());
    const auto sp = ctx.r[15], frame = sp - 52u;
    const auto selector = ctx.r[4], variant = ctx.r[5], action = ctx.r[6];
    auto cycles = 145u;
    memory.write32(sp - 4u, ctx.pr);
    memory.write32(frame + 44u, selector);
    memory.write8(frame + 43u, static_cast<std::uint8_t>(variant));
    memory.write16(frame + 40u, static_cast<std::uint16_t>(action));
    memory.write8(frame + 39u, 0u);
    ctx.r[15] = frame;
    ctx.r[0] = 16u;
    ctx.r[1] = frame;
    ctx.r[2] = 0x8C111630u;
    ctx.r[3] = 0x8C0FC658u;
    ctx.cycles += 18u;
    ctx.pr = 0x8C0B63ACu;
    if (runtime_frames) {
        ctx.pc = 0x8C0B63A8u;
        dream::sh4::call_guest_direct(ctx, memory, 0x8C0FC658u, &copy_classification_table);
    } else copy_classification_table(ctx, memory);
    memory.write32(frame + 16u, 80u + (action & 0xFFFFu));
    ctx.r[0] = 40u;
    ctx.r[1] = memory.read32(frame + 16u);
    ctx.r[4] = memory.read32(frame + 44u);
    ctx.r[3] = 0x8C0BCA26u;
    ctx.cycles += 9u;
    ctx.pr = 0x8C0B63BEu;
    if (runtime_frames) {
        ctx.pc = 0x8C0B63BAu;
        dream::sh4::call_guest_direct(ctx, memory, 0x8C0BCA26u, &resolve_classification_record);
    } else resolve_classification_record(ctx, memory);
    auto base = ctx.r[0];
    memory.write32(frame + 32u, base);
    ctx.r[1] = 0x8C35B058u;
    bool condition = base == 0u;
    if (base != 0u) {
        memory.write32(frame + 28u, base);
        auto offset = memory.read16(base + (variant & 255u) * 2u);
        memory.write32(frame + 20u, offset);
        condition = offset == 0xFFFFu;
        cycles = condition ? 181u : 178u;
        if (condition) {
            offset = memory.read16(base);
            memory.write32(frame + 20u, offset);
        }
        memory.write32(frame + 24u, base);
        base += offset;
        memory.write32(frame + 24u, base);
        memory.write32(frame + 28u, base);
        const auto suboffset = memory.read16(base);
        memory.write32(frame + 20u, suboffset);
        base += suboffset;
        memory.write32(frame + 24u, base);
        ctx.r[1] = base;
        memory.write8(frame + 39u, memory.read8(base + 80u + (action & 0xFFFFu)));
    }
    const auto raw = memory.read8(frame + 39u);
    const auto value = memory.read8(frame + (raw >> 4u));
    ctx.r[0] = value < 128u ? value : value | 0xFFFFFF00u;
    ctx.r[2] = frame;
    ctx.r[3] = 0xFFFFFFFCu;
    ctx.t = condition;
    ctx.pr = memory.read32(sp - 4u);
    ctx.r[15] = sp;
    ctx.cycles += cycles - 128u;
}
inline void call_action_classification_runtime(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    call_action_classification_isolated(ctx, memory, true);
}

// 0x8C07EE94: reconstruct both nested classifier frames and branch costs.
inline void call_cancel_classification(dream::sh4::Ctx& ctx, dream::Memory& memory,
                                       bool runtime_frames = false) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C07EE94u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    const auto sp = ctx.r[15], frame = sp - 24u;
    memory.write32_at(0x8C07EE94u, sp - 4u, ctx.pr);
    memory.write16_at(0x8C07EE9Cu, frame + 18u, static_cast<std::uint16_t>(ctx.r[4]));
    memory.write8_at(0x8C07EEA2u, frame + 17u, static_cast<std::uint8_t>(ctx.r[5]));
    memory.write16_at(0x8C07EEA8u, frame + 14u, static_cast<std::uint16_t>(ctx.r[6]));
    memory.write16_at(0x8C07EEAEu, frame + 12u, static_cast<std::uint16_t>(ctx.r[7]));
    memory.write8_at(0x8C07EEB2u, frame + 5u, 0u);
    ctx.r[15] = frame;
    auto classify = [&](unsigned action_offset, unsigned return_pc, unsigned call_pc, unsigned cost) {
        ctx.r[6] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(frame + action_offset))));
        ctx.r[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(memory.read8(frame + 17u))));
        ctx.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(memory.read16(frame + 18u))));
        ctx.r[4] = ctx.r[0] & 0xFFFFu;
        ctx.r[3] = 0x8C0B6388u;
        ctx.cycles += cost;
        ctx.pr = return_pc;
        if (runtime_frames) {
            ctx.pc = call_pc;
            dream::sh4::call_guest_direct(ctx, memory, 0x8C0B6388u, &call_action_classification_runtime);
        } else call_action_classification_isolated(ctx, memory);
        ctx.r[0] &= 0xF0u;
    };
    classify(14u, 0x8C07EEC8u, 0x8C07EEC4u, 26u);
    memory.write16_at(0x8C07EECCu, frame + 10u, static_cast<std::uint16_t>(ctx.r[0]));
    classify(12u, 0x8C07EEE2u, 0x8C07EEDEu, 13u);
    memory.write16_at(0x8C07EEE6u, frame + 8u, static_cast<std::uint16_t>(ctx.r[0]));
    ctx.r[0] = memory.read16(frame + 10u);
    ctx.t = ctx.r[0] == 0u;
    ctx.cycles += 7u;
    if (ctx.t) ctx.cycles += 1u;
    else {
        for (unsigned klass = 0x10u; klass <= 0x60u; klass += 0x10u) {
            ctx.t = ctx.r[0] == klass;
            ctx.cycles += 2u;
            if (ctx.t) { ctx.cycles += 1u; break; }
        }
        // Unrecognized classes take both BRA instructions (EF08 -> EF90 -> EF98).
        if (!ctx.t) ctx.cycles += 2u;
        const auto current = ctx.r[0];
        if (ctx.t && current >= 0x40u) {
            ctx.r[0] = memory.read16(frame + 8u);
            const auto target = ctx.r[0];
            const unsigned first = current == 0x40u ? 0x40u : 0x50u;
            ctx.t = target == first;
            ctx.cycles += 4u;
            if (ctx.t) ctx.cycles += 1u;
            else {
                ctx.t = target == (current == 0x40u ? 0x50u : 0x60u);
                ctx.cycles += 2u;
                if (ctx.t) ctx.cycles += 1u;
                else if (current == 0x40u) {
                    ctx.t = target == 0x60u;
                    ctx.cycles += 2u;
                    if (ctx.t) ctx.cycles += 1u;
                }
            }
            if (current == 0x40u && target == 0x40u) {
                ctx.r[3] = 0x00800010u;
                ctx.r[2] = memory.read32(sp);
                ctx.t = (ctx.r[2] & ctx.r[3]) == 0u;
                ctx.cycles += 4u;
                if (ctx.t) ctx.cycles += 1u;
                else {
                    memory.write8_at(0x8C07EF36u, frame + 5u, 4u);
                    ctx.cycles += 2u;
                }
                ctx.cycles += 2u;
            } else if (ctx.t) {
                const auto value = current == 0x40u || target == 0x50u ? 1u : 2u;
                const auto pc = current == 0x40u ? 0x8C07EF3Eu : current == 0x50u ?
                    (value == 1u ? 0x8C07EF5Au : 0x8C07EF62u) :
                    (value == 1u ? 0x8C07EF7Eu : 0x8C07EF86u);
                memory.write8_at(pc, frame + 5u, static_cast<std::uint8_t>(value));
                ctx.cycles += 4u;
            } else ctx.cycles += 2u;
        }
    }
    ctx.cycles += 2u;
    ctx.r[0] = memory.read8(frame + 5u);
    ctx.pr = memory.read32(sp - 4u);
    ctx.r[15] = sp;
    ctx.cycles += 5u;
}

} // namespace kofxi
