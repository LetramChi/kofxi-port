#pragma once
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// Guest CPU contract with all pool accesses supplied by shared semantic C.
// HAL must be bound to the same RAM as m. Normal entry, no resume dispatch.
namespace kofxi {
inline void call_task_pool_take(dream::sh4::Ctx& c, dream::Memory& m) {
    if (c.cycles >= c.next_event) { c.pc = 0x8C079C7Cu; dream::sh4::deliver_irq(c, m); }
    c.r[2] = 0x8C193444u;
    c.r[3] = uni_task_pool_index_read();
    c.r[1] = 256u;
    c.t = c.r[3] >= 256u;
    if (c.t) { c.r[0] = 0u; c.cycles += 10u; return; }
    const auto index = uni_task_pool_index_read();
    uni_task_pool_index_write(index + 1u);
    c.r[3] = 0x8C193044u;
    c.r[0] = uni_task_pool_slot_read(index);
    c.cycles += 16u;
}
inline void call_task_pool_return(dream::sh4::Ctx& c, dream::Memory& m) {
    if (c.cycles >= c.next_event) { c.pc = 0x8C079CB4u; dream::sh4::deliver_irq(c, m); }
    c.r[15] -= 4u;
    m.write32_at(0x8C079CB6u, c.r[15], c.r[4]);
    c.r[2] = 0x8C193444u;
    const auto index = (uni_task_pool_index_read() - 1u) & 0xFFFFu;
    uni_task_pool_index_write(index);
    c.r[3] = index * 4u;
    c.r[0] = 0x8C193044u;
    c.r[2] = m.read32(c.r[15]);
    uni_task_pool_slot_write(index, c.r[2]);
    c.r[15] += 4u;
    c.cycles += 14u;
}
}
