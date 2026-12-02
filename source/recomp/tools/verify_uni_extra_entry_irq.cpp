#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>
#include "fixtures/uni_relative_original.inc"
#include "fixtures/uni_aux_fpu_original.inc"
#include "uni_extra_e_original.inc"
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { std::abort(); }

struct Poll {
    std::uint32_t pc, sp, sr;
    std::uint64_t cycles;
    bool operator==(const Poll&) const = default;
};
struct Audit final : dream::sh4::Hooks {
    dream::System& system;
    std::vector<Poll> polls;
    unsigned rtes = 0;
    explicit Audit(dream::System& s) : system(s) {}
    void on_poll(dream::sh4::Ctx& c, dream::Memory& m) override {
        polls.push_back({c.pc, c.r[15], dream::sh4::read_sr(c), c.cycles});
        system.on_poll(c, m);
    }
    void on_rte(dream::sh4::Ctx& c, dream::Memory& m) override {
        ++rtes;
        system.intc.set_pending(dream::sh4::Irq::Tmu0, false);
        system.on_rte(c, m);
    }
    void on_trapa(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { throw std::runtime_error("unexpected trap"); }
    void on_untranslated(dream::sh4::Ctx&, dream::Memory&, std::uint32_t) override { throw std::runtime_error("unexpected untranslated call"); }
    bool in_exception_frame() const noexcept override { return system.in_exception_frame(); }
};
struct Result {
    dream::sh4::Ctx ctx;
    std::vector<Poll> polls;
    std::vector<std::uint8_t> ram;
    std::uint64_t irqs;
    unsigned rtes;
    bool pending;
    std::uint32_t intevt;
    std::vector<std::uint64_t> guest_calls;
};
struct LateIrqTarget {const char* option;std::uint32_t entry,rts;unsigned words;dream::sh4::GuestFn adapter;};
#define LATE(o,a,r,w,f) {o,a,r,w,+[](dream::sh4::Ctx& c,dream::Memory& m){kofxi::call_extra_body<a,f>(c,m);}}
static const LateIrqTarget late_targets[]={
 LATE("--flag8",0x8c083d80u,0x8c083e04u,1,uni_extra_flag8_channel16_regs),
 LATE("--right8",0x8c083e0eu,0x8c083e9au,1,uni_extra_shift_right8_channel16_regs),
 LATE("--flag16pair",0x8c083ea4u,0x8c083f5au,2,uni_extra_flag16_pair16_regs),
 LATE("--flag16triple",0x8c083f64u,0x8c08402eu,3,uni_extra_flag16_triplet16_regs),
 LATE("--auxnoop",0x8c084c14u,0x8c084c24u,0,uni_extra_aux_noop_regs),
  {"--auxfloat",0x8c084c2eu,0x8c084c7cu,0,kofxi::call_extra_aux_reset_float1},
  {"--operandfloat",0x8c084c86u,0x8c084cf6u,1,kofxi::call_extra_aux_operand_float},
  {"--a029-leaf",0x8c079230u,0x8c079292u,0,kofxi::call_a029_079230},
 LATE("--auxpair",0x8c084d02u,0x8c084d5cu,2,uni_extra_aux_pair_scaled4_regs)
};
#undef LATE
static void prepare_a029_leaf(dream::Memory& memory, std::uint32_t mode) {
    memory.write8(0x8c900681u, mode ? 8u : 0u);
    memory.write32(0x8c900670u, mode == 1u ? 0u : 32u);
    memory.write32(0x8c900600u, mode == 0xffffff02u ? 0x8c900100u : 0u);
    memory.write8(0x8c900101u, 0x80u);
}
int main(int argc, char** argv) try {
    const LateIrqTarget* late=nullptr;
    if(argc==3)for(const auto& t:late_targets)if(std::strcmp(argv[2],t.option)==0)late=&t;
    if (argc != 2 && !(argc == 3 && (late || std::strcmp(argv[2], "--reset") == 0 || std::strcmp(argv[2], "--pair") == 0 || std::strcmp(argv[2], "--scale256") == 0 || std::strcmp(argv[2], "--raw") == 0 || std::strcmp(argv[2], "--flag4") == 0 || std::strcmp(argv[2], "--relative") == 0)))
        throw std::runtime_error("usage: verifier <fmem1.dec> [--reset|--pair|--scale256|--raw|--flag4|--relative|--operandfloat|late-extra option]");
    const bool relative = argc == 3 && std::strcmp(argv[2], "--relative") == 0;
    const bool reset = argc == 3 && std::strcmp(argv[2], "--reset") == 0;
    const bool pair = argc == 3 && std::strcmp(argv[2], "--pair") == 0;
    const bool scale256 = argc == 3 && std::strcmp(argv[2], "--scale256") == 0;
    const bool raw = argc == 3 && std::strcmp(argv[2], "--raw") == 0;
    const bool flag4 = argc == 3 && std::strcmp(argv[2], "--flag4") == 0;
    const std::uint32_t entry = late ? late->entry : relative ? 0x8C083C20u : raw ? 0x8C0839E8u : flag4 ? 0x8C083CF2u : scale256 ? 0x8C083A70u : pair ? 0x8C083AFCu : reset ? 0x8C083966u : 0x8C083B9Cu;
    const std::uint32_t rts = late ? late->rts : relative ? 0x8C083CE4u : raw ? 0x8C083A66u : flag4 ? 0x8C083D76u : scale256 ? 0x8C083AF2u : pair ? 0x8C083B92u : reset ? 0x8C0839DEu : 0x8C083C16u;
    std::printf("Target: %s\n", late ? late->option : relative ? "nibble 6 relative" : raw ? "nibble 2 raw16" : flag4 ? "nibble 7 flag4" : scale256 ? "nibble 3 scaled256" : pair ? "nibble 4 scaled pair16" : reset ? "nibble 1 reset" : "nibble 5 scaled16");
    std::ifstream file(argv[1], std::ios::binary);
    std::vector<char> image(std::istreambuf_iterator<char>(file), {});
    if (image.size() < 0xC0000 || image.size() > dream::mem::DcMemory::kRamSize - 0xFF00u)
        throw std::runtime_error("invalid image");
    unsigned cases = 0, delivered = 0;
    const bool operand_float=late && late->entry==0x8c084c86u;
    const bool fpu_aux=late && (late->entry==0x8c084c2eu || operand_float);
    for(unsigned fpu_flags=0;fpu_flags<(fpu_aux?16u:1u);++fpu_flags)
    for (std::uint32_t mode : {0u, 1u, 2u, 0xFFFFFF02u})
    for (unsigned priority : {0u, 7u, 15u})
    for (unsigned mask : {0u, 7u, 15u})
    for (bool blocked : {false, true})
    for (bool pending : {false, true})
    for (unsigned due : {0u, 1u, 2u}) {
        if (!relative && !operand_float && due == 2u) continue;
        auto run = [&](bool adapted) {
            dream::System system;
            system.interpret_all = true;
            auto& memory = system.memory;
            std::memcpy(memory.ram() + 0xFF00u, image.data(), image.size());
            memory.write16(0x8C900400u, 0x8000u);
            if (pair || relative || (late && late->words >= 2)) memory.write16(0x8C900402u, 0x7FFFu);
            if (late && late->words == 3) memory.write16(0x8C900404u, 0xFFFFu);
            if (entry == 0x8c079230u) prepare_a029_leaf(memory, mode);
            memory.write16(0x8C800600u, 0x002Bu); // RTE with NOP delay slot
            memory.write16(0x8C800602u, 0x0009u);
            system.intc.ipra = static_cast<std::uint16_t>(priority << 12);
            system.intc.set_pending(dream::sh4::Irq::Tmu0, pending);
            auto& c = system.ctx;
            c = {};
            for (unsigned i = 0; i != 16; ++i) {
                c.r[i] = 0x12345678u + i * 0x11111111u;
                c.fr[i] = static_cast<float>(i + 1) * .25f;
                c.xf[i] = -static_cast<float>(i + 1) * .5f;
            }
            for (unsigned i = 0; i != 8; ++i) c.r_bank[i] = 0xA55A0000u + i;
            c.pc = entry; c.pr = 0x8C00F000u;
            c.r[15] = 0x8C901000u; c.r[4] = 0x8C900400u;
            c.r[5] = 0x8C900800u; c.r[6] = mode;
            c.vbr = 0x8C800000u;
            c.sr = (mask << 4) | (blocked ? dream::sh4::SR_BL : 0u);
            c.cycles = due ? 32u : (1ull << 33) + 32u;
            // Stage 2 expires after the handler entry but before its helper.
            c.next_event = due == 1u ? 0u : due == 2u ? 33u : ~0ull;
            c.fpul = 0xA55A1234u;
            c.fpscr=((fpu_flags&1)?dream::sh4::FPSCR_PR:0)|((fpu_flags&2)?dream::sh4::FPSCR_SZ:0)|((fpu_flags&4)?dream::sh4::FPSCR_FR:0)|((fpu_flags&8)?1u:0u);
            Audit audit(system);
            std::vector<std::uint64_t> guest_calls;
            dream::sh4::guest_call_hook = [&](auto& x, auto&, auto target) {
                guest_calls.insert(guest_calls.end(),{target,x.pc,x.pr,x.r[15],x.r[4],x.r[5],x.r[6],x.cycles});
            };
            dream::sh4::set_hooks(&audit);
            try {
                if (adapted) {
                    if (late) late->adapter(c, memory);
                    else if (relative) kofxi::call_extra_scaled_pair_relative(c, memory);
                    else if (raw) kofxi::call_extra_raw_channel16(c, memory);
                    else if (flag4) kofxi::call_extra_flag4_channel16(c, memory);
                    else if (scale256) kofxi::call_extra_scaled_channel256(c, memory);
                    else if (pair) kofxi::call_extra_scaled_pair16(c, memory);
                    else if (reset) kofxi::call_extra_reset_channel(c, memory);
                    else kofxi::call_extra_scaled_channel16(c, memory);
                }
                else {
                    if (operand_float) extra_e_original::fn_8c084c86(c, memory);
                    else if (fpu_aux) aux_fpu_original::fn_8c084c2e(c, memory);
                    else if (relative) relative_original::fn_8c083c20(c, memory);
                    else {
                    dream::devinterp::Options options;
                    options.call_translated = false; options.max_instructions = 200u;
                    if (dream::devinterp::run(c, memory, c.pr, options) != dream::devinterp::Stop::Returned)
                        throw std::runtime_error("original did not return");
                    if (c.pc != rts) throw std::runtime_error("unexpected original RTS PC");
                    }
                }
            } catch (...) { dream::sh4::set_hooks(nullptr); dream::sh4::guest_call_hook = {}; throw; }
            dream::sh4::set_hooks(nullptr);
            dream::sh4::guest_call_hook = {};
            auto result = c;
            // Interpreter retains RTS site; emitted/adapter return PC is not
            // an architectural boundary. Entry poll PCs are compared exactly.
            result.pc = 0;
            return Result{result, audit.polls, {memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize},
                          system.interrupts_delivered, audit.rtes,
                          system.intc.pending(dream::sh4::Irq::Tmu0), memory.intevt, guest_calls};
        };
        const auto original = run(false), adapted = run(true);
        const bool active = operand_float || (mode & 255u) == 1u || (mode & 255u) == 2u;
        const bool should_deliver = (due == 1u || (due == 2u && active)) && pending && !blocked && priority > mask;
        if (original.irqs != static_cast<unsigned>(should_deliver) || original.rtes != original.irqs ||
            adapted.irqs != original.irqs || adapted.rtes != original.rtes ||
            adapted.pending != original.pending || adapted.intevt != original.intevt ||
            adapted.polls != original.polls || adapted.guest_calls != original.guest_calls || std::memcmp(&adapted.ctx, &original.ctx, sizeof(original.ctx)) ||
            adapted.ram != original.ram) {
            std::fprintf(stderr, "mode=%08x priority=%u mask=%u BL=%u pending=%u due=%u IRQ=%llu/%llu\n",
                         mode, priority, mask, blocked, pending, due,
                         static_cast<unsigned long long>(original.irqs), static_cast<unsigned long long>(adapted.irqs));
            for (const auto& p : original.polls) std::fprintf(stderr,"original poll pc=%08x sp=%08x sr=%08x cycles=%llu\n",p.pc,p.sp,p.sr,static_cast<unsigned long long>(p.cycles));
            for (const auto& p : adapted.polls) std::fprintf(stderr,"adapted poll pc=%08x sp=%08x sr=%08x cycles=%llu\n",p.pc,p.sp,p.sr,static_cast<unsigned long long>(p.cycles));
            auto* a=reinterpret_cast<const unsigned char*>(&original.ctx);
            auto* b=reinterpret_cast<const unsigned char*>(&adapted.ctx);
            for(unsigned i=0;i<sizeof(original.ctx);++i)if(a[i]!=b[i])std::fprintf(stderr,"Ctx byte %u: %02x/%02x\n",i,a[i],b[i]);
            throw std::runtime_error("entry IRQ differential mismatch");
        }
        delivered += static_cast<unsigned>(original.irqs);
        ++cases;
    }
    for (std::uint32_t mode : {0u, 1u, 2u, 0xFFFFFF02u}) {
        auto run = [&](bool adapted) {
            dream::mem::DcMemory memory;
            std::memcpy(memory.ram() + 0xFF00u, image.data(), image.size());
            memory.write16(0x8C900400u, 0x8000u);
            if (pair || relative || (late && late->words >= 2)) memory.write16(0x8C900402u, 0x7FFFu);
            if (late && late->words == 3) memory.write16(0x8C900404u, 0xFFFFu);
            if (entry == 0x8c079230u) prepare_a029_leaf(memory, mode);
            dream::sh4::Ctx c{};
            c.pc = entry; c.pr = 0x8C00F000u; c.next_event = ~0ull;
            c.r[15] = 0x8C901000u; c.r[4] = 0x8C900400u; c.r[5] = 0x8C900800u; c.r[6] = mode;
            constexpr std::uint32_t redirected = 0x8C00F100u;
            memory.on_ram_read = [&](auto address, auto, unsigned) {
                if (address == (reset ? 0x8C900FF7u : 0x8C900400u)) {
                    if (operand_float) memory.write32(0x8C900FFCu, redirected);
                    else if (relative) memory.write32(0x8C900FF8u, redirected);
                    else c.pr = redirected;
                }
            };
            if (late && late->words == 0) {
                memory.watch_lo=0x0c900000u; memory.watch_hi=0x0c902000u;
                memory.on_watch_write=[&](auto address,auto,unsigned){
                    if ((address & 0x1fffffffu) == 0x0c900ffcu) c.pr=redirected;
                };
            }
            bool transferred = false;
            if (adapted) {
                try {
                    if (late) late->adapter(c, memory);
                    else if (relative) kofxi::call_extra_scaled_pair_relative(c, memory);
                    else if (raw) kofxi::call_extra_raw_channel16(c, memory);
                    else if (flag4) kofxi::call_extra_flag4_channel16(c, memory);
                    else if (scale256) kofxi::call_extra_scaled_channel256(c, memory);
                    else if (pair) kofxi::call_extra_scaled_pair16(c, memory);
                    else if (reset) kofxi::call_extra_reset_channel(c, memory);
                    else kofxi::call_extra_scaled_channel16(c, memory);
                }
                catch (const dream::sh4::NonLocalReturn& jump) {
                    if (jump.pc != redirected || c.pc != redirected) throw std::runtime_error("wrong nonlocal target");
                    transferred = true;
                }
                if (!transferred) throw std::runtime_error("adapter lost nonlocal return");
            } else {
                if (operand_float) {
                    try { extra_e_original::fn_8c084c86(c, memory); }
                    catch (const dream::sh4::NonLocalReturn& jump) {
                        if (jump.pc != redirected || c.pc != redirected) throw std::runtime_error("original E nonlocal target mismatch");
                        transferred = true;
                    }
                    if (!transferred) throw std::runtime_error("original E lost nonlocal return");
                } else {
                    dream::devinterp::Options options;
                    options.call_translated = false; options.max_instructions = 200;
                    if (dream::devinterp::run(c, memory, redirected, options) != dream::devinterp::Stop::Returned ||
                        c.pc != rts || c.pr != redirected)
                        throw std::runtime_error("original nonlocal route failed");
                }
            }
            c.pc = 0; // Return representations checked explicitly above.
            return Result{c, {}, {memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize}, 0, 0, false, 0};
        };
        const auto original = run(false), adapted = run(true);
        if (std::memcmp(&original.ctx, &adapted.ctx, sizeof(original.ctx)) || original.ram != adapted.ram)
            throw std::runtime_error("nonlocal return state mismatch");
    }
    if(relative || operand_float)for(std::uint32_t mode:{1u,2u}){
        auto run=[&](bool adapted){
            dream::mem::DcMemory memory;std::memcpy(memory.ram()+0xff00,image.data(),image.size());
            memory.write16(0x8c900400,0x8000);memory.write16(0x8c900402,0xffff);
            dream::sh4::Ctx c{};c.pc=entry;c.pr=0x8c00f000;c.next_event=~0ull;
            c.r[15]=0x8c901000;c.r[4]=0x8c900400;c.r[5]=0x8c900800;c.r[6]=mode;
            constexpr std::uint32_t redirect=0x8c00f100;
            // E/helper fast reads can bypass observers. Its tagged word store
            // is always observable, even with fast RAM enabled.
            if (operand_float) {
                memory.watch_lo=0x0c900000u; memory.watch_hi=0x0c902000u;
                memory.on_watch_write=[&](auto,auto,unsigned){
                    if(memory.write_instruction_pc==0x8c095116u)c.pr=redirect;
                };
            } else memory.on_ram_read=[&](auto a,auto,unsigned){if(a==0x8c900fe4u)c.pr=redirect;};
            bool transferred=false;
            try{
                if(operand_float) {
                    if(adapted)kofxi::call_extra_aux_operand_float(c,memory);
                    else extra_e_original::fn_8c084c86(c,memory);
                } else if(adapted)kofxi::call_extra_scaled_pair_relative(c,memory);
                else relative_original::fn_8c083c20(c,memory);
            }catch(const dream::sh4::NonLocalReturn& jump){
                if(jump.pc!=redirect||c.pc!=redirect)throw std::runtime_error("nested nonlocal target mismatch");
                transferred=true;
            }
            if(!transferred)throw std::runtime_error("nested helper lost nonlocal transfer");
            c.pc=0;
            return Result{c,{}, {memory.ram(),memory.ram()+dream::mem::DcMemory::kRamSize},0,0,false,0};
        };
        auto original=run(false),adapted=run(true);
        if(std::memcmp(&original.ctx,&adapted.ctx,sizeof(original.ctx))||original.ram!=adapted.ram)throw std::runtime_error("nested helper nonlocal state mismatch");
    }
    if(relative || operand_float)std::puts("PASS: 2 nested-helper observer PR changes preserve nonlocal transfer, context and full RAM against original emitted bodies");
    std::printf("PASS: %u cases, %u real TMU IRQ/RTE deliveries per route; poll contexts, Ctx except return-site PC, 16 MiB RAM, pending/INTEVT; also 64-bit guest clocks without due event\n", cases, delivered);
    std::puts("PASS: 4 observer-induced PR changes preserve nonlocal target, context and full RAM");
} catch (const std::exception& error) {
    dream::sh4::set_hooks(nullptr);
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
