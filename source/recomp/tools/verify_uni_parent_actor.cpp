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
static constexpr uint64_t kCycleBase=(1ull<<33)+71u;
static void seed_tables(dream::mem::DcMemory& memory,bool present){
 for(uint32_t a=0x8C27CC00u;a<0x8C27D700u;a+=4u)memory.write32(a,present?0x8C900000u:0u);
}
static void reset_trace(dream::mem::DcMemory& memory){
 memory.on_ram_read={};memory.on_watch_write={};trace.clear();
 memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if((a>=0x8C27CC00u && a<0x8C27D700u)||a==0x8C900010u)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
 memory.on_watch_write=[](uint32_t a,uint32_t,unsigned){if((a&0xFFFFFFu)>=0x100000u)throw std::runtime_error("Unexpected native external write");};
}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;

 // 0x8C0A377A: leaf table read, original cost 24.
 unsigned leaf_cases=0;
 for(uint32_t descriptor=0;descriptor<256u;++descriptor)for(bool present:{false,true})
 for(uint32_t value:{0u,0x8C900100u,0xFFFFFFFFu}){
  seed_tables(memory,present);memory.write32(0x8C900010u,value);reset_trace(memory);
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0A377Au;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.next_event=~0ull;ctx.cycles=kCycleBase;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Leaf did not return");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  const uint64_t cost=ctx.cycles-kCycleBase;
  if(cost!=24u)throw std::runtime_error("Leaf cycle mismatch");
  uint32_t result=uni_descriptor_fighter_context(ctx.r[4]);
  if(result!=ctx.r[0] || trace!=expected)throw std::runtime_error("Descriptor context mismatch");
  if(uni_8c0a377a(ctx.r[4])!=result)throw std::runtime_error("Alias descriptor context mismatch");
  ++leaf_cases;
 }

 // 0x8C0A3806: wrapper over 0x8C0A377A; original cost 38 when the context is
 // null and 40 otherwise (24 of the child, 14/16 of the wrapper).
 unsigned cases=0,cycles_38=0,cycles_40=0;
 for(uint32_t descriptor=0;descriptor<256u;++descriptor)for(bool present:{false,true})
 for(uint32_t value:{0u,0x8C900100u,0xFFFFFFFFu}){
  seed_tables(memory,present);memory.write32(0x8C900010u,value);reset_trace(memory);
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0A3806u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.next_event=~0ull;ctx.cycles=kCycleBase;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  const uint64_t cost=ctx.cycles-kCycleBase;
  const uint64_t oracle=present?40u:38u;
  if(cost!=oracle)throw std::runtime_error("Wrapper cycle oracle mismatch");
  uint32_t result=uni_8c0a3806(ctx.r[4]);
  if(result!=ctx.r[0] || trace!=expected)throw std::runtime_error("Parent query mismatch");
  if(uni_8c0a3806_cycles!=(present?40u:38u))throw std::runtime_error("Parent cycle value mismatch");
  (present?cycles_40:cycles_38)++;
  ++cases;
 }
 std::printf("PASS: %u leaf cases; descriptor context r0, ordered reads, no external writes, cost 24; C alias agrees.\n",leaf_cases);
 std::printf("PASS: %u cases; parent actor query r0, ordered reads, no external writes, cost 38 null (%u)/40 non-null (%u), C cycle value agrees.\n",cases,cycles_38,cycles_40);
 return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
