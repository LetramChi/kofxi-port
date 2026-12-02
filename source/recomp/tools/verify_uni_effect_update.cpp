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
static bool observed(uint32_t a){return (a&0xFFFFFFu)>=0x180000u;}
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("unexpected bridge");}
static unsigned arity(uint32_t pc){(void)pc;return 0u;}
struct Bridges {dream::mem::DcMemory* memory;uint32_t actor;std::vector<std::vector<uint32_t>> calls;};
static uint32_t invoke(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t c){
 auto& x=*static_cast<Bridges*>(opaque);if(n!=arity(target))throw std::runtime_error("unexpected callee");
 std::vector<uint32_t> call{target};const uint32_t args[]={a,b,c};call.insert(call.end(),args,args+n);x.calls.push_back(call);
 if(target==0x8C0BC976u)return x.actor+0x800u;
 if(target==0x8C095D36u)x.memory->write16(x.actor+0xECu,0xA55Au);
 return 0u;
}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(uint32_t descriptor:{0u,0x3Cu,0x1000u,0x800000u})
 for(uint32_t action:{0u,1u,2u,0xFFFFu})for(uint32_t variant:{0u,0x7Fu,0x80u,0xFFu})
 for(uint32_t count:{0u,2u,0xFFFFFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t actor=0x8C900000u;
  std::memset(memory.ram()+0x900000u,0x5A,0x50000u);
  memory.write32(actor+0xDCu,descriptor);memory.write16(actor+0xF0u,static_cast<uint16_t>(action));
  memory.write16(actor+0xEAu,static_cast<uint16_t>(action));memory.write8(actor+0xF7u,static_cast<uint8_t>(variant));
  for(uint32_t address=0x8C27CBF8u;address<0x8C27D700u;address+=4u)memory.write32(address,actor+0x1000u);
  memory.write32(actor+0x1010u,actor);memory.write32(actor+0x800u,count);
  memory.write8(0x8C35B058u+action,0u);
  for(uint32_t table:{0x8C35B204u,0x8C35B20Cu,0x8C35B214u})memory.write32(table,actor+0x800u);
  memory.write16(actor+0x800u+variant*2u,0u);
  memory.write32(0x8C00DFC8u,actor+0x800u);
  auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  auto reads=[](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;trace.clear();
  Bridges native{&memory,actor,{}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C06EDDCu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  ctx.r[4]=actor;
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>10000u)throw std::runtime_error("native timeout");
   if(ctx.pc==0x8C0BC976u)memory.write32(ctx.r[15]-12u,actor+0x800u);
   if(unsigned n=arity(ctx.pc)){ctx.r[0]=invoke(&native,ctx.pc,n,ctx.r[4],ctx.r[5],ctx.r[6]);ctx.pc=ctx.pr;continue;}
   auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);returned=stop==dream::devinterp::Stop::Returned;
   if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("native stop");
  }
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),pristine.data(),pristine.size());trace.clear();
  memory.on_watch_write=writes;
  Bridges lifted{&memory,actor,{}};UniSec4Calls calls{invoke,&lifted,nullptr,0u,0x8C00DFC4u};
  uni_8c06eddc(actor,&calls);
  if(trace!=expected||lifted.calls!=native.calls||std::memcmp(memory.ram()+0x180000u,ram.data()+0x180000u,ram.size()-0x180000u))throw std::runtime_error("effect update mismatch");
  ++cases;
 }
 std::printf("PASS: %u effect update cases; ordered external accesses, no controlled callees; explicit lookup frame, external RAM; ABI/cycles excluded\n",cases);
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
