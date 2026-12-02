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
struct Access {bool write;unsigned width;uint32_t address,value;bool operator==(const Access&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(a>=0x8C180000u)trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(a>=0x8C180000u)trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=300;
 unsigned cases=0;
 constexpr uint32_t actor=0x8C800000u,scratch=0x8C00DFD8u;
 for(uint32_t descriptor:{0x100u,0x400u,0x500u,0x1000u})
 for(uint32_t action:{0u,1u,2u,0x7FFFu,0xFFFFu})
 for(unsigned variant=0;variant<256;++variant)
 for(bool present:{false,true})for(uint32_t count:{0u,1u,2u,0xFFFFu}){
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x800000u,0x5A,0x600u);
  memory.write32(actor+0xDCu,descriptor);memory.write16(actor+0xEAu,7u);memory.write8(actor+0xF7u,static_cast<uint8_t>(variant));
  memory.write8(0x8C35B058u+7u,3u);
  for(uint32_t pointer:{0x8C35B238u,0x8C35B23Cu})memory.write32(pointer+3u*0x98u,present?0x8C900000u:0u);
  memory.write16(0x8C900000u+variant*2u,0x1000u);
  memory.write16(0x8C901000u,static_cast<uint16_t>(count));
  memory.write16(0x8C901002u+action*2u,0x200u);
  memory.write8(0x8C901200u,static_cast<uint8_t>(variant));
  auto before=std::vector<uint8_t>(memory.ram()+0x800000u,memory.ram()+0x800600u);
  trace.clear();memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C180000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C180000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C079176u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  ctx.r[4]=actor;ctx.r[5]=action|0xABCD0000u;ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto after=std::vector<uint8_t>(memory.ram()+0x800000u,memory.ram()+0x800600u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x800000u,before.data(),before.size());trace.clear();
  UniSec4Calls calls{};calls.action_scratch=scratch;
  uni_8c079176(actor,action|0xABCD0000u,&calls);
  if(trace!=expected||std::memcmp(memory.ram()+0x800000u,after.data(),after.size()))throw std::runtime_error("script preparation mismatch");
  ++cases;
 }
 std::printf("PASS: %u cases; script preparation ordered accesses and full actor bytes; no synthetic callees\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
