// Compare both creation helpers with real allocators and real final updates.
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
#include <string>
#include <vector>
struct Access { bool write; unsigned width; uint32_t address,value;
 bool operator==(const Access&) const = default; };
struct Call {uint32_t target;std::vector<uint32_t> args;bool operator==(const Call&) const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if((a&0xFFFFFFu)>=0x10000u)trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
constexpr uint32_t source=0x8C900000u,actor=0x8C901000u,parent=0x8C902000u,created=0x8C903000u;
struct Bridges {dream::mem::DcMemory* memory;bool failure;std::vector<Call> calls;};
static uint32_t many(void* opaque,uint32_t target,unsigned count,const uint32_t* args){
 auto& b=*static_cast<Bridges*>(opaque); b.calls.push_back({target,{args,args+count}});

 if(target==0x8C06EAE4u){
  // A side effect confirms that A003 reads parent state after the update.
  b.memory->write8(source+0x3E8u,0xD7u);return 0xBADu;
 }
 throw std::runtime_error("Unexpected helper target");
}
static uint32_t three(void* opaque,uint32_t target,unsigned n,uint32_t a,uint32_t b,uint32_t c){
 const uint32_t args[]={a,b,c};return many(opaque,target,n,args);
}
int main(int argc,char** argv) try {
 if(argc!=2 && argc!=3) throw std::runtime_error("usage: verifier <fmem1.dec> [call-contract.ndjson]");
 std::ofstream contract;if(argc==3){contract.open(argv[2]);if(!contract)throw std::runtime_error("Cannot write call contract");}
 unsigned contract_cases=0,contract_calls=0;
 std::ifstream file(argv[1],std::ios::binary);
 std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1;
 unsigned cases=0;
 for(bool a003:{false,true}) for(uint32_t descriptor:{0u,0x300u,0x8000u,0x01E08300u})
 for(uint32_t mode:{0u,1u}) for(uint32_t type:{0u,1u,2u,3u,4u,5u,6u,0xFFFFu})
 for(bool failure:{false,true}) for(uint32_t orientation:{2u,0xFFu})
 for(uint32_t word:{0u,0x7FFFu,0x8000u,0xFFFFu}) {
  memory.on_ram_read={};memory.on_watch_write={};
  std::memset(memory.ram()+0x900000u,0x5A,0x4000u);
  memory.write32(source+0xDCu,descriptor);memory.write8(source+8u,static_cast<uint8_t>(orientation));
  memory.write8(source+0x5F1u,0xFFu);memory.write32(actor+0xDCu,12u);memory.write32(parent+16u,source);memory.write32(created+16u,actor);
  for(uint32_t address=0x8C27CBF8u;address<0x8C27D700u;address+=4u)memory.write32(address,parent);
  // Types 0..5 and source orientation <=255 address at most type 127.
  std::memset(memory.ram()+0x217F2Cu,0,0x140u);
  std::array<uint32_t,7> args={word,mode,type,word,word^0xFFFFu,a003?word:source,source};
  for(unsigned side=0;side<4;++side)for(unsigned slot=0;slot<8;++slot)memory.write32(0x8C27CC54u+side*0x1F8u+slot*4u,0u);
  for(uint32_t address=0x8C18F444u;address<0x8C18FC44u;address+=4u)memory.write32(address,0u);
  memory.write32(0x8C193044u,created);memory.write32(0x8C193048u,created+0x100u);
  memory.write16(0x8C193444u,static_cast<uint16_t>(failure?256u:0u));
  memory.write32(0x8C213C50u,actor);memory.write32(actor,0u);memory.write32(actor+4u,4096u);
  // Controlled but real action lookup bank; all A002 flags select a bank.
  memory.write8(0x8C35B058u+0x5A5Au,0u);
  for(uint32_t table:{0x8C35B204u,0x8C35B20Cu,0x8C35B214u})memory.write32(table,parent+0x800u);
  memory.write16(parent+0x800u,0x100u);memory.write32(parent+0x900u,1u);
  // Real metadata/parameter/script queries with absent optional banks.
  memory.write8(0x8C35B058u+0x5Au,0u);
  for(uint32_t table:{0x8C35B230u,0x8C35B21Cu,0x8C35B238u,0x8C35B23Cu})memory.write32(table,0u);
  const auto pristine=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  const auto counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  Bridges native{&memory,failure,{}};trace.clear();
  auto observed=[](uint32_t a){return a==0x8C27CB5Du || (a>=0x8C27CBE8u && a<0x8C27D200u) || (a>=0x8C35B000u && a<0x8C370000u) || (a>=0x8C12A850u && a<0x8C12A890u) || (a>=0x8C18F444u && a<0x8C18FC44u) || (a>=0x8C193044u && a<=0x8C193444u) || a==0x8C213C50u || (a>=0x8C111618u && a<0x8C111640u) || (a>=0x8C12C0F4u && a<0x8C12C114u) || a==0x8C0B0E08u || (a>=0x8C27CBF8u && a<0x8C27D700u) || (a&0xFFFFFFu)>=0x900000u || (a>=0x8C217F2Cu && a<0x8C21806Cu) || a==0x8C08D268u || (a>=0x8C12AAE4u && a<0x8C12AD00u);};
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a)){uint32_t mask=n==1?255u:n==2?65535u:~0u;trace.push_back({true,n*8u,a,v&mask});}};
  dream::sh4::Ctx ctx{};ctx.pc=a003?0x8C096AB0u:0x8C0967F0u;ctx.pr=0x8C00F000u;ctx.r[15]=0x8C00E000u;ctx.next_event=~0ull;
  for(unsigned i=0;i<4;++i)ctx.r[4+i]=args[i];
  for(unsigned i=4;i<(a003?7u:6u);++i)memory.write32(ctx.r[15]+(i-4u)*4u,args[i]);
  const bool capture_contract=contract.is_open() && word==0u && orientation==2u;
  std::vector<std::string> call_records;
  const auto emit_context=[&](const dream::sh4::Ctx& c){
   std::string text="{\"pc\":"+std::to_string(c.pc)+",\"pr\":"+std::to_string(c.pr)+",\"cycles\":"+std::to_string(c.cycles)+",\"t\":"+std::to_string(c.t)+",\"sr\":"+std::to_string(c.sr)+",\"fpscr\":"+std::to_string(c.fpscr)+",\"fpul\":"+std::to_string(c.fpul)+",\"mach\":"+std::to_string(c.mach)+",\"macl\":"+std::to_string(c.macl)+",\"r\":[";
   for(unsigned i=0;i<16;++i){if(i)text+=",";text+=std::to_string(c.r[i]);}text+="],\"fr_bits\":[";
   for(unsigned i=0;i<16;++i){if(i)text+=",";uint32_t bits;std::memcpy(&bits,&c.fr[i],4u);text+=std::to_string(bits);}text+="]}";return text;
  };
  bool returned=false;
  for(unsigned step=0;!returned;++step){
   if(step>20000u)throw std::runtime_error("Native body did not return");
   // Measure only direct calls issued by the creation helper itself.
   const bool in_body=a003?(ctx.pc>=0x8C096AB0u&&ctx.pc<0x8C096DB8u):(ctx.pc>=0x8C0967F0u&&ctx.pc<0x8C096AA0u);
   const uint16_t instruction=memory.read16(ctx.pc);
   if(capture_contract && in_body && (instruction&0xF0FFu)==0x400Bu){
    const uint32_t site=ctx.pc,target=ctx.r[(instruction>>8u)&15u];
    auto call_options=options;call_options.max_instructions=2u;
    if(dream::devinterp::run(ctx,memory,0x8C00F000u,call_options)!=dream::devinterp::Stop::StepLimit || ctx.pc!=target)throw std::runtime_error("Call boundary not reached");
    const auto entry=ctx;const uint32_t return_pc=ctx.pr;
    std::string record="{\"site\":"+std::to_string(site)+",\"target\":"+std::to_string(target)+",\"entry\":"+emit_context(ctx);
    call_options.max_instructions=20000u;
    if(dream::devinterp::run(ctx,memory,return_pc,call_options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Measured callee did not return");
    record+=",\"return\":"+emit_context(ctx)+",\"callee_cycles\":"+std::to_string(ctx.cycles-entry.cycles)+"}";
    call_records.push_back(record);++contract_calls;continue;
   }
   const auto stop=dream::devinterp::run(ctx,memory,0x8C00F000u,options);
   returned=stop==dream::devinterp::Stop::Returned;
   if(!returned && stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("Unexpected native stop");
  }
  const auto expected_trace=trace;
  const auto expected_ram=std::vector<uint8_t>(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  const auto expected_counters=std::vector<uint8_t>(memory.ram()+0x217F2Cu,memory.ram()+0x21806Cu);
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram(),pristine.data(),pristine.size());
  // Bridge side effects are logged identically, alongside C HAL accesses.
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  Bridges lifted{&memory,failure,{}};UniSec4Calls calls{three,&lifted,many,0x8C00D000u,0x8C00D100u};trace.clear();
  auto result=a003?uni_8c096ab0(args.data(),&calls):uni_8c0967f0(args.data(),&calls);
  if(result!=ctx.r[0] || lifted.calls!=native.calls || trace!=expected_trace ||
    std::memcmp(memory.ram()+0x180000u,expected_ram.data()+0x180000u,expected_ram.size()-0x180000u) ||
    std::memcmp(memory.ram()+0x217F2Cu,expected_counters.data(),expected_counters.size())){
   std::fprintf(stderr,"Mismatch a003=%d descriptor=%x mode=%x type=%x failure=%d orientation=%x word=%x traces=%zu/%zu\n",a003,descriptor,mode,type,failure,orientation,word,expected_trace.size(),trace.size());
   for(auto a:expected_trace)std::fprintf(stderr,"N %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   for(auto a:trace)std::fprintf(stderr,"C %u %u %08x %08x\n",a.write,a.width,a.address,a.value);
   return 1;
  }
  if(capture_contract){contract<<"{\"helper\":\""<<(a003?"A003":"A002")<<"\",\"descriptor\":"<<descriptor<<",\"mode\":"<<mode<<",\"type\":"<<type<<",\"pool_full\":"<<(failure?"true":"false")<<",\"total_cycles\":"<<ctx.cycles<<",\"exit\":"<<emit_context(ctx)<<",\"calls\":[";
   for(size_t i=0;i<call_records.size();++i){if(i)contract<<',';contract<<call_records[i];}contract<<"]}\n";++contract_cases;}
  ++cases;
 }
 if(contract)std::printf("CALL_CONTRACT: %u cases, %u real callee boundaries\n",contract_cases,contract_calls);
 std::printf("PASS: %u creation-body cases; return, bridge arguments/order, external access order, object and counter bytes; real allocators and both final updates; no synthetic callees\n",cases);return 0;
} catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}
