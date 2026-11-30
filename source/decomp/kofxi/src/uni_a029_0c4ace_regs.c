#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the helper's private 32-byte frame plus its two
 * saved dwords and every emitted memory form, including the temporary pushes
 * that carry the fifth and sixth arguments of the 0B16D4 call. Callees stay
 * explicit through the live-context callback; the FPSCR.SZ=1 pair store of
 * `fmov fr0,@r8` writes FR0 then FR1 through the plain 32-bit path, exactly
 * like the emitted write_pair. Entry only: the generated unit's internal
 * resume dispatch is not reproduced. */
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
        /* The emitted write_pair uses two ordinary stores, high half first. */
        memory->write32_plain(memory->context, address, high);
        memory->write32_plain(memory->context, address + 4u, low);
    } else W32(pc, address, fpu->fr[0]);
}

/* 0x8C0C4ACE | uni_a029_0c4ace_regs | lifted
 * Integer/FPU state, exact memory-access forms and emitted cycle charges.
 * Three call sites (0B16D4, 0825E4, 08D170) plus the tail 0C62D6 stay explicit
 * live-context callbacks. Two returns: allocation failure (r0=0) and the
 * normal path that returns the allocated node. */
uint32_t uni_a029_0c4ace_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C4ACEu, fpu);
    regs->r[15] -= 4u; W32(0x8c0c4aceu, regs->r[15], regs->r[8]);
    regs->r[15] -= 4u; W32(0x8c0c4ad0u, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15]; regs->r[3] += 31u;
    W8(0x8c0c4ad8u, regs->r[3], regs->r[4]);
    W32(0x8c0c4adau, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c4adcu, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c4ae2u, regs->r[15] + 12u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4af8; }
L_8c0c4aec:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c4afc;
L_8c0c4af8:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c4afc:
    W32(0x8c0c4afcu, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4b0e; }
L_8c0c4b06:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c4b12;
L_8c0c4b0e:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c4b12:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c4b14u, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4b26; }
L_8c0c4b1e:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c4b2a;
L_8c0c4b26:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c4b2a:
    W32(0x8c0c4b2au, regs->r[15] + 20u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4b3c; }
L_8c0c4b34:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c4b40;
L_8c0c4b3c:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c4b40:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c4b42u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    W16(0x8c0c4b46u, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    W16(0x8c0c4b4au, regs->r[15], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[15] -= 4u; W32(0x8c0c4b4eu, regs->r[15], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    regs->r[2] = regs->r[0];
    regs->r[15] -= 4u; W32(0x8c0c4b54u, regs->r[15], regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[7] = regs->r[0];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = 0u;
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 19u; INVOKE(0x8c0c4b62u, 0x8c0b16d4u, 0x8c0c4b66u);
L_8c0c4b66:
    regs->r[15] += 8u;
    W32(0x8c0c4b68u, regs->r[15] + 16u, regs->r[0]);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4c02; }
L_8c0c4b6e:
    regs->r[2] = R32(regs->r[0] + 16u);
    W32(0x8c0c4b70u, regs->r[15] + 8u, regs->r[2]);
    regs->r[5] = R32(regs->r[15] + 8u); regs->r[3] = 616u; regs->r[5] += regs->r[3];
    regs->r[4] = 257u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 9u; INVOKE(0x8c0c4b7cu, 0x8c0825e4u, 0x8c0c4b80u);
L_8c0c4b80:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c4b8eu, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u; regs->r[2] = 4096u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c4b9au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[1] = 0x8c12cc6au;
    regs->r[0] = 1512u;
    W32(0x8c0c4ba2u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c4baau, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c4bb2u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = 9u;
    W8(0x8c0c4bb8u, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[8] = regs->r[3]; regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 8u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 8u);
    regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8c08d170u;
    regs->cycles += 41u; INVOKE(0x8c0c4bceu, 0x8c08d170u, 0x8c0c4bd2u);
L_8c0c4bd2:
    regs->cycles += 2u; goto L_8c0c4bfc;
L_8c0c4bfc:
    ec94_store_fr0(fpu, memory, 0x8c0c4bfcu, regs->r[8]);
    regs->cycles += 3u; goto L_8c0c4c0e;
L_8c0c4c02:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c4c0e:
    regs->r[6] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 7u; INVOKE(0x8c0c4c18u, 0x8c0c62d6u, 0x8c0c4c1cu);
L_8c0c4c1c:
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
