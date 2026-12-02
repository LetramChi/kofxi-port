// Original instructions only. Discover reproducible supported dispatcher routes;
// rejected/faulting/limited probes remain explicit and are not verification PASS.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/system.h"
#include "dream/runtime/holly/g2dma.h"
#include "uni_event_holly_fixture.h"
#include <memory>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
using dream::mem::DcMemory;
using dream::sh4::Ctx;
static constexpr std::uint32_t actor=0x8c197594u,sp=0x8c00dfe0u;
static const std::set<std::uint32_t> callees{
    0x8c0c6338u,0x8c079918u,0x8c079a54u,0x8c0bc688u,0x8c0bc694u,0x8c0bc6d4u,0x8c0bc714u,0x8c0bc734u,
    0x8c0bca98u,0x8c0bcad0u,0x8c0bcb58u,0x8c0bcb90u,0x8c01ce54u,0x8c01cf44u,0x8c01cfa8u,
    0x8c01d114u,0x8c01d188u,0x8c01d23cu,0x8c01d66cu,0x8c01e202u,0x8c01e8fcu,0x8c020168u,0x8c020450u,
    0x8c09f0acu,0x8c0a04a8u,0x8c0a0576u,0x8c0a0648u,0x8c0a0a84u,0x8c0a0b28u,0x8c0a0dd6u,
    0x8c0a0e28u,0x8c0a0e9cu,0x8c0a377au,0x8c0a3806u,0x8c0a3a18u,0x8c0fc790u,0x8c0fc8b8u,0x8c0fc934u};
int main(int argc,char** argv) try {
    if(argc<3) throw std::runtime_error("usage: study <16MiB snapshot> <--scan|--scan-fpu|descriptor-hex> [--system|--system-g2|--system-holly] [--max-steps N] [--fpscr hex]");
    std::string profile;unsigned max_steps=100000;std::uint32_t fpscr=0;
    for(int i=3;i<argc;++i) {
        if(std::strcmp(argv[i],"--max-steps")==0 && i+1<argc) max_steps=static_cast<unsigned>(std::stoul(argv[++i]));
        else if(std::strcmp(argv[i],"--fpscr")==0 && i+1<argc) fpscr=static_cast<std::uint32_t>(std::stoul(argv[++i],nullptr,16));
        else if(profile.empty() && (std::strcmp(argv[i],"--system")==0 || std::strcmp(argv[i],"--system-g2")==0 || std::strcmp(argv[i],"--system-holly")==0)) profile=argv[i];
        else throw std::runtime_error("unknown/duplicate study option");
    }
    if(!max_steps || max_steps>5000000u) throw std::runtime_error("max-steps must be1..5000000");
    const bool use_system=!profile.empty(),use_holly=profile=="--system-holly";
    const bool use_g2=profile=="--system-g2" || use_holly;
    std::ifstream in(argv[1],std::ios::binary);std::vector<unsigned char> seed((std::istreambuf_iterator<char>(in)),{});
    if(seed.size()!=DcMemory::kRamSize) throw std::runtime_error("bad snapshot");
    std::vector<std::uint32_t> descriptors;
    if(std::strcmp(argv[2],"--scan")==0) {
        for(unsigned type=0;type<8;++type) for(unsigned low=0;low<32;++low) descriptors.push_back((type<<8)|low);
    } else if(std::strcmp(argv[2],"--scan-fpu")==0) {
        for(unsigned mask=1;mask<16;++mask) descriptors.push_back((mask<<20)|0x100u);
    } else descriptors.push_back(static_cast<std::uint32_t>(std::stoul(argv[2],nullptr,16)));
    unsigned successes=0,rejections=0,limited=0,failed=0;std::set<std::uint32_t> all_callees;
    for(auto descriptor:descriptors) {
        DcMemory bare;dream::System system;auto& m=use_system?system.memory:bare;
        dream::holly::G2Dma g2(system.sched,system.holly,system.memory);
        if(use_g2) m.map_mmio(dream::holly::G2Dma::kBase,dream::holly::G2Dma::kEnd,&g2);
        std::unique_ptr<EventHollyFixture> holly;
        if(use_holly) holly=std::make_unique<EventHollyFixture>(system);
        std::memcpy(m.ram(),seed.data(),seed.size());
        // Explicit intervention opens the initial gate; never claim natural input.
        m.write16(0x8c27cb64u,0);m.write8(0x8c3599abu,0);
        m.watch_lo=0x0c000000u;m.watch_hi=0x0d000000u;
        m.journaling=true;m.journal_saw_device=false;
        std::set<std::uint32_t> reached,writes;std::uint32_t minimum_sp=sp;
        m.on_watch_write=[&](auto a,auto,unsigned width) {for(unsigned i=0;i<width;++i) writes.insert((a+i)&0xffffffu);};
        Ctx local{};auto& c=use_system?system.ctx:local;c={};
        c.pc=0x8c0a2060u;c.pr=0x8c00f000u;c.r[15]=sp;c.r[4]=descriptor;c.r[5]=actor;
        c.r[8]=0x12345678u;c.next_event=~0ull;
        c.fpscr=fpscr;
        unsigned device_accesses=0;
        if(use_system) {
            system.install();auto advance=m.on_device_access;
            m.on_device_access=[advance,&device_accesses]{++device_accesses;advance();};
        }
        dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
        dream::devinterp::Stats stats{};bool returned=false;std::string error;
        std::uint32_t indirect=0,context_after=actor;bool indirect_entered=false;
        unsigned loop_entries=0,fmacs=0;
        try {
            for(unsigned steps=0;steps<max_steps;++steps) {
                minimum_sp=std::min(minimum_sp,c.r[15]);
                if(callees.count(c.pc)) reached.insert(c.pc);
                if(c.pc==0x8c0a2578u) ++loop_entries;
                if(c.pc==0x8c0a25aeu || c.pc==0x8c0a25cau || c.pc==0x8c0a2602u || c.pc==0x8c0a261eu) ++fmacs;
                if(c.pc==0x8c0a20eeu) {
                    indirect=c.r[3];indirect_entered=true;
                    if(c.r[5]!=sp-156u+132u || c.r[4]!=descriptor)
                        throw std::runtime_error("type5 live frame ABI mismatch");
                }
                if(c.pc==0x8c0a20f2u && indirect_entered) context_after=m.read32(sp-156u+132u);
                dream::devinterp::Stats step_stats{};
                const auto stop=dream::devinterp::run(c,m,0x8c00f000u,options,&step_stats);
                stats.instructions+=step_stats.instructions;
                if(stop==dream::devinterp::Stop::Returned) {returned=true;break;}
                if(m.faults().total() || (!use_system && m.journal_saw_device)) break;
            }
        } catch(const std::exception& e) {error=e.what();}
        m.on_watch_write={};
        if(returned && error.empty() && (c.r[15]!=sp || c.pr!=0x8c00f000u || c.r[8]!=0x12345678u))
            error="returned dispatcher SP/PR/r8 contract mismatch";
        const bool clean=returned && !m.faults().total() && (use_system || !m.journal_saw_device) && error.empty();
        const char* outcome=clean?(c.r[0]==0xffffffffu?"reject":"success"):error.empty() && !m.faults().total()?"limit":"fault";
        if(clean && c.r[0]!=0xffffffffu) ++successes;else if(clean) ++rejections;
        else if(std::strcmp(outcome,"limit")==0) ++limited;else ++failed;
        unsigned outside_stack=0;for(auto a:writes) outside_stack+=a<(minimum_sp&0xffffffu) || a>=(sp&0xffffffu);
        const auto faults=m.faults().records();
        std::printf("PROBE descriptor=%08x outcome=%s r0=%08x pc=%08x instructions=%llu frame_bytes=%u writes=%zu outside_stack=%u faults=%llu first_fault=%08x device_accesses=%u indirect=%08x context_after=%08x fpscr=%08x loop_entries=%u fmacs=%u callees=",
            descriptor,outcome,c.r[0],c.pc,static_cast<unsigned long long>(stats.instructions),sp-minimum_sp,writes.size(),outside_stack,
            static_cast<unsigned long long>(m.faults().total()),faults.empty()?0u:faults.front().addr,device_accesses,indirect,context_after,fpscr,loop_entries,fmacs);
        for(auto target:reached) {std::printf("%08x,",target);all_callees.insert(target);}
        if(!error.empty()) std::printf(" error=%s",error.c_str());
        std::printf("\n");
    }
    std::printf("SCAN probes=%zu success=%u rejected=%u limited=%u faulted=%u inventory_targets_reached=%zu core_System_reset_devices=%u real_G2_reset=%u real_Holly_PVR_DMAC_reset=%u step_call_limit=%u FPSCR=%u original_instructions=1 initial_gate_opened=1 recovered_dispatcher_C=0 natural_acceptance=0 independent_CPU=0\n",
        descriptors.size(),successes,rejections,limited,failed,all_callees.size(),use_system,use_g2,use_holly,max_steps,fpscr);
    return 0;
} catch(const std::exception& e) {std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}
