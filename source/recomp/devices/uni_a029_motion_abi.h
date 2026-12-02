#pragma once
#include "uni_extra_abi.h"

namespace kofxi {
struct A029MotionCounters {std::uint64_t entries[3]{},returns[3]{};};
inline A029MotionCounters a029_motion_counters;
// Entry-only local closure. No registry selection and no internal resume table.
// 0840FA is the existing register body, not a new semantic implementation.
inline void call_a029_motion_leaf(dream::sh4::Ctx& c,dream::Memory& m) {
    ++a029_motion_counters.entries[2];
    call_extra_body<0x8c0840fau,uni_extra_multiply_parts_regs>(c,m);
    ++a029_motion_counters.returns[2];
}
template<std::uint32_t (*Body)(UniExtraFpuRegs*,const UniExtraFpuCalls*,const UniExtraMemory*),
         void (*Observe)(std::uint32_t,const dream::sh4::Ctx&)=nullptr>
inline void call_a029_motion_body(dream::sh4::Ctx& c,dream::Memory& m) {
    constexpr unsigned index=Body==uni_a029_0844fc_regs?0u:1u;
    ++a029_motion_counters.entries[index];
    const auto entry_pr=c.pr;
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
        if constexpr(Observe!=nullptr) Observe(target,bridge.live);
        dream::sh4::GuestFn body=nullptr;
        if(target==0x8c084142u) body=&call_a029_motion_body<uni_a029_084142_regs,Observe>;
        else if(target==0x8c0840fau) body=&call_a029_motion_leaf;
        else std::abort();
        dream::sh4::call_guest_direct(bridge.live,bridge.memory,target,body);
        bridge.pull();regs->integer.pc=bridge.live.pr;
    };
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write};
    Body(&b.regs,&calls,&memory);b.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
    ++a029_motion_counters.returns[index];
}
} // namespace kofxi
