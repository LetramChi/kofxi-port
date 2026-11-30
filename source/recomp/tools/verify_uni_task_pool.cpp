#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include "../devices/uni_task_pool_abi.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access{bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
static std::vector<Access>* cpu_trace=nullptr;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});if(cpu_trace)cpu_trace->push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});if(cpu_trace)cpu_trace->push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 unsigned cases=0;
 for(bool release:{false,true})for(uint32_t index=0;index<65536;++index)for(uint32_t pointer:{0u,0x8C900000u,0xFFFFFFFFu}){
  memory.on_ram_read={};memory.on_watch_write={};
  const auto slot=0x8C193044u+(release?((index-1u)&65535u):index)*4u;
  memory.write32(slot,0xDEADBEEFu);memory.write32(0x8C193444u,0xABCD0000u|index);
  const auto oldslot=memory.read32(slot),oldindex=memory.read32(0x8C193444u);
  std::vector<Access> native_cpu;
  memory.write32(0x8C00DFFCu,0x5A5A5A5Au);
  trace.clear();memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C193044u && a<0x8C1D3044u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});if((a>=0x8C193044u&&a<0x8C1D3044u)||a==0x8C00DFFCu)native_cpu.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C193044u && a<0x8C1D3044u)trace.push_back({true,n*8u,a,v&(n==2?65535u:~0u)});if((a>=0x8C193044u&&a<0x8C1D3044u)||a==0x8C00DFFCu)native_cpu.push_back({true,n*8u,a,v&(n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=release?0x8C079CB4u:0x8C079C7Cu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=pointer;ctx.next_event=~0ull;
  for(unsigned i=0;i<15;++i){ctx.r[i]=0xA5110011u+i*0x1020304u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[4]=pointer;ctx.fr[15]=4.f;ctx.t=(cases&1u)!=0u;ctx.cycles=cases&63u;ctx.mach=0xA511u;ctx.macl=0x12345678u;ctx.fpul=0xCAFEBABEu;
  const auto initial=ctx;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};
  auto newslot=memory.read32(slot),newindex=memory.read32(0x8C193444u);
  memory.write32(slot,oldslot);memory.write32(0x8C193444u,oldindex);trace.clear();
  uint32_t result=0;if(release)uni_8c079cb4(pointer);else result=uni_8c079c7c();
  if((!release&&result!=ctx.r[0])||trace!=expected||memory.read32(slot)!=newslot||memory.read32(0x8C193444u)!=newindex)throw std::runtime_error("Task pool mismatch");
  memory.write32(slot,oldslot);memory.write32(0x8C193444u,oldindex);memory.write32(0x8C00DFFCu,0x5A5A5A5Au);
  std::vector<Access> actual_cpu;trace.clear();cpu_trace=&actual_cpu;
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a==0x8C00DFFCu)actual_cpu.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a==0x8C00DFFCu)actual_cpu.push_back({true,n*8u,a,v});};
  auto actual=initial;if(release)kofxi::call_task_pool_return(actual,memory);else kofxi::call_task_pool_take(actual,memory);
  cpu_trace=nullptr;memory.on_ram_read={};memory.on_watch_write={};
  if(std::memcmp(actual.r,ctx.r,sizeof(ctx.r))||std::memcmp(actual.fr,ctx.fr,sizeof(ctx.fr))||actual.pr!=ctx.pr||actual.t!=ctx.t||actual.cycles!=ctx.cycles||actual.sr!=ctx.sr||actual.fpscr!=ctx.fpscr||actual.fpul!=ctx.fpul||actual.mach!=ctx.mach||actual.macl!=ctx.macl||actual_cpu!=native_cpu||memory.read32(slot)!=newslot||memory.read32(0x8C193444u)!=newindex||memory.read32(0x8C00DFFCu)!=(release?pointer:0x5A5A5A5Au))throw std::runtime_error("Task pool CPU contract mismatch");
  ++cases;
 }
 std::printf("PASS: %u task-pool cases; semantic C and CPU adapters: R/FR, PR, cycles, T/SR/FPSCR/FPUL/MAC, ordered external/private accesses, slot/index/stack bytes\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
