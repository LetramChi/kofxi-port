#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/system.h"
#include "../devices/uni_a029_motion_abi.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <vector>

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {std::abort();}
using dream::sh4::Ctx;
using dream::mem::DcMemory;
static void check(bool b,const char* why) {if(!b) throw std::runtime_error(why);}
struct Access {bool write;unsigned width;std::uint32_t address,value;bool operator==(const Access&) const=default;};
struct Call {std::uint32_t target;Ctx context;};
static std::vector<Call>* calls_seen;
static std::set<std::uint32_t> call_sites;
static void observe(std::uint32_t target,const Ctx& c) {
    if(calls_seen) calls_seen->push_back({target,c});
    call_sites.insert(c.pc);
}
static bool same_calls(const std::vector<Call>& a,const std::vector<Call>& b) {
    if(a.size()!=b.size()) return false;
    for(unsigned i=0;i<a.size();++i)
        if(a[i].target!=b[i].target || std::memcmp(&a[i].context,&b[i].context,sizeof(Ctx))) return false;
    return true;
}
static void fn_8c084142(Ctx&,dream::Memory&);
static void fn_8c0840fa(Ctx&,dream::Memory&);
#include "uni_a029_motion_original.inc"
static void fn_8c084142(Ctx& c,dream::Memory& m) {
    observe(0x8c084142u,c);motion_original::fn_8c084142(c,m);
}
static void fn_8c0840fa(Ctx& c,dream::Memory& m) {
    observe(0x8c0840fau,c);motion_original::fn_8c0840fa(c,m);
}
static void emitted(Ctx& c,DcMemory& m) {
    if(c.pc==0x8c0844fcu) motion_original::fn_8c0844fc(c,m);
    else if(c.pc==0x8c084142u) motion_original::fn_8c084142(c,m);
    else motion_original::fn_8c0840fa(c,m);
}
static void recovered(Ctx& c,DcMemory& m) {
    if(c.pc==0x8c0844fcu) kofxi::call_a029_motion_body<uni_a029_0844fc_regs,observe>(c,m);
    else if(c.pc==0x8c084142u) kofxi::call_a029_motion_body<uni_a029_084142_regs,observe>(c,m);
    else kofxi::call_a029_motion_leaf(c,m);
}
static unsigned cases=0,guards=0,pr1=0,spring=0;
static void differential(DcMemory& m,const Ctx& initial) {
    const std::vector<unsigned char> before(m.ram(),m.ram()+DcMemory::kRamSize);
    std::vector<Access> ref_trace,c_trace;std::vector<Call> ref_calls,c_calls;
    auto arm=[&](std::vector<Access>& trace,std::vector<Call>& calls) {
        m.on_ram_read=[&trace](auto a,auto v,unsigned w){trace.push_back({false,w,a,static_cast<std::uint32_t>(v)});};
        m.on_watch_write=[&trace](auto a,auto v,unsigned w){trace.push_back({true,w,a,v&(w==1?255u:w==2?65535u:~0u)});};
        calls_seen=&calls;m.journaling=true;m.journal_saw_device=false;
    };
    arm(ref_trace,ref_calls);auto reference=initial;emitted(reference,m);
    m.journaling=false;check(!m.journal_saw_device && !m.faults().total(),"reference device/fault");
    const std::vector<unsigned char> expected(m.ram(),m.ram()+DcMemory::kRamSize);
    m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"reference RAM restore");
    arm(c_trace,c_calls);auto candidate=initial;recovered(candidate,m);
    m.journaling=false;check(!m.journal_saw_device && !m.faults().total(),"candidate device/fault");
    if(std::memcmp(&reference,&candidate,sizeof(Ctx))) {
        std::fprintf(stderr,"CTX case=%u target=%08x fpscr=%08x cycles=%llu/%llu pc=%08x/%08x\n",cases,initial.pc,initial.fpscr,
            static_cast<unsigned long long>(reference.cycles),static_cast<unsigned long long>(candidate.cycles),reference.pc,candidate.pc);
    }
    check(!std::memcmp(&reference,&candidate,sizeof(Ctx)),"full Ctx/cycles");
    check(!std::memcmp(m.ram(),expected.data(),expected.size()),"full RAM");
    check(ref_trace==c_trace,"ordered accesses");check(same_calls(ref_calls,c_calls),"callee full contexts");
    m.on_ram_read={};m.on_watch_write={};calls_seen=nullptr;
    auto bad=candidate;bad.cycles^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx)),"cycle guard");++guards;
    bad=candidate;bad.r[8]^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx)),"r8 guard");++guards;
    bad=candidate;bad.fpul^=1;check(std::memcmp(&bad,&reference,sizeof(Ctx)),"FPUL guard");++guards;
    bad=candidate;bad.fr[2]=dream::sh4::u2f(dream::sh4::f2u(bad.fr[2])^1u);
    check(std::memcmp(&bad,&reference,sizeof(Ctx)),"FR guard");++guards;
    const auto at=(initial.r[15]-12u)&0xffffffu;
    m.ram()[at]^=1;check(std::memcmp(m.ram(),expected.data(),expected.size()),"frame RAM guard");m.ram()[at]^=1;++guards;
    auto bad_trace=c_trace;bad_trace[0].value^=1;check(bad_trace!=ref_trace,"access value guard");++guards;
    if(!c_calls.empty()) {auto bad_calls=c_calls;bad_calls[0].context.fpul^=1;
        check(!same_calls(bad_calls,ref_calls),"callee FPUL guard");++guards;}
    m.undo_journal();check(!std::memcmp(m.ram(),before.data(),before.size()),"candidate RAM restore");
    auto instructions=initial;m.journaling=true;m.journal_saw_device=false;
    dream::devinterp::Options options;options.call_translated=false;options.max_instructions=10000;
    check(dream::devinterp::run(instructions,m,initial.pr,options)==dream::devinterp::Stop::Returned,"instructions return");
    m.journaling=false;check(!m.journal_saw_device && !m.faults().total(),"instructions device/fault");
    const auto rts=initial.pc==0x8c0844fcu?0x8c0845a6u:initial.pc==0x8c084142u?0x8c0844f4u:0x8c084138u;
    check(instructions.pc==rts,"checked instruction RTS reporting PC");instructions.pc=reference.pc;
    check(!std::memcmp(&instructions,&reference,sizeof(Ctx)),"instructions full Ctx/cycles");
    check(!std::memcmp(m.ram(),expected.data(),expected.size()),"instructions full RAM");
    m.undo_journal();++cases;pr1+=(initial.fpscr & (1u<<19))!=0;
}
static Ctx context(std::uint32_t target,std::uint32_t actor,unsigned variant) {
    Ctx c{};c.pc=target;c.pr=0x8c00f000u;c.r[15]=variant&1?0xac00dfe2u:0x8c00dfe0u;
    for(unsigned i=0;i<15;++i) c.r[i]=0x12345678u+i*0x10101u;
    c.r[4]=actor;c.r[5]=actor+0x268u;c.cycles=(1ull<<33)+100u;c.next_event=~0ull;
    c.mach=0x76543210u;c.macl=0xfedcba98u;c.fpul=0x89abcdefu;c.gbr=0x8c112233u;
    for(unsigned i=0;i<16;++i) {c.fr[i]=dream::sh4::u2f(0x7fc00001u+i);c.xf[i]=dream::sh4::u2f(0x80000000u+i);}
    constexpr std::array<std::uint32_t,4> modes{0u,(1u<<20)|(1u<<21)|1u,(1u<<19),(1u<<19)|(1u<<20)|(1u<<21)|0x40000u};
    c.fpscr=modes[variant%4];return c;
}
static void prepare(DcMemory& m,std::uint32_t actor,unsigned flags,unsigned direction,unsigned latch,unsigned edge) {
    std::memset(m.ram()+(actor&0xffffffu),0,0x300u);
    constexpr std::array<std::uint32_t,8> values{0u,1u,0xffffu,0x10000u,0x7fffffffu,0x80000000u,0xffffffffu,0xffff0001u};
    m.write16(actor,edge?0x8000u:100u);m.write16(actor+2u,edge?0x7fffu:std::uint16_t(-100));
    m.write8(actor+48u,static_cast<std::uint8_t>((flags&3u)|((flags&16u)?16u:0u)));
    m.write8(actor+49u,static_cast<std::uint8_t>(((flags>>2)&3u)|((flags&32u)?16u:0u)));
    for(unsigned axis=0;axis<2;++axis) {
        m.write32(actor+24u+axis*4u,edge?values[(edge+axis)%8]:axis?0xfffec000u:0x18000u);
        m.write32(actor+32u+axis*4u,edge?values[(edge+axis+1)%8]:axis?0xffffe000u:0x1000u);
        m.write32(actor+40u+axis*4u,edge?values[(edge+axis+2)%8]:axis?0xfffffffeu:3u);
        m.write32(actor+52u+axis*4u,edge?values[(edge+axis+3)%8]:0x8000u);
        m.write32(actor+72u+axis*4u,edge?values[(edge+axis+4)%8]:axis?0xffffc000u:0x4000u);
        m.write16(actor+88u+axis*2u,(direction&(1u<<axis))?0xffffu:1u);
        m.write32(actor+92u+axis*4u,edge?values[(edge+axis+5)%8]:0x40000u);
    }
    m.write32(actor+104u,0x18000u);m.write32(actor+108u,0x2000u);
    m.write8(actor+112u,static_cast<std::uint8_t>(latch&1));m.write32(actor+116u,0x8000u);
    m.write8(actor+0x268u+31u,static_cast<std::uint8_t>(latch<<6));
}
struct IrqAudit final:dream::sh4::Hooks {
    dream::System& system;std::vector<Call> polls;unsigned rtes=0;
    explicit IrqAudit(dream::System& s):system(s) {}
    void on_poll(Ctx& c,dream::Memory& m) override {polls.push_back({c.pc,c});system.on_poll(c,m);}
    void on_rte(Ctx& c,dream::Memory& m) override {
        check(c.r[8]==0x42u && c.fpul==0xfffffffeu && dream::sh4::f2u(c.fr[2])==0x3f800000u,
              "real IRQ handler shared integer/FPU effects");
        ++rtes;system.intc.set_pending(dream::sh4::Irq::Tmu0,false);system.on_rte(c,m);
    }
    void on_trapa(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("IRQ trap");}
    void on_untranslated(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("IRQ untranslated");}
    bool in_exception_frame() const noexcept override {return system.in_exception_frame();}
};
static void irq_probe(const std::vector<unsigned char>& seed) {
    struct Result {Ctx c;std::vector<unsigned char> ram;std::vector<Call> polls,calls;
        std::uint64_t irqs;unsigned rtes;bool pending;std::uint32_t intevt,exit;};
    unsigned tested=0,deliveries=0,exits=0;
    // Deadline for the leaf comes from the unchanged emitted path, not a guessed
    // scheduler offset. All three reachable function-entry polls are required.
    DcMemory base;std::memcpy(base.ram(),seed.data(),seed.size());prepare(base,0x8c197594u,15u,3u,1u,0);
    auto initial=context(0x8c0844fcu,0x8c197594u,0);initial.cycles=32;initial.r[6]=3;
    std::vector<Call> chain;calls_seen=&chain;emitted(initial,base);calls_seen=nullptr;
    check(chain.size()==4,"IRQ dry chain");
    const std::array<std::uint64_t,4> deadlines{~0ull,0u,33u,chain[1].context.cycles};
    for(bool nonlocal:{false,true}) for(unsigned flags:{15u,48u})
    for(unsigned due=0;due<4;++due) for(unsigned priority:{0u,7u,15u})
    for(unsigned mask:{0u,7u,15u}) for(bool blocked:{false,true}) for(bool pending:{false,true}) {
        auto run=[&](bool candidate) {
            dream::System system;system.interpret_all=true;auto& m=system.memory;
            std::memcpy(m.ram(),seed.data(),seed.size());prepare(m,0x8c197594u,flags,3u,1u,0);
            // Real handler: shared r8=0x42, FR2=1, FPUL=-2; optional PR switch.
            constexpr std::array<std::uint16_t,7> handler{0xe842u,0xf29du,0xe0feu,0x405au,0x0009u,0x002bu,0x0009u};
            for(unsigned i=0;i<handler.size();++i) m.write16(0x8c800600u+i*2u,handler[i]);
            if(nonlocal) m.write16(0x8c800608u,0x482au);
            system.intc.ipra=static_cast<std::uint16_t>(priority<<12);system.intc.set_pending(dream::sh4::Irq::Tmu0,pending);
            auto& c=system.ctx;c=context(0x8c0844fcu,0x8c197594u,0);c.cycles=32;c.r[6]=3;c.vbr=0x8c800000u;
            c.sr=(mask<<4)|(blocked?dream::sh4::SR_BL:0u);c.next_event=deadlines[due];
            IrqAudit audit(system);std::vector<Call> calls;calls_seen=&calls;std::uint32_t exit=0;
            dream::sh4::set_hooks(&audit);
            try {if(candidate) recovered(c,m);else emitted(c,m);}
            catch(const dream::sh4::NonLocalReturn& transfer) {exit=transfer.pc;}
            catch(...) {dream::sh4::set_hooks(nullptr);calls_seen=nullptr;throw;}
            dream::sh4::set_hooks(nullptr);calls_seen=nullptr;check(!m.faults().total(),"IRQ memory fault");
            return Result{c,{m.ram(),m.ram()+DcMemory::kRamSize},audit.polls,calls,system.interrupts_delivered,
                audit.rtes,system.intc.pending(dream::sh4::Irq::Tmu0),m.intevt,exit};
        };
        const auto a=run(false),b=run(true);
        // Normal paths call the first axis leaf; spring-only paths still call
        // the extra-channel leaf later, with the same deadline already due.
        const bool polled=due!=0;
        const bool irq=polled && pending && !blocked && priority>mask;
        check(a.irqs==static_cast<unsigned>(irq) && a.rtes==a.irqs,"IRQ delivery coverage");
        if(polled) check(!a.polls.empty() && a.polls.front().target==(due==1?0x8c0844fcu:due==2?0x8c084142u:0x8c0840fau),"IRQ entry poll location");
        check(!std::memcmp(&a.c,&b.c,sizeof(Ctx)) && a.ram==b.ram && same_calls(a.polls,b.polls) &&
              same_calls(a.calls,b.calls) && a.irqs==b.irqs && a.rtes==b.rtes && a.pending==b.pending &&
              a.intevt==b.intevt && a.exit==b.exit,"IRQ complete differential");
        check(a.exit==((irq && nonlocal)?0x42u:0u),"IRQ nonlocal transfer coverage");
        ++tested;deliveries+=static_cast<unsigned>(a.irqs);exits+=a.exit!=0;
    }
    std::printf("PASS motion_irq=%u real_deliveries=%u nonlocal_exits=%u full_ctx_cycles_ram=1 exact_polls_callee_contexts=1 shared_FR_FPUL_r8=1\n",tested,deliveries,exits);
}
int main(int argc,char** argv) try {
    check(argc==2 || (argc==3 && std::strcmp(argv[2],"--irq")==0),"usage: verifier <16MiB snapshot> [--irq]");
    std::ifstream in(argv[1],std::ios::binary);std::vector<unsigned char> seed((std::istreambuf_iterator<char>(in)),{});
    check(seed.size()==DcMemory::kRamSize,"bad snapshot");
    if(argc==3) {irq_probe(seed);return 0;}
    DcMemory m;std::memcpy(m.ram(),seed.data(),seed.size());m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
    constexpr std::array<std::uint32_t,5> gates{0u,0x400u,0x2000u,0x10000u,0x80000u};
    for(unsigned flags=0;flags<64;++flags) for(unsigned direction=0;direction<4;++direction)
    for(unsigned variant=0;variant<4;++variant) {
        const auto actor=variant&1?0xac197594u:0x8c197594u;
        prepare(m,actor,flags,direction,variant,0);auto c=context(0x8c0844fcu,actor,variant);
        c.r[6]=0xa5a50000u|(((direction^3u)<<6)|3u);differential(m,c);spring+=(flags&48u)!=0;
    }
    const auto main_cases=cases;
    for(auto gate:gates) for(unsigned latch=0;latch<4;++latch) for(unsigned variant=0;variant<4;++variant) {
        prepare(m,0x8c197594u,63u,variant,latch,0);m.write32(0x8c197804u,gate);
        auto c=context(0x8c0844fcu,0x8c197594u,variant);c.r[6]=0xffffffffu;differential(m,c);
    }
    for(auto target:{0x8c084142u,0x8c0844fcu}) for(unsigned edge=1;edge<8;++edge)
    for(unsigned flags:{0u,1u,2u,3u,16u,32u,48u,63u}) for(unsigned variant=0;variant<4;++variant) {
        prepare(m,0x8c197594u,flags,variant,variant,edge);auto c=context(target,0x8c197594u,variant);
        c.r[6]=variant;differential(m,c);
    }
    const auto before_descriptors=cases;
    for(unsigned descriptor=0;descriptor<256;++descriptor) for(unsigned variant=0;variant<4;++variant) {
        const auto actor=variant&1?0xac197594u:0x8c197594u;
        prepare(m,actor,(descriptor&1)?0x1au:0x25u,descriptor,variant,0);
        auto c=context(0x8c0844fcu,actor,variant);c.r[6]=0xabcd0000u|descriptor;differential(m,c);
    }
    const auto descriptor_cases=cases-before_descriptors;
    // The state pointer is independently aliasable; the outer gate/latches must
    // be reread through it, including aliases into the actor being updated.
    const auto before_aliases=cases;
    for(unsigned offset:{0u,2u,8u,16u,24u,48u,72u,88u}) for(unsigned variant=0;variant<4;++variant) {
        prepare(m,0x8c197594u,variant&1?48u:15u,variant,variant,1);
        auto c=context(0x8c0844fcu,0x8c197594u,variant);c.r[5]=0x8c197594u+offset;c.r[6]=0x81u;differential(m,c);
    }
    const auto aliases=cases-before_aliases;
    constexpr std::array<std::uint32_t,8> values{0u,1u,0x7fffu,0x8000u,0xffffu,0x7fffffffu,0x80000000u,0xffffffffu};
    for(auto v:values) for(auto f:values) {
        auto c=context(0x8c0840fau,0x8c197594u,0);c.r[4]=v;c.r[5]=f;differential(m,c);
    }
    std::memcpy(m.ram(),seed.data(),seed.size());auto c=context(0x8c0844fcu,0x8c197594u,0);
    c.r[6]=m.read8(0x8c197594u+0x268u+27u);differential(m,c);
    check(call_sites==std::set<std::uint32_t>{0x8c084530u,0x8c0842b8u,0x8c08445cu,0x8c0844d2u},"all four call sites");
    std::printf("PASS motion_registers=%u main_flag_direction_modes=%u spring_cases=%u descriptors=%u state_actor_aliases=%u PR1_same_runtime=%u guards=%u full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 whole_instructions=1 call_sites=4 standalone_override=0 independent_CPU=0\n",cases,main_cases,spring,descriptor_cases,aliases,pr1,guards);
    return 0;
} catch(const std::exception& e) {std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}
