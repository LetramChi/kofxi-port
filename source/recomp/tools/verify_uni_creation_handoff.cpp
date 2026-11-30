// Caller-only differential: stop native execution at the creation helper.
// Helpers are not executed or credited as recovered by this experiment.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdlib>
#include "../devices/uni_creation_abi.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

struct Access {
    unsigned width;
    std::uint32_t address, value;
    bool operator==(const Access&) const = default;
};
static std::vector<Access> accesses;
struct CpuAccess {bool write;unsigned width;uint32_t address,value;bool operator==(const CpuAccess&)const=default;};
static std::vector<CpuAccess> cpu_accesses;
static bool cpu_observed(uint32_t a){return (a>=0x8C00DF00u&&a<0x8C00E040u)||a>=0x8C900000u;}

extern "C" void hal_mem_trace_read(std::uint8_t width, std::uint32_t addr, std::uint32_t value) {
    accesses.push_back({width,addr,value});
}
extern "C" void hal_mem_trace_write(std::uint8_t, std::uint32_t, std::uint32_t) {
    throw std::runtime_error("Caller unexpectedly wrote external RAM");
}
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("Unrelated bridge invoked");
}
struct Handoff { unsigned count=0; std::uint32_t target=0; std::vector<std::uint32_t> args; };
static std::uint32_t capture(void* opaque, std::uint32_t target, unsigned count, const std::uint32_t* args) {
    auto& result=*static_cast<Handoff*>(opaque);
    if (result.count++) throw std::runtime_error("Multiple creation calls");
    result.target=target; result.args.assign(args,args+count);
    return 0xDEADBEEFu;
}
int main(int argc,char** argv) try {
    if(argc!=2 && argc!=3) throw std::runtime_error("usage: verifier <fmem1.dec> [cpu-contract.ndjson]");
    std::ofstream contract;
    if(argc==3){contract.open(argv[2]);if(!contract)throw std::runtime_error("Cannot write CPU contract");}
    unsigned contract_cases=0;
    std::ifstream file(argv[1],std::ios::binary);
    std::vector<unsigned char> image(std::istreambuf_iterator<char>(file),{});
    if(image.size()<0xC0000 || image.size()>dream::mem::DcMemory::kRamSize-0xFF00u)
        throw std::runtime_error("Invalid image");
    dream::mem::DcMemory memory;
    std::memcpy(memory.ram()+0xFF00u,image.data(),image.size());
    hal_mem_set_ram(memory.ram());
    constexpr std::uint32_t actor=0x8C900000u, operands=0x8CA00000u, end=0x8C00F000u;
    dream::devinterp::Options options; options.call_translated=false; options.max_instructions=1000;
    memory.watch_lo=0x0C000000u;memory.watch_hi=0x0D000000u;
    const bool verify_abi=std::getenv("KOFXI_VERIFY_CREATION_CALLER_ABI")!=nullptr;
    unsigned cases=0;
    const auto check=[&](bool a003,unsigned gate,const std::array<std::uint16_t,6>& words,
                         std::uint32_t xbits,std::uint32_t ybits) {
        memory.on_ram_read={};
        memory.on_watch_write={};
        memory.write8(actor+0x438u,static_cast<std::uint8_t>(gate));
        memory.write32(actor+0x90u,xbits); memory.write32(actor+0x94u,ybits);
        for(unsigned i=0;i<6;++i) memory.write16(operands+i*2u,words[i]);
        const auto helper=a003?0x8C096AB0u:0x8C0967F0u;
        std::memset(memory.ram()+0xDF00u,0xA5,0x140u);
        const auto initial_stack=std::vector<uint8_t>(memory.ram()+0xDF00u,memory.ram()+0xE040u);
        dream::sh4::Ctx ctx{};
        if(verify_abi){for(unsigned i=0;i<16;++i){ctx.r[i]=0x12345678u+i*0x11111111u+cases;ctx.fr[i]=static_cast<float>(i+1)*0.25f;}
            ctx.mach=0xA55A1234u;ctx.macl=0x1234A55Au;ctx.fpul=0xDEADBEEFu;ctx.cycles=cases&63u;ctx.t=(cases&1u)!=0u;}
        ctx.pc=a003?0x8C097F58u:0x8C097EA0u;
        ctx.pr=end; ctx.r[15]=0x8C00E000u; ctx.next_event=~0ull;
        ctx.r[4]=operands;ctx.r[5]=actor;ctx.r[6]=0xDEADBEEFu;
        const auto initial_context=ctx;
        accesses.clear();cpu_accesses.clear();
        memory.on_ram_read=[](std::uint32_t addr,std::uint64_t value,unsigned size) {
            if(cpu_observed(addr))cpu_accesses.push_back({false,size*8u,addr,static_cast<uint32_t>(value)});
            if((addr&0xFFFFFFu)>=0x900000u)
                accesses.push_back({size*8u,addr,static_cast<std::uint32_t>(value)});
        };
        memory.on_watch_write=[](std::uint32_t addr,std::uint32_t value,unsigned size) {
            if(cpu_observed(addr))cpu_accesses.push_back({true,size*8u,addr,value&(size==1?255u:size==2?65535u:~0u)});
            if((addr&0xFFFFFFu)>=0x900000u)
                throw std::runtime_error("Native caller unexpectedly wrote external RAM");
        };
        auto step_options=options; step_options.max_instructions=1;
        bool returned=false;
        unsigned steps=0;
        while(ctx.pc!=helper && !returned) {
            if(++steps>128u) throw std::runtime_error("Native caller did not reach boundary");
            const auto stop=dream::devinterp::run(ctx,memory,end,step_options);
            returned=stop==dream::devinterp::Stop::Returned;
            if(stop!=dream::devinterp::Stop::StepLimit && !returned)
                throw std::runtime_error("Unexpected native stop");
        }
        if(returned==static_cast<bool>(gate&2u))
            throw std::runtime_error("Native gate reached wrong boundary");
        const auto boundary=ctx;
        std::vector<std::uint32_t> expected;
        if(gate&2u) {
            const auto instruction_access_count=cpu_accesses.size();
            for(unsigned i=0;i<4;++i) expected.push_back(ctx.r[4+i]);
            for(unsigned i=4;i<(a003?7u:6u);++i) expected.push_back(memory.read32(ctx.r[15]+(i-4u)*4u));
            cpu_accesses.resize(instruction_access_count);
            ctx.r[0]=0xDEADBEEFu;ctx.pc=ctx.pr;
            if(dream::devinterp::run(ctx,memory,end,options)!=dream::devinterp::Stop::Returned)
                throw std::runtime_error("Native epilogue did not return");
        }
        const auto original_reads=accesses;
        if(verify_abi){
            const auto expected_cpu=cpu_accesses;
            const auto expected_stack=std::vector<uint8_t>(memory.ram()+0xDF00u,memory.ram()+0xE040u);
            memory.on_ram_read={};memory.on_watch_write={};
            std::memcpy(memory.ram()+0xDF00u,initial_stack.data(),initial_stack.size());cpu_accesses.clear();
            memory.on_ram_read=[](uint32_t a,uint64_t v,unsigned n){if(cpu_observed(a))cpu_accesses.push_back({false,n*8u,a,static_cast<uint32_t>(v)});};
            memory.on_watch_write=[](uint32_t a,uint32_t v,unsigned n){if(cpu_observed(a))cpu_accesses.push_back({true,n*8u,a,v&(n==1?255u:n==2?65535u:~0u)});};
            auto adapted=initial_context;unsigned invoked=0;
            const auto callee=[&](dream::sh4::Ctx& c,dream::Memory&,uint32_t target){
                if(target!=helper || ++invoked!=1u)throw std::runtime_error("Adapter wrong helper");
                for(unsigned i=0;i<16;++i)if(c.r[i]!=boundary.r[i])throw std::runtime_error("Caller boundary integer registers");
                if(std::memcmp(c.fr,boundary.fr,sizeof c.fr)||c.fpul!=boundary.fpul||c.pr!=boundary.pr||c.t!=boundary.t||c.cycles!=boundary.cycles)throw std::runtime_error("Caller boundary context");
                c.r[0]=0xDEADBEEFu;c.pc=c.pr;
            };
            if(a003)kofxi::call_sec4_a003(adapted,memory,callee);else kofxi::call_sec4_a002(adapted,memory,callee);
            for(unsigned i=0;i<16;++i)if(adapted.r[i]!=ctx.r[i])throw std::runtime_error("Caller exit integer registers");
            if(std::memcmp(adapted.fr,ctx.fr,sizeof ctx.fr)||adapted.fpul!=ctx.fpul||adapted.pr!=ctx.pr||adapted.t!=ctx.t||adapted.cycles!=ctx.cycles||adapted.fpscr!=ctx.fpscr||adapted.sr!=ctx.sr||adapted.mach!=ctx.mach||adapted.macl!=ctx.macl)throw std::runtime_error("Caller exit context");
            if(cpu_accesses!=expected_cpu||std::memcmp(memory.ram()+0xDF00u,expected_stack.data(),expected_stack.size())){size_t k=0;while(k<cpu_accesses.size()&&k<expected_cpu.size()&&cpu_accesses[k]==expected_cpu[k])++k;std::fprintf(stderr,"ABI case=%u a003=%u gate=%u access=%zu counts=%zu/%zu\n",cases,a003,gate,k,cpu_accesses.size(),expected_cpu.size());if(k<cpu_accesses.size())std::fprintf(stderr,"C %u %x %x\n",cpu_accesses[k].write,cpu_accesses[k].address,cpu_accesses[k].value);if(k<expected_cpu.size())std::fprintf(stderr,"N %u %x %x\n",expected_cpu[k].write,expected_cpu[k].address,expected_cpu[k].value);throw std::runtime_error("Caller private stack/access order");}
            memory.on_watch_write={};
        }

        accesses.clear(); memory.on_ram_read={};
        Handoff result; const UniSec4Calls calls{nullptr,&result,capture,0u,0u};
        auto value=a003?uni_script_a003(operands,actor,0xDEADBEEFu,&calls)
                        :uni_script_a002(operands,actor,0xDEADBEEFu,&calls);
        if(value!=ctx.r[0] || result.count!=static_cast<unsigned>((gate&2u)!=0) ||
           result.args!=expected || (result.count && result.target!=helper) || accesses!=original_reads) {
            std::fprintf(stderr,"Mismatch A00%u gate=%u case=%u\n",a003?3:2,gate,cases);
            throw std::runtime_error("Handoff/read-order mismatch");
        }
        bool representative=cases<256u || gate!=2u ||
            xbits!=0x3FC00000u || ybits!=0xBF000000u;
        // Boundary values sampled independently in each operand sweep.
        if(!representative){
            unsigned changed=0;bool edge=false;
            const std::array<std::uint16_t,6> baseline{0,0x7FFF,0x8000,0xFFFF,123,0xA55A};
            for(unsigned i=0;i<(a003?6u:5u);++i)if(words[i]!=baseline[i]){
                ++changed;edge=words[i]==0u||words[i]==0x7FFFu||words[i]==0x8000u||words[i]==0xFFFFu;
            }
            representative=changed==1u&&edge;
        }
        if(contract && representative){
            auto emit=[&](const dream::sh4::Ctx& c){
                contract<<"{\"pc\":"<<c.pc<<",\"pr\":"<<c.pr<<",\"cycles\":"<<c.cycles
                        <<",\"t\":"<<static_cast<unsigned>(c.t)<<",\"fpscr\":"<<c.fpscr
                        <<",\"fpul\":"<<c.fpul<<",\"r\":[";
                for(unsigned i=0;i<16;++i){if(i)contract<<',';contract<<c.r[i];}
                contract<<"],\"fr_bits\":[";
                for(unsigned i=0;i<16;++i){if(i)contract<<',';uint32_t bits;std::memcpy(&bits,&c.fr[i],4);contract<<bits;}
                contract<<"]}";
            };
            contract<<"{\"handler\":\""<<(a003?"A003":"A002")<<"\",\"gate\":"<<gate<<",\"words\":[";
            for(unsigned i=0;i<6;++i){if(i)contract<<',';contract<<words[i];}
            contract<<"],\"scale_bits\":["<<xbits<<','<<ybits<<"],\"helper_executed\":false,\"boundary\":";
            emit(boundary);contract<<",\"after_controlled_return\":";emit(ctx);contract<<"}\n";++contract_cases;
        }
        ++cases;
    };
    std::array<std::uint16_t,6> words{0,0x7FFF,0x8000,0xFFFF,123,0xA55A};
    for(bool a003:{false,true}) {
        for(unsigned gate=0;gate<256;++gate) check(a003,gate,words,0x3FC00000u,0xBF000000u);
        for(unsigned position=0;position<(a003?6u:5u);++position)
            for(unsigned value=0;value<65536;++value) {
                auto variant=words; variant[position]=static_cast<std::uint16_t>(value);
                check(a003,2,variant,0x3FC00000u,0xBF000000u);
            }
        for(auto x:{0u,0x80000000u,0x3F000000u,0xBF800000u,0x4F000000u,0xCF000000u,0x7F800000u,0xFF800000u,0x7FC00000u})
            for(auto y:{0u,0x3F800000u,0xBF000000u,0x7F800000u,0x7FC00000u})
                check(a003,2,words,x,y);
    }
    std::printf("PASS creation caller handoff: %u cases; arguments, gate, return and ordered reads; helpers NOT executed\n",cases);
    if(verify_abi)std::printf("CALLER_ABI_PASS: %u cases; integer/FR/context/cycles, boundary, ordered reads/writes and private stack; helper controlled; IRQ excluded\n",cases);
    if(contract)std::printf("CPU_CONTRACT: %u representative boundary/epilogue cases; helper return controlled\n",contract_cases);
    return 0;
} catch(const std::exception& error) { std::fprintf(stderr,"%s\n",error.what());return 1; }
