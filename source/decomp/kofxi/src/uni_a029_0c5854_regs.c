#include "uni.h"
#include <stdlib.h>

/* Private 36-byte frame with one saved dword, the two temporary argument
 * pushes of the 0B16D4 call and the gate call 0BF2B8 on the same live stack
 * words. The 0BF2B8 gate returning zero exits before any allocation; an
 * allocation failure still falls through to the tail 0C62D6 call, exactly as
 * emitted. Callees stay explicit live-context callbacks. Entry only. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(call_pc,target,ret) do { regs->pr = (ret); regs->pc = (call_pc); \
    calls->invoke(calls->context, (target), fpu); } while (0)

/* 0x8C0C5854 | uni_a029_0c5854_regs | lifted
 * Integer body, exact memory-access forms and emitted cycle charges. Animation
 * argument is 202+idx; the variant is 0x8C12CC81 for idx==1 and 0x8C12CC7C
 * otherwise. No FPU store: the effect fields at +0/+2 are written directly.
 * The gate 0BF2B8 plus 0B16D4, 0825E4 and the tail 0C62D6 stay explicit
 * live-context callbacks. */
uint32_t uni_a029_0c5854_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C5854u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c5854u, regs->r[15], regs->pr);
    regs->r[15] -= 36u;
    regs->r[3] = regs->r[15]; regs->r[3] += 35u;
    W8(0x8c0c585cu, regs->r[3], regs->r[4]);
    W32(0x8c0c585eu, regs->r[15] + 28u, regs->r[5]);
    W32(0x8c0c5860u, regs->r[15] + 24u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 28u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c5866u, regs->r[15] + 16u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 14u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5878; }
L_8c0c5870:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c587c;
L_8c0c5878:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c587c:
    W32(0x8c0c587cu, regs->r[15] + 24u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c588e; }
L_8c0c5886:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c5892;
L_8c0c588e:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c5892:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c5894u, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c58a6; }
L_8c0c589e:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c58aa;
L_8c0c58a6:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c58aa:
    W32(0x8c0c58aau, regs->r[15] + 24u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c58bc; }
L_8c0c58b4:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c58c0;
L_8c0c58bc:
    regs->r[0] = R32(regs->r[15] + 24u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c58c0:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c58c2u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c58c6u, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c58cau, regs->r[15], regs->r[0]);
    regs->r[6] = regs->r[15]; regs->r[6] += 4u;
    regs->r[5] = regs->r[15]; regs->r[5] += 6u;
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->r[3] = 0x8c0bf2b8u;
    regs->cycles += 14u; INVOKE(0x8c0c58d8u, 0x8c0bf2b8u, 0x8c0c58dcu);
L_8c0c58dc:
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 2u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c58f0; }
L_8c0c58e0:
    regs->r[0] = 0u;
    regs->r[15] += 36u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c58f0:
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->r[15] -= 4u; W32(0x8c0c58f2u, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4u; W32(0x8c0c58f8u, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 10u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = 0u;
    regs->r[4] = R32(regs->r[15] + 36u);
    regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 13u; INVOKE(0x8c0c5906u, 0x8c0b16d4u, 0x8c0c590au);
L_8c0c590a:
    regs->r[15] += 8u;
    W32(0x8c0c590cu, regs->r[15] + 20u, regs->r[0]);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c59b8; }
L_8c0c5912:
    regs->r[2] = R32(regs->r[0] + 16u);
    W32(0x8c0c5914u, regs->r[15] + 8u, regs->r[2]);
    regs->r[0] = 35u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->r[3] = 202u;
    regs->r[0] += regs->r[3];
    W16(0x8c0c5920u, regs->r[15] + 14u, regs->r[0]);
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[2] = 616u;
    regs->r[5] += regs->r[2];
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[4] = regs->r[0];
    regs->r[1] = 0x8c0825e4u;
    regs->cycles += 16u; INVOKE(0x8c0c592eu, 0x8c0825e4u, 0x8c0c5932u);
L_8c0c5932:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 16u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c5940u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u; regs->r[2] = 4096u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c594cu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[0] = 35u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->t = regs->r[0] == 1u; regs->cycles += 19u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5964; }
L_8c0c5958:
    regs->t = regs->r[0] == 0u; regs->cycles += 2u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5970; }
L_8c0c595c:
    regs->t = regs->r[0] == 2u; regs->cycles += 2u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5970; }
L_8c0c5960:
    regs->cycles += 2u; goto L_8c0c5970;
L_8c0c5964:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc81u;
    regs->r[0] = 1512u;
    W32(0x8c0c596au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 6u; goto L_8c0c599c;
L_8c0c5970:
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[3] = 0x8c12cc7cu;
    regs->r[0] = 1512u;
    W32(0x8c0c5976u, regs->r[2] + regs->r[0], regs->r[3]);
    regs->cycles += 6u; goto L_8c0c599c;
L_8c0c599c:
    regs->r[1] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c59a0u, regs->r[1], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c59a6u, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c59aeu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c59b6u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 14u;
L_8c0c59b8:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 20u);
    regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 6u; INVOKE(0x8c0c59c0u, 0x8c0c62d6u, 0x8c0c59c4u);
L_8c0c59c4:
    regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[15] += 36u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef INVOKE
