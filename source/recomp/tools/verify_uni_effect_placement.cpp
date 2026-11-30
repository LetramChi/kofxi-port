#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_creation_placement_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access{bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 const bool abi=std::getenv("KOFXI_VERIFY_CREATION_PLACEMENT_ABI")!=nullptr;
 unsigned cases=0;
 auto check=[&](unsigned mode,unsigned flags,unsigned x,unsigned y,unsigned px,unsigned py){
  memory.on_ram_read={};memory.on_watch_write={};
  constexpr uint32_t base=0x8C900000u;
  uint32_t actor=mode==1?0u:base,source=mode==2?0u:mode==3?base:mode==4?base-2u:base+0x1000u;
  std::memset(memory.ram()+0x8FFFF0u,0x5A,0x2020u);
  if(actor){memory.write16(actor+0x5ECu,static_cast<uint16_t>(x));memory.write16(actor+0x5EEu,static_cast<uint16_t>(y));}
  if(source){memory.write8(source+0x8Cu,static_cast<uint8_t>(flags));memory.write16(source,static_cast<uint16_t>(px));memory.write16(source+2u,static_cast<uint16_t>(py));}
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  trace.clear();std::vector<Access> cpu_trace;
  std::memset(memory.ram()+0xDFF0u,0xA5,16u);
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if((a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(abi&&((a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFF0u&&a<0x8C00E000u)))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if((a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});if(abi&&((a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFF0u&&a<0x8C00E000u)))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0B1370u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=actor;ctx.r[5]=source;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.r[4]=actor;ctx.r[5]=source;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  const auto initial=ctx;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected_cpu_trace=cpu_trace;
  const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  uni_8c0b1370(actor,source);
  if(trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Placement mismatch");
  if(abi){
   std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());std::memset(memory.ram()+0xDFF0u,0xA5,16u);cpu_trace.clear();
   memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if((a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFF0u&&a<0x8C00E000u))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if((a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFF0u&&a<0x8C00E000u))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   auto adapted=initial;kofxi::call_creation_placement(adapted,memory);
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||cpu_trace!=expected_cpu_trace||std::memcmp(memory.ram()+0xDFF0u,expected_stack.data(),16u)||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Placement CPU contract mismatch");
  }
  ++cases;
 };
 for(unsigned flags=0;flags<256;++flags)for(unsigned mode=0;mode<5;++mode)check(mode,flags,0x8000,0xFFFF,0x7FFF,0x8000);
 for(unsigned flags=0;flags<4;++flags)for(unsigned word=0;word<65536;++word){check(0,flags,word,word^0xFFFFu,0x7FFFu,0x8000u);check(0,flags,0x8000u,0xFFFFu,word,word^0xFFFFu);}
 std::printf("Placement CPU adapter: %s\n",abi?"enabled (context/cycles/private stack)":"disabled");
 std::printf("PASS: %u placement cases; ordered accesses and all observed RAM bytes; CPU comparison selected above\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
