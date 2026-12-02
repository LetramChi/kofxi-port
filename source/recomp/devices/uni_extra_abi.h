#pragma once
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"
extern "C" {
#include "uni.h"
}
#include "uni_creation_allocation_abi.h"
#include "uni_creation_counter_abi.h"
#include <cstring>

namespace kofxi {
// Each access publishes the body state before entering Memory. Observers and
// devices see the same registers/cycles as emitted instructions, and their
// changes are imported before the body continues. No global HAL bridge state.
struct ExtraBridge {
    dream::sh4::Ctx& live;
    dream::Memory& memory;
    UniSec4Regs regs{};
    void pull() {
        std::memcpy(regs.r, live.r, sizeof(regs.r));
        regs.t = live.t; regs.pr = live.pr;
        regs.mach = live.mach; regs.macl = live.macl;
    }
    void publish() {
        live.cycles += regs.cycles; regs.cycles = 0;
        std::memcpy(live.r, regs.r, sizeof(regs.r));
        live.t = regs.t; live.pr = regs.pr;
        live.mach = regs.mach; live.macl = regs.macl;
    }
    static std::uint32_t read(void* opaque, std::uint32_t pc, std::uint32_t address, unsigned width) {
        auto& b = *static_cast<ExtraBridge*>(opaque);
        b.publish();
        std::uint32_t value;
        if (width == 8) value = b.memory.read8_at(pc, address);
        else if (width == 16) value = b.memory.read16_at(pc, address);
        else value = b.memory.read32_at(pc, address);
        b.pull();
        return value;
    }
    static void write(void* opaque, std::uint32_t pc, std::uint32_t address,
                      std::uint32_t value, unsigned width) {
        auto& b = *static_cast<ExtraBridge*>(opaque);
        b.publish();
        if (width == 8) b.memory.write8_at(pc, address, static_cast<std::uint8_t>(value));
        else if (width == 16) b.memory.write16_at(pc, address, static_cast<std::uint16_t>(value));
        else b.memory.write32_at(pc, address, value);
        b.pull();
    }
    static std::uint32_t read_fast(void* opaque, std::uint32_t address, unsigned width) {
        auto& b = *static_cast<ExtraBridge*>(opaque);
        b.publish();
        const auto value = width == 8 ? std::uint32_t(b.memory.read8_fast(address)) :
            width == 16 ? std::uint32_t(b.memory.read16_fast(address)) : b.memory.read32_fast(address);
        b.pull();
        return value;
    }
};

template<std::uint32_t Address,
         std::uint32_t (*Body)(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*)>
inline void call_extra_body(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    // The only poll in this body is at entry. Deliver on the live Ctx before
    // crossing the C ABI, including any non-local control transfer from IRQ.
    if (c.cycles >= c.next_event) {
        c.pc = Address;
        dream::sh4::deliver_irq(c, m);
    }
    ExtraBridge bridge{c, m};
    bridge.pull();
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write};
    Body(&bridge.regs, nullptr, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
inline void call_extra_scaled_channel16(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C083B9Cu, uni_extra_scaled_channel16_regs>(c, m);
}
inline void call_extra_reset_channel(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C083966u, uni_extra_reset_channel_regs>(c, m);
}
inline void call_extra_scaled_pair16(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C083AFCu, uni_extra_scaled_pair16_regs>(c, m);
}
inline void call_extra_scaled_channel256(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C083A70u, uni_extra_scaled_channel256_regs>(c, m);
}
inline void call_extra_raw_channel16(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C0839E8u, uni_extra_raw_channel16_regs>(c, m);
}
inline void call_extra_flag4_channel16(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C083CF2u, uni_extra_flag4_channel16_regs>(c, m);
}
inline void call_extra_aux_noop(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C084C14u, uni_extra_aux_noop_regs>(c, m);
}
// Same contract as call_extra_body, plus the read_fast callback the two
// type2 handlers use for their untagged operand loads.
template<std::uint32_t Address,
         std::uint32_t (*Body)(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*)>
inline void call_extra_body_fast(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    if (c.cycles >= c.next_event) {
        c.pc = Address;
        dream::sh4::deliver_irq(c, m);
    }
    ExtraBridge bridge{c, m};
    bridge.pull();
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write,
        nullptr, nullptr, ExtraBridge::read_fast};
    Body(&bridge.regs, nullptr, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
// Six observed dispatch targets (R03 extended trace). Explicit opt-in
// registration only; the default runtime keeps running the emitted code.
inline void call_extra_noop_observed(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C08394Cu, uni_extra_noop_regs>(c, m);
}
inline void call_sec10_record_nop_observed(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C084E7Cu, uni_sec10_record_nop_regs>(c, m);
}
inline void call_sec10_record_type0_w0(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C084E96u, uni_sec10_record_type0_w0_regs>(c, m);
}
inline void call_sec10_record_type2_w0(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C084F4Au, uni_sec10_record_type2_w0_regs>(c, m);
}
inline void call_sec10_record_type2_w2(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body_fast<0x8C08506Cu, uni_sec10_record_type2_w2_regs>(c, m);
}
inline void call_sec10_record_type2_w4(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body_fast<0x8C085234u, uni_sec10_record_type2_w4_regs>(c, m);
}
struct ExtraFpuBridge {
    dream::sh4::Ctx& live;
    dream::Memory& memory;
    UniExtraFpuRegs regs{};
    void pull() {
        auto& i=regs.integer;
        std::memcpy(i.r,live.r,sizeof(i.r));i.t=live.t;i.pr=live.pr;i.mach=live.mach;i.macl=live.macl;
        std::memcpy(regs.fr,live.fr,sizeof(regs.fr));std::memcpy(regs.xf,live.xf,sizeof(regs.xf));
        regs.fpscr=live.fpscr;regs.fpul=live.fpul;
    }
    void publish() {
        auto& i=regs.integer;
        live.cycles+=i.cycles;i.cycles=0;
        std::memcpy(live.r,i.r,sizeof(i.r));live.t=i.t;live.pr=i.pr;live.mach=i.mach;live.macl=i.macl;
        std::memcpy(live.fr,regs.fr,sizeof(regs.fr));std::memcpy(live.xf,regs.xf,sizeof(regs.xf));
        live.fpscr=regs.fpscr;live.fpul=regs.fpul;
    }
    static std::uint32_t read(void* opaque,std::uint32_t pc,std::uint32_t address,unsigned width) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();
        const auto v=width==8?std::uint32_t(b.memory.read8_at(pc,address)):width==16?std::uint32_t(b.memory.read16_at(pc,address)):b.memory.read32_at(pc,address);
        b.pull();return v;
    }
    static void write(void* opaque,std::uint32_t pc,std::uint32_t address,std::uint32_t value,unsigned width) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();
        if(width==8)b.memory.write8_at(pc,address,static_cast<std::uint8_t>(value));
        else if(width==16)b.memory.write16_at(pc,address,static_cast<std::uint16_t>(value));
        else b.memory.write32_at(pc,address,value);
        b.pull();
    }
    static void write_plain(void* opaque,std::uint32_t address,std::uint32_t value) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();b.memory.write32(address,value);b.pull();
    }
    static std::uint32_t read_plain(void* opaque,std::uint32_t address,unsigned width) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();
        const auto value=width==8?std::uint32_t(b.memory.read8(address)):width==16?std::uint32_t(b.memory.read16(address)):b.memory.read32(address);
        b.pull();return value;
    }
    static std::uint32_t read_fast(void* opaque,std::uint32_t address,unsigned width) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();
        const auto value=width==8?std::uint32_t(b.memory.read8_fast(address)):width==16?std::uint32_t(b.memory.read16_fast(address)):b.memory.read32_fast(address);
        b.pull();return value;
    }
};
inline void call_extra_u8_8_to_float(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){c.pc=0x8c095110u;dream::sh4::deliver_irq(c,m);}
    ExtraFpuBridge b{c,m};b.pull();
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write,ExtraFpuBridge::write_plain,ExtraFpuBridge::read_plain,ExtraFpuBridge::read_fast};
    uni_extra_u8_8_to_float(&b.regs,nullptr,&memory);b.publish();
    if(c.pr!=entry_pr)dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_extra_aux_reset_float1(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){c.pc=0x8c084c2eu;dream::sh4::deliver_irq(c,m);}
    ExtraFpuBridge b{c,m};b.pull();
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write,ExtraFpuBridge::write_plain};
    uni_extra_aux_reset_float1_regs(&b.regs,nullptr,&memory);b.publish();
    if(c.pr!=entry_pr)dream::sh4::nonlocal_return(c,m,c.pr);
}
// A029 callee adapter; explicit opt-in registration lives in uni_manual.cpp.
inline void call_a029_079230(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    if (c.cycles >= c.next_event) {
        c.pc = 0x8c079230u;
        dream::sh4::deliver_irq(c, m);
    }
    ExtraBridge bridge{c, m}; bridge.pull();
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write,
        nullptr, nullptr, ExtraBridge::read_fast};
    uni_a029_079230_regs(&bridge.regs, nullptr, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
// 0x8C0C6200 adapter: integer-only register body, one entry poll, private
// 20-byte frame preserved by the C body. No callees and no FPU.
inline void call_a029_0c6200(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0c6200u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write,
        nullptr, nullptr, ExtraBridge::read_fast};
    uni_a029_0c6200_regs(&bridge.regs,&memory);
    bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
// 0x8C0C62D6 adapter: leaf effect-position commit, 12-byte private frame,
// no callees. The C body keeps the exact accesses and cycles.
inline void call_a029_0c62d6(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0c62d6u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write,
        nullptr, nullptr, ExtraBridge::read_fast};
    uni_a029_0c62d6_regs(&bridge.regs,&memory);
    bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
// 0x8C0BF2B8 / 0x8C0825E4 / 0x8C0BCA62 live adapters: entry-only register
// bodies with their emitted entry poll. The C bodies keep the exact accesses
// and cycle charges; no callee, no FPU state.
inline void call_a029_0bf2b8(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0bf2b8u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0bf2b8_regs(&bridge.regs,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0825e4(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0825e4u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0825e4_regs(&bridge.regs,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0bca62(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0bca62u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0bca62_regs(&bridge.regs,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
// 0x8C0B1788 live adapter: its 0x8C079A54 call stays an explicit callback on
// the same register file. The entry poll belongs to the emitted body.
inline void a029_original_indirect(dream::sh4::Ctx& c,dream::Memory& m,std::uint32_t target) {
    dream::sh4::call_guest_indirect(c,m,target);
}
template<void (*Callee)(dream::sh4::Ctx&,dream::Memory&,std::uint32_t)>
inline void call_a029_0b1788(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0b1788u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    UniSec4Calls calls{}; calls.context=&bridge;
    calls.poll=[](void* opaque,std::uint32_t pc,UniSec4Regs*) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();
        if(b.live.cycles>=b.live.next_event){b.live.pc=pc;dream::sh4::deliver_irq(b.live,b.memory);}
        b.pull();
    };
    calls.invoke_regs=[](void* opaque,std::uint32_t target,UniSec4Regs* regs) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();b.live.pc=regs->pc;
        Callee(b.live,b.memory,target);
        b.pull();regs->pc=b.live.pr;return regs->r[0];
    };
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0b1788_regs(&bridge.regs,&calls,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0b1788(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_0b1788<a029_original_indirect>(c,m);
}
// 0x8C0B16D4 live adapter: the register-exact allocator contract already lives
// in call_effect_allocation; expose it as a Ctx entry with the runtime's
// indirect call by default.
template<class Callee>
inline void call_a029_0b16d4(dream::sh4::Ctx& c,dream::Memory& m,Callee&& callee) {
    call_effect_allocation(c,m,callee);
}
inline void call_a029_0b16d4(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_0b16d4(c,m,[](dream::sh4::Ctx& cc,dream::Memory& mm,std::uint32_t target) {
        dream::sh4::call_guest_indirect(cc,mm,target);
    });
}
// 0x8C08D170 exact live body. The semantic creation-counter stages touch the
// guest tables through HAL, which would bypass the RAM observer; this
// transcription keeps the emitted read/write forms and cycle charges instead.
inline void call_a029_08d170(dream::sh4::Ctx& c,dream::Memory& m) {
    using namespace dream::sh4;
    [[maybe_unused]] const std::uint32_t entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c08d170u; dream::sh4::deliver_irq(c,m); }
    c.r[15] += static_cast<std::uint32_t>(-16);
    m.write32_at(0x8c08d172u,c.r[15]+12u,c.r[4]);
    c.r[2]=c.r[15]; c.r[2]+=11u;
    m.write8_at(0x8c08d178u,c.r[2],static_cast<std::uint8_t>(c.r[5]));
    c.r[2]=c.r[15]; c.r[2]+=11u;
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[2]))));
    c.r[0]&=127u;
    m.write8_at(0x8c08d182u,c.r[15]+9u,static_cast<std::uint8_t>(c.r[0]));
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+11u))));
    c.r[0]&=0xffu; c.r[3]=static_cast<std::uint32_t>(-7);
    c.r[0]=shld(c.r[0],c.r[3]); c.r[0]&=1u;
    m.write8_at(0x8c08d18eu,c.r[15]+7u,static_cast<std::uint8_t>(c.r[0]));
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+9u))));
    c.r[0]&=0xffu; c.t=c.r[0]==10u; c.cycles+=20;
    if(!c.t){ c.cycles+=1; goto L_8c08d1a0; }
    c.r[0]=0u; m.write8_at(0x8c08d19au,c.r[15]+10u,static_cast<std::uint8_t>(c.r[0]));
    c.cycles+=4; goto L_8c08d1cc;
L_8c08d1a0:
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+9u))));
    c.r[0]&=0xffu; c.t=c.r[0]==9u; c.cycles+=4;
    if(!c.t){ c.cycles+=1; goto L_8c08d1b0; }
    c.r[0]=0u; m.write8_at(0x8c08d1aau,c.r[15]+10u,static_cast<std::uint8_t>(c.r[0]));
    c.cycles+=4; goto L_8c08d1cc;
L_8c08d1b0:
    c.r[0]=m.read32_fast(c.r[15]+12u); c.r[0]&=12u; c.r[0]>>=2;
    c.r[3]=c.r[0]; c.t=c.r[0]>>31; c.r[0]<<=1; c.r[0]+=c.r[3];
    c.r[2]=0x8c217f2cu; c.r[2]+=c.r[0];
    c.r[0]=m.read32_fast(c.r[15]+12u); c.r[0]&=48u; c.r[0]>>=2; c.r[0]>>=2;
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[2]+c.r[0]))));
    m.write8_at(0x8c08d1cau,c.r[15]+10u,static_cast<std::uint8_t>(c.r[0]));
    c.cycles+=14;
L_8c08d1cc:
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+10u))));
    c.r[0]&=0xffu; c.r[3]=22u; c.macl=(c.r[0]&0xffffu)*(c.r[3]&0xffffu); c.r[0]=c.macl;
    c.r[2]=0x8c217f45u; c.r[2]+=c.r[0];
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+9u))));
    c.r[0]&=0xffu; c.t=c.r[0]>>31; c.r[0]<<=1; c.r[0]+=c.r[2]; c.r[2]=c.r[0];
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+7u))));
    c.r[0]&=0xffu;
    c.r[1]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[2]+c.r[0]))));
    c.r[1]+=1u; m.write8_at(0x8c08d1ecu,c.r[2]+c.r[0],static_cast<std::uint8_t>(c.r[1]));
    c.r[1]+=static_cast<std::uint32_t>(-1); c.r[0]=c.r[1];
    m.write8_at(0x8c08d1f2u,c.r[15]+8u,static_cast<std::uint8_t>(c.r[0]));
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+7u))));
    c.t=(c.r[0]&c.r[0])==0u; c.cycles+=23;
    if(c.t){ c.cycles+=1; goto L_8c08d22a; }
L_8c08d1fa:
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+8u))));
    c.r[2]=c.r[0]; c.r[2]&=0xffu; c.fpul=c.r[2];
    if(c.fpscr&(1u<<19)){ set_dr(c,2,static_cast<double>(static_cast<std::int32_t>(c.fpul))); }
    else { c.fr[3]=static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0]=0x8c08d268u;
    if(c.fpscr&(1u<<20)){ fmov_pair_load(c,2,read_pair(m,c.r[0])); }
    else { c.fr[2]=u2f(m.read32_fast(c.r[0])); }
    if(c.fpscr&(1u<<19)){ set_dr(c,2,get_dr(c,2)*get_dr(c,2)); }
    else { c.fr[3]*=c.fr[2]; }
    if(c.fpscr&(1u<<20)){ write_pair(m,c.r[15],fmov_pair_store(c,3)); }
    else { m.write32_at(0x8c08d20au,c.r[15],f2u(c.fr[3])); }
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+10u))));
    c.r[0]&=0xffu; c.r[2]=44u; c.macl=(c.r[0]&0xffffu)*(c.r[2]&0xffffu); c.r[0]=c.macl;
    c.r[1]=0x8c12aae4u; c.r[1]+=c.r[0];
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+9u))));
    c.r[0]&=0xffu; c.r[0]<<=2;
    if(c.fpscr&(1u<<20)){ fmov_pair_load(c,1,read_pair(m,c.r[1]+c.r[0])); }
    else { c.fr[1]=u2f(m.read32_fast(c.r[1]+c.r[0])); }
    if(c.fpscr&(1u<<19)){ set_dr(c,0,get_dr(c,0)-get_dr(c,2)); }
    else { c.fr[1]-=c.fr[3]; }
    if(c.fpscr&(1u<<20)){ write_pair(m,c.r[15],fmov_pair_store(c,1)); }
    else { m.write32_at(0x8c08d224u,c.r[15],f2u(c.fr[1])); }
    c.cycles+=24; goto L_8c08d256;
L_8c08d22a:
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+8u))));
    c.r[2]=c.r[0]; c.r[2]&=0xffu; c.fpul=c.r[2];
    if(c.fpscr&(1u<<19)){ set_dr(c,2,static_cast<double>(static_cast<std::int32_t>(c.fpul))); }
    else { c.fr[3]=static_cast<float>(static_cast<std::int32_t>(c.fpul)); }
    c.r[0]=0x8c08d268u;
    if(c.fpscr&(1u<<20)){ fmov_pair_load(c,2,read_pair(m,c.r[0])); }
    else { c.fr[2]=u2f(m.read32_fast(c.r[0])); }
    if(c.fpscr&(1u<<19)){ set_dr(c,2,get_dr(c,2)*get_dr(c,2)); }
    else { c.fr[3]*=c.fr[2]; }
    if(c.fpscr&(1u<<20)){ write_pair(m,c.r[15],fmov_pair_store(c,3)); }
    else { m.write32_at(0x8c08d23au,c.r[15],f2u(c.fr[3])); }
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+10u))));
    c.r[0]&=0xffu; c.r[2]=44u; c.macl=(c.r[0]&0xffffu)*(c.r[2]&0xffffu); c.r[0]=c.macl;
    c.r[1]=0x8c12aae4u; c.r[1]+=c.r[0];
    c.r[0]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15]+9u))));
    c.r[0]&=0xffu; c.r[0]<<=2;
    if(c.fpscr&(1u<<20)){ fmov_pair_load(c,1,read_pair(m,c.r[1]+c.r[0])); }
    else { c.fr[1]=u2f(m.read32_fast(c.r[1]+c.r[0])); }
    if(c.fpscr&(1u<<19)){ set_dr(c,0,get_dr(c,0)+get_dr(c,2)); }
    else { c.fr[1]+=c.fr[3]; }
    if(c.fpscr&(1u<<20)){ write_pair(m,c.r[15],fmov_pair_store(c,1)); }
    else { m.write32_at(0x8c08d254u,c.r[15],f2u(c.fr[1])); }
    c.cycles+=22;
L_8c08d256:
    if(c.fpscr&(1u<<20)){ fmov_pair_load(c,0,read_pair(m,c.r[15])); }
    else { c.fr[0]=u2f(m.read32_fast(c.r[15])); }
    c.r[15]+=16u; c.cycles+=4;
    {
        const std::uint32_t rts_target=c.pr;
        if(rts_target!=entry_pr) nonlocal_return(c,m,rts_target);
        return;
    }
}
// 0x8C0939B0 / 0x8C0BF808 adapters: leaf bodies with one original callee each,
// invoked on the same live register file through invoke_regs. The entry poll is
// part of the emitted body, so the adapter delivers it before crossing the C
// ABI; the generated callee is otherwise a raw callback.
template<void (*Callee)(dream::sh4::Ctx&,dream::Memory&,std::uint32_t)>
inline void call_a029_0939b0(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0939b0u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    UniSec4Calls calls{}; calls.context=&bridge;
    calls.poll=[](void* opaque,std::uint32_t pc,UniSec4Regs*) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();
        if(b.live.cycles>=b.live.next_event){b.live.pc=pc;dream::sh4::deliver_irq(b.live,b.memory);}
        b.pull();
    };
    calls.invoke_regs=[](void* opaque,std::uint32_t target,UniSec4Regs* regs) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();b.live.pc=regs->pc;
        Callee(b.live,b.memory,target);
        b.pull();regs->pc=b.live.pr;return regs->r[0];
    };
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0939b0_regs(&bridge.regs,&calls,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0939b0(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_0939b0<a029_original_indirect>(c,m);
}
template<void (*Callee)(dream::sh4::Ctx&,dream::Memory&,std::uint32_t)>
inline void call_a029_0bf808(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){ c.pc=0x8c0bf808u; dream::sh4::deliver_irq(c,m); }
    ExtraBridge bridge{c,m}; bridge.pull();
    UniSec4Calls calls{}; calls.context=&bridge;
    calls.poll=[](void* opaque,std::uint32_t pc,UniSec4Regs*) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();
        if(b.live.cycles>=b.live.next_event){b.live.pc=pc;dream::sh4::deliver_irq(b.live,b.memory);}
        b.pull();
    };
    calls.invoke_regs=[](void* opaque,std::uint32_t target,UniSec4Regs* regs) {
        auto& b=*static_cast<ExtraBridge*>(opaque);b.publish();b.live.pc=regs->pc;
        Callee(b.live,b.memory,target);
        b.pull();regs->pc=b.live.pr;return regs->r[0];
    };
    const UniExtraMemory memory{&bridge,ExtraBridge::read,ExtraBridge::write,
        nullptr,nullptr,ExtraBridge::read_fast};
    uni_a029_0bf808_regs(&bridge.regs,&calls,&memory);bridge.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0bf808(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_0bf808<a029_original_indirect>(c,m);
}
// EC94 pair 0x8C0C4ACE/0x8C0C4C32 adapters: FPU register bodies with four
// original callees each, all through the live invoke callback.
template<std::uint32_t Entry,std::uint32_t (*Body)(UniExtraFpuRegs*,const UniExtraFpuCalls*,const UniExtraMemory*)>
inline void call_a029_ec94_body(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    if(c.cycles>=c.next_event){c.pc=Entry;dream::sh4::deliver_irq(c,m);}
    ExtraFpuBridge b{c,m};b.pull();b.regs.integer.pc=c.pc;
    UniExtraFpuCalls calls{};calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
        auto& bridge=*static_cast<ExtraFpuBridge*>(opaque);bridge.publish();
        if(bridge.live.cycles>=bridge.live.next_event){bridge.live.pc=pc;dream::sh4::deliver_irq(bridge.live,bridge.memory);}
        bridge.pull();
    };
    calls.invoke=[](void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
        auto& bridge=*static_cast<ExtraFpuBridge*>(opaque);bridge.publish();bridge.live.pc=regs->integer.pc;
        dream::sh4::call_guest_indirect(bridge.live,bridge.memory,target);
        bridge.pull();regs->integer.pc=bridge.live.pr;
    };
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write,
        ExtraFpuBridge::write_plain,ExtraFpuBridge::read_plain,ExtraFpuBridge::read_fast};
    Body(&b.regs,&calls,&memory);b.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_a029_0c4ace(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c4aceu,uni_a029_0c4ace_regs>(c,m);
}
inline void call_a029_0c4c32(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c4c32u,uni_a029_0c4c32_regs>(c,m);
}
inline void call_a029_0c5588(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c5588u,uni_a029_0c5588_regs>(c,m);
}
inline void call_a029_0c56f4(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c56f4u,uni_a029_0c56f4_regs>(c,m);
}
inline void call_a029_0c5854(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c5854u,uni_a029_0c5854_regs>(c,m);
}
inline void call_a029_0c5b42(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c5b42u,uni_a029_0c5b42_regs>(c,m);
}
inline void call_a029_0c5c38(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c5c38u,uni_a029_0c5c38_regs>(c,m);
}
inline void call_a029_0c5238(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c5238u,uni_a029_0c5238_regs>(c,m);
}
inline void call_a029_0c53e0(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c53e0u,uni_a029_0c53e0_regs>(c,m);
}
inline void call_a029_0c4f9c(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c4f9cu,uni_a029_0c4f9c_regs>(c,m);
}
inline void call_a029_0c59e0(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c59e0u,uni_a029_0c59e0_regs>(c,m);
}
inline void call_a029_0c4d9c(dream::sh4::Ctx& c,dream::Memory& m) {
    call_a029_ec94_body<0x8c0c4d9cu,uni_a029_0c4d9c_regs>(c,m);
}
// A029 resource handler 0x8C0C3B34 and dispatcher 0x8C0C6338 adapters. Every
// callee call site goes through call_guest_indirect, so a registered override
// takes precedence and the emitted original runs otherwise, exactly like the
// emitted call sites these bodies transcribe. Explicit opt-in registration only.
inline void call_a029_0c3b34(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    if (c.cycles >= c.next_event) {
        c.pc = 0x8c0c3b34u;
        dream::sh4::deliver_irq(c, m);
    }
    ExtraFpuBridge bridge{c, m}; bridge.pull();
    UniExtraFpuCalls calls{}; calls.context = &bridge;
    calls.poll = [](void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
        auto& b = *static_cast<ExtraFpuBridge*>(opaque);
        b.publish();
        if (b.live.cycles >= b.live.next_event) {
            b.live.pc = pc;
            dream::sh4::deliver_irq(b.live, b.memory);
        }
        b.pull();
    };
    calls.invoke = [](void* opaque, std::uint32_t target, UniExtraFpuRegs* regs) {
        auto& b = *static_cast<ExtraFpuBridge*>(opaque);
        b.publish(); b.live.pc = regs->integer.pc;
        dream::sh4::call_guest_indirect(b.live, b.memory, target);
        b.pull(); regs->integer.pc = b.live.pr;
    };
    const UniExtraMemory memory{&bridge, ExtraFpuBridge::read, ExtraFpuBridge::write,
        ExtraFpuBridge::write_plain, ExtraFpuBridge::read_plain, ExtraFpuBridge::read_fast};
    uni_a029_0c3b34_regs(&bridge.regs, &calls, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
inline void call_a029_0c6338(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    if (c.cycles >= c.next_event) {
        c.pc = 0x8c0c6338u;
        dream::sh4::deliver_irq(c, m);
    }
    ExtraFpuBridge bridge{c, m}; bridge.pull();
    UniExtraFpuCalls calls{}; calls.context = &bridge;
    calls.poll = [](void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
        auto& b = *static_cast<ExtraFpuBridge*>(opaque);
        b.publish();
        if (b.live.cycles >= b.live.next_event) {
            b.live.pc = pc;
            dream::sh4::deliver_irq(b.live, b.memory);
        }
        b.pull();
    };
    calls.invoke = [](void* opaque, std::uint32_t target, UniExtraFpuRegs* regs) {
        auto& b = *static_cast<ExtraFpuBridge*>(opaque);
        b.publish(); b.live.pc = regs->integer.pc;
        dream::sh4::call_guest_indirect(b.live, b.memory, target);
        b.pull(); regs->integer.pc = b.live.pr;
    };
    const UniExtraMemory memory{&bridge, ExtraFpuBridge::read, ExtraFpuBridge::write,
        ExtraFpuBridge::write_plain, ExtraFpuBridge::read_plain, ExtraFpuBridge::read_fast};
    uni_a029_0c6338_regs(&bridge.regs, &calls, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
inline void call_extra_aux_operand_float(dream::sh4::Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    ExtraFpuBridge b{c,m};b.pull();
    UniExtraFpuCalls calls{};calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();
        if(b.live.cycles>=b.live.next_event){b.live.pc=pc;dream::sh4::deliver_irq(b.live,b.memory);}
        b.pull();
    };
    calls.invoke=[](void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
        auto& b=*static_cast<ExtraFpuBridge*>(opaque);b.publish();b.live.pc=regs->integer.pc;
        dream::sh4::call_guest_direct(b.live,b.memory,target,&call_extra_u8_8_to_float);
        b.pull();regs->integer.pc=b.live.pr;
    };
    const UniExtraMemory memory{&b,ExtraFpuBridge::read,ExtraFpuBridge::write,
        ExtraFpuBridge::write_plain,ExtraFpuBridge::read_plain,ExtraFpuBridge::read_fast};
    uni_extra_aux_operand_float_regs(&b.regs,&calls,&memory);b.publish();
    if(c.pr!=entry_pr)dream::sh4::nonlocal_return(c,m,c.pr);
}
inline void call_extra_multiply_parts(dream::sh4::Ctx& c, dream::Memory& m) {
    call_extra_body<0x8C0840FAu, uni_extra_multiply_parts_regs>(c, m);
}
inline void call_extra_scaled_pair_relative(dream::sh4::Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    ExtraBridge bridge{c, m}; bridge.pull();
    UniSec4Calls calls{}; calls.context = &bridge;
    calls.poll = [](void* opaque, std::uint32_t pc, UniSec4Regs*) {
        auto& b = *static_cast<ExtraBridge*>(opaque);
        b.publish();
        if (b.live.cycles >= b.live.next_event) {
            b.live.pc = pc;
            dream::sh4::deliver_irq(b.live, b.memory);
        }
        b.pull();
    };
    calls.invoke_regs = [](void* opaque, std::uint32_t target, UniSec4Regs* regs) {
        auto& b = *static_cast<ExtraBridge*>(opaque);
        b.publish(); b.live.pc = regs->pc;
        dream::sh4::call_guest_direct(b.live, b.memory, target, &call_extra_multiply_parts);
        b.pull(); regs->pc = b.live.pr;
        return regs->r[0];
    };
    const UniExtraMemory memory{&bridge, ExtraBridge::read, ExtraBridge::write};
    uni_extra_scaled_pair_relative_regs(&bridge.regs, &calls, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}
} // namespace kofxi
