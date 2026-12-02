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

/* 0x8C0C56F4 | uni_a029_0c56f4_regs | lifted
 * Integer/FPU state, exact memory-access forms and emitted cycle charges.
 * Animation argument is the constant 208, variant constant 0x8C12CC7A.
 * Three call sites (0B16D4, 0825E4, 08D170) plus the tail 0C62D6 stay explicit
 * live-context callbacks. Two returns: allocation failure (r0=0) and the
 * normal path that returns the allocated node. */
uint32_t uni_a029_0c56f4_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C56F4u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c56f4u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4u; W32(0x8c0c56f6u, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15]; regs->r[3] += 31u;
    W8(0x8c0c56feu, regs->r[3], regs->r[4]);
    W32(0x8c0c5700u, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c5702u, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c5708u, regs->r[15] + 12u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c571a; }
L_8c0c5712:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c571e;
L_8c0c571a:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c571e:
    W32(0x8c0c571eu, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5730; }
L_8c0c5728:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c5734;
L_8c0c5730:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c5734:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c5736u, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5748; }
L_8c0c5740:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c574c;
L_8c0c5748:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c574c:
    W32(0x8c0c574cu, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c575e; }
L_8c0c5756:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c5762;
L_8c0c575e:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c5762:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c5764u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c5768u, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c576cu, regs->r[15], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[15] -= 4u; W32(0x8c0c5770u, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4u; W32(0x8c0c5776u, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = 0u;
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 19u; INVOKE(0x8c0c5784u, 0x8c0b16d4u, 0x8c0c5788u);
L_8c0c5788:
    regs->r[15] += 8u;
    W32(0x8c0c578au, regs->r[15] + 16u, regs->r[0]);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5826; }
L_8c0c5790:
    regs->r[2] = R32(regs->r[0] + 16u);
    W32(0x8c0c5792u, regs->r[15] + 8u, regs->r[2]);
    regs->r[5] = R32(regs->r[15] + 8u); regs->r[3] = 616u; regs->r[5] += regs->r[3];
    regs->r[4] = 208u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 9u; INVOKE(0x8c0c579eu, 0x8c0825e4u, 0x8c0c57a2u);
L_8c0c57a2:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c57b0u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u; regs->r[2] = 4096u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c57bcu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc7au;
    regs->r[0] = 1512u;
    W32(0x8c0c57c4u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c57ccu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c57d4u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 9u;
    W8(0x8c0c57dau, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[8] = regs->r[3]; regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8c08d170u;
    regs->cycles += 41u; INVOKE(0x8c0c57f0u, 0x8c08d170u, 0x8c0c57f4u);
L_8c0c57f4:
    regs->cycles += 2u; goto L_8c0c5820;
L_8c0c5820:
    ec94_store_fr0(fpu, memory, 0x8c0c5820u, regs->r[8]);
    regs->cycles += 3u; goto L_8c0c5832;
L_8c0c5826:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c5832:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 6u; INVOKE(0x8c0c583au, 0x8c0c62d6u, 0x8c0c583eu);
L_8c0c583e:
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
