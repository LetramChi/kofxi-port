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
struct Access {unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t,uint32_t,uint32_t){throw std::runtime_error("Unexpected C write");}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
struct Case {const char* name;uint32_t pc,address;uint32_t (*lifted)(void);};
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 const Case cases[]={
  {"0x8C0BC6D4",0x8C0BC6D4u,0x8C35BD38u,uni_8c0bc6d4},
  {"0x8C0BC714",0x8C0BC714u,0x8C35BD48u,uni_8c0bc714},
  {"0x8C0BC734",0x8C0BC734u,0x8C35BD50u,uni_8c0bc734},
 };
 unsigned total=0;
 for(const auto& c:cases){
  unsigned cases=0;
  for(uint32_t value:{0u,1u,0xFFFFFFFFu,0x8C19711Cu,0xDEADBEEFu}){
   memory.on_ram_read={};memory.on_watch_write={};
   memory.write32(c.address,value);
   trace.clear();
   memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a==c.address)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[](uint32_t,uint32_t,unsigned){throw std::runtime_error("Unexpected native write");};
   const uint64_t base=(1ull<<33)+71u;
   dream::sh4::Ctx ctx{};ctx.pc=c.pc;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
   for(unsigned i=0;i<16;++i)ctx.r[i]=0x12345678u+i*0x11111111u+cases;
   ctx.next_event=~0ull;ctx.cycles=base;
   if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)
    throw std::runtime_error("Native did not return");
   const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
   const uint64_t cost=ctx.cycles-base;
   if(cost!=4u)throw std::runtime_error("Cycle contract mismatch");
   const uint32_t result=c.lifted();
   if(result!=ctx.r[0])throw std::runtime_error("State global value mismatch");
   if(trace!=expected)throw std::runtime_error("State global access mismatch");
   ++cases;
  }
  std::printf("PASS: %s %u values; word read, ordered access and cost 4.\n",c.name,cases);
  total+=cases;
 }
 std::printf("PASS: %u cases across three state globals; no external writes.\n",total);
 return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
