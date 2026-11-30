// Effect allocator wrapper, with no callees stubbed; native initialization body/task creation/placement executed.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_creation_allocation_abi.h"
#include "../devices/uni_creation_placement_abi.h"
#include "../devices/uni_task_lifecycle_abi.h"
#include "../devices/uni_task_pool_abi.h"
#include "../devices/uni_task_heap_abi.h"
#include "../devices/uni_task_memory_abi.h"
#include "../devices/uni_actor_initialization_abi.h"
#include "../devices/uni_projectile_slots_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access { bool write; unsigned width; uint32_t address,value;
 bool operator==(const Access&) const = default; };
struct Call {uint32_t target;std::vector<uint32_t> args;bool operator==(const Call&) const=default;};
static std::vector<Access> trace;
static std::vector<Access>* cpu_c_accesses=nullptr;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({false,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({true,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
constexpr uint32_t source=0x8C900000u,actor=0x8C901000u,parent=0x8C902000u,created=0x8C903000u;
struct Bridges {dream::mem::DcMemory* memory;bool failure;std::vector<Call> calls;};
static uint32_t many(void* opaque,uint32_t target,unsigned count,const uint32_t* args){
 auto& b=*static_cast<Bridges*>(opaque); b.calls.push_back({target,{args,args+count}});

 throw std::runtime_error("Unexpected helper target");
}
static uint32_t three(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t c){
 const uint32_t args[]={a,b,c};return many(opaque,target,n,args);
}
int main(int argc,char** argv) try {
 const bool actor_abi=std::getenv("KOFXI_VERIFY_ACTOR_INITIALIZATION_ABI")!=nullptr;
 const bool memory_abi=std::getenv("KOFXI_VERIFY_TASK_MEMORY_ABI")!=nullptr;
 const bool heap_abi=std::getenv("KOFXI_VERIFY_TASK_HEAP_ABI")!=nullptr;
 const bool pool_abi=std::getenv("KOFXI_VERIFY_TASK_POOL_ABI")!=nullptr;
 if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 const bool slots_abi=std::getenv("KOFXI_VERIFY_PROJECTILE_SLOTS_ABI")!=nullptr;
 const bool placement_abi=std::getenv("KOFXI_VERIFY_CREATION_PLACEMENT_ABI")!=nullptr;
 const bool task_abi=std::getenv("KOFXI_VERIFY_TASK_LIFECYCLE_ABI")!=nullptr;
 const bool abi=std::getenv("KOFXI_VERIFY_CREATION_ALLOCATION_ABI")!=nullptr;
 if(slots_abi&&!abi)throw std::runtime_error("Slot CPU composition requires allocator ABI flag");
 if(placement_abi&&!abi)throw std::runtime_error("Placement composition requires allocator ABI flag");
 if(task_abi&&!abi)throw std::runtime_error("Task composition requires allocator ABI flag");
 std::printf("Shared C task-pool CPU stages: %s\n",pool_abi?"enabled":"disabled");
 if(pool_abi&&!task_abi)throw std::runtime_error("Pool CPU composition requires task lifecycle ABI flag");
 if(heap_abi&&!task_abi)throw std::runtime_error("Heap CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C heap CPU stages: %s\n",heap_abi?"enabled":"disabled");
 if(memory_abi&&!task_abi)throw std::runtime_error("Memory CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C byte-memory CPU stages: %s\n",memory_abi?"enabled":"disabled");
 if(actor_abi&&!abi)throw std::runtime_error("Actor CPU composition requires allocator ABI flag");
 std::printf("Shared C actor initialization CPU stages: %s\n",actor_abi?"enabled":"disabled");
 unsigned cases=0;
 for(bool has_source:{false,true})for(uint32_t side=0;side<4u;++side)
 for(unsigned failure=0;failure<4;++failure)for(uint32_t word:{0u,0x7FFFu,0x8000u,0xFFFFu})
 for(uint32_t flags:{0u,0x1000u})for(bool has_parent:{false,true})for(unsigned occupancy:{0u,0x7Fu,0xFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x900000u,0x5A,0x4000u);
  memory.write32(source+0xDCu,(side<<2u)|0xA5000033u);
  memory.write8(source+0x5F1u,0xFFu);memory.write32(actor+0xDCu,12u);memory.write32(parent+16u,source+0x800u);memory.write32(source+0x800u+0xDCu,0x3Cu);memory.write32(created+16u,actor);
  for(uint32_t address=0x8C27CC00u;address<0x8C27D700u;address+=4u)memory.write32(address,parent);
  // Auxiliary RAM is included in the snapshot to detect stray writes.
  std::memset(memory.ram()+0x217F2Cu,0,0x140u);
  std::array<uint32_t,7> args={has_parent?parent:0u,flags,0x8C095AA0u,0x8C096074u,word|0xABCD0000u,(word^0xFFFFu)|0x12340000u,has_source?source:0u};
  for(unsigned side_index=0;side_index<4;++side_index)for(unsigned slot=0;slot<8;++slot)memory.write32(0x8C27CC54u+side_index*0x1F8u+slot*4u,(occupancy&(1u<<slot))?parent:0u);
  for(uint32_t address=0x8C18F444u;address<0x8C18FC44u;address+=4u)memory.write32(address,0u);
  uint32_t pool_index=failure==1?255u:failure==2?256u:0u;
  memory.write32(0x8C193044u+pool_index*4u,created);
  memory.write32(0x8C193048u+pool_index*4u,created+0x100u);
  memory.write16(0x8C193444u,static_cast<uint16_t>(pool_index));
  memory.write32(0x8C213C50u,actor);
  memory.write32(actor,0u);memory.write32(actor+4u,failure==3?8u:4096u);
  const auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  const auto counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  Bridges native{&memory,false,{}};trace.clear();
  auto observed=[](uint32_t a){return (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C18F444u && a<0x8C18FC44u) || (a>=0x8C193044u && a<=0x8C193444u) || a==0x8C213C50u || (a>=0x8C111618u && a<0x8C111630u) || (a>=0x8C12C0F4u && a<0x8C12C114u) || (a>=0x8C27CC00u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C0B0E08u || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  std::vector<Access> cpu_trace;
  auto cpu_observed=[&](uint32_t a){return observed(a)||(a>=0x8C00C000u&&a<0x8C00E020u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(abi&&cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}if(abi&&cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0B13FCu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  for(unsigned i=0;i<4;++i)ctx.r[4+i]=args[i];
  for(unsigned i=4;i<7u;++i)memory.write32(ctx.r[15]+(i-4u)*4u,args[i]);
  const auto initial=ctx;
  const auto initial_full=abi?std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize):std::vector<uint8_t>{};
  cpu_trace.clear();
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>20000u)throw std::runtime_error("Native body did not return");
   unsigned count=0;

   if(count){std::array<uint32_t,7> bridge_args{};for(unsigned i=0;i<count;++i)bridge_args[i]=i<4?ctx.r[4+i]:memory.read32(ctx.r[15]+(i-4)*4u);
    ctx.r[0]=many(&native,ctx.pc,count,bridge_args.data());ctx.pc=ctx.pr;continue;}
   const auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);
   returned=stop==dream::devinterp::Stop::Returned;
   if(!returned && stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("Unexpected native stop");
  }
  const auto expected_cpu_trace=cpu_trace;
  const auto expected_full=abi?std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize):std::vector<uint8_t>{};
  const auto expected_trace=trace;
  const auto expected_ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram(),pristine.data(),pristine.size());
  Bridges lifted{&memory,false,{}};UniSec4Calls calls{three,&lifted,many,0x8C00D000u};trace.clear();
  auto result=uni_8c0b13fc(args.data(),&calls);
  if(result!=ctx.r[0] || lifted.calls!=native.calls || trace!=expected_trace ||
    std::memcmp(memory.ram()+0x180000u,expected_ram.data()+0x180000u,expected_ram.size()-0x180000u)){
   std::fprintf(stderr,"Mismatch source=%d side=%u failure=%d word=%x flags=%x traces=%zu/%zu\n",has_source,side,failure,word,flags,expected_trace.size(),trace.size());
   for(auto a:expected_trace)std::fprintf(stderr,"N %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   for(auto a:trace)std::fprintf(stderr,"C %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   return 1;
  }
  if(abi){
   memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),initial_full.data(),initial_full.size());cpu_trace.clear();
   memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   auto adapted=initial;
   const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
    if(slots_abi&&target==0x8C0B114Cu){kofxi::call_projectile_slot_count(c,memory);return;}
    if(slots_abi&&target==0x8C0B11A6u){kofxi::call_projectile_first_slot(c,memory);return;}
    if(actor_abi&&target==0x8C0B0CCCu){
     const auto init_callee=[&](dream::sh4::Ctx& x,dream::Memory&,uint32_t address){
      x.pc=address;auto opts=options;opts.max_instructions=20000u;
      if(dream::devinterp::run(x,memory,x.pr,opts)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Actor callee did not return");
     };
     kofxi::call_actor_initialization(c,memory,init_callee);return;
    }
    if(placement_abi&&target==0x8C0B1370u){kofxi::call_creation_placement(c,memory);return;}
    if(task_abi&&(target==0x8C079918u||target==0x8C079A54u)){
     const auto internal=[&](dream::sh4::Ctx& nested,dream::Memory&,uint32_t address){
      if(memory_abi&&address==0x8C022BE0u){kofxi::call_task_byte_fill(nested,memory);return;}
      if(memory_abi&&address==0x8C0FC9F4u){kofxi::call_task_name_copy(nested,memory);return;}
      if(heap_abi&&address==0x8C079CD8u){kofxi::call_task_heap_take(nested,memory);return;}
      if(heap_abi&&address==0x8C079E08u){kofxi::call_task_heap_release(nested,memory);return;}
      if(pool_abi&&address==0x8C079C7Cu){kofxi::call_task_pool_take(nested,memory);return;}
      if(pool_abi&&address==0x8C079CB4u){kofxi::call_task_pool_return(nested,memory);return;}
      nested.pc=address;auto internal_options=options;internal_options.max_instructions=20000u;
      if(dream::devinterp::run(nested,memory,nested.pr,internal_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Task internal callee did not return");
     };
     if(target==0x8C079918u)kofxi::call_task_creation(c,memory,internal);else kofxi::call_task_destruction(c,memory,internal);
     return;
    }
    c.pc=target;auto nested_options=options;nested_options.max_instructions=20000u;
    if(dream::devinterp::run(c,memory,c.pr,nested_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Allocator CPU callee did not return");
   };
   cpu_c_accesses=&cpu_trace;
   kofxi::call_projectile_allocation(adapted,memory,callee);
   cpu_c_accesses=nullptr;
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||cpu_trace!=expected_cpu_trace||std::memcmp(memory.ram(),expected_full.data(),expected_full.size()))throw std::runtime_error("Allocator CPU composition mismatch");
  }
  ++cases;
 }
 std::printf("Shared C slot reads via CPU adapters: %s\n",slots_abi?"enabled":"disabled");
 std::printf("Placement CPU adapter: %s\n",placement_abi?"enabled":"disabled");
 std::printf("Task lifecycle CPU adapters: %s\n",task_abi?"enabled":"disabled");
 std::printf("Allocator CPU composition: %s\n",abi?"enabled (context/cycles/private stack/all RAM)":"disabled");
 std::printf("PASS: %u projectile-allocation-wrapper cases; return, bridge arguments/order, external access order, object and auxiliary RAM bytes; no callees stubbed; task/heap/initialization body/placement executed\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
