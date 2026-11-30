#include "dream/runtime/system.h"
#include "dream/runtime/holly/g2dma.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_a029_event_abi.h"
#include "../devices/uni_a029_context_abi.h"
#include "uni_event_holly_fixture.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
using dream::sh4::Ctx;
using dream::mem::DcMemory;
// uni.c reaches this leaf through a native callback the verifier does not model.
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { std::abort(); }
extern "C" void kofxi_event_ops_probe(UniExtraFpuRegs*,unsigned,unsigned,unsigned,std::uint32_t,std::uint32_t,const UniExtraMemory*);
static void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
struct Access {bool write;unsigned width;std::uint32_t address,value,pc=0;bool operator==(const Access&) const=default;};
struct Call {std::uint32_t target;Ctx c;};
struct DeviceAccess {std::uint64_t cycles;bool operator==(const DeviceAccess&) const=default;};
static std::vector<Call>* calls_seen;
static bool irq_mode=false;
static bool holly_mode=false;
// Natural fixtures keep the captured RAM byte-for-byte and observe every guest
// address (including aliases and private frames), not only P1/P2 RAM.
static bool natural_window=false;
static std::vector<unsigned char> read_bytes(const char* path) {
    std::ifstream file(path,std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),{});
}
static void event_original_call(Ctx& c,dream::Memory& memory,std::uint32_t target) {
    if(irq_mode) if(auto fn=dream::sh4::find_function(target,&memory)) {fn(c,memory);return;}
    const auto ret=c.pr;c.pc=target;
    dream::devinterp::Options options;options.call_translated=false;options.max_instructions=2000000;
    check(dream::devinterp::run(c,memory,ret,options)==dream::devinterp::Stop::Returned,"real original callee did not return");
    check(!static_cast<DcMemory&>(memory).faults().total(),"original callee memory fault");
}
struct EventFixture {std::uint32_t descriptor,result,rts,fpscr=0;};
#include "uni_a029_event_original.inc"
static bool same_calls(const std::vector<Call>& a,const std::vector<Call>& b) {
    if(a.size()!=b.size()) return false;
    for(unsigned i=0;i<a.size();++i)
        if(a[i].target!=b[i].target || std::memcmp(&a[i].c,&b[i].c,sizeof(Ctx))) return false;
    return true;
}
struct Result {
    Ctx c;std::vector<unsigned char> ram,vram,aram;
    std::vector<Access> accesses;std::vector<Call> calls;std::vector<DeviceAccess> devices;
    std::array<std::uint32_t,32> g2;
    std::array<std::uint32_t,3> irq_state;
    std::vector<std::uint32_t> holly_registers,ta_stream;
    std::vector<std::uint64_t> holly_counters;
    std::uint64_t scheduler_now,interrupts,g2_transfers,g2_bytes;
    std::vector<Call> polls;
    unsigned rtes=0,backedge_arms=0,backedge_polls=0,entry_irq_polls=0,backedge_irq_polls=0;
    std::uint32_t exit=0;
};
struct IrqSetup {unsigned priority,mask;bool blocked,pending,nonlocal;std::uint64_t deadline;bool backedge=false;bool dual=false;};
struct Audit final:dream::sh4::Hooks {
    dream::System& system;Result& result;bool backedge=false;
    Audit(dream::System& s,Result& r):system(s),result(r) {}
    void on_poll(Ctx& c,dream::Memory& m) override {
        if(backedge && result.backedge_arms && !result.backedge_polls) {
            check(c.pc==0x8c0a2578u,"first armed poll is the real dispatcher backedge");
            ++result.backedge_polls;
        }
        const auto delivered=system.interrupts_delivered;
        result.polls.push_back({c.pc,c});system.on_poll(c,m);
        if(system.interrupts_delivered!=delivered) {
            if(c.pc==0x8c0a2060u) ++result.entry_irq_polls;
            else if(c.pc==0x8c0a2578u) ++result.backedge_irq_polls;
        }
    }
    void on_rte(Ctx& c,dream::Memory& m) override {
        check(c.r[8]==0x42u && c.fpul==0xfffffffeu && dream::sh4::f2u(c.fr[2])==0x3f800000u,"real IRQ shared register/FPU effects");
        ++result.rtes;
        if(backedge) {system.tmu.write(0xffd80004u,0,1);system.tmu.write(0xffd80010u,0,2);}
        system.intc.set_pending(dream::sh4::Irq::Tmu0,false);system.on_rte(c,m);
    }
    void on_trapa(Ctx& c,dream::Memory& m,std::uint32_t n) override {system.on_trapa(c,m,n);}
    void on_untranslated(Ctx& c,dream::Memory& m,std::uint32_t t) override {system.on_untranslated(c,m,t);}
    bool in_exception_frame() const noexcept override {return system.in_exception_frame();}
};
static Result run(const std::vector<unsigned char>& seed,const Ctx& initial,unsigned mode,std::uint32_t expected_rts,const IrqSetup* irq=nullptr,bool captured_state=false) {
    dream::System system;system.interpret_all=true;auto& m=system.memory;
    dream::holly::G2Dma g2(system.sched,system.holly,m);
    m.map_mmio(dream::holly::G2Dma::kBase,dream::holly::G2Dma::kEnd,&g2);
    std::unique_ptr<EventHollyFixture> holly;
    if(holly_mode) holly=std::make_unique<EventHollyFixture>(system);
    std::memcpy(m.ram(),seed.data(),seed.size());
    if(!captured_state) {m.write16(0x8c27cb64u,0);m.write8(0x8c3599abu,0);}
    system.ctx=initial;system.install();
    Result result{};Audit audit(system,result);
    if(irq) {
        audit.backedge=irq->backedge;
        constexpr std::array<std::uint16_t,7> handler{0xe842u,0xf29du,0xe0feu,0x405au,0x0009u,0x002bu,0x0009u};
        for(unsigned i=0;i<handler.size();++i) m.write16(0x8c800600u+i*2u,handler[i]);
        if(irq->nonlocal) m.write16(0x8c800608u,irq->backedge?0x484eu:0x482au);
        system.ctx.vbr=0x8c800000u;system.ctx.sr=(irq->mask<<4)|(irq->blocked?dream::sh4::SR_BL:0u);
        system.ctx.next_event=irq->deadline;system.intc.ipra=static_cast<std::uint16_t>(irq->priority<<12);
        system.intc.set_pending(dream::sh4::Irq::Tmu0,irq->dual?false:irq->pending);
        if(irq->dual) {
            // Deterministic TMU0 underflow: the counter is armed at scheduler time 0
            // and the entry poll advances the scheduler past its 16-cycle deadline,
            // so the first delivery is a real timer event, not a preset flag.
            system.ctx.next_event=initial.cycles;
            system.tmu.write(0xffd80008u,0xffffffffu,4);
            system.tmu.write(0xffd8000cu,0,4);
            system.tmu.write(0xffd80010u,0x20u,2);
            system.tmu.write(0xffd80004u,1,1);
        }
    }
    dream::sh4::set_hooks(&audit);
    calls_seen=&result.calls;
    dream::sh4::guest_call_hook=[](auto& c,auto&,auto target) {
        if(calls_seen) calls_seen->push_back({target,c});
    };
    if(natural_window) m.set_fast_main_ram(nullptr);
    m.watch_lo=natural_window?0u:0x0c000000u;m.watch_hi=natural_window?0xffffffffu:0x0d000000u;
    m.on_ram_read=[&](auto a,auto v,unsigned w){result.accesses.push_back({false,w,a,static_cast<std::uint32_t>(v),m.read_instruction_pc});};
    m.on_watch_write=[&](auto a,auto v,unsigned w){
        result.accesses.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u),m.write_instruction_pc});
        if(irq && irq->backedge && m.write_instruction_pc==0x8c0a2572u) {
            check(!result.backedge_arms++,"backedge arm occurs once");
            // Program the real timer at the scheduler's current time. The next
            // poll advances it to CPU time and delivers its underflow normally.
            system.tmu.write(0xffd80008u,0xffffffffu,4);
            system.tmu.write(0xffd8000cu,0,4);
            system.tmu.write(0xffd80010u,0x20u,2);
            system.tmu.write(0xffd80004u,1,1);
            system.ctx.next_event=system.ctx.cycles;
        }
    };
    auto advance=m.on_device_access;
    m.on_device_access=[&]{result.devices.push_back({system.ctx.cycles});advance();};
    try {
        if(mode==0) event_original::fn_8c0a2060(system.ctx,m);
        else if(mode==1) kofxi::call_a029_event_dispatch<>(system.ctx,m);
        else {
            dream::devinterp::Options options;options.call_translated=false;options.max_instructions=2000000;
            check(dream::devinterp::run(system.ctx,m,initial.pr,options)==dream::devinterp::Stop::Returned,"whole instructions return");
            check(std::find(std::begin(event_rts),std::end(event_rts),system.ctx.pc)!=std::end(event_rts),"known instruction RTS reporting PC");
            if(expected_rts) check(system.ctx.pc==expected_rts,"prior fixture instruction RTS reporting PC");
        }
    } catch(const dream::sh4::NonLocalReturn& transfer) {
        if(!irq) {calls_seen=nullptr;dream::sh4::guest_call_hook=nullptr;dream::sh4::set_hooks(nullptr);throw;}
        result.exit=transfer.pc;
    } catch(...) {calls_seen=nullptr;dream::sh4::guest_call_hook=nullptr;dream::sh4::set_hooks(nullptr);throw;}
    calls_seen=nullptr;dream::sh4::guest_call_hook=nullptr;m.on_ram_read={};m.on_watch_write={};
    dream::sh4::set_hooks(nullptr);
    check(!m.faults().total(),"dispatcher memory fault");
    result.c=system.ctx;
    result.ram.assign(m.ram(),m.ram()+DcMemory::kRamSize);
    result.vram.assign(m.vram(),m.vram()+DcMemory::kVramSize);
    result.aram.assign(m.aram(),m.aram()+DcMemory::kAramSize);
    for(unsigned ch=0;ch<4;++ch) for(unsigned off=0;off<32;off+=4) result.g2[ch*8+off/4]=g2.reg(ch,off);
    result.scheduler_now=system.sched.now();result.interrupts=system.interrupts_delivered;
    result.irq_state={system.intc.ipra,m.intevt,system.intc.pending(dream::sh4::Irq::Tmu0)?1u:0u};
    result.g2_transfers=g2.transfers;result.g2_bytes=g2.bytes;
    if(holly) {
        for(unsigned off=0;off<0x100;off+=4) result.holly_registers.push_back(holly->bus.reg(off));
        result.holly_registers.insert(result.holly_registers.end(),holly->pvr.reg_block(),holly->pvr.reg_block()+0x2000/4);
        for(unsigned ch=0;ch<4;++ch) {
            result.holly_registers.push_back(holly->dmac.sar(ch));result.holly_registers.push_back(holly->dmac.dar(ch));
            result.holly_registers.push_back(holly->dmac.tcr(ch));result.holly_registers.push_back(holly->dmac.chcr(ch));
        }
        result.holly_registers.push_back(holly->dmac.dmaor());
        result.holly_counters={holly->dmac.manual_transfers,holly->bus.ch2_transfers,holly->bus.ch2_errors,
            holly->bus.sort_dma_starts,holly->pvr.renders,holly->pvr.renders_done,holly->pvr.ta.chunks,holly->pvr.ta.invalid};
        result.ta_stream=holly->pvr.ta.stream;
    }
    return result;
}
static bool same_architecture(const Result& a,const Result& b) {
    return !std::memcmp(&a.c,&b.c,sizeof(Ctx)) && a.ram==b.ram && a.vram==b.vram && a.aram==b.aram &&
        a.g2==b.g2 && a.irq_state==b.irq_state && a.interrupts==b.interrupts &&
        a.g2_transfers==b.g2_transfers && a.g2_bytes==b.g2_bytes && a.exit==b.exit && a.rtes==b.rtes &&
        a.holly_registers==b.holly_registers && a.holly_counters==b.holly_counters && a.ta_stream==b.ta_stream;
}
static bool same_state(const Result& a,const Result& b) {
    return same_architecture(a,b) && a.scheduler_now==b.scheduler_now;
}
static bool difference_is_only_next_event(const Result& a,const Result& b) {
    // Diagnostic classification ONLY. Raw results and the complete-Ctx gate
    // remain unchanged; a classified difference is still reported as PARTIAL.
    auto left=a.c,right=b.c;left.next_event=0;right.next_event=0;
    return !std::memcmp(&left,&right,sizeof(Ctx)) && a.ram==b.ram && a.vram==b.vram && a.aram==b.aram &&
        a.g2==b.g2 && a.irq_state==b.irq_state && a.interrupts==b.interrupts && a.g2_transfers==b.g2_transfers &&
        a.g2_bytes==b.g2_bytes && a.exit==b.exit && a.rtes==b.rtes &&
        a.holly_registers==b.holly_registers && a.holly_counters==b.holly_counters && a.ta_stream==b.ta_stream;
}
static void primitive_probe() {
    constexpr std::array<std::uint32_t,14> values{0u,1u,31u,32u,0x7fffu,0xffffu,0x80000000u,0xffffffffu,
        0x7fffffffu,0x3f800001u,0x7f800000u,0xff800000u,0x7fc12345u,0x4f000000u};
    unsigned cases=0;DcMemory memory;
    for(unsigned op=0;op<=10;++op) for(auto a:values) for(auto v:values)
    for(unsigned field=0;field<((op>=7 && op<=9)?16u:1u);++field) {
        Ctx expected{};expected.t=a&1u;expected.fpul=0x12345678u;
        for(unsigned i=0;i<16;++i) {expected.fr[i]=dream::sh4::u2f(i&1?a:v);expected.xf[i]=dream::sh4::u2f(i&1?v:a);}
        expected.r[0]=0x87654321u;kofxi::ExtraFpuBridge bridge{expected,memory};bridge.pull();
        const UniExtraMemory bus{&bridge,kofxi::ExtraFpuBridge::read,kofxi::ExtraFpuBridge::write,
            kofxi::ExtraFpuBridge::write_plain,kofxi::ExtraFpuBridge::read_plain,kofxi::ExtraFpuBridge::read_fast};
        auto actual=bridge.regs;const auto n=op>=7 && op<=9?field:2u;const auto m=op>=7 && op<=9?(field+5u)&15u:4u;
        std::vector<Access> accesses;
        memory.write32(0x8c100000u,a);memory.write32(0x8c100004u,v);
        memory.watch_lo=0x0c000000u;memory.watch_hi=0x0d000000u;
        memory.on_ram_read=[&](auto addr,auto value,unsigned w){accesses.push_back({false,w,addr,static_cast<std::uint32_t>(value)});};
        memory.on_watch_write=[&](auto addr,auto value,unsigned w){accesses.push_back({true,w,addr,value});};
        const auto argument=op==8 || op==9?0x8c100000u:a;
        // Pair read/write callbacks publish/import the pointed register file.
        bridge.regs=actual;
        kofxi_event_ops_probe(&bridge.regs,op,n,m,argument,v,&bus);actual=bridge.regs;
        memory.on_ram_read={};memory.on_watch_write={};
        switch(op) {
        case 0: expected.r[0]=dream::sh4::shad(a,v);break;
        case 1: expected.r[0]=dream::sh4::addc(expected,a,v);break;
        case 2: dream::sh4::set_dr(expected,n,static_cast<double>(static_cast<std::int32_t>(a)));break;
        case 3: expected.fr[n]=static_cast<float>(static_cast<std::int32_t>(a));break;
        case 4: expected.fr[n]=dream::sh4::fmac(expected.fr[0],expected.fr[m],expected.fr[n]);break;
        case 5: expected.fpul=dream::sh4::ftrc(expected.fr[n]);break;
        case 6: expected.fpul=dream::sh4::ftrc(dream::sh4::get_dr(expected,n));break;
        case 7: dream::sh4::fmov_pair_load(expected,n,dream::sh4::fmov_pair_store(expected,m));break;
        case 8: {
            const auto pair=dream::sh4::fmov_pair_store(expected,n);
            check(accesses==std::vector<Access>{{true,4,0x8c100000u,std::uint32_t(pair>>32)},
                {true,4,0x8c100004u,std::uint32_t(pair)}},"pair plain write order/high-low");break;
        }
        case 9: {
            dream::sh4::fmov_pair_load(expected,n,(std::uint64_t(a)<<32)|v);
            check(accesses==std::vector<Access>{{false,4,0x8c100000u,a},{false,4,0x8c100004u,v}},"pair plain read order/high-low");break;
        }
        case 10: expected.r[0]=a;break;
        }
        check(!std::memcmp(actual.integer.r,expected.r,sizeof expected.r) && actual.integer.t==expected.t &&
              actual.fpul==expected.fpul && !std::memcmp(actual.fr,expected.fr,sizeof expected.fr) &&
              !std::memcmp(actual.xf,expected.xf,sizeof expected.xf),"C99 primitive bits vs runtime ops");
        ++cases;
    }
    std::printf("PASS dispatcher_primitives=%u shift_addc_float_double_FTRC_FMAC_pair_bits_plain_order=1 NaN_infinity_signed_zero_edges=1 same_runtime_only=1\n",cases);
}

static void captured_dispatch_probe(const std::vector<unsigned char>& seed,const char* context_path,
                                   const char* table_callee_path,const char* dispatcher_callee_path) {
    const auto bytes=[](const char* path) {
        std::ifstream file(path,std::ios::binary);
        return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),{});
    };
    const auto raw=bytes(context_path);
    check(raw.size()==sizeof(Ctx),"captured CPU context must be complete Ctx");
    Ctx initial{};std::memcpy(&initial,raw.data(),sizeof initial);
    const auto word=[&](std::uint32_t address) {
        const auto offset=address&0x00ffffffu;
        check(offset+4u<=seed.size(),"captured guest word outside RAM");
        return std::uint32_t(seed[offset])|(std::uint32_t(seed[offset+1])<<8)|
            (std::uint32_t(seed[offset+2])<<16)|(std::uint32_t(seed[offset+3])<<24);
    };
    // These are two independently captured guest states, not interchangeable
    // values. Keep their discriminators explicit and reject any third state
    // rather than normalizing registers or RAM to fit either fixture.
    const bool original_fixture=initial.r[4]==0x08000103u && initial.r[5]==0x8c197594u &&
        initial.r[15]==0x8c00ee9cu && initial.pr==0x8c0825bau &&
        initial.cycles==5537454420ull && word(initial.r[5]+0xdcu)==0x100u &&
        word(initial.r[15]+24u)==0x026002a0u;
    const bool descriptor_0800012a_fixture=initial.r[4]==0x0800012au && initial.r[5]==0x8c197594u &&
        initial.r[15]==0x8c00ee9cu && initial.pr==0x8c0825bau &&
        initial.cycles==10508268276ull && word(initial.r[5]+0xdcu)==0x100u &&
        word(initial.r[15]+24u)==0x04ac02a0u;
    const bool neutralized_fixture=initial.r[4]==0x08000109u && initial.r[5]==0x8c199fe4u &&
        initial.r[15]==0x8c00ee9cu && initial.pr==0x8c0825bau &&
        (initial.cycles==6408039830ull || initial.cycles==7418953711ull) &&
        word(initial.r[5]+0xdcu)==0x205u &&
        word(initial.r[15]+24u)==0x045e02a0u;
    const bool original_route_fixture=original_fixture || descriptor_0800012a_fixture;
    check(original_route_fixture || neutralized_fixture,
          "captured dispatcher-entry ABI/state is not a recognized unmodified fixture");
    const auto load_context=[&](const char* path) {
        const auto data=bytes(path);check(data.size()==sizeof(Ctx),"captured callee CPU context must be complete Ctx");
        Ctx context{};std::memcpy(&context,data.data(),sizeof context);return context;
    };
    const Ctx expected_table_callee=load_context(table_callee_path);
    const Ctx expected_dispatcher_callee=load_context(dispatcher_callee_path);
    check(expected_table_callee.pc==0x8c0a2424u && expected_table_callee.pr==0x8c0a2428u &&
          expected_table_callee.r[4]==(original_route_fixture?0x100u:0x205u) && expected_table_callee.r[5]==initial.r[5] &&
          expected_table_callee.r[15]==0x8c00edf8u && expected_table_callee.cycles==initial.cycles+190u &&
          expected_dispatcher_callee.pc==0x8c0a242eu && expected_dispatcher_callee.pr==0x8c0a2432u &&
          expected_dispatcher_callee.r[4]==0x1104u && expected_dispatcher_callee.r[5]==initial.r[5] &&
          expected_dispatcher_callee.r[15]==0x8c00edf4u && expected_dispatcher_callee.cycles==initial.cycles+219u,
          "captured route callee contexts do not match expected caller ABI");
    // Confirm the captured table field and live frame pointer using only this
    // RAM image; no pointers, tables or state are constructed here.
    check(word(initial.r[15]-16u)==initial.r[5],
          "captured actor/table state changed");
    check(seed[0x000a2060u]==0x86u && seed[0x000a2061u]==0x2fu &&
          seed[0x000a2062u]==0x22u && seed[0x000a2063u]==0x4fu,
          "captured dispatcher entry bytes changed");
    // The hook records the caller PC. Execution starts at the exact callee while
    // every other captured CPU field remains byte-for-byte intact.
    initial.pc=0x8c0a2060u;
    const auto emitted=run(seed,initial,0,0,nullptr,true);
    const auto recovered=run(seed,initial,1,0,nullptr,true);
    auto c_emitted=emitted.c,c_recovered=recovered.c;
    // The entry hook stores the caller's call-site PC; guest invocation sets
    // the callee PC before its first instruction. Keep all other Ctx bytes exact.
    c_emitted.pc=c_recovered.pc=initial.pc;
    check(!std::memcmp(&c_emitted,&c_recovered,sizeof(Ctx)) && emitted.ram==recovered.ram &&
          emitted.vram==recovered.vram && emitted.aram==recovered.aram && emitted.g2==recovered.g2 &&
          emitted.irq_state==recovered.irq_state && emitted.interrupts==recovered.interrupts &&
          emitted.g2_transfers==recovered.g2_transfers && emitted.g2_bytes==recovered.g2_bytes &&
          emitted.scheduler_now==recovered.scheduler_now && emitted.exit==recovered.exit,
          "captured-state emitted/C complete state");
    check(emitted.accesses==recovered.accesses,"captured-state emitted/C ordered RAM accesses");
    check(emitted.devices==recovered.devices,"captured-state emitted/C device access cycles");
    check(same_calls(emitted.polls,recovered.polls),"captured-state emitted/C poll contexts");
    check(same_calls(emitted.calls,recovered.calls),"captured-state emitted/C original callee contexts");
    const auto exact_call=[&](const Result& result,std::uint32_t target,const Ctx& context) {
        return std::count_if(result.calls.begin(),result.calls.end(),[&](const Call& call) {
            return call.target==target && !std::memcmp(&call.c,&context,sizeof(Ctx));
        });
    };
    check(exact_call(emitted,0x8c0a377au,expected_table_callee)==1 &&
          exact_call(emitted,0x8c0c6338u,expected_dispatcher_callee)==1,
          "captured live route did not reproduce both observed original callee contexts");
    const auto instructions=run(seed,initial,2,0,nullptr,true);
    auto c_instructions=instructions.c;c_instructions.pc=initial.pc;
    check(!std::memcmp(&c_emitted,&c_instructions,sizeof(Ctx)) && emitted.ram==instructions.ram &&
          emitted.vram==instructions.vram && emitted.aram==instructions.aram && emitted.g2==instructions.g2 &&
          emitted.irq_state==instructions.irq_state && emitted.interrupts==instructions.interrupts &&
          emitted.g2_transfers==instructions.g2_transfers && emitted.g2_bytes==instructions.g2_bytes &&
          emitted.scheduler_now==instructions.scheduler_now && emitted.exit==instructions.exit,
          "captured-state emitted/instruction complete state");
    // The interpreted harness has no reliable per-access guest PC in this run:
    // instruction fetches and data reads share the read observer with PC=0.
    // Do not filter/normalize that trace into an ordered-access PASS. Emitted/C
    // retain their exact ordered access comparison above; instruction execution
    // is checked for complete architectural state and original call contexts.
    check(emitted.devices==instructions.devices,"captured-state emitted/instruction device access cycles");
    // Instruction execution is a whole-stream run; its nested interpreter calls
    // do not expose the same guest-call hook boundary as the emitted/C adapters.
    // Original-callee context equality is therefore asserted only emitted vs C.
    const auto frame=initial.cycles==5537454420ull?1659u:
        initial.cycles==10508268276ull?3149u:
        initial.cycles==6408039830ull?1920u:2223u;
    std::printf("PASS captured_dispatch frame=%u descriptor=%08x caller=8c0825b6 target=8c0a2060 complete_ctx=1 full_ram=16777216 emitted_C_ordered_accesses=1 original_callees=1 emitted_C_instructions_architecture=1 instruction_ordered_accesses=unavailable_PC_attribution=0\n",
        frame,initial.r[4]);
}
static void irq_probe(const std::vector<unsigned char>& seed) {
    unsigned cases=0,deliveries=0,exits=0;
    for(auto descriptor:{0u,0x505u}) for(bool nonlocal:{false,true})
    for(unsigned priority:{0u,7u,15u}) for(unsigned mask:{0u,7u,15u})
    for(bool blocked:{false,true}) for(bool pending:{false,true}) for(auto deadline:{~0ull,0ull,33ull,100ull}) {
        Ctx c{};c.pc=0x8c0a2060u;c.pr=0x8c00f000u;c.r[15]=0x8c00dfe0u;
        c.r[4]=descriptor;c.r[5]=0x8c197594u;c.r[8]=0x12345678u;c.cycles=32;c.next_event=~0ull;
        c.fpul=0x89abcdefu;c.fr[2]=dream::sh4::u2f(0x3f000001u);
        const IrqSetup setup{priority,mask,blocked,pending,nonlocal,deadline};
        const auto a=run(seed,c,0,0,&setup),b=run(seed,c,1,0,&setup);
        // The supported0505 route enters real library critical sections. Its SR
        // restore rearms next_event=0 even if the initial deadline was "never".
        const bool irq=(descriptor==0x505u || deadline!=~0ull) && pending && !blocked && priority>mask;
        if(a.interrupts!=static_cast<unsigned>(irq) || a.rtes!=a.interrupts)
            std::fprintf(stderr,"IRQ_COVER descriptor=%08x nonlocal=%u deadline=%llu priority=%u mask=%u BL=%u pending=%u IRQ=%llu RTE=%u polls=%zu\n",descriptor,nonlocal,
                static_cast<unsigned long long>(deadline),priority,mask,blocked,pending,static_cast<unsigned long long>(a.interrupts),a.rtes,a.polls.size());
        check(a.interrupts==static_cast<unsigned>(irq) && a.rtes==a.interrupts,"dispatcher IRQ delivery coverage");
        // The late IRQ after a library SR restore runs inside an already-saved
        // guest frame: that callee restores PR, so a PR write is not a task switch.
        const auto expected_exit=(irq && nonlocal && deadline!=~0ull)?0x42u:0u;
        if(a.exit!=expected_exit) std::fprintf(stderr,"IRQ_EXIT descriptor=%08x deadline=%llu nonlocal=%u exit=%08x expected=%08x\n",descriptor,
            static_cast<unsigned long long>(deadline),nonlocal,a.exit,expected_exit);
        check(a.exit==expected_exit,"dispatcher IRQ nonlocal coverage");
        if(deadline==0) check(!a.polls.empty() && a.polls.front().target==0x8c0a2060u,"dispatcher entry poll");
        if(deadline==33) check(!a.polls.empty() && a.polls.front().target==0x8c0a0a84u,"dispatcher gate callee poll");
        if(!same_state(a,b) || !same_calls(a.polls,b.polls) || !same_calls(a.calls,b.calls))
            std::fprintf(stderr,"IRQ descriptor=%08x nonlocal=%u deadline=%llu prio=%u mask=%u BL=%u pending=%u\n",descriptor,nonlocal,
                static_cast<unsigned long long>(deadline),priority,mask,blocked,pending);
        check(same_state(a,b) && same_calls(a.polls,b.polls) && same_calls(a.calls,b.calls) &&
              a.accesses==b.accesses && a.devices==b.devices,"dispatcher IRQ exact state/polls/accesses/callees/device cycles");
        ++cases;deliveries+=static_cast<unsigned>(a.interrupts);exits+=a.exit!=0;
    }
    std::printf("PASS dispatcher_irq=%u real_deliveries=%u nonlocal_exits=%u full_Ctx_RAM_VRAM_ARAM_G2_scheduler=1 polls_callee_contexts_accesses_device_cycles=1 real_FR_FPUL_r8_handler=1 PR0_only=1 runtime_registered=0\n",cases,deliveries,exits);
}
static void backedge_probe(const std::vector<unsigned char>& seed) {
    unsigned cases=0,exits=0;
    for(unsigned mask=1;mask<16;++mask) for(bool nonlocal:{false,true}) {
        Ctx c{};c.pc=0x8c0a2060u;c.pr=0x8c00f000u;c.r[15]=0x8c00dfe0u;
        c.r[4]=(mask<<20)|0x100u;c.r[5]=0x8c197594u;c.r[8]=0x12345678u;c.cycles=32;c.next_event=~0ull;
        const IrqSetup setup{15,0,false,false,nonlocal,~0ull,true};
        const auto a=run(seed,c,0,0,&setup),b=run(seed,c,1,0,&setup);
        check(a.backedge_arms==1 && a.backedge_polls==1 && b.backedge_arms==1 && b.backedge_polls==1,"backedge store/poll reached in both bodies");
        check(a.interrupts==1 && a.rtes==1 && a.exit==(nonlocal?0x42u:0u),"real timer IRQ and SPC nonlocal coverage");
        check(same_state(a,b) && same_calls(a.polls,b.polls) && same_calls(a.calls,b.calls) && a.accesses==b.accesses && a.devices==b.devices,
            "backedge IRQ complete state/polls/calls/access PC/device cycles");
        ++cases;exits+=nonlocal;
    }
    std::printf("PASS dispatcher_backedge_IRQ=%u real_TMU_deliveries=%u SPC_nonlocal_exits=%u arm_PC=8c0a2572 first_poll_PC=8c0a2578 full_source_C_state_traces=1 runtime_registered=0\n",cases,cases,exits);
}
// One deterministic run that arms a real TMU0 underflow before the entry poll and
// re-arms it at the body's own backedge store (0x8C0A2572), so the two IRQs are
// delivered at the dispatcher entry and backedge polls respectively. Both bodies
// run the same handler (mov #0x42,r8; fldi1 fr2; lds #-2,fpul; RTE) and are
// compared on complete Ctx, 16 MiB RAM, ordered accesses with PC, calls, polls,
// device-access cycle stream, scheduler clock, interrupts, RTE count and INTEVT.
static void irq_polls_probe(const std::vector<unsigned char>& seed) {
    Ctx c{};c.pc=0x8c0a2060u;c.pr=0x8c00f000u;c.r[15]=0x8c00dfe0u;
    c.r[4]=0x00100100u;c.r[5]=0x8c197594u;c.r[8]=0x12345678u;c.cycles=32;c.next_event=~0ull;
    c.fpul=0x89abcdefu;c.fr[2]=dream::sh4::u2f(0x3f000001u);
    const IrqSetup setup{15,0,false,false,false,~0ull,true,true};
    const auto a=run(seed,c,0,0,&setup),b=run(seed,c,1,0,&setup);
    check(a.entry_irq_polls==1 && b.entry_irq_polls==1,"entry poll 0x8c0a2060 delivers an IRQ in both bodies");
    check(a.backedge_irq_polls==1 && b.backedge_irq_polls==1,"backedge poll 0x8c0a2578 delivers an IRQ in both bodies");
    check(a.backedge_arms==1 && b.backedge_arms==1,"backedge store 0x8c0a2572 arms exactly once");
    check(a.interrupts==2 && a.rtes==2 && b.interrupts==2 && b.rtes==2,"two real TMU0 deliveries with RTE");
    check(a.irq_state[1]==0x400u && a.irq_state[2]==0u,"last INTEVT is TMU0 and pending is cleared");
    check(same_state(a,b) && same_calls(a.polls,b.polls) && same_calls(a.calls,b.calls) &&
          a.accesses==b.accesses && a.devices==b.devices && a.exit==b.exit,
          "dual-poll IRQ full Ctx/RAM/accesses/device cycles/polls/calls");
    auto bad=a.c;bad.cycles^=1;check(std::memcmp(&bad,&b.c,sizeof(Ctx)),"dual IRQ cycle guard");
    auto polls=a.polls;check(polls.size()>=2u,"dual IRQ poll trace has both sites");polls[0].target^=1;
    check(!same_calls(polls,b.polls),"dual IRQ poll guard");
    auto accesses=a.accesses;check(!accesses.empty(),"dual IRQ access trace");accesses[0].value^=1;
    check(accesses!=b.accesses,"dual IRQ access guard");
    unsigned entry=0,backedge=0;
    for(const auto& poll:a.polls) {if(poll.target==0x8c0a2060u) ++entry;else if(poll.target==0x8c0a2578u) ++backedge;}
    check(entry==1 && backedge==1,"dual IRQ poll trace is exactly entry then backedge");
    std::printf("PASS dispatcher_irq_polls entry_poll=8c0a2060 backedge_poll=8c0a2578 "
        "entry_irqs=%u backedge_irqs=%u irqs=%u rtes=%u polls=%zu calls=%zu accesses=%zu "
        "pending=%u intevt=%08x full_Ctx_16MiB_RAM_ordered_accesses_device_cycles_polls_calls=1 "
        "real_TMU0_underflow_both=1 runtime_registered=0\n",
        a.entry_irq_polls,a.backedge_irq_polls,a.interrupts,a.rtes,a.polls.size(),a.calls.size(),
        a.accesses.size(),a.irq_state[2],a.irq_state[1]);
}
// ---------------------------------------------------------------------------
// Transitive composition 08258C -> 0A2060. The queue's dispatcher call site is
// the same callback table in both bodies, so the emitted queue/dispatcher pair
// is compared against the C queue with the C dispatcher composed in. The nested
// dispatcher callees stay explicit originals on both sides.
struct QueueSetup {unsigned gate,count;std::uint32_t prefix;int intervene;};
static int queue_intervene=-1;
static unsigned queue_dispatcher_calls=0;
static void prepare_queue(DcMemory& m,const QueueSetup& setup) {
    for(unsigned i=0;i<255;++i) {
        m.write32(0x8c21795cu+i*8u,setup.prefix+0xdd0000u+i*32u);
        m.write32(0x8c217960u+i*8u,0xabcd0f00u|i);
        m.write32(setup.prefix+0xdd0010u+i*32u,setup.prefix+0x197594u+i*4u);
    }
    m.write8(0x8c217958u,static_cast<std::uint8_t>(setup.count));
    m.write16(0x8c27cb64u,setup.gate?0:2);m.write8(0x8c3599abu,setup.gate?0:1);
    m.write32(0x8c3599b8u,0x12345678u);m.write8(0x8c12b327u,0x12u);
}
static Result queue_run(const std::vector<unsigned char>& seed,const Ctx& initial,bool candidate,
                        const QueueSetup& setup,const IrqSetup* irq=nullptr) {
    dream::System system;system.interpret_all=true;auto& m=system.memory;
    dream::holly::G2Dma g2(system.sched,system.holly,m);
    m.map_mmio(dream::holly::G2Dma::kBase,dream::holly::G2Dma::kEnd,&g2);
    std::memcpy(m.ram(),seed.data(),seed.size());
    prepare_queue(m,setup);
    system.ctx=initial;system.install();
    Result result{};Audit audit(system,result);
    if(irq) {
        audit.backedge=irq->backedge;
        constexpr std::array<std::uint16_t,7> handler{0xe842u,0xf29du,0xe0feu,0x405au,0x0009u,0x002bu,0x0009u};
        for(unsigned i=0;i<handler.size();++i) m.write16(0x8c800600u+i*2u,handler[i]);
        if(irq->nonlocal) m.write16(0x8c800608u,irq->backedge?0x484eu:0x482au);
        system.ctx.vbr=0x8c800000u;system.ctx.sr=(irq->mask<<4)|(irq->blocked?dream::sh4::SR_BL:0u);
        system.ctx.next_event=irq->deadline;system.intc.ipra=static_cast<std::uint16_t>(irq->priority<<12);
        system.intc.set_pending(dream::sh4::Irq::Tmu0,irq->pending);
    }
    dream::sh4::set_hooks(&audit);
    calls_seen=&result.calls;
    queue_intervene=setup.intervene;queue_dispatcher_calls=0;
    dream::sh4::guest_call_hook=[](auto& c,auto& memory,auto target) {
        if(calls_seen) calls_seen->push_back({target,c});
        if(target==0x8c0a2060u && queue_intervene>=0 && queue_dispatcher_calls++==0)
            memory.write8(0x8c217958u,static_cast<std::uint8_t>(queue_intervene));
    };
    m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
    m.on_ram_read=[&](auto a,auto v,unsigned w){result.accesses.push_back({false,w,a,static_cast<std::uint32_t>(v),m.read_instruction_pc});};
    m.on_watch_write=[&](auto a,auto v,unsigned w){
        result.accesses.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u),m.write_instruction_pc});};
    auto advance=m.on_device_access;
    m.on_device_access=[&]{result.devices.push_back({system.ctx.cycles});advance();};
    try {
        if(candidate)
            kofxi::call_a029_register_body<uni_a029_08258c_regs,kofxi::a029_context_original_guest,true>(system.ctx,m);
        else event_original::fn_8c08258c(system.ctx,m);
    } catch(const dream::sh4::NonLocalReturn& transfer) {
        result.exit=transfer.pc;
    } catch(...) {calls_seen=nullptr;dream::sh4::guest_call_hook=nullptr;dream::sh4::set_hooks(nullptr);throw;}
    calls_seen=nullptr;dream::sh4::guest_call_hook=nullptr;m.on_ram_read={};m.on_watch_write={};
    dream::sh4::set_hooks(nullptr);
    check(!m.faults().total(),"queue memory fault");
    result.c=system.ctx;
    result.ram.assign(m.ram(),m.ram()+DcMemory::kRamSize);
    result.vram.assign(m.vram(),m.vram()+DcMemory::kVramSize);
    result.aram.assign(m.aram(),m.aram()+DcMemory::kAramSize);
    for(unsigned ch=0;ch<4;++ch) for(unsigned off=0;off<32;off+=4) result.g2[ch*8+off/4]=g2.reg(ch,off);
    result.scheduler_now=system.sched.now();result.interrupts=system.interrupts_delivered;
    result.irq_state={system.intc.ipra,m.intevt,system.intc.pending(dream::sh4::Irq::Tmu0)?1u:0u};
    result.g2_transfers=g2.transfers;result.g2_bytes=g2.bytes;
    return result;
}
// Number of real dispatcher entries, i.e. the queue's own call site, not the
// dispatcher's nested callees (which share the same observation hook).
static unsigned queue_outer_calls(const Result& r) {
    unsigned outer=0;
    for(const auto& call:r.calls) if(call.target==0x8c0a2060u && call.c.pr==0x8c0825bau) ++outer;
    return outer;
}
static unsigned queue_counter_reads(const Result& r) {
    return static_cast<unsigned>(std::count_if(r.accesses.begin(),r.accesses.end(),[](const Access& a){
        return !a.write && a.address==0x8c217958u && a.width==1u;}));
}
static void queue_probe(const std::vector<unsigned char>& seed) {
    unsigned cases=0,guards=0,dispatcher_calls=0,interventions=0,instruction_cases=0;
    const auto make_initial=[](std::uint32_t prefix,unsigned alignment) {
        Ctx c{};c.pc=0x8c08258cu;c.pr=0x8c00f000u;
        for(unsigned i=0;i<15;++i) c.r[i]=0x12345678u+i*0x10101u;
        c.r[4]=0xdeadbeefu;c.r[15]=prefix+0xe000u+alignment;
        c.cycles=(1ull<<33)+100u;c.next_event=~0ull;c.mach=0x12345678u;c.macl=0x87654321u;
        c.fpul=0x89abcdefu;c.fpscr=(prefix==0xac000000u?(1u<<20)|(1u<<21):0u)|alignment/2;
        for(unsigned i=0;i<16;++i) {c.fr[i]=dream::sh4::u2f(0x7fc00001u+i);c.xf[i]=dream::sh4::u2f(0x80000001u+i);}
        return c;
    };
    // Full byte counter domain: every counter value, both dispatcher gates, the
    // P1/P2 aliases and both stack alignments.
    for(unsigned gate=0;gate<2;++gate) for(unsigned alias=0;alias<2;++alias) for(unsigned alignment:{0u,2u})
    for(unsigned count=0;count<256;++count) {
        const auto prefix=alias?0xac000000u:0x8c000000u;
        const auto initial=make_initial(prefix,alignment);
        const QueueSetup setup{gate,count,prefix,-1};
        const auto reference=queue_run(seed,initial,false,setup);
        auto candidate=queue_run(seed,initial,true,setup);
        if(!same_state(reference,candidate)) std::fprintf(stderr,"QUEUE_STATE gate=%u alias=%u align=%u count=%u pc=%08x/%08x cycles=%llu/%llu\n",
            gate,alias,alignment,count,reference.c.pc,candidate.c.pc,
            static_cast<unsigned long long>(reference.c.cycles),static_cast<unsigned long long>(candidate.c.cycles));
        check(same_state(reference,candidate),"queue full CPU/cycles/RAM/VRAM/ARAM/G2/scheduler state");
        check(reference.accesses==candidate.accesses,"queue ordered accesses with PC");
        check(reference.devices==candidate.devices,"queue device-access cycle schedule");
        check(same_calls(reference.polls,candidate.polls),"queue poll contexts");
        if(!same_calls(reference.calls,candidate.calls))
            std::fprintf(stderr,"QUEUE_CALLS gate=%u alias=%u align=%u count=%u ref=%zu C=%zu\n",
                gate,alias,alignment,count,reference.calls.size(),candidate.calls.size());
        check(same_calls(reference.calls,candidate.calls),"queue dispatcher and callee contexts");
        const auto outer=queue_outer_calls(candidate);
        check(outer==queue_outer_calls(reference),"queue dispatcher entry count");
        check(outer==count,"queue dispatcher entries match the counter");
        check(queue_counter_reads(candidate)==outer+1u,"queue counter rereads");
        unsigned seen=0;
        for(const auto& call:candidate.calls) if(call.target==0x8c0a2060u && call.c.pr==0x8c0825bau) {
            check(call.c.r[4]==(0xabcd0f00u|seen) && call.c.r[5]==prefix+0x197594u+seen*4u &&
                  call.c.r[15]==initial.r[15]-16u,"queue dispatcher order/ABI");
            ++seen;
        }
        check(reference.c.r[0]==0 && reference.c.pr==initial.pr,"queue return ABI");
        check(candidate.c.r[15]==initial.r[15] && candidate.ram[0x217958u]==0,"queue SP restore and counter cleanup");
        dispatcher_calls+=outer;
        // Whole-instruction run of the same composition for the counter domain.
        DcMemory im;std::memcpy(im.ram(),seed.data(),seed.size());prepare_queue(im,setup);
        im.watch_lo=0x0c000000u;im.watch_hi=0x0d000000u;
        std::vector<Access> itrace;
        im.on_ram_read=[&](auto a,auto v,unsigned w){itrace.push_back({false,w,a,static_cast<std::uint32_t>(v),im.read_instruction_pc});};
        im.on_watch_write=[&](auto a,auto v,unsigned w){itrace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u),im.write_instruction_pc});};
        auto instructions=initial;dream::devinterp::Options options;options.call_translated=false;options.max_instructions=4000000u;
        check(dream::devinterp::run(instructions,im,initial.pr,options)==dream::devinterp::Stop::Returned,"queue whole instructions return");
        im.on_ram_read={};im.on_watch_write={};
        check(instructions.pc==0x8c0825d8u && !im.faults().total(),"queue instruction RTS/fault");
        instructions.pc=reference.c.pc;
        if(std::memcmp(&instructions,&reference.c,sizeof(Ctx))) std::fprintf(stderr,"QUEUE_INSTR gate=%u alias=%u align=%u count=%u cycles=%llu/%llu\n",
            gate,alias,alignment,count,static_cast<unsigned long long>(reference.c.cycles),static_cast<unsigned long long>(instructions.cycles));
        check(!std::memcmp(&instructions,&reference.c,sizeof(Ctx)),"queue instructions CPU/cycles");
        check(!std::memcmp(im.ram(),reference.ram.data(),reference.ram.size()),"queue instructions RAM");
        ++instruction_cases;
        auto bad=candidate.c;bad.cycles^=1;check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"queue cycle guard");++guards;
        bad=candidate.c;bad.fpul^=1;check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"queue FPUL guard");++guards;
        bad=candidate.c;bad.r[15]^=4;check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"queue SP guard");++guards;
        for(auto at:{(initial.r[15]-8u)&0xffffffu,0x217958u}) {
            candidate.ram[at]^=1;check(candidate.ram!=reference.ram,"queue full RAM guard");candidate.ram[at]^=1;++guards;
        }
        auto accesses=candidate.accesses;check(!accesses.empty(),"queue empty access trace");accesses[0].value^=1;
        check(accesses!=reference.accesses,"queue access guard");++guards;
        if(!candidate.calls.empty()) {auto calls=candidate.calls;calls[0].c.r[15]^=4;
            check(!same_calls(reference.calls,calls),"queue callee context guard");++guards;}
        ++cases;
    }
    // Counter intervention: the counter is rewritten at the first real
    // dispatcher entry, so the loop's later comparisons observe it.
    for(unsigned gate=0;gate<2;++gate) for(unsigned alias=0;alias<2;++alias) for(unsigned alignment:{0u,2u})
    for(auto count:{0u,1u,2u,127u,128u,255u}) for(unsigned change:{0u,3u}) {
        const auto prefix=alias?0xac000000u:0x8c000000u;
        const auto initial=make_initial(prefix,alignment);
        const QueueSetup setup{gate,count,prefix,static_cast<int>(change)};
        const auto reference=queue_run(seed,initial,false,setup);
        const auto candidate=queue_run(seed,initial,true,setup);
        check(same_state(reference,candidate) && reference.accesses==candidate.accesses &&
              reference.devices==candidate.devices && same_calls(reference.polls,candidate.polls) &&
              same_calls(reference.calls,candidate.calls),"queue intervention differential");
        const auto outer=queue_outer_calls(candidate);
        const auto wanted=count==0?0u:(change==0?1u:3u);
        check(outer==wanted,"queue intervened dispatcher entries");
        check(queue_counter_reads(candidate)==outer+1u,"queue intervened counter rereads");
        dispatcher_calls+=outer;if(outer) ++interventions;
        ++cases;
    }
    // Real IRQ deliveries through the composition: the queue's own polls and the
    // nested dispatcher polls both reach the scheduler while the bodies run.
    unsigned irq_cases=0,irq_deliveries=0,irq_exits=0;
    for(unsigned priority:{0u,7u,15u}) for(unsigned mask:{0u,7u,15u}) for(bool blocked:{false,true})
    for(bool pending:{false,true}) for(auto deadline:{~0ull,0ull,33ull,100ull}) for(bool nonlocal:{false,true}) {
        const auto prefix=0x8c000000u;
        auto initial=make_initial(prefix,0u);initial.cycles=32;
        initial.fr[2]=dream::sh4::u2f(0x3f000001u);
        const QueueSetup setup{0,3,prefix,-1};
        const IrqSetup irq{priority,mask,blocked,pending,nonlocal,deadline,false};
        const auto a=queue_run(seed,initial,false,setup,&irq),b=queue_run(seed,initial,true,setup,&irq);
        check(same_state(a,b) && same_calls(a.polls,b.polls) && same_calls(a.calls,b.calls) &&
              a.accesses==b.accesses && a.devices==b.devices,"queue IRQ differential");
        check(a.rtes==a.interrupts && a.exit==b.exit,"queue IRQ delivery/RTE coverage");
        irq_deliveries+=static_cast<unsigned>(a.interrupts);irq_exits+=a.exit!=0;++irq_cases;++cases;
    }
    check(irq_deliveries>0 && irq_exits>0,"queue IRQ sub-domain actually delivers and exits");
    std::printf("PASS dispatcher_queue_composition=%u guards=%u dispatcher_entries=%u counter_interventions=%u instruction_crosschecked=%u irq_cases=%u irq_deliveries=%u nonlocal_exits=%u "
        "gates_P1_P2_alignment=1 byte_counts=0..255 full_ctx_cycles=1 full_ram=16777216 ordered_accesses_PC=1 callee_contexts=1 poll_contexts=1 device_cycles=1 "
        "C_queue_C_dispatcher_composed=1 original_nested_callees=1 runtime_registered=0 independent_CPU=0 temporal_acceptance=0\n",
        cases,guards,dispatcher_calls,interventions,instruction_cases,irq_cases,irq_deliveries,irq_exits);
}
// ---------------------------------------------------------------------------
// 0C3B34 resource handler: its ten original callees with a real TMU0 interrupt
// delivered at each reachable call site. The emitted reference is the compiled
// ROM unit (fixtures/uni_a029_0c3b34_original.inc); the candidate is the
// register transcription. Both invoke the same original callee wrappers, so
// the poll/IRQ structure is identical and the comparison is per-site.
extern "C" {
#include "../../decomp/kofxi/src/uni_resource_regs.c"
}
namespace {
struct C3Access {bool write;unsigned width;std::uint32_t address,value;bool operator==(const C3Access&) const=default;};
struct C3Call {std::uint32_t target;Ctx c;};
static std::uint32_t c3_active_callee=0;
static std::uint32_t c3_site_target=0,c3_site_pc=0;
static bool c3_site_armed=false;
static dream::System* c3_system=nullptr;
static std::vector<C3Call>* c3_calls=nullptr;
static void c3_original_callee(Ctx& c,dream::Memory& m,std::uint32_t target) {
    const auto previous=c3_active_callee;c3_active_callee=target;
    const auto ret=c.pr;c.pc=target;
    dream::devinterp::Options options;options.call_translated=false;
    options.max_instructions=4000000;options.catch_nonlocal=true;
    check(dream::devinterp::run(c,m,ret,options)==dream::devinterp::Stop::Returned,
          "0C3B34 original callee did not return");
    c3_active_callee=previous;
}
#define C3_CALLEE(a) static void fn_##a(Ctx& c,dream::Memory& m){c3_original_callee(c,m,0x##a##u);}
C3_CALLEE(8c0825e4) C3_CALLEE(8c08d170) C3_CALLEE(8c0939b0) C3_CALLEE(8c0a2060)
C3_CALLEE(8c0b16d4) C3_CALLEE(8c0b1788) C3_CALLEE(8c0bca62) C3_CALLEE(8c0bf2b8)
C3_CALLEE(8c0bf808) C3_CALLEE(8c0c62d6)
#undef C3_CALLEE
#include "fixtures/uni_a029_0c3b34_original.inc"
static dream::sh4::GuestFn c3_callee_fn(std::uint32_t target) {
    switch(target) {
#define C3_TARGET(a) case 0x##a##u: return &fn_##a;
        C3_TARGET(8c0825e4) C3_TARGET(8c08d170) C3_TARGET(8c0939b0) C3_TARGET(8c0a2060)
        C3_TARGET(8c0b16d4) C3_TARGET(8c0b1788) C3_TARGET(8c0bca62) C3_TARGET(8c0bf2b8)
        C3_TARGET(8c0bf808) C3_TARGET(8c0c62d6)
#undef C3_TARGET
        default: return nullptr;
    }
}
static void c3_arm_timer(dream::System& system) {
    // Same deterministic underflow the dispatcher probes use: TCNT0=0 counts down
    // at CPU/16, so the timer is pending 16 cycles after arming.
    system.tmu.write(0xffd80008u,0xffffffffu,4);
    system.tmu.write(0xffd8000cu,0,4);
    system.tmu.write(0xffd80010u,0x20u,2);
    system.tmu.write(0xffd80004u,1,1);
}
struct C3Result {
    Ctx c;std::vector<unsigned char> ram,vram,aram;
    std::vector<C3Access> accesses;std::vector<C3Call> calls,polls;
    std::vector<DeviceAccess> devices;
    std::array<std::uint32_t,3> irq_state{};
    std::uint64_t scheduler_now=0,interrupts=0;
    unsigned rtes=0,deliveries=0;
    std::vector<std::uint32_t> delivery_in,delivery_pc;
    std::uint32_t exit=0;
};
struct C3Audit final:dream::sh4::Hooks {
    dream::System& system;C3Result& result;
    C3Audit(dream::System& s,C3Result& r):system(s),result(r) {}
    void on_poll(Ctx& c,dream::Memory& m) override {
        const auto delivered=system.interrupts_delivered;
        result.polls.push_back({c.pc,c});system.on_poll(c,m);
        if(system.interrupts_delivered!=delivered) {
            ++result.deliveries;result.delivery_in.push_back(c3_active_callee);
            result.delivery_pc.push_back(c.pc);
        }
    }
    void on_rte(Ctx& c,dream::Memory& m) override {
        check(c.r[8]==0x42u && c.fpul==0xfffffffeu &&
              dream::sh4::f2u(c.fr[2])==0x3f800000u,"0C3B34 IRQ handler witnesses");
        ++result.rtes;
        system.intc.set_pending(dream::sh4::Irq::Tmu0,false);system.on_rte(c,m);
    }
    void on_trapa(Ctx& c,dream::Memory& m,std::uint32_t n) override {system.on_trapa(c,m,n);}
    void on_untranslated(Ctx& c,dream::Memory& m,std::uint32_t t) override {system.on_untranslated(c,m,t);}
    bool in_exception_frame() const noexcept override {return system.in_exception_frame();}
};
static void c3_candidate_entry(Ctx& c,dream::Memory& m) {
    const auto entry_pr=c.pr;
    kofxi::ExtraFpuBridge b{c,m};b.pull();b.regs.integer.pc=c.pc;
    UniExtraFpuCalls calls{};calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
        auto& bridge=*static_cast<kofxi::ExtraFpuBridge*>(opaque);bridge.publish();
        if(bridge.live.cycles>=bridge.live.next_event) {
            bridge.live.pc=pc;dream::sh4::deliver_irq(bridge.live,bridge.memory);
        }
        bridge.pull();
    };
    calls.invoke=[](void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
        auto& bridge=*static_cast<kofxi::ExtraFpuBridge*>(opaque);
        bridge.publish();bridge.live.pc=regs->integer.pc;
        const auto fn=c3_callee_fn(target);check(fn!=nullptr,"unlisted 0C3B34 callee");
        dream::sh4::call_guest_direct(bridge.live,bridge.memory,target,fn);
        bridge.pull();regs->integer.pc=bridge.live.pr;
    };
    const UniExtraMemory memory{&b,kofxi::ExtraFpuBridge::read,kofxi::ExtraFpuBridge::write,
        kofxi::ExtraFpuBridge::write_plain,kofxi::ExtraFpuBridge::read_plain,kofxi::ExtraFpuBridge::read_fast};
    uni_a029_0c3b34_regs(&b.regs,&calls,&memory);b.publish();
    if(c.pr!=entry_pr) dream::sh4::nonlocal_return(c,m,c.pr);
}
static C3Result c3_run(const std::vector<unsigned char>& seed,const Ctx& initial,bool candidate,
                       bool entry_irq,std::uint32_t site_target,std::uint32_t site_pc,bool exhaust) {
    dream::System system;system.interpret_all=true;auto& m=system.memory;
    dream::holly::G2Dma g2(system.sched,system.holly,m);
    m.map_mmio(dream::holly::G2Dma::kBase,dream::holly::G2Dma::kEnd,&g2);
    std::memcpy(m.ram(),seed.data(),seed.size());
    // Fixture identity: the a23fe call snapshot still holds the original entry
    // instruction of 0C3B34 and of each of its ten callees, and the captured
    // context word this probe redirects. Any other snapshot is rejected.
    constexpr std::array<std::pair<std::uint32_t,std::uint16_t>,11> entries{{
        {0x8c0c3b34u,0x2f86u},{0x8c0bf2b8u,0x7ff4u},{0x8c0b16d4u,0x4f22u},
        {0x8c0825e4u,0x7ff8u},{0x8c0bca62u,0x7ffcu},{0x8c0939b0u,0x4f22u},
        {0x8c08d170u,0x7ff0u},{0x8c0bf808u,0x4f22u},{0x8c0b1788u,0x4f22u},
        {0x8c0a2060u,0x2f86u},{0x8c0c62d6u,0x7ff4u}}};
    for(const auto& entry:entries)
        check(m.read16(entry.first)==entry.second,"0C3B34 fixture entry bytes differ from ROM");
    check(m.read32(0x8c19fed8u+0x10u)==0x025a0290u,"0C3B34 fixture captured context differs");
    // Fixture seeds, identical on both sides: the actor reached through the
    // captured context is redirected to a private RAM block, and the task pool
    // is exhausted to reach the second-effect failure path (0B1788).
    m.write32(initial.r[5]+0x10u,0x8c1b0000u);
    m.write8(0x8c1b008cu,3u);
    if(exhaust) {
        const auto index=m.read16(0x8c193444u);
        check(index<256u,"0C3B34 fixture task pool already exhausted");
        const auto task=m.read32(0x8c193044u+index*4u);
        check(task!=0u,"0C3B34 fixture free task pointer is null");
        m.write32(0x8c193044u+255u*4u,task);
        m.write16(0x8c193444u,255u);
    }
    constexpr std::array<std::uint16_t,7> handler{0xe842u,0xf29du,0xe0feu,0x405au,0x0009u,0x002bu,0x0009u};
    for(unsigned i=0;i<handler.size();++i) m.write16(0x8c800600u+i*2u,handler[i]);
    system.ctx=initial;system.install();
    system.ctx.vbr=0x8c800000u;system.ctx.sr=0u;
    system.ctx.next_event=entry_irq?initial.cycles:~0ull;
    system.intc.ipra=0xF000u;
    if(entry_irq) c3_arm_timer(system);
    C3Result result;C3Audit audit(system,result);
    c3_system=&system;c3_active_callee=0;c3_site_target=entry_irq?0u:site_target;
    c3_site_pc=site_pc;c3_site_armed=false;c3_calls=&result.calls;
    dream::sh4::set_hooks(&audit);
    dream::sh4::guest_call_hook=[](Ctx& c,dream::Memory&,std::uint32_t target) {
        if(c3_calls) c3_calls->push_back({target,c});
        if(c3_site_target && target==c3_site_target && c.pc==c3_site_pc && !c3_site_armed) {
            check(c3_system!=nullptr,"0C3B34 injection without a system");
            c3_site_armed=true;c3_arm_timer(*c3_system);c.next_event=c.cycles;
        }
    };
    m.set_fast_main_ram(nullptr);
    m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
    m.on_ram_read=[&](auto a,auto v,unsigned w){
        result.accesses.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
    m.on_watch_write=[&](auto a,auto v,unsigned w){
        result.accesses.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
    auto advance=m.on_device_access;
    m.on_device_access=[&]{result.devices.push_back({system.ctx.cycles});advance();};
    try {
        if(candidate) c3_candidate_entry(system.ctx,m);
        else resource_original::fn_8c0c3b34(system.ctx,m);
    } catch(const dream::sh4::NonLocalReturn& transfer) {result.exit=transfer.pc;}
    c3_calls=nullptr;dream::sh4::guest_call_hook=nullptr;
    m.on_ram_read={};m.on_watch_write={};m.on_device_access=advance;
    dream::sh4::set_hooks(nullptr);c3_system=nullptr;
    check(!m.faults().total(),"0C3B34 run touched an unmapped address");
    result.c=system.ctx;
    result.ram.assign(m.ram(),m.ram()+DcMemory::kRamSize);
    result.vram.assign(m.vram(),m.vram()+DcMemory::kVramSize);
    result.aram.assign(m.aram(),m.aram()+DcMemory::kAramSize);
    result.scheduler_now=system.sched.now();result.interrupts=system.interrupts_delivered;
    result.irq_state={system.intc.ipra,m.intevt,system.intc.pending(dream::sh4::Irq::Tmu0)?1u:0u};
    return result;
}
static bool c3_same_state(const C3Result& a,const C3Result& b) {
    return !std::memcmp(&a.c,&b.c,sizeof(Ctx)) && a.ram==b.ram && a.vram==b.vram &&
        a.aram==b.aram && a.scheduler_now==b.scheduler_now && a.interrupts==b.interrupts &&
        a.rtes==b.rtes && a.deliveries==b.deliveries && a.exit==b.exit && a.irq_state==b.irq_state;
}
static bool c3_same_calls(const std::vector<C3Call>& a,const std::vector<C3Call>& b) {
    if(a.size()!=b.size()) return false;
    for(std::size_t i=0;i<a.size();++i)
        if(a[i].target!=b[i].target || std::memcmp(&a[i].c,&b[i].c,sizeof(Ctx))) return false;
    return true;
}
struct C3Path {const char* name;unsigned selector;bool exhaust;};
struct C3Site {std::uint32_t pc,target;};
static void c3b34_irq_probe(const std::vector<unsigned char>& seed) {
    constexpr std::array<C3Site,18> sites{{
        {0x8c0c3bbau,0x8c0bf2b8u},{0x8c0c3bdeu,0x8c0b16d4u},{0x8c0c3c0au,0x8c0825e4u},
        {0x8c0c3c30u,0x8c0bca62u},{0x8c0c3c40u,0x8c0939b0u},{0x8c0c3c5cu,0x8c0825e4u},
        {0x8c0c3d12u,0x8c08d170u},{0x8c0c3d38u,0x8c0b16d4u},{0x8c0c3d64u,0x8c0825e4u},
        {0x8c0c3d8cu,0x8c0bca62u},{0x8c0c3d9cu,0x8c0939b0u},{0x8c0c3dbau,0x8c0825e4u},
        {0x8c0c3e6eu,0x8c08d170u},{0x8c0c3e78u,0x8c0bf808u},{0x8c0c3e84u,0x8c0b1788u},
        {0x8c0c3eb0u,0x8c0a2060u},{0x8c0c3ec0u,0x8c0c62d6u},{0x8c0c3ed0u,0x8c0c62d6u}}};
    constexpr std::array<C3Path,3> paths{{
        {"success",0u,false},{"success-sel74",74u,false},{"second-failed",0u,true}}};
    constexpr std::array<std::uint32_t,10> callees{{
        0x8c0bf2b8u,0x8c0b16d4u,0x8c0825e4u,0x8c0bca62u,0x8c0939b0u,
        0x8c08d170u,0x8c0bf808u,0x8c0b1788u,0x8c0a2060u,0x8c0c62d6u}};
    std::array<unsigned,10> reached{},site_cases{},inside{};
    unsigned cases=0,guards=0,irq_total=0,rtes_total=0,entry_cases=0,entry_deliveries=0;
    for(const auto& path:paths) {
        Ctx c{};c.pc=0x8c0c3b34u;c.pr=0x8c00f000u;c.r[15]=0x8c00e000u;
        c.r[4]=0x1100u|path.selector;c.r[5]=0x8c19fed8u;c.r[6]=0x8c00df00u;
        c.cycles=32;c.next_event=~0ull;c.fpscr=0x00040000u;c.r[8]=0x12345678u;
        for(unsigned i=0;i<16;++i) {c.fr[i]=dream::sh4::u2f(0x3f000001u+i);c.xf[i]=dream::sh4::u2f(0xbf000001u+i);}
        // Baseline: same traversal without an interrupt.
        const auto baseline=c3_run(seed,c,false,false,0,0,path.exhaust);
        const auto base_candidate=c3_run(seed,c,true,false,0,0,path.exhaust);
        check(c3_same_state(baseline,base_candidate) && baseline.accesses==base_candidate.accesses &&
              baseline.devices==base_candidate.devices && c3_same_calls(baseline.polls,base_candidate.polls) &&
              c3_same_calls(baseline.calls,base_candidate.calls),"0C3B34 no-IRQ differential");
        for(const auto& call:baseline.calls) for(unsigned i=0;i<callees.size();++i)
            if(call.target==callees[i]) ++reached[i];
        // Entry poll of 0C3B34 itself.
        const auto entry=c3_run(seed,c,false,true,0,0,path.exhaust);
        const auto entry_candidate=c3_run(seed,c,true,true,0,0,path.exhaust);
        check(c3_same_state(entry,entry_candidate) && entry.accesses==entry_candidate.accesses &&
              entry.devices==entry_candidate.devices && c3_same_calls(entry.polls,entry_candidate.polls) &&
              c3_same_calls(entry.calls,entry_candidate.calls),"0C3B34 entry IRQ differential");
        check(entry.deliveries==1u && entry.rtes==1u && entry.irq_state[1]==0x400u &&
              entry.irq_state[2]==0u && entry.c.fpscr==c.fpscr,"0C3B34 entry IRQ delivery/FPSCR");
        ++entry_cases;entry_deliveries+=entry.deliveries;irq_total+=entry.deliveries;rtes_total+=entry.rtes;++cases;
        // One real TMU0 interrupt armed at each call site reached by this path.
        for(unsigned s=0;s<sites.size();++s) {
            const bool present=std::any_of(baseline.calls.begin(),baseline.calls.end(),
                [&](const C3Call& call){return call.target==sites[s].target && call.c.pc==sites[s].pc;});
            if(!present) continue;
            const auto expected=c3_run(seed,c,false,false,sites[s].target,sites[s].pc,path.exhaust);
            const auto actual=c3_run(seed,c,true,false,sites[s].target,sites[s].pc,path.exhaust);
            check(c3_same_state(expected,actual) && expected.accesses==actual.accesses &&
                  expected.devices==actual.devices && c3_same_calls(expected.polls,actual.polls) &&
                  c3_same_calls(expected.calls,actual.calls),
                  "0C3B34 per-site IRQ full Ctx/RAM/accesses/devices/polls/calls");
            check(expected.deliveries==1u && expected.rtes==1u &&
                  expected.irq_state[1]==0x400u && expected.irq_state[2]==0u &&
                  expected.c.fpscr==c.fpscr,"0C3B34 per-site IRQ delivery/RTE/FPSCR");
            const bool in_target=expected.delivery_in.size()==1u &&
                expected.delivery_in[0]==sites[s].target;
            unsigned idx=0;while(idx<callees.size() && callees[idx]!=sites[s].target) ++idx;
            check(idx<callees.size(),"0C3B34 listed callee");
            ++site_cases[idx];if(in_target) ++inside[idx];
            irq_total+=expected.deliveries;rtes_total+=expected.rtes;
            std::printf("PASS c3b34_irq path=%s site=%08x target=%08x delivery_in=%08x delivery_pc=%08x irqs=%u rtes=%u polls=%zu calls=%zu accesses=%zu fpscr=%08x\n",
                path.name,sites[s].pc,sites[s].target,expected.delivery_in[0],
                expected.delivery_pc[0],expected.deliveries,expected.rtes,expected.polls.size(),
                expected.calls.size(),expected.accesses.size(),expected.c.fpscr);
            ++cases;
            // Negative controls: cycle, FPSCR and one callee context.
            auto bad=actual.c;bad.cycles^=1u;
            check(std::memcmp(&bad,&expected.c,sizeof(Ctx)),"0C3B34 cycle guard");++guards;
            bad=actual.c;bad.fpscr^=1u;
            check(std::memcmp(&bad,&expected.c,sizeof(Ctx)),"0C3B34 FPSCR guard");++guards;
            if(!actual.calls.empty()) {
                auto calls=actual.calls;calls[0].c.r[15]^=4u;
                check(!c3_same_calls(expected.calls,calls),"0C3B34 callee context guard");++guards;
            }
            auto accesses=actual.accesses;
            if(!accesses.empty()) {accesses[0].value^=1u;
                check(accesses!=expected.accesses,"0C3B34 access guard");++guards;}
        }
    }
    std::printf("PASS c3b34_irq_cases=%u paths=3 sites=18 entry_irq_cases=%u entry_deliveries=%u irqs=%u rtes=%u guards=%u "
        "full_Ctx_16MiB_RAM_ordered_accesses_calls_polls_device_cycles_fpscr=1 real_TMU0_underflow=1 injected_at=callee_call_sites runtime_registered=0 natural_reachability=0\n",
        cases,entry_cases,entry_deliveries,irq_total,rtes_total,guards);
    for(unsigned i=0;i<callees.size();++i)
        std::printf("C3_CALLEE target=%08x reached=%u injected_sites=%u irq_inside=%u\n",
            callees[i],reached[i],site_cases[i],inside[i]);
}
} // namespace
// ---------------------------------------------------------------------------
// Natural-entry differential: a real guest call to 0x8C0A2060 captured by the
// UNI probe (call-8c0a2060-<caller>-<n>.ram/.cpu.bin) with KOFXI_C_FUNCS=none.
// The captured RAM is copied byte-for-byte and the captured Ctx is rewritten
// only in `pc` (the call target) and `next_event` (IRQ off), exactly like the
// other natural verifiers. Both bodies then execute the captured call and must
// leave the same Ctx, 16 MiB RAM, ordered accesses, device-access cycle stream,
// poll contexts, guest-call contexts and scheduler clock.
static void natural_probe(const std::vector<unsigned char>& seed,const char* cpu_path,bool with_irq) {
    const auto raw=read_bytes(cpu_path);
    check(raw.size()==sizeof(Ctx),"natural CPU context must be a complete Ctx");
    Ctx initial{};std::memcpy(&initial,raw.data(),sizeof initial);
    check(seed[0x000a2060u]==0x86u && seed[0x000a2061u]==0x2fu &&
          seed[0x000a2062u]==0x22u && seed[0x000a2063u]==0x4fu,
          "natural fixture dispatcher entry bytes do not match the ROM body");
    // Reject anything that is not a captured guest call: the probe stores the
    // call-site PC in `pc`, the return address in `pr` and the caller frame in SP.
    check(initial.pc!=0u && initial.pc!=0x8c0a2060u && (initial.pc&0x1c000000u)==0x0c000000u,
          "natural fixture caller PC is not guest code");
    check((initial.pr&0x1c000000u)==0x0c000000u,
          "natural fixture PR is not a guest return address");
    check((initial.r[15]&0x1c000000u)==0x0c000000u,
          "natural fixture SP is not guest RAM");
    const std::uint32_t caller=initial.pc;
    const std::uint32_t return_pc=initial.pr;
    initial.pc=0x8c0a2060u;initial.next_event=~std::uint64_t{0};
    // Same harness contract as the synthetic IRQ probes: a prefixed pending
    // source whose deadline is the first poll. No timer tick is fabricated.
    const IrqSetup setup{15,0,false,true,false,initial.cycles};
    natural_window=true;
    const auto emitted=run(seed,initial,0,0,with_irq?&setup:nullptr,true);
    const auto recovered=run(seed,initial,1,0,with_irq?&setup:nullptr,true);
    natural_window=false;
    const bool same_ctx=!std::memcmp(&emitted.c,&recovered.c,sizeof(Ctx));
    const bool same_ram=emitted.ram==recovered.ram;
    const bool same_accesses=emitted.accesses==recovered.accesses;
    const bool same_calls_v=same_calls(emitted.calls,recovered.calls);
    const bool same_polls=same_calls(emitted.polls,recovered.polls);
    const bool same_devices=emitted.devices==recovered.devices;
    const bool same_clock=same_state(emitted,recovered) && emitted.scheduler_now==recovered.scheduler_now;
    const bool same_vram=emitted.vram==recovered.vram,same_aram=emitted.aram==recovered.aram;
    const bool same_g2=emitted.g2==recovered.g2;
    const bool same_irq=emitted.irq_state==recovered.irq_state &&
        emitted.interrupts==recovered.interrupts && emitted.rtes==recovered.rtes && emitted.exit==recovered.exit;
    if(!same_ctx) {
        for(unsigned i=0;i<16;++i) if(emitted.c.r[i]!=recovered.c.r[i])
            std::fprintf(stderr,"natural r%u emitted=%08x C=%08x\n",i,emitted.c.r[i],recovered.c.r[i]);
        std::fprintf(stderr,"natural cycles emitted=%llu C=%llu pc emitted=%08x C=%08x sr emitted=%08x C=%08x fpul emitted=%08x C=%08x next_event emitted=%llu C=%llu\n",
            static_cast<unsigned long long>(emitted.c.cycles),static_cast<unsigned long long>(recovered.c.cycles),
            emitted.c.pc,recovered.c.pc,emitted.c.sr,recovered.c.sr,emitted.c.fpul,recovered.c.fpul,
            static_cast<unsigned long long>(emitted.c.next_event),static_cast<unsigned long long>(recovered.c.next_event));
    }
    if(!same_accesses) {
        const auto n=std::min(emitted.accesses.size(),recovered.accesses.size());
        for(std::size_t i=0;i<n;++i) if(!(emitted.accesses[i]==recovered.accesses[i])) {
            std::fprintf(stderr,"natural access %zu emitted=%d/%u/%08x/%08x/pc%08x C=%d/%u/%08x/%08x/pc%08x\n",i,
                emitted.accesses[i].write,emitted.accesses[i].width,emitted.accesses[i].address,
                emitted.accesses[i].value,emitted.accesses[i].pc,
                recovered.accesses[i].write,recovered.accesses[i].width,recovered.accesses[i].address,
                recovered.accesses[i].value,recovered.accesses[i].pc);
            break;
        }
        std::fprintf(stderr,"natural access counts emitted=%zu C=%zu\n",emitted.accesses.size(),recovered.accesses.size());
    }
    if(!same_calls_v) {
        std::fprintf(stderr,"natural calls emitted=%zu C=%zu\n",emitted.calls.size(),recovered.calls.size());
        const auto n=std::min(emitted.calls.size(),recovered.calls.size());
        for(std::size_t i=0;i<n;++i) if(emitted.calls[i].target!=recovered.calls[i].target ||
            std::memcmp(&emitted.calls[i].c,&recovered.calls[i].c,sizeof(Ctx))) {
            std::fprintf(stderr,"natural call %zu target emitted=%08x C=%08x pr emitted=%08x C=%08x sp emitted=%08x C=%08x\n",i,
                emitted.calls[i].target,recovered.calls[i].target,emitted.calls[i].c.pr,recovered.calls[i].c.pr,
                emitted.calls[i].c.r[15],recovered.calls[i].c.r[15]);
            break;
        }
    }
    if(!same_polls) {
        const auto n=std::min(emitted.polls.size(),recovered.polls.size());
        std::fprintf(stderr,"natural polls emitted=%zu C=%zu\n",emitted.polls.size(),recovered.polls.size());
        for(std::size_t i=0;i<n;++i) if(emitted.polls[i].target!=recovered.polls[i].target ||
            std::memcmp(&emitted.polls[i].c,&recovered.polls[i].c,sizeof(Ctx))) {
            std::fprintf(stderr,"natural poll %zu pc emitted=%08x C=%08x cycles emitted=%llu C=%llu\n",i,
                emitted.polls[i].target,recovered.polls[i].target,
                static_cast<unsigned long long>(emitted.polls[i].c.cycles),
                static_cast<unsigned long long>(recovered.polls[i].c.cycles));
            break;
        }
    }
    if(!same_ram) std::fprintf(stderr,"natural RAM differs\n");
    if(!same_vram|!same_aram|!same_g2) std::fprintf(stderr,"natural VRAM=%d ARAM=%d G2=%d\n",same_vram,same_aram,same_g2);
    if(!same_irq) std::fprintf(stderr,"natural IRQ state/exit differs emitted irqs=%llu rtes=%u exit=%08x C irqs=%llu rtes=%u exit=%08x\n",
        static_cast<unsigned long long>(emitted.interrupts),emitted.rtes,emitted.exit,
        static_cast<unsigned long long>(recovered.interrupts),recovered.rtes,recovered.exit);
    // Negative controls: each mutation of the recovered side must be detected.
    unsigned guards=0;
    auto bad=recovered.c;bad.cycles^=1u;if(std::memcmp(&bad,&emitted.c,sizeof(Ctx))) ++guards;
    bad=recovered.c;bad.fpul^=1u;if(std::memcmp(&bad,&emitted.c,sizeof(Ctx))) ++guards;
    bad=recovered.c;bad.r[15]^=4u;if(std::memcmp(&bad,&emitted.c,sizeof(Ctx))) ++guards;
    auto ram=recovered.ram;if(!ram.empty()) {ram[recovered.c.r[15]&0xffffffu]^=1u;
        if(ram!=emitted.ram) ++guards;}
    if(!recovered.accesses.empty()) {auto accesses=recovered.accesses;accesses[0].value^=1u;
        if(accesses!=emitted.accesses) ++guards;}
    if(!recovered.calls.empty()) {auto calls=recovered.calls;calls[0].c.r[15]^=4u;
        if(!same_calls(emitted.calls,calls)) ++guards;}
    if(!recovered.devices.empty()) {auto devices=recovered.devices;devices[0].cycles^=1u;
        if(devices!=emitted.devices) ++guards;}
    if(!recovered.polls.empty()) {auto polls=recovered.polls;polls[0].c.cycles^=1u;
        if(!same_calls(emitted.polls,polls)) ++guards;}
    auto clock=recovered.scheduler_now^1u;if(clock!=emitted.scheduler_now) ++guards;
    const bool pass=same_ctx && same_ram && same_accesses && same_calls_v && same_polls &&
        same_devices && same_clock && same_vram && same_aram && same_g2 && same_irq && guards>=2;
    std::printf("%s NATURAL_%s ctx=%d ram=%d accesses=%d calls=%d cycles=%d polls=%d devices=%d amem=%d scheduler=%d irq=%d "
        "caller=%08x pr=%08x entry=8c0a2060 ram_bytes=%zu accesses_observed=%zu calls_observed=%zu polls_observed=%zu "
        "irqs=%llu rtes=%u guards=%u frames_after_entry_cycles=%llu runtime_registered=0 independent_CPU=0\n",
        pass?"PASS":"FAIL",with_irq?"IRQ_0A2060":"0A2060",same_ctx,same_ram,same_accesses,same_calls_v,
        same_ctx,same_polls,same_devices,(same_vram&&same_aram&&same_g2)?1:0,same_clock,
        (same_irq&&(!with_irq||(emitted.interrupts>0&&emitted.rtes==emitted.interrupts)))?1:0,
        caller,return_pc,
        seed.size(),emitted.accesses.size(),emitted.calls.size(),emitted.polls.size(),
        static_cast<unsigned long long>(emitted.interrupts),emitted.rtes,guards,
        static_cast<unsigned long long>(emitted.c.cycles-initial.cycles));
    check(pass,"natural 0A2060 emitted/C differential");
    if(with_irq) {
        check(emitted.interrupts>0 && emitted.rtes==emitted.interrupts,"natural IRQ delivery/RTE");
        check(emitted.irq_state[1]==0x400u && emitted.irq_state[2]==0u,"natural IRQ INTEVT/pending");
    }
}
int main(int argc,char** argv) try {
    const bool natural_one=argc==4 && (std::strcmp(argv[2],"--natural")==0 || std::strcmp(argv[2],"--natural-irq")==0);
    const bool natural_pair=argc==5 && std::strcmp(argv[2],"--natural")==0;
    const bool natural_irq_pair=argc==6 && std::strcmp(argv[2],"--natural-irq")==0;
    check(argc==2 || (argc==3 && (std::strcmp(argv[2],"--irq")==0 || std::strcmp(argv[2],"--ops")==0 || std::strcmp(argv[2],"--holly")==0 || std::strcmp(argv[2],"--fpu")==0 || std::strcmp(argv[2],"--backedge")==0 || std::strcmp(argv[2],"--irq-polls")==0 || std::strcmp(argv[2],"--queue")==0 || std::strcmp(argv[2],"--c3b34-irq")==0)) ||
          natural_one || natural_pair || natural_irq_pair ||
          (argc==7 && std::strcmp(argv[2],"--captured-entry-cpu")==0 &&
           std::strcmp(argv[4],"--callee-contexts")==0),
          "usage: verifier <16MiB snapshot> [--irq|--irq-polls|--ops|--holly|--fpu|--backedge|--queue] | verifier <16MiB snapshot> --natural <call-cpu> | --natural-irq <call-cpu> | verifier <unused> --natural <ram> <call-cpu> | --natural-irq <ram> <call-cpu> | verifier <16MiB snapshot> --captured-entry-cpu <Ctx> --callee-contexts <0A377A-Ctx> <0C6338-Ctx>");
    if(natural_pair) {
        auto ram=read_bytes(argv[3]);
        check(ram.size()==DcMemory::kRamSize,"bad natural RAM snapshot");
        natural_probe(ram,argv[4],false);return 0;
    }
    if(natural_irq_pair) {
        auto ram=read_bytes(argv[3]);
        check(ram.size()==DcMemory::kRamSize,"bad natural RAM snapshot");
        natural_probe(ram,argv[4],true);return 0;
    }
    std::ifstream in(argv[1],std::ios::binary);std::vector<unsigned char> seed((std::istreambuf_iterator<char>(in)),{});
    check(seed.size()==DcMemory::kRamSize,"bad snapshot");
    if(natural_one) {natural_probe(seed,argv[3],std::strcmp(argv[2],"--natural-irq")==0);return 0;}
    if(argc==7) {captured_dispatch_probe(seed,argv[3],argv[5],argv[6]);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--ops")==0) {primitive_probe();return 0;}
    if(argc==3 && std::strcmp(argv[2],"--irq")==0) {irq_mode=true;register_event_irq_originals();irq_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--irq-polls")==0) {irq_mode=true;register_event_irq_originals();irq_polls_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--queue")==0) {queue_probe(seed);return 0;}
    if(argc==3 && std::strcmp(argv[2],"--c3b34-irq")==0) {c3b34_irq_probe(seed);return 0;}
    holly_mode=argc==3;
    if(argc==3 && std::strcmp(argv[2],"--backedge")==0) {irq_mode=true;register_event_irq_originals();backedge_probe(seed);return 0;}
    const bool fpu_mode=argc==3 && std::strcmp(argv[2],"--fpu")==0;
    unsigned cases=0,guards=0,success=0,interpreter_clock_differences=0,interpreter_deadline_differences=0,type5=0;
    std::set<std::uint32_t> sites,targets;
    const auto* fixtures=fpu_mode?event_fpu_fixtures:holly_mode?event_holly_fixtures:event_fixtures;
    const auto fixture_count=fpu_mode?std::size(event_fpu_fixtures):holly_mode?std::size(event_holly_fixtures):std::size(event_fixtures);
    for(unsigned fixture_index=0;fixture_index<fixture_count;++fixture_index) for(unsigned variant=0;variant<3;++variant) {
        const auto& fixture=fixtures[fixture_index];
        Ctx c{};c.pc=0x8c0a2060u;c.pr=0x8c00f000u;c.r[15]=0x8c00dfe0u;
        c.r[4]=fixture.descriptor;c.r[5]=0x8c197594u;c.r[8]=0x12345678u;c.next_event=~0ull;
        if(variant) {
            for(unsigned i=0;i<15;++i) c.r[i]=0x12345678u+i*0x10101u;
            c.r[4]=fixture.descriptor;c.r[5]=variant==1?0xac197594u:0x8c197594u;
            c.r[15]=variant==1?0xac00dfe2u:0x8c00dfe0u;
            c.cycles=(1ull<<33)+100u;c.fpul=0x89abcdefu;c.mach=0x76543210u;c.macl=0xfedcba98u;
            c.fpscr=variant==2?(1u<<21)|(1u<<18)|1u:0u;
            for(unsigned i=0;i<16;++i) {c.fr[i]=dream::sh4::u2f(0x3f000001u+i);c.xf[i]=dream::sh4::u2f(0xbf000001u+i);}
        }
        if(fpu_mode) c.fpscr|=fixture.fpscr;
        const auto reference=run(seed,c,0,fixture.rts);auto candidate=run(seed,c,1,fixture.rts);
        if(!same_state(reference,candidate)) std::fprintf(stderr,"STATE descriptor=%08x pc=%08x/%08x cycles=%llu/%llu\n",fixture.descriptor,reference.c.pc,candidate.c.pc,
            static_cast<unsigned long long>(reference.c.cycles),static_cast<unsigned long long>(candidate.c.cycles));
        check(same_state(reference,candidate),"full CPU/cycles/RAM/VRAM/ARAM/G2/scheduler state");
        check(reference.accesses==candidate.accesses,"ordered RAM accesses");
        check(reference.devices==candidate.devices,"device-access cycle schedule");
        check(same_calls(reference.polls,candidate.polls),"all source/C poll contexts");
        if(!same_calls(reference.calls,candidate.calls)) std::fprintf(stderr,"CALLEE descriptor=%08x ref=%zu C=%zu\n",fixture.descriptor,reference.calls.size(),candidate.calls.size());
        check(same_calls(reference.calls,candidate.calls),"all callee contexts");
        for(const auto& call:reference.calls) {
            sites.insert(call.c.pc);targets.insert(call.target);
            if(call.c.pc==0x8c0a20eeu) {
                check(call.c.r[5]==c.r[15]-156u+132u && call.c.r[4]==fixture.descriptor,"type5 actual guest frame pointer ABI");
                ++type5;
            }
        }
        if(variant==0) check(reference.c.r[0]==fixture.result,"prior original probe result");
        check(reference.c.r[15]==c.r[15] && reference.c.pr==c.pr && reference.c.r[8]==c.r[8],"returned SP/PR/r8 ABI");
        auto instructions=run(seed,c,2,variant?0u:fixture.rts);instructions.c.pc=reference.c.pc;
        if(reference.scheduler_now!=instructions.scheduler_now) {
            ++interpreter_clock_differences;
            std::printf("INTERPRETER_CLOCK descriptor=%08x emitted=%llu instructions=%llu CPU_cycle=%llu same_Ctx_RAM_VRAM_ARAM_G2=%u\n",
                fixture.descriptor,static_cast<unsigned long long>(reference.scheduler_now),
                static_cast<unsigned long long>(instructions.scheduler_now),static_cast<unsigned long long>(reference.c.cycles),
                same_architecture(reference,instructions));
            std::printf("INTERPRETER_LAST_DEVICE emitted_count=%zu instruction_count=%zu last_cycle=%llu/%llu\n",reference.devices.size(),instructions.devices.size(),
                static_cast<unsigned long long>(reference.devices.empty()?0:reference.devices.back().cycles),
                static_cast<unsigned long long>(instructions.devices.empty()?0:instructions.devices.back().cycles));
            std::printf("INTERPRETER_LAST_POLL emitted=%08x@%llu instructions=%08x@%llu\n",
                reference.polls.empty()?0:reference.polls.back().target,
                static_cast<unsigned long long>(reference.polls.empty()?0:reference.polls.back().c.cycles),
                instructions.polls.empty()?0:instructions.polls.back().target,
                static_cast<unsigned long long>(instructions.polls.empty()?0:instructions.polls.back().c.cycles));
        }
        const bool complete_instruction_Ctx=same_architecture(reference,instructions);
        if(!complete_instruction_Ctx) {
            std::fprintf(stderr,"INSTR descriptor=%08x Ctx=%u RAM=%u VRAM=%u ARAM=%u G2=%u sched=%llu/%llu cycles=%llu/%llu next=%llu/%llu\n",fixture.descriptor,
                !std::memcmp(&reference.c,&instructions.c,sizeof(Ctx)),reference.ram==instructions.ram,reference.vram==instructions.vram,
                reference.aram==instructions.aram,reference.g2==instructions.g2,
                static_cast<unsigned long long>(reference.scheduler_now),static_cast<unsigned long long>(instructions.scheduler_now),
                static_cast<unsigned long long>(reference.c.cycles),static_cast<unsigned long long>(instructions.c.cycles),
                static_cast<unsigned long long>(reference.c.next_event),static_cast<unsigned long long>(instructions.c.next_event));
            if(holly_mode && difference_is_only_next_event(reference,instructions)) {
                ++interpreter_deadline_differences;
                std::printf("INTERPRETER_NEXT_EVENT descriptor=%08x variant=%u emitted=%llu instructions=%llu raw_result_not_normalized=1 complete_Ctx_gate_met=0\n",
                    fixture.descriptor,variant,static_cast<unsigned long long>(reference.c.next_event),static_cast<unsigned long long>(instructions.c.next_event));
            } else check(false,"whole-instruction unexpected architectural difference");
        }
        // Retain, count and report the upstream raw scheduler-clock difference.
        // No normalization, no claim of interpreter temporal-state acceptance.
        // Source/C still require the exact raw scheduler clock above.
        if(!holly_mode) check(complete_instruction_Ctx,"whole-instruction CPU/memory/G2 state");
        auto bad=candidate.c;bad.cycles^=1;check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"cycle guard");++guards;
        bad=candidate.c;bad.fpul^=1;check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"FPUL guard");++guards;
        auto calls=candidate.calls;check(!calls.empty(),"gate call absent");calls[0].c.r[15]^=4;
        check(!same_calls(reference.calls,calls),"callee frame guard");++guards;
        bad=candidate.c;bad.fr[2]=dream::sh4::u2f(dream::sh4::f2u(bad.fr[2])^1u);
        check(std::memcmp(&bad,&reference.c,sizeof(Ctx)),"FR2 guard");++guards;
        for(auto offset:{(c.r[15]-16u)&0xffffffu,0x197594u}) {
            candidate.ram[offset]^=1;check(candidate.ram!=reference.ram,"full RAM guard");candidate.ram[offset]^=1;++guards;
        }
        auto accesses=candidate.accesses;check(!accesses.empty(),"empty access trace");accesses[0].value^=1;
        check(accesses!=reference.accesses,"access guard");++guards;
        accesses=candidate.accesses;accesses[0].pc^=2;
        check(accesses!=reference.accesses,"access PC guard");++guards;
        const auto scheduler=candidate.scheduler_now;candidate.scheduler_now^=1;
        check(!same_state(reference,candidate),"raw scheduler guard");candidate.scheduler_now=scheduler;++guards;
        if(!candidate.devices.empty()) {auto devices=candidate.devices;devices[0].cycles^=1;
            check(devices!=reference.devices,"device cycle guard");++guards;}
        ++cases;success+=reference.c.r[0]!=0xffffffffu;
    }
    std::printf("%s %s=%u nonreject=%u guards=%u body_call_sites=%zu body_targets=%zu type5_frame_calls=%u prior_fault_or_limited=%u source_C_full_ctx_cycles_RAM_VRAM_ARAM=1 ordered_RAM=1 ordered_memory_PC=1 callee_contexts=1 source_C_all_poll_contexts=1 source_C_device_cycles_G2_raw_scheduler=1 real_Holly_PVR_DMAC_reset=%u whole_instruction_architecture=%u interpreter_raw_scheduler_differences=%u interpreter_next_event_differences=%u interpreter_temporal_acceptance=0 all_callees_original=1 runtime_registered=0 independent_CPU=0\n",interpreter_deadline_differences?"PARTIAL":"PASS",holly_mode?"dispatcher_holly":"dispatcher_registers",cases,success,guards,sites.size(),targets.size(),type5,holly_mode?0u:101u,holly_mode,interpreter_deadline_differences?0u:1u,interpreter_clock_differences,interpreter_deadline_differences);
    if(fpu_mode) {
        for(auto pc:{0x8c0a259eu,0x8c0a25bau,0x8c0a25f2u,0x8c0a260eu}) check(sites.count(pc),"four active FMAC branch callsites");
        std::printf("PASS dispatcher_FPU=%u PR_SZ_combinations=4 active_FMAC_branches=4 full_source_C_state_access_PC_polls_devices_scheduler=1 same_runtime_only=1\n",cases);
    }
    return 0;
} catch(const std::exception& e) {std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}
