// Original-instruction composition study; indirect callees remain real code.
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
    constexpr std::uint32_t actor=0x8c197594u, sp=0x8c00dfe0u;
    constexpr std::array<std::uint32_t,6> descs{0,0x100,0x200,0x300,0x8000,0x40000};
    constexpr std::array<std::uint32_t,4> states{0,0x20,0xdb600,0xdb620};
    constexpr std::array<std::uint16_t,5> timers{0,1,0x7fff,0x8000,0xffff};
    constexpr std::array<std::uint32_t,6> targets{0x8c0a5bf0,0x8c087caa,0x8c0b1a16,0x8c0b1a64,0x8c0b1ab4,0x8c0b1b94};
    constexpr std::array<std::uint32_t,8> indirect{0x8c0b1b00,0x8c0b1b1e,0x8c0b1b44,0x8c0b1b64,0x8c0b1be0,0x8c0b1bfe,0x8c0b1c24,0x8c0b1c46};
    for(unsigned i=0;i<8;++i) require(m.read32(0x8c12c214u+i*4u)==indirect[i],"historical dispatch table differs");
    unsigned cases=0,transfer_cases=0,indirect_calls=0;
    for(auto desc:descs) for(unsigned camera=0;camera<4;++camera)
    for(auto state:states) for(unsigned selection=0;selection<16;++selection) {
        std::memset(m.ram()+(actor&0xffffffu),0,1600);
        m.write32(actor+220u,desc); m.write32(actor+624u,state);
        m.write16(actor,100); m.write16(actor+10u,11); m.write16(actor+14u,12);
        m.write16(actor+18u,13); m.write16(actor+60u,14);
        m.write32(actor+1500u,0x8cde0000u); m.write16(0x8cde0020u,1);
        m.write8(0x8c12a91du,std::uint8_t(camera<<2)); m.write16(0x8c27cad2u,7);
        const auto timer=timers[selection%5u];
        m.write16(actor+922u,timer); m.write16(actor+924u,timer);
        m.write8(actor+926u,std::uint8_t((selection&3u)<<6));
        m.write8(actor+929u,std::uint8_t((selection>>2)<<2));
        m.write16(actor+932u,0xa5a5u);
        m.write32(0x8c27cbdcu,100); m.write32(0x8c27cbe0u,50);
        m.write8(0x8c27cba9u,0); // Count=0 for the real 0A3BBE helper.
        constexpr std::array<std::int16_t,6> delta{-2,3,5,-1,2,4};
        for(unsigned i=0;i<6;++i) m.write16(actor+1242u+i*2u,std::uint16_t(delta[i]));
        Ctx c{}; c.pc=0x8c076808u; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=actor; c.r[8]=0xdeadbeefu; c.next_event=~0ull;
        std::vector<std::uint32_t> seen;
        unsigned local_indirect=0;
        m.on_watch_write=[&](auto a,auto,unsigned w) {
            const auto p=a&0xffffffu;
            require((p>=(actor&0xffffffu) && p+w<=(actor&0xffffffu)+1600u) ||
                    (p>=0xdf90u && p+w<=0xdfe0u) ||
                    (p>=0x27cbdcu && p+w<=0x27cbe4u),"unexpected write footprint");
        };
        m.journaling=true; m.journal_saw_device=false;
        dream::devinterp::Options o; o.call_translated=false; o.max_instructions=1;
        bool returned=false;
        for(unsigned steps=0;steps<30000;++steps) {
            for(auto t:targets) if(c.pc==t) {
                require(c.r[4]==actor && c.r[15]==sp-8u,"direct callee actor/frame");
                seen.push_back(t);
            }
            for(auto t:indirect) if(c.pc==t) { require(c.r[4]==actor,"indirect actor ABI"); ++local_indirect; }
            const auto stop=dream::devinterp::run(c,m,0x8c00f000u,o);
            if(stop==dream::devinterp::Stop::Returned) { returned=true; break; }
            require(stop==dream::devinterp::Stop::StepLimit,"unexpected stop");
        }
        m.journaling=false; m.on_watch_write={};
        require(returned && !m.journal_saw_device && m.faults().total()==0,"run/fault/device");
        require(c.r[15]==sp && c.pr==0x8c00f000u && c.r[8]==0xdeadbeefu,"restoration");
        std::vector<std::uint32_t> wanted;
        for(unsigned i=(desc&0x300u)?0:1;i<targets.size();++i) wanted.push_back(targets[i]);
        require(seen==wanted,"direct call order");
        require(local_indirect==((state&0x20u)?2u:0u),"two dispatch gates");
        const bool shift=(desc&0x8300u)?(camera&1u)!=0:(camera&2u)!=0;
        require(m.read16(actor)==(shift?93u:100u),"camera subtraction");
        constexpr std::array<unsigned,4> copies{10,14,18,60};
        for(unsigned i=0;i<copies.size();++i) require(m.read16(actor+copies[i])==(shift?93u:11u+i),"camera backups");
        const auto next=(timer && !(state&0xdb600u))?std::uint16_t(timer-1u):timer;
        require(m.read16(actor+922u)==next && m.read16(actor+924u)==next,"timer signed boundary/gate");
        auto word=0xa5a5u;
        if(state&0x20u) {
            switch(selection&3u) { case 1:word&=~6u;break; case 2:word|=4u;break; case 3:word=(word|4u)&~2u;break; }
            switch(selection>>2) { case 1:word&=~0x300u;break; case 2:word|=0x200u;break; case 3:word=(word|0x200u)&~0x100u;break; }
        }
        require(m.read16(actor+932u)==word,"indirect mask effects");
        const bool transfer=(desc&0x300u)!=0;
        require(m.read32(0x8c27cbdcu)==(transfer?106u:100u) && m.read32(0x8c27cbe0u)==(transfer?55u:50u),"resource delta transfer");
        for(unsigned i=0;i<6;++i) require(m.read16(actor+1242u+i*2u)==(transfer?0u:std::uint16_t(delta[i])),"delta clear");
        transfer_cases+=transfer; indirect_calls+=local_indirect; ++cases; m.undo_journal();
    }
    std::printf("PASS contract_076808=%u resource_transfer=%u original_indirect_calls=%u original_instructions=1 recovered_C=0 alternate_side_tested=0 natural_acceptance=0 full_equivalence_claimed=0\n",cases,transfer_cases,indirect_calls);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what()); return 1; }
