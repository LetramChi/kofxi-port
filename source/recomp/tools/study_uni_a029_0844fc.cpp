// Contract study only: execute original instructions, not a recovered C body.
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
static constexpr std::uint32_t actor=0x8c197594u, sp=0x8c00dfe0u;
static std::uint32_t scale(std::uint32_t v,std::uint32_t f) {
    // Three low-32 products and logical shifts, NOT signed 64-bit v*f>>16.
    return std::uint32_t(std::int32_t(std::int16_t(v>>16)))*f+
        (((v>>8 & 255u)*f)>>8)+(((v&255u)*f)>>16);
}
static void run(Ctx& c,DcMemory& m) {
    dream::devinterp::Options o; o.call_translated=false; o.max_instructions=10000;
    m.journaling=true; m.journal_saw_device=false;
    require(dream::devinterp::run(c,m,c.pr,o)==dream::devinterp::Stop::Returned,"instructions did not return");
    m.journaling=false;
    require(!m.journal_saw_device && m.faults().total()==0,"non-RAM access/fault");
    require(c.r[15]==sp && c.pr==0x8c00f000u,"SP/PR not restored");
}
static std::uint16_t trunc_fixed(std::uint32_t v) {
    if(std::int32_t(v)<0) v+=0xffffu;
    return std::uint16_t(v>>16);
}
int main(int argc,char** argv) try {
    require(argc==2,"usage: study <16MiB snapshot>");
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<unsigned char> seed((std::istreambuf_iterator<char>(in)),{});
    require(seed.size()==DcMemory::kRamSize,"bad snapshot");
    DcMemory m; std::memcpy(m.ram(),seed.data(),seed.size());
    m.watch_lo=0x0c000000u; m.watch_hi=0x0d000000u;
    constexpr std::array<std::uint32_t,5> gates{0u,0x400u,0x2000u,0x10000u,0x80000u};
    unsigned cases=0, nonzero_returns=0, leaf_cases=0, fpu_cases=0;
    // Low-two-bit flags: all four combinations on both axes, no FPU bit 0x10.
    for(auto gate:gates) for(unsigned flags=0;flags<16;++flags)
    for(unsigned direction=0;direction<4;++direction) for(unsigned latch=0;latch<4;++latch) {
        std::memset(m.ram()+(actor&0xffffffu),0,0x300u);
        const unsigned fx=flags&3u, fy=flags>>2;
        m.write16(actor,100); m.write16(actor+2u,std::uint16_t(-100));
        m.write8(actor+48u,std::uint8_t(fx)); m.write8(actor+49u,std::uint8_t(fy));
        m.write32(actor+24u,0x18000u); m.write32(actor+28u,0xfffec000u);
        m.write32(actor+32u,0x1000u); m.write32(actor+36u,0xffffe000u);
        m.write32(actor+40u,3); m.write32(actor+44u,std::uint32_t(-2));
        m.write32(actor+52u,0x8000u); m.write32(actor+56u,0x8000u);
        m.write32(actor+72u,0x4000u); m.write32(actor+76u,0xffffc000u);
        m.write32(actor+104u,0x18000u); m.write32(actor+108u,0x2000u);
        m.write8(actor+112u,std::uint8_t(latch&1u)); m.write32(actor+116u,0x8000u);
        m.write16(actor+18u,0x1234); m.write16(actor+20u,0x5678);
        m.write16(actor+60u,0x1234); m.write16(actor+62u,0x5678);
        m.write32(actor+0x270u,gate); m.write8(actor+0x268u+31u,std::uint8_t(latch<<6));
        unsigned writes=0;
        m.on_watch_write=[&](auto a,auto,unsigned width) {
            const auto p=a&0xffffffu;
            require((p>=(actor&0xffffffu) && p+width<=(actor&0xffffffu)+120u) ||
                    (p>=(sp&0xffffffu)-68u && p+width<=(sp&0xffffffu)),"write outside actor/frame footprint");
            ++writes;
        };
        Ctx c{}; c.pc=0x8c0844fcu; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=actor; c.r[5]=actor+0x268u;
        // Upper bits are discarded; byte high-two bits exercise orientation XOR.
        const auto byte=std::uint8_t(((direction^3u)<<6)|3u);
        c.r[6]=0xa5a50000u|byte; c.r[8]=0xdeadbeefu; c.next_event=~0ull;
        run(c,m); m.on_watch_write={};
        require(c.r[8]==0xdeadbeefu && writes>0,"callee-save/write check");
        std::array<std::uint16_t,2> pos{100,std::uint16_t(-100)};
        if(!gate) for(unsigned axis=0;axis<2;++axis) {
            const auto v=axis?0xfffec000u:0x18000u;
            const auto acc=axis?0xffffe000u:0x1000u;
            const auto disp=axis?std::uint32_t(-2):3u;
            const auto frac=axis?0xffffc000u:0x4000u;
            const auto f=axis?fy:fx;
            const bool plus=(direction&(axis?1u:2u))!=0;
            const auto p=std::uint16_t(std::uint32_t(pos[axis])+(plus?2u*disp:0u-2u*disp));
            const auto fixed=(std::uint32_t(std::int32_t(std::int16_t(p)))<<16)+frac+(plus?2u*v:0u-2u*v);
            pos[axis]=trunc_fixed(fixed);
            const auto rem=std::int32_t(fixed)<0?0u-((0u-fixed)&0xffffu):fixed&0xffffu;
            require(m.read32(actor+72u+4u*axis)==rem,"signed fractional remainder");
            require(m.read32(actor+40u+4u*axis)==0 && m.read32(actor+80u+4u*axis)==0,"axis transient clear");
            require(m.read32(actor+24u+4u*axis)==((f&2u)?scale(v,0x8000u):(f&1u)?v+acc:v),"velocity update");
        }
        require(m.read16(actor+10u)==100 && m.read16(actor+12u)==std::uint16_t(-100),"pre-movement coordinates");
        for(unsigned axis=0;axis<2;++axis) {
            const auto p=pos[axis];
            require(m.read16(actor+axis*2u)==p && m.read16(actor+14u+axis*2u)==p,"current coordinates");
            require(m.read16(actor+60u+axis*2u)==((axis?fy:fx)?p:axis?0x5678:0x1234),"conditional backup");
            require(m.read16(actor+18u+axis*2u)==((latch&(axis?1u:2u))?axis?0x5678:0x1234:p),"state latch");
        }
        require(m.read32(actor+104u)==(gate?0x18000u:(latch&1u)?scale(0x18000u,0x8000u):0x1a000u),"extra channel");
        nonzero_returns+=c.r[0]!=0; ++cases;
        m.undo_journal(); // Restore executed writes; next case explicitly prepares its input.
    }
    constexpr std::array<std::uint32_t,8> values{0u,1u,0x7fffu,0x8000u,0xffffu,0x7fffffffu,0x80000000u,0xffffffffu};
    for(auto v:values) for(auto f:values) {
        Ctx c{}; c.pc=0x8c0840fau; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=v; c.r[5]=f; c.next_event=~0ull;
        run(c,m); require(c.r[0]==scale(v,f),"0840FA three-product arithmetic");
        m.undo_journal(); ++leaf_cases;
    }
    // PR=0 spring/limit path: both bound signs, both axes, every orientation.
    for(unsigned signs=0;signs<4;++signs) for(unsigned direction=0;direction<4;++direction) {
        std::memset(m.ram()+(actor&0xffffffu),0,0x300u);
        m.write16(actor,100); m.write16(actor+2u,std::uint16_t(-100));
        m.write8(actor+48u,0x10); m.write8(actor+49u,0x10);
        m.write32(actor+24u,0x18000u); m.write32(actor+28u,0xfffec000u);
        m.write32(actor+32u,0x1000u); m.write32(actor+36u,0xffffe000u);
        for(unsigned axis=0;axis<2;++axis) {
            m.write16(actor+88u+2u*axis,(signs&(1u<<axis))?0xffffu:1u);
            m.write32(actor+92u+4u*axis,0x40000u);
        }
        Ctx c{}; c.pc=0x8c0844fcu; c.pr=0x8c00f000u; c.r[15]=sp;
        c.r[4]=actor; c.r[5]=actor+0x268u; c.r[6]=direction; c.next_event=~0ull;
        run(c,m);
        for(unsigned axis=0;axis<2;++axis) {
            const auto v=axis?0xfffec000u:0x18000u;
            const auto signed_v=(signs&(1u<<axis))?0u-v:v;
            const auto base=std::uint32_t(std::int32_t(axis?-100:100))<<16;
            const auto fixed=base+((direction&(axis?1u:2u))?2u*signed_v:0u-2u*signed_v);
            require(m.read16(actor+axis*2u)==trunc_fixed(fixed),"FPU-path position");
            require(m.read32(actor+92u+4u*axis)==0x40000u+signed_v,"signed spring accumulator");
            require(m.read16(actor+88u+2u*axis)==((signs&(1u<<axis))?1u:0xffffu),"FPU limit sign flip");
            require(m.read32(actor+24u+4u*axis)==v+(axis?0xffffe000u:0x1000u),"spring acceleration");
        }
        require(c.fpscr==0 && c.fpul!=0,"PR=0 FPU path not observed");
        m.undo_journal(); ++fpu_cases;
    }
    // A historical RAM input, but synthetic CPU entry: not a natural capture.
    std::memcpy(m.ram(),seed.data(),seed.size());
    const auto x=m.read16(actor), y=m.read16(actor+2u);
    Ctx captured{}; captured.pc=0x8c0844fcu; captured.pr=0x8c00f000u; captured.r[15]=sp;
    captured.r[4]=actor; captured.r[5]=actor+0x268u;
    captured.r[6]=m.read8(actor+0x268u+27u); captured.next_event=~0ull;
    run(captured,m);
    require(m.read16(actor+10u)==x && m.read16(actor+12u)==y,"captured RAM backup contract");
    require(m.read16(actor+14u)==m.read16(actor) && m.read16(actor+16u)==m.read16(actor+2u),"captured RAM post coordinates");
    std::printf("PASS contract_0844fc=%u leaf_0840fa=%u spring_PR0=%u captured_RAM_synthetic_CPU=1 nonzero_returns=%u original_instructions=1 recovered_C=0 PR1_tested=0 natural_acceptance=0 full_equivalence_claimed=0\n",cases,leaf_cases,fpu_cases,nonzero_returns);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL %s\n",e.what()); return 1; }
