// Differential semantics for 0x8C08D170, single precision only.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include "../devices/uni_creation_counter_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access { bool write; unsigned width; uint32_t address,value;
    bool operator==(const Access&) const = default; };
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v) { trace.push_back({false,w,a,v}); }
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v) { trace.push_back({true,w,a,v}); }
extern "C" uint32_t uni_extern_8c079a54(uint32_t) { throw std::runtime_error("Unexpected bridge"); }
int main(int argc,char** argv) try {
    if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<char> image(std::istreambuf_iterator<char>(file),{});
    if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)
        throw std::runtime_error("Invalid image");
    dream::mem::DcMemory memory;
    std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());
    hal_mem_set_ram(memory.ram());
    memory.watch_lo=0x0C000000u; memory.watch_hi=0x0D000000u;
    dream::devinterp::Options options; options.call_translated=false; options.max_instructions=256;
    const bool abi=std::getenv("KOFXI_VERIFY_CREATION_COUNTER_ABI")!=nullptr;
    unsigned cases=0;
    for(unsigned field=0;field<16;++field) for(unsigned row : {0u,1u,127u,255u})
    for(unsigned selector=0;selector<256;++selector) for(unsigned old=0;old<256;++old) {
        if(abi && old!=0u && old!=1u && old!=127u && old!=255u)continue;
        memory.on_ram_read={}; memory.on_watch_write={};
        const auto descriptor=(field<<2u)|0xA5000003u;
        const auto lookup=0x8C217F2Cu+((descriptor&12u)>>2u)*3u+((descriptor&48u)>>4u);
        const auto type=selector&127u;
        const auto actual_row=(type==9u || type==10u)?0u:row;
        const auto counter=0x8C217F45u+actual_row*22u+type*2u+(selector>>7u);
        const auto table=0x8C12AAE4u+actual_row*44u+type*4u;
        memory.write8(lookup,static_cast<uint8_t>(row));
        memory.write8(counter,static_cast<uint8_t>(old));
        // Finite signed base values, plus the original literal multiplier.
        float base=static_cast<float>(static_cast<int>(field)-8)*0.25f;
        uint32_t base_bits; std::memcpy(&base_bits,&base,4); memory.write32(table,base_bits);
        auto observed=[&](uint32_t a) { return a==lookup || a==counter || a==table || a==0x8C08D268u; };
        trace.clear();
        memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n) {
            if(observed(a)||(abi&&a>=0x8C00DFF0u&&a<0x8C00E000u)) trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});
        };
        memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n) {
            if(a==counter || (abi&&a>=0x8C00DFF0u&&a<0x8C00E000u)) trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});
            else if((a&0xFFFFFFu)>=0x100000u) throw std::runtime_error("Unexpected external write");
        };
        dream::sh4::Ctx ctx{}; ctx.pc=0x8C08D170u;ctx.pr=0x8C00F000u;
        for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
        ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
        ctx.r[15]=0x8C00E000u;ctx.r[4]=descriptor;ctx.r[5]=selector|0xABCD0000u;
        ctx.next_event=~0ull;
        const auto initial=ctx;
        std::memset(memory.ram()+0xDFF0u,0xA5,16u);
        if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)
            throw std::runtime_error("Native did not return");
        uint32_t expected;std::memcpy(&expected,&ctx.fr[0],4);
        const auto native_trace=trace;
        auto semantic_trace=trace;std::erase_if(semantic_trace,[](const Access& a){return a.address>=0x8C00DFF0u&&a.address<0x8C00E000u;});
        const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
        memory.on_ram_read={};memory.on_watch_write={};
        const auto native_counter=memory.read8(counter);
        memory.write8(counter,static_cast<uint8_t>(old));trace.clear();
        float result=uni_8c08d170(descriptor,selector|0xABCD0000u);
        uint32_t actual;std::memcpy(&actual,&result,4);
        if(actual!=expected || trace!=semantic_trace || memory.read8(counter)!=native_counter) {
            std::fprintf(stderr,"Mismatch field=%u row=%u selector=%u old=%u bits=%08x/%08x trace=%zu/%zu\n",
                field,row,selector,old,expected,actual,native_trace.size(),trace.size());
            for(auto a:native_trace) std::fprintf(stderr,"N %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
            for(auto a:trace) std::fprintf(stderr,"C %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
            return 1;
        }
        if(abi){
            memory.write8(counter,static_cast<uint8_t>(old));
            std::memset(memory.ram()+0xDFF0u,0xA5,16u);trace.clear();
            memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a)||(a>=0x8C00DFF0u&&a<0x8C00E000u))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
            memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a==counter||(a>=0x8C00DFF0u&&a<0x8C00E000u))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
            auto adapted=initial;kofxi::call_creation_counter(adapted,memory);
            if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.pr!=ctx.pr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||trace!=native_trace||memory.read8(counter)!=native_counter||std::memcmp(memory.ram()+0xDFF0u,expected_stack.data(),16u))throw std::runtime_error("Counter CPU contract mismatch");
        }
        ++cases;
    }
    std::printf("CPU contract mode: %s\n",abi?"enabled (four counter seeds)":"disabled (all counter bytes)");
    std::printf("PASS: %u cases; FR0 bits, counter wrap and ordered external accesses (PR=SZ=0)\n",cases);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
