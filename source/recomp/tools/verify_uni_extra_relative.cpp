// Semantic differential against original ROM instructions. No runtime override.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_extra_abi.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <vector>
struct Access {
    bool write;
    unsigned width;
    std::uint32_t address, value;
    bool operator==(const Access&) const = default;
};
static std::vector<Access> trace;
struct TestDevice final : dream::mem::MmioHandler {
    std::array<std::uint8_t,4096> bytes{};
    std::function<void(bool,unsigned,std::uint32_t,std::uint32_t)> observe=[](bool,unsigned,auto,auto){};
    std::uint32_t read(std::uint32_t a,unsigned n) override {
        std::uint32_t v=0;std::memcpy(&v,bytes.data()+(a&4095),n);observe(false,n*8,a,v);return v;
    }
    void write(std::uint32_t a,std::uint32_t v,unsigned n) override {
        observe(true,n*8,a,v);std::memcpy(bytes.data()+(a&4095),&v,n);
    }
};
extern "C" void hal_mem_trace_read(std::uint8_t w, std::uint32_t a, std::uint32_t v) { trace.push_back({false,w,a,v}); }
extern "C" void hal_mem_trace_write(std::uint8_t w, std::uint32_t a, std::uint32_t v) { trace.push_back({true,w,a,v}); }
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { throw std::runtime_error("unexpected guest call"); }
int main(int argc,char** argv) try {
    if(argc!=2) throw std::runtime_error("usage: verifier <fmem1.dec>");
    std::ifstream input(argv[1],std::ios::binary);
    std::vector<char> rom(std::istreambuf_iterator<char>(input),{});
    dream::mem::DcMemory m;
    if(rom.size()!=8388608) throw std::runtime_error("invalid ROM size");
    std::memcpy(m.ram()+0xff00,rom.data(),rom.size());
    hal_mem_set_ram(m.ram());
    dream::devinterp::Options options;options.call_translated=false;options.max_instructions=200;
    auto run=[&](std::uint32_t entry,std::uint32_t a,std::uint32_t b,std::uint32_t mode){
        dream::sh4::Ctx c{};c.pc=entry;c.pr=0x8c00f000;c.r[15]=0x8cf00000;
        c.r[4]=a;c.r[5]=b;c.r[6]=mode;c.next_event=~0ull;
        if(dream::devinterp::run(c,m,c.pr,options)!=dream::devinterp::Stop::Returned)
            throw std::runtime_error("oracle failed to return");
        return c.r[0];
    };
    std::uint32_t rng=0x18c0840f;
    auto next=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
    unsigned arithmetic=0;
    auto check_multiply=[&](std::uint32_t value,std::uint32_t factor){
        auto expected=run(0x8c0840fa,value,factor,0);
        auto actual=uni_extra_multiply_parts(value,factor);
        if(actual!=expected){std::fprintf(stderr,"multiply %08x * %08x: %08x/%08x\n",value,factor,actual,expected);throw std::runtime_error("multiply mismatch");}
        ++arithmetic;
    };
    for(auto a:{0u,1u,255u,256u,65535u,65536u,0x7fffffffu,0x80000000u,0xffffffffu})
        for(auto b:{0u,1u,2u,255u,256u,65535u,131070u,0x7fffffffu,0x80000000u,0xffffffffu})check_multiply(a,b);
    for(unsigned i=0;i<65536;++i){check_multiply(i<<8,131070u);check_multiply((0xffff0000u|i)<<8,i<<1);}
    for(unsigned i=0;i<20000;++i){auto a=next();auto b=next();check_multiply(a,b);}
    std::printf("PASS: %u helper arithmetic cases against original ROM; modulo-32 products and independent truncation. ABI/stack/IRQ excluded.\n",arithmetic);
    constexpr std::uint32_t start=0x900000,size=0x1000;
    m.watch_lo=0x0c900000;m.watch_hi=0x0c901000;
    auto watched=[](std::uint32_t a){return (a&0xffffffu)>=start&&(a&0xffffffu)<start+size;};
    unsigned semantic=0;
    auto check=[&](std::uint16_t first,std::uint16_t second,std::uint32_t mode,std::uint32_t alias,unsigned offset){
        m.on_ram_read={};m.on_watch_write={};
        std::memset(m.ram()+start,0xa5,size);
        auto dest=alias+start,stream=(alias^0x20000000u)+start+offset;
        m.write16(stream,first);m.write16(stream+2,second);
        std::array<std::uint8_t,size> before{},expected{};
        std::memcpy(before.data(),m.ram()+start,size);
        trace.clear();
        m.on_ram_read=[&](auto a,auto v,unsigned n){if(watched(a))trace.push_back({false,n*8,a,static_cast<std::uint32_t>(v)});};
        m.on_watch_write=[&](auto a,auto v,unsigned n){if(watched(a))trace.push_back({true,n*8,a,v&(n==1?255u:n==2?65535u:~0u)});};
        auto result=run(0x8c083c20,stream,dest,mode);
        auto accesses=trace;std::memcpy(expected.data(),m.ram()+start,size);
        m.on_ram_read={};m.on_watch_write={};std::memcpy(m.ram()+start,before.data(),size);trace.clear();
        auto actual=uni_extra_scaled_pair_relative(stream,dest,mode);
        if(actual!=result||trace!=accesses||std::memcmp(expected.data(),m.ram()+start,size)){
            std::fprintf(stderr,"handler first=%04x second=%04x mode=%08x alias=%08x offset=%x accesses=%zu/%zu\n",first,second,mode,alias,offset,trace.size(),accesses.size());
            throw std::runtime_error("semantic memory order mismatch");
        }
        ++semantic;
    };
    for(unsigned i=0;i<65536;++i)for(auto mode:{1u,2u}){
        check(static_cast<std::uint16_t>(i),0xffff,mode,0x8c000000,0x800);
        check(0x8000,static_cast<std::uint16_t>(i),mode,0xac000000,0x800);
    }
    for(auto a:{0u,1u,0x7fffu,0x8000u,0xffffu})for(auto b:{0u,1u,0x7fffu,0x8000u,0xffffu})
        for(auto mode:{0u,1u,2u,3u,255u,0x101u,0xffffff02u})for(auto alias:{0x8c000000u,0xac000000u})
            for(auto offset:{0x18u,0x1cu,0x20u,0x24u,0x28u,0x2cu,0x30u,0x34u,0x38u,0x40u,0x44u})
                check(static_cast<std::uint16_t>(a),static_cast<std::uint16_t>(b),mode,alias,offset);
    std::printf("PASS: %u nibble6 semantic cases; exhaustive first/second u16 sweeps in both modes, aliases and stream/destination overlap, ordered accesses and 4096 external RAM bytes. Register/stack/MMIO/IRQ/runtime activation excluded.\n",semantic);
    // Separate ABI contract: full register context, ordered stack accesses and
    // complete RAM, with tagged-memory and ordinary HAL routes checked apart.
    unsigned register_cases=0;
    TestDevice device;m.map_mmio(0x01000000,0x01001000,&device);
    UniExtraMemory bridge{};bridge.context=&m;
    bridge.read=[](void* p,std::uint32_t pc,std::uint32_t a,unsigned w){
        auto& mm=*static_cast<dream::mem::DcMemory*>(p);
        if(w==8)return std::uint32_t(mm.read8_at(pc,a));
        if(w==16)return std::uint32_t(mm.read16_at(pc,a));
        return mm.read32_at(pc,a);
    };
    bridge.write=[](void* p,std::uint32_t pc,std::uint32_t a,std::uint32_t v,unsigned w){
        auto& mm=*static_cast<dream::mem::DcMemory*>(p);
        if(w==8)mm.write8_at(pc,a,static_cast<std::uint8_t>(v));
        else if(w==16)mm.write16_at(pc,a,static_cast<std::uint16_t>(v));
        else mm.write32_at(pc,a,v);
    };
    struct Tagged {bool write;unsigned width;std::uint32_t pc,address,value;bool operator==(const Tagged&)const=default;};
    for(bool helper:{false,true})for(unsigned route:{0u,1u,2u})for(unsigned device_route=0;device_route<8;++device_route)
    for(auto mode:{0u,1u,2u,3u,255u,0x101u,0xffffff02u})
    for(auto alias:{0x8c000000u,0xac000000u})for(unsigned placement=0;placement<4;++placement){
        const bool bridged=route!=0,live=route==2;
        if(device_route&&!bridged)continue;
        m.on_ram_read={};m.on_watch_write={};device.observe=[](bool,unsigned,auto,auto){};
        for(auto& v:device.bytes)v=static_cast<std::uint8_t>(next());
        for(unsigned i=0;i<size;++i)m.ram()[start+i]=static_cast<std::uint8_t>(next());
        dream::sh4::Ctx initial{};
        auto* bytes=reinterpret_cast<unsigned char*>(&initial);
        for(unsigned i=0;i<sizeof(initial);++i)bytes[i]=static_cast<unsigned char>(next());
        initial.pc=helper?0x8c0840fa:0x8c083c20;initial.pr=0x8c00f000;
        initial.cycles=71;initial.next_event=~0ull;initial.t&=1;
        const auto base=(device_route&1u)?0x01000000u:alias+start;
        const auto stream_base=(device_route&2u)?0x01000000u:alias+start;
        const auto destination_base=(device_route&4u)?0x01000000u:alias+start;
        initial.r[15]=base+0x800;
        initial.r[4]=helper?next():(placement==0?stream_base+0x400:initial.r[15]-std::array<unsigned,3>{24,20,16}[placement-1]);
        initial.r[5]=helper?next():(placement<2?destination_base+0x100:initial.r[15]-0x70);
        initial.r[6]=mode;
        auto pristine=std::vector<std::uint8_t>(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);
        auto device_before=device.bytes;
        auto expected=initial;std::vector<Tagged> tagged;
        bool native=true;
        auto record=[&](bool write,unsigned w,auto a,auto v){
            if(watched(a)||(a>=0x01000000u&&a<0x01001000u))tagged.push_back({write,w,native?expected.pc:(write?m.write_instruction_pc:m.read_instruction_pc),a,static_cast<std::uint32_t>(v)});
        };
        device.observe=record;
        m.on_ram_read=[&](auto a,auto v,unsigned n){record(false,n*8,a,v);};
        m.on_watch_write=[&](auto a,auto v,unsigned n){record(true,n*8,a,v&(n==1?255u:n==2?65535u:~0u));};
        if(dream::devinterp::run(expected,m,initial.pr,options)!=dream::devinterp::Stop::Returned)throw std::runtime_error("register oracle failed");
        auto accesses=tagged;auto ram=std::vector<std::uint8_t>(m.ram(),m.ram()+dream::mem::DcMemory::kRamSize);
        auto device_expected=device.bytes;device.bytes=device_before;
        m.on_ram_read={};m.on_watch_write={};std::memcpy(m.ram(),pristine.data(),pristine.size());
        native=false;tagged.clear();trace.clear();
        if(bridged){
            m.on_ram_read=[&](auto a,auto v,unsigned n){record(false,n*8,a,v);};
            m.on_watch_write=[&](auto a,auto v,unsigned n){record(true,n*8,a,v&(n==1?255u:n==2?65535u:~0u));};
        }
        UniSec4Regs r{};std::memcpy(r.r,initial.r,sizeof(r.r));r.t=initial.t;r.pr=initial.pr;r.macl=initial.macl;r.mach=initial.mach;r.cycles=static_cast<std::uint32_t>(initial.cycles);r.pc=initial.pc;
        auto body=helper?uni_extra_multiply_parts_regs:uni_extra_scaled_pair_relative_regs;
        auto actual=initial;
        if(live){
            if(helper)kofxi::call_extra_multiply_parts(actual,m);
            else kofxi::call_extra_scaled_pair_relative(actual,m);
        }else{
            body(&r,nullptr,bridged?&bridge:nullptr);
            std::memcpy(actual.r,r.r,sizeof(r.r));actual.t=r.t;actual.pr=r.pr;actual.macl=r.macl;actual.mach=r.mach;actual.cycles=r.cycles;
        }
        if(expected.pc!=(helper?0x8c084138u:0x8c083ce4u)||(!live&&r.pc!=expected.pr)||actual.pr!=expected.pr)throw std::runtime_error("return PC convention mismatch");
        actual.pc=expected.pc;
        bool access_equal=bridged?tagged==accesses:trace.size()==accesses.size();
        if(!bridged&&access_equal)for(unsigned i=0;i<trace.size();++i)if(trace[i]!=Access{accesses[i].write,accesses[i].width,accesses[i].address,accesses[i].value})access_equal=false;
        if(std::memcmp(&actual,&expected,sizeof(actual))||std::memcmp(m.ram(),ram.data(),ram.size())||device.bytes!=device_expected||!access_equal){
            std::fprintf(stderr,"ABI mismatch helper=%d bridge=%d mode=%08x placement=%u cycles=%llu/%llu accesses=%zu/%zu\n",helper,bridged,mode,placement,static_cast<unsigned long long>(actual.cycles),static_cast<unsigned long long>(expected.cycles),bridged?tagged.size():trace.size(),accesses.size());
            throw std::runtime_error("register/stack contract failed");
        }
        ++register_cases;
    }
    std::printf("PASS: %u register/stack cases across both functions, raw/tagged/live RAM and tagged/live MMIO routes; full Ctx except separately checked return-PC conventions, all 16 MiB RAM, device bytes, ordered accesses and tagged PC on bridge/live routes. Real IRQ excluded here.\n",register_cases);
    m.on_ram_read={};m.on_watch_write={};device.observe=[](bool,unsigned,auto,auto){};
    struct PollCheck {unsigned count=0;bool valid=true;} poll;
    UniSec4Calls calls{};calls.context=&poll;
    calls.poll=[](void* context,std::uint32_t pc,UniSec4Regs* r){
        auto& p=*static_cast<PollCheck*>(context);++p.count;
        if(p.count==1){
            p.valid=p.valid&&pc==0x8c083c20u&&r->r[15]==0x8c900800u&&r->cycles==71;
            r->r[6]=1; // Body must use the post-poll mode.
        }else if(p.count==2){
            p.valid=p.valid&&pc==0x8c0840fau&&r->r[15]==0x8c9007e8u&&r->cycles==123&&r->pr==0x8c083c8eu;
            r->r[4]=255;r->r[5]=0xffffffffu; // Before helper stack spills.
        }else p.valid=false;
    };
    UniSec4Regs r{};r.r[15]=0x8c900800;r.r[4]=0x8c900400;r.r[5]=0x8c900100;
    r.r[6]=0;r.pr=0x8c00f000;r.cycles=71;
    m.write16(r.r[4],0x8000);m.write16(r.r[4]+2,0xffff);
    uni_extra_scaled_pair_relative_regs(&r,&calls,nullptr);
    if(!poll.valid||poll.count!=2||r.cycles!=165||r.r[15]!=0x8c900800u||r.pr!=0x8c00f000u||r.pc!=r.pr||r.r[0]!=4||m.read32(0x8c900118)!=0xffffu)
        throw std::runtime_error("nested entry poll callback contract failed");
    std::puts("PASS: two entry poll callbacks before handler/helper stack frames; exact poll PC/cycles/PR/SP and post-poll register mutations consumed. Real IRQ/RTE not tested.");
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL: %s\n",e.what());return 1;}
