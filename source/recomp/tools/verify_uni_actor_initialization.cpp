// Compare the recovered actor initializer without synthetic callees.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdio>
#include "../devices/uni_actor_initialization_abi.h"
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
 if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(unsigned source_mode=0;source_mode<3;++source_mode)
 for(uint32_t descriptor:{0u,12u,0x3Cu,0x8000u,0x01E03C00u})
 for(uint32_t flags:{0u,0x1000u,0x8000u,0x01E03C00u,0x01E08000u})
 for(uint32_t word:{0u,0x7FFFu,0x8000u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x900000u,0x5A,0x4000u);
  uint32_t actual_source=source_mode==0?0u:source_mode==1?source:actor;
  if(actual_source){memory.write32(actual_source+0xDCu,descriptor);
   memory.write16(actual_source+0xEAu,static_cast<uint16_t>(word));memory.write16(actual_source+0x5E2u,static_cast<uint16_t>(word));
   memory.write32(actual_source+4u,0x3F800000u);}
  memory.write32(created+16u,actor);memory.write32(parent+0xDCu,0x33u);
  for(uint32_t address=0x8C27CC00u;address<0x8C27D700u;address+=4u)memory.write32(address,created);
  std::memset(memory.ram()+0x217F2Cu,0,0x140u);
  std::memset(memory.ram()+0x217F45u,0xFF,0x100u);
  std::array<uint32_t,3> args={created,actual_source,flags};
  const auto pristine=std::vector<uint8_t>(memory.ram()+0x900000u,memory.ram()+0x904000u);
  const auto counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  Bridges native{&memory,false,{}};trace.clear();
  auto observed=[](uint32_t a){return (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C27CC00u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C0B0E08u || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  std::vector<Access> cpu_trace;
  auto cpu_observed=[&](uint32_t a){return observed(a)||(a>=0x8C00C000u&&a<0x8C00E020u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}if(cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0B0CCCu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<15;++i)ctx.r[i]=0xA5151234u+i*0x11111111u;
  for(unsigned i=0;i<16;++i)ctx.fr[i]=static_cast<float>(i+1)*.25f;
  ctx.mach=0xA5A51234u;ctx.macl=0x12345678u;ctx.fpul=0xFEEDFACEu;ctx.t=(cases&1u)!=0u;ctx.cycles=cases&63u;
  for(unsigned i=0;i<3;++i)ctx.r[4+i]=args[i];
  const auto initial=ctx;
  const auto initial_full=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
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
  const auto expected_cpu=cpu_trace;
  const auto expected_full=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  const auto expected_trace=trace;
  const auto expected_ram=std::vector<uint8_t>(memory.ram()+0x900000u,memory.ram()+0x904000u);
  const auto expected_counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram()+0x900000u,pristine.data(),pristine.size());std::memcpy(memory.ram()+0x217F2Cu,counters.data(),counters.size());
  // Bridge side effects are logged identically, alongside C HAL accesses.
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  Bridges lifted{&memory,false,{}};UniSec4Calls calls{three,&lifted,many,0x8C00D000u};trace.clear();
  uni_8c0b0ccc(args[0],args[1],args[2],&calls);
  if(lifted.calls!=native.calls || trace!=expected_trace ||
    std::memcmp(memory.ram()+0x900000u,expected_ram.data(),expected_ram.size()) ||
    std::memcmp(memory.ram()+0x217F2Cu,expected_counters.data(),expected_counters.size())){
   std::fprintf(stderr,"Init mismatch source_mode=%u descriptor=%x flags=%x word=%x traces=%zu/%zu\n",source_mode,descriptor,flags,word,expected_trace.size(),trace.size());
   for(auto a:expected_trace)std::fprintf(stderr,"N %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   for(auto a:trace)std::fprintf(stderr,"C %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   return 1;
  }
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),initial_full.data(),initial_full.size());cpu_trace.clear();
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  auto actual=initial;
  const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
   c.pc=target;auto nested=options;nested.max_instructions=20000u;
   if(dream::devinterp::run(c,memory,c.pr,nested)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Actor initialization callee did not return");
  };
  cpu_c_accesses=&cpu_trace;kofxi::call_actor_initialization(actual,memory,callee);cpu_c_accesses=nullptr;
  if(std::memcmp(actual.r,ctx.r,sizeof ctx.r)||std::memcmp(actual.fr,ctx.fr,sizeof ctx.fr)||actual.pr!=ctx.pr||actual.cycles!=ctx.cycles||actual.t!=ctx.t||actual.sr!=ctx.sr||actual.fpscr!=ctx.fpscr||actual.fpul!=ctx.fpul||actual.mach!=ctx.mach||actual.macl!=ctx.macl||cpu_trace!=expected_cpu||std::memcmp(memory.ram(),expected_full.data(),expected_full.size()))throw std::runtime_error("Actor initialization CPU mismatch");
  ++cases;
 }
 std::printf("PASS: %u actor-init cases; bridge arguments/order, external access order, object and counter bytes; no callees stubbed; counter helper real; semantic return ignored; CPU R/FR/context/cycles/private accesses and full RAM checked\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
