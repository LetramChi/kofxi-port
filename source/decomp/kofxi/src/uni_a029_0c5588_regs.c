#include "uni.h"
#include <stdlib.h>

/* Private 32-byte frame plus the two saved dwords, the temporary argument
 * pushes of the 0B16D4 call and the FPSCR.SZ pair store of `fmov fr0,@r8`.
 * Callees stay explicit live-context callbacks. Entry only: the generated
 * unit's internal resume dispatch is not reproduced. */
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

/* 0x8C0C5588 | uni_a029_0c5588_regs | lifted
 * Integer/FPU state, exact memory-access forms and emitted cycle charges.
 * Animation argument is 146+idx, variant constant 0x8C12CC78.
 * Three call sites (0B16D4, 0825E4, 08D170) plus the tail 0C62D6 stay explicit
 * live-context callbacks. Two returns: allocation failure (r0=0) and the
 * normal path that returns the allocated node. */
uint32_t uni_a029_0c5588_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C5588u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c5588u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4u; W32(0x8c0c558au, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15]; regs->r[3] += 31u;
    W8(0x8c0c5592u, regs->r[3], regs->r[4]);
    W32(0x8c0c5594u, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c5596u, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c559cu, regs->r[15] + 12u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c55ae; }
L_8c0c55a6:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c55b2;
L_8c0c55ae:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c55b2:
    W32(0x8c0c55b2u, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c55c4; }
L_8c0c55bc:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c55c8;
L_8c0c55c4:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c55c8:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c55cau, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c55dc; }
L_8c0c55d4:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c55e0;
L_8c0c55dc:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c55e0:
    W32(0x8c0c55e0u, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c55f2; }
L_8c0c55ea:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c55f6;
L_8c0c55f2:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c55f6:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c55f8u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c55fcu, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c5600u, regs->r[15], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[15] -= 4u; W32(0x8c0c5604u, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4u; W32(0x8c0c560au, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = 0u;
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 19u; INVOKE(0x8c0c5618u, 0x8c0b16d4u, 0x8c0c561cu);
L_8c0c561c:
    regs->r[15] += 8u;
    W32(0x8c0c561eu, regs->r[15] + 16u, regs->r[0]);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c56be; }
L_8c0c5624:
    regs->r[2] = R32(regs->r[0] + 16u);
    W32(0x8c0c5626u, regs->r[15] + 8u, regs->r[2]);
    regs->r[5] = R32(regs->r[15] + 8u); regs->r[3] = 616u; regs->r[5] += regs->r[3];
    regs->r[0] = 31u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[2] = 146u; regs->r[4] += regs->r[2];
    regs->r[1] = 0x8c0825e4u;
    regs->cycles += 13u; INVOKE(0x8c0c563au, 0x8c0825e4u, 0x8c0c563eu);
L_8c0c563e:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c564cu, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u; regs->r[2] = 4096u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c5658u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc78u;
    regs->r[0] = 1512u;
    W32(0x8c0c5660u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c5668u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c5670u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 9u;
    W8(0x8c0c5676u, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[8] = regs->r[3]; regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u);
    regs->r[5] = regs->r[0];
    regs->cycles += 37u; goto L_8c0c56ac;
L_8c0c56ac:
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8c08d170u;
    regs->cycles += 6u; INVOKE(0x8c0c56b4u, 0x8c08d170u, 0x8c0c56b8u);
L_8c0c56b8:
    ec94_store_fr0(fpu, memory, 0x8c0c56b8u, regs->r[8]);
    regs->cycles += 3u; goto L_8c0c56ca;
L_8c0c56be:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c56ca:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 6u; INVOKE(0x8c0c56d2u, 0x8c0c62d6u, 0x8c0c56d6u);
L_8c0c56d6:
    regs->r[0] = R32(regs->r[15] + 16u);
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4u;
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
