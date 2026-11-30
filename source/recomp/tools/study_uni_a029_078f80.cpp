// Original-instruction switch/timer study; no synthetic callee stubs.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
using dream::mem::DcMemory;
using dream::sh4::Ctx;
static void require(bool b,const char* s) { if(!b) throw std::runtime_error(s); }
int main(int argc,char** argv) try {
    require(argc==2,"usage: study <16MiB snapshot>");
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<unsigned char> seed((std::istreambuf_iterator<char>(in)),{});
    require(seed.size()==DcMemory::kRamSize,"bad snapshot");
    DcMemory m; std::memcpy(m.ram(),seed.data(),seed.size());
    m.watch_lo=0x0c000000u; m.watch_hi=0x0d000000u;
    constexpr std::uint32_t actor=0x8c197594u;
    constexpr std::array<std::uint16_t,13> cells{0,24,25,26,27,29,28,34,35,36,37,38,39};
    constexpr std::array<std::uint16_t,18> selectors{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,0x7fff,0x8000,0xffff};
    constexpr std::array<std::uint16_t,6> timers{0,1,2,0x7fff,0x8000,0xffff};
    unsigned cases=0,cells_calls=0,resets=0;
    auto execute=[&](std::uint16_t selector,std::uint16_t timer,std::uint32_t sp,bool prepare) {
        if(prepare) {
            m.write16(actor+1272u,selector); m.write16(actor+1270u,timer);
            m.write16(actor+656u,0xdead);
        }
        Ctx c{}; c.pc=0x8c078f80u; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=actor; c.r[8]=0x12345678u; c.next_event=~0ull;
        unsigned local_cells=0,local_resets=0;
        m.on_watch_write=[&](auto a,auto,unsigned w) {
            const auto p=a&0xffffffu, top=sp&0xffffffu;
            require((p>=top-28u && p+w<=top) || (p==(actor&0xffffffu)+656u && w==2) ||
                    (p>=(actor&0xffffffu)+1270u && p+w<=(actor&0xffffffu)+1274u),"unexpected write footprint");
        };
        m.journaling=true; m.journal_saw_device=false;
        dream::devinterp::Options o; o.call_translated=false; o.max_instructions=1;
        bool returned=false;
        for(unsigned steps=0;steps<1000;++steps) {
            if(c.pc==0x8c0cf610u) {
                require(selector<13 && c.r[4]==actor+652u && c.r[5]==2 && c.r[6]==cells[selector],"cell callee ABI");
                require(c.r[15]==sp-16u,"cell callee frame"); ++local_cells;
            }
            if(c.pc==0x8c079130u) {
                require(c.r[4]==actor && c.pr==0x8c0790f6u && c.r[15]==sp-16u,"reset callee ABI");
                ++local_resets;
            }
            const auto stop=dream::devinterp::run(c,m,0x8c00f000u,o);
            if(stop==dream::devinterp::Stop::Returned) { returned=true;break; }
            require(stop==dream::devinterp::Stop::StepLimit,"unexpected stop");
        }
        m.journaling=false; m.on_watch_write={};
        require(returned && !m.journal_saw_device && m.faults().total()==0,"run/device/fault");
        require(c.r[15]==sp && c.pr==0x8c00f000u && c.r[8]==0x12345678u,"restoration");
        require(local_cells==(selector<13?1u:0u) && local_resets==(timer==0?1u:0u),"switch/reset path count");
        require(m.read16(actor+1270u)==(timer?std::uint16_t(timer-1u):0u),"timer decrement");
        require(m.read16(actor+1272u)==(timer?selector:0u),"selector reset timing");
        if(selector<13) require(m.read16(actor+656u)==cells[selector],"cell write");
        else if(prepare) require(m.read16(actor+656u)==0xdead,"invalid selector changed cell");
        ++cases; cells_calls+=local_cells; resets+=local_resets;
    };
    for(auto selector:selectors) for(auto timer:timers) for(unsigned alias=0;alias<2;++alias) {
        execute(selector,timer,alias?0xac00dfe2u:0x8c00dfe0u,true); m.undo_journal();
    }
    // A timer 1 does not reset until the next call; cell clears one call later.
    execute(5,1,0x8c00dfe0u,true);
    require(m.read16(actor+656u)==29 && m.read16(actor+1272u)==5,"first temporal outcome");
    execute(5,0,0x8c00dfe0u,false);
    require(m.read16(actor+656u)==29 && m.read16(actor+1272u)==0,"second temporal outcome");
    execute(0,0,0x8c00dfe0u,false);
    require(m.read16(actor+656u)==0,"third temporal outcome");
    std::printf("PASS contract_078f80=%u original_cell_calls=%u original_reset_calls=%u temporal_calls=3 P1_P2_SP=1 original_instructions=1 recovered_C=0 natural_acceptance=0 full_equivalence_claimed=0\n",cases,cells_calls,resets);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what()); return 1; }
