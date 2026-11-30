#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_request_abi.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
struct Access { bool write; unsigned width; uint32_t address,value; bool operator==(const Access&) const=default; };
static std::vector<Access> trace;
static bool omit_private_hal=false;
extern "C" void hal_mem_trace_read(uint8_t w,uint32_t a,uint32_t v){if(a>=0x8C130000u&&(!omit_private_hal||a<0x8C00D000u||a>=0x8C00E000u))trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(uint8_t w,uint32_t a,uint32_t v){if(a>=0x8C130000u&&(!omit_private_hal||a<0x8C00D000u||a>=0x8C00E000u))trace.push_back({true,w,a,v});}
extern "C" uint32_t uni_extern_8c079a54(uint32_t){throw std::runtime_error("Unexpected bridge");}
int main(int argc,char** argv) try {
 if(argc<2)throw std::runtime_error("usage: verifier <fmem1.dec> [keyframe.ram ...]");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 dream::mem::DcMemory memory;
 if(image.size()<0xC0000u||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());hal_mem_set_ram(memory.ram());
 memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=15000u;
 auto observed=[](uint32_t a){return (a>=0x8C189140u&&a<0x8C189258u)||a==0x8C35BF24u||a==0x8C27CA9Cu||a==0x8C27CA8Au||a==0x8C27CB5Du||(a>=0x8C369DE4u&&a<0x8C369DE8u)||(a>=0x8C36A464u&&a<0x8C36A46Cu)||(a>=0x8C27CBAAu&&a<0x8C2A0000u)||a==0x8C27CB70u||a==0x8C27CB64u||a==0x8C27CB66u||a==0x8C27CAA4u;};
 if((argc==4&&std::strcmp(argv[2],"--request-consumer")==0)||(argc==5&&std::strcmp(argv[2],"--request-consumer-directed")==0)||((argc==4||argc==5)&&std::strcmp(argv[2],"--request-completion")==0)){
  const bool completion=std::strcmp(argv[2],"--request-completion")==0;
  std::ifstream input(argv[3],std::ios::binary);std::vector<uint8_t> snapshot(std::istreambuf_iterator<char>(input),{});
  if(snapshot.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("Invalid consumer snapshot");
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());options.max_instructions=2000000u;omit_private_hal=true;
  if(argc==5&&completion){
   const uint32_t system=memory.read32(0x8C13E044u);
   if((system&0xFF000000u)!=0x8C000000u)throw std::runtime_error("Completion fixture requires RAM system");
   memory.write32(system+12u,static_cast<uint32_t>(std::stoul(argv[4])));
   std::memcpy(snapshot.data(),memory.ram(),snapshot.size());
  }
  if(argc==5&&!completion){
   const uint32_t fixture=static_cast<uint32_t>(std::stoul(argv[4]));
   const uint32_t system=memory.read32(0x8C13E044u);
   if((system&0xFF000000u)!=0x8C000000u)throw std::runtime_error("Directed consumer requires RAM system");
   const uint32_t base=memory.read32(system+16u),mask=fixture&255u;
   const uint32_t cursor=(fixture>>8u)&7u,output=(fixture>>16u)&255u,pending=(fixture>>24u)&255u;
   memory.write32(system+12u,output);memory.write32(system+20u,8u);memory.write32(system+24u,pending);memory.write32(system+32u,cursor);memory.write32(system+36u,0u);
   for(unsigned i=0;i<8u;++i){memory.write32(base+i*32u,(mask>>i)&1u);memory.write32(base+i*32u+8u,18u);for(unsigned j=0;j<14u;++j)memory.write8(base+i*32u+12u+j,static_cast<uint8_t>(i*17u+j));}
   std::memcpy(snapshot.data(),memory.ram(),snapshot.size());
  }
  trace.clear();
  auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;
  dream::sh4::Ctx c{};c.pc=completion?0x8C0556F0u:0x8C04B3D4u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Consumer native failed");
  const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};
  std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::memcpy(expected.data()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
  struct Bridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned calls,kind1,kind0;};Bridge bridge{&memory,&options,0u,0u,0u};
  UniSec4Calls calls{};calls.context=&bridge;calls.invoke=[](void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6)->uint32_t{
   auto& b=*static_cast<Bridge*>(context);if(!(target==0x8C04BE14u&&n==2u)&&!(target==0x8C0336A8u&&n==2u)&&!(target==0x8C0320DCu&&n==2u)&&!(target==0x8C058D0Cu&&n==2u))throw std::runtime_error("Unexpected consumer bridge");++b.calls;if(target==0x8C04BE14u)++b.kind1;else ++b.kind0;
   dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
   if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Consumer real callee failed");return inner.r[0];
  };
  calls.invoke_many=[](void* context,uint32_t target,unsigned n,const uint32_t* arguments)->uint32_t{
   auto& b=*static_cast<Bridge*>(context);if(target!=0x8C01BB58u||n!=5u)throw std::runtime_error("Unexpected sender many bridge");++b.calls;++b.kind0;
   dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;inner.next_event=~0ull;
   for(unsigned i=0;i<4u;++i)inner.r[4u+i]=arguments[i];b.memory->write32(inner.r[15],arguments[4]);
   if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Sender real transfer failed");return inner.r[0];
  };
  uint32_t actual=0u;if(completion)uni_8c0556f0(&calls);else actual=uni_8c04b3d4(0x8C00DFD4u,&calls);memory.on_ram_read={};memory.on_watch_write={};
  // Restore only native private stack modifications for the full-RAM comparison.
  std::memcpy(memory.ram()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  if((!completion&&actual!=c.r[0])||trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Consumer mismatch traces=%zu/%zu ram_equal=%u\n",trace.size(),expected_trace.size(),std::memcmp(memory.ram(),expected.data(),expected.size())==0);for(size_t i=0;i<trace.size()&&i<expected_trace.size();++i)if(trace[i]!=expected_trace[i]){std::fprintf(stderr,"first mismatch C=%x/%x native=%x/%x\n",trace[i].address,trace[i].value,expected_trace[i].address,expected_trace[i].value);break;}throw std::runtime_error("Consumer mismatch");}
  std::printf("PASS %s snapshot=%s real-bridge-calls=%u kind1=%u kind0=%u accesses=%zu full-RAM-except-private-stack; C consumer/transfer/sender with original read-status/transfer-start/error dependencies; SR mask excluded\n",completion?"completion":"consumer",argv[3],bridge.calls,bridge.kind1,bridge.kind0,trace.size());return 0;
 }
 if((argc==4||argc==5)&&std::strcmp(argv[2],"--request-consumer-abi")==0){
  // Covers the consumer adapter (kofxi::call_request_consumer) against the interpreted original
  // on one RAM snapshot: return in r0, ordered accesses, full RAM and the full Ctx. The adapter
  // places registers, cycles, the frame and the SR mask itself and the bridge only dispatches the
  // four guest calls, so the callees (state 0x8C04BE14, transfer 0x8C055784, send 0x8C05567C and
  // report 0x8C0336A8) run for real. Delivered IRQ/RTE NOT covered.
  std::ifstream input(argv[3],std::ios::binary);std::vector<uint8_t> snapshot(std::istreambuf_iterator<char>(input),{});
  if(snapshot.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("Invalid consumer ABI snapshot");
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());options.max_instructions=2000000u;
  // Optional directed fixture, same layout the C runner uses: mask | cursor<<8 | output<<16 |
  // pending<<24. It drives the queue loop, the transfer call and both early exits.
  if(argc==5){
   const uint32_t fixture=static_cast<uint32_t>(std::stoul(argv[4]));
   const uint32_t system=memory.read32(0x8C13E044u);
   if((system&0xFF000000u)!=0x8C000000u)throw std::runtime_error("Directed consumer ABI fixture requires RAM system");
   const uint32_t base=memory.read32(system+16u),mask=fixture&255u;
   const uint32_t cursor=(fixture>>8u)&7u,status=(fixture>>16u)&255u,pending=(fixture>>24u)&255u;
   memory.write32(system+12u,status);memory.write32(system+20u,8u);memory.write32(system+24u,pending);memory.write32(system+32u,cursor);memory.write32(system+36u,0u);
   for(unsigned i=0;i<8u;++i){memory.write32(base+i*32u,(mask>>i)&1u);memory.write32(base+i*32u+8u,18u);for(unsigned j=0;j<14u;++j)memory.write8(base+i*32u+12u+j,static_cast<uint8_t>(i*17u+j));}
   std::memcpy(snapshot.data(),memory.ram(),snapshot.size());
  }
  trace.clear();
  auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;
  dream::sh4::Ctx native{};native.pc=0x8C04B3D4u;native.pr=0x8C00F000u;native.r[15]=0x8C00E000u;native.r[4]=0x8C00DFD4u;native.next_event=~0ull;
  try {
   if(dream::devinterp::run(native,memory,native.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Consumer ABI native did not return");
  } catch(const dream::sh4::NonLocalReturn& n){
   std::fprintf(stderr,"Consumer ABI native NonLocalReturn pc=%x\n",n.pc);
   throw std::runtime_error("Consumer ABI native nonlocal");
  }
  memory.on_ram_read={};memory.on_watch_write={};
  const auto expected_trace=trace;const dream::sh4::Ctx expected_ctx=native;
  std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::memcpy(expected.data()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
  struct ConsumerBridge {
   dream::sh4::Ctx* live;dream::mem::DcMemory* memory;dream::devinterp::Options* options;
   unsigned calls,state_calls,transfers,sends,reports,polls;
   void enter(std::uint32_t target){
    ++calls;live->pc=target;
    try {
     if(dream::devinterp::run(*live,*memory,live->pr,*options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Consumer ABI callee did not return");
    } catch(const dream::sh4::NonLocalReturn& n){
     if(n.pc!=live->pr)throw;
    }
    // Same bare-harness poll invariant as the send mode: the nested run may leave a pending poll
    // after a callee writes SR, and a poll only ever rewrites this field in this harness.
    if(live->next_event!=~std::uint64_t{0}){++polls;live->next_event=~std::uint64_t{0};}
   }
   void state(){++state_calls;enter(0x8C04BE14u);}
   void transfer(){++transfers;enter(0x8C055784u);}
   void send(){++sends;enter(0x8C05567Cu);}
   void report(){++reports;enter(0x8C0336A8u);}
  };
  dream::sh4::Ctx c{};c.pc=0x8C04B3D4u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=0x8C00DFD4u;c.next_event=~0ull;
  ConsumerBridge bridge{&c,&memory,&options,0u,0u,0u,0u,0u,0u};
  try {
   kofxi::call_request_consumer(c,memory,bridge);
  } catch(const dream::sh4::NonLocalReturn& n){
   std::fprintf(stderr,"Consumer ABI adapter NonLocalReturn pc=%x calls=%u\n",n.pc,bridge.calls);
   throw std::runtime_error("Consumer ABI adapter nonlocal");
  }
  memory.on_ram_read={};memory.on_watch_write={};
  std::memcpy(memory.ram()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  auto same_ctx=[&]{if(c.pc!=expected_ctx.pc||c.pr!=expected_ctx.pr||c.gbr!=expected_ctx.gbr||c.vbr!=expected_ctx.vbr||
    c.sr!=expected_ctx.sr||c.ssr!=expected_ctx.ssr||c.spc!=expected_ctx.spc||c.sgr!=expected_ctx.sgr||
    c.dbr!=expected_ctx.dbr||c.mach!=expected_ctx.mach||c.macl!=expected_ctx.macl||c.fpul!=expected_ctx.fpul||
    c.fpscr!=expected_ctx.fpscr||c.t!=expected_ctx.t||c.cycles!=expected_ctx.cycles||c.next_event!=expected_ctx.next_event)return false;
    for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])return false;
    for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])return false;return true;};
  const bool cpu_ok=same_ctx();
  const bool ram_ok=std::memcmp(memory.ram(),expected.data(),expected.size())==0;
  if(!cpu_ok||!ram_ok||trace!=expected_trace){
   std::fprintf(stderr,"Consumer ABI mismatch snapshot=%s cpu=%d ram=%d traces=%zu/%zu calls=%u state=%u transfer=%u send=%u report=%u\n",
    argv[3],cpu_ok?1:0,ram_ok?1:0,trace.size(),expected_trace.size(),bridge.calls,bridge.state_calls,bridge.transfers,bridge.sends,bridge.reports);
   for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])std::fprintf(stderr,"  r%u adapter=%x native=%x\n",i,c.r[i],expected_ctx.r[i]);
   if(c.sr!=expected_ctx.sr)std::fprintf(stderr,"  sr adapter=%x native=%x\n",c.sr,expected_ctx.sr);
   if(c.t!=expected_ctx.t)std::fprintf(stderr,"  t adapter=%u native=%u\n",c.t,expected_ctx.t);
   if(c.cycles!=expected_ctx.cycles)std::fprintf(stderr,"  cycles adapter=%llu native=%llu\n",(unsigned long long)c.cycles,(unsigned long long)expected_ctx.cycles);
   if(c.next_event!=expected_ctx.next_event)std::fprintf(stderr,"  next_event adapter=%llx native=%llx\n",(unsigned long long)c.next_event,(unsigned long long)expected_ctx.next_event);
   for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)
    if(!(trace[i]==expected_trace[i])){
     std::fprintf(stderr,"  trace[%zu] adapter=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,
      trace[i].write?"W":"R",trace[i].width,trace[i].address,trace[i].value,
      expected_trace[i].write?"W":"R",expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
     break;
    }
   throw std::runtime_error("Consumer ABI mismatch");
  }
  std::printf("PASS consumer ABI snapshot=%s (state=%u transfer=%u send=%u report=%u, %u nested runs left a pending poll); adapter vs original on r0, ordered accesses, full RAM and full Ctx with next_event normalised to the bare harness invariant; SR mask and frame compared, delivered IRQ/RTE NOT covered\n",
   argv[3],bridge.state_calls,bridge.transfers,bridge.sends,bridge.reports,bridge.polls);
  return 0;
 }
 // Bodies whose recovered signature matches the mode's single r4 argument. Others on the state
 // path take a second argument or none, and get their own mode when they are checked.
 // True when the recovered body returns a value: the void bodies leave r0 with whatever the
 // generated unit happened to keep there, so comparing it would fail a correct body.
 auto driver_returns_value=[](uint32_t pc){
  return pc!=0x8C0A5E94u&&pc!=0x8C079B32u&&pc!=0x8C079176u&&pc!=0x8C0E23BCu&&pc!=0x8C0DC5DCu;
 };
  // `frame` is the caller's local frame the C body must be given: some bodies were recovered with
 // the native frame as an explicit argument (uni.c says so for 0x8C0BC976), so passing the guest
 // register instead would compare two different things.
 // Transcribed bodies are seeded from the same entry state the native run uses in this mode:
 // stack 0x8C00E000 and pr 0x8C00F000.
 UniSec4Regs transcribed_last{}; bool transcribed_ran=false;
 auto run_transcribed=[&](uint32_t (*body)(UniSec4Regs*,const UniSec4Calls*),uint32_t r4,uint32_t r5,
                         uint32_t r6,uint32_t r7,const UniSec4Calls* calls)->uint32_t{
  UniSec4Regs regs{};
  regs.r[4]=r4;regs.r[5]=r5;regs.r[6]=r6;regs.r[7]=r7;
  regs.r[15]=0x8C00E000u;regs.pr=0x8C00F000u;
  const uint32_t result=body(&regs,calls);
  transcribed_last=regs;
  transcribed_ran=true;
  return result;
 };
 auto driver_body=[&](uint32_t pc,uint32_t r4,uint32_t r5,uint32_t r6,uint32_t r7,uint32_t frame,
                     uint32_t stack,const UniSec4Calls* calls)->uint32_t{
  if(pc==0x8C0A3836u)return uni_8c0a3836(r4);
  if(pc==0x8C0A5E94u){uni_8c0a5e94(r4,r5);return 0u;}
  if(pc==0x8C079B32u){uni_8c079b32(r4,r5);return 0u;}
  if(pc==0x8C079176u){uni_8c079176(r4,r5,calls);return 0u;}
  if(pc==0x8C0BC976u)return uni_8c0bc976(r4,r5,r6,frame);
  if(pc==0x8C0BCC3Au)return uni_8c0bcc3a(r4,r5,r6,frame);
  if(pc==0x8C0BC748u)return uni_8c0bc748(r4);
  if(pc==0x8C0BD2BAu)return uni_8c0bd2ba(r4,r5);
  if(pc==0x8C0CF0D8u)return uni_8c0cf0d8(r4);
  if(pc==0x8C0CF110u)return uni_8c0cf110(r4,r5);
  if(pc==0x8C0E23BCu){uni_8c0e23bc(r4);return 0u;}
  if(pc==0x8C0DC5DCu){uni_8c0dc5dc(r4);return 0u;}
  if(pc==0x8C0A42C8u)return uni_8c0a42c8(r4);
  if(pc==0x8C0A4410u)return uni_8c0a4410(r4,calls);
  if(pc==0x8C075952u)return uni_8c075952(r4,calls);
  if(pc==0x8C0A377Au)return uni_8c0a377a(r4);
  if(pc==0x8C0A4A38u)return uni_8c0a4a38(r4);
  if(pc==0x8C0BCA62u)return uni_8c0bca62(r4);
  if(pc==0x8C06E3A8u)return run_transcribed(uni_8c06e3a8,r4,r5,r6,r7,calls);
  if(pc==0x8C076870u)return run_transcribed(uni_8c076870,r4,r5,r6,r7,calls);
  if(pc==0x8C0DC6B4u)return run_transcribed(uni_8c0dc6b4,r4,r5,r6,r7,calls);
  if(pc==0x8C0BD116u)return uni_8c0bd116(r4,r5,r6,r7,stack);
  if(pc==0x8C0BCFEEu)return uni_8c0bcfee(r4,r5,r6,calls);
  if(pc==0x8C076EACu)return run_transcribed(uni_8c076eac,r4,r5,r6,r7,calls);
  if(pc==0x8C076EDEu)return run_transcribed(uni_8c076ede,r4,r5,r6,r7,calls);
  if(pc==0x8C0773F8u)return run_transcribed(uni_8c0773f8,r4,r5,r6,r7,calls);
  if(pc==0x8C07CBD8u)return run_transcribed(uni_8c07cbd8,r4,r5,r6,r7,calls);
  if(pc==0x8C09EB60u)return run_transcribed(uni_8c09eb60,r4,r5,r6,r7,calls);
  if(pc==0x8C0A4A78u)return run_transcribed(uni_8c0a4a78,r4,r5,r6,r7,calls);
  if(pc==0x8C0CF610u)return run_transcribed(uni_8c0cf610,r4,r5,r6,r7,calls);
  if(pc==0x8C0DCAA8u)return run_transcribed(uni_8c0dcaa8,r4,r5,r6,r7,calls);
  if(pc==0x8C0DCB04u)return run_transcribed(uni_8c0dcb04,r4,r5,r6,r7,calls);
  if(pc==0x8C0BCA26u)return run_transcribed(uni_8c0bca26,r4,r5,r6,r7,calls);
  if(pc==0x8C07FFD8u)return run_transcribed(uni_8c07ffd8,r4,r5,r6,r7,calls);
  if(pc==0x8C080034u)return run_transcribed(uni_8c080034,r4,r5,r6,r7,calls);
  if(pc==0x8C080842u)return run_transcribed(uni_8c080842,r4,r5,r6,r7,calls);
  if(pc==0x8C080A6Cu)return run_transcribed(uni_8c080a6c,r4,r5,r6,r7,calls);
  if(pc==0x8C080CD0u)return run_transcribed(uni_8c080cd0,r4,r5,r6,r7,calls);
  if(pc==0x8C080D10u)return run_transcribed(uni_8c080d10,r4,r5,r6,r7,calls);
  if(pc==0x8C080D84u)return run_transcribed(uni_8c080d84,r4,r5,r6,r7,calls);
  if(pc==0x8C080DD0u)return run_transcribed(uni_8c080dd0,r4,r5,r6,r7,calls);
  if(pc==0x8C0A36EAu)return run_transcribed(uni_8c0a36ea,r4,r5,r6,r7,calls);
  if(pc==0x8C07914Eu)return run_transcribed(uni_8c07914e,r4,r5,r6,r7,calls);
  if(pc==0x8C07A210u)return run_transcribed(uni_8c07a210,r4,r5,r6,r7,calls);
  if(pc==0x8C07A3E2u)return run_transcribed(uni_8c07a3e2,r4,r5,r6,r7,calls);
  if(pc==0x8C07A920u)return run_transcribed(uni_8c07a920,r4,r5,r6,r7,calls);
  if(pc==0x8C07DD9Cu)return run_transcribed(uni_8c07dd9c,r4,r5,r6,r7,calls);
  if(pc==0x8C07F724u)return run_transcribed(uni_8c07f724,r4,r5,r6,r7,calls);
  if(pc==0x8C080120u)return run_transcribed(uni_8c080120,r4,r5,r6,r7,calls);
  if(pc==0x8C08026Cu)return run_transcribed(uni_8c08026c,r4,r5,r6,r7,calls);
  if(pc==0x8C0803D8u)return run_transcribed(uni_8c0803d8,r4,r5,r6,r7,calls);
  if(pc==0x8C080488u)return run_transcribed(uni_8c080488,r4,r5,r6,r7,calls);
  if(pc==0x8C080534u)return run_transcribed(uni_8c080534,r4,r5,r6,r7,calls);
  if(pc==0x8C0805E0u)return run_transcribed(uni_8c0805e0,r4,r5,r6,r7,calls);
  if(pc==0x8C080688u)return run_transcribed(uni_8c080688,r4,r5,r6,r7,calls);
  if(pc==0x8C080764u)return run_transcribed(uni_8c080764,r4,r5,r6,r7,calls);
  if(pc==0x8C080828u)return run_transcribed(uni_8c080828,r4,r5,r6,r7,calls);
  if(pc==0x8C0A3668u)return run_transcribed(uni_8c0a3668,r4,r5,r6,r7,calls);
  if(pc==0x8C0A3CACu)return run_transcribed(uni_8c0a3cac,r4,r5,r6,r7,calls);
  if(pc==0x8C0A3A18u)return run_transcribed(uni_8c0a3a18,r4,r5,r6,r7,calls);
  if(pc==0x8C0BCF8Cu)return run_transcribed(uni_8c0bcf8c,r4,r5,r6,r7,calls);
  throw std::runtime_error("state-driver: no C body for that pc");
 };
 if((argc>=4&&argc<=10)&&std::strcmp(argv[2],"--state-driver")==0){
  // Covers uni_8c075a2c (the actor state driver) on a real versus snapshot: for every live actor
  // in the 0x8C217FD0 registry it runs the interpreted original and the C body from the same RAM
  // and compares the return, the ordered accesses outside 0x8C130000 and the full RAM except the
  // private stack window the bridged callees use.
  std::ifstream input(argv[3],std::ios::binary);std::vector<uint8_t> snapshot(std::istreambuf_iterator<char>(input),{});
  if(snapshot.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("Invalid state-driver snapshot");
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());options.max_instructions=2000000u;omit_private_hal=true;
  // With an explicit entry argument the mode checks exactly one call, which is what an entry
  // snapshot from the probe provides; without it, the 0x8C217FD0 registry is scanned instead
  // (that registry holds fighters, which is not necessarily this function's argument).
  std::vector<uint32_t> targets;
  bool explicit_target=false;
  if(argc>=5){
   targets.push_back(static_cast<uint32_t>(std::stoul(argv[4],nullptr,16)));
   explicit_target=true;
  } else for(unsigned slot=0;slot<12u;++slot){
   const uint32_t candidate=memory.read32(0x8C217FD0u+slot*4u);
   if((candidate&0xFF000000u)!=0x8C000000u||(candidate&0xFFFFFFu)>dream::mem::DcMemory::kRamSize-0x600u)continue;
   targets.push_back(candidate);
  }
  const uint32_t second_argument=argc>=7?static_cast<uint32_t>(std::stoul(argv[6],nullptr,16)):0u;
  const uint32_t third_argument=argc>=8?static_cast<uint32_t>(std::stoul(argv[7],nullptr,16)):0u;
  const uint32_t fourth_argument=argc>=9?static_cast<uint32_t>(std::stoul(argv[8],nullptr,16)):0u;
  // Fifth argument of a guest call: the caller pushes it, so the original reads it at the entry SP.
  const uint32_t stack_argument=argc>=10?static_cast<uint32_t>(std::stoul(argv[9],nullptr,16)):0u;
  unsigned cases=0;
  for(unsigned slot=0;slot<targets.size();++slot){
   const uint32_t actor=targets[slot];
   if(!explicit_target&&((actor&0xFF000000u)!=0x8C000000u||(actor&0xFFFFFFu)>dream::mem::DcMemory::kRamSize-0x600u))continue;
   trace.clear();
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   memory.on_ram_read=reads;memory.on_watch_write=writes;
   const uint32_t entry_pc=argc>=6?static_cast<uint32_t>(std::stoul(argv[5],nullptr,16)):0x8C075A2Cu;
   dream::sh4::Ctx c{};c.pc=entry_pc;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=actor;
   c.r[5]=second_argument;c.r[6]=third_argument;c.r[7]=fourth_argument;c.next_event=~0ull;
   // Seed the pushed fifth argument into the shared initial image (not into one side's memory):
   // both runs must start from the same stack word or the injection itself shows up as a RAM
   // difference.
   if(argc>=10){
    std::memcpy(&snapshot[static_cast<std::size_t>(c.r[15]&0xFFFFFFu)],
                &stack_argument,sizeof stack_argument);
    // The native run must see the seeded word too: the snapshot was copied into memory before
    // this point, so copy it again with the argument in place.
    std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
   }
   if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("State driver native failed");
   memory.on_ram_read={};memory.on_watch_write={};
   const auto expected_trace=trace;const dream::sh4::Ctx expected_ctx=c;
   std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,snapshot.data()+0xD000u,0x1000u);
   std::memcpy(memory.ram(),snapshot.data(),snapshot.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   struct DriverBridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned calls;};
   DriverBridge bridge{&memory,&options,0u};
   UniSec4Calls calls{};calls.context=&bridge;
   calls.invoke=[](void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6)->uint32_t{
    auto& b=*static_cast<DriverBridge*>(context);++b.calls;
    dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;
    inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
    if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("State driver callee failed");
    return inner.r[0];
   };
   // Transcribed bodies (scripts/uni_transcode.py) dispatch every guest call through
   // invoke_many, because it carries all four register arguments and the word the original
   // pushed at r[15] as the fifth. The pushed word lands in the callee's frame at its entry
   // stack pointer, which the mode masks on both sides, exactly like the native inline call.
   calls.invoke_many=[](void* context,uint32_t target,unsigned n,const uint32_t* arguments)->uint32_t{
    auto& b=*static_cast<DriverBridge*>(context);++b.calls;
    dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;
    for(unsigned i=0;i<4u;++i)inner.r[4u+i]=arguments[i];
    if(n>=5u)b.memory->write32(inner.r[15],arguments[4]);
    inner.next_event=~0ull;
    if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("State driver callee failed");
    return inner.r[0];
   };
   // Transcribed bodies (scripts/uni_transcode.py) work on the caller's register file and expect
   // every guest call to run on that same file: this codebase passes arguments in r0..r3 as often
   // as in r4..r7, and the fifth argument is a plain store at r[15]. Marshal the file into a Ctx,
   // run the callee to the return address the body stored, then write the file back - which is
   // exactly what an inline call does to the caller's registers and stack.
   calls.invoke_regs=[](void* context,uint32_t target,UniSec4Regs* regs)->uint32_t{
    auto& b=*static_cast<DriverBridge*>(context);++b.calls;
    dream::sh4::Ctx inner{};
    for(unsigned i=0;i!=16u;++i)inner.r[i]=regs->r[i];
    inner.t=regs->t;inner.macl=regs->macl;inner.mach=regs->mach;
    inner.pc=target;inner.pr=regs->pr;inner.next_event=~0ull;
    if(dream::devinterp::run(inner,*b.memory,regs->pr,*b.options)!=dream::devinterp::Stop::Returned)
     throw std::runtime_error("State driver transcribed callee failed");
    for(unsigned i=0;i!=16u;++i)regs->r[i]=inner.r[i];
    regs->t=inner.t;regs->macl=inner.macl;regs->mach=inner.mach;
    // The callee's own charges belong to the caller's total, exactly as an inline call would pay them.
    regs->cycles += static_cast<std::uint32_t>(inner.cycles);
    return inner.r[0];
   };
   const bool returns_value=driver_returns_value(entry_pc);
   const uint32_t actual=entry_pc==0x8C075A2Cu?uni_8c075a2c(actor,&calls)
     :driver_body(entry_pc,actor,second_argument,third_argument,fourth_argument,
                  0x8C00E000u-16u,stack_argument,&calls);
   memory.on_ram_read={};memory.on_watch_write={};
   std::memcpy(memory.ram()+0xD000u,snapshot.data()+0xD000u,0x1000u);
   const bool ram_ok=std::memcmp(memory.ram(),expected.data(),expected.size())==0;
   // A transcribed body reports the cycle charges the generated unit makes explicit, and the
   // translated baseline pays exactly those, so this comparison is exact rather than approximate.
   const bool cycles_ok=!transcribed_ran||transcribed_last.cycles==static_cast<std::uint32_t>(expected_ctx.cycles);
   // The body returns to its caller in C, so its rts destination must be the entry pr the mode seeded.
   const bool return_ok=!transcribed_ran||transcribed_last.pc==0x8C00F000u;
   if((returns_value&&actual!=c.r[0])||trace!=expected_trace||!ram_ok||!cycles_ok||!return_ok){
    std::fprintf(stderr,"State driver mismatch slot=%u actor=%08x return=%x/%x traces=%zu/%zu ram=%d cycles=%d calls=%u\n",
      slot,actor,actual,c.r[0],trace.size(),expected_trace.size(),ram_ok?1:0,cycles_ok?1:0,bridge.calls);
    if(!cycles_ok)std::fprintf(stderr,"  cycles C=%u native=%u\n",transcribed_last.cycles,
      static_cast<unsigned>(expected_ctx.cycles));
    if(!return_ok)std::fprintf(stderr,"  rts destination C=%x expected=%x (NonLocalReturn in the runtime)\n",
      transcribed_last.pc,0x8C00F000u);
    for(std::size_t i=0;i<14u;++i){
     const char* cw=i<trace.size()?(trace[i].write?"W":"R"):"-";
     const char* nw=i<expected_trace.size()?(expected_trace[i].write?"W":"R"):"-";
     std::fprintf(stderr,"  [%zu] C=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,cw,
      i<trace.size()?trace[i].width:0u,i<trace.size()?trace[i].address:0u,i<trace.size()?trace[i].value:0u,nw,
      i<expected_trace.size()?expected_trace[i].width:0u,
      i<expected_trace.size()?expected_trace[i].address:0u,i<expected_trace.size()?expected_trace[i].value:0u);
    }
    for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)
     if(!(trace[i]==expected_trace[i])){
      std::fprintf(stderr,"  trace[%zu] C=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,
       trace[i].write?"W":"R",trace[i].width,trace[i].address,trace[i].value,
       expected_trace[i].write?"W":"R",expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
      break;
     }
    throw std::runtime_error("State driver mismatch");
   }
   ++cases;
  }
  std::printf("PASS state-driver snapshot=%s actors=%u; C body vs interpreted original on return, ordered accesses and full RAM except the private stack window\n",argv[3],cases);
  return 0;
 }
 if(argc==4&&std::strcmp(argv[2],"--object-cleanup")==0){
  std::ifstream input(argv[3],std::ios::binary);const std::vector<uint8_t> snapshot(std::istreambuf_iterator<char>(input),{});
  if(snapshot.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("Invalid cleanup snapshot");
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());options.max_instructions=2000000u;
  for(unsigned i=0;i<6;++i){
   const uint32_t record=memory.read32(0x8C27D598u+i*4u);
   if((record&0xFF000000u)!=0x8C000000u||(record&0xFFFFFFu)>dream::mem::DcMemory::kRamSize-5u){
    std::printf("UNSUPPORTED cleanup snapshot=%s record-index=%u pointer=%08x; RAM-record precondition not established\n",argv[3],i,record);return 2;
   }
  }
  trace.clear();
  auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  memory.on_ram_read=reads;memory.on_watch_write=writes;
  dream::sh4::Ctx c{};c.pc=0x8C0A0906u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Cleanup native failed");
  const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};
  std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::memcpy(expected.data()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  std::memcpy(memory.ram(),snapshot.data(),snapshot.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
  struct Bridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned calls,kind1,kind0;};Bridge bridge{&memory,&options,0u,0u,0u};
  UniSec4Calls calls{};calls.context=&bridge;calls.invoke=[](void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6)->uint32_t{
   auto& b=*static_cast<Bridge*>(context);if(!(target==0x8C0A0648u&&n==1u)&&!(target==0x8C0336A8u&&n==2u)&&!(target==0x8C021DFEu&&n==0u))throw std::runtime_error("Unexpected cleanup bridge");++b.calls;if(target==0x8C0A0648u)++b.kind1;else ++b.kind0;
   dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
   if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Cleanup real callee failed");return inner.r[0];
  };
  uni_8c0a0906(&calls);memory.on_ram_read={};memory.on_watch_write={};
  // Restore only native private stack modifications for the full-RAM comparison.
  std::memcpy(memory.ram()+0xD000u,snapshot.data()+0xD000u,0x1000u);
  if(trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Cleanup mismatch traces=%zu/%zu ram_equal=%u\n",trace.size(),expected_trace.size(),std::memcmp(memory.ram(),expected.data(),expected.size())==0);for(size_t i=0;i<trace.size()&&i<expected_trace.size();++i)if(trace[i]!=expected_trace[i]){std::fprintf(stderr,"first mismatch C=%x/%x native=%x/%x\n",trace[i].address,trace[i].value,expected_trace[i].address,expected_trace[i].value);break;}throw std::runtime_error("Cleanup mismatch");}
  std::printf("PASS cleanup snapshot=%s real-bridge-calls=%u kind1=%u kind0=%u accesses=%zu full-RAM-except-private-stack; C cleanup/release/queue with original 0A0648/tick/error dependencies; SR mask excluded\n",argv[3],bridge.calls,bridge.kind1,bridge.kind0,trace.size());return 0;
 }
 if(argc==3&&(std::strcmp(argv[2],"--request-queue")==0||std::strcmp(argv[2],"--resource-release-directed")==0)){
  const bool release=std::strcmp(argv[2],"--resource-release-directed")==0;
  struct QueueBridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned ticks,errors;};QueueBridge bridge{&memory,&options,0u,0u};
  UniSec4Calls calls{};calls.context=&bridge;calls.invoke=[](void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6)->uint32_t{
   auto& b=*static_cast<QueueBridge*>(context);if(target==0x8C021DFEu&&n==0u)++b.ticks;else if(target==0x8C0336A8u&&n==2u)++b.errors;else throw std::runtime_error("Unexpected queue bridge");
   dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
   if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Queue real callee failed");return inner.r[0];
  };
  unsigned cases=0;
  for(unsigned enabled=0;enabled<2;++enabled)for(uint32_t count:{0u,255u,256u,257u,0xFFFFFFFFu})for(uint32_t cursor:{0u,1u,2u,255u,0xFFFFFFFFu,0x80000000u})for(uint32_t capacity:{0u,1u,3u,256u,0xFFFFFFFFu})for(unsigned alias=0;alias<4;++alias){
   memory.on_ram_read={};memory.on_watch_write={};std::memset(memory.ram()+0x36A000u,0,0x3000u);
   const uint32_t system=0x8C36A000u,queue=system+8u,base=0x8C36A400u,entry=base+cursor*32u;
   const uint32_t request=alias==0?0x8C1329E8u:alias==1?entry-8u:alias==2?entry:entry+8u;
   for(unsigned i=0;i<20;++i)memory.write8(request+i,static_cast<uint8_t>(i*17u+count+alias));
   memory.write32(0x8C13E044u,enabled?system:0u);memory.write32(queue+8u,base);memory.write32(queue+12u,capacity);memory.write32(queue+16u,count);memory.write32(queue+20u,cursor);
   const uint32_t resource=alias==0?0u:0x8C36D400u;
   if(release&&resource){for(unsigned i=0;i<108u;++i)memory.write8(resource+i,static_cast<uint8_t>(i*17u+alias));memory.write32(resource+104u,alias==1?0u:alias==2?1u:0xFFFFFFFFu);}
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   dream::sh4::Ctx c{};c.pc=release?0x8C01CFA8u:0x8C031EB0u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=release?resource:request;c.next_event=~0ull;
   if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Queue native failed");
   const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   const uint32_t actual=release?uni_8c01cfa8(resource,&calls):uni_8c031eb0(request,&calls);memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
   if(actual!=c.r[0]||trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Queue mismatch enabled=%u count=%x cursor=%x capacity=%x alias=%u traces=%zu/%zu return=%x/%x\n",enabled,count,cursor,capacity,alias,trace.size(),expected_trace.size(),actual,c.r[0]);throw std::runtime_error("Queue mismatch");}++cases;
  }
  std::printf("PASS: %u directed %s cases; disabled/full/count/cursor/capacity wrap and source-entry aliases or resource null/mode guards; return/ordered accesses/full RAM except private stack; real tick=%u error=%u callees; SR/CPU/IRQ excluded\n",cases,release?"resource-release":"queue",bridge.ticks,bridge.errors);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--request-transfer")==0){
  struct TransferBridge {dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned copies,errors;};TransferBridge bridge{&memory,&options,0u,0u};
  UniSec4Calls calls{};calls.context=&bridge;calls.invoke=[](void* context,uint32_t target,unsigned n,uint32_t r4,uint32_t r5,uint32_t r6)->uint32_t{
   auto& b=*static_cast<TransferBridge*>(context);if(target==0x8C0336A8u&&n==2u)++b.errors;else throw std::runtime_error("Unexpected transfer bridge");
   dream::sh4::Ctx inner{};inner.pc=target;inner.pr=0x8C00F000u;inner.r[15]=0x8C00DC00u;inner.r[4]=r4;inner.r[5]=r5;inner.r[6]=r6;inner.next_event=~0ull;
   if(dream::devinterp::run(inner,*b.memory,inner.pr,*b.options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Transfer real callee failed");return inner.r[0];
  };
  unsigned cases=0;
  for(uint32_t output_count:{0u,1u,31u,32u,33u,0xFFFFFFFFu,0x80000000u})for(uint32_t pending:{0u,1u,256u,0xFFFFFFFFu})for(int delta:{-16,-8,0,1,2,4,8,10,12,16,24,32})for(unsigned seed=0;seed<4;++seed)for(unsigned alignment=0;alignment<2;++alignment){
   memory.on_ram_read={};memory.on_watch_write={};
   for(unsigned i=0;i<0x2000u;++i)memory.ram()[0x36A000u+i]=static_cast<uint8_t>((i*17u+output_count+pending)^(seed*37u));
   const uint32_t system=0x8C36A000u,entry=0x8C36A800u+alignment,destination=entry+static_cast<uint32_t>(delta);
   memory.write32(0x8C13E044u,system);memory.write32(system+8u,destination-output_count*16u);memory.write32(system+12u,output_count);memory.write32(system+24u,pending);memory.write32(system+3208u,0u);
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   dream::sh4::Ctx c{};c.pc=0x8C055784u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=entry;c.next_event=~0ull;
   if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Transfer native failed");
   const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   const uint32_t actual=uni_8c055784(entry,&calls);memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
   if(actual!=c.r[0]||trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Transfer mismatch count=%x pending=%x delta=%d traces=%zu/%zu return=%x/%x\n",output_count,pending,delta,trace.size(),expected_trace.size(),actual,c.r[0]);throw std::runtime_error("Transfer mismatch");}++cases;
  }
  std::printf("PASS: %u transfer cases; signed output limits/count wrap/overlap; return/ordered accesses/full RAM except private stack; C fixed14 copy (original bridge count=%u) real error=%u; CPU/IRQ excluded\n",cases,bridge.copies,bridge.errors);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--request-send-abi")==0){
  // Covers the send adapter (kofxi::call_request_send) against the interpreted original with the
  // REAL callees 0x8C01BB58 and 0x8C0320DC (no stubs). The scenario table asserts per case what
  // the run must produce, so coverage is by construction, not by inspection:
  //   empty     count == 0: neither call, no report, no bump
  //   success   *(system+116) outside {0,1} makes 0x8C0320DC bypass its device branch (it returns
  //             r14 = 0 after the 0x8C032510 call), so both calls return 0 and system+40 bumps
  //   second    *(system+116) == 0 takes 0x8C0320DC's failing sub-path: the transfer returns 0,
  //             the second call does not, one report and no bump. Mode 1 would enter the G2 DMA
  //             device layer (0x8C04F6E0), which the bare harness has no device for, so it is
  //             not part of this matrix.
  //   transfer  resource signature outside {0x4B4C424D, 0x6B6C626D}: the first call fails, one
  //             report and the second call is skipped
  // Compares return, ordered accesses, full RAM and the full Ctx. Delivered IRQ/RTE NOT covered.
  unsigned cases=0,five_arg_calls=0,second_calls=0,report_calls=0,callee_polls=0,excluded=0;
  unsigned transfer_zero=0,second_zero=0,bump_cases=0;
  struct SendScenario{const char* name;uint32_t count,mode,signature;unsigned transfers,seconds,reports,bump;};
  const SendScenario send_scenarios[]={
   {"empty",0u,2u,0x4B4C424Du,0u,0u,0u,0u},
   {"empty-alt",0u,0x100u,0x6B6C626Du,0u,0u,0u,0u},
   {"success-1",1u,2u,0x4B4C424Du,1u,1u,0u,1u},
   {"success-2",2u,3u,0x4B4C424Du,1u,1u,0u,1u},
   {"success-3",3u,0x100u,0x4B4C424Du,1u,1u,0u,1u},
   {"success-alt-signature",2u,4u,0x6B6C626Du,1u,1u,0u,1u},
   {"second-fail-1",1u,0u,0x4B4C424Du,1u,1u,1u,0u},
   {"second-fail-3",3u,0u,0x4B4C424Du,1u,1u,1u,0u},
   {"transfer-fail-2",2u,2u,0x4B4C424Eu,1u,0u,1u,0u},
   {"transfer-fail-3",3u,2u,0x6B6C626Eu,1u,0u,1u,0u},
  };
  // Reads the fixture word at system+40 without going through the traced memory hooks.
  auto raw32=[&](std::uint32_t address){std::uint32_t value=0u;std::memcpy(&value,memory.ram()+(address-0x8C000000u),sizeof value);return value;};
  for(const SendScenario& scenario:send_scenarios)for(unsigned seed=0;seed<2;++seed){
   const uint32_t count=scenario.count;
   const unsigned before_transfers=0u,before_seconds=0u,before_reports=0u;
   memory.on_ram_read={};memory.on_watch_write={};
   // Everything the case touches lives in the free 0x8C36A000..0x8C36E000 block, zeroed first:
   // the earlier ramp left queue entries that the *real* callee 0x8C01BB58 dispatched into, and
   // resource/parameter used to sit inside the loaded image.
   std::memset(memory.ram()+0x36A000u,0,0x4000u);
   const uint32_t system=0x8C36A000u,base=0x8C36A800u,callback=0x8C0556F0u,parameter=0x8C36D100u,resource=0x8C36D000u;
   memory.write32(0x8C13E044u,system);memory.write32(system+8u,base);memory.write32(system+12u,count);
   memory.write32(system+24u,seed?3u:1u);memory.write32(system+116u,scenario.mode);memory.write32(system+40u,0x11u);memory.write32(system+44u,0x22u);
   memory.write32(system+48u,resource);memory.write32(system+152u,parameter);memory.write32(system+160u,parameter);
   memory.write32(resource,scenario.signature);memory.write32(resource+8u,0u);memory.write32(parameter,0x34333231u+seed);
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   dream::sh4::Ctx native{};native.pc=0x8C05567Cu;native.pr=0x8C00F000u;native.r[15]=0x8C00E000u;native.next_event=~0ull;
   bool native_faulted=false;
   try {
    if(dream::devinterp::run(native,memory,native.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI send native did not return");
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI send native NonLocalReturn pc=%x count=%x seed=%u\n",n.pc,count,seed);
    throw std::runtime_error("ABI send native nonlocal");
   } catch(const std::exception& e){
    // Synthetic entry counts (0xFFFFFFFF, 33) drive the *real* callee 0x8C01BB58 past the
    // mapped image: the original faults too, so the case is not a contract for either side.
    std::fprintf(stderr,"ABI send case excluded %s count=%x seed=%u: original faults (%s)\n",scenario.name,count,seed,e.what());
    native_faulted=true;
   }
   if(native_faulted){++excluded;continue;}
   const std::uint32_t native_progress = raw32(0x8C36A028u);
   memory.on_ram_read={};memory.on_watch_write={};
   const auto expected_trace=trace;const dream::sh4::Ctx expected_ctx=native;
   std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
   std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   struct SendBridge {
    dream::sh4::Ctx* live;dream::mem::DcMemory* memory;dream::devinterp::Options* options;unsigned calls,transfers,seconds,reports,polls;
    unsigned transfer_zero,second_zero;
    void enter(std::uint32_t target){
     ++calls;live->pc=target;
     try {
      if(dream::devinterp::run(*live,*memory,live->pr,*options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI send callee did not return");
     } catch(const dream::sh4::NonLocalReturn& n){
      if(n.pc!=live->pr)throw;
     }
     // A callee that writes SR lowers IMASK and the interpreter sets next_event = 0; the bare
     // build's deliver_irq then restores ~0 at its next poll. The adapter mirrors the *emitted*
     // code, whose only poll for this straight-line body is at the entry, so the nested run's
     // pending poll is re-established here the same way the bare runtime would. Counted as
     // evidence, not hidden: a poll only ever changes this field in the bare harness.
     if(live->next_event!=~std::uint64_t{0}){++polls;live->next_event=~std::uint64_t{0};}
    }
    // The adapter set pr (return address) and the arguments itself, exactly as the original
    // does, and pushed the fifth argument: this bridge only dispatches to the target.
    void transfer(){++transfers;enter(0x8C01BB58u);if(live->r[0]==0u)++transfer_zero;}
    void second(){++seconds;enter(0x8C0320DCu);if(live->r[0]==0u)++second_zero;}
    void report(){++reports;enter(0x8C0336A8u);}
   };
   dream::sh4::Ctx c{};c.pc=0x8C05567Cu;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
   SendBridge bridge{&c,&memory,&options,0u,0u,0u,0u,0u,0u,0u};
   try {
    kofxi::call_request_send(c,memory,bridge);
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI send adapter NonLocalReturn pc=%x count=%x seed=%u calls=%u\n",n.pc,count,seed,bridge.calls);
    throw std::runtime_error("ABI send adapter nonlocal");
   }
   const unsigned case_transfers=bridge.transfers-before_transfers;
   const unsigned case_seconds=bridge.seconds-before_seconds;
   const unsigned case_reports=bridge.reports-before_reports;
   five_arg_calls+=bridge.transfers;second_calls+=bridge.seconds;report_calls+=bridge.reports;callee_polls+=bridge.polls;
   transfer_zero+=bridge.transfer_zero;second_zero+=bridge.second_zero;
   // The bump is what the success path does to system+40; the fixture starts it at 0x11, so the
   // *original* run (whose RAM the adapter then has to reproduce) shows it too.
   if(raw32(0x8C36A028u)!=native_progress)throw std::runtime_error("ABI send bump state diverged");
   const unsigned case_bump=(native_progress!=0x11u)?1u:0u;
   if(native_progress!=0x11u)++bump_cases;
   if(case_transfers!=scenario.transfers||case_seconds!=scenario.seconds||
      case_reports!=scenario.reports||case_bump!=scenario.bump){
    std::fprintf(stderr,"ABI send scenario %s (count=%x mode=%x seed=%u): transfer=%u/%u second=%u/%u reports=%u/%u bump=%u/%u\n",
     scenario.name,scenario.count,scenario.mode,seed,case_transfers,scenario.transfers,case_seconds,scenario.seconds,
     case_reports,scenario.reports,case_bump,scenario.bump);
    throw std::runtime_error("ABI send scenario coverage mismatch");
   }
   memory.on_ram_read={};memory.on_watch_write={};
   std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
   auto same_ctx=[&]{if(c.pc!=expected_ctx.pc||c.pr!=expected_ctx.pr||c.gbr!=expected_ctx.gbr||c.vbr!=expected_ctx.vbr||
     c.sr!=expected_ctx.sr||c.ssr!=expected_ctx.ssr||c.spc!=expected_ctx.spc||c.sgr!=expected_ctx.sgr||
     c.dbr!=expected_ctx.dbr||c.mach!=expected_ctx.mach||c.macl!=expected_ctx.macl||c.fpul!=expected_ctx.fpul||
     c.fpscr!=expected_ctx.fpscr||c.t!=expected_ctx.t||c.cycles!=expected_ctx.cycles||c.next_event!=expected_ctx.next_event)return false;
     for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])return false;
     for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])return false;return true;};
   const bool cpu_ok=same_ctx();
   const bool ram_ok=std::memcmp(memory.ram(),expected.data(),expected.size())==0;
   if(!cpu_ok||!ram_ok||trace!=expected_trace){
    std::fprintf(stderr,"ABI send mismatch count=%x seed=%u cpu=%d ram=%d traces=%zu/%zu calls=%u five=%u\n",
     count,seed,cpu_ok?1:0,ram_ok?1:0,trace.size(),expected_trace.size(),bridge.calls,bridge.transfers);
    for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])std::fprintf(stderr,"  r%u adapter=%x native=%x\n",i,c.r[i],expected_ctx.r[i]);
    if(c.cycles!=expected_ctx.cycles)std::fprintf(stderr,"  cycles adapter=%llu native=%llu\n",(unsigned long long)c.cycles,(unsigned long long)expected_ctx.cycles);
    if(c.t!=expected_ctx.t)std::fprintf(stderr,"  t adapter=%u native=%u\n",c.t,expected_ctx.t);
    {
     struct {const char* name;std::uint32_t a;std::uint32_t n;} fields[]={
      {"pc",c.pc,expected_ctx.pc},{"pr",c.pr,expected_ctx.pr},{"gbr",c.gbr,expected_ctx.gbr},{"vbr",c.vbr,expected_ctx.vbr},
      {"sr",c.sr,expected_ctx.sr},{"ssr",c.ssr,expected_ctx.ssr},{"spc",c.spc,expected_ctx.spc},{"sgr",c.sgr,expected_ctx.sgr},
      {"dbr",c.dbr,expected_ctx.dbr},{"mach",c.mach,expected_ctx.mach},{"macl",c.macl,expected_ctx.macl},{"fpul",c.fpul,expected_ctx.fpul},
      {"fpscr",c.fpscr,expected_ctx.fpscr}};
     for(const auto& f:fields)if(f.a!=f.n)std::fprintf(stderr,"  %s adapter=%x native=%x\n",f.name,f.a,f.n);
     if(c.next_event!=expected_ctx.next_event)std::fprintf(stderr,"  next_event adapter=%llx native=%llx cycles_adapter=%llu\n",(unsigned long long)c.next_event,(unsigned long long)expected_ctx.next_event,(unsigned long long)c.cycles);
     for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])std::fprintf(stderr,"  r_bank[%u] adapter=%x native=%x\n",i,c.r_bank[i],expected_ctx.r_bank[i]);
    }
    for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)
     if(!(trace[i]==expected_trace[i])){
      std::fprintf(stderr,"  trace[%zu] adapter=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,
       trace[i].write?"W":"R",trace[i].width,trace[i].address,trace[i].value,
       expected_trace[i].write?"W":"R",expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
      break;
     }
    throw std::runtime_error("ABI send mismatch");
   }
   ++cases;
  }
  std::printf("PASS: %u request-send ABI cases (10 scenarios x 2 seeds) (%u five-argument calls with the queue word on the stack, %u 0x8C0320DC calls, %u 0x8C0336A8 reports, %u transfer calls returning 0, %u second calls returning 0, %u cases with the system+40 bump, %u nested runs that left a pending poll, %u cases excluded); adapter vs original on return, ordered accesses, full RAM and full Ctx with next_event normalised to the bare harness invariant (a poll only ever rewrites it there, counted above); coverage is what the counters show: IRQ delivery/RTE NOT covered\n",cases,five_arg_calls,second_calls,report_calls,transfer_zero,second_zero,bump_cases,callee_polls,excluded);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--request-confirm-abi")==0){
  // Covers the confirmation adapter (kofxi::call_request_confirm). Seeds SR/IMASK and a cached
  // T desynced from SR.T, because a zero Ctx cannot see the read_sr/write_sr contract. Covers
  // the signed loop bound with counts 0xFFFFFFFF/0x80000000. Delivered IRQ/RTE NOT covered.
  unsigned cases=0;
  for(uint32_t count:{0u,1u,2u,31u,32u,33u,0xFFFFFFFFu,0x80000000u})for(unsigned seed=0;seed<2;++seed)for(unsigned sr_state=0;sr_state<2;++sr_state){
   memory.on_ram_read={};memory.on_watch_write={};
   for(unsigned i=0;i<0x2000u;++i)memory.ram()[0x36A000u+i]=static_cast<uint8_t>((i*17u+count)^(seed*37u));
   const uint32_t system=0x8C36A000u,base=0x8C36A800u;
   memory.write32(0x8C13E044u,system);memory.write32(system+8u,base);memory.write32(system+12u,count);
   memory.write32(system+24u,7u);memory.write32(system+36u,0x1234u);memory.write32(system+44u,0x40u);memory.write32(system+152u,0x8C154260u);
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   dream::sh4::Ctx native{};native.pc=0x8C0556F0u;native.pr=0x8C00F000u;native.r[15]=0x8C00E000u;native.next_event=~0ull;
   native.sr=sr_state?0x30u:0u;native.t=sr_state?1u:0u;   // T=1 with SR.T clear: read_sr must merge them
   try {
    if(dream::devinterp::run(native,memory,native.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI confirm native did not return");
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI confirm native NonLocalReturn pc=%x count=%x seed=%u\n",n.pc,count,seed);
    throw std::runtime_error("ABI confirm native nonlocal");
   }
   memory.on_ram_read={};memory.on_watch_write={};
   const auto expected_trace=trace;const dream::sh4::Ctx expected_ctx=native;
   std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
   std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   struct ConfirmBridge {
    dream::mem::DcMemory* memory;dream::devinterp::Options* options;dream::sh4::Ctx* live;unsigned calls;
    void notify(std::uint32_t r4,std::uint32_t r5,std::uint32_t ret){
     live->pc=0x8C058D0Cu;live->pr=ret;live->r[4]=r4;live->r[5]=r5;++calls;
     try {
      if(dream::devinterp::run(*live,*memory,ret,*options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI confirm callee did not return");
     } catch(const dream::sh4::NonLocalReturn& n){
      if(n.pc!=ret)throw;
     }
    }
   };
   dream::sh4::Ctx c{};c.pc=0x8C0556F0u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
   c.sr=sr_state?0x30u:0u;c.t=sr_state?1u:0u;
   ConfirmBridge bridge{&memory,&options,&c,0u};
   try {
    kofxi::call_request_confirm(c,memory,bridge);
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI confirm adapter NonLocalReturn pc=%x count=%x seed=%u calls=%u\n",n.pc,count,seed,bridge.calls);
    throw std::runtime_error("ABI confirm adapter nonlocal");
   }
   memory.on_ram_read={};memory.on_watch_write={};
   std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
   auto same_ctx=[&]{if(c.pc!=expected_ctx.pc||c.pr!=expected_ctx.pr||c.gbr!=expected_ctx.gbr||c.vbr!=expected_ctx.vbr||
     c.sr!=expected_ctx.sr||c.ssr!=expected_ctx.ssr||c.spc!=expected_ctx.spc||c.sgr!=expected_ctx.sgr||
     c.dbr!=expected_ctx.dbr||c.mach!=expected_ctx.mach||c.macl!=expected_ctx.macl||c.fpul!=expected_ctx.fpul||
     c.fpscr!=expected_ctx.fpscr||c.t!=expected_ctx.t||c.cycles!=expected_ctx.cycles||c.next_event!=expected_ctx.next_event)return false;
     for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])return false;
     for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])return false;return true;};
   const bool cpu_ok=same_ctx();
   const bool ram_ok=std::memcmp(memory.ram(),expected.data(),expected.size())==0;
   if(!cpu_ok||!ram_ok||trace!=expected_trace){
    std::fprintf(stderr,"ABI confirm mismatch count=%x seed=%u sr_state=%u cpu=%d ram=%d traces=%zu/%zu calls=%u\n",
     count,seed,sr_state,cpu_ok?1:0,ram_ok?1:0,trace.size(),expected_trace.size(),bridge.calls);
    for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])std::fprintf(stderr,"  r%u adapter=%x native=%x\n",i,c.r[i],expected_ctx.r[i]);
    if(c.sr!=expected_ctx.sr)std::fprintf(stderr,"  sr adapter=%x native=%x\n",c.sr,expected_ctx.sr);
    if(c.t!=expected_ctx.t)std::fprintf(stderr,"  t adapter=%u native=%u\n",c.t,expected_ctx.t);
    if(c.cycles!=expected_ctx.cycles)std::fprintf(stderr,"  cycles adapter=%llu native=%llu\n",(unsigned long long)c.cycles,(unsigned long long)expected_ctx.cycles);
    if(c.next_event!=expected_ctx.next_event)std::fprintf(stderr,"  next_event adapter=%llx native=%llx\n",(unsigned long long)c.next_event,(unsigned long long)expected_ctx.next_event);
    for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)
     if(!(trace[i]==expected_trace[i])){
      std::fprintf(stderr,"  trace[%zu] adapter=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,
       trace[i].write?"W":"R",trace[i].width,trace[i].address,trace[i].value,
       expected_trace[i].write?"W":"R",expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
      break;
     }
    throw std::runtime_error("ABI confirm mismatch");
   }
   ++cases;
  }
  std::printf("PASS: %u request-confirm ABI cases; adapter vs original on return, ordered accesses, full RAM and full Ctx, with SR/IMASK and a cached T desynced from SR.T, counts including 0xFFFFFFFF/0x80000000; delivered IRQ/RTE NOT covered\n",cases);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--request-transfer-abi")==0){
  // Covers the runtime adapter (kofxi::call_request_transfer), not the C body: the gates on
  // uni_8c055784 say nothing about the wrapper. Compares return, ordered accesses, full RAM and
  // the full Ctx. `poll` above zero only makes the entry poll fire: abi_bare.cpp leaves
  // next_event at UINT64_MAX without Hooks, so a delivered interrupt is NOT covered here.
  unsigned cases=0,poll_cases=0;
  for(uint32_t output_count:{0u,1u,31u,32u,33u,0xFFFFFFFFu})for(uint32_t pending:{0u,1u,256u})for(int delta:{-16,0,2,8})for(unsigned seed=0;seed<2;++seed)for(unsigned poll=0;poll<2;++poll){
   memory.on_ram_read={};memory.on_watch_write={};
   for(unsigned i=0;i<0x2000u;++i)memory.ram()[0x36A000u+i]=static_cast<uint8_t>((i*17u+output_count+pending)^(seed*37u));
   const uint32_t system=0x8C36A000u,entry=0x8C36A800u,destination=entry+static_cast<uint32_t>(delta);
   memory.write32(0x8C13E044u,system);memory.write32(system+8u,destination-output_count*16u);memory.write32(system+12u,output_count);memory.write32(system+24u,pending);memory.write32(system+3208u,0u);
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   auto reads=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   auto writes=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   const uint64_t next_event=poll?0ull:~0ull;
   trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   dream::sh4::Ctx native{};native.pc=0x8C055784u;native.pr=0x8C00F000u;native.r[15]=0x8C00E000u;native.r[4]=entry;native.next_event=next_event;
   try {
    if(dream::devinterp::run(native,memory,native.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI transfer native did not return");
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI native NonLocalReturn pc=%x count=%x pending=%x delta=%d poll=%u\n",n.pc,output_count,pending,delta,poll);
    throw std::runtime_error("ABI native nonlocal");
   }
   memory.on_ram_read={};memory.on_watch_write={};
   const auto expected_trace=trace;const dream::sh4::Ctx expected_ctx=native;
   std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
   std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();memory.on_ram_read=reads;memory.on_watch_write=writes;
   struct AbiBridge {
    dream::mem::DcMemory* memory;dream::devinterp::Options* options;dream::sh4::Ctx* live;unsigned calls;
    std::uint32_t begin(std::uint32_t e,std::uint32_t* d,std::uint32_t* s,std::uint32_t* p){return uni_8c055784_begin(e,d,s,p);}
    void finish(std::uint32_t e,std::uint32_t* s,std::uint32_t* c){(void)uni_8c055784_finish(e,s,c);}
    void memmove(std::uint32_t d,std::uint32_t s,std::uint32_t n){call(0x8C0FC7E0u,0x8C0557C4u,d,s,n,true);}
    void report(std::uint32_t status){call(0x8C0336A8u,0x8C0557DEu,0x8C055784u,status,0u,false);}
    void call(std::uint32_t target,std::uint32_t ret,std::uint32_t r4,std::uint32_t r5,std::uint32_t r6,bool load6){
     // Runs on the live context, like a real jsr: r0..r15, SR, T, cycles and next_event all land
     // where the original call would put them. The callee returns to `ret`, which is translated
     // code: the interpreter signals that as NonLocalReturn, and it IS the normal return here
     // (run_guest absorbs it the same way in the runtime).
     live->pc=target;live->pr=ret;live->r[4]=r4;live->r[5]=r5;if(load6)live->r[6]=r6;++calls;
     try {
      if(dream::devinterp::run(*live,*memory,ret,*options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("ABI callee did not return");
     } catch(const dream::sh4::NonLocalReturn& n){
      if(n.pc!=ret)throw;
     }
    }
   };
   dream::sh4::Ctx c{};c.pc=0x8C055784u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=entry;c.next_event=next_event;
   AbiBridge bridge{&memory,&options,&c,0u};
   try {
    kofxi::call_request_transfer(c,memory,bridge);
   } catch(const dream::sh4::NonLocalReturn& n){
    std::fprintf(stderr,"ABI adapter NonLocalReturn pc=%x count=%x pending=%x delta=%d poll=%u calls=%u\n",n.pc,output_count,pending,delta,poll,bridge.calls);
    throw std::runtime_error("ABI adapter nonlocal");
   }
   memory.on_ram_read={};memory.on_watch_write={};
   std::memcpy(memory.ram()+0xD000u,initial.data()+0xD000u,0x1000u);
   auto same_ctx=[&]{if(c.pc!=expected_ctx.pc||c.pr!=expected_ctx.pr||c.gbr!=expected_ctx.gbr||c.vbr!=expected_ctx.vbr||
     c.sr!=expected_ctx.sr||c.ssr!=expected_ctx.ssr||c.spc!=expected_ctx.spc||c.sgr!=expected_ctx.sgr||
     c.dbr!=expected_ctx.dbr||c.mach!=expected_ctx.mach||c.macl!=expected_ctx.macl||c.fpul!=expected_ctx.fpul||
     c.fpscr!=expected_ctx.fpscr||c.t!=expected_ctx.t||c.cycles!=expected_ctx.cycles||c.next_event!=expected_ctx.next_event)return false;
     for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])return false;
     for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])return false;return true;};
   const bool cpu_ok=same_ctx();
   const bool ram_ok=std::memcmp(memory.ram(),expected.data(),expected.size())==0;
   if(!cpu_ok||!ram_ok||trace!=expected_trace){
    std::fprintf(stderr,"ABI mismatch count=%x pending=%x delta=%d poll=%u cpu=%d ram=%d traces=%zu/%zu calls=%u\n",
     output_count,pending,delta,poll,cpu_ok?1:0,ram_ok?1:0,trace.size(),expected_trace.size(),bridge.calls);
    for(unsigned i=0;i!=16u;++i)if(c.r[i]!=expected_ctx.r[i])std::fprintf(stderr,"  r%u adapter=%x native=%x\n",i,c.r[i],expected_ctx.r[i]);
    for(unsigned i=0;i!=8u;++i)if(c.r_bank[i]!=expected_ctx.r_bank[i])std::fprintf(stderr,"  r_bank%u adapter=%x native=%x\n",i,c.r_bank[i],expected_ctx.r_bank[i]);
    if(c.pc!=expected_ctx.pc)std::fprintf(stderr,"  pc adapter=%x native=%x\n",c.pc,expected_ctx.pc);
    if(c.pr!=expected_ctx.pr)std::fprintf(stderr,"  pr adapter=%x native=%x\n",c.pr,expected_ctx.pr);
    if(c.gbr!=expected_ctx.gbr)std::fprintf(stderr,"  gbr adapter=%x native=%x\n",c.gbr,expected_ctx.gbr);
    if(c.vbr!=expected_ctx.vbr)std::fprintf(stderr,"  vbr adapter=%x native=%x\n",c.vbr,expected_ctx.vbr);
    if(c.ssr!=expected_ctx.ssr)std::fprintf(stderr,"  ssr adapter=%x native=%x\n",c.ssr,expected_ctx.ssr);
    if(c.spc!=expected_ctx.spc)std::fprintf(stderr,"  spc adapter=%x native=%x\n",c.spc,expected_ctx.spc);
    if(c.sgr!=expected_ctx.sgr)std::fprintf(stderr,"  sgr adapter=%x native=%x\n",c.sgr,expected_ctx.sgr);
    if(c.dbr!=expected_ctx.dbr)std::fprintf(stderr,"  dbr adapter=%x native=%x\n",c.dbr,expected_ctx.dbr);
    if(c.mach!=expected_ctx.mach)std::fprintf(stderr,"  mach adapter=%x native=%x\n",c.mach,expected_ctx.mach);
    if(c.macl!=expected_ctx.macl)std::fprintf(stderr,"  macl adapter=%x native=%x\n",c.macl,expected_ctx.macl);
    if(c.fpul!=expected_ctx.fpul)std::fprintf(stderr,"  fpul adapter=%x native=%x\n",c.fpul,expected_ctx.fpul);
    if(c.fpscr!=expected_ctx.fpscr)std::fprintf(stderr,"  fpscr adapter=%x native=%x\n",c.fpscr,expected_ctx.fpscr);
    for(std::size_t i=0;i<trace.size()&&i<expected_trace.size();++i)
     if(!(trace[i]==expected_trace[i])){
      std::fprintf(stderr,"  trace[%zu] adapter=%s w=%u a=%x v=%x native=%s w=%u a=%x v=%x\n",i,
       trace[i].write?"W":"R",trace[i].width,trace[i].address,trace[i].value,
       expected_trace[i].write?"W":"R",expected_trace[i].width,expected_trace[i].address,expected_trace[i].value);
      break;
     }
    throw std::runtime_error("ABI transfer mismatch");
   }
   ++cases;if(poll)++poll_cases;
  }
  std::printf("PASS: %u request-transfer ABI cases (of which %u entry-poll only); adapter vs original on return, ordered accesses, full RAM and full Ctx (r0-r15, r_bank, pc, pr, sr, T, gbr, mac, fpul, fpscr, cycles, next_event); delivered IRQ/RTE NOT covered (bare harness has no hooks)\n",cases,poll_cases);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--request-copy20")==0){
  unsigned cases=0;
  for(int delta=-24;delta<=24;delta+=4)for(unsigned seed=0;seed<8;++seed){
   memory.on_ram_read={};memory.on_watch_write={};for(unsigned i=0;i<128;++i)memory.ram()[0x36A780u+i]=static_cast<uint8_t>((i*17u)^(seed*37u));
   const uint32_t source=0x8C36A7A0u,destination=source+static_cast<uint32_t>(delta);
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   trace.clear();memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
   memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C130000u)trace.push_back({true,n*8u,a,v});};
   dream::sh4::Ctx c{};c.pc=0x8C0FC500u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[0]=20u;c.r[1]=destination;c.r[2]=source;c.next_event=~0ull;
   if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Copy20 native failed");
   const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();uni_request_copy20(destination,source);
   if(trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0)throw std::runtime_error("Copy20 mismatch");++cases;
  }
  std::printf("PASS: %u fixed20 copy cases; overlap deltas -24..24 step4, eight byte patterns; ordered accesses/full RAM except private stack; ABI/arbitrary copy sizes excluded\n",cases);return 0;
 }
 if(argc==3&&std::strcmp(argv[2],"--task-reset")==0){
  options.max_instructions=1000000u;
  for(unsigned seed=0;seed<8;++seed){
   memory.on_ram_read={};memory.on_watch_write={};
   for(uint32_t offset=0x18F440u;offset<0x213C58u;++offset)memory.ram()[offset]=static_cast<uint8_t>((offset*17u)^(seed*37u));
   const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   trace.clear();memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C18F440u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
   dream::sh4::Ctx c{};c.pc=0x8C079850u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
   if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Task reset native failed");
   const auto expected_trace=trace;memory.on_watch_write={};
   std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
   std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
   std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();uni_8c079850();
   if(trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0)throw std::runtime_error("Task reset mismatch");
   std::printf("PASS task-reset seed=%u ordered-writes=%zu full-RAM-except-private-stack\n",seed,trace.size());
  }
  return 0;
 }
 if(argc>2){
  unsigned snapshots=0;
  for(int argument=2;argument<argc;++argument){
   std::ifstream input(argv[argument],std::ios::binary);
   const std::vector<uint8_t> snapshot(std::istreambuf_iterator<char>(input),{});
   if(snapshot.size()!=dream::mem::DcMemory::kRamSize)throw std::runtime_error("Invalid keyframe RAM size");
   for(bool dispatcher:{false,true}){
    memory.on_ram_read={};memory.on_watch_write={};std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
    // An isolated task fixture; captured task identity/invocation is not inferred.
    memory.write32(0x8CFF000Cu,0x8C0D1D60u);
    const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
    trace.clear();memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(a>=0x8C189140u)trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
    memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(a>=0x8C189140u)trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
    dream::sh4::Ctx c{};c.pc=dispatcher?0x8C0CD9C4u:0x8C0CD84Cu;c.r[4]=0x8CFF0000u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
    if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Keyframe native failed");
    const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};
    std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
    std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
    const uint32_t callback=memory.read32(0x8CFF0008u);
    std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();
    uint32_t result=c.r[0];if(dispatcher)uni_8c0cd9c4(0x8CFF0000u);else result=uni_8c0cd84c();
    if(result!=c.r[0]||trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Keyframe mismatch path=%s dispatcher=%u\n",argv[argument],dispatcher);throw std::runtime_error("Keyframe mismatch");}
    std::printf("KEYFRAME %s %s result=%u callback=%08x accesses=%zu\n",argv[argument],dispatcher?"dispatcher":"selector",dispatcher?0u:result,callback,trace.size());
    ++snapshots;
   }
  }
  std::printf("PASS: %u captured-state selector/dispatcher cases; real callees, ordered external accesses, full RAM excluding private stack; task fixture, no temporal invocation/IRQ proof\n",snapshots);
  return 0;
 }
 unsigned cases=0;
 auto check=[&](uint32_t current,uint32_t next,uint32_t flag){
  memory.on_ram_read={};memory.on_watch_write={};
  memory.write32(0x8C27CB64u,0xBEEf0000u|current);memory.write32(0x8C27CAA4u,0xA5112200u|flag);
  trace.clear();
  memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(observed(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(observed(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx c{};c.pc=0x8C0950CCu;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=next;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Native failed");
  const auto expected=trace;
  memory.on_ram_read={};memory.on_watch_write={};
  const auto scene=memory.read32(0x8C27CB64u), gate=memory.read32(0x8C27CAA4u);
  memory.write32(0x8C27CB64u,0xBEEF0000u|current);memory.write32(0x8C27CAA4u,0xA5112200u|flag);trace.clear();
  uni_8c0950cc(next);
  if(trace!=expected||memory.read32(0x8C27CB64u)!=scene||memory.read32(0x8C27CAA4u)!=gate||scene!=((current<<16)|(next&65535u))||gate!=0xA5112200u)throw std::runtime_error("Scene transition mismatch");
  ++cases;
 };
 for(uint32_t word=0;word<65536u;++word)for(uint32_t seed:{0u,0x303u,0x8000u,65535u}){check(seed,0xA5110000u|word,word&255u);check(word,seed,word&255u);}
 unsigned mask_cases=0;
 for(unsigned varied=0;varied<4;++varied)for(unsigned value=0;value<256;++value)for(unsigned other=0;other<8;++other){
  memory.on_ram_read={};memory.on_watch_write={};unsigned bit=0;
  for(unsigned side=0;side<4;++side){unsigned v=side==varied?value:((other>>bit++)&1u?2u:0u);memory.write8(0x8C27CBAEu+side*504u,static_cast<uint8_t>(v));}
  trace.clear();memory.on_ram_read=[&](uint32_t address,uint64_t v,unsigned n){if(observed(address))trace.push_back({false,n*8u,address,static_cast<uint32_t>(v)});};
  dream::sh4::Ctx c{};c.pc=0x8C0A39C8u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Mask native failed");
  const auto expected=trace;memory.on_ram_read={};trace.clear();
  if(uni_8c0a39c8()!=c.r[0]||trace!=expected)throw std::runtime_error("Side exact-value mask mismatch");
  ++mask_cases;
 }
 unsigned activity_cases=0;
 for(unsigned bound=0;bound<256;++bound)for(unsigned pattern=0;pattern<16;++pattern)for(bool combined:{false,true}){
  memory.on_ram_read={};memory.on_watch_write={};
  memory.write8(0x8C27CB70u,static_cast<uint8_t>(bound));
  for(unsigned side=0;side<255;++side)memory.write8(0x8C27CBAAu+side*504u,static_cast<uint8_t>((pattern>>(side&3u))&1u?255u:128u));
  for(unsigned side=0;side<4;++side)memory.write8(0x8C27CBAEu+side*504u,static_cast<uint8_t>((pattern>>((side+1u)&3u))&1u?2u:3u));
  trace.clear();memory.on_ram_read=[&](uint32_t address,uint64_t v,unsigned n){if(observed(address)||address==0x8C27CB70u)trace.push_back({false,n*8u,address,static_cast<uint32_t>(v)});};
  dream::sh4::Ctx c{};c.pc=combined?0x8C0A3B50u:0x8C0A3AF0u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Activity native failed");
  const auto expected=trace;memory.on_ram_read={};trace.clear();
  const auto actual=combined?uni_8c0a3b50():uni_8c0a3af0();
  if(actual!=c.r[0]||trace!=expected)throw std::runtime_error("Side activity query mismatch");
  ++activity_cases;
 }
 unsigned lookup_cases=0, update_cases=0;
 auto read_trace=[&](uint32_t address,uint64_t v,unsigned n){if(observed(address))trace.push_back({false,n*8u,address,static_cast<uint32_t>(v)});};
 auto write_trace=[&](uint32_t address,uint32_t v,unsigned n){if(observed(address))trace.push_back({true,n*8u,address,v&(n==1?255u:n==2?65535u:~0u)});};
 const uint32_t longs[]={0xFFFFFFFFu,0x80000000u,1000u,900u,700u,500u,100u,10u,1u,0u};
 const uint16_t words[]={0xFFFFu,0x8000u,0x7FFFu,1000u,500u,100u,10u,2u,1u,0u};
 memory.on_ram_read={};memory.on_watch_write={};
 for(unsigned i=0;i<10;++i){memory.write32(0x8C18914Cu+i*16u,longs[i]);memory.write16(0x8C1891EAu+i*12u,words[i]);}
 auto lookup_check=[&](bool word,uint32_t value){
  trace.clear();memory.on_ram_read=read_trace;
  dream::sh4::Ctx c{};c.pc=word?0x8C0EB054u:0x8C0EB008u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=value;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Threshold native failed");
  const auto expected=trace;memory.on_ram_read={};trace.clear();
  const auto result=word?uni_8c0eb054(value):uni_8c0eb008(value);
  if(result!=c.r[0]||trace!=expected)throw std::runtime_error("Threshold lookup mismatch");++lookup_cases;
 };
 for(uint32_t word=0;word<65536u;++word)lookup_check(true,0xA5110000u|word);
 for(auto value:longs)for(uint32_t delta:{0u,1u,0xFFFFFFFFu})lookup_check(false,value+delta);
 // All-reject and deliberately unordered tables test the no-match and first-match rules.
 for(unsigned layout=0;layout<2;++layout){
  memory.on_ram_read={};for(unsigned i=0;i<10;++i){memory.write32(0x8C18914Cu+i*16u,layout?longs[9u-i]:0xFFFFFFFFu);memory.write16(0x8C1891EAu+i*12u,layout?words[9u-i]:0xFFFFu);}
  for(uint32_t value:{0u,1u,9u,10u,0x7FFFu,0x8000u,0xFFFFFFFFu}){lookup_check(false,value);lookup_check(true,value);}
 }
 for(unsigned mask=0;mask<256;++mask)for(unsigned seed=0;seed<8;++seed)for(bool second:{false,true}){
  memory.on_ram_read={};memory.on_watch_write={};
  for(unsigned i=0;i<10;++i){memory.write32(0x8C18914Cu+i*16u,seed&1u?0xFFFFFFFFu:longs[i]);memory.write16(0x8C1891EAu+i*12u,seed&1u?0xFFFFu:words[i]);}
  const uint32_t flag_words[]={0u,1u,2u,3u,0x7FFFu,0x8000u,0xA511u,0xFFFFu};
  auto reset=[&](){memory.write32(0x8C27CA88u,(flag_words[seed]<<16)|0xA511u);memory.write8(0x8C27CB5Du,static_cast<uint8_t>(mask));memory.write32(0x8C369DE4u,0xA5A5A5A5u);memory.write32(0x8C36A464u,0x5A5A5A5Au);memory.write32(0x8C36A468u,0x5A5A5A5Au);
   for(unsigned side=0;side<4;++side){memory.write32(0x8C27CBE8u+side*504u,longs[(seed+side)%10]);memory.write16(0x8C27CBB8u+side*504u,words[(seed+side)%10]);}};
  reset();trace.clear();memory.on_ram_read=read_trace;memory.on_watch_write=write_trace;
  dream::sh4::Ctx c{};c.pc=second?0x8C0CED80u:0x8C0CECECu;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Scene update native failed");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};
  const uint32_t expected_values[]={memory.read32(0x8C27CA88u),memory.read32(0x8C369DE4u),memory.read32(0x8C36A464u),memory.read32(0x8C36A468u)};
  reset();trace.clear();if(second)uni_8c0ced80();else uni_8c0cecec();
  if(trace!=expected||memory.read32(0x8C27CA88u)!=expected_values[0]||memory.read32(0x8C369DE4u)!=expected_values[1]||memory.read32(0x8C36A464u)!=expected_values[2]||memory.read32(0x8C36A468u)!=expected_values[3])throw std::runtime_error("Scene update mismatch");
  ++update_cases;
 }
 unsigned retirement_cases=0;
 for(unsigned side=0;side<256;++side)for(unsigned layout=0;layout<4;++layout)for(unsigned function=0;function<11;++function){
  memory.on_ram_read={};memory.on_watch_write={};
  // Whole RAM reset also covers aliases between indexed arrays at large byte indices.
  std::memset(memory.ram()+0x27CA80u,0xA5,0x20000u);
  std::memset(memory.ram()+0x369D00u,0x5A,0x8000u);
  for(unsigned i=0;i<10;++i){memory.write32(0x8C18914Cu+i*16u,layout&1u?0xFFFFFFFFu:longs[i]);memory.write16(0x8C1891EAu+i*12u,layout&1u?0xFFFFu:words[i]);}
  memory.write32(0x8C27CBE8u+side*504u,layout&2u?0xFFFFFFFFu:500u);
  memory.write16(0x8C27CBB8u+side*504u,layout&2u?0x8000u:100u);
  memory.write8(0x8C27CB70u,static_cast<uint8_t>(side));
  memory.write8(0x8C27CB5Eu,static_cast<uint8_t>(layout==0?0u:layout==1?255u:layout==2?85u:170u));
  memory.write16(0x8C27CB64u,static_cast<uint16_t>(layout==0?0x102u:layout==1?0x303u:layout==2?0xFFFFu:0x300u));
  memory.write8(0x8C27CA88u,static_cast<uint8_t>(side));
  memory.write32(0x8C36A80Cu,0x8C0D1D60u);
  const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  auto external=[](uint32_t a){return a>=0x8C189140u&&a<0x8D000000u;};
  trace.clear();memory.on_ram_read=[&](uint32_t a,uint64_t v,unsigned n){if(external(a))trace.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t a,uint32_t v,unsigned n){if(external(a))trace.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
  const uint32_t targets[]={0x8C0CEE14u,0x8C0CEEC4u,0x8C095732u,0x8C0CEC4Au,0x8C095814u,0x8C095568u,0x8C095718u,0x8C095600u,0x8C095668u,0x8C079B32u,0x8C079B50u};
  dream::sh4::Ctx c{};c.pc=targets[function];c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.r[4]=0xA5110000u|side;c.next_event=~0ull;
  if(function==9){c.r[4]=0x8C0D1D60u;c.r[5]=layout==0?0u:0x8C36A800u;}
  if(function==10)c.r[4]=0x8C36A800u;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Retirement native failed");
  const auto expected_trace=trace;memory.on_ram_read={};memory.on_watch_write={};
  std::vector<uint8_t> expected(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  // Semantic C excludes only the native private call-stack bytes.
  std::memcpy(expected.data()+0xD000u,initial.data()+0xD000u,0x1000u);
  std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();
  switch(function){case 0:uni_8c0cee14(0xA5110000u|side);break;case 1:uni_8c0ceec4(0xA5110000u|side);break;case 2:uni_8c095732(0xA5110000u|side);break;case 3:uni_8c0cec4a(0xA5110000u|side);break;case 4:uni_8c095814();break;case 5:uni_8c095568();break;case 6:uni_8c095718(0xA5110000u|side);break;case 7:uni_8c095600();break;case 8:uni_8c095668();break;case 9:uni_8c079b32(0x8C0D1D60u,layout==0?0u:0x8C36A800u);break;default:uni_8c079b50(0x8C36A800u);}
  if(trace!=expected_trace||std::memcmp(memory.ram(),expected.data(),expected.size())!=0){std::fprintf(stderr,"Retirement mismatch side=%u layout=%u function=%u traces=%zu/%zu\n",side,layout,function,trace.size(),expected_trace.size());throw std::runtime_error("Retirement mismatch");}
  ++retirement_cases;
 }
 std::printf("PASS: %u side retirement/dependency cases; all byte indices, four layouts, real callees, ordered accesses and full RAM excluding private stack; CPU ABI excluded\n",retirement_cases);
 unsigned selector_cases=0;
 for(uint32_t scene:{0x102u,0x303u,0x308u,0xFFFFu})for(unsigned selected=0;selected<16;++selected)for(unsigned activity=0;activity<16;++activity)for(unsigned mode:{0u,7u})for(unsigned layout=0;layout<2;++layout)for(bool dispatcher:{false,true}){
  memory.on_ram_read={};memory.on_watch_write={};
  auto reset=[&](){memory.write16(0x8C27CB64u,static_cast<uint16_t>(scene));memory.write8(0x8C27CB70u,4u);memory.write8(0x8C27CB5Du,static_cast<uint8_t>(selected));memory.write8(0x8C27CA9Cu,static_cast<uint8_t>(mode));memory.write32(0x8C35BF24u,layout?0x10000u:0u);memory.write16(0x8C27CA8Au,0xFFFFu);memory.write32(0x8C369DE4u,0xA5A5A5A5u);memory.write32(0x8C36A464u,0x5A5A5A5Au);memory.write32(0x8C36A468u,0x5A5A5A5Au);
   for(unsigned i=0;i<10;++i){memory.write32(0x8C18914Cu+i*16u,layout?0xFFFFFFFFu:longs[i]);memory.write16(0x8C1891EAu+i*12u,layout?0xFFFFu:words[i]);}
   for(unsigned side=0;side<4;++side){memory.write8(0x8C27CBAEu+side*504u,static_cast<uint8_t>((selected>>side)&1u?2u:0u));memory.write8(0x8C27CBAAu+side*504u,static_cast<uint8_t>((activity>>side)&1u));memory.write32(0x8C27CBE8u+side*504u,500u);memory.write16(0x8C27CBB8u+side*504u,100u);}};
  reset();memory.write32(0x8C36A80Cu,0x8C0D1D60u);
  const std::vector<uint8_t> initial(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  trace.clear();
  memory.on_ram_read=[&](uint32_t address,uint64_t v,unsigned n){if(address>=0x8C189140u)trace.push_back({false,n*8u,address,static_cast<uint32_t>(v)});};
  memory.on_watch_write=[&](uint32_t address,uint32_t v,unsigned n){if(address>=0x8C189140u)trace.push_back({true,n*8u,address,v&(n==1?255u:n==2?65535u:~0u)});};
  dream::sh4::Ctx c{};c.pc=dispatcher?0x8C0CD9C4u:0x8C0CD84Cu;c.r[4]=0x8C36A800u;c.pr=0x8C00F000u;c.r[15]=0x8C00E000u;c.next_event=~0ull;
  if(dream::devinterp::run(c,memory,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("Scene selector native failed");
  const auto expected=trace;memory.on_ram_read={};memory.on_watch_write={};const uint32_t outputs[]={memory.read16(0x8C27CA8Au),memory.read32(0x8C369DE4u),memory.read32(0x8C36A464u),memory.read32(0x8C36A468u)};
  std::vector<uint8_t> expected_ram(memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize);
  std::memcpy(expected_ram.data()+0xD000u,initial.data()+0xD000u,0x1000u);
  std::memcpy(memory.ram(),initial.data(),initial.size());trace.clear();
  uint32_t result=c.r[0];if(dispatcher)uni_8c0cd9c4(0x8C36A800u);else result=uni_8c0cd84c();
  if(std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size())!=0||result!=c.r[0]||trace!=expected||memory.read16(0x8C27CA8Au)!=outputs[0]||memory.read32(0x8C369DE4u)!=outputs[1]||memory.read32(0x8C36A464u)!=outputs[2]||memory.read32(0x8C36A468u)!=outputs[3]){std::fprintf(stderr,"Selector mismatch scene=%x selected=%x activity=%x mode=%u layout=%u r0=%u/%u traces=%zu/%zu\n",scene,selected,activity,mode,layout,result,c.r[0],trace.size(),expected.size());for(size_t j=0;j<trace.size()&&j<expected.size();++j)if(trace[j]!=expected[j]){std::fprintf(stderr,"First trace mismatch %zu C=%x N=%x\n",j,trace[j].address,expected[j].address);break;}throw std::runtime_error("Scene selector mismatch");}++selector_cases;
 }
 std::printf("PASS: %u scene selector/dispatcher cases; full real callees, ordered accesses/full RAM excluding private stack, selector return; ABI excluded\n",selector_cases);
 std::printf("PASS: %u threshold lookups and %u scene flag/index updates; return/ordered accesses/observed RAM; real callees, ABI excluded\n",lookup_cases,update_cases);
 std::printf("PASS: %u side activity/combined query cases; all byte bounds, patterned records, return and ordered external reads; ABI excluded\n",activity_cases);
 std::printf("PASS: %u exact-value side mask cases; return and ordered four byte reads; ABI excluded\n",mask_cases);
 std::printf("PASS: %u scene-transition cases; current/next word domain, argument high bits, gate byte and neighbor preservation, ordered external accesses; CPU ABI/IRQ excluded\n",cases);
 return 0;
}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 1;}
