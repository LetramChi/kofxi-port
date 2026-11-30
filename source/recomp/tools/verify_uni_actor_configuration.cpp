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
struct Access {bool write; unsigned width; uint32_t address,value; bool operator==(const Access&) const=default;};
struct Call {uint32_t target,a,b;unsigned count;bool operator==(const Call&) const=default;};
static std::vector<Access> trace;
static bool observed(uint32_t a){return (a&0xFFFFFFu)>=0x900000u;}
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("unexpected bridge");}
static unsigned arity(uint32_t pc){
 switch(pc){
 
 
 
 default:return 0;}
}
struct Bridges {dream::mem::DcMemory* memory;uint32_t actor,mutation;std::vector<Call> calls;};
static uint32_t invoke(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t){
 auto& x=*static_cast<Bridges*>(opaque);
 if(n!=arity(target))throw std::runtime_error("unexpected initializer");
 x.calls.push_back({target,a,n==2?b:0u,n});
 // Remaining initializer effects are controlled identically in both routes.
 x.memory->write32(x.actor+0x600u,target);
 return target;
}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(unsigned descriptor=0;descriptor<256;++descriptor)
 for(uint32_t selector:{0u,0x7FFFu,0x8000u,0xFFFFu})
 for(uint32_t mutation:{0u,0x3Cu,0xFFFFFFFFu}){
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t actor=0x8C900000u;
  std::memset(memory.ram()+0x900000u,static_cast<int>(mutation&255u),0x1000u);
  auto reads=[](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;trace.clear();
  Bridges native{&memory,actor,mutation,{}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C07961Eu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.r[5]=selector|0xABCD0000u;ctx.r[6]=actor;
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>10000u)throw std::runtime_error("native timeout");
   if(unsigned n=arity(ctx.pc)){ctx.r[0]=invoke(&native,ctx.pc,n,ctx.r[4],ctx.r[5],ctx.r[6]);ctx.pc=ctx.pr;continue;}
   auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);returned=stop==dream::devinterp::Stop::Returned;
   if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("native stop");
  }
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x900000u,memory.ram()+0x901000u);
  memory.on_ram_read={};std::memset(memory.ram()+0x900000u,static_cast<int>(mutation&255u),0x1000u);trace.clear();
  Bridges lifted{&memory,actor,mutation,{}};UniSec4Calls calls{invoke,&lifted,nullptr,0u};
  uni_8c07961e(descriptor|0xFFFF0000u,selector|0xABCD0000u,actor,&calls);
  if(trace!=expected||lifted.calls!=native.calls||std::memcmp(memory.ram()+0x900000u,ram.data(),ram.size()))throw std::runtime_error("configuration mismatch");
  ++cases;
 }
 std::printf("PASS: %u configuration cases; ordered external accesses, no synthetic initializer calls, all fixture bytes; ABI/cycles excluded\n",cases);
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
