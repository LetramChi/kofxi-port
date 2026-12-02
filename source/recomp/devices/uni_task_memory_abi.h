#pragma once
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}
// Normal entry CPU loops sharing all byte accesses with semantic C.
// Bind HAL to the same RAM; count zero fill deliberately wraps.
namespace kofxi {
inline void call_task_byte_fill(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c022be0u; deliver_irq(c, m); }
L_8c022be0:
    c.r[6] -= 1; c.t = c.r[6] == 0;
    uni_task_byte_write(c.r[4], c.r[5]);
    c.cycles += 4;
    {
        const bool taken = !c.t;
        c.r[4] += static_cast<std::uint32_t>(1);
        if (taken) { if (c.cycles >= c.next_event) { c.pc = 0x8c022be0u; deliver_irq(c, m); } goto L_8c022be0; }
    }
    c.cycles += 2;
    {
        const std::uint32_t rts_target = c.pr;
        /* nop */
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

inline void call_task_name_copy(dream::sh4::Ctx& c, dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = 0x8c0fc9f4u; deliver_irq(c, m); }
    c.r[1] = static_cast<std::uint32_t>(0);
    c.r[0] = c.r[5];
    c.r[7] = c.r[4];
    c.cycles += 5;
    {
        c.r[5] = c.r[1];
        goto L_8c0fca06;
    }
L_8c0fc9fe:
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_task_byte_read(c.r[0])))); c.r[0] += 1;
    c.r[5] += static_cast<std::uint32_t>(1);
    uni_task_byte_write(c.r[7], c.r[3]);
    c.r[7] += static_cast<std::uint32_t>(1);
    c.cycles += 4;
L_8c0fca06:
    c.t = c.r[5] >= c.r[6];
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c0fca1e; }
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(uni_task_byte_read(c.r[0]))));
    c.t = (c.r[3] & c.r[3]) == 0;
    c.cycles += 3;
    if (!c.t) { c.cycles += 1; if (c.cycles >= c.next_event) { c.pc = 0x8c0fc9feu; deliver_irq(c, m); } goto L_8c0fc9fe; }
    c.t = c.r[5] >= c.r[6];
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c0fca1e; }
L_8c0fca14:
    c.r[5] += static_cast<std::uint32_t>(1);
    uni_task_byte_write(c.r[7], c.r[1]);
    c.t = c.r[5] >= c.r[6];
    c.cycles += 5;
    {
        const bool taken = !c.t;
        c.r[7] += static_cast<std::uint32_t>(1);
        if (taken) { if (c.cycles >= c.next_event) { c.pc = 0x8c0fca14u; deliver_irq(c, m); } goto L_8c0fca14; }
    }
L_8c0fca1e:
    c.cycles += 2;
    {
        const std::uint32_t rts_target = c.pr;
        c.r[0] = c.r[4];
        if (rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}

}
