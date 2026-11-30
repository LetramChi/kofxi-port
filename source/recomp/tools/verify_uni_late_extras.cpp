#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_extra_abi.h"
extern "C" {
#include "hal_mem.h"
}
#include <array>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {bool write;unsigned width;std::uint32_t address,value;bool operator==(const Access&)const=default;};
struct Tagged {bool write;unsigned width;std::uint32_t pc,address,value;bool operator==(const Tagged&)const=default;};
static std::vector<Access> trace;
extern "C" void hal_mem_trace_read(std::uint8_t w,std::uint32_t a,std::uint32_t v){trace.push_back({false,w,a,v});}
extern "C" void hal_mem_trace_write(std::uint8_t w,std::uint32_t a,std::uint32_t v){trace.push_back({true,w,a,v});}
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t){std::abort();}
struct Device final:dream::mem::MmioHandler {
    std::array<std::uint8_t,4096> bytes{};
    std::function<void(bool,unsigned,std::uint32_t,std::uint32_t)> observe=[](bool,unsigned,auto,auto){};
    std::uint32_t read(std::uint32_t a,unsigned n)override{std::uint32_t v=0;std::memcpy(&v,bytes.data()+(a&4095),n);observe(false,n*8,a,v);return v;}
    void write(std::uint32_t a,std::uint32_t v,unsigned n)override{observe(true,n*8,a,v);std::memcpy(bytes.data()+(a&4095),&v,n);}
};
using Semantic=std::uint32_t(*)(std::uint32_t,std::uint32_t,std::uint32_t);
using Body=std::uint32_t(*)(UniSec4Regs*,const UniSec4Calls*,const UniExtraMemory*);
struct Target {const char* label;std::uint32_t entry,rts;unsigned words,stack;Semantic semantic;Body body;dream::sh4::GuestFn live;};
#define TARGET(n,a,r,w,s,f) {n,a,r,w,s,f,f##_regs,+[](dream::sh4::Ctx& c,dream::Memory& m){kofxi::call_extra_body<a,f##_regs>(c,m);}}
static const Target targets[]={
 TARGET("8",0x8c083d80u,0x8c083e04u,1,12,uni_extra_flag8_channel16),
 TARGET("9",0x8c083e0eu,0x8c083e9au,1,12,uni_extra_shift_right8_channel16),
 TARGET("A",0x8c083ea4u,0x8c083f5au,2,20,uni_extra_flag16_pair16),
 TARGET("B",0x8c083f64u,0x8c08402eu,3,24,uni_extra_flag16_triplet16),
 TARGET("C",0x8c084c14u,0x8c084c24u,0,12,uni_extra_aux_noop),
 {"D",0x8c084c2eu,0x8c084c7cu,0,12,uni_extra_aux_reset_float1,nullptr,nullptr},
 TARGET("F",0x8c084d02u,0x8c084d5cu,2,20,uni_extra_aux_pair_scaled4)
};
#undef TARGET
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()!=8388608)throw std::runtime_error("invalid ROM size");
 dream::mem::DcMemory m;std::memcpy(m.ram()+0xff00,image.data(),image.size());hal_mem_set_ram(m.ram());
 constexpr std::uint32_t start=0x900000,size=0x1000;
 m.watch_lo=0x0c900000;m.watch_hi=0x0c901000;
 auto watched=[](std::uint32_t a){return (a&0xffffffu)>=start&&(a&0xffffffu)<start+size;};
 dream::devinterp::Options options;options.call_translated=false;options.max_instructions=200;
 std::uint32_t rng=0x18c083d8;auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
 Device device;m.map_mmio(0x01000000,0x01001000,&device);
 for(const auto& t:targets){
  unsigned semantic_cases=0,register_cases=0;
  auto check=[&](std::array<std::uint16_t,3> words,std::uint32_t mode,std::uint32_t alias,unsigned offset){
   m.on_ram_read={};m.on_watch_write={};std::memset(m.ram()+start,0xa5,size);
   const auto dest=alias+start,stream=(alias^0x20000000u)+start+offset;
   for(unsigned i=0;i<t.words;++i)m.write16(stream+2*i,words[i]);
   std::array<std::uint8_t,size> before{},ram{};std::memcpy(before.data(),m.ram()+start,size);trace.clear();
   m.on_ram_read=[&](auto a,auto v,unsigned n){if(watched(a))trace.push_back({false,n*8,a,static_cast<std::uint32_t>(v)});};
   m.on_watch_write=[&](auto a,auto v,unsigned n){if(watched(a))trace.push_back({true,n*8,a,v&(n==1?255u:n==2?65535u:~0u)});};
   dream::sh4::Ctx c{};c.pc=t.entry;c.pr=0x8c00f000;c.next_event=~0ull;c.r[4]=stream;c.r[5]=dest;c.r[6]=mode;c.r[15]=0x8cf00000;
   if(dream::devinterp::run(c,m,c.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("semantic oracle failed");
   auto accesses=trace;std::memcpy(ram.data(),m.ram()+start,size);m.on_ram_read={};m.on_watch_write={};std::memcpy(m.ram()+start,before.data(),size);trace.clear();
   auto actual=t.semantic(stream,dest,mode);
   if(actual!=c.r[0]||trace!=accesses||std::memcmp(ram.data(),m.ram()+start,size)){
    std::fprintf(stderr,"semantic %s mode=%08x words=%04x/%04x/%04x offset=%x\n",t.label,mode,words[0],words[1],words[2],offset);throw std::runtime_error("semantic differential failed");
   }
   ++semantic_cases;
  };
  for(unsigned operand=0;operand<t.words;++operand)for(unsigned word=0;word<65536;++word)for(auto mode:{1u,2u}){
   std::array<std::uint16_t,3> values={0x8000,0xffff,0x7fff};values[operand]=static_cast<std::uint16_t>(word);check(values,mode,0x8c000000,0x800);
  }
  for(auto word:{0u,1u,0x7fffu,0x8000u,0xffffu})for(auto mode:{0u,1u,2u,3u,255u,0x101u,0xffffff02u})for(auto alias:{0x8c000000u,0xac000000u})
   for(auto offset:{0u,4u,8u,12u,16u,20u,24u,28u,32u,36u,40u,44u,48u,52u,56u,64u,68u,88u,90u,92u,96u})
    check({static_cast<std::uint16_t>(word),static_cast<std::uint16_t>(word^0xffffu),static_cast<std::uint16_t>(word)},mode,alias,offset);
  for(unsigned mode=0;mode<256;++mode)check({0xffff,0x8000,0x7fff},mode,0x8c000000,0x800);
  std::printf("PASS: nibble %s %u semantic cases; separate exhaustive u16 sweeps per operand in both modes, all low modes, aliases, ordered external accesses and 4096 RAM bytes. ABI/IRQ excluded; D requires FPSCR=0.\n",t.label,semantic_cases);std::fflush(stdout);
  if(!t.body)continue;
  UniExtraMemory bridge{&m,+[](void* p,std::uint32_t pc,std::uint32_t a,unsigned w){auto& mm=*static_cast<dream::mem::DcMemory*>(p);if(w==8)return std::uint32_t(mm.read8_at(pc,a));if(w==16)return std::uint32_t(mm.read16_at(pc,a));return mm.read32_at(pc,a);},+[](void* p,std::uint32_t pc,std::uint32_t a,std::uint32_t v,unsigned w){auto& mm=*static_cast<dream::mem::DcMemory*>(p);if(w==8)mm.write8_at(pc,a,static_cast<std::uint8_t>(v));else if(w==16)mm.write16_at(pc,a,static_cast<std::uint16_t>(v));else mm.write32_at(pc,a,v);}};
  for(unsigned route=0;route<3;++route)for(unsigned devices=0;devices<8;++devices)for(auto mode:{0u,1u,2u,3u,0x101u,0xffffff02u})for(auto alias:{0x8c000000u,0xac000000u})for(unsigned placement=0;placement<3;++placement){
   if(route==0&&devices)continue;
   m.on_ram_read={};m.on_watch_write={};device.observe=[](bool,unsigned,auto,auto){};
   for(unsigned i=0;i<size;++i)m.ram()[start+i]=static_cast<std::uint8_t>(next());for(auto& v:device.bytes)v=static_cast<std::uint8_t>(next());
   dream::sh4::Ctx initial{};auto* bytes=reinterpret_cast<unsigned char*>(&initial);for(unsigned i=0;i<sizeof(initial);++i)bytes[i]=static_cast<unsigned char>(next());
   initial.pc=t.entry;initial.pr=0x8c00f000;initial.cycles=71;initial.next_event=~0ull;initial.t&=1;
   initial.r[15]=((devices&1)?0x01000000u:alias+start)+0x800;
   initial.r[4]=placement==0?((devices&2)?0x01000000u:alias+start)+0x400:initial.r[15]-(placement==1?t.stack:4u);
   initial.r[5]=placement<2?((devices&4)?0x01000000u:alias+start)+0x100:initial.r[15]-0x70;initial.r[6]=mode;
   auto pristine=std::vector<std::uint8_t>(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);auto device_before=device.bytes;auto expected=initial;bool native=true;std::vector<Tagged> tagged;
   auto record=[&](bool write,unsigned w,auto a,auto v){if(watched(a)||(a>=0x01000000u&&a<0x01001000u))tagged.push_back({write,w,native?expected.pc:(write?m.write_instruction_pc:m.read_instruction_pc),a,static_cast<std::uint32_t>(v)});};
   device.observe=record;m.on_ram_read=[&](auto a,auto v,unsigned n){record(false,n*8,a,v);};m.on_watch_write=[&](auto a,auto v,unsigned n){record(true,n*8,a,v&(n==1?255u:n==2?65535u:~0u));};
   if(dream::devinterp::run(expected,m,initial.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("register oracle failed");
   auto accesses=tagged;auto ram=std::vector<std::uint8_t>(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);auto device_expected=device.bytes;
   m.on_ram_read={};m.on_watch_write={};std::memcpy(m.ram(),pristine.data(),pristine.size());device.bytes=device_before;native=false;tagged.clear();trace.clear();
   if(route){m.on_ram_read=[&](auto a,auto v,unsigned n){record(false,n*8,a,v);};m.on_watch_write=[&](auto a,auto v,unsigned n){record(true,n*8,a,v&(n==1?255u:n==2?65535u:~0u));};}
   auto actual=initial;UniSec4Regs r{};
   if(route==2)t.live(actual,m);else{
    std::memcpy(r.r,initial.r,sizeof(r.r));r.pr=initial.pr;r.t=initial.t;r.mach=initial.mach;r.macl=initial.macl;r.cycles=static_cast<std::uint32_t>(initial.cycles);r.pc=initial.pc;
    t.body(&r,nullptr,route?&bridge:nullptr);std::memcpy(actual.r,r.r,sizeof(r.r));actual.pr=r.pr;actual.t=r.t;actual.mach=r.mach;actual.macl=r.macl;actual.cycles=r.cycles;
   }
   if(expected.pc!=t.rts||actual.pr!=expected.pr||(route!=2&&r.pc!=expected.pr))throw std::runtime_error("return-PC convention mismatch");actual.pc=expected.pc;
   bool access_equal=route?tagged==accesses:trace.size()==accesses.size();if(!route&&access_equal)for(unsigned i=0;i<trace.size();++i)if(trace[i]!=Access{accesses[i].write,accesses[i].width,accesses[i].address,accesses[i].value})access_equal=false;
   if(std::memcmp(&actual,&expected,sizeof(actual))||std::memcmp(m.ram(),ram.data(),ram.size())||device.bytes!=device_expected||!access_equal){std::fprintf(stderr,"register %s route=%u devices=%u mode=%08x placement=%u cycles=%llu/%llu\n",t.label,route,devices,mode,placement,static_cast<unsigned long long>(actual.cycles),static_cast<unsigned long long>(expected.cycles));throw std::runtime_error("register/stack/memory differential failed");}
   ++register_cases;
  }
  device.observe=[](bool,unsigned,auto,auto){};m.on_ram_read={};m.on_watch_write={};
  std::printf("PASS: nibble %s %u register/stack cases; raw/tagged/live routes, mixed RAM/MMIO stack/stream/destination, full Ctx with separate return-PC conventions, all 16 MiB RAM/device bytes and ordered accesses with PC on bridge/live routes. IRQ and runtime activation excluded.\n",t.label,register_cases);std::fflush(stdout);
 }
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
