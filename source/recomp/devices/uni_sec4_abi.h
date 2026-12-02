#pragma once
#include "uni_resource_abi.h"

namespace kofxi {
// A000 leaf, 0x8C097E38. Preserve the generated SH-4 block's stack stores,
// scratch registers and entry IRQ poll, including sign extension of mov.w.
inline void call_sec4_a000(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C097E38u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    ctx.r[15] -= 12u;
    memory.write32_at(0x8C097E3Au, ctx.r[15] + 8u, ctx.r[4]);
    memory.write32_at(0x8C097E3Cu, ctx.r[15] + 4u, ctx.r[5]);
    memory.write32_at(0x8C097E3Eu, ctx.r[15], ctx.r[6]);
    ctx.r[2] = memory.read32(ctx.r[15] + 4u);
    ctx.r[3] = memory.read32(ctx.r[15] + 8u);
    ctx.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(
        static_cast<std::int16_t>(memory.read16(ctx.r[3]))));
    ctx.r[0] = 0xF2u;
    memory.write16_at(0x8C097E48u, ctx.r[2] + ctx.r[0],
                      static_cast<std::uint16_t>(ctx.r[1]));
    ctx.r[0] = 1u;
    ctx.r[15] += 12u;
    ctx.cycles += 13u;
}
}
