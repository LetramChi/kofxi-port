// Full 082D78 comparison with original SH-4 callees, using a captured RAM image.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct Access { unsigned kind, width; std::uint32_t address; std::uint64_t value; };
static std::vector<Access> original, lifted;
static bool collect_lifted = false;
static std::map<std::uint32_t,unsigned> callees;
static bool lifted_callees=false;
static std::size_t abi_checks=0;
static void access(unsigned kind, unsigned width, std::uint32_t address, std::uint64_t value) {
    if ((address & 0xFFFFFFu) < 0x110000u) return; // Code/pools and private ABI stack.
    (collect_lifted ? lifted : original).push_back({kind,width,address,value});
}
extern "C" void hal_mem_trace_read(std::uint8_t w,std::uint32_t a,std::uint32_t v) { access(1,w/8u,a,v); }
extern "C" void hal_mem_trace_write(std::uint8_t w,std::uint32_t a,std::uint32_t v) { access(2,w/8u,a,v); }
static std::vector<unsigned char> load(const std::string& path) {
    std::ifstream file(path,std::ios::binary);
    if (!file) throw std::runtime_error("cannot read "+path);
    return {std::istreambuf_iterator<char>(file),{}};
}
static void seed_abi_probe(dream::sh4::Ctx& c) {
    c.gbr=0x8C001000u;
    for (unsigned i=0;i<8;++i) c.r[i]=0xA5000000u+i*0x01010101u;
    for (unsigned i=0;i<7;++i) c.r[8+i]=0xD00D0000u+i*0x10101u;
    for (unsigned i=0;i<8;++i) c.r_bank[i]=0xB00B0000u+i*0x10101u;
    for (unsigned i=0;i<16;++i) {
        const std::uint32_t fr=0x3F000000u+i*0x1000u;
        const std::uint32_t xf=0xBF000000u+i*0x1000u;
        std::memcpy(&c.fr[i],&fr,sizeof(fr));
        std::memcpy(&c.xf[i],&xf,sizeof(xf));
    }
    c.fpul=0x41200000u;
    c.fpscr=0;
    c.mach=0x13579BDFu;
    c.macl=0x2468ACE0u;
}
static void check_abi_outputs(const dream::sh4::Ctx& c,std::uint32_t fn,std::uint32_t sp) {
    if (c.r[15]!=sp || c.pr!=0x8C00F000u || c.gbr!=0x8C001000u)
        throw std::runtime_error("ABI-preserved SP/PR/GBR changed at "+std::to_string(fn));
    for (unsigned i=0;i<7;++i)
        if (c.r[8+i]!=0xD00D0000u+i*0x10101u)
            throw std::runtime_error("ABI-preserved GPR changed at "+std::to_string(fn));
    for (unsigned i=0;i<8;++i)
        if (c.r_bank[i]!=0xB00B0000u+i*0x10101u)
            throw std::runtime_error("inactive GPR bank changed at "+std::to_string(fn));
    if (c.fpul!=0x41200000u || c.fpscr!=0)
        throw std::runtime_error("unexpected FPUL/FPSCR change at "+std::to_string(fn));
    for (unsigned i=0;i<16;++i) {
        std::uint32_t fr=0,xf=0;
        std::memcpy(&fr,&c.fr[i],sizeof(fr));
        std::memcpy(&xf,&c.xf[i],sizeof(xf));
        if (fr!=0x3F000000u+i*0x1000u || xf!=0xBF000000u+i*0x1000u)
            throw std::runtime_error("unexpected FR/XF change at "+std::to_string(fn));
    }
    ++abi_checks;
}
static dream::sh4::Ctx execute(dream::mem::DcMemory& m,std::uint32_t fn,
                               const std::vector<std::uint32_t>& args,std::uint32_t sp) {
    dream::sh4::Ctx c{}; c.pc=fn; c.pr=0x8C00F000u; c.r[15]=sp; c.next_event=~0ull;
    seed_abi_probe(c);
    for (std::size_t i=0;i<args.size();++i) {
        if (i<4) c.r[4+i]=args[i];
        else { const auto value=args[i]; std::memcpy(m.ram()+(sp&0xFFFFFFu)+(i-4)*4,&value,4); }
    }
    dream::devinterp::Options opt; opt.call_translated=false; opt.max_instructions=100000;
    if (dream::devinterp::run(c,m,c.pr,opt)!=dream::devinterp::Stop::Returned)
        throw std::runtime_error("original did not return");
    check_abi_outputs(c,fn,sp);
    return c;
}
// The combined UNI object also contains Sec4 callers. Keep their unresolved
// dependencies explicit: this verifier only exercises the animation closure.
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("Sec4 callee 8C079A54 outside animation verification");
}
static std::uint32_t invoke(void* context,std::uint32_t fn,unsigned count,
                            std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d) {
    ++callees[fn];
    if (lifted_callees) {
        std::uint32_t result;
        if (!uni_animation_invoke_known(fn,a,b,c,d,&result))
            throw std::runtime_error("callee not yet recovered in C");
        return result;
    }
    std::vector<std::uint32_t> args{a,b,c,d};
    if (count>4) throw std::runtime_error("unexpected ABI argument count");
    args.resize(count);
    return execute(*static_cast<dream::mem::DcMemory*>(context),fn,args,0x8C00D000u).r[0];
}
static int run_verifier(int argc,char** argv) {
    if (argc<4) { std::fprintf(stderr,"usage: verify_uni_animation capture.ram probe_dir sec10_record_offset...\n"); return 2; }
    auto snapshot=load(argv[1]),section=load(std::string(argv[2])+"/sec10.bin");
    if (snapshot.size()!=dream::mem::DcMemory::kRamSize) throw std::runtime_error("expected full RAM snapshot");
    const auto found=std::search(snapshot.begin(),snapshot.end(),section.begin(),section.end());
    if (section.empty() || found==snapshot.end()) throw std::runtime_error("Sec10 is not byte-identical in RAM");
    const auto section10=0x8C000000u+static_cast<std::uint32_t>(found-snapshot.begin());
    dream::mem::DcMemory m; hal_mem_set_ram(m.ram());
    std::memcpy(m.ram(),snapshot.data(),snapshot.size());
    std::uint32_t object=0;
    for (unsigned i=0;i<12;++i) {
        const auto candidate=m.read32(0x8C217FD0u+i*4);
        if ((candidate>>24)!=0x8Cu || (candidate&0xFFFFFFu)>0xFFFFFFu-0x600u) continue;
        if (m.read8(candidate+0xEAu)==0 && (m.read32(candidate+0xDCu)&0x3Fu)==0) { object=candidate; break; }
    }
    if (!object) throw std::runtime_error("Ash primary actor not found");
    UniAnimationCalls calls{invoke,&m};
    m.on_ram_read=[](std::uint32_t a,std::uint64_t v,unsigned w) { access(1,w,a,v); };
    m.watch_lo=0x0C000000u; m.watch_hi=0x0D000000u;
    m.on_watch_write=[](std::uint32_t a,std::uint32_t v,unsigned w) { access(2,w,a,v); };
    struct Fixture { std::uint32_t offset; int seed; int mode=-1; int opcode=-1; int callback_slot=-1; int operand=-1; bool boundary=false; };
    std::vector<Fixture> fixtures;
    const std::uint32_t sec10_targets[] = {0x8C084E7Cu,0x8C084E96u,0x8C084EF0u,
        0x8C085000u,0x8C085160u,0x8C0852A2u,0x8C084F4Au,0x8C08506Cu,
        0x8C085234u,0x8C0853D6u,0x8C084FA4u,0x8C0850D0u,0x8C08544Cu};
    bool record_modes=false, matrix_mode=false;
    for (int arg=3;arg<argc;++arg) {
        if (std::string(argv[arg])=="--record-modes") { record_modes=true; continue; }
        if (std::string(argv[arg])=="--lifted-callees") { lifted_callees=true; continue; }
        if (std::string(argv[arg])=="--matrix") {
            matrix_mode=true;
            if (section.size()<512) throw std::runtime_error("Sec10 too small for fixture");
            for (int seed=0;seed<256;++seed) {
                fixtures.push_back({static_cast<std::uint32_t>(section.size()-512),seed});
                for (int opcode=0;opcode<16;++opcode)
                    fixtures.push_back({static_cast<std::uint32_t>(section.size()-512),seed,-1,opcode});
            }
            // Exercise every opcode in each of the three independently active
            // descriptor slots. The previous matrix varied the opcode only in
            // slot zero, leaving slots one and two on callback zero.
            for (int seed=0;seed<16;++seed)
                for (int slot=0;slot<3;++slot)
                    for (int opcode=0;opcode<16;++opcode)
                        fixtures.push_back({static_cast<std::uint32_t>(section.size()-512),seed,-1,opcode,slot});
            // Sweep the full 10-bit coordinate domain used by descriptors and
            // hitboxes. A coprime permutation puts every encoded value on both
            // axes without requiring a million x/y pairs.
            for (int operand=0;operand<1024;++operand)
                fixtures.push_back({static_cast<std::uint32_t>(section.size()-512),operand&255,-1,-1,-1,operand});
            // Probe cursor behavior across the declared Sec10 end. The original
            // reader uses guest RAM addresses without a section-length check, so
            // place complete synthetic streams at each of the last 16 byte
            // positions. This crosses byte/word alignment and each callback index.
            for (int back=0;back<16;++back)
                for (int seed=0;seed<16;++seed)
                    for (int opcode=0;opcode<16;++opcode)
                        fixtures.push_back({static_cast<std::uint32_t>(section.size()-1-back),seed,-1,opcode,-1,-1,true});
        } else fixtures.push_back({static_cast<std::uint32_t>(std::stoul(argv[arg],nullptr,0)),-1});
    }
    if (record_modes) {
        const auto records=fixtures;
        for (const auto& record : records) if (record.seed<0)
            for (int mode=0;mode<5;++mode) fixtures.push_back({record.offset,-1,mode});
    }
    for (const auto& fixture : fixtures) {
        const auto offset=fixture.offset;
        if (offset>=section.size()) throw std::runtime_error("record outside Sec10");
        std::memcpy(m.ram(),snapshot.data(),snapshot.size());
        if (fixture.seed>=0) {
            const auto seed=static_cast<unsigned>(fixture.seed);
            auto active=(seed>>6)&3u;
            if (fixture.callback_slot==1) active |= 1u;
            if (fixture.callback_slot==2) active |= 2u;
            const auto box_mask=seed&63u;
            const auto xflags=((seed>>4)&3u)<<14;
            std::vector<unsigned char> record={3,static_cast<unsigned char>(((seed>>3)&7u)<<5),
                static_cast<unsigned char>((seed&7u)|((seed&8u)?8u:0u)|((seed&16u)?0x80u:0u)),
                0x55,0xDD,static_cast<unsigned char>(seed),0xAA,static_cast<unsigned char>(seed),
                static_cast<unsigned char>(box_mask),static_cast<unsigned char>(~seed),
                static_cast<unsigned char>(((active&1u)?0x10u:0u)|((active&2u)?0x20u:0u)|((seed&1u)?0xC0u:0u)),
                static_cast<unsigned char>(seed)};
            const auto word=[&](unsigned v) { record.push_back(static_cast<unsigned char>(v));record.push_back(static_cast<unsigned char>(v>>8)); };
            for (unsigned index=0;index<3;++index) {
                if (index==1 && !(active&1u)) continue;
                if (index==2 && !(active&2u)) continue;
                const unsigned x_operand=fixture.operand>=0 ? static_cast<unsigned>(fixture.operand)
                    : ((seed&1u)?0x200u:0x1FFu);
                const unsigned y_operand=fixture.operand>=0
                    ? (static_cast<unsigned>(fixture.operand)*37u+103u)&0x3FFu
                    : ((seed&2u)?0x3FFu:0x200u);
                word(0xFC00u|x_operand);
                word(y_operand);
                const auto opcode=fixture.opcode>=0 &&
                    (fixture.callback_slot<0 ? index==0 : index==static_cast<unsigned>(fixture.callback_slot))
                    ? static_cast<unsigned>(fixture.opcode) : 0u;
                word((opcode<<12)|0x03FFu); // Preserve the snapshot's real 26-entry callback table.
            }
            word(xflags); // Extra callbacks type zero; extended queues below.
            for (unsigned index=0;index<6;++index) if (box_mask&(1u<<index)) {
                if (fixture.operand<0) {
                    word(0xFFFFu);word(0x80FFu);word(0x0102u);
                } else {
                    const auto box=static_cast<unsigned>(fixture.operand);
                    word((box+index*173u)&0xFFFFu);
                    word(((box&0xFFu)<<8)|((box*37u+index)&0xFFu));
                    word((box*13u+index*257u)&0xFFFFu);
                }
            }
            if (xflags&0x4000u) {
                const auto operand=fixture.operand>=0 ? static_cast<unsigned>(fixture.operand) : 0x80FFu;
                word(operand);word(0xE000u);word((operand*37u)&0xFFFFu);word(0x4000u);
            }
            if (xflags&0x8000u) {
                const auto operand=fixture.operand>=0 ? static_cast<unsigned>(fixture.operand) : 0xFFFFu;
                word(operand);word(0x8000u);word((operand*13u)&0x7FFFu);word(0x7FFFu);
            }
            std::memcpy(m.ram()+((section10+offset)&0xFFFFFFu),record.data(),record.size());
            const std::uint32_t modes[]={0,0x180u,0x4800u,0x4980u,0xFFFFFFFFu};
            const auto mode=modes[seed%5];
            std::memcpy(m.ram()+(object&0xFFFFFFu)+0x270u,&mode,4);
            const auto object_flags=(seed&1u)?0x4000u:0u;
            std::memcpy(m.ram()+(object&0xFFFFFFu)+0x498u,&object_flags,4);
            if (seed&2u) {
                const auto row=m.ram()[0x35B058u];
                std::memset(m.ram()+0x35B21Cu+row*0x98u,0,4); // Real getter returns NULL; exercise body fallback.
            }
        }
        if (fixture.mode>=0) {
            const std::uint32_t modes[]={0,0x180u,0x4800u,0x4980u,0xFFFFFFFFu};
            const auto mode=modes[fixture.mode];
            std::memcpy(m.ram()+(object&0xFFFFFFu)+0x270u,&mode,4);
        }
        // The seven arguments were captured in decoder_args for these Ash boots.
        std::memcpy(m.ram()+(object&0xFFFFFFu)+0x268u,&offset,4);
        std::vector<unsigned char> before(m.ram(),m.ram()+snapshot.size());
        original.clear(); lifted.clear(); collect_lifted=false;
        const auto c=execute(m,0x8C082D78u,{object+0x268u,section10,object+0x29Cu,object,
                             object+0x314u,0x8C1906A0u,object},0x8C00E000u);
        std::vector<unsigned char> after(m.ram(),m.ram()+snapshot.size());
        std::memcpy(m.ram(),before.data(),before.size()); collect_lifted=true;
        const auto result=uni_decode_animation(object+0x268u,section10,object+0x29Cu,object,
                             object+0x314u,0x8C1906A0u,object,&calls);
        if (result!=c.r[0]) throw std::runtime_error("return mismatch");
        const auto count=std::min(original.size(),lifted.size());
        for (std::size_t i=0;i<count;++i) {
            const auto& a=original[i];const auto& b=lifted[i];
            if (a.kind!=b.kind || a.width!=b.width || a.address!=b.address || a.value!=b.value) {
                std::fprintf(stderr,"offset=%u access=%zu original=%u/%u %08x %llx C=%u/%u %08x %llx\n",offset,i,
                    a.kind,a.width,a.address,(unsigned long long)a.value,b.kind,b.width,b.address,(unsigned long long)b.value);
                for (std::size_t j=i>4 ? i-4 : 0;j<std::min(i+8,count);++j) {
                    const auto& x=original[j]; const auto& y=lifted[j];
                    std::fprintf(stderr,"  %zu SH4 %u/%u %08x %llx C %u/%u %08x %llx\n",j,
                        x.kind,x.width,x.address,(unsigned long long)x.value,y.kind,y.width,y.address,(unsigned long long)y.value);
                }
                return 1;
            }
        }
        if (original.size()!=lifted.size()) { std::fprintf(stderr,"access count %zu != %zu\n",original.size(),lifted.size()); return 1; }
        for (std::size_t i=0;i<after.size();++i) {
            if (i>=0xC000u && i<0xF000u) continue; // Private original/bridge stack.
            if (after[i]!=m.ram()[i]) { std::fprintf(stderr,"RAM mismatch at %08x\n",0x8C000000u+static_cast<unsigned>(i)); return 1; }
        }
        std::printf("PASS record=%u mode=%d accesses=%zu; return, interleaved reads/writes and all external RAM\n",offset,fixture.mode,original.size());
    }
    unsigned dispatched_sec10=0;
    unsigned boundary_cases=0;
    for (const auto& fixture : fixtures) if (fixture.boundary) ++boundary_cases;
    for (const auto target : sec10_targets) {
        const auto callee=callees.find(target);
        const auto count=callee==callees.end() ? 0u : callee->second;
        std::printf("CALLEE %08x calls=%u\n",target,count);
        if (count) ++dispatched_sec10;
    }
    for (const auto& [target,count] : callees)
        if (std::find(std::begin(sec10_targets),std::end(sec10_targets),target)==std::end(sec10_targets))
            std::printf("CALLEE %08x calls=%u\n",target,count);
    if (matrix_mode && dispatched_sec10!=std::size(sec10_targets))
        throw std::runtime_error("Sec10 animation dispatch did not reach all 13 recovered handlers");
    std::printf("SEC10_DISPATCH_%s targets=%u table_slots=%u\n",
        dispatched_sec10==std::size(sec10_targets) ? "PASS" : "PARTIAL",
        dispatched_sec10,matrix_mode ? 16u : 0u);
    std::printf("SEC10_CURSOR_BOUNDARY_PASS cases=%u start=section_end_minus_1 behavior=guest_ram_contiguous\n",boundary_cases);
    std::printf("ABI_STATE_PASS cases=%zu preserved=SP,PR,GBR,r8-r14,r_bank,FPUL,FPSCR,FR/XF\n",abi_checks);
    std::printf("PASS total=%zu cases (captured records plus synthetic matrix when requested)\n",fixtures.size());
    std::printf("RESULT PASS cases=%zu skipped=0\n",fixtures.size());
    return 0;
}

int main(int argc,char** argv) {
    try {
        const int result=run_verifier(argc,argv);
        if (result!=0) std::fprintf(stderr,"RESULT FAIL code=%d\n",result);
        return result;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"RESULT FAIL: %s\n",error.what());
        return 2;
    }
}
