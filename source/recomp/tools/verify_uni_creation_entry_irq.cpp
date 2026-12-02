#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/sh4/ops.h"
#include "../devices/uni_creation_abi.h"
#include "../devices/uni_creation_helper_abi.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Poll {uint32_t pc,sp,sr;uint64_t cycles;bool operator==(const Poll&)const=default;};
class Audit final:public dream::sh4::Hooks {
public:
 dream::System& system;std::vector<Poll> polls;unsigned rtes=0;
 explicit Audit(dream::System& s):system(s){}
 void on_poll(dream::sh4::Ctx& c,dream::Memory& m)override{polls.push_back({c.pc,c.r[15],dream::sh4::read_sr(c),c.cycles});system.on_poll(c,m);}
 void on_rte(dream::sh4::Ctx& c,dream::Memory& m)override{++rtes;system.intc.set_pending(dream::sh4::Irq::Tmu0,false);system.on_rte(c,m);}
 void on_trapa(dream::sh4::Ctx&,dream::Memory&,uint32_t)override{throw std::runtime_error("Unexpected trap");}
 void on_untranslated(dream::sh4::Ctx&,dream::Memory&,uint32_t)override{throw std::runtime_error("Unexpected untranslated call");}
 bool in_exception_frame()const noexcept override{return system.in_exception_frame();}
};
struct Result {dream::sh4::Ctx ctx;std::vector<Poll> polls;std::vector<uint8_t> ram;uint64_t irqs;unsigned rtes;bool pending;uint32_t intevt;};
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream f(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(f),{});
 if(image.size()<0xC0000u||image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)throw std::runtime_error("Invalid image");
 const bool helper_entry=std::getenv("KOFXI_VERIFY_CREATION_HELPER_ENTRY_IRQ")!=nullptr;
 unsigned cases=0,delivered=0;
 for(bool allocation_success:{false,true})for(uint32_t descriptor:{12u,0x01000000u})for(uint32_t type:{0u,1u,6u})
 for(bool a003:{false,true})for(unsigned gate:{0u,2u,255u})for(unsigned priority:{0u,7u,15u})
 for(unsigned mask:{0u,7u,15u})for(bool blocked:{false,true})for(bool pending:{false,true}){
  if(!helper_entry&&(allocation_success||descriptor!=12u||type!=0u))continue;
  const auto run=[&](bool adapted){
   dream::System system;system.interpret_all=true;auto& memory=system.memory;
   std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());
   constexpr uint32_t actor=0x8C900000u,operands=0x8CA00000u,end=0x8C00F000u;
   memory.write8(actor+0x438u,static_cast<uint8_t>(gate));memory.write32(actor+0x90u,0x3FC00000u);memory.write32(actor+0x94u,0xBF000000u);
   const uint16_t words[]={0xFFFFu,0x8000u,0x7FFFu,0x8000u,0xFFFFu,0xA55Au};
   for(unsigned i=0;i<6;++i)memory.write16(operands+i*2u,words[i]);
   memory.write16(0x8C800600u,0x002Bu);memory.write16(0x8C800602u,0x0009u); // real RTE + delay slot
   system.intc.ipra=static_cast<uint16_t>(priority<<12u);system.intc.set_pending(dream::sh4::Irq::Tmu0,pending);
   auto& c=system.ctx;c=dream::sh4::Ctx{};
   for(unsigned i=0;i<16;++i){c.r[i]=0x12345678u+i*0x11111111u;c.fr[i]=static_cast<float>(i+1)*.25f;c.xf[i]=-static_cast<float>(i+1)*.5f;}
   for(unsigned i=0;i<8;++i)c.r_bank[i]=0xA55A0000u+i;
   c.pc=a003?0x8C097F58u:0x8C097EA0u;c.pr=end;c.r[15]=0x8C00E000u;c.r[4]=operands;c.r[5]=actor;c.r[6]=0xDEADBEEFu;
   if(helper_entry){
    c.pc=a003?0x8C096AB0u:0x8C0967F0u;c.r[4]=0xFFFFu;c.r[5]=gate;c.r[6]=type;c.r[7]=0x8000u;
    memory.write32(c.r[15],0xFFFFu);memory.write32(c.r[15]+4u,a003?0xA55Au:actor);memory.write32(c.r[15]+8u,actor);
    memory.write32(actor+0xDCu,descriptor);memory.write32(0x8C902010u,0x8C901000u);memory.write32(0x8C901010u,actor);
   }
   c.vbr=0x8C800000u;c.sr=(mask<<4u)|(blocked?dream::sh4::SR_BL:0u);c.cycles=32u;c.next_event=0u;c.fpul=0xA55A1234u;
   Audit audit(system);dream::sh4::set_hooks(&audit);
   try{
    if(adapted){
     const auto helper=[](dream::sh4::Ctx& x,dream::Memory&,uint32_t){x.r[0]=0xDEADBEEFu;x.pc=x.pr;};
     if(helper_entry){
      const auto internal=[&](dream::sh4::Ctx& x,dream::Memory&,uint32_t target){
       if(target==0x8C0D0C60u||target==0x8C0A377Au)x.r[0]=actor;
       else if(target==0x8C0B16D4u||target==0x8C0B13FCu)x.r[0]=allocation_success?0x8C902000u:0u;
       else if(target==0x8C08D170u)x.r[0]=0x3F800000u;
       else if(target==0x8C06EDDCu||target==0x8C06EAE4u)x.r[0]=0u;
       else throw std::runtime_error("Unexpected helper internal call");
       x.pc=x.pr;
      };
      if(a003)kofxi::call_creation_projectile(c,memory,internal);else kofxi::call_creation_effect(c,memory,internal);
     }else if(a003)kofxi::call_sec4_a003(c,memory,helper);else kofxi::call_sec4_a002(c,memory,helper);
    }else{
     dream::devinterp::Options options;options.call_translated=false;options.max_instructions=1u;
     bool returned=false;
     for(unsigned step=0;!returned;++step){
      if(step>256u)throw std::runtime_error("Native timeout");
      if(helper_entry){
       if(c.pc==0x8C0D0C60u||c.pc==0x8C0A377Au){c.r[0]=actor;c.pc=c.pr;}
       else if(c.pc==0x8C0B16D4u||c.pc==0x8C0B13FCu){c.r[0]=allocation_success?0x8C902000u:0u;c.pc=c.pr;}
       else if(c.pc==0x8C08D170u){c.r[0]=0x3F800000u;c.pc=c.pr;}
       else if(c.pc==0x8C06EDDCu||c.pc==0x8C06EAE4u){c.r[0]=0u;c.pc=c.pr;}
      }else if(c.pc==(a003?0x8C096AB0u:0x8C0967F0u)){c.r[0]=0xDEADBEEFu;c.pc=c.pr;}
      const auto stop=dream::devinterp::run(c,memory,end,options);returned=stop==dream::devinterp::Stop::Returned;
      if(!returned&&stop!=dream::devinterp::Stop::StepLimit)throw std::runtime_error("Unexpected native stop");
     }
    }
   }catch(...){dream::sh4::set_hooks(nullptr);throw;}
   dream::sh4::set_hooks(nullptr);
   // PC at an ordinary C++ return is not an architectural return-site contract.
   auto result=c;result.pc=0u;
   return Result{result,audit.polls,{memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize},system.interrupts_delivered,audit.rtes,system.intc.pending(dream::sh4::Irq::Tmu0),memory.intevt};
  };
  auto native=run(false),adapted=run(true);
  bool should_deliver=pending&&!blocked&&priority>mask;
  if(native.irqs!=static_cast<unsigned>(should_deliver)||native.rtes!=native.irqs||adapted.irqs!=native.irqs||adapted.rtes!=native.rtes||adapted.pending!=native.pending||adapted.intevt!=native.intevt||native.polls!=adapted.polls||std::memcmp(&native.ctx,&adapted.ctx,sizeof native.ctx)||native.ram!=adapted.ram){
   std::fprintf(stderr,"a003=%u gate=%u priority=%u mask=%u BL=%u pending=%u IRQs=%llu/%llu polls=%zu/%zu\n",a003,gate,priority,mask,blocked,pending,(unsigned long long)native.irqs,(unsigned long long)adapted.irqs,native.polls.size(),adapted.polls.size());
   throw std::runtime_error("Entry IRQ differential mismatch");
  }
  delivered+=static_cast<unsigned>(native.irqs);++cases;
 }
 std::printf("Entry scope: %s; internal callees controlled\n",helper_entry?"creation helpers":"Sec4 callers");
 std::printf("PASS: %u entry-event cases, %u real TMU IRQ/RTE deliveries per route; full context except return PC, all RAM and poll contexts; helper controlled\n",cases,delivered);return 0;
}catch(const std::exception&e){dream::sh4::set_hooks(nullptr);std::fprintf(stderr,"%s\n",e.what());return 1;}
