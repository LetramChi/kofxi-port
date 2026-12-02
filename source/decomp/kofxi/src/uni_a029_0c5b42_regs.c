#include "uni.h"
#include <stdlib.h>

/* Private 20-byte frame with one saved dword. The body releases the effect
 * registered in table 0x8C35BE08 at the slot derived from the parent's +220
 * descriptor: it sets bit 15 of effect+1504, calls 086F54(1), clears the
 * per-slot bytes/float and finally clears the slot pointer. Callees stay
 * explicit live-context callbacks. Entry only. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(call_pc,target,ret) do { regs->pr = (ret); regs->pc = (call_pc); \
    calls->invoke(calls->context, (target), fpu); } while (0)

/* 0x8C0C5B42 | uni_a029_0c5b42_regs | lifted
 * Integer/FPU release path, exact memory-access forms and emitted cycle
 * charges. `fmov fr3,@(r0,r3)` keeps the FPSCR.SZ pair store. The one callee
 * (086F54) stays an explicit live-context callback. Both returns yield zero:
 * a null table slot returns early, the released slot returns after clearing. */
uint32_t uni_a029_0c5b42_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C5B42u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c5b42u, regs->r[15], regs->pr);
    regs->r[15] -= 20u;
    regs->r[3] = regs->r[15]; regs->r[3] += 19u;
    W8(0x8c0c5b4au, regs->r[3], regs->r[4]);
    W32(0x8c0c5b4cu, regs->r[15] + 12u, regs->r[5]);
    W32(0x8c0c5b4eu, regs->r[15] + 8u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 12u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c5b54u, regs->r[15] + 4u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[3] = regs->r[0];
    regs->r[0] <<= 2;
    regs->t = regs->r[0] >> 31;
    regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    regs->r[2] = 0x8c35be08u;
    regs->r[2] = R32(regs->r[2] + regs->r[0]);
    regs->t = (regs->r[2] & regs->r[2]) == 0u; regs->cycles += 24u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5c26; }
L_8c0c5b72:
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[2] = 220u;
    regs->r[0] = R32(regs->r[2] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[3] = regs->r[0];
    regs->r[0] <<= 2;
    regs->t = regs->r[0] >> 31;
    regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    regs->r[3] = 0x8c35be08u;
    regs->r[3] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] = R32(regs->r[3] + 16u);
    W32(0x8c0c5b8cu, regs->r[15], regs->r[1]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = 1504u;
    regs->r[1] = 0x00008000u;
    regs->r[2] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3] + regs->r[0]);
    regs->r[2] |= regs->r[1];
    W16(0x8c0c5b98u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[4] = 1u;
    regs->r[3] = 0x8c086f54u;
    regs->cycles += 24u; INVOKE(0x8c0c5b9eu, 0x8c086f54u, 0x8c0c5ba2u);
L_8c0c5ba2:
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[2] = 0u;
    regs->r[3] = 0x8c35bde4u;
    regs->r[3] += regs->r[0];
    W8(0x8c0c5bb2u, regs->r[3], regs->r[2]);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[2] = 220u;
    regs->r[0] = R32(regs->r[2] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[3] = regs->r[0];
    regs->r[0] <<= 2;
    regs->t = regs->r[0] >> 31;
    regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    regs->r[3] = 0u;
    regs->r[1] = 0x8c35bdecu;
    regs->r[1] += regs->r[0];
    W8(0x8c0c5bceu, regs->r[1], regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[3] = regs->r[0];
    regs->r[0] <<= 2;
    regs->t = regs->r[0] >> 31;
    regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    fpu->fr[3] = 0u;
    regs->r[3] = 0x8c35bdf0u;
    if ((fpu->fpscr & (1u << 20)) != 0u) {
        /* fmov_pair_store(c, 3): odd field selects the XD bank, so the low
         * address word is XF2 (the high half) and the next is XF3. */
        memory->write32_plain(memory->context, regs->r[3] + regs->r[0], fpu->xf[2]);
        memory->write32_plain(memory->context, regs->r[3] + regs->r[0] + 4u, fpu->xf[3]);
    } else W32(0x8c0c5be8u, regs->r[3] + regs->r[0], fpu->fr[3]);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[3] = 220u;
    regs->r[0] = R32(regs->r[3] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[2] = regs->r[0];
    regs->r[0] <<= 2;
    regs->cycles += 45u; goto L_8c0c5c18;
L_8c0c5c18:
    regs->r[0] <<= 1;
    regs->r[0] += regs->r[2];
    regs->r[0] <<= 2;
    regs->r[2] = 0u;
    regs->r[1] = 0x8c35be08u;
    regs->r[1] += regs->r[0];
    W32(0x8c0c5c24u, regs->r[1], regs->r[2]);
    regs->cycles += 7u;
L_8c0c5c26:
    regs->r[0] = 0u;
    regs->r[15] += 20u;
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
