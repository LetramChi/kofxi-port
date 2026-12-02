#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include "../devices/uni_task_heap_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access{bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
static std::vector<Access>* cpu_c_accesses=nullptr;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});if(cpu_c_accesses)cpu_c_accesses->push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=500;
 unsigned cases=0;
 auto check=[&](unsigned layout,unsigned size){
  memory.on_ram_read={};memory.on_watch_write={};
  constexpr uint32_t base=0x8C900000u;
  std::memset(memory.ram()+0x8FFFF0u,0x5A,0x2020u);
  uint32_t block=base+0x100u,next=base+0x200u;
  memory.write32(0x8C213C50u,layout&1u?base:block);
  memory.write32(base,block);memory.write32(base+4u,layout&2u?0x100u:0xFFFFFF00u);
  memory.write32(block,layout&4u?next:0u);memory.write32(block+4u,size);
  memory.write32(next,0u);memory.write32(next+4u,layout&8u?0x100u:0xFFFFFF00u);
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  const auto oldhead=memory.read32(0x8C213C50u);
  std::memset(memory.ram()+0xDFC0u,0xA5,0x40u);
  const auto oldstack=std::vector<uint8_t>(memory.ram()+0xDFC0u,memory.ram()+0xE000u);
  std::vector<Access> cpu_trace;
  trace.clear();
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if(a==0x8C213C50u||(a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFC0u&&a<0x8C00E000u))cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});if(a==0x8C213C50u||(a&0xFFFFFFu)>=0x8FFFF0u||(a>=0x8C00DFC0u&&a<0x8C00E000u))cpu_trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C079E08u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=layout==16u?0u:block+8u;ctx.next_event=~0ull;
  for(unsigned i=0;i<4;++i)ctx.r[i]=0xA5151234u+i*0x11111111u;
  for(unsigned i=5;i<15;++i)ctx.r[i]=0x5A001122u+i*0x11111111u;
  for(unsigned i=0;i<16;++i)ctx.fr[i]=static_cast<float>(i+1)*.25f;
  ctx.mach=0xA5A51234u;ctx.macl=0x12345678u;ctx.fpul=0xFEEDFACEu;ctx.t=(cases&1u)!=0u;ctx.cycles=cases&63u;
  const auto initial=ctx;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected_cpu=cpu_trace;
  const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDFC0u,memory.ram()+0xE000u);
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  uni_8c079e08(layout==16u?0u:block+8u);
  if(trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Heap semantic mismatch");
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());
  memory.write32(0x8C213C50u,oldhead);std::memcpy(memory.ram()+0xDFC0u,oldstack.data(),oldstack.size());
  cpu_trace.clear();trace.clear();cpu_c_accesses=&cpu_trace;
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C00DFC0u&&a<0x8C00E000u)cpu_trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C00DFC0u&&a<0x8C00E000u)cpu_trace.push_back({true,n*8u,a,v});};
  auto actual=initial;kofxi::call_task_heap_release(actual,memory);cpu_c_accesses=nullptr;
  memory.on_ram_read={};memory.on_watch_write={};
  if(std::memcmp(actual.r,ctx.r,sizeof ctx.r)||std::memcmp(actual.fr,ctx.fr,sizeof ctx.fr)||actual.pr!=ctx.pr||actual.cycles!=ctx.cycles||actual.t!=ctx.t||actual.sr!=ctx.sr||actual.fpscr!=ctx.fpscr||actual.fpul!=ctx.fpul||actual.mach!=ctx.mach||actual.macl!=ctx.macl||cpu_trace!=expected_cpu||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size())||std::memcmp(memory.ram()+0xDFC0u,expected_stack.data(),expected_stack.size()))throw std::runtime_error("Heap CPU contract mismatch");
  ++cases;
 };
 for(unsigned layout=0;layout<17;++layout)for(uint32_t size:{0u,8u,0x100u,0xFFFFFF00u,0xFFFFFFF8u,0x80000000u})check(layout,size);
 std::printf("PASS: %u heap release cases; ordered accesses and all observed RAM bytes; semantic free return ignored; CPU registers/context/cycles/private stack and ordered external/private accesses checked\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
