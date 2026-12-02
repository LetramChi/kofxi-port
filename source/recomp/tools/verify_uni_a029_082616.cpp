// Directed differential of the 082616 outer gate and 082664 transition helper.
// Every non-lifted callee executes original SH-4; no synthetic callee stubs.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/system.h"
#include "../devices/uni_extra_abi.h"
#include "../devices/uni_a029_context_abi.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <set>
#include <tuple>
#include <vector>
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { std::abort(); }

using dream::sh4::Ctx;
using dream::mem::DcMemory;
static void check(bool b,const char* why) { if (!b) throw std::runtime_error(why); }
struct Access { bool write; unsigned width; std::uint32_t address,value; bool operator==(const Access&) const=default; };
struct Call { std::uint32_t target; Ctx context; };
static std::vector<Call>* calls_seen;
/* The composed cell (`uni_8c0cf610`) reads and writes guest RAM through hal_mem_*,
 * which bypasses DcMemory's observers and journal. Routing those accesses into
 * the armed side trace keeps the ordered-access comparison exact, and the write
 * list proves the only stores the journal cannot undo are the cell's own. */
static std::vector<Access>* hal_accesses;
static std::vector<Access>* hal_writes;
/* While an original callee runs as interpreted SH-4 its instruction fetches go
 * through the same memory interface as data, and the composed C callee's
 * accesses go through hal_mem_* instead. Both callee-internal streams are out
 * of this trace (the callee contract is compared by Ctx/cycles/RAM and by the
 * whole-function instruction run), so the ordered trace covers the dispatcher's
 * own accesses on both sides. */
static bool trace_suspended;
extern "C" void hal_mem_trace_read(std::uint8_t w,std::uint32_t a,std::uint32_t v) {
    if(hal_accesses) hal_accesses->push_back({false,static_cast<unsigned>(w/8u),a,v});
}
extern "C" void hal_mem_trace_write(std::uint8_t w,std::uint32_t a,std::uint32_t v) {
    if(hal_accesses) hal_accesses->push_back({true,static_cast<unsigned>(w/8u),a,v});
    if(hal_writes) hal_writes->push_back({true,static_cast<unsigned>(w/8u),a,v});
}
static bool compose_helper=false;
static bool expose_0829ac=false;
static bool recover_0829ac=false;
static std::uint32_t expected_row=0,expected_context=0;
static unsigned guards=0;
static unsigned c_0829ac_entries=0;
static bool context_adapter_audit=false;
static bool compose_coordinators=false;
static bool coordinator_emit_reference=false;
static unsigned caller_adapter_entries=0;
static std::uint32_t capture_return_pc=0;
static int event_count_change=-1;
static unsigned event_calls=0;
struct CallerContinuationCaptured {};
static void capture_continuation(const Ctx& c) {
    if(capture_return_pc && c.pr==capture_return_pc) throw CallerContinuationCaptured{};
}
static std::set<std::uint32_t> sites_0829ac;
static void lifted(Ctx& c,DcMemory& m,bool helper=false,bool update=false,bool caller=false);
static void context_original_dispatch(Ctx& c,dream::Memory& m,std::uint32_t target);
static std::uint32_t raw32(DcMemory& m,std::uint32_t address) {
    check((address&0x1f000000u)==0x0c000000u && (address&0xffffffu)<=DcMemory::kRamSize-4u,
          "contract inspection requires a complete main-RAM word");
    const auto* p=m.ram()+(address&0xffffffu);
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}

static void original_call(Ctx& c,DcMemory& m,std::uint32_t target) {
    if(expose_0829ac && target==0x8c082d78u) {
        // Seven-argument contract constructed by 0829AC, not a four-register
        // semantic approximation. Read raw RAM to avoid verifier-only trace reads.
        constexpr std::uint32_t actor=0x8c197594u;
        check(c.r[4]==actor+0x268u && c.r[5]==expected_row &&
              c.r[6]==actor+668u && c.r[7]==actor,"082D78 register contract mismatch");
        check(raw32(m,c.r[15])==actor+788u && raw32(m,c.r[15]+4u)==expected_context &&
              raw32(m,c.r[15]+8u)==actor,"082D78 three stack arguments mismatch");
    }
    const bool composed_target=target==0x8c0824b8u || target==0x8c0b1804u || target==0x8c079230u;
    if (calls_seen && !(context_adapter_audit && composed_target)) calls_seen->push_back({target,c});
    const auto ret=c.pr; c.pc=target;
    dream::devinterp::Options o; o.call_translated=false; o.max_instructions=2000000;
    const bool suspend_trace=target==0x8c0cf610u;
    if(suspend_trace) trace_suspended=true;
    const auto stop=dream::devinterp::run(c,m,ret,o);
    if(suspend_trace) trace_suspended=false;
    if(stop!=dream::devinterp::Stop::Returned)
        std::fprintf(stderr,"CALLEE_NO_RETURN target=%08x pc=%08x sp=%08x stop=%u\n",target,c.pc,c.r[15],static_cast<unsigned>(stop));
    check(stop==dream::devinterp::Stop::Returned,"original callee did not return");
    if(target==0x8c0a2060u && event_count_change>=0 && event_calls++==0)
        m.write8(0x8c217958u,static_cast<std::uint8_t>(event_count_change));
    capture_continuation(c);
}
#define CALLEE(a) static void fn_##a(Ctx& c,dream::Memory& m) { original_call(c,static_cast<DcMemory&>(m),0x##a##u); }
CALLEE(8c0bc7b8) CALLEE(8c082330)
CALLEE(8c08249a) CALLEE(8c082574) CALLEE(8c0bd30e) CALLEE(8c0b18c0)
CALLEE(8c082d78) CALLEE(8c0b18a4) CALLEE(8c08d490)
CALLEE(8c096792) CALLEE(8c084a34) CALLEE(8c0965a4)
CALLEE(8c08d898) CALLEE(8c0a2060)
CALLEE(8c0c6338) CALLEE(8c0a3806)
CALLEE(8c0a5bf0) CALLEE(8c087caa) CALLEE(8c0b1a16) CALLEE(8c0b1a64)
CALLEE(8c0b1ab4) CALLEE(8c0b1b94) CALLEE(8c0cf610) CALLEE(8c079130)
#undef CALLEE
static void fn_8c076808(Ctx& c,dream::Memory& m);
static void fn_8c078f80(Ctx& c,dream::Memory& m);
static void fn_8c082664(Ctx& c,dream::Memory& m);
static void fn_8c0829ac(Ctx& c,dream::Memory& m);
static void fn_8c0824b8(Ctx& c,dream::Memory& m);
static void fn_8c0b1804(Ctx& c,dream::Memory& m);
static void fn_8c079230(Ctx& c,dream::Memory& m);
static void fn_8c0844fc(Ctx& c,dream::Memory& m);
static void fn_8c084142(Ctx& c,dream::Memory& m);
static void fn_8c0840fa(Ctx& c,dream::Memory& m);
static void fn_8c08258c(Ctx& c,dream::Memory& m);
#include "uni_a029_082616_original.inc"
#include "uni_a029_0cf610_original.inc"
static void fn_8c076808(Ctx& c,dream::Memory& m) {
    if(coordinator_emit_reference)a029_082616_original::fn_8c076808(c,m);
    else if(compose_coordinators)kofxi::call_a029_register_body<uni_a029_076808_regs,context_original_dispatch>(c,m);
    else original_call(c,static_cast<DcMemory&>(m),0x8c076808u);
}
static void fn_8c078f80(Ctx& c,dream::Memory& m) {
    if(coordinator_emit_reference)a029_082616_original::fn_8c078f80(c,m);
    else if(compose_coordinators)kofxi::call_a029_register_body<uni_a029_078f80_regs,context_original_dispatch>(c,m);
    else original_call(c,static_cast<DcMemory&>(m),0x8c078f80u);
}
#define MOTION_REFERENCE(a) static void fn_##a(Ctx& c,dream::Memory& m) { \
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x##a##u,c}); \
    a029_082616_original::fn_##a(c,m);capture_continuation(c); }
MOTION_REFERENCE(8c0844fc)
MOTION_REFERENCE(8c084142)
MOTION_REFERENCE(8c0840fa)
#undef MOTION_REFERENCE
static void fn_8c08258c(Ctx& c,dream::Memory& m) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c08258cu,c});
    a029_082616_original::fn_8c08258c(c,m);capture_continuation(c);
}
static void fn_8c079230(Ctx& c,dream::Memory& memory) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c079230u,c});
    a029_082616_original::fn_8c079230(c,static_cast<DcMemory&>(memory));capture_continuation(c);
}
static void fn_8c0824b8(Ctx& c,dream::Memory& memory) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c0824b8u,c});
    a029_082616_original::fn_8c0824b8(c,static_cast<DcMemory&>(memory));capture_continuation(c);
}
static void fn_8c0b1804(Ctx& c,dream::Memory& memory) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c0b1804u,c});
    a029_082616_original::fn_8c0b1804(c,static_cast<DcMemory&>(memory));capture_continuation(c);
}
static void fn_8c082616(Ctx& c,dream::Memory& memory) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c082616u,c});
    auto& m=static_cast<DcMemory&>(memory);
    if(compose_helper) lifted(c,m);
    else a029_082616_original::fn_8c082616(c,m);
    capture_continuation(c);
}
#include "uni_a029_context_original.inc"
static void fn_8c0829ac(Ctx& c,dream::Memory& memory) {
    auto& m=static_cast<DcMemory&>(memory);
    if(!expose_0829ac) { original_call(c,m,0x8c0829acu); return; }
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c0829acu,c});
    if(recover_0829ac && compose_helper) lifted(c,m,false,true);
    else a029_082616_original::fn_8c0829ac(c,m);
}
static void fn_8c082664(Ctx& c,dream::Memory& memory) {
    if(calls_seen && !context_adapter_audit) calls_seen->push_back({0x8c082664u,c});
    auto& m=static_cast<DcMemory&>(memory);
    if(compose_helper) lifted(c,m,true);
    else a029_082616_original::fn_8c082664(c,m);
}

struct Bridge { Ctx& c; DcMemory& m; };
static void poll(void* p,std::uint32_t pc,UniSec4Regs* r) {
    auto& b=*static_cast<Bridge*>(p); b.c.cycles+=r->cycles; r->cycles=0;
    if (b.c.cycles>=b.c.next_event) {
        // Publish the current file before entering the real handler, then import
        // its architectural effects. A poll is not just a cycle/PC notification.
        std::memcpy(b.c.r,r->r,sizeof r->r);b.c.pr=r->pr;b.c.t=r->t;
        b.c.mach=r->mach;b.c.macl=r->macl;b.c.pc=pc;
        dream::sh4::deliver_irq(b.c,b.m);
        std::memcpy(r->r,b.c.r,sizeof r->r);r->pr=b.c.pr;r->t=b.c.t;
        r->mach=b.c.mach;r->macl=b.c.macl;r->pc=b.c.pc;
    }
}
static std::uint32_t rd(void* p,std::uint32_t pc,std::uint32_t a,unsigned w) {
    auto& b=*static_cast<Bridge*>(p);
    const auto v=w==8?b.m.read8_at(pc,a):w==16?b.m.read16_at(pc,a):b.m.read32_at(pc,a);
    return static_cast<std::uint32_t>(v);
}
static void wr(void* p,std::uint32_t pc,std::uint32_t a,std::uint32_t v,unsigned w) {
    auto& b=*static_cast<Bridge*>(p);
    if(w==8)b.m.write8_at(pc,a,static_cast<std::uint8_t>(v)); else if(w==16)b.m.write16_at(pc,a,static_cast<std::uint16_t>(v)); else b.m.write32_at(pc,a,v);
}
static std::uint32_t invoke_cb(void* p,std::uint32_t target,UniSec4Regs* r) {
    auto& b=*static_cast<Bridge*>(p); b.c.cycles+=r->cycles; r->cycles=0;
    b.c.pc=r->pc; b.c.pr=r->pr; std::memcpy(b.c.r,r->r,sizeof r->r); b.c.t=r->t;
    b.c.mach=r->mach; b.c.macl=r->macl;
    dream::sh4::GuestFn fn=nullptr;
    switch(target) {
#define TARGET(a) case 0x##a##u: fn=&fn_##a; break;
        TARGET(8c0bc7b8) TARGET(8c082664) TARGET(8c0829ac) TARGET(8c082330)
        TARGET(8c08249a) TARGET(8c082574) TARGET(8c0bd30e) TARGET(8c0b18c0)
        TARGET(8c082d78) TARGET(8c0b18a4) TARGET(8c08d490)
        TARGET(8c082616) TARGET(8c096792) TARGET(8c0844fc) TARGET(8c084a34) TARGET(8c0965a4)
        TARGET(8c0824b8) TARGET(8c08258c) TARGET(8c08d898) TARGET(8c076808)
        TARGET(8c0b1804) TARGET(8c078f80) TARGET(8c079230)
        TARGET(8c0a5bf0) TARGET(8c087caa) TARGET(8c0b1a16) TARGET(8c0b1a64)
        TARGET(8c0b1ab4) TARGET(8c0b1b94) TARGET(8c0cf610) TARGET(8c079130)
#undef TARGET
    }
    check(fn!=nullptr,"unlisted original callee");
    dream::sh4::call_guest_direct(b.c,b.m,target,fn);
    std::memcpy(r->r,b.c.r,sizeof r->r); r->t=b.c.t; r->pr=b.c.pr; r->pc=b.c.pr;
    r->mach=b.c.mach; r->macl=b.c.macl; r->cycles=0;
    return r->r[0];
}
static void lifted(Ctx& c,DcMemory& m,bool helper,bool update,bool caller) {
    if(caller) {
        ++caller_adapter_entries;
        kofxi::call_a029_register_body<uni_a029_context_regs,context_original_dispatch>(c,m);
        return;
    }
    const auto entry_pr=c.pr;
    Bridge b{c,m}; UniSec4Regs r{}; std::memcpy(r.r,c.r,sizeof r.r);
    r.t=c.t;r.pr=c.pr;r.mach=c.mach;r.macl=c.macl;r.pc=c.pc;
    r.cycles=0;
    UniSec4Calls calls{}; calls.context=&b; calls.poll=poll; calls.invoke_regs=invoke_cb;
    const UniExtraMemory mem{&b,rd,wr,nullptr,nullptr,nullptr};
    if(update) { ++c_0829ac_entries; uni_a029_0829ac_regs(&r,&calls,&mem); }
    else if(helper) uni_a029_082664_regs(&r,&calls,&mem);
    else uni_a029_082616_regs(&r,&calls,&mem);
    c.cycles+=r.cycles; std::memcpy(c.r,r.r,sizeof c.r);
    c.t=r.t;c.pr=r.pr;c.mach=r.mach;c.macl=r.macl;
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
static void context_original_dispatch(Ctx& c,dream::Memory& memory,std::uint32_t target) {
    dream::sh4::GuestFn fn=nullptr;
    if(compose_coordinators && target==0x8c076808u) {
        kofxi::call_a029_register_body<uni_a029_076808_regs,context_original_dispatch>(c,memory);return;
    }
    if(compose_coordinators && target==0x8c078f80u) {
        kofxi::call_a029_register_body<uni_a029_078f80_regs,context_original_dispatch>(c,memory);return;
    }
    switch(target) {
#define ORIGINAL(a) case 0x##a##u:fn=&fn_##a;break;
        ORIGINAL(8c0bc7b8) ORIGINAL(8c082330)
        ORIGINAL(8c08249a) ORIGINAL(8c082574) ORIGINAL(8c0bd30e) ORIGINAL(8c0b18c0)
        ORIGINAL(8c082d78) ORIGINAL(8c0b18a4) ORIGINAL(8c08d490)
        ORIGINAL(8c096792) ORIGINAL(8c0844fc) ORIGINAL(8c084a34) ORIGINAL(8c0965a4)
        ORIGINAL(8c0824b8) ORIGINAL(8c08258c) ORIGINAL(8c08d898) ORIGINAL(8c076808)
        ORIGINAL(8c0b1804) ORIGINAL(8c078f80) ORIGINAL(8c079230)
        ORIGINAL(8c0c6338) ORIGINAL(8c0a3806)
        ORIGINAL(8c0a5bf0) ORIGINAL(8c087caa) ORIGINAL(8c0b1a16) ORIGINAL(8c0b1a64)
        ORIGINAL(8c0b1ab4) ORIGINAL(8c0b1b94) ORIGINAL(8c0cf610) ORIGINAL(8c079130)
        ORIGINAL(8c0a2060)
#undef ORIGINAL
    }
    check(fn!=nullptr,"context adapter unlisted original callee");
    dream::sh4::call_guest_direct(c,memory,target,fn);
}
static void begin_context_adapter_audit() {
    context_adapter_audit=true;
    dream::sh4::guest_call_hook=[](auto& c,auto&,auto target) {
        if(target==0x8c082616u || target==0x8c082664u || target==0x8c0829acu ||
           target==0x8c0824b8u || target==0x8c0b1804u || target==0x8c079230u ||
           target==0x8c0844fcu || target==0x8c084142u || target==0x8c0840fau || target==0x8c08258cu) {
            if(calls_seen) calls_seen->push_back({target,c});
            if(compose_helper && target==0x8c0829acu) ++c_0829ac_entries;
        }
    };
}
static bool same_calls(const std::vector<Call>& a,const std::vector<Call>& b) {
    if(a.size()!=b.size()) return false;
    for(std::size_t i=0;i<a.size();++i) if(a[i].target!=b[i].target || std::memcmp(&a[i].context,&b[i].context,sizeof(Ctx))) return false;
    return true;
}
static void run_case(const std::vector<unsigned char>& seed,unsigned profile,bool helper,unsigned variant,unsigned route=0,bool update=false,unsigned edge=0) {
    DcMemory m; check(seed.size()==DcMemory::kRamSize,"fixture size mismatch");
    std::memcpy(m.ram(),seed.data(),seed.size());
    m.watch_lo=0x0c000000u; m.watch_hi=0x0d000000u;
    const std::uint32_t actor=0x8c197594u, state=actor+0x268u, row=0x8cd00000u;
    // Synthetic row workspace; no claim that this is naturally unused RAM.
    constexpr std::uint32_t row_index=0x40u, new_value=0x8cde0000u;
    m.write32(0x8c35b1f0u+row_index*152u,row);
    m.write8(0x8c35b058u+13u,static_cast<std::uint8_t>(row_index));
    // Bit 0x200000 selects a real bounded path of original 0829AC. This
    // constrains the directed domain, not its implementation or trace filters.
    m.write32(state+8u,0x200000u|(profile==0?0u:profile==1?0x49208u:profile==3?0x888u:8u));
    constexpr std::array<std::uint32_t,6> indices{0u,1u,0x7fffu,0x8000u,0xfffeu,0xffffu};
    const auto index=profile==2?0xffffu:indices.at(variant);
    m.write16(state+12u,static_cast<std::uint16_t>(index));
    m.write32(row,profile==2?0u:0xabcd0000u|index);
    m.write32(row+4u+index*4u,new_value); m.write32(state,0x8cdddd00u);
    m.write8(0x8c217924u,7u);
    if(route) {
        constexpr std::uint32_t offset=0x80000u;
        m.write32(state,offset); m.write32(state+4u,offset);
        m.write32(row+4u+index*4u,offset);
        // 082D78 forms row+state[0]. The offset is not a guest pointer.
        for(unsigned i=0;i<128;++i) m.write8(row+offset+i,0u);
        m.write8(row+offset,10u); // duration; remaining flags/data bytes zero
        m.write32(state+8u,profile==3?8u:0u);
        m.write16(state+14u,0u); m.write16(state+16u,0u);
        for(unsigned i=18;i<36;++i) m.write8(state+i,0u);
        m.write8(state+21u,100u); m.write16(state+32u,0xffffu);
        if(route==2) m.write16(state+32u,0u);
        if(route==3 || route==4) m.write8(state+21u,0u);
        if(route==5) {
            m.write32(state+8u,0x200u); // reject processing, still run final flags
            m.write16(state+14u,0xc000u); m.write8(state+21u,0u);
        }
        if(route==6) m.write8(state+27u,0x20u);
        if(route==7) m.write8(state+34u,0x20u);
        if(edge && route==1) {
            constexpr std::array<std::uint8_t,6> counter{0u,99u,0x7eu,0x7fu,0x80u,0xfeu};
            constexpr std::array<std::uint8_t,6> duration{100u,100u,0x7fu,0x80u,0x81u,0xffu};
            constexpr std::array<std::uint16_t,6> flags{0u,0x40u,0x4080u,0x8080u,0xc080u,0xc0c0u};
            m.write8(state+20u,counter.at((edge-1u)%6u));
            m.write8(state+21u,duration.at((edge-1u)%6u));
            m.write16(state+14u,flags.at((edge-1u)/6u));
            m.write32(actor+1172u,(variant&1u)?0x08000000u:0u);
        }
        if(edge && route==2) {
            // Original 0BD30E -> 0BCF20 still executes; only its data changes.
            constexpr std::uint32_t table=0x8cde1000u;
            m.write32(0x8c35b21cu+row_index*152u,table);
            m.write16(table+8u,edge==1?0xffffu:0x20u);
            m.write16(table+0x20u,0x80ffu);
            m.write16(table+0x22u,0x807fu);
            m.write16(table+0x24u,0xff80u);
        }
    }
    expected_context=0x8c190000u; expected_row=row;
    if(route==8) {
        // Directed call on the captured state: restore every synthetic edit.
        std::memcpy(m.ram(),seed.data(),seed.size());
        const auto descriptor=raw32(m,actor+0xdcu);
        expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        check(raw32(m,expected_context+16u)==actor,"captured actor/context mismatch");
        const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
            (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
        const auto row_index_capture=m.ram()[(0x8c35b058u+selector)&0xffffffu];
        expected_row=raw32(m,0x8c35b1f0u+row_index_capture*152u);
        check((raw32(m,state+8u)&8u)==0u,"capture no longer represents closed gate");
    }
    expose_0829ac=route!=0 || recover_0829ac;
    std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize), expected_ram;
    std::vector<Access> original_trace,lifted_trace; std::vector<Call> original_calls,lifted_calls;
    Ctx initial{}; initial.pc=update?0x8c0829acu:helper?0x8c082664u:0x8c082616u; initial.pr=0x8c00f000u;
    initial.r[4]=actor; initial.r[5]=0x8c190000u; initial.cycles=100; initial.next_event=~0ull;
    for(unsigned i=0;i<16;++i) initial.r[i]^=0xA5000000u+i*0x10101u;
    initial.r[4]=helper?state:actor; initial.r[5]=helper?row:expected_context;
    initial.r[15]=(variant>=3?0xac00e000u:0x8c00e000u)+(variant&1u)*2u;
    initial.cycles=(1ull<<33)+100;
    initial.mach=0x13579bdfu; initial.macl=0x2468ace0u;
    initial.gbr=0x8c001000u; initial.fpul=0xa5a55a5au;
    for(unsigned i=0;i<8;++i) initial.r_bank[i]=0xbabe0000u+i;
    for(unsigned i=0;i<16;++i) {
        const std::uint32_t fr=0x3f000001u+i*0x1234u,xf=0xbf000001u+i*0x4321u;
        std::memcpy(&initial.fr[i],&fr,4); std::memcpy(&initial.xf[i],&xf,4);
    }
    auto expected=initial;
    calls_seen=&original_calls; m.on_ram_read=[&](auto a,auto v,unsigned w){original_trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
    m.on_watch_write=[&](auto a,auto v,unsigned w){original_trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
    m.journaling=true; m.journal_saw_device=false;
    compose_helper=false;
    if(update) a029_082616_original::fn_8c0829ac(expected,m);
    else if(helper) a029_082616_original::fn_8c082664(expected,m);
    else a029_082616_original::fn_8c082616(expected,m);
    check(!m.journal_saw_device && m.faults().total()==0,"original touched non-RAM or faulted; not PASS");
    m.journaling=false;
    expected_ram.assign(m.ram(),m.ram()+DcMemory::kRamSize);
    m.undo_journal();
    check(!std::memcmp(m.ram(),before.data(),before.size()),"journal restore failed");
    lifted_trace.clear(); lifted_calls.clear(); calls_seen=&lifted_calls;
    m.on_ram_read=[&](auto a,auto v,unsigned w){lifted_trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
    m.on_watch_write=[&](auto a,auto v,unsigned w){lifted_trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
    m.journaling=true; m.journal_saw_device=false;
    compose_helper=true;
    auto actual=initial; lifted(actual,m,helper,update);
    check(!m.journal_saw_device && m.faults().total()==0,"C touched non-RAM or faulted; not PASS");
    m.journaling=false;
    if(std::memcmp(&actual,&expected,sizeof(Ctx))) {
        for(unsigned i=0;i<16;++i) if(actual.r[i]!=expected.r[i])
            std::fprintf(stderr,"r%u expected=%08x actual=%08x\n",i,expected.r[i],actual.r[i]);
        std::fprintf(stderr,"pc=%08x/%08x cycles=%llu/%llu\n",expected.pc,actual.pc,
            (unsigned long long)expected.cycles,(unsigned long long)actual.cycles);
        throw std::runtime_error("complete CPU context mismatch");
    }
    check(std::memcmp(m.ram(),expected_ram.data(),expected_ram.size())==0,"full 16MiB RAM mismatch");
    check(original_trace==lifted_trace,"ordered all-RAM access trace mismatch");
    check(same_calls(original_calls,lifted_calls),"original callee entry context mismatch");
    if(route) {
        std::vector<std::uint32_t> targets;
        for(const auto& call : original_calls) {
            targets.push_back(call.target);
            if(call.context.pc>=0x8c0829acu && call.context.pc<0x8c082d62u)
                sites_0829ac.insert(call.context.pc);
        }
        std::vector<std::uint32_t> wanted;
        if(route==4 && !update) wanted={0x8c0bc7b8u,0x8c082664u,0x8c082330u};
        if(!update) wanted.push_back(0x8c0829acu);
        wanted.insert(wanted.end(),{0x8c08249au,0x8c082574u});
        if(route==2) wanted.push_back(0x8c0bd30eu);
        if(route==4) wanted.push_back(0x8c0b18c0u);
        if(route==3 || route==4 || route==8) wanted.insert(wanted.end(),{0x8c0bc7b8u,0x8c082d78u,0x8c0b18a4u});
        if(route==6 || route==7) wanted.push_back(0x8c08d490u);
        check(targets==wanted,"expected 0829AC route calls not reached");
        if(route==3 || route==4) {
            check(std::any_of(original_trace.begin(),original_trace.end(),[](const Access& a) {
                return !a.write && a.width==1 && a.address==0x8cd80000u && a.value==10u;
            }),"relative stream header not read");
            check(raw32(m,state)==0x80014u && m.ram()[(state+21u)&0xffffffu]==10u,
                  "basic packet cursor/duration not consumed");
        } else if(route!=8) {
            check(std::none_of(original_trace.begin(),original_trace.end(),[](const Access& a) {
                return !a.write && a.address>=0x8cd80000u && a.address<0x8cd80080u;
            }),"non-parser route unexpectedly read synthetic stream");
        }
        if(route==6 || route==7) check(original_calls.back().context.r[5]==(route==6?1u:0u),"sprite on/off argument not covered");
        if(route==5) check((raw32(m,state+12u)>>16)==0xc080u && raw32(m,state+8u)==0xa80u,"final C000 flags not covered");
        if(edge && route==1) {
            constexpr std::array<std::uint8_t,6> counter{0u,99u,0x7eu,0x7fu,0x80u,0xfeu};
            constexpr std::array<std::uint8_t,6> duration{100u,100u,0x7fu,0x80u,0x81u,0xffu};
            constexpr std::array<std::uint16_t,6> flags{0u,0x40u,0x4080u,0x8080u,0xc080u,0xc0c0u};
            const auto f=flags.at((edge-1u)/6u);
            const auto d=duration.at((edge-1u)%6u);
            const auto n=std::uint8_t(counter.at((edge-1u)%6u)+((f&0x40u)?5u:1u));
            const auto sx=[](std::uint8_t v) { return std::uint32_t(std::int32_t(std::int8_t(v))); };
            const bool complete=(f&0xc000u)!=0u && sx(n)>=sx(d);
            const auto wanted_flags=complete?(f|0x80u):(f&~0x80u);
            check(m.ram()[(state+20u)&0xffffffu]==n && (raw32(m,state+12u)>>16)==wanted_flags,
                  "timer sign/wrap/final-word outcome mismatch");
            check(raw32(m,state+8u)==(((variant&1u)?0x200000u:0u)|
                  (complete && (f&0xc000u)==0xc000u?0x880u:0u)),"deferred/C000 flags outcome mismatch");
        }
        if(edge && route==2) {
            const auto record=edge==1?0x8c12a7c6u:0x8cde1020u;
            check(std::any_of(original_trace.begin(),original_trace.end(),[&](const Access& a) {
                return !a.write && a.width==2 && a.address==record;
            }),"metadata fallback/record branch not consumed");
        }
    }
    if(route && variant==0 && !edge) {
        std::printf("ROUTE_CALLS update=%u route=%u",update,route);
        for(const auto& call : original_calls) std::printf(" %08x@%08x",call.target,call.context.pc);
        std::printf(" state0=%08x duration=%u\n",raw32(m,state),m.ram()[(state+21u)&0xffffffu]);
    }
    if(helper) check(actual.r[0]==(profile==1 || profile==2?~0u:1u),"wrong helper outcome");
    if(!route && !update) check(original_calls.size()==(helper?(profile==1 || profile==2?0u:1u):profile==0?1u:profile==3?4u:3u),"expected callee path not reached");
    if(update && !route) check(original_calls.size()==2u,"bounded 0829AC callees not reached");
    // Comparator negative controls: never conceal scratch stack or caller state.
    auto bad=actual; bad.cycles^=1u;
    check(std::memcmp(&bad,&expected,sizeof(Ctx))!=0,"cycle guard failed"); ++guards;
    bad=actual; bad.r[8]^=1u;
    check(std::memcmp(&bad,&expected,sizeof(Ctx))!=0,"register guard failed"); ++guards;
    for(auto offset : {(initial.r[15]-8u)&0xffffffu,state&0xffffffu}) {
        m.ram()[offset]^=1u;
        check(std::memcmp(m.ram(),expected_ram.data(),expected_ram.size())!=0,"RAM guard failed");
        m.ram()[offset]^=1u; ++guards;
    }
    auto bad_trace=lifted_trace; bad_trace[0].value^=1u;
    check(bad_trace!=original_trace,"trace guard failed"); ++guards;
    if(!lifted_calls.empty()) {
        auto bad_calls=lifted_calls; bad_calls[0].context.r[15]^=4u;
        check(!same_calls(bad_calls,original_calls),"callee context guard failed"); ++guards;
    }
    m.undo_journal();
    check(!std::memcmp(m.ram(),before.data(),before.size()),"C journal restore failed");
    m.on_ram_read={}; m.on_watch_write={}; calls_seen=nullptr;
    m.journaling=true; m.journal_saw_device=false;
    auto instructions=initial;
    dream::devinterp::Options options; options.call_translated=false; options.max_instructions=4000000;
    check(dream::devinterp::run(instructions,m,initial.pr,options)==dream::devinterp::Stop::Returned,"whole instructions did not return");
    check(!m.journal_saw_device && m.faults().total()==0,"instructions touched non-RAM or faulted");
    m.journaling=false;
    const auto return_site=update?0x8c082d5eu:helper?(profile==1 || profile==2?0x8c0826ccu:0x8c0826c2u):0x8c08264eu;
    if(instructions.pc!=return_site) std::fprintf(stderr,"instruction pc=%08x expected site=%08x\n",instructions.pc,return_site);
    check(instructions.pc==return_site,"unexpected instruction RTS reporting site");
    instructions.pc=expected.pc; // Only known instruction-vs-emitted RTS reporting difference.
    check(!std::memcmp(&instructions,&expected,sizeof(Ctx)),"whole instructions CPU mismatch except explicit RTS PC");
    check(!std::memcmp(m.ram(),expected_ram.data(),expected_ram.size()),"whole instructions full RAM mismatch");
    std::printf("CASE update=%u route=%u edge=%u helper=%u profile=%u variant=%u result=%08x calls=%zu accesses=%zu cycles=%llu gate=%08x stateflags=%08x\n",
        update,route,edge,helper,profile,variant,actual.r[0],original_calls.size(),original_trace.size(),static_cast<unsigned long long>(actual.cycles),
        m.read32(actor+0x270u),m.read32(state+8u));
}
static void frame_contract_probe(const std::vector<unsigned char>& seed) {
    DcMemory m; std::memcpy(m.ram(),seed.data(),seed.size());
    constexpr std::uint32_t actor=0x8c197594u, caller_sp=0x8c00e000u;
    const auto descriptor=raw32(m,actor+0xdcu);
    expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
    check(raw32(m,expected_context+16u)==actor,"frame probe actor/context mismatch");
    const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
        (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
    expected_row=raw32(m,0x8c35b1f0u+m.ram()[(0x8c35b058u+selector)&0xffffffu]*152u);
    expose_0829ac=true; recover_0829ac=true; compose_helper=true; calls_seen=nullptr;
    Ctx initial{}; initial.pc=0x8c099226u; initial.pr=0x8c09922au;
    initial.r[4]=actor; initial.r[5]=expected_context;
    initial.r[15]=caller_sp-32u; initial.next_event=~0ull;
    initial.cycles=(1ull<<33)+100;
    m.journaling=true;
    compose_helper=false;
    auto reference=initial; a029_082616_original::fn_8c082616(reference,m);
    check(!m.journal_saw_device && m.faults().total()==0,"frame probe reference touched non-RAM");
    m.journaling=false;
    const std::vector<unsigned char> reference_ram(m.ram(),m.ram()+DcMemory::kRamSize);
    m.undo_journal();
    check(!std::memcmp(m.ram(),seed.data(),seed.size()),"frame probe reference restore mismatch");
    compose_helper=true; m.journaling=true;
    auto correct=initial; lifted(correct,m);
    check(!m.journal_saw_device && m.faults().total()==0,"frame probe correct run touched non-RAM");
    m.journaling=false;
    check(!std::memcmp(&correct,&reference,sizeof(Ctx)) &&
          !std::memcmp(m.ram(),reference_ram.data(),reference_ram.size()),"frame probe C/reference mismatch");
    const std::vector<unsigned char> correct_ram(m.ram(),m.ram()+DcMemory::kRamSize);
    m.undo_journal();
    check(!std::memcmp(m.ram(),seed.data(),seed.size()),"frame probe restore mismatch");
    auto shifted=initial; shifted.r[15]=caller_sp; // Omit A029's 32-byte frame deliberately.
    m.journaling=true; m.journal_saw_device=false; lifted(shifted,m);
    check(!m.journal_saw_device && m.faults().total()==0,"frame probe shifted run touched non-RAM");
    m.journaling=false;
    unsigned mismatches=0,outside_window=0;
    for(std::size_t i=0;i<correct_ram.size();++i) if(correct_ram[i]!=m.ram()[i]) {
        ++mismatches;
        if(i<0xd000u || i>=0xf000u) ++outside_window;
    }
    // Diagnostic classification only: no bytes were omitted from the comparison.
    check(mismatches>0u,"deliberately wrong frame did not trip full-RAM comparator");
    std::printf("FRAME_CONTRACT correct_sp=%08x shifted_sp=%08x correct_r0=%08x shifted_r0=%08x "
                "full_ram_mismatches=%u outside_d000_f000=%u excluded_ram_bytes=0 "
                "correct_frame_reference_match=1 shifted_frame_equivalence_claimed=0 captured_gate_active=0\n",
        initial.r[15],caller_sp,correct.r[0],shifted.r[0],mismatches,outside_window);
}
static void caller_context_probe(const std::vector<unsigned char>& seed,bool routes=false) {
    constexpr std::uint32_t actor=0x8c197594u;
    unsigned passed=0,caller_guards=0;
    compose_coordinators=true;
    for(unsigned profile=0;profile<(routes?10u:1u);++profile)
    for(unsigned variant=0;variant<6;++variant) {
        DcMemory m; std::memcpy(m.ram(),seed.data(),seed.size());
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        const auto descriptor=raw32(m,actor+0xdcu);
        expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
            (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
        expected_row=raw32(m,0x8c35b1f0u+m.ram()[(0x8c35b058u+selector)&0xffffffu]*152u);
        check(raw32(m,expected_context+16u)==actor,"caller actor/context mismatch");
        if(profile) {
            constexpr std::uint32_t state=actor+616u,row=0x8cd00000u,offset=0x80000u;
            m.write8(0x8c35b058u+selector,0x40u);
            m.write32(0x8c35b1f0u+0x40u*152u,row); expected_row=row;
            m.write32(row,0xabcd0000u);m.write32(row+4u,offset);
            for(unsigned i=0;i<128;++i) m.write8(row+offset+i,0);
            m.write8(row+offset,10);
            m.write32(state,offset);m.write32(state+4u,offset);
            m.write32(state+8u,profile==2?8u:profile==3?0x208u:profile==4?8u:profile==5?0x18000u:0u);
            m.write16(state+12u,profile==4?0xffffu:0u);
            m.write16(state+14u,0);m.write16(state+16u,0);
            for(unsigned i=18;i<36;++i) m.write8(state+i,0);
            m.write8(state+21u,profile==2?0:100);m.write16(state+32u,0xffffu);
            m.write8(0x8c217924u,0);m.write8(0x8c217958u,0);
            m.write8(actor+48u,0);m.write8(actor+49u,0);
            for(auto offset_motion:{24u,28u,32u,36u,40u,44u,72u,76u}) m.write32(actor+offset_motion,0);
            m.write32(actor+0xdcu,(profile>=5 && profile<=8)?0x800u:0x100u);
            m.write32(actor+1172u,profile==6?0x08000000u:0u);
            if(profile>=5 && profile<=8) {
                m.write16(0x8c2179a2u,0);m.write16(0x8c2179a4u,0);
                for(auto min:{0x8c2179aeu,0x8c2179b2u,0x8c27cab4u,0x8c27cab8u}) m.write16(min,0x8000u);
                for(auto max:{0x8c2179b0u,0x8c2179b4u,0x8c27cab6u,0x8c27cabau}) m.write16(max,0x7fffu);
            }
            if(profile==7 || profile==8) {
                m.write16(actor,0);m.write16(actor+2u,0);
                m.write16(actor+242u,profile==7?1u:0xffffu);
                m.write16(actor+1070u,0);
                // Real 0965A4 callees detect the synthetic bounds; never stub flags.
                m.write16(0x8c2179aeu,1);m.write16(0x8c2179b0u,0x7fff);
                m.write16(0x8c2179b2u,1);m.write16(0x8c2179b4u,0x7fff);
                m.write16(0x8c27cab4u,1);m.write16(0x8c27cab6u,0x7fff);
                m.write16(0x8c27cab8u,1);m.write16(0x8c27cabau,0x7fff);
            }
            if(profile==9) {
                constexpr std::array<std::uint16_t,6> edges{0u,1u,0x7fffu,0x8000u,0xfffeu,0xffffu};
                m.write16(actor,edges[variant]);m.write16(actor+2u,edges[5u-variant]);
                m.write16(actor+1076u,edges[5u-variant]);m.write16(actor+1078u,edges[variant]);
                m.write16(actor+1072u,0x7fffu);m.write16(actor+1074u,0x8000u);
            }
        }
        const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
        Ctx initial{};initial.pc=0x8c0991beu;initial.pr=0x8c00f000u;
        for(unsigned i=0;i<15;++i) initial.r[i]=0x13579bdfu^(i*0x11111111u+variant);
        initial.r[4]=0xdeadbeefu;initial.r[5]=actor;initial.r[6]=expected_context;
        initial.r[15]=(variant&1u)?0xac00e000u:0x8c00e000u;
        initial.r[15]+=variant&2u;initial.cycles=(1ull<<33)+variant*17u;initial.next_event=~0ull;
        initial.mach=0x87654321u;initial.macl=0x12345678u;
        initial.gbr=0x8c001000u;initial.fpul=0x1234abcdu;
        constexpr std::array<std::uint32_t,6> fpscr_modes{0u,1u,1u<<20,1u<<21,(1u<<20)|(1u<<21),1u<<18};
        initial.fpscr=fpscr_modes[variant]; // PR stays0; exercise control/bank preservation, not PR1 validity.
        for(unsigned i=0;i<8;++i) initial.r_bank[i]=0xbabe0000u+i;
        for(unsigned i=0;i<16;++i) {
            const std::uint32_t fr=0x3f000001u+i*0x1234u,xf=0xbf000001u+i*0x4321u;
            std::memcpy(&initial.fr[i],&fr,4);std::memcpy(&initial.xf[i],&xf,4);
        }
        std::vector<Access> reference_trace,candidate_trace;
        std::vector<Call> reference_calls,candidate_calls;
        expose_0829ac=true;recover_0829ac=true;compose_helper=false;
        m.on_ram_read=[&](auto a,auto v,unsigned w){reference_trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
        m.on_watch_write=[&](auto a,auto v,unsigned w){reference_trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
        calls_seen=&reference_calls;auto reference=initial;m.journaling=true;
        coordinator_emit_reference=true;
        a029_context_original::fn_8c0991be(reference,m);
        coordinator_emit_reference=false;m.journaling=false;
        check(!m.journal_saw_device && m.faults().total()==0,"caller reference non-RAM/fault");
        const std::vector<unsigned char> reference_ram(m.ram(),m.ram()+DcMemory::kRamSize);
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"caller reference restore");
        compose_helper=true;m.journal_saw_device=false;
        m.on_ram_read=[&](auto a,auto v,unsigned w){candidate_trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
        m.on_watch_write=[&](auto a,auto v,unsigned w){candidate_trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
        calls_seen=&candidate_calls;auto candidate=initial;m.journaling=true;
        lifted(candidate,m,false,false,true);m.journaling=false;
        check(!m.journal_saw_device && m.faults().total()==0,"caller candidate non-RAM/fault");
        check(!std::memcmp(&candidate,&reference,sizeof(Ctx)),"caller full Ctx/cycles mismatch");
        check(!std::memcmp(m.ram(),reference_ram.data(),reference_ram.size()),"caller full RAM mismatch");
        if(reference_trace!=candidate_trace) {
            const auto count=std::min(reference_trace.size(),candidate_trace.size());unsigned i=0;
            while(i<count&&reference_trace[i]==candidate_trace[i])++i;
            std::fprintf(stderr,"CALLER_TRACE_DIFF profile=%u variant=%u index=%u sizes=%zu/%zu",profile,variant,i,reference_trace.size(),candidate_trace.size());
            if(i<count)std::fprintf(stderr," ref=%u/%u/%08x/%08x cand=%u/%u/%08x/%08x",reference_trace[i].write,reference_trace[i].width,reference_trace[i].address,reference_trace[i].value,candidate_trace[i].write,candidate_trace[i].width,candidate_trace[i].address,candidate_trace[i].value);
            std::fputc('\n',stderr);
        }
        if(!same_calls(reference_calls,candidate_calls)) {
            const auto count=std::min(reference_calls.size(),candidate_calls.size());unsigned i=0;
            while(i<count&&(reference_calls[i].target==candidate_calls[i].target&&!std::memcmp(&reference_calls[i].context,&candidate_calls[i].context,sizeof(Ctx))))++i;
            std::fprintf(stderr,"CALLER_CALL_DIFF profile=%u variant=%u index=%u sizes=%zu/%zu",profile,variant,i,reference_calls.size(),candidate_calls.size());
            if(i<count)std::fprintf(stderr," target=%08x/%08x pc=%08x/%08x pr=%08x/%08x sp=%08x/%08x",reference_calls[i].target,candidate_calls[i].target,reference_calls[i].context.pc,candidate_calls[i].context.pc,reference_calls[i].context.pr,candidate_calls[i].context.pr,reference_calls[i].context.r[15],candidate_calls[i].context.r[15]);
            std::fputc('\n',stderr);
        }
        check(reference_trace==candidate_trace && same_calls(reference_calls,candidate_calls),"caller ordered accesses/callee contexts mismatch");
        check(std::count_if(candidate_calls.begin(),candidate_calls.end(),[](const Call& c){return c.target==0x8c082616u;})==1,"caller 082616 not composed");
        const auto entry=*std::find_if(candidate_calls.begin(),candidate_calls.end(),[](const Call& c){return c.target==0x8c082616u;});
        check(entry.context.r[15]==initial.r[15]-32u && entry.context.pr==0x8c09922au,"caller live frame contract");
        const auto has_call=[&](std::uint32_t target) {
            return std::any_of(candidate_calls.begin(),candidate_calls.end(),[&](const Call& c){return c.target==target;});
        };
        check(has_call(0x8c096792u)==(profile>=5 && profile<=8),"caller forwarder branch coverage");
        check(has_call(0x8c082664u)==(profile>=2 && profile<=4),"caller active helper coverage");
        if(profile) check(has_call(0x8c082d78u)==(profile==2),"caller active parser coverage");
        check(candidate.r[0]==(profile==8?32u:0u),"caller return route outcome");
        check(has_call(0x8c079230u)!=(profile==7 || profile==8),"caller early/final return coverage");
        if(profile==5 || profile==6) {
            // Actual writes before082616, not an assumed final-state bit surviving later callees.
            const auto first=std::find_if(candidate_trace.begin(),candidate_trace.end(),[&](const Access& a){
                return a.write && a.address==actor+624u && a.width==4u;
            });
            check(first!=candidate_trace.end() && (first->value&0x18000u)==(profile==6?0x18000u:0u),
                  "caller forwarder first flag write outcome");
        }
        auto bad=candidate;bad.cycles^=1u;
        check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"caller cycle guard");++caller_guards;
        bad=candidate;bad.r[8]^=1u;
        check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"caller register guard");++caller_guards;
        for(auto offset:{(initial.r[15]-8u)&0xffffffu,actor&0xffffffu}) {
            m.ram()[offset]^=1u;
            check(std::memcmp(m.ram(),reference_ram.data(),reference_ram.size())!=0,"caller RAM guard");
            m.ram()[offset]^=1u;++caller_guards;
        }
        auto bad_trace=candidate_trace;bad_trace[0].value^=1u;
        check(bad_trace!=reference_trace,"caller trace guard");++caller_guards;
        auto bad_calls=candidate_calls;bad_calls[0].context.r[15]^=4u;
        check(!same_calls(bad_calls,reference_calls),"caller callee context guard");++caller_guards;
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"caller C restore");
        m.on_ram_read={};m.on_watch_write={};calls_seen=nullptr;
        auto instructions=initial;dream::devinterp::Options options;
        options.call_translated=false;options.max_instructions=4000000;
        m.journaling=true;m.journal_saw_device=false;
        check(dream::devinterp::run(instructions,m,initial.pr,options)==dream::devinterp::Stop::Returned,"caller whole instructions return");
        m.journaling=false;
        check(!m.journal_saw_device && m.faults().total()==0,"caller instructions non-RAM/fault");
        check(instructions.pc==(profile==7?0x8c099318u:profile==8?0x8c099324u:0x8c099370u),"caller expected RTS reporting site");
        instructions.pc=reference.pc; // Checked reporting-only difference, not an excluded register.
        check(!std::memcmp(&instructions,&reference,sizeof(Ctx)) &&
              !std::memcmp(m.ram(),reference_ram.data(),reference_ram.size()),"caller instructions CPU/RAM mismatch");
        std::printf("CALLER_CONTEXT profile=%u variant=%u result=%08x calls=%zu accesses=%zu cycles=%llu\n",profile,variant,candidate.r[0],candidate_calls.size(),candidate_trace.size(),static_cast<unsigned long long>(candidate.cycles));
        ++passed;
    }
    calls_seen=nullptr;
    compose_coordinators=false;
    check(c_0829ac_entries==passed,"caller did not execute C0829AC for every candidate");
    std::printf("PASS caller_context=%u guards=%u profiles=%u c_0829ac_entries=%u full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 composed_082616=1 natural_acceptance=0 runtime_registered=0\n",passed,caller_guards,routes?10u:1u,c_0829ac_entries);
}
struct CallerIrqPoll {
    std::uint32_t pc,sp,sr;std::uint64_t cycles;
    bool operator==(const CallerIrqPoll&) const=default;
};
struct CallerIrqAudit final:dream::sh4::Hooks {
    dream::System& system;std::vector<CallerIrqPoll> polls;unsigned rtes=0;
    explicit CallerIrqAudit(dream::System& s):system(s) {}
    void on_poll(Ctx& c,dream::Memory& m) override {
        polls.push_back({c.pc,c.r[15],dream::sh4::read_sr(c),c.cycles});system.on_poll(c,m);
    }
    void on_rte(Ctx& c,dream::Memory& m) override {
        ++rtes;system.intc.set_pending(dream::sh4::Irq::Tmu0,false);system.on_rte(c,m);
    }
    void on_trapa(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("caller IRQ trap");}
    void on_untranslated(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("caller IRQ untranslated");}
    bool in_exception_frame() const noexcept override {return system.in_exception_frame();}
};
static void prepare_caller_irq_active(DcMemory& m) {
    constexpr std::uint32_t actor=0x8c197594u,state=actor+616u,row=0x8cd00000u,offset=0x80000u;
    const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
        (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
    m.write8(0x8c35b058u+selector,0x40u);m.write32(0x8c35b1f0u+0x40u*152u,row);
    expected_row=row;
    m.write32(row,0xabcd0000u);m.write32(row+4u,offset);
    for(unsigned i=0;i<128;++i) m.write8(row+offset+i,0);
    m.write8(row+offset,10);
    m.write32(state,offset);m.write32(state+4u,offset);m.write32(state+8u,8u);
    m.write16(state+12u,0);m.write16(state+14u,0);m.write16(state+16u,0);
    for(unsigned i=18;i<36;++i) m.write8(state+i,0);
    m.write16(state+32u,0xffffu);
    m.write8(0x8c217924u,0);m.write8(0x8c217958u,0);
    m.write8(actor+48u,0);m.write8(actor+49u,0);
    for(auto off:{24u,28u,32u,36u,40u,44u,72u,76u}) m.write32(actor+off,0);
}
static void caller_irq_probe(const std::vector<unsigned char>& seed,bool active=false,bool nonlocal=false) {
    struct Result {Ctx c;std::vector<unsigned char> ram;std::vector<CallerIrqPoll> polls;
        std::vector<Call> calls;std::uint64_t irqs;unsigned rtes;bool pending;std::uint32_t intevt,nonlocal_pc;};
    std::array<std::uint64_t,6> deadlines{~0ull,0u,33u,0u,0u,0u};
    if(active) {
        DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());
        constexpr std::uint32_t actor=0x8c197594u;
        const auto descriptor=raw32(m,actor+0xdcu);
        expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        prepare_caller_irq_active(m);
        Ctx pilot{};pilot.pc=0x8c0991beu;pilot.pr=0x8c00f000u;pilot.r[15]=0x8c00e000u;
        pilot.r[4]=0xdeadbeefu;pilot.r[5]=actor;pilot.r[6]=expected_context;
        pilot.cycles=32;pilot.next_event=~0ull;
        std::vector<Call> seen;calls_seen=&seen;compose_helper=false;expose_0829ac=true;recover_0829ac=true;
        a029_context_original::fn_8c0991be(pilot,m);calls_seen=nullptr;
        constexpr std::array<std::uint32_t,3> stages{0x8c082664u,0x8c0829acu,0x8c082d78u};
        for(unsigned i=0;i<stages.size();++i) {
            const auto entry=std::find_if(seen.begin(),seen.end(),[&](const Call& c){return c.target==stages[i];});
            check(entry!=seen.end(),"active IRQ pilot missed stage");deadlines[i+3u]=entry->context.cycles;
            std::printf("CALLER_IRQ_DEADLINE target=%08x cycle=%llu\n",stages[i],static_cast<unsigned long long>(deadlines[i+3u]));
        }
    }
    unsigned cases=0,delivered=0,nonlocal_exits=0;
    compose_coordinators=true;
    for(unsigned priority:{0u,7u,15u}) for(unsigned mask:{0u,7u,15u})
    for(bool blocked:{false,true}) for(bool pending:{false,true})
    for(unsigned due=0;due<(active?(nonlocal?5u:6u):3u);++due) {
        auto run=[&](bool adapted) {
            dream::System system;system.interpret_all=true;auto& m=system.memory;
            std::memcpy(m.ram(),seed.data(),seed.size());
            constexpr std::uint32_t actor=0x8c197594u;
            const auto descriptor=raw32(m,actor+0xdcu);
            expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
            const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
                (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
            expected_row=raw32(m,0x8c35b1f0u+m.ram()[(0x8c35b058u+selector)&0xffffffu]*152u);
            if(active) prepare_caller_irq_active(m);
            // Synthetic real handler changes shared r8, then returns through RTE.
            m.write16(0x8c800600u,0xe842u);m.write16(0x8c800602u,0x002bu);m.write16(0x8c800604u,0x0009u);
            if(nonlocal) {
                // mov#42,r8; mov.l@(PC),r0; lds r0,PR; RTE; NOP; literal.
                m.write16(0x8c800602u,0xd002u);m.write16(0x8c800604u,0x402au);
                m.write16(0x8c800606u,0x002bu);m.write16(0x8c800608u,0x0009u);
                m.write32(0x8c80060cu,0x8c00f100u);
            }
            system.intc.ipra=static_cast<std::uint16_t>(priority<<12);
            system.intc.set_pending(dream::sh4::Irq::Tmu0,pending);
            auto& c=system.ctx;c={};c.pc=0x8c0991beu;c.pr=0x8c00f000u;c.r[15]=0x8c00e000u;
            c.r[4]=0xdeadbeefu;c.r[5]=actor;c.r[6]=expected_context;c.r[8]=0xabcdef01u;
            c.vbr=0x8c800000u;c.sr=(mask<<4)|(blocked?dream::sh4::SR_BL:0u);
            c.cycles=32;c.next_event=deadlines[due];
            CallerIrqAudit audit(system);std::vector<Call> seen;calls_seen=&seen;
            expose_0829ac=true;recover_0829ac=true;compose_helper=adapted;
            dream::sh4::set_hooks(&audit);
            std::uint32_t nonlocal_pc=0;
            try {
                if(adapted) {coordinator_emit_reference=false;lifted(c,m,false,false,true);}
                else {coordinator_emit_reference=true;a029_context_original::fn_8c0991be(c,m);coordinator_emit_reference=false;}
            } catch(const dream::sh4::NonLocalReturn& jump) {nonlocal_pc=jump.pc;
            } catch(...) {dream::sh4::set_hooks(nullptr);calls_seen=nullptr;throw;}
            dream::sh4::set_hooks(nullptr);calls_seen=nullptr;
            check(m.faults().total()==0,"caller IRQ memory fault");
            return Result{c,{m.ram(),m.ram()+DcMemory::kRamSize},audit.polls,seen,
                system.interrupts_delivered,audit.rtes,system.intc.pending(dream::sh4::Irq::Tmu0),m.intevt,nonlocal_pc};
        };
        const auto original=run(false),candidate=run(true);
        const bool should_deliver=due!=0 && pending && !blocked && priority>mask;
        if(due) {
        constexpr std::array<std::uint32_t,6> first_poll_pc{0u,0x8c0991beu,0x8c082616u,0x8c082664u,0x8c0829acu,0x8c082d78u};
            check(!original.polls.empty() && original.polls.front().pc==first_poll_pc[due],"caller IRQ deadline reached wrong first poll");
        }
        check(original.irqs==static_cast<unsigned>(should_deliver) && original.rtes==original.irqs,"caller IRQ reference coverage");
        check(original.nonlocal_pc==(should_deliver && nonlocal?0x8c00f100u:0u),"caller nonlocal reference coverage");
        check(original.c.r[8]==(should_deliver && (due==1 || nonlocal)?0x42u:0xabcdef01u),"caller IRQ handler/shared r8 effect");
        if(std::memcmp(&original.c,&candidate.c,sizeof(Ctx)) || original.ram!=candidate.ram || original.polls!=candidate.polls ||
           !same_calls(original.calls,candidate.calls) || original.irqs!=candidate.irqs || original.rtes!=candidate.rtes ||
           original.pending!=candidate.pending || original.intevt!=candidate.intevt || original.nonlocal_pc!=candidate.nonlocal_pc) {
            const auto count=std::min(original.calls.size(),candidate.calls.size());unsigned i=0;
            while(i<count&&(original.calls[i].target==candidate.calls[i].target&&!std::memcmp(&original.calls[i].context,&candidate.calls[i].context,sizeof(Ctx))))++i;
            std::fprintf(stderr,"CALLER_IRQ_DIFF active=%u nonlocal=%u due=%u pri=%u mask=%u blocked=%u pending=%u ctx=%u ram=%u polls=%zu/%zu calls=%zu/%zu irqs=%llu/%llu rtes=%u/%u pending_end=%u/%u intevt=%08x/%08x diff_call=%u",
                active,nonlocal,due,priority,mask,blocked,pending,std::memcmp(&original.c,&candidate.c,sizeof(Ctx))!=0,original.ram!=candidate.ram,
                original.polls.size(),candidate.polls.size(),original.calls.size(),candidate.calls.size(),
                static_cast<unsigned long long>(original.irqs),static_cast<unsigned long long>(candidate.irqs),original.rtes,candidate.rtes,
                original.pending,candidate.pending,original.intevt,candidate.intevt,i);
            if(i<count)std::fprintf(stderr," targets=%08x/%08x pcs=%08x/%08x",original.calls[i].target,candidate.calls[i].target,original.calls[i].context.pc,candidate.calls[i].context.pc);
            std::fputc('\n',stderr);
        }
        if(std::memcmp(&original.c,&candidate.c,sizeof(Ctx)))
            std::fprintf(stderr,"CALLER_IRQ_CTX due=%u priority=%u mask=%u BL=%u pending=%u r8=%08x/%08x pc=%08x/%08x nonlocal=%08x/%08x\n",due,priority,mask,blocked,pending,original.c.r[8],candidate.c.r[8],original.c.pc,candidate.c.pc,original.nonlocal_pc,candidate.nonlocal_pc);
        check(!std::memcmp(&original.c,&candidate.c,sizeof(Ctx)) && original.ram==candidate.ram &&
              original.polls==candidate.polls && same_calls(original.calls,candidate.calls) &&
              original.irqs==candidate.irqs && original.rtes==candidate.rtes &&
              original.pending==candidate.pending && original.intevt==candidate.intevt &&
              original.nonlocal_pc==candidate.nonlocal_pc,"caller IRQ differential mismatch");
        delivered+=static_cast<unsigned>(original.irqs);nonlocal_exits+=original.nonlocal_pc!=0;++cases;
    }
    std::printf("PASS caller_irq=%u real_deliveries=%u active=%u nonlocal_exits=%u synthetic_handler_changes_r8=1 full_ctx_cycles_ram=1 polls_callee_contexts=1 natural_acceptance=0 runtime_registered=0\n",cases,delivered,active,nonlocal_exits);
    compose_coordinators=false;
}
static void caller_resume_probe(const std::vector<unsigned char>& seed) {
    auto adapted=+[](Ctx& c,dream::Memory& m){lifted(c,static_cast<DcMemory&>(m),false,false,true);};
    static const dream::sh4::FunctionEntry entries[]{
        {0x8c0991beu,+[](Ctx& c,dream::Memory& m){a029_context_original::fn_8c0991be(c,m);},
         nullptr,0u,0x8c099374u,
         +[](Ctx& c,dream::Memory& m,std::uint32_t pc){a029_context_original::fn_8c0991be__resume(c,m,pc);}}
    };
    dream::sh4::register_functions(entries,1);
    dream::sh4::set_function_overrides({{0x8c0991beu,adapted}});
    DcMemory m;
    unsigned cases=0;
    for(auto pc:{0x8c09922au,0x8c09927au,0x8c099338u,0x8c099368u}) {
        std::memcpy(m.ram(),seed.data(),seed.size());
        constexpr std::uint32_t actor=0x8c197594u;
        const auto descriptor=raw32(m,actor+0xdcu);
        expected_context=raw32(m,0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        const auto selector=std::uint32_t(m.ram()[(actor+234u)&0xffffffu])|
            (std::uint32_t(m.ram()[(actor+235u)&0xffffffu])<<8);
        expected_row=raw32(m,0x8c35b1f0u+m.ram()[(0x8c35b058u+selector)&0xffffffu]*152u);
        Ctx captured{};captured.pc=0x8c0991beu;captured.pr=0x8c00f000u;captured.r[15]=0x8c00e000u;
        captured.r[4]=0xdeadbeefu;captured.r[5]=actor;captured.r[6]=expected_context;
        captured.r[8]=0xabcdef01u;captured.cycles=100;captured.next_event=~0ull;
        if(cases==0) {
            auto control=captured;compose_helper=true;expose_0829ac=true;recover_0829ac=true;
            const auto before=caller_adapter_entries;
            dream::sh4::call_guest_direct(control,m,0x8c0991beu,entries[0].fn);
            check(caller_adapter_entries==before+1u && control.r[15]==captured.r[15],"caller entry override dispatch");
            std::memcpy(m.ram(),seed.data(),seed.size());
        }
        compose_helper=false;expose_0829ac=true;recover_0829ac=true;calls_seen=nullptr;
        bool reached=false;capture_return_pc=pc;
        try {a029_context_original::fn_8c0991be(captured,m);}
        catch(const CallerContinuationCaptured&) {reached=true;}
        catch(...) {capture_return_pc=0;dream::sh4::set_function_overrides({});throw;}
        capture_return_pc=0;check(reached,"caller resume continuation not reached");
        const std::vector<unsigned char> continuation_ram(m.ram(),m.ram()+DcMemory::kRamSize);
        auto reference=captured;reference.pc=pc;
        a029_context_original::fn_8c0991be__resume(reference,m,pc);
        const std::vector<unsigned char> reference_ram(m.ram(),m.ram()+DcMemory::kRamSize);
        std::memcpy(m.ram(),continuation_ram.data(),continuation_ram.size());
        auto candidate=captured;candidate.pc=pc;
        const auto before=caller_adapter_entries;
        dream::sh4::resume_at(candidate,m,pc);
        check(caller_adapter_entries==before,"internal resume reentered caller C prologue");
        check(!std::memcmp(&reference,&candidate,sizeof(Ctx)) &&
              !std::memcmp(m.ram(),reference_ram.data(),reference_ram.size()),"caller retained resume CPU/RAM mismatch");
        check(candidate.r[15]==0x8c00e000u && candidate.r[8]==0xabcdef01u && m.faults().total()==0,
              "caller resume restoration/fault");
        ++cases;
    }
    dream::sh4::set_function_overrides({});
    std::printf("PASS caller_internal_resume=%u entry_override_dispatch=1 retained_original_resume=1 C_prologue_reentries=0 full_ctx_cycles_ram=1 natural_acceptance=0\n",cases);
}
static void event_queue_probe(const std::vector<unsigned char>& seed) {
    unsigned cases=0,negative=0,total_calls=0,interventions=0;
    for(unsigned mode=0;mode<4;++mode) for(unsigned alias=0;alias<2;++alias)
    for(unsigned alignment:{0u,2u}) for(unsigned index=0;index<(mode<2?256u:6u);++index) {
        constexpr std::array<unsigned,6> edges{0,1,2,127,128,255};
        const auto count=mode<2?index:edges[index];const auto prefix=alias?0xac000000u:0x8c000000u;
        DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());
        for(unsigned i=0;i<255;++i) {
            m.write32(0x8c21795cu+i*8u,prefix+0xdd0000u+i*32u);
            m.write32(0x8c217960u+i*8u,0xabcd0f00u|i);
            m.write32(prefix+0xdd0010u+i*32u,prefix+0x197594u+i*4u);
        }
        m.write8(0x8c217958u,static_cast<std::uint8_t>(count));
        m.write16(0x8c27cb64u,mode==1?0:2);m.write8(0x8c3599abu,mode==1?0:1);
        m.write32(0x8c3599b8u,0x12345678u);m.write8(0x8c12b327u,0x12u);
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
        Ctx initial{};initial.pc=0x8c08258cu;initial.pr=0x8c00f000u;
        for(unsigned i=0;i<15;++i) initial.r[i]=0x12345678u+i*0x10101u;
        initial.r[4]=0xdeadbeefu;initial.r[15]=prefix+0xe000u+alignment;
        initial.cycles=(1ull<<33)+100u;initial.next_event=~0ull;initial.mach=0x12345678u;initial.macl=0x87654321u;
        initial.fpul=0x89abcdefu;initial.fpscr=(alias?(1u<<20)|(1u<<21):0u)|alignment/2;
        for(unsigned i=0;i<16;++i) {initial.fr[i]=dream::sh4::u2f(0x7fc00001u+i);initial.xf[i]=dream::sh4::u2f(0x80000001u+i);}
        std::vector<Access> ref_trace,c_trace;std::vector<Call> ref_calls,c_calls;
        auto arm=[&](std::vector<Access>& trace,std::vector<Call>& calls) {
            m.on_ram_read=[&trace](auto a,auto v,unsigned w){trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
            m.on_watch_write=[&trace](auto a,auto v,unsigned w){trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
            calls_seen=&calls;m.journaling=true;m.journal_saw_device=false;
            event_count_change=mode<2?-1:mode==2?0:3;event_calls=0;
        };
        arm(ref_trace,ref_calls);auto reference=initial;a029_082616_original::fn_8c08258c(reference,m);
        m.journaling=false;check(!m.journal_saw_device && !m.faults().total(),"event queue reference device/fault");
        const std::vector<unsigned char> expected(m.ram(),m.ram()+DcMemory::kRamSize);
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"event reference restore");
        arm(c_trace,c_calls);auto candidate=initial;
        kofxi::call_a029_register_body<uni_a029_08258c_regs,context_original_dispatch>(candidate,m);
        m.journaling=false;check(!m.journal_saw_device && !m.faults().total(),"event candidate device/fault");
        check(!std::memcmp(&candidate,&reference,sizeof(Ctx)),"event full Ctx/cycles");
        check(!std::memcmp(m.ram(),expected.data(),expected.size()),"event full RAM");
        check(ref_trace==c_trace && same_calls(ref_calls,c_calls),"event accesses/callee contexts");
        const auto wanted=count==0?0u:mode==2?1u:mode==3?3u:count;
        check(c_calls.size()==wanted,"event expected dispatcher calls");
        check(std::count_if(c_trace.begin(),c_trace.end(),[](const Access& a){
            return !a.write && a.address==0x8c217958u && a.width==1u;})==wanted+1u,"event counter rereads");
        for(unsigned i=0;i<c_calls.size();++i) check(c_calls[i].target==0x8c0a2060u &&
            c_calls[i].context.r[4]==(0xabcd0f00u|i) && c_calls[i].context.r[5]==prefix+0x197594u+i*4u &&
            c_calls[i].context.r[15]==initial.r[15]-16u && c_calls[i].context.pr==0x8c0825bau,"event dispatcher order/ABI");
        m.on_ram_read={};m.on_watch_write={};calls_seen=nullptr;
        check(candidate.r[0]==0 && m.read8(0x8c217958u)==0,"event counter cleanup");
        auto bad=candidate;bad.cycles^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx)),"event cycle guard");++negative;
        bad=candidate;bad.fpul^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx)),"event FPUL guard");++negative;
        for(auto at:{(initial.r[15]-8u)&0xffffffu,0x217958u}) {
            m.ram()[at]^=1;check(std::memcmp(m.ram(),expected.data(),expected.size()),"event RAM guard");m.ram()[at]^=1;++negative;
        }
        auto bad_trace=c_trace;bad_trace[0].value^=1;check(bad_trace!=ref_trace,"event access guard");++negative;
        if(!c_calls.empty()) {auto bad_calls=c_calls;bad_calls[0].context.r[15]^=4;
            check(!same_calls(bad_calls,ref_calls),"event callee SP guard");++negative;}
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"event C restore");
        auto instructions=initial;m.journaling=true;m.journal_saw_device=false;
        dream::devinterp::Options options;options.call_translated=false;options.max_instructions=mode<2?4000000u:1u;
        bool returned=false,entered=false,changed=false;
        for(unsigned step=0;step<(mode<2?1u:200000u);++step) {
            if(instructions.pc==0x8c0a2060u) entered=true;
            if(entered && !changed && mode>=2 && instructions.pc==0x8c0825bau) {
                m.write8(0x8c217958u,mode==2?0u:3u);changed=true;
            }
            const auto stop=dream::devinterp::run(instructions,m,initial.pr,options);
            if(stop==dream::devinterp::Stop::Returned) {returned=true;break;}
            check(mode>=2 && stop==dream::devinterp::Stop::StepLimit,"event instruction stop");
        }
        m.journaling=false;check(returned && !m.journal_saw_device && !m.faults().total(),"event instruction return/device/fault");
        check(instructions.pc==0x8c0825d8u,"event checked instruction RTS reporting PC");instructions.pc=reference.pc;
        check(!std::memcmp(&instructions,&reference,sizeof(Ctx)) && !std::memcmp(m.ram(),expected.data(),expected.size()),"event instructions CPU/RAM");
        ++cases;total_calls+=wanted;interventions+=changed;
    }
    event_count_change=-1;
    std::printf("PASS event_queue_registers=%u guards=%u original_dispatcher_calls=%u count_interventions=%u byte_counts=0..255 P1_P2_alignment=1 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 whole_instructions=1 dispatcher_recovered=0\n",cases,negative,total_calls,interventions);
}
static void prepare_queue_drain(DcMemory& m,std::uint32_t prefix,unsigned count) {
    const auto context=prefix+0x910000u,actor=prefix+0x920000u;
    m.write32(context+16u,actor);m.write8(actor+0x5a8u,0);m.write8(actor+0x59cu,0xa0u);
    for(unsigned i=0;i<256;++i) {
        const auto row=0x8c217928u+i*12u;m.write32(row,context);m.write32(row+4u,0x1000u);
        m.write16(row+8u,(i&1u)?0x8000u:0x7fffu);m.write16(row+10u,(i&1u)?0xffffu:0u);
    }
    m.write8(0x8c217924u,static_cast<std::uint8_t>(count));
}
/* 0x8C0CF610 differential: the verified transcription (`uni_8c0cf610`, reached
 * through hal_mem_*) against the emitted body of the same unit, on the same RAM
 * and entry context. The composed cell's own ordered accesses are what the
 * coordinator probe cannot see (they bypass DcMemory), so this arm compares
 * them, plus registers, cycles and the 16 MiB result. */
static void cell_body_probe(const std::vector<unsigned char>& seed) {
    constexpr std::uint32_t actor=0x8c197594u;
    constexpr std::array<std::uint32_t,6> values{0u,24u,25u,0x7fffu,0xffffu,0xabcd0001u};
    constexpr std::array<std::uint32_t,4> indices{0u,2u,4u,8u};
    constexpr std::array<std::uint32_t,2> bases{actor+652u,actor+652u+14u};
    constexpr std::array<std::uint32_t,2> stacks{0x8c00dfe0u,0x8c00dfe2u};
    unsigned cases=0,negatives=0;
    for(const auto value:values) for(const auto index:indices) for(const auto base:bases) for(const auto stack:stacks) {
        DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
        Ctx initial{};initial.pc=0x8c0cf610u;initial.pr=0x8c00f000u;
        for(unsigned r=0;r<16;++r)initial.r[r]=0x11110000u+r*0x101u;
        initial.r[4]=base;initial.r[5]=index;initial.r[6]=value;initial.r[15]=stack;
        initial.t=true;initial.cycles=1234;initial.next_event=~0ull;
        initial.mach=0x12345678u;initial.macl=0x87654321u;
        std::vector<Access> ref_trace,c_trace;
        hal_accesses=nullptr;hal_writes=nullptr;
        m.on_ram_read=[&](auto a,auto v,unsigned w){ref_trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
        m.on_watch_write=[&](auto a,auto v,unsigned w){ref_trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
        m.journaling=true;
        Ctx reference=initial;
        cell_original::fn_8c0cf610(reference,m);
        m.journaling=false;check(!m.journal_saw_device&&m.faults().total()==0,"cell emitted device/fault");
        const std::vector<unsigned char> expected(m.ram(),m.ram()+DcMemory::kRamSize);
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"cell emitted restore");
        m.on_ram_read={};m.on_watch_write={};
        Ctx candidate=initial;
        UniSec4Regs regs{};std::memcpy(regs.r,candidate.r,sizeof(regs.r));
        regs.t=candidate.t;regs.pr=candidate.pr;regs.mach=candidate.mach;regs.macl=candidate.macl;
        hal_accesses=&c_trace;hal_mem_set_ram(m.ram());
        const auto result=uni_8c0cf610(&regs,nullptr);
        hal_accesses=nullptr;
        std::memcpy(candidate.r,regs.r,sizeof(regs.r));
        candidate.t=regs.t;candidate.pr=regs.pr;candidate.mach=regs.mach;candidate.macl=regs.macl;
        candidate.cycles+=regs.cycles;candidate.r[0]=result;
        check(!std::memcmp(&candidate,&reference,sizeof(Ctx)),"cell full Ctx/cycles");
        check(!std::memcmp(m.ram(),expected.data(),expected.size()),"cell full RAM");
        /* The emitted body loads its own stack slots through read*_fast, which the
         * DcMemory read observer does not see, so the shared observable stream is
         * the write stream; the values those reads feed are pinned by the Ctx and
         * RAM comparison above (the stored halfword comes from the reloads). */
        auto writes_of=[](const std::vector<Access>& trace) {
            std::vector<Access> out;
            for(const auto& access:trace) if(access.write) out.push_back(access);
            return out;
        };
        const auto ref_writes=writes_of(ref_trace),cand_writes=writes_of(c_trace);
        if(ref_writes!=cand_writes) {
            const auto limit=std::min(ref_writes.size(),cand_writes.size());
            std::size_t at=0;while(at<limit&&ref_writes[at]==cand_writes[at])++at;
            std::fprintf(stderr,"CELL_WRITES at=%zu ref=%zu cand=%zu\n",at,ref_writes.size(),cand_writes.size());
        }
        check(ref_writes==cand_writes,"cell ordered writes");
        check(cand_writes.size()==4u&&c_trace.size()==7u,"cell access shape");
        auto bad=candidate;bad.cycles^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"cell cycle guard");++negatives;
        bad=candidate;bad.r[6]^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"cell GPR guard");++negatives;
        const auto store=(base+(index<<1))&0xffffffu;
        m.ram()[store]^=1;check(std::memcmp(m.ram(),expected.data(),expected.size())!=0,"cell RAM guard");
        m.ram()[store]^=1;++negatives;
        if(!c_trace.empty()){auto bad_trace=c_trace;bad_trace.back().value^=1;check(bad_trace!=ref_trace,"cell access guard");++negatives;}
        ++cases;
    }
    std::printf("PASS cell_0cf610=%u cycles_equal=1 full_ram=16777216 ordered_writes=1 writes=4 reads_via_state=1 negatives=%u entry_only=1 resume_table=0\n",
        cases,negatives);
}

static void coordinator_register_probe(const std::vector<unsigned char>& seed,bool selector_timer) {
    constexpr std::uint32_t actor=0x8c197594u,sp=0x8c00dfe0u;
    constexpr std::array<std::uint32_t,6> descs{0,0x100,0x200,0x300,0x8000,0x40000};
    constexpr std::array<std::uint32_t,4> states{0,0x20,0xdb600,0xdb620};
    constexpr std::array<std::uint16_t,5> resource_timers{0,1,0x7fff,0x8000,0xffff};
    constexpr std::array<std::uint16_t,18> selectors{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,0x7fff,0x8000,0xffff};
    constexpr std::array<std::uint16_t,6> timers{0,1,2,0x7fff,0x8000,0xffff};
    unsigned cases=0,guards_count=0,original_calls=0,cell_entries=0,cell_returns=0,negatives=0;
    const unsigned total=selector_timer?static_cast<unsigned>(selectors.size()*timers.size()*2u):
        static_cast<unsigned>(descs.size()*4u*states.size()*16u);
    for(unsigned n=0;n<total;++n) {
        DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());
        const unsigned alias=selector_timer?(n&1u):0u;
        const auto selector=selector_timer?selectors[(n/2u)/timers.size()]:std::uint16_t(0);
        const auto timer=selector_timer?timers[(n/2u)%timers.size()]:resource_timers[(n&15u)%resource_timers.size()];
        unsigned descriptor=0,state=0,camera=0,selection=0;
        if(selector_timer) {
            m.write16(actor+1272u,selector);m.write16(actor+1270u,timer);m.write16(actor+656u,0xdeadu);
        } else {
            descriptor=descs[n/(4u*4u*16u)];camera=(n/(4u*16u))&3u;state=states[(n/16u)&3u];selection=n&15u;
            std::memset(m.ram()+(actor&0xffffffu),0,1600);
            m.write32(actor+220u,descriptor);m.write32(actor+624u,state);
            m.write16(actor,100);m.write16(actor+10u,11);m.write16(actor+14u,12);m.write16(actor+18u,13);m.write16(actor+60u,14);
            m.write32(actor+1500u,0x8cde0000u);m.write16(0x8cde0020u,1);
            m.write8(0x8c12a91du,static_cast<std::uint8_t>(camera<<2));m.write16(0x8c27cad2u,7);
            m.write16(actor+922u,timer);m.write16(actor+924u,timer);
            m.write8(actor+926u,static_cast<std::uint8_t>((selection&3u)<<6));m.write8(actor+929u,static_cast<std::uint8_t>((selection>>2)<<2));
            m.write16(actor+932u,0xa5a5u);m.write32(0x8c27cbdcu,100);m.write32(0x8c27cbe0u,50);m.write8(0x8c27cba9u,0);
            constexpr std::array<std::int16_t,6> delta{-2,3,5,-1,2,4};
            for(unsigned i=0;i<delta.size();++i)m.write16(actor+1242u+i*2u,static_cast<std::uint16_t>(delta[i]));
        }
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
        Ctx initial{};initial.pc=selector_timer?0x8c078f80u:0x8c076808u;initial.pr=0x8c00f000u;
        for(unsigned i=0;i<15;++i)initial.r[i]=0x12345678u+i*0x10101u;
        initial.r[4]=actor;initial.r[15]=alias?0xac00dfe2u:sp;initial.r[8]=0xdeadbeefu;
        initial.cycles=(1ull<<33)+100u;initial.next_event=~0ull;initial.mach=0x12345678u;initial.macl=0x87654321u;
        std::vector<Access> ref_trace,c_trace;std::vector<Call> ref_calls,c_calls;
        auto arm=[&](std::vector<Access>& trace,std::vector<Call>& calls) {
            m.on_ram_read=[&trace](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
            m.on_watch_write=[&trace](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
            calls_seen=&calls;m.journaling=true;m.journal_saw_device=false;
        };
        hal_accesses=nullptr;hal_writes=nullptr;
        arm(ref_trace,ref_calls);auto reference=initial;
        if(selector_timer)a029_082616_original::fn_8c078f80(reference,m);else a029_082616_original::fn_8c076808(reference,m);
        m.journaling=false;check(!m.journal_saw_device&&m.faults().total()==0,"coordinator emitted device/fault");
        const std::vector<unsigned char> expected(m.ram(),m.ram()+DcMemory::kRamSize);
        const Call* ref_cell_call=nullptr;
        std::vector<Call> expected_calls;
        for(const auto& call:ref_calls) {
            if(call.target==0x8c0cf610u) ref_cell_call=&call; else expected_calls.push_back(call);
        }
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"coordinator emitted restore");
        const auto cell_before=kofxi::a029_cell_counters.entries;
        const auto cell_returns_before=kofxi::a029_cell_counters.returns;
        std::vector<Access> cell_writes;hal_writes=&cell_writes;
        arm(c_trace,c_calls);auto candidate=initial;
        if(selector_timer)kofxi::call_a029_register_body<uni_a029_078f80_regs,context_original_dispatch>(candidate,m);
        else kofxi::call_a029_register_body<uni_a029_076808_regs,context_original_dispatch>(candidate,m);
        hal_accesses=nullptr;hal_writes=nullptr;
        const auto cell_delta=static_cast<unsigned>(kofxi::a029_cell_counters.entries-cell_before);
        const auto cell_return_delta=static_cast<unsigned>(kofxi::a029_cell_counters.returns-cell_returns_before);
        const bool cell_ran=selector_timer&&selector<13u;
        m.journaling=false;check(!m.journal_saw_device&&m.faults().total()==0,"coordinator C device/fault");
        /* Ctx.pc after a call is the last reporting PC, not a register: the
         * interpreter leaves the callee's rts PC and a composed C call leaves the
         * call site. Compare the remaining context byte-exactly and pin the C
         * side's reporting PC to the last bridge site (or the entry PC when the
         * dispatcher made no original call). */
        auto normalized=candidate;normalized.pc=reference.pc;
        if(std::memcmp(&normalized,&reference,sizeof(Ctx)))
            std::fprintf(stderr,"COORDINATOR_CTX fn=%s case=%u sel=%u t=%04x entry=%08x pc=%08x/%08x cycles=%llu/%llu\n",selector_timer?"078f80":"076808",n,
                static_cast<unsigned>(selector),static_cast<unsigned>(timer),kofxi::a029_cell_counters.entry_pc,
                reference.pc,candidate.pc,static_cast<unsigned long long>(reference.cycles),static_cast<unsigned long long>(candidate.cycles));
        check(!std::memcmp(&normalized,&reference,sizeof(Ctx)),"coordinator full Ctx/cycles");
        if(selector_timer) {
            const std::uint32_t expected_pc=timer==0?reference.pc:(cell_ran?ref_cell_call->context.pc:0x8c078f80u);
            if(candidate.pc!=expected_pc)
                std::fprintf(stderr,"COORDINATOR_PC fn=078f80 case=%u sel=%u t=%04x cell=%u expected=%08x got=%08x ref_cell=%08x\n",
                    n,static_cast<unsigned>(selector),static_cast<unsigned>(timer),cell_ran?1u:0u,expected_pc,candidate.pc,
                    ref_cell_call?ref_cell_call->context.pc:0u);
            check(candidate.pc==expected_pc,"coordinator C reporting PC");
        }
        check(!std::memcmp(m.ram(),expected.data(),expected.size()),"coordinator full RAM");
        if(ref_trace!=c_trace) {
            const auto limit=std::min(ref_trace.size(),c_trace.size());
            std::size_t at=0;while(at<limit&&ref_trace[at]==c_trace[at])++at;
            std::fprintf(stderr,"COORDINATOR_TRACE fn=%s case=%u at=%zu ref=%zu cand=%zu\n",
                selector_timer?"078f80":"076808",n,at,ref_trace.size(),c_trace.size());
            for(std::size_t k=at;k<std::min(limit,at+4);++k)
                std::fprintf(stderr,"  [%zu] ref=%c%u %08x=%08x cand=%c%u %08x=%08x\n",k,
                    ref_trace[k].write?'W':'R',ref_trace[k].width,ref_trace[k].address,ref_trace[k].value,
                    c_trace[k].write?'W':'R',c_trace[k].width,c_trace[k].address,c_trace[k].value);
        }
        check(ref_trace==c_trace,"coordinator ordered accesses");
        check(same_calls(c_calls,expected_calls),"coordinator callee contexts");
        original_calls+=static_cast<unsigned>(c_calls.size());
        const auto wanted=selector_timer?static_cast<unsigned>(timer==0):
            static_cast<unsigned>((descriptor&0x300u)?6u:5u);
        check(c_calls.size()==wanted,"coordinator original callee count");
        if(selector_timer) {
            /* 0CF610 is composed: it never reaches the original bridge, so no call
             * record carries it, and 079130 is the only original callee left. */
            for(const auto& call:c_calls) check(call.target==0x8c079130u,"079130 stays the only original callee");
            check(cell_delta==(cell_ran?1u:0u)&&cell_return_delta==cell_delta,"composed cell call count");
            check((ref_cell_call!=nullptr)==cell_ran,"reference cell call scope");
            if(cell_ran) {
                check(kofxi::a029_cell_counters.have_entry&&
                      !std::memcmp(&kofxi::a029_cell_counters.entry,&ref_cell_call->context,sizeof(Ctx)),
                      "composed cell entry ABI");
                check(kofxi::a029_cell_counters.entry_pc==ref_cell_call->context.pc,"composed cell entry PC");
            }
            cell_entries+=cell_delta;cell_returns+=cell_return_delta;
        }
        m.on_ram_read={};m.on_watch_write={};calls_seen=nullptr;
        auto bad=candidate;bad.cycles^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"coordinator cycle guard");++guards_count;
        bad=candidate;bad.r[8]^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"coordinator GPR guard");++guards_count;
        m.ram()[actor&0xffffffu]^=1;check(std::memcmp(m.ram(),expected.data(),expected.size())!=0,"coordinator RAM guard");
        m.ram()[actor&0xffffffu]^=1;++guards_count;
        if(!c_trace.empty()){auto bad_trace=c_trace;bad_trace[0].value^=1;check(bad_trace!=ref_trace,"coordinator access guard");++guards_count;}
        if(!c_calls.empty()){auto bad_calls=c_calls;bad_calls[0].context.r[15]^=4;check(!same_calls(bad_calls,expected_calls),"coordinator callee guard");++guards_count;}
        if(selector_timer&&ref_cell_call) {
            std::vector<Call> bridged{*ref_cell_call};
            check(!same_calls(bridged,c_calls),"composed cell is not an original bridge call");++negatives;
            auto bad_entry=kofxi::a029_cell_counters.entry;bad_entry.r[6]^=1u;
            check(std::memcmp(&bad_entry,&ref_cell_call->context,sizeof(Ctx))!=0,"cell entry ABI guard");++negatives;
        }
        if(selector_timer&&!c_calls.empty()) {
            auto bad_calls=c_calls;bad_calls[0].target=0x8c0cf610u;
            check(!same_calls(bad_calls,c_calls),"deferred reset is not composed");++negatives;
        }
        if(selector_timer&&cell_ran&&!cell_writes.empty()) {
            std::vector<unsigned char> missing(m.ram(),m.ram()+DcMemory::kRamSize);
            bool changed=false;
            for(const auto& write:cell_writes) for(unsigned byte=0;byte<write.width;++byte) {
                const auto offset=(write.address&0xffffffu)+byte;
                if(missing[offset]!=before[offset]) changed=true;
                missing[offset]=before[offset];
            }
            check(!changed||std::memcmp(missing.data(),expected.data(),expected.size())!=0,"cell store is observable");
            ++negatives;
        }
        m.undo_journal();
        if(selector_timer) {
            /* The composed cell stores through hal_mem_*, outside DcMemory's journal.
             * What the undo leaves changed must be exactly those stores. */
            std::vector<std::uint64_t> expected_bytes;
            for(const auto& write:cell_writes) for(unsigned byte=0;byte<write.width;++byte) {
                const auto offset=(write.address&0xffffffu)+byte;
                const auto value=static_cast<std::uint8_t>(write.value>>(8u*byte));
                if(before[offset]!=value) expected_bytes.push_back((std::uint64_t(offset)<<8)|value);
            }
            std::sort(expected_bytes.begin(),expected_bytes.end());
            std::vector<std::uint64_t> actual_bytes;
            for(unsigned offset=0;offset<DcMemory::kRamSize;++offset)
                if(m.ram()[offset]!=before[offset])
                    actual_bytes.push_back((std::uint64_t(offset)<<8)|m.ram()[offset]);
            check(actual_bytes==expected_bytes,"composed cell writes are the only unjournaled stores");
            std::memcpy(m.ram(),before.data(),before.size());
        } else check(!std::memcmp(m.ram(),before.data(),before.size()),"coordinator C restore");
        m.journaling=true;m.journal_saw_device=false;auto instructions=initial;
        dream::devinterp::Options options;options.call_translated=false;options.max_instructions=4000000;
        check(dream::devinterp::run(instructions,m,initial.pr,options)==dream::devinterp::Stop::Returned,"coordinator instructions return");
        m.journaling=false;check(!m.journal_saw_device&&m.faults().total()==0,"coordinator instructions device/fault");
        const auto rts_pc=selector_timer?0x8c0790fau:0x8c07684eu;
        if(instructions.pc!=rts_pc)
            std::fprintf(stderr,"COORDINATOR_INSTR_PC fn=%s case=%u pc=%08x expected=%08x\n",selector_timer?"078f80":"076808",n,instructions.pc,rts_pc);
        check(instructions.pc==rts_pc,"coordinator RTS PC reporting");instructions.pc=reference.pc;
        if(std::memcmp(&instructions,&reference,sizeof(Ctx)))
            std::fprintf(stderr,"COORDINATOR_INSTR_CTX fn=%s case=%u cycles=%llu/%llu r0=%08x/%08x\n",selector_timer?"078f80":"076808",n,
                static_cast<unsigned long long>(instructions.cycles),static_cast<unsigned long long>(reference.cycles),instructions.r[0],reference.r[0]);
        check(!std::memcmp(&instructions,&reference,sizeof(Ctx))&&!std::memcmp(m.ram(),expected.data(),expected.size()),"coordinator instructions CPU/RAM");
        ++cases;
    }
    unsigned temporal_calls=0;
    if(selector_timer) {
        auto sequence=[&](bool adapted,bool instructions) {
            DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
            m.write16(actor+1272u,5u);m.write16(actor+1270u,1u);m.write16(actor+656u,0xdeadu);
            std::vector<Access> trace;std::vector<Call> calls;
            hal_accesses=nullptr;hal_writes=nullptr;
            m.on_ram_read=[&](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
            m.on_watch_write=[&](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
            calls_seen=&calls;m.journaling=true;m.journal_saw_device=false;
            constexpr std::array<std::uint16_t,3> expected_cell{29u,29u,0u};
            constexpr std::array<std::uint16_t,3> expected_selector{5u,0u,0u};
            constexpr std::array<std::uint16_t,3> input_timer{1u,0u,0u};
            for(unsigned step=0;step<3;++step) {
                if(step) {m.on_ram_read={};m.on_watch_write={};m.write16(actor+1270u,input_timer[step]);
                    m.on_ram_read=[&](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
                    m.on_watch_write=[&](auto a,auto v,unsigned w){if(!trace_suspended)trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};}
                Ctx c{};c.pc=0x8c078f80u;c.pr=0x8c00f000u;c.r[4]=actor;c.r[15]=sp;c.r[8]=0x12345678u;c.next_event=~0ull;
                if(instructions) {
                    dream::devinterp::Options options;options.call_translated=false;options.max_instructions=4000000;
                    check(dream::devinterp::run(c,m,c.pr,options)==dream::devinterp::Stop::Returned,"078F80 temporal instructions return");
                    check(c.pc==0x8c0790fau,"078F80 temporal RTS PC");
                } else if(adapted)kofxi::call_a029_register_body<uni_a029_078f80_regs,context_original_dispatch>(c,m);
                else a029_082616_original::fn_8c078f80(c,m);
                check(m.read16(actor+656u)==expected_cell[step]&&m.read16(actor+1272u)==expected_selector[step],
                      "078F80 deferred reset/cell timing");
                if(instructions) {c.pc=0x8c0790fau;}
                check(c.r[15]==sp&&c.pr==0x8c00f000u,"078F80 temporal frame restoration");
            }
            m.journaling=false;calls_seen=nullptr;m.on_ram_read={};m.on_watch_write={};
            check(!m.journal_saw_device&&m.faults().total()==0,"078F80 temporal device/fault");
            return std::tuple{std::vector<unsigned char>(m.ram(),m.ram()+DcMemory::kRamSize),trace,calls};
        };
        const auto reference=sequence(false,false);
        const auto cell_before_temporal=kofxi::a029_cell_counters.entries;
        const auto candidate=sequence(true,false);
        const auto cell_temporal=static_cast<unsigned>(kofxi::a029_cell_counters.entries-cell_before_temporal);
        const auto whole=sequence(false,true);
        std::vector<Call> expected_temporal;
        unsigned reference_cell=0;
        for(const auto& call:std::get<2>(reference)) {
            if(call.target==0x8c0cf610u) ++reference_cell; else expected_temporal.push_back(call);
        }
        check(reference_cell==3u&&cell_temporal==3u,"temporal composed cell call");
        check(std::get<0>(candidate)==std::get<0>(reference)&&std::get<1>(candidate)==std::get<1>(reference)&&
              same_calls(std::get<2>(candidate),expected_temporal),"078F80 deferred reset differential");
        check(std::get<0>(whole)==std::get<0>(reference),"078F80 deferred reset instruction RAM");
        temporal_calls=static_cast<unsigned>(std::get<2>(candidate).size());cell_entries+=cell_temporal;cell_returns+=cell_temporal;cases+=3;
    }
    if(selector_timer) cell_body_probe(seed);
    if(selector_timer) {
        /* `cell_c` and `original_callees` derive from the ABI arrays, not from the
         * pass/fail counts: one cell callee is composed (0CF610) and one original
         * route remains (079130). The totals pin the probe shape: 216 selector
         * cases + 3 temporal, 130 + 1 composed cell calls, 36 + 2 deferred resets. */
        check(std::size(kofxi::kA029CellComposedTargets)==1u,"one composed cell callee");
        check(std::size(kofxi::kA029Coordinator078f80OriginalTargets)==1u,"one original coordinator callee");
        check(cell_entries==159u&&cell_returns==159u&&original_calls+temporal_calls==38u,"composition totals");
        std::printf("PASS coordinator_078f80=%u cell_c=%zu original_callees=%zu cell_entries=%u cell_returns=%u original_entries=%u original_target=%08x guards=%u negatives=%u full_ctx_cycles=1 full_ram=16777216 ordered_accesses=1 callee_contexts=1 cell_entry_abi=1 instructions_cpu_ram=1 real_original_callees=1 natural_acceptance=0 runtime_registered=0\n",
            cases,std::size(kofxi::kA029CellComposedTargets),std::size(kofxi::kA029Coordinator078f80OriginalTargets),
            cell_entries,cell_returns,original_calls+temporal_calls,0x8c079130u,guards_count,negatives);
    } else {
        std::printf("PASS coordinator_%s=%u original_callee_calls=%u guards=%u full_ctx_cycles=1 full_ram=16777216 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 real_original_callees=1 natural_acceptance=0 runtime_registered=0\n",
            "076808",cases,original_calls+temporal_calls,guards_count);
    }
}
static void queue_register_probe(const std::vector<unsigned char>& seed) {
    unsigned cases=0,negative=0,drains=0,pairs=0;
    for(bool drain:{true,false}) for(unsigned alias=0;alias<2;++alias) for(unsigned alignment:{0u,2u})
    for(unsigned gate=0;gate<(drain?1u:3u);++gate)
    for(unsigned count_index=0;count_index<(drain?256u:8u);++count_index) {
        DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());
        constexpr std::array<std::uint16_t,8> pair_counts{0,1,63,64,0x7fff,0x8000,0xfffe,0xffff};
        const auto prefix=alias?0xac000000u:0x8c000000u;
        const auto count=drain?count_index:pair_counts[count_index];
        const auto actor=drain?prefix+0x920000u:prefix+0x197594u;
        if(drain) {
            prepare_queue_drain(m,prefix,count);
        } else {
            m.write32(actor+220u,0x100u);m.write8(actor+1264u,gate==1?0x80u:0u);
            m.write16(actor+932u,gate==2?0x80u:0u);m.write16(0x8c35a99cu,static_cast<std::uint16_t>(count));
        }
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
        Ctx initial{};initial.pc=drain?0x8c0824b8u:0x8c0b1804u;initial.pr=0x8c00f000u;
        for(unsigned i=0;i<15;++i) initial.r[i]=0x12345678u+i*0x10101u;
        initial.r[4]=actor;initial.r[15]=prefix+0xe000u+alignment;
        initial.cycles=(1ull<<33)+100u;initial.next_event=~0ull;initial.mach=0x12345678u;initial.macl=0x87654321u;
        std::vector<Access> ref_trace,c_trace;std::vector<Call> ref_calls,c_calls;
        auto arm=[&](std::vector<Access>& trace,std::vector<Call>& calls) {
            m.on_ram_read=[&trace](auto a,auto v,unsigned w){trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
            m.on_watch_write=[&trace](auto a,auto v,unsigned w){trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
            calls_seen=&calls;m.journaling=true;m.journal_saw_device=false;
        };
        arm(ref_trace,ref_calls);auto reference=initial;
        if(drain) a029_082616_original::fn_8c0824b8(reference,m);
        else a029_082616_original::fn_8c0b1804(reference,m);
        m.journaling=false;check(!m.journal_saw_device && m.faults().total()==0,"queue reference device/fault");
        const std::vector<unsigned char> expected(m.ram(),m.ram()+DcMemory::kRamSize);
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"queue reference restore");
        arm(c_trace,c_calls);auto candidate=initial;
        if(drain) kofxi::call_a029_register_body<uni_a029_0824b8_regs,context_original_dispatch>(candidate,m);
        else kofxi::call_a029_register_body<uni_a029_0b1804_regs,context_original_dispatch>(candidate,m);
        m.journaling=false;check(!m.journal_saw_device && m.faults().total()==0,"queue candidate device/fault");
        if(std::memcmp(&candidate,&reference,sizeof(Ctx)))
            std::fprintf(stderr,"QUEUE_CTX drain=%u count=%u gate=%u pc=%08x/%08x cycles=%llu/%llu\n",drain,count,gate,reference.pc,candidate.pc,static_cast<unsigned long long>(reference.cycles),static_cast<unsigned long long>(candidate.cycles));
        check(!std::memcmp(&candidate,&reference,sizeof(Ctx)),"queue Ctx/cycles");
        check(!std::memcmp(m.ram(),expected.data(),expected.size()),"queue full RAM");
        check(ref_trace==c_trace && same_calls(ref_calls,c_calls),"queue ordered accesses/callee contexts");
        check(c_calls.size()==(drain?count:1u),"queue expected original callee count");
        // Outcome inspection must not contaminate the compared trace.
        m.on_ram_read={};m.on_watch_write={};calls_seen=nullptr;
        const bool appended=!drain && !gate && count<64;
        check(candidate.r[0]==(drain || appended?0u:0xffffffffu),"queue return outcome");
        if(drain) check(m.read8(0x8c217924u)==0,"drain counter clear");
        else check(m.read16(0x8c35a99cu)==(appended?count+1u:count),"pair counter result");
        auto bad=candidate;bad.cycles^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"queue cycle guard");++negative;
        bad=candidate;bad.r[8]^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx))!=0,"queue GPR guard");++negative;
        for(auto at:{(initial.r[15]-8u)&0xffffffu,actor&0xffffffu}) {
            m.ram()[at]^=1;check(std::memcmp(m.ram(),expected.data(),expected.size())!=0,"queue RAM guard");m.ram()[at]^=1;++negative;
        }
        auto bad_trace=c_trace;bad_trace[0].value^=1;check(bad_trace!=ref_trace,"queue trace guard");++negative;
        if(!c_calls.empty()) {auto bad_calls=c_calls;bad_calls[0].context.r[15]^=4;
            check(!same_calls(bad_calls,ref_calls),"queue callee SP guard");++negative;}
        m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"queue C restore");
        m.journaling=true;m.journal_saw_device=false;auto instructions=initial;
        dream::devinterp::Options options;options.call_translated=false;options.max_instructions=4000000;
        check(dream::devinterp::run(instructions,m,initial.pr,options)==dream::devinterp::Stop::Returned,"queue whole instructions return");
        m.journaling=false;check(!m.journal_saw_device && m.faults().total()==0,"queue instruction device/fault");
        check(instructions.pc==(drain?0x8c082510u:appended?0x8c0b1874u:0x8c0b187eu),"queue RTS reporting PC");
        instructions.pc=reference.pc;
        check(!std::memcmp(&instructions,&reference,sizeof(Ctx)) && !std::memcmp(m.ram(),expected.data(),expected.size()),"queue instructions CPU/RAM");
        ++cases;if(drain) ++drains;else ++pairs;
    }
    std::printf("PASS queue_registers=%u drains=%u pairs=%u guards=%u full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 original_callees_real=1\n",cases,drains,pairs,negative);
}
static void queue_irq_probe(const std::vector<unsigned char>& seed,bool event=false) {
    struct Result {Ctx c;std::vector<unsigned char> ram;std::vector<CallerIrqPoll> polls;std::vector<Call> calls;
        std::uint64_t irqs;unsigned rtes;bool pending;std::uint32_t intevt;};
    unsigned cases=0,delivered=0;
    for(unsigned count:{0u,1u,255u}) for(unsigned priority:{0u,7u,15u}) for(unsigned mask:{0u,7u,15u})
    for(bool blocked:{false,true}) for(bool pending:{false,true}) for(unsigned due=0;due<4;++due) {
        auto run=[&](bool adapted) {
            dream::System system;system.interpret_all=true;auto& m=system.memory;
            std::memcpy(m.ram(),seed.data(),seed.size());
            if(event) {
                for(unsigned i=0;i<255;++i) {
                    m.write32(0x8c21795cu+i*8u,0x8cdd0000u+i*32u);
                    m.write32(0x8c217960u+i*8u,0xabcd0f00u|i);
                    m.write32(0x8cdd0010u+i*32u,0x8c197594u+i*4u);
                }
                m.write8(0x8c217958u,static_cast<std::uint8_t>(count));
                m.write16(0x8c27cb64u,2);m.write8(0x8c3599abu,1);
            } else prepare_queue_drain(m,0x8c000000u,count);
            m.write16(0x8c800600u,0xe842u);m.write16(0x8c800602u,0x002bu);m.write16(0x8c800604u,0x0009u);
            system.intc.ipra=static_cast<std::uint16_t>(priority<<12);system.intc.set_pending(dream::sh4::Irq::Tmu0,pending);
            auto& c=system.ctx;c={};c.pc=event?0x8c08258cu:0x8c0824b8u;c.pr=0x8c00f000u;c.r[15]=0x8c00e000u;
            c.r[4]=0xdeadbeefu;c.r[8]=0xabcdef01u;c.vbr=0x8c800000u;
            c.sr=(mask<<4)|(blocked?dream::sh4::SR_BL:0u);c.cycles=32;
            constexpr std::array<std::uint64_t,4> deadlines{~0ull,0u,33u,50u};c.next_event=deadlines[due];
            CallerIrqAudit audit(system);std::vector<Call> calls;calls_seen=&calls;
            dream::sh4::set_hooks(&audit);
            try {
                if(event) {
                    if(adapted) kofxi::call_a029_register_body<uni_a029_08258c_regs,context_original_dispatch>(c,m);
                    else a029_082616_original::fn_8c08258c(c,m);
                } else {
                    if(adapted) kofxi::call_a029_register_body<uni_a029_0824b8_regs,context_original_dispatch>(c,m);
                    else a029_082616_original::fn_8c0824b8(c,m);
                }
            } catch(...) {dream::sh4::set_hooks(nullptr);calls_seen=nullptr;throw;}
            dream::sh4::set_hooks(nullptr);calls_seen=nullptr;check(m.faults().total()==0,"queue IRQ memory fault");
            return Result{c,{m.ram(),m.ram()+DcMemory::kRamSize},audit.polls,calls,system.interrupts_delivered,
                audit.rtes,system.intc.pending(dream::sh4::Irq::Tmu0),m.intevt};
        };
        const auto reference=run(false),candidate=run(true);
        const bool polled=due==1 || (count && due>=2);
        const bool irq=polled && pending && !blocked && priority>mask;
        check(reference.irqs==static_cast<unsigned>(irq) && reference.rtes==reference.irqs,"queue IRQ coverage");
        if(polled) {
            const auto first_pc=event?(due==1?0x8c08258cu:due==2?0x8c0825a0u:0x8c0a2060u):
                (due==1?0x8c0824b8u:due==2?0x8c0824c6u:0x8c0c6338u);
            check(!reference.polls.empty() && reference.polls.front().pc==first_pc,"queue IRQ poll placement");
        }
        check(!std::memcmp(&reference.c,&candidate.c,sizeof(Ctx)) && reference.ram==candidate.ram &&
              reference.polls==candidate.polls && same_calls(reference.calls,candidate.calls) &&
              reference.irqs==candidate.irqs && reference.rtes==candidate.rtes &&
              reference.pending==candidate.pending && reference.intevt==candidate.intevt,"queue IRQ full differential");
        check(reference.c.r[8]==(irq?0x42u:0xabcdef01u),"queue IRQ shared r8");
        ++cases;delivered+=static_cast<unsigned>(reference.irqs);
    }
    std::printf("PASS %s=%u real_deliveries=%u counts=0,1,255 entry_loop_callee_polls=1 full_ctx_cycles_ram=1 polls_callee_contexts=1\n",event?"event_queue_irq":"queue_irq",cases,delivered);
}
int main(int argc,char** argv) try {
    check(argc==2 || (argc==3 && (std::strcmp(argv[2],"--routes")==0 || std::strcmp(argv[2],"--0829ac")==0 ||
          std::strcmp(argv[2],"--frame-contract")==0 || std::strcmp(argv[2],"--caller-context")==0 ||
          std::strcmp(argv[2],"--caller-routes")==0 || std::strcmp(argv[2],"--caller-irq")==0 ||
           std::strcmp(argv[2],"--caller-active-irq")==0 || std::strcmp(argv[2],"--caller-nonlocal")==0 ||
           std::strcmp(argv[2],"--caller-resume")==0 || std::strcmp(argv[2],"--queue-regs")==0 ||
           std::strcmp(argv[2],"--queue-irq")==0 || std::strcmp(argv[2],"--event-queue")==0 ||
           std::strcmp(argv[2],"--coordinator-076808")==0 || std::strcmp(argv[2],"--coordinator-078f80")==0 ||
           std::strcmp(argv[2],"--event-irq")==0)),
         "usage: verifier <16MiB snapshot> [--routes|--0829ac|--frame-contract|--caller-context|--caller-routes|--caller-irq|--caller-active-irq|--caller-nonlocal|--caller-resume|--queue-regs|--queue-irq|--event-queue|--coordinator-076808|--coordinator-078f80|--event-irq]");
    recover_0829ac=argc==3 && std::strcmp(argv[2],"--0829ac")==0;
    std::ifstream f(argv[1],std::ios::binary); std::vector<unsigned char> seed{std::istreambuf_iterator<char>(f),{}};
    check(seed.size()==DcMemory::kRamSize,"wrong snapshot size");
    if(argc==3 && std::strncmp(argv[2],"--caller-",9)==0) begin_context_adapter_audit();
    if(argc==3 && std::strcmp(argv[2],"--queue-regs")==0) {queue_register_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--queue-irq")==0) {queue_irq_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--event-queue")==0) {event_queue_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--event-irq")==0) {queue_irq_probe(seed,true);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--coordinator-076808")==0) {coordinator_register_probe(seed,false);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--coordinator-078f80")==0) {coordinator_register_probe(seed,true);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--caller-context")==0) { caller_context_probe(seed);return 0; }
    if(argc==3 && std::strcmp(argv[2],"--caller-routes")==0) { caller_context_probe(seed,true);return 0; }
    if(argc==3 && std::strcmp(argv[2],"--caller-irq")==0) {caller_irq_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--caller-active-irq")==0) {caller_irq_probe(seed,true);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--caller-nonlocal")==0) {caller_irq_probe(seed,true,true);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--caller-resume")==0) {caller_resume_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--frame-contract")==0) { frame_contract_probe(seed); return 0; }
    if(argc==3) {
        for(unsigned route=1;route<=8;++route)
        for(unsigned variant=0;variant<6;++variant) run_case(seed,route==4?3u:0u,false,variant,route);
        if(recover_0829ac) {
            for(unsigned route=1;route<=8;++route)
            for(unsigned variant=0;variant<6;++variant) run_case(seed,route==4?3u:0u,false,variant,route,true);
            for(unsigned profile=0;profile<4;++profile)
            for(unsigned variant=0;variant<6;++variant) run_case(seed,profile,false,variant,0,true);
            for(unsigned edge=1;edge<=36;++edge)
            for(unsigned variant=0;variant<6;++variant) run_case(seed,0,false,variant,1,true,edge);
            for(unsigned edge=1;edge<=2;++edge)
            for(unsigned variant=0;variant<6;++variant) run_case(seed,0,false,variant,2,true,edge);
        }
        check(sites_0829ac==std::set<std::uint32_t>{0x8c0829c6u,0x8c0829ccu,0x8c082a20u,
            0x8c082b20u,0x8c082bf6u,0x8c082c02u,0x8c082c10u,0x8c082c96u,0x8c082ca8u},
            "nine direct 0829AC call sites not covered");
    } else {
        for(unsigned helper=0;helper<2;++helper)
        for(unsigned profile=0;profile<4;++profile)
        for(unsigned variant=0;variant<6;++variant) run_case(seed,profile,helper!=0,variant);
    }
    check(c_0829ac_entries==(recover_0829ac?348u:0u),"0829AC candidate was not used for every intended case");
    std::printf("PASS A029_082616 directed=%u guards=%u routes_mode=%u recovered_0829ac=%u c_0829ac_entries=%u callee_sites_0829ac=%zu captured_state_cases=%u emitted_reference=1 instructions_cpu_ram=1 full_ram=16777216 excluded=0 complete_ctx=1 ordered_accesses=all_RAM composed_helper_C=1 natural_gate_active=0\n",
        recover_0829ac?348u:48u,guards,argc==3?1u:0u,recover_0829ac?1u:0u,c_0829ac_entries,sites_0829ac.size(),argc==3?(recover_0829ac?12u:6u):0u);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL A029_082616: %s\n",e.what()); return 1; }
