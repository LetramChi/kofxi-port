#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t,uint32_t,uint32_t){throw std::runtime_error("Unexpected C write");}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 for(uint32_t a=0x8C27CBF8u;a<0x8C27D700u;a+=4u)memory.write32(a,a^0xD00D1234u);
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 unsigned cases=0;
 for(uint32_t descriptor=0;descriptor<256u;++descriptor)for(bool present:{false,true})
 for(uint32_t value:{0u,0x8C900100u,0xFFFFFFFFu}){
  memory.on_ram_read={};memory.on_watch_write={};
  for(uint32_t a=0x8C27CBF8u;a<0x8C27D700u;a+=4u)memory.write32(a,present?0x8C900000u:0u);
  memory.write32(0x8C900010u,value);
  trace.clear();memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if((a>=0x8C27CBF8u && a<0x8C27D700u)||a==0x8C900010u)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t,unsigned){if((a&0xFFFFFFu)>=0x100000u)throw std::runtime_error("Unexpected native external write");};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0A3836u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  uint32_t result=uni_8c0a3836(descriptor|0xFFFF0000u);
  if(result!=ctx.r[0] || trace!=expected){std::fprintf(stderr,"descriptor=%x present=%d result=%x expected=%x traces=%zu/%zu\n",descriptor,present,result,ctx.r[0],trace.size(),expected.size());for(auto a:expected)std::fprintf(stderr,"N %x %x\n",a.address,a.value);for(auto a:trace)std::fprintf(stderr,"C %x %x\n",a.address,a.value);throw std::runtime_error("Parent query mismatch");}
  ++cases;
 }
 std::printf("PASS: %u cases; opponent actor query r0, ordered reads, no external writes\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
