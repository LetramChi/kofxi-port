// Original-instruction queue contract; no stubs, recovered C or runtime override.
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
    constexpr std::uint32_t count_addr=0x8c217958u, table=0x8c21795cu, owners=0x8cdd0000u;
    constexpr std::array<unsigned,6> counts{0,1,2,127,128,255};
    unsigned cases=0,total_calls=0,interventions=0;
    for(unsigned mode=0;mode<4;++mode) for(auto count:counts) for(unsigned alias=0;alias<2;++alias) {
        const auto sp=alias?0xac00dfe2u:0x8c00dfe0u;
        for(unsigned i=0;i<255;++i) {
            m.write32(table+i*8u,owners+i*32u);
            m.write32(table+i*8u+4u,0xabcd0f00u|i);
            m.write32(owners+i*32u+16u,0x8c197594u+i*4u);
        }
        m.write8(count_addr,std::uint8_t(count));
        // Modes 0/2/3 take a real early reject; mode 1 rejects unsupported type F.
        m.write16(0x8c27cb64u,mode==1?0:2); m.write8(0x8c3599abu,mode==1?0:1);
        m.write32(0x8c3599b8u,0x12345678u); m.write8(0x8c12b327u,0x12);
        Ctx c{}; c.pc=0x8c08258cu; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=0xdeadbeefu; c.r[8]=0x12345678u; c.next_event=~0ull;
        unsigned calls=0,reloads=0; bool in_callee=false,changed=false;
        m.on_ram_read=[&](auto a,auto,unsigned w) {
            if((a&0x1fffffffu)==(count_addr&0x1fffffffu) && w==1) ++reloads;
        };
        m.on_watch_write=[&](auto a,auto,unsigned w) {
            const auto p=a&0xffffffu, top=sp&0xffffffu;
            require((p>=top-176u && p+w<=top) || (p==(count_addr&0xffffffu) && w==1) ||
                    (mode==1 && ((p==0x3599b8u && w==4) || (p==0x12b327u && w==1))),"unexpected write footprint");
        };
        m.journaling=true; m.journal_saw_device=false;
        dream::devinterp::Options o; o.call_translated=false; o.max_instructions=1;
        bool returned=false;
        for(unsigned steps=0;steps<100000;++steps) {
            if(c.pc==0x8c0a2060u) {
                require(calls<255 && c.r[4]==(0xabcd0f00u|calls) &&
                        c.r[5]==0x8c197594u+calls*4u,"queue order/ABI mismatch");
                require(c.pr==0x8c0825bau && c.r[15]==sp-16u,"callee PR/frame mismatch");
                ++calls; in_callee=true;
            }
            if(c.pc==0x8c0825bau && in_callee) {
                require(c.r[0]==0xffffffffu && c.r[8]==0x12345678u,"real reject return/callee-save");
                in_callee=false;
                // Explicit fixture intervention, not an observed producer behavior.
                if(!changed && mode>=2) {
                    m.write8(count_addr,mode==2?0:3);
                    changed=true; ++interventions;
                }
            }
            const auto stop=dream::devinterp::run(c,m,0x8c00f000u,o);
            if(stop==dream::devinterp::Stop::Returned) { returned=true; break; }
            require(stop==dream::devinterp::Stop::StepLimit,"unexpected instruction stop");
        }
        m.journaling=false; m.on_watch_write={}; m.on_ram_read={};
        require(returned && !m.journal_saw_device && m.faults().total()==0,"run failed/non-RAM/fault");
        const auto wanted=count==0?0u:mode==2?1u:mode==3?3u:count;
        require(calls==wanted && reloads==calls+1u,"count was not reread each iteration");
        require(c.r[0]==0 && c.r[15]==sp && c.pr==0x8c00f000u && m.read8(count_addr)==0,"queue cleanup/result");
        if(mode==1 && count) require(m.read32(0x8c3599b8u)==0 && m.read8(0x8c12b327u)==255,"unsupported type side effects");
        for(unsigned i=0;i<255;++i) require(m.read32(table+i*8u)==owners+i*32u &&
            m.read32(table+i*8u+4u)==(0xabcd0f00u|i),"queue records changed");
        m.undo_journal(); ++cases; total_calls+=calls;
    }
    std::printf("PASS queue_08258c=%u original_0a2060_calls=%u count_interventions=%u full_byte_count=255 P1_P2_SP=1 original_instructions=1 recovered_C=0 dispatcher_supported_types_tested=0 natural_acceptance=0 full_equivalence_claimed=0\n",cases,total_calls,interventions);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what()); return 1; }
