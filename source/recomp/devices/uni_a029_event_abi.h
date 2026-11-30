#pragma once
#include "uni_extra_abi.h"

namespace kofxi {
// Runtime observation of the entry-only adapter. `entries` counts real C body
// entries (not empty queues); `from_08258c` counts those whose caller PC is the
// queue's own dispatcher call site. Counters are evidence, never acceptance.
struct A029EventCounters {std::uint64_t entries{},returns{},from_08258c{};};
inline A029EventCounters a029_event_counters;
inline void a029_event_original(dream::sh4::Ctx& c,dream::Memory& m,std::uint32_t target) {
    dream::sh4::call_guest_indirect(c,m,target);
}
// The complete dispatcher body is entry-only. Every nested target, including
// type5's dynamically selected transformation, remains an explicit guest call.
// This adapter supplies no runtime registration or internal-resume replacement.
template<void (*Original)(dream::sh4::Ctx&,dream::Memory&,std::uint32_t)=a029_event_original>
inline void call_a029_event_dispatch(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    ++a029_event_counters.entries;
    if(c.pr==0x8c0825bau) ++a029_event_counters.from_08258c;
    ExtraFpuBridge b{c,m};b.pull();b.regs.integer.pc=c.pc;
    UniExtraFpuCalls calls{};calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
        auto& bridge=*static_cast<ExtraFpuBridge*>(opaque);bridge.publish();
        if(bridge.live.cycles>=bridge.live.next_event) {
            bridge.live.pc=pc;dream::sh4::deliver_irq(bridge.live,bridge.memory);
        }
        bridge.pull();
    };
    calls.invoke=[](void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
        auto& bridge=*static_cast<ExtraFpuBridge*>(opaque);bridge.publish();bridge.live.pc=regs->integer.pc;
        Original(bridge.live,bridge.memory,target);
        bridge.pull();regs->integer.pc=bridge.live.pr;
    };
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write,
        ExtraFpuBridge::write_plain,ExtraFpuBridge::read_plain,ExtraFpuBridge::read_fast};
    uni_a029_0a2060_regs(&b.regs,&calls,&memory);b.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
    ++a029_event_counters.returns;
}
} // namespace kofxi
