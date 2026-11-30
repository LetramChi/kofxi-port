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
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=3000;
 unsigned cases=0;
 auto check=[&](unsigned leaf,unsigned word,unsigned alignment){
  memory.on_ram_read={};memory.on_watch_write={};
  uint32_t record=0x8C900000u+alignment;
  for(unsigned j=0;j<0x2020u;++j)memory.ram()[0x8FFFF0u+j]=static_cast<uint8_t>(word+j);
  const auto before=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  trace.clear();
  memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a==0x8C213C50u || (a&0xFFFFFFu)>=0x8FFFF0u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx ctx{};const uint32_t entries[]={0x8C079108u,0x8C0849A0u,0x8C0DC5DCu,0x8C0C5FE0u,0x8C08408Cu,0x8C0854E0u,0x8C08D9C8u,0x8C082330u,0x8C0823C0u,0x8C0B18F4u,0x8C07F328u,0x8C0AAE3Eu,0x8C0AAEACu,0x8C079474u,0x8C0E23BCu,0x8C095B80u,0x8C095D36u};ctx.pc=entries[leaf];ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.r[4]=record;const uint32_t counts[]={0u,1u,3u,4u,0x80000000u,0xFFFFFFFFu};ctx.r[5]=counts[word%6u];ctx.next_event=~0ull;
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  auto expected=trace;auto ram=std::vector<uint8_t>(memory.ram()+0x8FFFF0u,memory.ram()+0x902010u);
  memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0x8FFFF0u,before.data(),before.size());trace.clear();
  switch(leaf){case 0:uni_8c079108(record);break;case 1:uni_8c0849a0(record);break;case 2:uni_8c0dc5dc(record);break;case 3:uni_8c0c5fe0(record);break;case 4:uni_8c08408c(record);break;case 5:uni_8c0854e0(record);break;case 7:uni_8c082330(record);break;case 8:uni_8c0823c0(record);break;case 9:uni_8c0b18f4(record);break;case 10:uni_8c07f328(record);break;case 11:uni_8c0aae3e(record);break;case 12:uni_8c0aaeac(record);break;case 13:uni_8c079474(record);break;case 14:uni_8c0e23bc(record);break;case 15:uni_8c095b80(record);break;case 16:uni_8c095d36(record);break;case 6:if(uni_8c08d9c8(record,counts[word%6u])!=ctx.r[0])throw std::runtime_error("array return mismatch");break;}
  if(trace!=expected||std::memcmp(memory.ram()+0x8FFFF0u,ram.data(),ram.size()))throw std::runtime_error("Configuration leaf mismatch");
  ++cases;
 };
 for(unsigned leaf=0;leaf<17;++leaf)for(unsigned word=0;word<256;++word)for(unsigned alignment=0;alignment<4;++alignment)check(leaf,word,alignment);
 std::printf("PASS: %u configuration leaf cases; ordered accesses and all observed RAM bytes; r0 ignored; ABI/cycles excluded\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
