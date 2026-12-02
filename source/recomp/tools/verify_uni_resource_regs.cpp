// Full-frame differential: no RAM/stack exclusion and no synthetic callee stubs.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

using dream::sh4::Ctx;
static void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
struct Call { std::uint32_t target; Ctx context; };
static std::vector<Call>* observed_calls = nullptr;
static void original_callee(Ctx& c, dream::Memory& m, std::uint32_t target) {
    if (observed_calls) observed_calls->push_back({target,c});
    const auto return_pc=c.pr; c.pc=target;
    dream::devinterp::Options options; options.call_translated=false; options.max_instructions=2000000;
    check(dream::devinterp::run(c,m,return_pc,options)==dream::devinterp::Stop::Returned,
          "original callee did not return");
}
#define CALLEE(a) static void fn_##a(Ctx& c,dream::Memory& m) { original_callee(c,m,0x##a##u); }
CALLEE(8c0825e4) CALLEE(8c08d170) CALLEE(8c0939b0) CALLEE(8c0a2060)
CALLEE(8c0b16d4) CALLEE(8c0b1788) CALLEE(8c0bca62) CALLEE(8c0bf2b8)
CALLEE(8c0bf808) CALLEE(8c0c62d6)
#undef CALLEE
#include "uni_resource_original.inc"

static dream::sh4::GuestFn callee(std::uint32_t address) {
    switch(address) {
#define TARGET(a) case 0x##a##u: return &fn_##a;
        TARGET(8c0825e4) TARGET(8c08d170) TARGET(8c0939b0) TARGET(8c0a2060)
        TARGET(8c0b16d4) TARGET(8c0b1788) TARGET(8c0bca62) TARGET(8c0bf2b8)
        TARGET(8c0bf808) TARGET(8c0c62d6)
#undef TARGET
        default: throw std::runtime_error("unlisted resource callee");
    }
}
static void recovered(Ctx& c,dream::Memory& m) {
    kofxi::ExtraFpuBridge b{c,m}; b.pull();
    UniExtraFpuCalls calls{}; calls.context=&b;
    calls.poll=[](void* opaque,std::uint32_t pc,UniExtraFpuRegs*) {
        auto& b=*static_cast<kofxi::ExtraFpuBridge*>(opaque); b.publish();
        if (b.live.cycles>=b.live.next_event) { b.live.pc=pc; dream::sh4::deliver_irq(b.live,b.memory); }
        b.pull();
    };
    calls.invoke=[](void* opaque,std::uint32_t target,UniExtraFpuRegs* regs) {
        auto& b=*static_cast<kofxi::ExtraFpuBridge*>(opaque); b.publish(); b.live.pc=regs->integer.pc;
        dream::sh4::call_guest_direct(b.live,b.memory,target,callee(target));
        b.pull(); regs->integer.pc=b.live.pr;
    };
    const UniExtraMemory memory{&b,kofxi::ExtraFpuBridge::read,kofxi::ExtraFpuBridge::write,
        kofxi::ExtraFpuBridge::write_plain,kofxi::ExtraFpuBridge::read_plain,kofxi::ExtraFpuBridge::read_fast};
    uni_a029_0c3b34_regs(&b.regs,&calls,&memory); b.publish();
    check(b.regs.integer.pc==c.pr,"register body lost return destination");
}
struct Access {
    bool write; unsigned width; std::uint32_t address,value;
    bool operator==(const Access&) const = default;
};
static bool same_calls(const std::vector<Call>& a,const std::vector<Call>& b) {
    if (a.size()!=b.size()) return false;
    for (std::size_t i=0;i<a.size();++i)
        if (a[i].target!=b[i].target || std::memcmp(&a[i].context,&b[i].context,sizeof(Ctx))) return false;
    return true;
}
static std::vector<unsigned char> load(const char* path) {
    std::ifstream file(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(file),{}};
}
int main(int argc,char** argv) try {
    check(argc==3 || (argc==4 && std::strcmp(argv[3],"--quick")==0),"usage: verifier <ROM> <16MiB snapshot> [--quick]");
    const bool quick=argc==4;
    auto image=load(argv[1]); auto snapshot=load(argv[2]);
    check(image.size()==0x800000 && snapshot.size()==0x1000000,"wrong ROM/snapshot size");
    // Entry-byte identity is a guard, not an invented function boundary.
    check(!std::memcmp(snapshot.data()+0xc3b34,image.data()+0xc3b34-0xff00,32),"handler entry differs from ROM");
    dream::mem::DcMemory memory;
    std::vector<Access> accesses; std::vector<Call> calls;
    memory.watch_lo=0x0c000000; memory.watch_hi=0x0d000000;
    memory.on_ram_read=[&](auto address,auto value,unsigned width) { accesses.push_back({false,width,address,static_cast<std::uint32_t>(value)}); };
    memory.on_watch_write=[&](auto address,auto value,unsigned width) {
        accesses.push_back({true,width,address,value & (width==1?255u:width==2?65535u:~0u)});
    };
    observed_calls=&calls;
    unsigned cases=0,guards=0; std::array<unsigned,4> profiles{};
    std::array<unsigned,4> return_sites{};
    for (auto actor : {0x8c197594u,0x8c198398u,0x8c19919cu,0x8c19bbecu})
    for (auto selector : {58u,59u,74u})
    for (unsigned profile=0;profile<(quick?1u:4u);++profile)
    for (unsigned alias=0;alias<(quick?1u:2u);++alias)
    for (unsigned fast=0;fast<(quick?1u:2u);++fast)
    for (unsigned alignment=0;alignment<(quick?1u:2u);++alignment)
    for (unsigned words=0;words<(quick?1u:2u);++words)
    for (unsigned gate=0;gate<(quick || profile!=0?1u:2u);++gate) {
        memory.on_ram_read={}; memory.on_watch_write={};
        std::memcpy(memory.ram(),snapshot.data(),snapshot.size());
        memory.set_fast_main_ram(fast?memory.ram():nullptr);
        const auto descriptor=memory.read32(actor+0xdcu);
        const auto context=memory.read32(0x8c27cc0cu+((descriptor&12u)>>2)*0x1f8u+((descriptor&0x30u)>>4)*4u);
        check(memory.read32(context+0x10u)==actor,"snapshot context/actor mismatch");
        const auto sp=alias?0xac00e000u:0x8c00e000u;
        const auto cursor=sp+4u+alignment*2u;
        memory.write32(sp+4u,words?0xabcd8000u:0u);
        memory.write32(sp+8u,words?0x12347fffu:0u);
        auto flags=memory.read8(actor+0x59cu);
        memory.write8(actor+0x59cu,static_cast<std::uint8_t>((flags&~4u)|(gate?4u:0u)));
        if (profile==1) memory.write32(context+0x10u,0u);
        if (profile==2) memory.write16(0x8c193444u,256u);
        if (profile==3) {
            const auto index=memory.read16(0x8c193444u);
            check(index<256u,"snapshot task pool is already exhausted");
            const auto task=memory.read32(0x8c193044u+index*4u);
            check(task!=0u,"snapshot free task pointer is null");
            memory.write32(0x8c193044u+255u*4u,task);
            memory.write16(0x8c193444u,255u);
        }
        std::vector<unsigned char> before(memory.ram(),memory.ram()+snapshot.size());
        Ctx initial{}; initial.pc=0x8c0c3b34; initial.pr=0x8c00f000;
        initial.cycles=(1ull<<33)+71; initial.next_event=~0ull;
        for (unsigned i=0;i<16;++i) initial.r[i]=0xa5000000u+i*0x10101u;
        initial.r[4]=0xabcd0000u|selector; initial.r[5]=context; initial.r[6]=cursor; initial.r[15]=sp;
        initial.mach=0x12345678; initial.macl=0x9abcdef0;
        for (unsigned i=0;i<16;++i) {
            const std::uint32_t fr=0x3f000001u+i*0x1234u,xf=0xbf000001u+i*0x4321u;
            std::memcpy(&initial.fr[i],&fr,4); std::memcpy(&initial.xf[i],&xf,4);
        }
        initial.fpul=0xa5a55a5a; initial.fpscr=0;
        for (unsigned i=0;i<8;++i) initial.r_bank[i]=0xbabe0000u+i;
        memory.on_ram_read=[&](auto a,auto v,unsigned n) { accesses.push_back({false,n,a,static_cast<std::uint32_t>(v)}); };
        memory.on_watch_write=[&](auto a,auto v,unsigned n) { accesses.push_back({true,n,a,v&(n==1?255u:n==2?65535u:~0u)}); };
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto expected=initial; resource_original::fn_8c0c3b34(expected,memory);
        check(!memory.journal_saw_device,"emitted reference touched non-RAM; not PASS"); memory.journaling=false;
        const auto expected_accesses=accesses; const auto expected_calls=calls;
        std::vector<unsigned char> expected_ram(memory.ram(),memory.ram()+snapshot.size());
        std::memcpy(memory.ram(),before.data(),before.size());
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto actual=initial; recovered(actual,memory);
        check(!memory.journal_saw_device,"C body touched non-RAM; not PASS"); memory.journaling=false;
        if (std::memcmp(&actual,&expected,sizeof(Ctx))) {
            for (unsigned i=0;i<16;++i) if (actual.r[i]!=expected.r[i])
                std::fprintf(stderr,"ctx r%u expected=%08x actual=%08x\n",i,expected.r[i],actual.r[i]);
            std::fprintf(stderr,"cycles expected=%llu actual=%llu pc expected=%08x actual=%08x\n",
                static_cast<unsigned long long>(expected.cycles),static_cast<unsigned long long>(actual.cycles),expected.pc,actual.pc);
            throw std::runtime_error("C/emitted complete Ctx mismatch");
        }
        check(!std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()),"C/emitted full RAM mismatch including private stack");
        check(accesses==expected_accesses,"C/emitted ordered all-RAM accesses mismatch");
        check(same_calls(calls,expected_calls),"C/emitted callee entry context mismatch");
        // Seeded negative controls on context, both formerly hidden RAM regions,
        // and the full-context call contract.
        auto corrupt=actual; corrupt.cycles^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"cycle guard failed"); ++guards;
        corrupt=actual; corrupt.r[8]^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"register guard failed"); ++guards;
        corrupt=actual; corrupt.fpul^=1u; check(std::memcmp(&corrupt,&expected,sizeof(Ctx))!=0,"FPU guard failed"); ++guards;
        for (auto offset : {0xdf98u,0x13dbe0u}) {
            memory.ram()[offset]^=1u; check(std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size())!=0,"RAM guard failed");
            memory.ram()[offset]^=1u; ++guards;
        }
        auto corrupt_calls=calls; corrupt_calls.pop_back(); check(!same_calls(corrupt_calls,expected_calls),"call-list guard failed"); ++guards;
        corrupt_calls=calls; corrupt_calls[0].context.r[15]^=4u; check(!same_calls(corrupt_calls,expected_calls),"callee stack guard failed"); ++guards;
        std::memcpy(memory.ram(),before.data(),before.size());
        accesses.clear(); calls.clear(); memory.journal.clear(); memory.journal_saw_device=false; memory.journaling=true;
        auto instructions=initial;
        dream::devinterp::Options options; options.call_translated=false; options.max_instructions=2000000;
        check(dream::devinterp::run(instructions,memory,initial.pr,options)==dream::devinterp::Stop::Returned,"whole original did not return");
        check(!memory.journal_saw_device,"whole original touched non-RAM; not PASS"); memory.journaling=false;
        const std::uint32_t sites[]={0x8c0c3bcau,0x8c0c3d24u,0x8c0c3e90u,0x8c0c3edcu};
        unsigned site=0; while (site<4 && instructions.pc!=sites[site]) ++site;
        check(site<4,"unexpected instruction return site; do not normalize it"); ++return_sites[site];
        instructions.pc=expected.pc; // Only explicit emitted-vs-instruction PC reporting difference.
        check(!std::memcmp(&instructions,&expected,sizeof(Ctx)),"whole instructions complete Ctx mismatch except explicit RTS PC normalization");
        check(!std::memcmp(memory.ram(),expected_ram.data(),expected_ram.size()),"whole instructions full RAM mismatch");
        ++cases; ++profiles[profile];
    }
    std::printf("PASS RESOURCE_REGS cases=%u guards=%u full_ram_bytes=16777216 excluded_ram_bytes=0 complete_ctx=1 exact_callee_contexts=1 ordered_accesses=all_RAM fpscr=0\n",cases,guards);
    std::printf("PROFILES success=%u null_actor=%u first_allocation_fail=%u second_allocation_fail=%u RTS=%u,%u,%u,%u\n",
        profiles[0],profiles[1],profiles[2],profiles[3],return_sites[0],return_sites[1],return_sites[2],return_sites[3]);
    return 0;
} catch(const std::exception& e) { std::fprintf(stderr,"FAIL RESOURCE_REGS: %s\n",e.what()); return 1; }
