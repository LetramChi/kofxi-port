#pragma once
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/memory.h"
extern "C" {
#include "uni.h"
}

namespace kofxi {
// Semantic C queries with the original register/private-stack/cycle contract.
// HAL must address the same guest RAM as m. IRQ delivery uses runtime hooks.
inline void call_descriptor_fighter_context(dream::sh4::Ctx& c, dream::Memory& m) {
    if (c.cycles >= c.next_event) { c.pc=0x8C0A377Au; dream::sh4::deliver_irq(c,m); }
    c.r[15]-=12u;
    m.write32_at(0x8C0A377Cu,c.r[15]+8u,c.r[4]);
    c.r[0]=(m.read32(c.r[15]+8u)&12u)>>2u;
    m.write32_at(0x8C0A3784u,c.r[15]+4u,c.r[0]);
    c.r[0]=(m.read32(c.r[15]+8u)&48u)>>4u;
    m.write32_at(0x8C0A378Eu,c.r[15],c.r[0]);
    c.r[3]=504u;c.r[2]=m.read32(c.r[15]+4u);
    c.macl=c.r[2]*c.r[3];c.r[0]=c.macl;
    c.r[1]=m.read32(c.r[15])<<2u;c.r[2]=0x8C27CC0Cu;
    c.r[0]=uni_descriptor_fighter_context(c.r[4]);
    c.r[15]+=12u;c.cycles+=24u;
}
// Wrapper 0x8C0A3806 over the fighter-context leaf: private frame, bsr to
// 0x8C0A377A, null branch and the two return paths with original cycle costs.
inline void call_parent_actor_context(dream::sh4::Ctx& c, dream::Memory& m) {
    if (c.cycles >= c.next_event) { c.pc=0x8C0A3806u; dream::sh4::deliver_irq(c,m); }
    c.r[15]-=4u;m.write32_at(0x8C0A3806u,c.r[15],c.pr);
    c.r[15]-=8u;m.write32_at(0x8C0A380Au,c.r[15]+4u,c.r[4]);
    c.r[4]=m.read32(c.r[15]+4u);
    c.cycles+=6u;
    call_descriptor_fighter_context(c,m);
    m.write32_at(0x8C0A3812u,c.r[15],c.r[0]);
    c.t=(c.r[0]&c.r[0])==0u;
    c.cycles+=3u;
    if(!c.t){
        c.cycles+=1u;
        c.r[0]=m.read32(c.r[15]);
        c.r[0]=m.read32(c.r[0]+16u);
    }else c.r[0]=0u;
    c.r[15]+=8u;c.pr=m.read32(c.r[15]);c.r[15]+=4u;
    c.cycles+=c.t?5u:6u;
}
inline void call_indexed_parent_context(dream::sh4::Ctx& c, dream::Memory& m) {
    if (c.cycles >= c.next_event) { c.pc=0x8C0D0C60u; dream::sh4::deliver_irq(c,m); }
    c.r[15]-=12u;
    m.write32_at(0x8C0D0C62u,c.r[15]+8u,c.r[4]);
    c.r[3]=c.r[15]+7u;
    m.write8_at(0x8C0D0C68u,c.r[3],static_cast<uint8_t>(c.r[5]));
    c.r[0]=(m.read32(c.r[15]+8u)&12u)>>2u;
    m.write32_at(0x8C0D0C70u,c.r[15],c.r[0]);
    c.r[3]=504u;c.macl=c.r[0]*c.r[3];c.r[0]=c.macl;
    c.r[3]=0x8C27CC3Cu+c.r[0];
    c.r[0]=static_cast<uint32_t>(m.read8(c.r[15]+7u))<<2u;
    c.r[0]=uni_8c0d0c60(c.r[4],c.r[5]);
    c.r[15]+=12u;c.cycles+=21u;
}
}
