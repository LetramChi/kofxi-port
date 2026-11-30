#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_extra_abi.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <vector>
#include "fixtures/uni_aux_fpu_original.inc"
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t){std::abort();}
struct Access {bool write;unsigned width;std::uint32_t pc,address,value;bool operator==(const Access&)const=default;};
struct Device final:dream::mem::MmioHandler {
 std::array<std::uint8_t,4096> bytes{};
 std::function<void(bool,unsigned,std::uint32_t,std::uint32_t)> observe=[](bool,unsigned,auto,auto){};
 std::uint32_t read(std::uint32_t a,unsigned n)override{std::uint32_t v=0;std::memcpy(&v,bytes.data()+(a&4095),n);observe(false,n*8,a,v);return v;}
 void write(std::uint32_t a,std::uint32_t v,unsigned n)override{observe(true,n*8,a,v);std::memcpy(bytes.data()+(a&4095),&v,n);}
};
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("usage: verifier <fmem1.dec>");
 std::ifstream file(argv[1],std::ios::binary);std::vector<char> image(std::istreambuf_iterator<char>(file),{});
 if(image.size()!=8388608)throw std::runtime_error("invalid ROM size");
 dream::mem::DcMemory m;std::memcpy(m.ram()+0xff00,image.data(),image.size());Device device;m.map_mmio(0x01000000,0x01001000,&device);
 m.watch_lo=0x0c900000;m.watch_hi=0x0c901000;
 std::uint32_t rng=0x18c084c2;auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
 unsigned cases=0,mutations=0;
 for(bool live:{false,true})for(unsigned flags=0;flags<16;++flags)for(auto mode:{0u,1u,2u,3u,0x101u,0xffffff02u})for(unsigned devices=0;devices<8;++devices)for(unsigned placement=0;placement<2;++placement){
  m.on_ram_read={};m.on_watch_write={};device.observe=[](bool,unsigned,auto,auto){};
  for(unsigned i=0;i<4096;++i)m.ram()[0x900000+i]=static_cast<std::uint8_t>(next());for(auto& b:device.bytes)b=static_cast<std::uint8_t>(next());
  dream::sh4::Ctx initial{};auto* bytes=reinterpret_cast<unsigned char*>(&initial);for(unsigned i=0;i<sizeof(initial);++i)bytes[i]=static_cast<unsigned char>(next());
  initial.pc=0x8c084c2e;initial.pr=0x8c00f000;initial.next_event=~0ull;initial.cycles=(1ull<<33)+71;initial.t&=1;
  initial.fpscr=((flags&1)?dream::sh4::FPSCR_PR:0)|((flags&2)?dream::sh4::FPSCR_SZ:0)|((flags&4)?dream::sh4::FPSCR_FR:0)|((flags&8)?1u:0u);
  auto alias=(flags&8)?0xac900000u:0x8c900000u;
  initial.r[15]=((devices&1)?0x01000000u:alias)+0x800;
  initial.r[4]=((devices&2)?0x01000000u:alias)+0x400;
  initial.r[5]=placement?initial.r[15]-0x28:((devices&4)?0x01000000u:alias)+0x100;initial.r[6]=mode;
  const auto pristine=std::vector<std::uint8_t>(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);const auto device_before=device.bytes;
  std::vector<Access> expected_accesses;std::vector<std::array<unsigned char,sizeof(initial)>> expected_contexts;
  dream::sh4::Ctx expected{};std::vector<std::uint8_t> expected_ram;std::array<std::uint8_t,4096> expected_device{};
  for(bool adapted:{false,true}){
   m.on_ram_read={};m.on_watch_write={};std::memcpy(m.ram(),pristine.data(),pristine.size());device.bytes=device_before;m.read_instruction_pc=0;m.write_instruction_pc=0;
   auto c=initial;std::vector<Access> accesses;std::vector<std::array<unsigned char,sizeof(initial)>> contexts;bool mutated=false;
   const auto destination=initial.r[5]+((mode&255)==2?4u:0u);
   auto record=[&](bool write,unsigned width,std::uint32_t address,std::uint32_t value){
    const auto phys=address&0x1fffffffu;if(!((phys>=0x0c900000&&phys<0x0c901000)||(address>=0x01000000&&address<0x01001000)))return;
    accesses.push_back({write,width,write?m.write_instruction_pc:m.read_instruction_pc,address,value});contexts.emplace_back();std::memcpy(contexts.back().data(),&c,sizeof(c));
    if(placement&&!mutated&&write&&address==destination&&((mode&255)==1||(mode&255)==2)){
     mutated=true;std::uint32_t bits=0x7fc01234;std::memcpy(&c.fr[3],&bits,4);bits=0xa55a0001;std::memcpy(&c.xf[2],&bits,4);bits=0x5aa50002;std::memcpy(&c.xf[3],&bits,4);c.fpscr^=dream::sh4::FPSCR_SZ;
    }
   };
   device.observe=record;m.on_ram_read=[&](auto a,auto v,unsigned n){record(false,n*8,a,static_cast<std::uint32_t>(v));};m.on_watch_write=[&](auto a,auto v,unsigned n){record(true,n*8,a,v&(n==1?255u:n==2?65535u:~0u));};
   if(!adapted)aux_fpu_original::fn_8c084c2e(c,m);
   else if(live)kofxi::call_extra_aux_reset_float1(c,m);
   else{
    kofxi::ExtraFpuBridge bridge{c,m};bridge.pull();const UniExtraMemory memory{&bridge,kofxi::ExtraFpuBridge::read,kofxi::ExtraFpuBridge::write,kofxi::ExtraFpuBridge::write_plain};
    uni_extra_aux_reset_float1_regs(&bridge.regs,nullptr,&memory);if(bridge.regs.integer.pc!=c.pr)throw std::runtime_error("C return-PC convention mismatch");bridge.publish();
   }
   if(!adapted){expected=c;expected_accesses=accesses;expected_contexts=contexts;expected_ram.assign(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);expected_device=device.bytes;}
   else if(std::memcmp(&c,&expected,sizeof(c))||accesses!=expected_accesses||contexts!=expected_contexts||expected_device!=device.bytes||std::memcmp(expected_ram.data(),m.ram(),expected_ram.size())){
    std::fprintf(stderr,"FPU mismatch live=%u flags=%u mode=%08x devices=%u placement=%u cycles=%llu/%llu\n",live,flags,mode,devices,placement,static_cast<unsigned long long>(c.cycles),static_cast<unsigned long long>(expected.cycles));throw std::runtime_error("FPU register/memory differential failed");
   }
   if(adapted&&mutated)++mutations;
  }
  device.observe=[](bool,unsigned,auto,auto){};m.on_ram_read={};m.on_watch_write={};++cases;
 }
 std::printf("PASS: %u FPU register/stack/memory cases against exact emitted body; PR/SZ/FR/RM combinations, P1/P2, mixed RAM/MMIO, overlapping destination/stack, full Ctx and per-access Ctx snapshots, 16 MiB RAM/device bytes, tagged and untagged pair accesses, 64-bit clocks. %u observer mutations preserved. IRQ excluded.\n",cases,mutations);
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
