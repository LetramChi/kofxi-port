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
struct Call {uint32_t selector,mode;bool operator==(const Call&)const=default;};
struct Bridge {uint32_t base;std::vector<Call> calls;};
static uint32_t invoke(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t){
 auto& x=*static_cast<Bridge*>(opaque);if(target!=0x8C0BCF20u||n!=2u)throw std::runtime_error("unexpected bridge");
 x.calls.push_back({a,b});return x.base;
}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(uint32_t selector:{0u,0x7FFFu,0x8000u,0xFFFFu})for(uint32_t index:{0u,1u,0x7FFFu,0xFFFFu})
 for(unsigned field=0;field<256;++field)for(unsigned pattern:{0u,0x7Fu,0x80u,0xFFu})for(bool present:{false,true}){
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t record=0x8C900000u+index*18u;
  for(unsigned j=0;j<18;++j)memory.write8(record+j,static_cast<uint8_t>(pattern+j));
  memory.write8(0x8C35B058u+(selector&255u),0u);
  memory.write32(0x8C35B21Cu,present?0x8C8FF000u:0u);
  memory.write16(0x8C8FF000u,0x1000u);
  trace.clear();memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C180000u)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t,unsigned){if(a>=0x8C180000u)throw std::runtime_error("external write");};
  Bridge native{present?0x8C900000u:0u,{}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0BCFEEu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  ctx.r[4]=selector|0xABCD0000u;ctx.r[5]=index|0x12340000u;ctx.r[6]=field|0xFFFF0000u;
  bool returned=false;
  for(unsigned step=0;!returned;++step){if(step>200u)throw std::runtime_error("native timeout");

   auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);returned=stop==dream::devinterp::Stop::Returned;
   if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("native stop");
  }
  auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  Bridge lifted{native.base,{}};UniSec4Calls calls{invoke,&lifted,nullptr,0u,0u};
  uint32_t result=uni_8c0bcfee(selector|0xABCD0000u,index|0x12340000u,field|0xFFFF0000u,&calls);
  if(result!=ctx.r[0]||trace!=expected||lifted.calls!=native.calls)throw std::runtime_error("parameter mismatch");
  ++cases;
 }
 std::printf("PASS: %u cases; parameter lookup r0, ordered reads, real base query, no external writes\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
