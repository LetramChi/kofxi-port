#include "uni.h"
#include <stdlib.h>

/* Private 32-byte frame plus the two saved dwords, the two temporary
 * pushes of the 0B16D4 call, the cursor alignment rule and the FPSCR.SZ pair
 * store of `fmov fr0,@r8`. Callees stay explicit live-context callbacks. Entry
 * only: the generated unit's internal resume dispatch is not reproduced. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(call_pc,target,ret) do { regs->pr = (ret); regs->pc = (call_pc); \
    calls->invoke(calls->context, (target), fpu); } while (0)

static void ec94_store_fr0(UniExtraFpuRegs *fpu, const UniExtraMemory *memory,
                           uint32_t pc, uint32_t address)
{
    if ((fpu->fpscr & (1u << 20)) != 0u) {
        const uint32_t high = fpu->fr[0], low = fpu->fr[1];
        memory->write32_plain(memory->context, address, high);
        memory->write32_plain(memory->context, address + 4u, low);
    } else W32(pc, address, fpu->fr[0]);
}

/* 0x8C0C53E0 | uni_a029_0c53e0_regs | lifted
 * Alternating spawn, identical to 0x8C0C5238 except for its constants: the
 * animation request is 10+6 and the variant published at +1512 is
 * 0x8C12CC76. It tags u16[+234]=49, drives 0BCA62/0939B0, copies the parent
 * placement word (+220 &63 |0x10000) and the actor byte +140, stores the
 * 08D170 float at +4 and commits through 0C62D6. Frame 32 bytes plus r8/pr. */
uint32_t uni_a029_0c53e0_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C53E0u, fpu);
    regs->r[15] -= 4; W32(0x8c0c53e0u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4; W32(0x8c0c53e2u, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 31u;
    W8(0x8c0c53eau, regs->r[3], regs->r[4]);
    W32(0x8c0c53ecu, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c53eeu, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c53f4u, regs->r[15] + 12u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5406; }
L_8c0c53fe:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 4u;
    regs->cycles += 4u;
    goto L_8c0c540a;
L_8c0c5406:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c540a:
    W32(0x8c0c540au, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c541c; }
L_8c0c5414:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 4u;
    regs->cycles += 4u;
    goto L_8c0c5420;
L_8c0c541c:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c5420:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c5422u, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5434; }
L_8c0c542c:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 4u;
    regs->cycles += 4u;
    goto L_8c0c5438;
L_8c0c5434:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c5438:
    W32(0x8c0c5438u, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c544a; }
L_8c0c5442:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 4u;
    regs->cycles += 4u;
    goto L_8c0c544e;
L_8c0c544a:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c544e:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c5450u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c5454u, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c5458u, regs->r[15], regs->r[0]);
    regs->r[3] = 0u;
    regs->r[15] -= 4; W32(0x8c0c545cu, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4; W32(0x8c0c5462u, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[3];
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 19u; INVOKE(0x8c0c5470u, 0x8c0b16d4u, 0x8c0c5474u);
L_8c0c5474:
    regs->r[15] += 8u;
    W32(0x8c0c5476u, regs->r[15] + 16u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c554a; }
L_8c0c547e:
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c5482u, regs->r[15] + 8u, regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 49u;
    regs->r[0] = 234u;
    W16(0x8c0c548au, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[4] = 49u;
    regs->r[3] = 0x8c0bca62u;
    regs->cycles += 11u; INVOKE(0x8c0c5490u, 0x8c0bca62u, 0x8c0c5494u);
L_8c0c5494:
    regs->r[6] = regs->r[0];
    regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[3] = 156u;
    regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c54a0u, 0x8c0939b0u, 0x8c0c54a4u);
L_8c0c54a4:
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[0] = 31u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[4] += 6u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c54b4u, 0x8c0825e4u, 0x8c0c54b8u);
L_8c0c54b8:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c54c6u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[2] = 0x00010000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c54d2u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc76u;
    regs->r[0] = 1512u;
    W32(0x8c0c54dau, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->cycles += 21u;
    goto L_8c0c550c;
L_8c0c550c:
    regs->r[2] = R32(regs->r[15] + 12u);
    regs->r[0] = 140u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    regs->r[0] = 140u;
    W8(0x8c0c5514u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c551cu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c5524u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 10u;
    W8(0x8c0c552au, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[8] = regs->r[3];
    regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8c08d170u;
    regs->cycles += 28u; INVOKE(0x8c0c5540u, 0x8c08d170u, 0x8c0c5544u);
L_8c0c5544:
    ec94_store_fr0(fpu, memory, 0x8c0c5544u, regs->r[8]);
    regs->cycles += 3u;
    goto L_8c0c5556;
L_8c0c554a:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c5556:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->cycles += 6u; INVOKE(0x8c0c555eu, 0x8c0c62d6u, 0x8c0c5562u);
L_8c0c5562:
    regs->r[0] = R32(regs->r[15] + 16u);
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef INVOKE
