// CPU caller adapters composed with real interpreted creation helpers.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include "../devices/uni_creation_abi.h"
#include "../devices/uni_creation_helper_abi.h"
#include "../devices/uni_parent_context_abi.h"
#include "../devices/uni_creation_counter_abi.h"
#include <cstdlib>
#include <cstdio>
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
 const bool vary_scales=std::getenv("KOFXI_VERIFY_CREATION_COORDINATE_SCALES")!=nullptr;
 const bool parent_abi=std::getenv("KOFXI_VERIFY_PARENT_CONTEXT_ABI")!=nullptr;
 const bool counter_abi=std::getenv("KOFXI_VERIFY_CREATION_COUNTER_ABI")!=nullptr;
 const bool adapt_helpers=std::getenv("KOFXI_VERIFY_CREATION_HELPER_ABI")!=nullptr;
 if((parent_abi||counter_abi)&&!adapt_helpers)throw std::runtime_error("C stage flags require KOFXI_VERIFY_CREATION_HELPER_ABI");
 if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 const std::vector<std::array<uint32_t,2>> scales=vary_scales
  ?std::vector<std::array<uint32_t,2>>{{0x3F800000u,0x3F800000u},{0x3FC00000u,0xBF000000u},{0u,0x3F800000u},{0xBF800000u,0x40000000u}}
  :std::vector<std::array<uint32_t,2>>{{0x3F800000u,0x3F800000u}};
 unsigned cases=0;
 for(const auto& scale:scales)
 for(unsigned gate:{0u,2u}) for(bool a003:{false,true}) for(uint32_t descriptor:{0u,0x300u,0x8000u,0x01E08300u})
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
  constexpr uint32_t operands=0x8CA00000u;
  memory.write8(source+0x438u,static_cast<uint8_t>(gate));
  memory.write32(source+0x90u,scale[0]);memory.write32(source+0x94u,scale[1]);
  for(unsigned i=0;i<(a003?6u:5u);++i)memory.write16(operands+i*2u,static_cast<uint16_t>(args[i]));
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
  const auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  trace.clear();
  auto observed=[](uint32_t a){return (a>=0x8C00D000u&&a<0x8C00E040u) || a==0x8C27CB5Du || (a>=0x8C27CBE8u && a<0x8C27D200u) || (a>=0x8C35B000u && a<0x8C370000u) || (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C18F444u && a<0x8C18FC44u) || (a>=0x8C193044u && a<=0x8C193444u) || a==0x8C213C50u || (a>=0x8C111618u && a<0x8C111640u) || (a>=0x8C12C0F4u && a<0x8C12C114u) || a==0x8C0B0E08u || (a>=0x8C27CBF8u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}};
  dream::sh4::Ctx ctx{};ctx.pc=a003?0x8C097F58u:0x8C097EA0u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*0.25f;}
  ctx.r[15]=0x8C00E000u;ctx.r[4]=operands;ctx.r[5]=source;ctx.r[6]=0xDEADBEEFu;
  ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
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
   if(target!=(a003?0x8C096AB0u:0x8C0967F0u)||++invoked!=1u)throw std::runtime_error("Wrong helper callback");
   const auto interpreted=[&](dream::sh4::Ctx& nested,dream::Memory&,uint32_t address){
    if(parent_abi&&address==0x8C0D0C60u){kofxi::call_indexed_parent_context(nested,memory);return;}
    if(parent_abi&&address==0x8C0A377Au){kofxi::call_descriptor_fighter_context(nested,memory);return;}
    if(counter_abi&&address==0x8C08D170u){kofxi::call_creation_counter(nested,memory);return;}
    nested.pc=address;auto helper_options=options;helper_options.max_instructions=20000u;
    if(dream::devinterp::run(nested,memory,nested.pr,helper_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Real callee did not return");
   };
   if(!adapt_helpers)interpreted(c,memory,target);
   else if(a003)kofxi::call_creation_projectile(c,memory,interpreted);
   else kofxi::call_creation_effect(c,memory,interpreted);
  };
  if(a003)kofxi::call_sec4_a003(adapted,memory,callee);else kofxi::call_sec4_a002(adapted,memory,callee);
  for(unsigned i=0;i<16;++i)if(adapted.r[i]!=ctx.r[i])throw std::runtime_error("Real helper composed integer register mismatch");
  if(std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl)throw std::runtime_error("Real helper composed context mismatch");
  if(invoked!=static_cast<unsigned>(gate!=0u)||trace!=expected_trace||std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()))throw std::runtime_error("Real helper composed trace/RAM mismatch");
  ++cases;
 }
 std::printf("Coordinate scale pairs: %zu\n",scales.size());
 std::printf("Semantic parent queries: %s; shared C counter stages: %s\n",parent_abi?"enabled":"disabled",counter_abi?"enabled":"disabled");
 std::printf("Helper CPU adapters: %s\n",adapt_helpers?"enabled":"disabled");
 std::printf("PASS: %u caller CPU composition cases; original interpreted callees, integer/FR/context/cycles, ordered accesses including private stack, entire RAM; IRQ excluded\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
