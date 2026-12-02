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
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=500;
 unsigned cases=0;
 for(unsigned banks=0;banks<8;++banks)for(uint32_t selector:{0u,1u,0x7FFFu,0xFFFFu})
 for(unsigned variant=0;variant<256;++variant)for(uint32_t value:{0u,0x7FFFu,0x8000u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  const uint32_t bases[]={0x8C900000u,0x8C901000u,0x8C902000u};
  const uint32_t tables[]={0x8C35B204u,0x8C35B20Cu,0x8C35B214u};
  uint32_t row=selector&255u;
  memory.write8(0x8C35B058u+selector,static_cast<uint8_t>(row));
  for(unsigned i=0;i<3;++i){memory.write32(tables[i]+row*0x98u,bases[i]);
   memory.write16(bases[i],0x1234u);memory.write16(bases[i]+variant*2u,static_cast<uint16_t>(value));}
  constexpr uint32_t scratch=0x8C00DFF0u;
  std::memset(memory.ram()+0xDFF0u,0x5A,16u);memory.write32(scratch+4u,bases[0]);
  auto before=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
  auto observed=[](uint32_t a){return (a>=scratch&&a<scratch+16u)||a>=0x8C180000u;};
  trace.clear();
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  uint32_t descriptor=(banks&1u?0x100u:0u)|(banks&2u?0x400u:0u)|(banks&4u?0x1000u:0u);
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0BC976u;ctx.pr=0x8C00F000u;ctx.r[15]=scratch+16u;
  ctx.r[4]=descriptor;ctx.r[5]=selector|0xABCD0000u;ctx.r[6]=variant|0xFFFF0000u;ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto frame=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0xDFF0u,before.data(),before.size());trace.clear();
  uint32_t result=uni_8c0bc976(descriptor,selector|0xABCD0000u,variant|0xFFFF0000u,scratch);
  if(result!=ctx.r[0]||trace!=expected||std::memcmp(memory.ram()+0xDFF0u,frame.data(),frame.size()))throw std::runtime_error("Action table mismatch");
  ++cases;
 }
 std::printf("PASS: %u action table cases; ordered frame/table accesses and all local-frame bytes; r0 checked; ABI/cycles excluded\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
