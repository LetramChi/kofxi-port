#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include "../devices/uni_parent_context_abi.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
static void watch(dream::mem::DcMemory& memory){
 memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){
  if((a>=0x8C27CC00u&&a<0x8C27D700u)||a==0x8C900010u||(a>=0x8C00DFF0u&&a<0x8C00E000u))
   trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});
 };
 memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){
  if(a>=0x8C00DFF0u&&a<0x8C00E000u)trace.push_back({true,n*8u,a,v&(n==1u?255u:n==2u?65535u:~0u)});
  if((a&0xFFFFFFu)>=0x100000u)throw std::runtime_error("Unexpected native external write");
 };
}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 unsigned cases=0,zero=0,non_null=0;
 for(uint32_t descriptor=0;descriptor<256u;++descriptor)for(bool present:{false,true})
 for(uint32_t value:{0u,0x8C900100u,0xFFFFFFFFu}){
  memory.on_ram_read={};memory.on_watch_write={};
  for(uint32_t a=0x8C27CC00u;a<0x8C27D700u;a+=4u)memory.write32(a,present?0x8C900000u:0u);
  memory.write32(0x8C900010u,value);
  std::memset(memory.ram()+0xDFF0u,0xA5,16u);
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0A3806u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;
  ctx.cycles=(1ull<<33)+(cases&63u);ctx.t=(cases&1u)!=0u;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.next_event=~0ull;
  const auto initial=ctx;
  const std::vector<uint8_t> pristine(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  trace.clear();watch(memory);
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected_trace=trace;const auto expected_ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  auto adapted=initial;
  std::memcpy(memory.ram(),pristine.data(),pristine.size());
  watch(memory);
  kofxi::call_parent_actor_context(adapted,memory);
  if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||
     adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.mach!=ctx.mach||
     adapted.macl!=ctx.macl||adapted.fpul!=ctx.fpul||adapted.fpscr!=ctx.fpscr||adapted.sr!=ctx.sr)
   throw std::runtime_error("Parent actor CPU contract mismatch");
  if(trace!=expected_trace)throw std::runtime_error("Parent actor ordered-access mismatch");
  if(std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()))throw std::runtime_error("Parent actor RAM mismatch");
  if(adapted.r[0]==0u)++zero;else ++non_null;
  ++cases;
 }
 std::printf("PASS: %u cases; parent actor ABI adapter vs emitted, full Ctx/cycles/16 MiB RAM and ordered accesses; null=%u non-null=%u.\n",cases,zero,non_null);
 return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
