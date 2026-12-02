#pragma once

#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}

namespace kofxi {
// Adapter for leaf 0x8C0A5A50. Shared with the isolated differential harness.
inline void call_team_resource_raw(dream::sh4::Ctx& ctx, dream::Memory& memory) {
    if (ctx.cycles >= ctx.next_event) {
        ctx.pc = 0x8C0A5A50u;
        dream::sh4::deliver_irq(ctx, memory);
    }
    auto& dc = static_cast<dream::mem::DcMemory&>(memory);
    const auto sp = ctx.r[15];
    const auto side = ctx.r[4];
    const auto index = ctx.r[5];
    ctx.r[15] = sp - 12u;
    memory.write32_at(0x8C0A5A52u, sp - 4u, side);
    memory.write32_at(0x8C0A5A54u, sp - 8u, index);
    hal_mem_set_ram(dc.ram());
    ctx.r[0] = uni_team_resource_raw(side, index);
    ctx.r[1] = index * 4u;
    ctx.r[2] = 0x8C27CBDCu;
    ctx.r[3] = 0x1F8u;
    ctx.macl = side * 0x1F8u;
    memory.write16_at(0x8C0A5A6Au, sp - 10u, static_cast<std::uint16_t>(ctx.r[0]));
    ctx.r[15] = sp;
    ctx.cycles += 17u;
}
}  // namespace kofxi
