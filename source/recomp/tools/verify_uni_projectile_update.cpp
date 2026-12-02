#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_creation_update_abi.h"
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
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({false,w,a,v});if(cpu_c_accesses&&observed(a))cpu_c_accesses->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(observed(a))trace.push_back({true,w,a,v});if(cpu_c_accesses&&observed(a))cpu_c_accesses->push_back({true,w,a,v});}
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
 const bool abi=std::getenv("KOFXI_VERIFY_CREATION_UPDATE_ABI")!=nullptr;
 unsigned cases=0;
 for(uint32_t descriptor:{0x100u,0x400u})
 for(unsigned flags=0;flags<256;++flags)for(bool copy:{false,true})
 for(unsigned action:{0u,1u,2u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  constexpr uint32_t actor=0x8C900000u,parent=0x8C910000u,rival=0x8C920000u;
  unsigned variant=(flags*37u)&255u,tag=flags&3u;
  std::memset(memory.ram()+0x900000u,0x5A,0x50000u);
  memory.write32(actor+0xDCu,descriptor);memory.write16(actor+0xF0u,static_cast<uint16_t>(action));
  memory.write16(actor+0xEAu,7u);memory.write8(actor+0xF7u,static_cast<uint8_t>(variant));
  memory.write32(actor+0x4A0u,copy?0x20u:0u);
  for(uint32_t address=0x8C27CBF8u;address<0x8C27D700u;address+=4u)memory.write32(address,actor+0x1000u);
  memory.write32(actor+0x1010u,parent);
  memory.write32(0x8C27CBF8u+0x1F8u,actor+0x1100u);memory.write32(actor+0x1110u,rival);
  memory.write32(parent+0xDCu,4u);memory.write16(parent+0xEAu,7u);
  memory.write16(parent+0x4DAu,0x7FFFu);memory.write16(rival+0x4DAu,0xFFFFu);
  memory.write8(0x8C35B058u+7u,0u);
  memory.write8(0x8C27CB5Du,static_cast<uint8_t>(flags&3u));
  for(uint32_t table:{0x8C35B204u,0x8C35B20Cu})memory.write32(table,actor+0x2000u);
  memory.write16(actor+0x2000u+variant*2u,0x1000u);memory.write32(actor+0x3000u,2u);
  memory.write32(0x8C35B230u,actor+0x4000u);
  for(unsigned entry=0;entry<4;++entry){
   unsigned base=actor+0x5000u+entry*0x1000u;
   memory.write16(actor+0x4000u+entry*2u,static_cast<uint16_t>(0x1000u+entry*0x1000u));
   memory.write16(base+variant*2u,0x400u);
   memory.write8(base+action,static_cast<uint8_t>(entry<2?flags:tag));
   memory.write8(base+0x400u+action,static_cast<uint8_t>(entry<2?flags:tag));
  }
  memory.write32(0x8C35B21Cu,actor+0x9000u);memory.write16(actor+0x9000u,0x1000u);
  for(unsigned j=0;j<72;++j)memory.write8(actor+0xA000u+j,static_cast<uint8_t>(flags+j));
  for(uint32_t table:{0x8C35B238u,0x8C35B23Cu})memory.write32(table,actor+0xB000u);
  memory.write16(actor+0xB000u+variant*2u,0x1000u);memory.write16(actor+0xC000u,2u);
  memory.write16(actor+0xC002u+action*2u,0x100u);memory.write8(actor+0xC100u,0xA5u);
  auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::vector<Access> cpu_trace;
  auto cpu_observed=[](uint32_t a){return observed(a)||(a>=0x8C00D000u&&a<0x8C00E000u);};
  auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(abi&&cpu_observed(a))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});if(abi&&cpu_observed(a))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;trace.clear();
  Bridges native{&memory,actor,{}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C06EAE4u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  ctx.r[4]=actor;const auto initial=ctx;
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>10000u)throw std::runtime_error("native timeout");
   if(unsigned n=arity(ctx.pc)){ctx.r[0]=invoke(&native,ctx.pc,n,ctx.r[4],ctx.r[5],ctx.r[6]);ctx.pc=ctx.pr;continue;}
   auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);returned=stop==dream::devinterp::Stop::Returned;
   if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("native stop");
  }
  const auto expected_cpu_trace=cpu_trace;
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),pristine.data(),pristine.size());trace.clear();
  memory.on_watch_write=writes;
  Bridges lifted{&memory,actor,{}};UniSec4Calls calls{invoke,&lifted,nullptr,0u,0x8C00DFC0u};
  uni_8c06eae4(actor,&calls);
  if(trace!=expected||lifted.calls!=native.calls||std::memcmp(memory.ram()+0x180000u,ram.data()+0x180000u,ram.size()-0x180000u)){size_t k=0;while(k<trace.size()&&k<expected.size()&&trace[k]==expected[k])++k;std::fprintf(stderr,"flags=%u desc=%x copy=%u trace %zu/%zu at %zu\n",flags,descriptor,copy,trace.size(),expected.size(),k);if(k<trace.size())std::fprintf(stderr,"C %x %u %x\n",trace[k].address,trace[k].width,trace[k].value);if(k<expected.size())std::fprintf(stderr,"N %x %u %x\n",expected[k].address,expected[k].width,expected[k].value);throw std::runtime_error("projectile update mismatch");}
  if(abi){
   memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),pristine.data(),pristine.size());trace.clear();cpu_trace.clear();
   memory.on_ram_read=reads;memory.on_watch_write=writes;
   auto adapted=initial;
   const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
    c.pc=target;auto nested_options=options;nested_options.max_instructions=20000u;
    if(dream::devinterp::run(c,memory,c.pr,nested_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Update CPU callee did not return");
   };
   cpu_c_accesses=&cpu_trace;
   kofxi::call_projectile_action_update(adapted,memory,callee);
   cpu_c_accesses=nullptr;
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||cpu_trace!=expected_cpu_trace||std::memcmp(memory.ram(),ram.data(),ram.size()))throw std::runtime_error("Projectile update CPU composition mismatch");
  }
  ++cases;
 }
 std::printf("CPU composition: %s\n",abi?"enabled (full RAM/private stack/context/cycles)":"disabled");
 std::printf("PASS: %u projectile update cases; ordered external accesses, no controlled callees; explicit lookup frame, external RAM; CPU comparison selected above\n",cases);
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
