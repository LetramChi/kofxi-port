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
 auto check=[&](bool init,unsigned word,unsigned alignment,int displacement){
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t record=0x8C900100u+alignment,source=record+static_cast<uint32_t>(displacement);
  std::memset(memory.ram()+0x8FFFF0u,0x5A,0x2020u);
  for(uint32_t i=0;i<128u;++i)memory.write8(source+i,static_cast<uint8_t>(word+i));
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  trace.clear();
  memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};ctx.pc=init?0x8C08DA18u:0x8C08DAAEu;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=record;ctx.r[5]=source;ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  uint32_t result=init?uni_8c08da18(record):uni_8c08daae(record,source);
  if(result!=ctx.r[0]||trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Context helper mismatch");
  ++cases;
 };
 for(bool init:{false,true})for(unsigned word=0;word<256;++word)for(unsigned alignment=0;alignment<4;++alignment)for(int displacement:{-4,-1,0,1,4,64})check(init,word,alignment,displacement);
 std::printf("PASS: %u transform cases; ordered accesses and all observed RAM bytes; r0 checked; ABI/cycles excluded\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
