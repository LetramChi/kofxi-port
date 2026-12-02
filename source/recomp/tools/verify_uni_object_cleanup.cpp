#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){
    if(a>=0x8C120000u)trace.push_back({false,w,a,v});
}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){
    if(a>=0x8C120000u)trace.push_back({true,w,a,v});
}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
static void watch(dream::mem::DcMemory& memory){
    memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){
        if(a>=0x8C120000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});
    };
    memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){
        if(a>=0x8C120000u)trace.push_back({true,n*8u,a,v&(n==1u?255u:n==2u?65535u:~0u)});
    };
}
static void prepare(dream::mem::DcMemory& memory,bool all_present){
    memory.on_ram_read={};memory.on_watch_write={};
    std::memset(memory.ram()+0x300000u,0,0x10000u);
    memory.write32(0x8C13E044u,0u); // system null: error paths, no queue work
    for(unsigned i=0;i<6;++i){
        const uint32_t resource_record=0x8C300000u+i*0x40u;
        memory.write32(0x8C27D580u+i*4u,resource_record);
        memory.write32(resource_record,0u);
        const uint32_t record=0x8C301000u+i*0x100u;
        const uint32_t task=0x8C302000u+i*0x100u;
        memory.write32(0x8C27D598u+i*4u,record);
        const uint32_t data=0x8C303000u+i*0x100u;
        const bool present=all_present||(i&1u)==0u;
        memory.write32(record,present?task:0u);
        memory.write32(task+16u,data);
        memory.write8(data+9u,0u);
        memory.write8(record+4u,0xA5u);
    }
    for(unsigned i=0;i<32;++i){
        memory.write32(0x8C27D3F0u+i*4u,(i&1u)?0x8C304000u+i*0x40u:0u);
        const uint32_t task=0x8C306000u+i*0x100u;
        const uint32_t data=0x8C307000u+i*0x100u;
        const bool present=all_present||(i&3u)==0u;
        memory.write32(0x8C27D480u+i*8u,present?task:0u);
        memory.write32(task+16u,data);
        memory.write8(data+9u,0u);
        memory.write8(0x8C27D484u+i*8u,0xA5u);
    }
}
struct Bridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned calls;};
static uint32_t invoke(void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6){
    auto& b=*static_cast<Bridge*>(context);
    if(!((target==0x8C0A0648u&&n==1u)||(target==0x8C0336A8u&&n==2u)))
        throw std::runtime_error("Unexpected cleanup bridge");
    ++b.calls;
    dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;
    inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
    if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)
        throw std::runtime_error("Cleanup real callee failed");
    return inner.r[0];
}
enum class Mode { Kind1, Kind0, Cleanup };
static void run_case(Mode mode,unsigned index,bool all_present,dream::mem::DcMemory& memory,dream::devinterp::Options& options){
    prepare(memory,all_present);
    memory.on_ram_read={};memory.on_watch_write={};
    const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
    memory.on_ram_read={};memory.on_watch_write={};
    dream::sh4::Ctx ctx{};ctx.pc=mode==Mode::Cleanup?0x8C0A0906u:0x8C0A082Eu;
    ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;ctx.cycles=(1ull<<33)+71u;
    ctx.r[4]=mode==Mode::Kind1?1u:0u;ctx.r[5]=index;
    trace.clear();watch(memory);
    if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)
        throw std::runtime_error("Cleanup native failed");
    const auto expected_trace=trace;
    auto expected_ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
    std::memcpy(expected_ram.data()+0xD000u,initial.data()+0xD000u,0x1000u);
    memory.on_ram_read={};memory.on_watch_write={};
    std::memcpy(memory.ram(),initial.data(),initial.size());
    trace.clear();watch(memory);
    Bridge bridge{&memory,&options,0u};
    UniSec4Calls calls{};calls.context=&bridge;calls.invoke=invoke;
    if(mode==Mode::Cleanup)uni_8c0a0906(&calls);
    else uni_8c0a082e(mode==Mode::Kind1?1u:0u,index,&calls);
    memory.on_ram_read={};memory.on_watch_write={};
    std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
    if(trace!=expected_trace){
        std::fprintf(stderr,"cleanup trace mismatch mode=%u index=%u C=%zu native=%zu\n",static_cast<unsigned>(mode),index,trace.size(),expected_trace.size());
        for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)if(trace[i]!=expected_trace[i]){
            std::fprintf(stderr,"  first C=%c%u/%08x=%08x native=%c%u/%08x=%08x\n",
                trace[i].write?'w':'r',trace[i].width,trace[i].address,trace[i].value,
                expected_trace[i].write?'w':'r',expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
            break;
        }
        throw std::runtime_error("Cleanup ordered-access mismatch");
    }
    if(std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()))throw std::runtime_error("Cleanup RAM mismatch");
    if(bridge.calls==0u)throw std::runtime_error("Cleanup bridge was not exercised");
}
int main(int argc,char** argv)try{
    if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
    std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
    if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
    dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
    memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
    dream::devinterp::Options options;options.call_translated=false;options.max_instructions=2000000;
    unsigned cases=0;
    for(unsigned index=0;index<6;++index)for(bool present:{false,true}){run_case(Mode::Kind1,index,present,memory,options);++cases;}
    for(unsigned index=0;index<32;++index)for(bool present:{false,true}){run_case(Mode::Kind0,index,present,memory,options);++cases;}
    for(bool present:{false,true}){run_case(Mode::Cleanup,0,present,memory,options);++cases;}
    std::printf("PASS: %u cases; 0A082E kind1/kind0 and 0A0906 cleanup, C vs emitted with real 0A0648/0x8C01CFA8/0x8C0336A8 bridges, ordered accesses and full RAM except private stack.\n",cases);
    return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
