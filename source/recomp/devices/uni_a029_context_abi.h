#pragma once
#include "uni_extra_abi.h"
#include "uni_a029_motion_abi.h"
#include "uni_a029_event_abi.h"
#include "uni_a029_coordinator_abi.h"

namespace kofxi {
struct A029ContextCounters {std::uint64_t entries[10]{},returns[10]{};};
inline A029ContextCounters a029_context_counters;
// The runtime dispatch remains explicit for every not-yet-composed callee.
// Tests may substitute the dispatch mechanism, never the callee's behavior.
inline void a029_context_original_guest(dream::sh4::Ctx& c,dream::Memory& m,std::uint32_t target) {
    dream::sh4::call_guest_indirect(c,m,target);
}

template<std::uint32_t (*Body)(UniSec4Regs*,const UniSec4Calls*,const UniExtraMemory*),
         void (*Original)(dream::sh4::Ctx&,dream::Memory&,std::uint32_t)=a029_context_original_guest,
         bool ComposeEvent=false>
inline void call_a029_register_body(dream::sh4::Ctx& c,dream::Memory& m) {
    constexpr unsigned index=Body==uni_a029_context_regs?0u:Body==uni_a029_082616_regs?1u:
        Body==uni_a029_082664_regs?2u:Body==uni_a029_0829ac_regs?3u:Body==uni_a029_0824b8_regs?4u:
        Body==uni_a029_0b1804_regs?5u:Body==uni_a029_079230_regs?6u:Body==uni_a029_08258c_regs?7u:
        Body==uni_a029_076808_regs?8u:Body==uni_a029_078f80_regs?9u:9u;
    ++a029_context_counters.entries[index];
    const auto entry_pr=c.pr;
    ExtraBridge b{c,m};b.pull();b.regs.pc=c.pc;
    UniSec4Calls calls{};calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniSec4Regs*) {
        auto& bridge=*static_cast<ExtraBridge*>(opaque);bridge.publish();
        if(bridge.live.cycles>=bridge.live.next_event) {
            bridge.live.pc=pc;dream::sh4::deliver_irq(bridge.live,bridge.memory);
        }
        bridge.pull();
    };
    calls.invoke_regs=[](void* opaque,std::uint32_t target,UniSec4Regs* regs) {
        auto& bridge=*static_cast<ExtraBridge*>(opaque);bridge.publish();bridge.live.pc=regs->pc;
        dream::sh4::GuestFn recovered=nullptr;
        switch(target) {
        case 0x8c082616u:recovered=&call_a029_register_body<uni_a029_082616_regs,Original,ComposeEvent>;break;
        case 0x8c082664u:recovered=&call_a029_register_body<uni_a029_082664_regs,Original,ComposeEvent>;break;
        case 0x8c0829acu:recovered=&call_a029_register_body<uni_a029_0829ac_regs,Original,ComposeEvent>;break;
        case 0x8c0824b8u:recovered=&call_a029_register_body<uni_a029_0824b8_regs,Original,ComposeEvent>;break;
        case 0x8c0b1804u:recovered=&call_a029_register_body<uni_a029_0b1804_regs,Original,ComposeEvent>;break;
        case 0x8c079230u:recovered=&call_a029_register_body<uni_a029_079230_regs,Original,ComposeEvent>;break;
        case 0x8c0844fcu:recovered=&call_a029_motion_body<uni_a029_0844fc_regs>;break;
        case 0x8c08258cu:recovered=&call_a029_register_body<uni_a029_08258c_regs,Original,ComposeEvent>;break;
        case 0x8c076808u:recovered=&call_a029_register_body<uni_a029_076808_regs,Original,ComposeEvent>;break;
        case 0x8c078f80u:recovered=&call_a029_register_body<uni_a029_078f80_regs,Original,ComposeEvent>;break;
        // 0x8C078F80's cell callee: the verified transcription runs here instead
        // of the emitted unit. 0x8C079130 stays original (falls to Original).
        case 0x8c0cf610u:recovered=&call_a029_cell_guest;break;
        case 0x8c0a2060u:if constexpr(ComposeEvent) recovered=&call_a029_event_dispatch<Original>;break;
        }
        if(recovered) dream::sh4::call_guest_direct(bridge.live,bridge.memory,target,recovered);
        else Original(bridge.live,bridge.memory,target);
        bridge.pull();regs->pc=bridge.live.pr;return regs->r[0];
    };
    const UniExtraMemory memory{&b,ExtraBridge::read,ExtraBridge::write,nullptr,nullptr,ExtraBridge::read_fast};
    Body(&b.regs,&calls,&memory);b.publish();
    // Capture before the entry poll. An IRQ may change PR before the prologue
    // stores it; continuing the parent C frame would then be a false return.
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
    ++a029_context_counters.returns[index];
}

inline void call_a029_context(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_register_body<uni_a029_context_regs>(c,m);
}
// Entry-only composition: no resume table or override registration here.
// A runtime registration must retain or supply the original internal-resume path.
} // namespace kofxi
