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
 auto check=[&](unsigned control,unsigned side,uint32_t increment,uint32_t old){
  memory.on_ram_read={};memory.on_watch_write={};
  constexpr uint32_t fixture=0x27CB00u;
  std::memset(memory.ram()+fixture,0x5A,0x1000u);
  memory.write8(0x8C27CB5Du,static_cast<uint8_t>(control));
  memory.write32(0x8C27CBE8u+side*0x1F8u,old);
  const auto before=std::vector<uint8_t>(memory.ram()+fixture,memory.ram()+fixture+0x1000u);
  trace.clear();
  memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C27CB00u && a<0x8C27DB00u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C27CB00u && a<0x8C27DB00u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C0A5E94u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=side;ctx.r[5]=increment;ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+fixture,memory.ram()+fixture+0x1000u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+fixture,before.data(),before.size());trace.clear();
  uni_8c0a5e94(side,increment);
  if(trace!=expected||std::memcmp(memory.ram()+fixture,ram.data(),ram.size()))throw std::runtime_error("Context helper mismatch");
  ++cases;
 };
 for(unsigned control=0;control<256;++control)for(unsigned side=0;side<4;++side)for(uint32_t increment:{0u,100u,0xFFFFFF9Cu,0x7FFFFFFFu,0x80000000u})for(uint32_t old:{0u,0x7FFFFFFFu,0xFFFFFFFFu})check(control,side,increment,old);
 std::printf("PASS: %u side increment cases; ordered accesses and all observed RAM bytes; r0 ignored; ABI/cycles excluded\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
