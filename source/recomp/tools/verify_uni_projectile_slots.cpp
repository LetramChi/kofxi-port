#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstdlib>
#include "../devices/uni_projectile_slots_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access{bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
static std::vector<Access>* cpu_c_accesses=nullptr;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=500;
 const bool abi=std::getenv("KOFXI_VERIFY_PROJECTILE_SLOTS_ABI")!=nullptr;
 unsigned cases=0;
 auto check=[&](bool init,unsigned word,unsigned alignment){
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x8FFFF0u,0x5A,0x2020u);
  for(unsigned side=0;side<4;++side)for(unsigned slot=0;slot<8;++slot)memory.write32(0x8C27CC54u+side*0x1F8u+slot*4u,(word&(1u<<slot))?0x8C900000u:0u);
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  trace.clear();std::vector<Access> cpu_trace;
  std::memset(memory.ram()+0xDFF0u,0xA5,16u);
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C27CC54u && a<0x8C27D25Cu)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(abi&&((a>=0x8C27CC54u&&a<0x8C27D25Cu)||(a>=0x8C00DFF0u&&a<0x8C00E000u)))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C27CC54u && a<0x8C27D25Cu)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});if(abi&&((a>=0x8C27CC54u&&a<0x8C27D25Cu)||(a>=0x8C00DFF0u&&a<0x8C00E000u)))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=init?0x8C0B11A6u:0x8C0B114Cu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=alignment|0xFFFF0000u;ctx.r[5]=word|0xABCD0000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.r[4]=alignment|0xFFFF0000u;ctx.r[5]=word|0xABCD0000u;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  const auto initial=ctx;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected_cpu_trace=cpu_trace;
  const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  uint32_t result=init?uni_8c0b11a6(alignment|0xFFFF0000u):uni_8c0b114c(alignment|0xFFFF0000u);
  if(result!=ctx.r[0]||trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Context helper mismatch");
  if(abi){
   std::memset(memory.ram()+0xDFF0u,0xA5,16u);cpu_trace.clear();
   memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C00DFF0u&&a<0x8C00E000u)cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C00DFF0u&&a<0x8C00E000u)cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   auto adapted=initial;cpu_c_accesses=&cpu_trace;
   if(init)kofxi::call_projectile_first_slot(adapted,memory);else kofxi::call_projectile_slot_count(adapted,memory);
   cpu_c_accesses=nullptr;
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.sr!=ctx.sr||adapted.fpscr!=ctx.fpscr||adapted.fpul!=ctx.fpul||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||cpu_trace!=expected_cpu_trace||std::memcmp(memory.ram()+0xDFF0u,expected_stack.data(),16u))throw std::runtime_error("Projectile slot CPU contract mismatch");
  }
  ++cases;
 };
 for(unsigned word=0;word<256;++word)for(unsigned descriptor=0;descriptor<64;++descriptor){check(false,word,descriptor);check(true,word,descriptor);}
 std::printf("Slot CPU adapters: %s\n",abi?"enabled (shared C reads, context/cycles/private stack)":"disabled");
 std::printf("PASS: %u projectile slot query cases; ordered accesses and all observed RAM bytes; r0 checked; CPU comparison selected above\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
