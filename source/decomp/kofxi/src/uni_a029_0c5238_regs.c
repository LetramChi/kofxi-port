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

/* 0x8C0C5238 | uni_a029_0c5238_regs | lifted
 * Alternating spawn: after 0B16D4 the body tags the node with u16[+234]=49,
 * fills the 0x8C12AFEC slot through 0BCA62/0939B0, requests animation 10+4,
 * copies the parent placement word (+220 clamped to 63, then |0x10000),
 * publishes variant 0x8C12CC74 and the parent actor byte +140, stores the
 * 08D170 placement float at +4 and commits the cursor position with 0C62D6.
 * The sixth 0B16D4 argument is the literal zero this body pushes, unlike the
 * simple spawn that forwards the descriptor. Frame 32 bytes plus r8/pr. */
uint32_t uni_a029_0c5238_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C5238u, fpu);
    regs->r[15] -= 4; W32(0x8c0c5238u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4; W32(0x8c0c523au, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 31u;
    W8(0x8c0c5242u, regs->r[3], regs->r[4]);
    W32(0x8c0c5244u, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c5246u, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c524cu, regs->r[15] + 12u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c525e; }
L_8c0c5256:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 4u;
    regs->cycles += 4u;
    goto L_8c0c5262;
L_8c0c525e:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c5262:
    W32(0x8c0c5262u, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5274; }
L_8c0c526c:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 4u;
    regs->cycles += 4u;
    goto L_8c0c5278;
L_8c0c5274:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c5278:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c527au, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c528c; }
L_8c0c5284:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 4u;
    regs->cycles += 4u;
    goto L_8c0c5290;
L_8c0c528c:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c5290:
    W32(0x8c0c5290u, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c52a2; }
L_8c0c529a:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 4u;
    regs->cycles += 4u;
    goto L_8c0c52a6;
L_8c0c52a2:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c52a6:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c52a8u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c52acu, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c52b0u, regs->r[15], regs->r[0]);
    regs->r[3] = 0u;
    regs->r[15] -= 4; W32(0x8c0c52b4u, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4; W32(0x8c0c52bau, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[3];
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 19u; INVOKE(0x8c0c52c8u, 0x8c0b16d4u, 0x8c0c52ccu);
L_8c0c52cc:
    regs->r[15] += 8u;
    W32(0x8c0c52ceu, regs->r[15] + 16u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c53a2; }
L_8c0c52d6:
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c52dau, regs->r[15] + 8u, regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 49u;
    regs->r[0] = 234u;
    W16(0x8c0c52e2u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[4] = 49u;
    regs->r[3] = 0x8c0bca62u;
    regs->cycles += 11u; INVOKE(0x8c0c52e8u, 0x8c0bca62u, 0x8c0c52ecu);
L_8c0c52ec:
    regs->r[6] = regs->r[0];
    regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[3] = 156u;
    regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c52f8u, 0x8c0939b0u, 0x8c0c52fcu);
L_8c0c52fc:
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[0] = 31u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[4] += 4u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c530cu, 0x8c0825e4u, 0x8c0c5310u);
L_8c0c5310:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c531eu, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[2] = 0x00010000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c532au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc74u;
    regs->r[0] = 1512u;
    W32(0x8c0c5332u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->cycles += 21u;
    goto L_8c0c5364;
L_8c0c5364:
    regs->r[2] = R32(regs->r[15] + 12u);
    regs->r[0] = 140u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    regs->r[0] = 140u;
    W8(0x8c0c536cu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c5374u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c537cu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 10u;
    W8(0x8c0c5382u, regs->r[3] + 8u, regs->r[0]);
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
    regs->cycles += 28u; INVOKE(0x8c0c5398u, 0x8c08d170u, 0x8c0c539cu);
L_8c0c539c:
    ec94_store_fr0(fpu, memory, 0x8c0c539cu, regs->r[8]);
    regs->cycles += 3u;
    goto L_8c0c53ae;
L_8c0c53a2:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c53ae:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->cycles += 6u; INVOKE(0x8c0c53b6u, 0x8c0c62d6u, 0x8c0c53bau);
L_8c0c53ba:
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
