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
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=300;
 unsigned cases=0;
 for(uint32_t descriptor:{0u,0x8300u,0x600C00u,0x608F00u})
 for(uint32_t selector:{0u,0x7FFFu,0x8000u,0xFFFFu})
 for(unsigned variant=0;variant<256;++variant)
 for(uint32_t action:{0u,1u,0x7FFFu,0xFFFFu})
 for(uint32_t mode:{0u,1u,2u,255u})
 for(uint32_t offset:{0x200u,0xFFFFu})for(bool present:{false,true}){
  memory.on_ram_read={};memory.on_watch_write={};
  unsigned row=(selector*37u)&255u;
  memory.write8(0x8C35B058u+(selector&255u),static_cast<uint8_t>(row));
  memory.write32(0x8C35B230u+row*0x98u,present?0x8C900000u:0u);
  for(unsigned entry=0;entry<4;++entry){
   uint32_t base=0x8C901000u+entry*0x2000u;
   memory.write16(0x8C900000u+entry*2u,static_cast<uint16_t>(0x1000u+entry*0x2000u));
   memory.write16(base,0x400u);
   memory.write16(base+variant*2u,static_cast<uint16_t>(offset));
   uint32_t resolved=memory.read16(base+variant*2u);
   if(resolved==0xFFFFu)resolved=memory.read16(base);
   memory.write8(base+action,static_cast<uint8_t>(variant+action+mode));
   memory.write8(base+resolved+action,static_cast<uint8_t>(variant+action+mode+128u));
  }
  trace.clear();memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C180000u)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t,unsigned){if(a>=0x8C180000u)throw std::runtime_error("external write");};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0BD116u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  ctx.r[4]=descriptor;ctx.r[5]=selector;ctx.r[6]=variant|0xFFFF0000u;ctx.r[7]=action|0xABCD0000u;ctx.next_event=~0ull;
  memory.write32(ctx.r[15],mode|0xABCD0000u);
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  uint32_t result=uni_8c0bd116(descriptor,selector,variant|0xFFFF0000u,action|0xABCD0000u,mode|0xABCD0000u);
  if(result!=ctx.r[0]||trace!=expected)throw std::runtime_error("base query mismatch");
  ++cases;
 }
 std::printf("PASS: %u cases; action metadata r0, ordered reads, no external writes\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
