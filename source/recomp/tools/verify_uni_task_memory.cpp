#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include "../devices/uni_task_memory_abi.h"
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
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=10000;
 unsigned cases=0;
 auto check=[&](bool copy,unsigned count,unsigned value,int displacement,unsigned terminator){
  memory.on_ram_read={};memory.on_watch_write={};
  constexpr uint32_t source=0x8C900100u;
  uint32_t destination=source+static_cast<uint32_t>(displacement);
  std::memset(memory.ram()+0x8FFFF0u,0x5A,0x2020u);
  for(unsigned i=0;i<128u;++i)memory.write8(source+i,static_cast<uint8_t>(value));
  memory.write8(source+terminator,0u);
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  trace.clear();
  memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=copy?0x8C0FC9F4u:0x8C022BE0u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=destination;ctx.r[5]=copy?source:value|0xABCD0000u;ctx.r[6]=count;ctx.next_event=~0ull;
  for(unsigned i=0;i<4;++i)ctx.r[i]=0xA5151234u+i*0x11111111u;
  for(unsigned i=7;i<15;++i)ctx.r[i]=0x5A001122u+i*0x11111111u;
  for(unsigned i=0;i<16;++i)ctx.fr[i]=static_cast<float>(i+1)*.25f;
  ctx.mach=0xA5A51234u;ctx.macl=0x12345678u;ctx.fpul=0xFEEDFACEu;ctx.t=(cases&1u)!=0u;ctx.cycles=cases&63u;
  const auto initial=ctx;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  uint32_t result=0u;
  if(copy)result=uni_8c0fc9f4(destination,source,count);
  else uni_8c022be0(destination,value|0xABCD0000u,count);
  if((copy&&result!=ctx.r[0])||trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Memory operation mismatch");
  std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  auto actual=initial;if(copy)kofxi::call_task_name_copy(actual,memory);else kofxi::call_task_byte_fill(actual,memory);
  if(std::memcmp(actual.r,ctx.r,sizeof ctx.r)||std::memcmp(actual.fr,ctx.fr,sizeof ctx.fr)||actual.pr!=ctx.pr||actual.cycles!=ctx.cycles||actual.t!=ctx.t||actual.sr!=ctx.sr||actual.fpscr!=ctx.fpscr||actual.fpul!=ctx.fpul||actual.mach!=ctx.mach||actual.macl!=ctx.macl||trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Memory CPU contract mismatch");
  ++cases;
 };
 for(unsigned count=1;count<=256;++count)for(unsigned value=0;value<256;++value)
 for(int alignment=0;alignment<4;++alignment)check(false,count,value,alignment,127u);
 const auto fill_cases=cases;
 for(unsigned count=0;count<=32;++count)for(unsigned terminator=0;terminator<=33;++terminator)
 for(unsigned value:{1u,0x80u,0xFFu})for(int displacement:{-4,-1,0,1,4,32})
 check(true,count,value,displacement,terminator);
 std::printf("Fill cases: %u; copy cases: %u\n",fill_cases,cases-fill_cases);
 std::printf("PASS: %u memory operation cases; ordered accesses and all observed RAM bytes; copy r0 checked; fill return ignored; CPU R/FR/context/cycles and ordered accesses checked\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
