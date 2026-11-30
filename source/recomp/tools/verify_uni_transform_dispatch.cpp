// Compare creation bodies while stubbing only allocator/update bridges.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access { bool write; unsigned width; uint32_t address,value;
 bool operator==(const Access&) const = default; };
struct Call {uint32_t target;std::vector<uint32_t> args;bool operator==(const Call&) const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
constexpr uint32_t source=0x8C900000u,actor=0x8C901000u,parent=0x8C902000u,created=0x8C903000u;
struct Bridges {dream::mem::DcMemory* memory;bool failure;std::vector<Call> calls;};
static uint32_t many(void* opaque,uint32_t target,unsigned count,const uint32_t* args){
 auto& b=*static_cast<Bridges*>(opaque); b.calls.push_back({target,{args,args+count}});
 if(count!=3u || args[2]!=1u)throw std::runtime_error("Bad callback contract");
 b.memory->write32(args[1],target^0x12345678u);
 return 0xABCDu;
}
static uint32_t three(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t c){
 const uint32_t args[]={a,b,c};return many(opaque,target,n,args);
}
int main(int argc,char** argv) try {
 if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(uint32_t selector=0;selector<65536u;++selector)
 for(uint32_t operand:{0u,0x7FFFu,0x8000u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x900000u,0x5A,0x4000u);
  constexpr uint32_t scratch=0x8C00DFECu;
  std::memset(memory.ram()+0xDFECu,0xA5,16u);
  std::array<uint32_t,5> args={selector|0xABCD0000u,operand|0x12340000u,
      (operand^0xFFFFu)|0x56780000u,operand|0x9ABC0000u,actor};
  const auto pristine=std::vector<uint8_t>(memory.ram()+0x900000u,memory.ram()+0x904000u);
  const auto counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  Bridges native{&memory,false,{}};trace.clear();
  auto observed=[](uint32_t a){return (a>=0x8C00DFECu && a<0x8C00DFFCu) || (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C27CC00u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C0B0E08u || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}};
  dream::sh4::Ctx ctx{};ctx.pc=0x8C084E28u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<4;++i)ctx.r[4+i]=args[i];
  memory.write32(ctx.r[15],args[4]);
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>2000u)throw std::runtime_error("Native body did not return");
   unsigned count=0;
   for(uint32_t target:{0x8C084E7Cu,0x8C084EF0u,0x8C084F4Au,0x8C084FA4u,0x8C085000u,0x8C08506Cu,0x8C0850D0u,0x8C085160u,0x8C085234u,0x8C0852A2u,0x8C0853D6u,0x8C08544Cu})if(ctx.pc==target)count=3;
   if(count){std::array<uint32_t,7> bridge_args{};for(unsigned i=0;i<count;++i)bridge_args[i]=i<4?ctx.r[4+i]:memory.read32(ctx.r[15]+(i-4)*4u);
    ctx.r[0]=many(&native,ctx.pc,count,bridge_args.data());ctx.pc=ctx.pr;continue;}
   const auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);
   returned=stop==dream::devinterp::Stop::Returned;
   if(!returned && stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("Unexpected native stop");
  }
  const auto expected_trace=trace;
  const auto expected_scratch=std::vector<uint8_t>(memory.ram()+0xDFECu,memory.ram()+0xDFFCu);
  const auto expected_ram=std::vector<uint8_t>(memory.ram()+0x900000u,memory.ram()+0x904000u);
  const auto expected_counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram()+0x900000u,pristine.data(),pristine.size());std::memcpy(memory.ram()+0x217F2Cu,counters.data(),counters.size());
  // Bridge side effects are logged identically, alongside C HAL accesses.
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  std::memset(memory.ram()+0xDFECu,0xA5,16u);
  Bridges lifted{&memory,false,{}};UniSec4Calls calls{three,&lifted,many};trace.clear();
  auto result=uni_8c084e28(args.data(),scratch,&calls);
  if(result!=ctx.r[0] || std::memcmp(memory.ram()+0xDFECu,expected_scratch.data(),16u) || lifted.calls!=native.calls || trace!=expected_trace ||
    std::memcmp(memory.ram()+0x900000u,expected_ram.data(),expected_ram.size()) ||
    std::memcmp(memory.ram()+0x217F2Cu,expected_counters.data(),expected_counters.size())){
   std::fprintf(stderr,"Dispatcher mismatch selector=%x operand=%x traces=%zu/%zu\n",selector,operand,expected_trace.size(),trace.size());
   for(auto a:expected_trace)std::fprintf(stderr,"N %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   for(auto a:trace)std::fprintf(stderr,"C %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   return 1;
  }
  ++cases;
 }
 std::printf("PASS: %u dispatcher cases; return/private vector, bridge arguments/order, external access order, object and counter bytes; non-type1 callbacks stubbed; type1 callback real\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
