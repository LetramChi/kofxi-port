#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include "../devices/uni_parent_context_abi.h"
#include "uni_a029_0a377a_original.inc"
#include <cstdlib>
#include <algorithm>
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
static std::vector<unsigned char> load_file(const char* path){
 std::ifstream f(path,std::ios::binary);
 if(!f)throw std::runtime_error(std::string("cannot open ")+path);
 return {std::istreambuf_iterator<char>(f),{}};
}
// Instruction-level differential on the captured natural entry: the emitted
// reference and the C ABI body must leave the same full Ctx, the same 16 MiB of
// RAM and the same ordered accesses (private frame included). IRQ is disabled
// here; the dispatcher's natural IRQ case is a separate contract.
static int run_natural(const char* ram_path,const char* ctx_path){
 auto ram=load_file(ram_path), ctx_image=load_file(ctx_path);
 if(ram.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("natural RAM is not 16 MiB");
 if(ctx_image.size()!=sizeof(dream::sh4::Ctx))throw std::runtime_error("wrong Ctx size");
 dream::mem::DcMemory memory;
 std::memcpy(memory.ram(),ram.data(),ram.size());
 memory.set_fast_main_ram(nullptr); // observe every read and write on both bodies
 memory.watch_lo=0u;memory.watch_hi=0xFFFFFFFFu;
 hal_mem_set_ram(memory.ram());
 dream::sh4::Ctx initial{};std::memcpy(&initial,ctx_image.data(),sizeof initial);
 // The probe snapshot is taken at the call site, so pc still points into the
 // caller; this differential starts at the callee entry like the original call.
 initial.pc=0x8C0A377Au;
 initial.next_event=~std::uint64_t{0};
 auto arm=[&]{
  trace.clear();
  memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){trace.push_back({n*8u,a,v&(n==1u?255u:n==2u?65535u:~0u)});};
 };
 arm();
 auto expected=initial;
 a377a_original::fn_8c0a377a(expected,memory);
 if(memory.faults().total()!=0)throw std::runtime_error("emitted reference faulted");
 const auto expected_trace=trace;
 std::vector<unsigned char> expected_ram(memory.ram(),memory.ram()+ram.size());
 std::memcpy(memory.ram(),ram.data(),ram.size());
 arm();
 auto actual=initial;
 kofxi::call_descriptor_fighter_context(actual,memory);
 if(memory.faults().total()!=0)throw std::runtime_error("C body faulted");
 const bool same_ctx=std::memcmp(&actual,&expected,sizeof actual)==0;
 const bool same_ram=std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size())==0;
 const bool same_access=trace==expected_trace;
 unsigned guards=0;
 auto corrupt=actual;corrupt.cycles^=1u;
 if(std::memcmp(&corrupt,&expected,sizeof corrupt)!=0)++guards;
 corrupt=actual;corrupt.r[0]^=1u;
 if(std::memcmp(&corrupt,&expected,sizeof corrupt)!=0)++guards;
 auto bad_ram=expected_ram;bad_ram[(initial.r[15]-12u)&0xFFFFFFu]^=1u;
 if(std::memcmp(bad_ram.data(),expected_ram.data(),bad_ram.size())!=0)++guards;
 auto bad_trace=expected_trace;if(!bad_trace.empty()){bad_trace.front().value^=1u;if(!(bad_trace==expected_trace))++guards;}
 std::printf("RESULT NATURAL_0A377A ctx=%d ram=%d accesses=%d guards=%u address=%s descriptor=%08x cycles=%llu accesses_ordered=%zu\n",
  same_ctx,same_ram,same_access,guards,ram_path,initial.r[4],
  static_cast<unsigned long long>(actual.cycles-initial.cycles),expected_trace.size());
 if(!same_ctx){
  for(unsigned i=0;i<16;++i)if(actual.r[i]!=expected.r[i])std::fprintf(stderr,"natural r%u expected=%08x actual=%08x\n",i,expected.r[i],actual.r[i]);
  std::fprintf(stderr,"natural cycles expected=%llu actual=%llu pc expected=%08x actual=%08x\n",
   static_cast<unsigned long long>(expected.cycles),static_cast<unsigned long long>(actual.cycles),expected.pc,actual.pc);
 }
 if(!same_access){
  const auto n=std::min(trace.size(),expected_trace.size());
  for(std::size_t i=0;i<n;++i)if(!(trace[i]==expected_trace[i])){
   std::fprintf(stderr,"natural access %zu expected=%u/%08x/%08x actual=%u/%08x/%08x\n",i,
    expected_trace[i].width,expected_trace[i].address,expected_trace[i].value,
    trace[i].width,trace[i].address,trace[i].value);
   break;
  }
 }
 return (same_ctx&&same_ram&&same_access&&guards==4)?0:1;
}
int main(int argc,char** argv)try{
 if(argc==5&&std::strcmp(argv[2],"--natural")==0)return run_natural(argv[3],argv[4]);
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec> | <rom> --natural <ram> <ctx>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 for(uint32_t a=0x8C27CC00u;a<0x8C27D700u;a+=4u)memory.write32(a,a^0xD00D1234u);
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=100;
 const bool abi=std::getenv("KOFXI_VERIFY_PARENT_CONTEXT_ABI")!=nullptr;
 unsigned cases=0;
 for(bool extra:{false,true})for(uint32_t descriptor=0;descriptor<256u;++descriptor)
 for(uint32_t selector=0;selector<(extra?256u:1u);++selector){
  trace.clear();memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if((a>=0x8C27CC00u && a<0x8C27D700u)||(a>=0x8C00DFF0u&&a<0x8C00E000u))trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C00DFF0u&&a<0x8C00E000u)trace.push_back({n*8u,a,v&(n==1u?255u:n==2u?65535u:~0u)});if((a&0xFFFFFFu)>=0x100000u)throw std::runtime_error("Unexpected native external write");};
  dream::sh4::Ctx ctx{};ctx.pc=extra?0x8C0D0C60u:0x8C0A377Au;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;
  for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*.25f;}
  ctx.r[15]=0x8C00E000u;ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;
  ctx.r[4]=descriptor|0xFFFF0000u;ctx.r[5]=selector|0xABCD0000u;ctx.next_event=~0ull;
  const auto initial=ctx;
  std::memset(memory.ram()+0xDFF0u,0xA5,16u);
  if(dream::devinterp::run(ctx,memory,ctx.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native did not return");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};trace.clear();
  uint32_t result=extra?uni_8c0d0c60(ctx.r[4],selector|0xABCD0000u):uni_descriptor_fighter_context(ctx.r[4]);
  auto semantic_expected=expected;
  std::erase_if(semantic_expected,[](const Access& a){return a.address<0x8C27CC00u;});
  if(result!=ctx.r[0] || trace!=semantic_expected)throw std::runtime_error("Parent query mismatch");
  if(abi){
   auto adapted=initial;trace.clear();
   const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDFF0u,memory.ram()+0xE000u);
   std::memset(memory.ram()+0xDFF0u,0xA5,16u);
   memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C00DFF0u&&a<0x8C00E000u)trace.push_back({n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C00DFF0u&&a<0x8C00E000u)trace.push_back({n*8u,a,v&(n==1u?255u:n==2u?65535u:~0u)});};
   if(extra)kofxi::call_indexed_parent_context(adapted,memory);else kofxi::call_descriptor_fighter_context(adapted,memory);
   if(std::memcmp(adapted.r,ctx.r,sizeof ctx.r)||std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.pr!=ctx.pr||adapted.cycles!=ctx.cycles||adapted.t!=ctx.t||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl||adapted.fpul!=ctx.fpul||adapted.fpscr!=ctx.fpscr||adapted.sr!=ctx.sr||trace!=expected||std::memcmp(memory.ram()+0xDFF0u,expected_stack.data(),16u))throw std::runtime_error("Parent query CPU contract mismatch");
  }
  ++cases;
 }
 std::printf("CPU adapters: %s\n",abi?"enabled":"disabled");
 std::printf("PASS: %u cases; parent query r0, ordered accesses, no external writes\n",cases);return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
