#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_task_lifecycle_abi.h"
#include "../devices/uni_task_pool_abi.h"
#include "../devices/uni_task_heap_abi.h"
#include "../devices/uni_task_memory_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {bool write; unsigned width; uint32_t address,value; bool operator==(const Access&) const=default;};
struct Call {uint32_t target,a,b;unsigned count;bool operator==(const Call&) const=default;};
static std::vector<Access> trace;
static std::vector<Access>* cpu_c_accesses=nullptr;
static bool observed(uint32_t a){return (a&0xFFFFFFu)>=0x180000u;}
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({false,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({true,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("unexpected bridge");}
static unsigned arity(uint32_t pc){return pc==0x8C0950EEu?0x100u:0u;}
struct Bridges {dream::mem::DcMemory* memory;uint32_t actor,mutation;std::vector<Call> calls;};
static uint32_t invoke(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t){
 auto& x=*static_cast<Bridges*>(opaque);
 if(n!=(arity(target)==0x100u?0u:arity(target)))throw std::runtime_error("unexpected initializer");
 x.calls.push_back({target,n?a:0u,n==2?b:0u,n});
 // Remaining initializer effects are controlled identically in both routes.
 x.memory->write32(x.actor+0x100u,target);
 return target;
}
int main(int argc,char** argv)try{
 const bool memory_abi=std::getenv("KOFXI_VERIFY_TASK_MEMORY_ABI")!=nullptr;
 const bool heap_abi=std::getenv("KOFXI_VERIFY_TASK_HEAP_ABI")!=nullptr;
 const bool pool_abi=std::getenv("KOFXI_VERIFY_TASK_POOL_ABI")!=nullptr;
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 const bool abi=std::getenv("KOFXI_VERIFY_TASK_LIFECYCLE_ABI")!=nullptr;
 std::printf("Shared C task-pool CPU stages: %s\n",pool_abi?"enabled":"disabled");
 if(pool_abi&&!abi)throw std::runtime_error("Pool CPU composition requires task lifecycle ABI flag");
 if(heap_abi&&!abi)throw std::runtime_error("Heap CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C heap CPU stages: %s\n",heap_abi?"enabled":"disabled");
 if(memory_abi&&!abi)throw std::runtime_error("Memory CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C byte-memory CPU stages: %s\n",memory_abi?"enabled":"disabled");
 unsigned cases=0;
 for(uint32_t priority:{0u,45u,255u})for(unsigned layout=0;layout<4;++layout)
 for(bool data:{false,true})for(bool dead:{false,true}) {
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t actor=0x8C900000u,previous=actor+0x200u,next=actor+0x400u;
  std::memset(memory.ram()+0x180000u,0,0x60000u);
  std::memset(memory.ram()+0x900000u,0x5A,0x1000u);
  memory.write32(actor+4u,priority);memory.write32(actor+16u,data?actor+0x808u:0u);
  memory.write32(actor+20u,next);memory.write32(actor+24u,previous);
  memory.write16(actor+32u,dead?0xFFFFu:0u);
  uint32_t head=layout<2?actor:previous,tail=layout==0||layout==2?actor:next;
  memory.write32(0x8C18F444u+priority*8u,head);memory.write32(0x8C18F448u+priority*8u,tail);
  memory.write16(0x8C193444u,1u);
  memory.write32(0x8C213C50u,actor+0x800u);
  memory.write32(actor+0x800u,0u);memory.write32(actor+0x804u,0xFFFFFFF0u);
  auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::vector<Access> cpu_trace;
  auto cpu_observed=[](uint32_t a){return observed(a)||(a>=0x8C00C000u&&a<0x8C00E000u);};
  auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(abi&&cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});if(abi&&cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;trace.clear();
  Bridges native{&memory,actor,0u,{}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C079A54u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.r[4]=actor;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;const auto initial=ctx;
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>10000u)throw std::runtime_error("native timeout");
   if(unsigned n=arity(ctx.pc)){if(n==0x100u)n=0u;ctx.r[0]=invoke(&native,ctx.pc,n,ctx.r[4],ctx.r[5],ctx.r[6]);ctx.pc=ctx.pr;continue;}
   auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);returned=stop==dream::devinterp::Stop::Returned;
   if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("native stop");
  }
  const auto expected_cpu_trace=cpu_trace;
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),pristine.data(),pristine.size());trace.clear();
  memory.on_watch_write=writes;
  Bridges lifted{&memory,actor,0u,{}};UniSec4Calls calls{invoke,&lifted,nullptr,0u};
  uni_8c079a54(actor,&calls);
  if(trace!=expected||lifted.calls!=native.calls||std::memcmp(memory.ram()+0x180000u,ram.data()+0x180000u,ram.size()-0x180000u))throw std::runtime_error("task destruction mismatch");
  if(abi){
   memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),pristine.data(),pristine.size());trace.clear();cpu_trace.clear();
   memory.on_ram_read=reads;memory.on_watch_write=writes;
   Bridges controlled{&memory,actor,0u,{}};auto adapted=initial;
   const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
    if(target==0x8C0950EEu){c.r[0]=invoke(&controlled,target,0u,c.r[4],c.r[5],c.r[6]);c.pc=c.pr;return;}
    if(memory_abi&&target==0x8C022BE0u){kofxi::call_task_byte_fill(c,memory);return;}
    if(memory_abi&&target==0x8C0FC9F4u){kofxi::call_task_name_copy(c,memory);return;}
    if(heap_abi&&target==0x8C079CD8u){kofxi::call_task_heap_take(c,memory);return;}
    if(heap_abi&&target==0x8C079E08u){kofxi::call_task_heap_release(c,memory);return;}
    if(pool_abi&&target==0x8C079C7Cu){kofxi::call_task_pool_take(c,memory);return;}
    if(pool_abi&&target==0x8C079CB4u){kofxi::call_task_pool_return(c,memory);return;}
    c.pc=target;auto nested_options=options;nested_options.max_instructions=20000u;
    if(dream::devinterp::run(c,memory,c.pr,nested_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Task destroy callee did not return");
   };
   cpu_c_accesses=&cpu_trace;
   kofxi::call_task_destruction(adapted,memory,callee);
   cpu_c_accesses=nullptr;
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||controlled.calls!=native.calls||cpu_trace!=expected_cpu_trace||std::memcmp(memory.ram(),ram.data(),ram.size()))throw std::runtime_error("Task destruction CPU composition mismatch");
  }
  ++cases;
 }
 std::printf("Task destruction CPU composition: %s\n",abi?"enabled (context/cycles/private stack/all RAM)":"disabled");
 std::printf("PASS: %u task destruction cases; ordered external accesses, real heap release, controlled diagnostic call, external RAM bytes; CPU comparison selected above\n",cases);
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
