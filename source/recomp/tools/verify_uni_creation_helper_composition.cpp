// CPU creation-helper bodies composed with real interpreted internal callees.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include "../devices/uni_creation_helper_abi.h"
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_parent_context_abi.h"
#include "../devices/uni_creation_counter_abi.h"
#include "../devices/uni_creation_update_abi.h"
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
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
constexpr uint32_t source=0x8C900000u,actor=0x8C901000u,parent=0x8C902000u,created=0x8C903000u;
int main(int argc,char** argv) try {
 const bool actor_abi=std::getenv("KOFXI_VERIFY_ACTOR_INITIALIZATION_ABI")!=nullptr;
 const bool memory_abi=std::getenv("KOFXI_VERIFY_TASK_MEMORY_ABI")!=nullptr;
 const bool heap_abi=std::getenv("KOFXI_VERIFY_TASK_HEAP_ABI")!=nullptr;
 const bool pool_abi=std::getenv("KOFXI_VERIFY_TASK_POOL_ABI")!=nullptr;
 const bool slots_abi=std::getenv("KOFXI_VERIFY_PROJECTILE_SLOTS_ABI")!=nullptr;
 const bool placement_abi=std::getenv("KOFXI_VERIFY_CREATION_PLACEMENT_ABI")!=nullptr;
 const bool task_abi=std::getenv("KOFXI_VERIFY_TASK_LIFECYCLE_ABI")!=nullptr;
 const bool allocation_abi=std::getenv("KOFXI_VERIFY_CREATION_ALLOCATION_ABI")!=nullptr;
 const bool update_abi=std::getenv("KOFXI_VERIFY_CREATION_UPDATE_ABI")!=nullptr;
 const bool counter_abi=std::getenv("KOFXI_VERIFY_CREATION_COUNTER_ABI")!=nullptr;
 const bool parent_abi=std::getenv("KOFXI_VERIFY_PARENT_CONTEXT_ABI")!=nullptr;
 if(slots_abi&&!allocation_abi)throw std::runtime_error("Slot CPU composition requires allocator ABI flag");
 if(placement_abi&&!allocation_abi)throw std::runtime_error("Placement composition requires allocator ABI flag");
 if(task_abi&&!allocation_abi)throw std::runtime_error("Task composition requires allocator ABI flag");
 if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 std::printf("Shared C task-pool CPU stages: %s\n",pool_abi?"enabled":"disabled");
 if(pool_abi&&!task_abi)throw std::runtime_error("Pool CPU composition requires task lifecycle ABI flag");
 if(heap_abi&&!task_abi)throw std::runtime_error("Heap CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C heap CPU stages: %s\n",heap_abi?"enabled":"disabled");
 if(memory_abi&&!task_abi)throw std::runtime_error("Memory CPU composition requires task lifecycle ABI flag");
 std::printf("Shared C byte-memory CPU stages: %s\n",memory_abi?"enabled":"disabled");
 if(actor_abi&&!allocation_abi)throw std::runtime_error("Actor CPU composition requires allocator ABI flag");
 std::printf("Shared C actor initialization CPU stages: %s\n",actor_abi?"enabled":"disabled");
 unsigned cases=0;
 for(bool a003:{false,true}) for(uint32_t descriptor:{0u,0x300u,0x8000u,0x01E08300u})
 for(uint32_t mode:{0u,1u}) for(uint32_t type:{0u,1u,2u,3u,4u,5u,6u,0xFFFFu})
 for(bool failure:{false,true}) for(uint32_t orientation:{2u,0xFFu})
 for(uint32_t word:{0u,0x7FFFu,0x8000u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x900000u,0x5A,0x4000u);
  memory.write32(source+0xDCu,descriptor);memory.write8(source+8u,static_cast<uint8_t>(orientation));
  memory.write8(source+0x5F1u,0xFFu);memory.write32(actor+0xDCu,12u);memory.write32(parent+16u,source);memory.write32(created+16u,actor);
  for(uint32_t address=0x8C27CBF8u;address<0x8C27D700u;address+=4u)memory.write32(address,parent);
  // Types 0..5 and source orientation <=255 address at most type 127.
  std::memset(memory.ram()+0x217F2Cu,0,0x140u);
  std::array<uint32_t,7> args={word,mode,type,word,word^0xFFFFu,a003?word:source,source};
  for(unsigned side=0;side<4;++side)for(unsigned slot=0;slot<8;++slot)memory.write32(0x8C27CC54u+side*0x1F8u+slot*4u,0u);
  for(uint32_t address=0x8C18F444u;address<0x8C18FC44u;address+=4u)memory.write32(address,0u);
  memory.write32(0x8C193044u,created);memory.write32(0x8C193048u,created+0x100u);
  memory.write16(0x8C193444u,static_cast<uint16_t>(failure?256u:0u));
  memory.write32(0x8C213C50u,actor);memory.write32(actor,0u);memory.write32(actor+4u,4096u);
  // Controlled but real action lookup bank; all A002 flags select a bank.
  memory.write8(0x8C35B058u+0x5A5Au,0u);
  for(uint32_t table:{0x8C35B204u,0x8C35B20Cu,0x8C35B214u})memory.write32(table,parent+0x800u);
  memory.write16(parent+0x800u,0x100u);memory.write32(parent+0x900u,1u);
  // Real metadata/parameter/script queries with absent optional banks.
  memory.write8(0x8C35B058u+0x5Au,0u);
  for(uint32_t table:{0x8C35B230u,0x8C35B21Cu,0x8C35B238u,0x8C35B23Cu})memory.write32(table,0u);
  trace.clear();
  auto observed=[](uint32_t a){return (a>=0x8C00D000u&&a<0x8C00E040u) || a==0x8C27CB5Du || (a>=0x8C27CBE8u && a<0x8C27D200u) || (a>=0x8C35B000u && a<0x8C370000u) || (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C18F444u && a<0x8C18FC44u) || (a>=0x8C193044u && a<=0x8C193444u) || a==0x8C213C50u || (a>=0x8C111618u && a<0x8C111640u) || (a>=0x8C12C0F4u && a<0x8C12C114u) || a==0x8C0B0E08u || (a>=0x8C27CBF8u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}};
  dream::sh4::Ctx ctx{};ctx.pc=a003?0x8C096AB0u:0x8C0967F0u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*0.25f;}
  ctx.r[15]=0x8C00E000u;for(unsigned i=0;i<4;++i)ctx.r[4+i]=args[i];
  for(unsigned i=4;i<(a003?7u:6u);++i)memory.write32(ctx.r[15]+(i-4u)*4u,args[i]);
  ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  const auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  trace.clear(); // Argument setup belongs to the fixture, before either implementation.
  const auto initial_context=ctx;
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>20000u)throw std::runtime_error("Native body did not return");
   const auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);
   returned=stop==dream::devinterp::Stop::Returned;
   if(!returned && stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("Unexpected native stop");
  }
  const auto expected_trace=trace;
  const auto expected_ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram(),pristine.data(),pristine.size());
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  auto adapted=initial_context;trace.clear();unsigned invoked=0;
  const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
   if(target!=0x8C0D0C60u&&target!=0x8C0A377Au&&target!=0x8C0B16D4u&&target!=0x8C0B13FCu&&target!=0x8C08D170u&&target!=0x8C06EDDCu&&target!=0x8C06EAE4u)throw std::runtime_error("Wrong internal callee");
   ++invoked;
   if(parent_abi&&target==0x8C0D0C60u){kofxi::call_indexed_parent_context(c,memory);return;}
   if(parent_abi&&target==0x8C0A377Au){kofxi::call_descriptor_fighter_context(c,memory);return;}
   if(counter_abi&&target==0x8C08D170u){kofxi::call_creation_counter(c,memory);return;}
   if(update_abi&&(target==0x8C06EDDCu||target==0x8C06EAE4u)){
    const auto internal=[&](dream::sh4::Ctx& nested,dream::Memory&,uint32_t address){
     nested.pc=address;auto nested_options=options;nested_options.max_instructions=20000u;
     if(dream::devinterp::run(nested,memory,nested.pr,nested_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Update internal callee did not return");
    };
    if(target==0x8C06EDDCu)kofxi::call_effect_action_update(c,memory,internal);
    else kofxi::call_projectile_action_update(c,memory,internal);
    return;
   }
   if(allocation_abi&&(target==0x8C0B16D4u||target==0x8C0B13FCu)){
    const auto internal=[&](dream::sh4::Ctx& nested,dream::Memory&,uint32_t address){
     if(actor_abi&&address==0x8C0B0CCCu){
      const auto init_callee=[&](dream::sh4::Ctx& x,dream::Memory&,uint32_t target){
       if(counter_abi&&target==0x8C08D170u){kofxi::call_creation_counter(x,memory);return;}
       x.pc=target;auto opts=options;opts.max_instructions=20000u;
       if(dream::devinterp::run(x,memory,x.pr,opts)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Actor callee did not return");
      };
      kofxi::call_actor_initialization(nested,memory,init_callee);return;
     }
     if(slots_abi&&address==0x8C0B114Cu){kofxi::call_projectile_slot_count(nested,memory);return;}
     if(slots_abi&&address==0x8C0B11A6u){kofxi::call_projectile_first_slot(nested,memory);return;}
     if(placement_abi&&address==0x8C0B1370u){kofxi::call_creation_placement(nested,memory);return;}
     if(task_abi&&(address==0x8C079918u||address==0x8C079A54u)){
      const auto deep=[&](dream::sh4::Ctx& x,dream::Memory&,uint32_t target){
       if(memory_abi&&target==0x8C022BE0u){kofxi::call_task_byte_fill(x,memory);return;}
       if(memory_abi&&target==0x8C0FC9F4u){kofxi::call_task_name_copy(x,memory);return;}
       if(heap_abi&&target==0x8C079CD8u){kofxi::call_task_heap_take(x,memory);return;}
       if(heap_abi&&target==0x8C079E08u){kofxi::call_task_heap_release(x,memory);return;}
       if(pool_abi&&target==0x8C079C7Cu){kofxi::call_task_pool_take(x,memory);return;}
       if(pool_abi&&target==0x8C079CB4u){kofxi::call_task_pool_return(x,memory);return;}
       x.pc=target;auto deep_options=options;deep_options.max_instructions=20000u;
       if(dream::devinterp::run(x,memory,x.pr,deep_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Task internal callee did not return");
      };
      if(address==0x8C079918u)kofxi::call_task_creation(nested,memory,deep);else kofxi::call_task_destruction(nested,memory,deep);
      return;
     }
     nested.pc=address;auto nested_options=options;nested_options.max_instructions=20000u;
     if(dream::devinterp::run(nested,memory,nested.pr,nested_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Allocation internal callee did not return");
    };
    if(target==0x8C0B16D4u)kofxi::call_effect_allocation(c,memory,internal);
    else kofxi::call_projectile_allocation(c,memory,internal);
    return;
   }
   c.pc=target;auto helper_options=options;helper_options.max_instructions=20000u;
   if(dream::devinterp::run(c,memory,c.pr,helper_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Real helper did not return");
  };
  if(a003)kofxi::call_creation_projectile(adapted,memory,callee);else kofxi::call_creation_effect(adapted,memory,callee);
  for(unsigned i=0;i<16;++i)if(adapted.r[i]!=ctx.r[i])throw std::runtime_error("Real helper composed integer register mismatch");
  if(std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl)throw std::runtime_error("Real helper composed context mismatch");
  if(invoked==0u||trace!=expected_trace||std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()))throw std::runtime_error("Real helper composed trace/RAM mismatch");
  ++cases;
 }
 std::printf("Shared C slot reads via CPU adapters: %s\n",slots_abi?"enabled":"disabled");
 std::printf("Placement CPU adapter: %s\n",placement_abi?"enabled":"disabled");
 std::printf("Task lifecycle CPU adapters: %s\n",task_abi?"enabled":"disabled");
 std::printf("Allocation CPU adapters: %s\n",allocation_abi?"enabled":"disabled");
 std::printf("Final update CPU adapters: %s\n",update_abi?"enabled":"disabled");
 std::printf("Counter CPU adapter with shared semantic C stages: %s\n",counter_abi?"enabled":"disabled");
 std::printf("Semantic C parent query adapters: %s\n",parent_abi?"enabled":"disabled");
 std::printf("PASS: %u creation-helper CPU composition cases; original interpreted callees, integer/FR/context/cycles, ordered accesses including private stack, entire RAM; IRQ excluded\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
