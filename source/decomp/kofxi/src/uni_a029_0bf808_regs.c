#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the helper's private 8-byte frame (PR slot plus the
 * one-byte selector) and every emitted memory form. The selector picks one of
 * three live-context callee callbacks to 0x8C010978 with a different register
 * constant, then the tail call to 0x8C086F54; all four stay explicit
 * invoke_regs callbacks on this same register file. Entry only: the generated
 * unit's internal resume dispatch is not reproduced. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define CALL(site,target,ret,charge) do { regs->cycles += (charge); regs->pr = (ret); \
    regs->pc = (site); calls->invoke_regs(calls->context, (target), regs); } while (0)

/* 0x8C0BF808 | uni_a029_0bf808_regs | lifted
 * Integer state, exact memory-access forms and emitted cycle charges. The
 * selector byte 2/1/other drives three distinct callee call sites and every
 * path converges on the final call; the single epilogue is preserved. */
uint32_t uni_a029_0bf808_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !calls || !calls->invoke_regs || !memory ||
        !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 4u; W32(0x8c0bf808u, regs->r[15], regs->pr);
    regs->r[15] -= 4u;
    regs->r[3] = regs->r[15]; regs->r[3] += 3u;
    W8(0x8c0bf810u, regs->r[3], regs->r[4]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + 3u);
    regs->r[0] &= 0xffu;
    regs->t = regs->r[0] == 2u; regs->cycles += 9u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0bf822; }
L_8c0bf81a:
    regs->t = regs->r[0] == 1u; regs->cycles += 2u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0bf832; }
L_8c0bf81e:
    regs->cycles += 2u; goto L_8c0bf842;
L_8c0bf822:
    regs->r[6] = 0xffff0000u;
    regs->r[5] = 0xffff0000u;
    regs->r[4] = 0xffff0000u;
    regs->r[3] = 0x8c010978u;
    CALL(0x8c0bf82au, 0x8c010978u, 0x8c0bf82eu, 6u);
L_8c0bf82e:
    regs->cycles += 2u; goto L_8c0bf852;
L_8c0bf832:
    regs->r[6] = (uint32_t)(-1);
    regs->r[5] = (uint32_t)(-1);
    regs->r[4] = (uint32_t)(-1);
    regs->r[3] = 0x8c010978u;
    CALL(0x8c0bf83au, 0x8c010978u, 0x8c0bf83eu, 6u);
L_8c0bf83e:
    regs->cycles += 2u; goto L_8c0bf852;
L_8c0bf842:
    regs->r[6] = 0xff000000u;
    regs->r[5] = 0xff000000u;
    regs->r[4] = 0xff000000u;
    regs->r[3] = 0x8c010978u;
    CALL(0x8c0bf84au, 0x8c010978u, 0x8c0bf84eu, 6u);
L_8c0bf84e:
    regs->cycles += 2u; goto L_8c0bf852;
L_8c0bf852:
    regs->r[4] = 0u;
    regs->r[3] = 0x8c086f54u;
    CALL(0x8c0bf856u, 0x8c086f54u, 0x8c0bf85au, 4u);
L_8c0bf85a:
    regs->r[15] += 4u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R32
#undef W8
#undef W32
#undef CALL
