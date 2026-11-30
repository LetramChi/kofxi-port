// Full-frame differential for the 0C6338 dispatcher: no RAM/stack exclusion and no
// synthetic callee stubs. The low-selector site routes 0C3B34 to the verified
// register body; every other target stays an interpreted original.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <windows.h>
static LONG CALLBACK veh(EXCEPTION_POINTERS* ep) {
    std::fprintf(stderr,"EXC code=%08x addr=%p\n",
        static_cast<unsigned>(ep->ExceptionRecord->ExceptionCode),
        (void*)ep->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

using dream::sh4::Ctx;
static void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
struct Call { std::uint32_t target; Ctx context; };
static std::vector<Call>* observed_calls = nullptr;
static void original_callee(Ctx& c, dream::Memory& m, std::uint32_t target) {
    if (observed_calls) observed_calls->push_back({target,c});
    const auto return_pc=c.pr; c.pc=target;
    dream::devinterp::Options options; options.call_translated=true; options.max_instructions=200000; options.catch_nonlocal=true;
    check(dream::devinterp::run(c,m,return_pc,options)==dream::devinterp::Stop::Returned,
          "original callee did not return");
}
#define CALLEE(a) static void fn_##a(Ctx& c,dream::Memory& m) { original_callee(c,m,0x##a##u); }
// EC94 dump (2026-11-10, docs/research/runtime/r01-dispatch-tables-2026-11-10.md)
// added these 12 character handlers as original wrappers. They have no C body;
// 10 are still absent from the manifest and 2 sizes there are underestimated.
CALLEE(8c0825e4) CALLEE(8c08d170) CALLEE(8c0939b0) CALLEE(8c0a2060)
CALLEE(8c0b16d4) CALLEE(8c0b1788) CALLEE(8c0bca62) CALLEE(8c0bf2b8)
CALLEE(8c0bf808) CALLEE(8c0c62d6) CALLEE(8c0c6200)
CALLEE(8c0c0acc) CALLEE(8c0c0ae6) CALLEE(8c0c1214) CALLEE(8c0c1578)
CALLEE(8c0c17c8) CALLEE(8c0c1980) CALLEE(8c0c1a60) CALLEE(8c0c1c04)
CALLEE(8c0c1d14) CALLEE(8c0c1db0) CALLEE(8c0c2354) CALLEE(8c0c24cc)
CALLEE(8c0c2524) CALLEE(8c0c25b4) CALLEE(8c0c2758) CALLEE(8c0c2954)
CALLEE(8c0c299c) CALLEE(8c0c2b24) CALLEE(8c0c2e58) CALLEE(8c0c3044)
CALLEE(8c0c31cc) CALLEE(8c0c33d4) CALLEE(8c0c3584) CALLEE(8c0c3710)
CALLEE(8c0c37dc) CALLEE(8c0c3960) CALLEE(8c0c3f04) CALLEE(8c0c40d0)
CALLEE(8c0c428a) CALLEE(8c0c42cc) CALLEE(8c0c43c0) CALLEE(8c0c43d2)
CALLEE(8c0c4576) CALLEE(8c0c45d0) CALLEE(8c0c46c0) CALLEE(8c0c4756)
CALLEE(8c0c4884) CALLEE(8c0c496e)
CALLEE(8c0c4ace)
CALLEE(8c0c4c32)
CALLEE(8c0c4d9c)
CALLEE(8c0c4f9c)
CALLEE(8c0c5238)
CALLEE(8c0c53e0)
CALLEE(8c0c5588)
CALLEE(8c0c56f4)
CALLEE(8c0c5854)
CALLEE(8c0c59e0)
CALLEE(8c0c5b42)
CALLEE(8c0c5c38)
#undef CALLEE
#include "uni_a029_0c6338_original.inc"

static void fn_8c0c3b34(Ctx& c,dream::Memory& m);
static dream::sh4::GuestFn callee(std::uint32_t address) {
    switch(address) {
#define TARGET(a) case 0x##a##u: return &fn_##a;
        TARGET(8c0825e4) TARGET(8c08d170) TARGET(8c0939b0) TARGET(8c0a2060)
        TARGET(8c0b16d4) TARGET(8c0b1788) TARGET(8c0bca62) TARGET(8c0bf2b8)
        TARGET(8c0bf808) TARGET(8c0c62d6) TARGET(8c0c6200)
        TARGET(8c0c0acc) TARGET(8c0c0ae6) TARGET(8c0c1214) TARGET(8c0c1578)
        TARGET(8c0c17c8) TARGET(8c0c1980) TARGET(8c0c1a60) TARGET(8c0c1c04)
        TARGET(8c0c1d14) TARGET(8c0c1db0) TARGET(8c0c2354) TARGET(8c0c24cc)
        TARGET(8c0c2524) TARGET(8c0c25b4) TARGET(8c0c2758) TARGET(8c0c2954)
        TARGET(8c0c299c) TARGET(8c0c2b24) TARGET(8c0c2e58) TARGET(8c0c3044)
        TARGET(8c0c31cc) TARGET(8c0c33d4) TARGET(8c0c3584) TARGET(8c0c3710)
        TARGET(8c0c37dc) TARGET(8c0c3960) TARGET(8c0c3f04) TARGET(8c0c40d0)
        TARGET(8c0c428a) TARGET(8c0c42cc) TARGET(8c0c43c0) TARGET(8c0c43d2)
        TARGET(8c0c4576) TARGET(8c0c45d0) TARGET(8c0c46c0) TARGET(8c0c4756)
        TARGET(8c0c4884) TARGET(8c0c496e) TARGET(8c0c3b34)
        TARGET(8c0c4ace)
        TARGET(8c0c4c32)
        TARGET(8c0c4d9c)
        TARGET(8c0c4f9c)
        TARGET(8c0c5238)
        TARGET(8c0c53e0)
        TARGET(8c0c5588)
        TARGET(8c0c56f4)
        TARGET(8c0c5854)
        TARGET(8c0c59e0)
        TARGET(8c0c5b42)
        TARGET(8c0c5c38)
#undef TARGET
        default: throw std::runtime_error("unlisted dispatcher callee");
    }
}
static void poll(void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
    auto& b=*static_cast<kofxi::ExtraFpuBridge*>(opaque); b.publish();
    if (b.live.cycles>=b.live.next_event) { b.live.pc=pc; dream::sh4::deliver_irq(b.live,b.memory); }
    b.pull();
}
static void invoke(void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
    auto& b=*static_cast<kofxi::ExtraFpuBridge*>(opaque); b.publish(); b.live.pc=regs->integer.pc;
    dream::sh4::call_guest_direct(b.live,b.memory,target,callee(target));
    b.pull(); regs->integer.pc=b.live.pr;
}
static UniExtraFpuCalls make_calls(kofxi::ExtraFpuBridge& b) {
    UniExtraFpuCalls calls{}; calls.context=&b; calls.poll=poll; calls.invoke=invoke; return calls;
}
static const UniExtraMemory make_memory(kofxi::ExtraFpuBridge& b) {
    return UniExtraMemory{&b,kofxi::ExtraFpuBridge::read,kofxi::ExtraFpuBridge::write,
        kofxi::ExtraFpuBridge::write_plain,kofxi::ExtraFpuBridge::read_plain,kofxi::ExtraFpuBridge::read_fast};
}
// The verified register body, used by both sides at the routed site.
static void fn_8c0c3b34(Ctx& c,dream::Memory& m) {
    if (observed_calls) observed_calls->push_back({0x8C0C3B34u,c});
    kofxi::ExtraFpuBridge b{c,m}; b.pull();
    const auto calls=make_calls(b); const auto memory=make_memory(b);
    uni_a029_0c3b34_regs(&b.regs,&calls,&memory); b.publish();
}
static void recovered(Ctx& c,dream::Memory& m) {
    kofxi::ExtraFpuBridge b{c,m}; b.pull();
    const auto calls=make_calls(b); const auto memory=make_memory(b);
    uni_a029_0c6338_regs(&b.regs,&calls,&memory); b.publish();
}
struct Access {
    bool write; unsigned width; std::uint32_t address,value;
    bool operator==(const Access&) const = default;
};
static bool same_calls(const std::vector<Call>& a,const std::vector<Call>& b) {
    if (a.size()!=b.size()) return false;
    for (std::size_t i=0;i<a.size();++i)
        if (a[i].target!=b[i].target || std::memcmp(&a[i].context,&b[i].context,sizeof(Ctx))) return false;
    return true;
}
static void report_calls(const std::vector<Call>& actual,const std::vector<Call>& expected) {
    std::fprintf(stderr,"calls actual=%zu expected=%zu\n",actual.size(),expected.size());
    for (std::size_t i=0;i<actual.size()&&i<expected.size();++i) {
        if (actual[i].target==expected[i].target &&
            !std::memcmp(&actual[i].context,&expected[i].context,sizeof(Ctx))) continue;
        std::fprintf(stderr,"call %zu target expected=%x actual=%x\n",i,expected[i].target,actual[i].target);
        for (unsigned k=0;k<16;++k) if (actual[i].context.r[k]!=expected[i].context.r[k])
            std::fprintf(stderr,"  call r%u expected=%08x actual=%08x\n",k,expected[i].context.r[k],actual[i].context.r[k]);
        std::fprintf(stderr,"  call cycles expected=%llu actual=%llu\n",
            (unsigned long long)expected[i].context.cycles,(unsigned long long)actual[i].context.cycles);
        return;
    }
}
static std::vector<unsigned char> load(const char* path) {
    std::ifstream file(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(file),{}};
}
// Natural-entry IRQ case: the same captured RAM+Ctx as `--natural`, but with
// TMU0 armed and a real RTE handler, so both bodies must deliver the interrupt
// at the same poll and resume with the same Ctx/RAM/cycles. `delta` moves the
// first deadline from the entry poll (0) into the first callee poll (>=1).
struct NaturalIrqPoll {
    std::uint32_t pc,sp,sr; std::uint64_t cycles;
    bool operator==(const NaturalIrqPoll&) const = default;
};
struct NaturalIrqAudit final:dream::sh4::Hooks {
    dream::System& system; std::vector<NaturalIrqPoll> polls; unsigned rtes=0;
    bool saw_rte=false; std::uint32_t r8_at_rte=0; float fr2_at_rte=0.0f;
    explicit NaturalIrqAudit(dream::System& s):system(s) {}
    void on_poll(Ctx& c,dream::Memory& m) override {
        polls.push_back({c.pc,c.r[15],dream::sh4::read_sr(c),c.cycles});
        system.on_poll(c,m);
    }
    void on_rte(Ctx& c,dream::Memory& m) override {
        ++rtes; saw_rte=true; r8_at_rte=c.r[8]; fr2_at_rte=c.fr[2];
        system.intc.set_pending(dream::sh4::Irq::Tmu0,false); system.on_rte(c,m);
    }
    void on_trapa(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("natural IRQ trap");}
    void on_untranslated(Ctx&,dream::Memory&,std::uint32_t) override {throw std::runtime_error("natural IRQ untranslated");}
    bool in_exception_frame() const noexcept override {return system.in_exception_frame();}
};
struct NaturalIrqOutcome {
    Ctx ctx; std::vector<unsigned char> ram; std::vector<Access> accesses;
    std::vector<Call> calls; std::vector<NaturalIrqPoll> polls;
    std::uint64_t irqs; unsigned rtes; bool pending; std::uint32_t intevt;
    bool saw_rte; std::uint32_t witness_r8; float witness_fr2;
};
static int run_natural_irq(const std::vector<unsigned char>& snapshot,
                           const std::vector<unsigned char>& ctx_image,
                           unsigned long long delta) {
    check(ctx_image.size()==sizeof(Ctx),"wrong Ctx size");
    auto run=[&](bool candidate) {
        dream::System system; system.interpret_all=true;
        auto& memory=system.memory;
        std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
        // The fast RAM path hides reads from the access observer; both bodies
        // must expose the same ordered accesses for this contract.
        memory.set_fast_main_ram(nullptr);
        memory.watch_lo=0u; memory.watch_hi=0xFFFFFFFFu;
        // Witness handler: mov #0x42,r8; fldi1 fr2; RTE; NOP. The register and
        // FPU writes must survive the C ABI bridge and match on both bodies.
        memory.write16(0x8c800600u,0xE842u);
        memory.write16(0x8c800602u,0xF29Du);
        memory.write16(0x8c800604u,0x002Bu);
        memory.write16(0x8c800606u,0x0009u);
        NaturalIrqOutcome out{};
        memory.on_ram_read=[&](std::uint32_t a,std::uint64_t v,unsigned n) {
            out.accesses.push_back({false,n,a,static_cast<std::uint32_t>(v)});
        };
        memory.on_watch_write=[&](std::uint32_t a,std::uint32_t v,unsigned n) {
            out.accesses.push_back({true,n,a,v&(n==1u?255u:n==2u?65535u:~0u)});
        };
        Ctx initial{}; std::memcpy(&initial,ctx_image.data(),sizeof initial);
        initial.pc=0x8c0c6338u;
        initial.vbr=0x8C800000u;
        initial.next_event=initial.cycles+delta;
        // TMU0 priority 15, SR.IMASK=0/BL=0 from the fixture, one pending source.
        system.intc.ipra=0xF000u;
        system.intc.set_pending(dream::sh4::Irq::Tmu0,true);
        NaturalIrqAudit audit(system);
        std::vector<Call> calls;
        observed_calls=&calls;
        dream::sh4::set_hooks(&audit);
        out.ctx=initial;
        try {
            if(candidate) recovered(out.ctx,memory);
            else dispatch_original::fn_8c0c6338(out.ctx,memory);
        } catch(...) {
            dream::sh4::set_hooks(nullptr); observed_calls=nullptr; throw;
        }
        dream::sh4::set_hooks(nullptr); observed_calls=nullptr;
        check(memory.faults().total()==0,"natural IRQ memory fault");
        out.ram.assign(memory.ram(),memory.ram()+snapshot.size());
        out.calls=std::move(calls); out.polls=std::move(audit.polls);
        out.irqs=system.interrupts_delivered; out.rtes=audit.rtes;
        out.pending=system.intc.pending(dream::sh4::Irq::Tmu0);
        out.intevt=memory.intevt;
        out.saw_rte=audit.saw_rte; out.witness_r8=audit.r8_at_rte; out.witness_fr2=audit.fr2_at_rte;
        return out;
    };
    const auto original=run(false), candidate=run(true);
    const bool same_ctx=!std::memcmp(&original.ctx,&candidate.ctx,sizeof(Ctx));
    const bool same_ram=original.ram==candidate.ram;
    const bool same_access=original.accesses==candidate.accesses;
    const bool same_calls_vector=same_calls(original.calls,candidate.calls);
    const bool same_polls=original.polls==candidate.polls;
    const bool same_irq=original.irqs==candidate.irqs && original.rtes==candidate.rtes &&
        original.pending==candidate.pending && original.intevt==candidate.intevt;
    const bool witness_ok=original.saw_rte && candidate.saw_rte &&
        original.witness_r8==0x42u && candidate.witness_r8==0x42u &&
        std::memcmp(&original.witness_fr2,&candidate.witness_fr2,sizeof(float))==0 &&
        original.witness_fr2==1.0f;
    unsigned guards=0;
    auto bad_ctx=original.ctx; bad_ctx.cycles^=1u;
    if(std::memcmp(&bad_ctx,&original.ctx,sizeof(Ctx))!=0)++guards;
    auto bad_polls=original.polls;
    if(!bad_polls.empty()){bad_polls.front().cycles^=1u;if(!(bad_polls==original.polls))++guards;}
    auto bad_calls=original.calls;
    if(!bad_calls.empty()){bad_calls.front().context.r[15]^=4u;if(!same_calls(bad_calls,original.calls))++guards;}
    std::uint32_t witness_fr2_bits=0u;
    std::memcpy(&witness_fr2_bits,&original.witness_fr2,sizeof witness_fr2_bits);
    std::printf("RESULT NATURAL_IRQ_0C6338 ctx=%d ram=%d accesses=%d calls=%d polls=%d irq=%d "
                "guards=%u delta=%llu irqs=%llu rtes=%u pending=%d intevt=%08x "
                "original_accesses=%zu candidate_accesses=%zu polls_count=%zu calls_count=%zu "
                "first_poll=%08x last_poll=%08x witness=%d r8=%08x fr2=%08x\n",
        same_ctx,same_ram,same_access,same_calls_vector,same_polls,same_irq,guards,delta,
        static_cast<unsigned long long>(original.irqs),original.rtes,original.pending,original.intevt,
        original.accesses.size(),candidate.accesses.size(),original.polls.size(),original.calls.size(),
        original.polls.empty()?0u:original.polls.front().pc,
        original.polls.empty()?0u:original.polls.back().pc,
        witness_ok,original.witness_r8,witness_fr2_bits);
    if(!same_ctx){
        for(unsigned i=0;i<16;++i) if(original.ctx.r[i]!=candidate.ctx.r[i])
            std::fprintf(stderr,"irq r%u expected=%08x actual=%08x\n",i,original.ctx.r[i],candidate.ctx.r[i]);
        std::fprintf(stderr,"irq cycles expected=%llu actual=%llu pc expected=%08x actual=%08x sr expected=%08x actual=%08x\n",
            static_cast<unsigned long long>(original.ctx.cycles),static_cast<unsigned long long>(candidate.ctx.cycles),
            original.ctx.pc,candidate.ctx.pc,original.ctx.sr,candidate.ctx.sr);
    }
    if(!same_access){
        const auto n=std::min(original.accesses.size(),candidate.accesses.size());
        for(std::size_t i=0;i<n;++i) if(!(original.accesses[i]==candidate.accesses[i])){
            std::fprintf(stderr,"irq access %zu expected=%d/%u/%08x/%08x actual=%d/%u/%08x/%08x\n",i,
                original.accesses[i].write,original.accesses[i].width,original.accesses[i].address,original.accesses[i].value,
                candidate.accesses[i].write,candidate.accesses[i].width,candidate.accesses[i].address,candidate.accesses[i].value);
            break;
        }
    }
    if(!same_polls){
        const auto n=std::min(original.polls.size(),candidate.polls.size());
        for(std::size_t i=0;i<n;++i) if(!(original.polls[i]==candidate.polls[i])){
            std::fprintf(stderr,"irq poll %zu expected=%08x/%08x/%08x/%llu actual=%08x/%08x/%08x/%llu\n",i,
                original.polls[i].pc,original.polls[i].sp,original.polls[i].sr,static_cast<unsigned long long>(original.polls[i].cycles),
                candidate.polls[i].pc,candidate.polls[i].sp,candidate.polls[i].sr,static_cast<unsigned long long>(candidate.polls[i].cycles));
            break;
        }
    }
    if(!same_calls_vector) report_calls(candidate.calls,original.calls);
    return (same_ctx&&same_ram&&same_access&&same_calls_vector&&same_polls&&same_irq&&witness_ok&&guards>=2)?0:1;
}
static int run_natural_capture(dream::mem::DcMemory& memory,
                               const std::vector<unsigned char>& snapshot,
                               const char* ctx_path,const char* outdir,
                               std::uint32_t target) {
    auto ctx_image=load(ctx_path);
    check(ctx_image.size()==sizeof(Ctx),"wrong Ctx size");
    Ctx initial{}; std::memcpy(&initial,ctx_image.data(),sizeof initial);
    initial.pc=0x8c0c6338u;
    initial.next_event=~std::uint64_t{0};
    std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
    memory.set_fast_main_ram(memory.ram());
    bool captured=false;
    Ctx captured_ctx{}; uint32_t caller=0u, return_pc=0u;
    std::vector<unsigned char> captured_ram;
    dream::sh4::guest_call_hook=[&](Ctx& c, dream::Memory& m, std::uint32_t call_target) {
        if (call_target!=target || captured) return;
        captured=true; captured_ctx=c; caller=c.pc; return_pc=c.pr;
        auto& dc=static_cast<dream::mem::DcMemory&>(m);
        captured_ram.assign(dc.ram(),dc.ram()+snapshot.size());
    };
    dispatch_original::fn_8c0c6338(initial,memory);
    dream::sh4::guest_call_hook=nullptr;
    check(captured,"dispatcher did not call the requested target from this fixture");
    std::ofstream cpu(std::string(outdir)+"/entry.cpu.bin",std::ios::binary);
    std::ofstream ram(std::string(outdir)+"/entry.ram",std::ios::binary);
    std::ofstream meta(std::string(outdir)+"/entry.json");
    check(cpu && ram && meta,"cannot write capture output");
    cpu.write(reinterpret_cast<const char*>(&captured_ctx),sizeof captured_ctx);
    ram.write(reinterpret_cast<const char*>(captured_ram.data()),
              static_cast<std::streamsize>(captured_ram.size()));
    char target_hex[16]; std::snprintf(target_hex,sizeof target_hex,"0x%08X",target);
    meta << "{\n  \"target\": \"" << target_hex << "\",\n  \"caller_pc\": \"0x"
         << std::hex << caller << "\",\n  \"pr\": \"0x" << return_pc << std::dec
         << "\",\n  \"cycles\": " << static_cast<unsigned long long>(captured_ctx.cycles)
         << ",\n  \"ram_bytes\": " << captured_ram.size() << "\n}\n";
    std::printf("CAPTURED %08x caller=%08x pr=%08x cycles=%llu ram=%zu\n",
                target,caller,return_pc,static_cast<unsigned long long>(captured_ctx.cycles),
                captured_ram.size());
    return 0;
}
int main(int argc,char** argv) try {
#ifdef _WIN32
    AddVectoredExceptionHandler(1,veh);
#endif
    std::set_terminate([]{ std::fprintf(stderr,"TERMINATE\n"); std::abort(); });
    const bool natural=argc==5 && std::strcmp(argv[3],"--natural")==0;
    const bool natural_irq=argc>=5 && std::strcmp(argv[3],"--natural-irq")==0;
    const bool natural_capture=argc==6 && std::strcmp(argv[3],"--natural-capture")==0;
    const bool natural_capture_target=argc==7 && std::strcmp(argv[3],"--natural-capture-target")==0;
    check(argc==3 || (argc==4 && std::strcmp(argv[3],"--quick")==0) || natural || natural_irq ||
          natural_capture || natural_capture_target,
          "usage: verifier <ROM> <16MiB snapshot> [--quick | --natural <ctx.bin> | --natural-irq <ctx.bin> [delta] | --natural-capture <ctx.bin> <outdir> | --natural-capture-target <hex> <ctx.bin> <outdir>]");
    const bool quick=argc==4 && !natural && !natural_irq && !natural_capture && !natural_capture_target;
    auto image=load(argv[1]); auto snapshot=load(argv[2]);
    check(image.size()==0x800000 && snapshot.size()==0x1000000,"wrong ROM/snapshot size");
    // Entry-byte identity is a guard, not an invented function boundary.
    check(!std::memcmp(snapshot.data()+0xc6338,image.data()+0xc6338-0xff00,32),"dispatcher entry differs from ROM");
    dream::mem::DcMemory memory;
    std::vector<Access> accesses; std::vector<Call> calls;
    memory.watch_lo=0x0c000000; memory.watch_hi=0x0d000000;
    memory.on_ram_read=[&](auto address,auto value,unsigned width) { accesses.push_back({false,width,address,static_cast<std::uint32_t>(value)}); };
    memory.on_watch_write=[&](auto address,auto value,unsigned width) {
        accesses.push_back({true,width,address,value & (width==1?255u:width==2?65535u:~0u)});
    };
    observed_calls=&calls;
    // Every indirect target the three tables can reach, plus the direct site.
    std::vector<std::pair<std::uint32_t,dream::sh4::GuestFn>> overrides;
#define OVERRIDE(a) overrides.push_back({0x##a##u,&fn_##a});
    OVERRIDE(8c0c0acc) OVERRIDE(8c0c0ae6) OVERRIDE(8c0c1214) OVERRIDE(8c0c1578)
    OVERRIDE(8c0c17c8) OVERRIDE(8c0c1980) OVERRIDE(8c0c1a60) OVERRIDE(8c0c1c04)
    OVERRIDE(8c0c1d14) OVERRIDE(8c0c1db0) OVERRIDE(8c0c2354) OVERRIDE(8c0c24cc)
    OVERRIDE(8c0c2524) OVERRIDE(8c0c25b4) OVERRIDE(8c0c2758) OVERRIDE(8c0c2954)
    OVERRIDE(8c0c299c) OVERRIDE(8c0c2b24) OVERRIDE(8c0c2e58) OVERRIDE(8c0c3044)
    OVERRIDE(8c0c31cc) OVERRIDE(8c0c33d4) OVERRIDE(8c0c3584) OVERRIDE(8c0c3710)
    OVERRIDE(8c0c37dc) OVERRIDE(8c0c3960) OVERRIDE(8c0c3f04) OVERRIDE(8c0c40d0)
    OVERRIDE(8c0c428a) OVERRIDE(8c0c42cc) OVERRIDE(8c0c43c0) OVERRIDE(8c0c43d2)
    OVERRIDE(8c0c4576) OVERRIDE(8c0c45d0) OVERRIDE(8c0c46c0) OVERRIDE(8c0c4756)
    OVERRIDE(8c0c4884) OVERRIDE(8c0c496e) OVERRIDE(8c0c6200)
    OVERRIDE(8c0c4ace)
    OVERRIDE(8c0c4c32)
    OVERRIDE(8c0c4d9c)
    OVERRIDE(8c0c4f9c)
    OVERRIDE(8c0c5238)
    OVERRIDE(8c0c53e0)
    OVERRIDE(8c0c5588)
    OVERRIDE(8c0c56f4)
    OVERRIDE(8c0c5854)
    OVERRIDE(8c0c59e0)
    OVERRIDE(8c0c5b42)
    OVERRIDE(8c0c5c38)
#undef OVERRIDE
    overrides.push_back({0x8C0C3B34u,&fn_8c0c3b34});
    dream::sh4::set_function_overrides(overrides);
    // The interpreter only calls translated code natively when the target is in the function
    // table, and a native call is what gives every guest call its own host frame. Without it a
    // nested return to the same PR (0C6338 re-entered from 0C0AE6 at 0x8c0c6428) is
    // indistinguishable from the caller's own return and the run stops with the callee's frame
    // still allocated. Registering the same wrappers keeps the bodies interpreted while the
    // stack stays exact.
    std::vector<dream::sh4::FunctionEntry> table;
#define ENTRY(a) table.push_back({0x##a##u,&fn_##a,nullptr,0u,0u,nullptr});
    ENTRY(8c0c0acc) ENTRY(8c0c0ae6) ENTRY(8c0c1214) ENTRY(8c0c1578)
    ENTRY(8c0c17c8) ENTRY(8c0c1980) ENTRY(8c0c1a60) ENTRY(8c0c1c04)
    ENTRY(8c0c1d14) ENTRY(8c0c1db0) ENTRY(8c0c2354) ENTRY(8c0c24cc)
    ENTRY(8c0c2524) ENTRY(8c0c25b4) ENTRY(8c0c2758) ENTRY(8c0c2954)
    ENTRY(8c0c299c) ENTRY(8c0c2b24) ENTRY(8c0c2e58) ENTRY(8c0c3044)
    ENTRY(8c0c31cc) ENTRY(8c0c33d4) ENTRY(8c0c3584) ENTRY(8c0c3710)
    ENTRY(8c0c37dc) ENTRY(8c0c3960) ENTRY(8c0c3f04) ENTRY(8c0c40d0)
    ENTRY(8c0c428a) ENTRY(8c0c42cc) ENTRY(8c0c43c0) ENTRY(8c0c43d2)
    ENTRY(8c0c4576) ENTRY(8c0c45d0) ENTRY(8c0c46c0) ENTRY(8c0c4756)
    ENTRY(8c0c4884) ENTRY(8c0c496e) ENTRY(8c0c6200)
    ENTRY(8c0c4ace)
    ENTRY(8c0c4c32)
    ENTRY(8c0c4d9c)
    ENTRY(8c0c4f9c)
    ENTRY(8c0c5238)
    ENTRY(8c0c53e0)
    ENTRY(8c0c5588)
    ENTRY(8c0c56f4)
    ENTRY(8c0c5854)
    ENTRY(8c0c59e0)
    ENTRY(8c0c5b42)
    ENTRY(8c0c5c38)
#undef ENTRY
    dream::sh4::register_functions(table.data(),table.size());

    // Natural entry from a captured RAM+Ctx pair.  The synthetic sweep below
    // keeps its own registers; this mode is the bridge from the four R01
    // fixtures.  `--natural` disables IRQ; `--natural-irq` is the separate
    // real-IRQ contract with the same captured state.
    if (natural_capture) {
        return run_natural_capture(memory,snapshot,argv[4],argv[5],0x8C0C6200u);
    }
    if (natural_capture_target) {
        const auto target=static_cast<std::uint32_t>(std::strtoul(argv[4],nullptr,16));
        return run_natural_capture(memory,snapshot,argv[5],argv[6],target);
    }
    if (natural_irq) {
        auto ctx_image=load(argv[4]);
        const unsigned long long delta=argc==6?std::strtoull(argv[5],nullptr,0):0ull;
        return run_natural_irq(snapshot,ctx_image,delta);
    }
    if (natural) {
        auto ctx_image=load(argv[4]);
        check(ctx_image.size()==sizeof(Ctx),"wrong Ctx size");
        Ctx initial{}; std::memcpy(&initial,ctx_image.data(),sizeof initial);
        initial.pc=0x8c0c6338u;
        initial.next_event=~std::uint64_t{0};
        std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
        memory.set_fast_main_ram(memory.ram());
        memory.on_ram_read=[&](auto address,auto value,unsigned width) {
            accesses.push_back({false,width,address,static_cast<std::uint32_t>(value)});
        };
        memory.on_watch_write=[&](auto address,auto value,unsigned width) {
            accesses.push_back({true,width,address,value & (width==1?255u:width==2?65535u:~0u)});
        };
        observed_calls=&calls;
        accesses.clear(); calls.clear();
        memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto expected=initial;
        dispatch_original::fn_8c0c6338(expected,memory);
        check(!memory.journal_saw_device,"emitted reference touched non-RAM; not PASS");
        memory.journaling=false;
        const auto expected_accesses=accesses; const auto expected_calls=calls;
        std::vector<unsigned char> expected_ram(memory.ram(),memory.ram()+snapshot.size());
        memory.undo_journal();
        check(!std::memcmp(memory.ram(),snapshot.data(),snapshot.size()),"journal undo did not restore RAM");
        accesses.clear(); calls.clear();
        memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto actual=initial;
        recovered(actual,memory);
        check(!memory.journal_saw_device,"C body touched non-RAM; not PASS");
        memory.journaling=false;
        const bool same_ctx=!std::memcmp(&actual,&expected,sizeof(Ctx));
        const bool same_ram=!std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size());
        const bool same_access=accesses==expected_accesses;
        const bool same_call_vector=same_calls(calls,expected_calls);
        std::printf("RESULT NATURAL_0C6338 ctx=%d ram=%d accesses=%d calls=%d original_accesses=%zu candidate_accesses=%zu\n",
            same_ctx,same_ram,same_access,same_call_vector,expected_accesses.size(),accesses.size());
        if (!same_ctx) {
            for (unsigned i=0;i<16;++i) if (actual.r[i]!=expected.r[i])
                std::fprintf(stderr,"natural r%u expected=%08x actual=%08x\n",i,expected.r[i],actual.r[i]);
            std::fprintf(stderr,"natural cycles expected=%llu actual=%llu pc expected=%08x actual=%08x\n",
                (unsigned long long)expected.cycles,(unsigned long long)actual.cycles,expected.pc,actual.pc);
        }
        if (!same_access) {
            const auto n=std::min(accesses.size(),expected_accesses.size());
            for (std::size_t i=0;i<n;++i) if (!(accesses[i]==expected_accesses[i])) {
                std::fprintf(stderr,"natural access %zu expected=%d/%u/%08x/%08x actual=%d/%u/%08x/%08x\n",
                    i,expected_accesses[i].write,expected_accesses[i].width,expected_accesses[i].address,
                    expected_accesses[i].value,accesses[i].write,accesses[i].width,accesses[i].address,
                    accesses[i].value);
                break;
            }
        }
        return (same_ctx && same_ram && same_access && same_call_vector) ? 0 : 1;
    }

    unsigned cases=0,guards=0; std::array<unsigned,4> profiles{}; unsigned return_sites=0;
    const std::array<std::uint32_t,4> actors{0x8c197594u,0x8c198398u,0x8c19919cu,0x8c19bbecu};
    auto run_case=[&](std::uint32_t selector,std::uint32_t actor,unsigned profile,unsigned alias,
                      unsigned fast,unsigned alignment,unsigned words,unsigned gate) {
        static const char* only=std::getenv("CASE_ONLY");
        char label[96];
        std::snprintf(label,sizeof label,"%x/%x/%u/%u/%u/%u/%u/%u",selector,actor,profile,alias,fast,alignment,words,gate);
        if (only && std::strcmp(only,label)!=0) return;
        std::fprintf(stderr,"case start sel=%x actor=%x profile=%u alias=%u fast=%u align=%u words=%u gate=%u\n",
            selector,actor,profile,alias,fast,alignment,words,gate);
        memory.on_ram_read={}; memory.on_watch_write={};
        std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
        memory.set_fast_main_ram(fast?memory.ram():nullptr);
        const auto descriptor=memory.read32(actor+0xdcu);
        const auto context=memory.read32(0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        check(memory.read32(context+0x10u)==actor,"snapshot context/actor mismatch");
        const auto sp=alias?0xac00e000u:0x8c00e000u;
        const auto cursor=sp+4u+alignment*2u;
        memory.write32(sp,context);
        memory.write32(sp+4u,words?0xabcd8000u:0u);
        memory.write32(sp+8u,words?0x12347fffu:0u);
        auto flags=memory.read8(actor+0x59cu);
        memory.write8(actor+0x59cu,static_cast<std::uint8_t>((flags&~4u)|(gate?4u:0u)));
        if (profile==1) { memory.write32(context+0x10u,0u); memory.write16(0xeau,13u); }
        if (profile==2) memory.write16(0x8c193444u,256u);
        if (profile==3) {
            const auto index=memory.read16(0x8c193444u);
            check(index<256u,"snapshot task pool is already exhausted");
            const auto task=memory.read32(0x8c193044u+index*4u);
            check(task!=0u,"snapshot free task pointer is null");
            memory.write32(0x8c193044u+255u*4u,task);
            memory.write16(0x8c193444u,255u);
        }
        std::vector<unsigned char> before(memory.ram(),memory.ram()+snapshot.size());
        Ctx initial{}; initial.pc=0x8c0c6338; initial.pr=0x8c00f000;
        initial.cycles=(1ull<<33)+71; initial.next_event=~0ull;
        for (unsigned i=0;i<16;++i) initial.r[i]=0xa5000000u+i*0x10101u;
        initial.r[4]=0xabcd0000u|selector; initial.r[5]=context; initial.r[6]=cursor; initial.r[15]=sp;
        initial.mach=0x12345678; initial.macl=0x9abcdef0;
        for (unsigned i=0;i<16;++i) {
            const std::uint32_t fr=0x3f000001u+i*0x1234u,xf=0xbf000001u+i*0x4321u;
            std::memcpy(&initial.fr[i],&fr,4); std::memcpy(&initial.xf[i],&xf,4);
        }
        initial.fpul=0xa5a55a5a; initial.fpscr=0;
        for (unsigned i=0;i<8;++i) initial.r_bank[i]=0xbabe0000u+i;
        memory.on_ram_read=[&](auto a,auto v,unsigned n) { accesses.push_back({false,n,a,static_cast<std::uint32_t>(v)}); };
        memory.on_watch_write=[&](auto a,auto v,unsigned n) { accesses.push_back({true,n,a,v&(n==1?255u:n==2?65535u:~0u)}); };
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto expected=initial;
        dispatch_original::fn_8c0c6338(expected,memory);
        check(!memory.journal_saw_device,"emitted reference touched non-RAM; not PASS"); memory.journaling=false;
        const auto expected_accesses=accesses; const auto expected_calls=calls;
        std::vector<unsigned char> expected_ram(memory.ram(),memory.ram()+snapshot.size());
        // The journal is the restore mechanism, not a RAM memcpy: the run also writes the BIOS
        // window (0x59C is read through a null context pointer), and a RAM-only restore would
        // leak those bytes into the replay.
        memory.undo_journal();
        check(!std::memcmp(memory.ram(),before.data(),before.size()),"journal undo did not restore RAM");
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto actual=initial; recovered(actual,memory);
        check(!memory.journal_saw_device,"C body touched non-RAM; not PASS"); memory.journaling=false;
        if (std::memcmp(&actual,&expected,sizeof(Ctx))) {
            // The original bytes are the tiebreaker: whichever side they agree with is not the
            // transcription's fault.
            memory.undo_journal();
            auto probe=initial;
            dream::devinterp::Options po; po.call_translated=true; po.max_instructions=2000000;
            const auto pstop=dream::devinterp::run(probe,memory,initial.pr,po);
            probe.pc=expected.pc;
            std::fprintf(stderr,"probe stop=%d agrees_with=%s\n",(int)pstop,
                !std::memcmp(&probe,&expected,sizeof(Ctx))?"expected":
                !std::memcmp(&probe,&actual,sizeof(Ctx))?"actual":"neither");
            for (unsigned i=0;i<16;++i) if (actual.r[i]!=expected.r[i])
                std::fprintf(stderr,"ctx r%u expected=%08x actual=%08x\n",i,expected.r[i],actual.r[i]);
            std::fprintf(stderr,"cycles expected=%llu actual=%llu pc expected=%08x actual=%08x\n",
                static_cast<unsigned long long>(expected.cycles),static_cast<unsigned long long>(actual.cycles),expected.pc,actual.pc);
            report_calls(calls,expected_calls);
            throw std::runtime_error("C/emitted complete Ctx mismatch");
        }
        check(!std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()),"C/emitted full RAM mismatch including private stack");
        check(accesses==expected_accesses,"C/emitted ordered all-RAM accesses mismatch");
        if (!same_calls(calls,expected_calls)) report_calls(calls,expected_calls);
        check(same_calls(calls,expected_calls),"C/emitted callee entry context mismatch");
        // Seeded negative controls on context, the private frame and actor RAM, and the call contract.
        auto corrupt=actual; corrupt.cycles^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"cycle guard failed"); ++guards;
        corrupt=actual; corrupt.r[8]^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"register guard failed"); ++guards;
        corrupt=actual; corrupt.fpul^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"FPU guard failed"); ++guards;
        for (auto offset : {0x13dbe0u,(sp-40u+34u)&0x00ffffffu}) {
            memory.ram()[offset]^=1u; check(std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size())!=0,"RAM guard failed");
            memory.ram()[offset]^=1u; ++guards;
        }
        if (!calls.empty()) {
            auto corrupt_calls=calls; corrupt_calls.pop_back(); check(!same_calls(corrupt_calls,expected_calls),"call-list guard failed"); ++guards;
            corrupt_calls=calls; corrupt_calls[0].context.r[15]^=4u; check(!same_calls(corrupt_calls,expected_calls),"callee stack guard failed"); ++guards;
        }
        memory.undo_journal();
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto instructions=initial;
        dream::devinterp::Options options; options.call_translated=true; options.max_instructions=2000000;
        check(dream::devinterp::run(instructions,memory,initial.pr,options)==dream::devinterp::Stop::Returned,"whole original did not return");
        check(!memory.journal_saw_device,"whole original touched non-RAM; not PASS"); memory.journaling=false;
        check(instructions.pc==0x8c0c64f0u,"unexpected instruction return site; do not normalize it"); ++return_sites;
        instructions.pc=expected.pc; // Only explicit emitted-vs-instruction PC reporting difference.
        check(!std::memcmp(&instructions,&expected,sizeof(Ctx)),"whole instructions complete Ctx mismatch except explicit RTS PC normalization");
        check(!std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()),"whole instructions full RAM mismatch");
        ++cases; ++profiles[profile];
    };
    const std::vector<std::uint32_t> matrix = quick
        ? std::vector<std::uint32_t>{0x00u,0x60u,0xe0u,0x100u,0x1000u}
        : std::vector<std::uint32_t>{0x00u,0x07u,0x1au,0x3fu,0x60u,0x9fu,0xdfu,0xe0u,0xe1u,0xefu,0xffu,0x100u,0x107u,0x1000u};
    const std::array<std::uint32_t,4> actor_set = quick ? std::array<std::uint32_t,4>{0x8c197594u,0,0,0}
                                                        : actors;
    for (unsigned ai=0;ai<(quick?1u:4u);++ai)
    for (auto selector : matrix)
    for (unsigned profile=0;profile<(quick?1u:4u);++profile)
    for (unsigned alias=0;alias<(quick?1u:2u);++alias)
    for (unsigned fast=0;fast<(quick?1u:2u);++fast)
    for (unsigned alignment=0;alignment<(quick?1u:2u);++alignment)
    for (unsigned words=0;words<(quick?1u:2u);++words)
    for (unsigned gate=0;gate<(quick || profile!=0?1u:2u);++gate)
        run_case(selector,actor_set[ai],profile,alias,fast,alignment,words,gate);
    if (!quick) {
        std::vector<std::uint32_t> sweep;
        for (unsigned s=0;s<=95;++s) sweep.push_back(s);      // CAE8
        for (unsigned s=96;s<=223;++s) sweep.push_back(s);    // no table call
        for (unsigned s=224;s<=255;++s) sweep.push_back(s);   // EC94
        for (unsigned s=0x100;s<=0x107;++s) sweep.push_back(s); // CA70
        sweep.push_back(0x1000u);                              // direct 0C6200
        for (auto actor : actors) for (auto selector : sweep) run_case(selector,actor,0,0,0,0,0,0);
    }
    std::printf("PASS DISPATCHER_REGS cases=%u guards=%u full_ram_bytes=16777216 excluded_ram_bytes=0 complete_ctx=1 exact_callee_contexts=1 ordered_accesses=all_RAM fpscr=0\n",cases,guards);
    std::printf("PROFILES success=%u null_actor=%u first_allocation_fail=%u second_allocation_fail=%u RTS=%u\n",
        profiles[0],profiles[1],profiles[2],profiles[3],return_sites);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL DISPATCHER_REGS: %s\n",e.what()); return 1; }
