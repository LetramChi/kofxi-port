#include "uni.h"
#include <stdlib.h>

#define R16(pc,a) memory->read(memory->context, (pc), (a), 16u)
#define R32(pc,a) memory->read(memory->context, (pc), (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(target) do { \
    if (!calls || !calls->invoke_regs) abort(); \
    calls->invoke_regs(calls->context, (target), regs); \
} while (0)

/* 0x8C082616 | uni_a029_082616_regs | lifted
 * Entry-only transcription; state is inline at actor+616 (decimal).
 * Callees retain the live register file and guest stack, never host locals.
 * Internal resumption and runtime/IRQ acceptance remain outside this API. */
uint32_t uni_a029_082616_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read || !memory->write) abort();
    if (calls && calls->poll) calls->poll(calls->context, 0x8C082616u, regs);
    regs->r[15] -= 4u; W32(0x8c082616u, regs->r[15], regs->pr);
    regs->r[15] -= 12u;
    W32(0x8c08261au, regs->r[15] + 8u, regs->r[4]);
    W32(0x8c08261cu, regs->r[15] + 4u, regs->r[5]);
    regs->r[3] = R32(0x8c08261eu, regs->r[15] + 8u);
    regs->r[2] = 616u; regs->r[2] += regs->r[3];
    W32(0x8c082624u, regs->r[15], regs->r[2]);
    regs->r[0] = R32(0x8c082626u, regs->r[2] + 8u);
    regs->t = (regs->r[0] & 8u) == 0u; regs->cycles += 11u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082640; }

    regs->r[4] = R32(0x8c08262cu, regs->r[15] + 8u);
    regs->r[0] = 234u;
    regs->r[4] = (uint32_t)(int32_t)(int16_t)R16(0x8c082630u, regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8C0BC7B8u;
    regs->cycles += 6u; regs->pr = 0x8C082638u; regs->pc = 0x8C082634u;
    INVOKE(0x8C0BC7B8u);
    regs->r[5] = regs->r[0]; regs->r[4] = R32(0x8c08263au, regs->r[15]);
    regs->cycles += 4u; regs->pr = 0x8C082640u; regs->pc = 0x8C08263Cu;
    INVOKE(0x8C082664u);
L_8c082640:
    regs->r[5] = R32(0x8c082640u, regs->r[15] + 4u); regs->r[4] = R32(0x8c082642u, regs->r[15] + 8u);
    regs->cycles += 4u; regs->pr = 0x8C082648u; regs->pc = 0x8C082644u;
    INVOKE(0x8C0829ACu);
    regs->r[0] = 0u; regs->r[15] += 12u;
    regs->pr = R32(0x8c08264cu, regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

/* 0x8C082664 | uni_a029_082664_regs | lifted
 * r4=state, r5=row pointer. Compare sign-extended words as UNSIGNED u32
 * (cmp/hs), then index the row using the unsigned low word of state+12. */
uint32_t uni_a029_082664_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read || !memory->write) abort();
    if (calls && calls->poll) calls->poll(calls->context, 0x8C082664u, regs);
    regs->r[15] -= 4u; W32(0x8c082664u, regs->r[15], regs->pr);
    regs->r[15] -= 16u;
    W32(0x8c082668u, regs->r[15] + 12u, regs->r[4]); W32(0x8c08266au, regs->r[15] + 8u, regs->r[5]);
    regs->r[3] = R32(0x8c08266cu, regs->r[15] + 8u); W32(0x8c08266eu, regs->r[15] + 4u, regs->r[3]);
    regs->r[0] = R32(0x8c082670u, regs->r[15] + 4u); regs->r[0] = R32(0x8c082672u, regs->r[0]);
    W16(0x8c082674u, regs->r[15] + 2u, regs->r[0]);
    regs->r[3] = R32(0x8c082676u, regs->r[15] + 12u);
    regs->r[2] = 0x00049200u; regs->r[1] = R32(0x8c08267au, regs->r[3] + 8u);
    regs->t = (regs->r[1] & regs->r[2]) == 0u; regs->cycles += 14u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0826c6; }

    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(0x8c082680u, regs->r[15] + 2u);
    regs->r[2] = regs->r[0]; regs->r[3] = R32(0x8c082684u, regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(0x8c082686u, regs->r[3] + 12u);
    regs->t = regs->r[2] >= regs->r[0]; regs->cycles += 6u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0826c6; }

    regs->r[2] = 0u; regs->r[3] = 0x8C217924u; W8(0x8c082690u, regs->r[3], regs->r[2]);
    regs->r[1] = R32(0x8c082692u, regs->r[15] + 12u); regs->r[2] = R32(0x8c082694u, regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(0x8c082696u, regs->r[2] + 12u);
    regs->r[0] &= 0xFFFFu; regs->r[0] <<= 2;
    regs->r[2] = R32(0x8c08269cu, regs->r[15] + 4u); regs->r[0] += regs->r[2];
    regs->r[0] = R32(0x8c0826a0u, regs->r[0] + 4u); W32(0x8c0826a2u, regs->r[1], regs->r[0]);
    regs->r[2] = R32(0x8c0826a4u, regs->r[15] + 12u); regs->r[1] = R32(0x8c0826a6u, regs->r[15] + 12u);
    regs->r[1] = R32(0x8c0826a8u, regs->r[1]); W32(0x8c0826aau, regs->r[2] + 4u, regs->r[1]);
    regs->r[2] = R32(0x8c0826acu, regs->r[15] + 12u); regs->r[1] = (uint32_t)-2177;
    regs->r[0] = R32(0x8c0826b0u, regs->r[2] + 8u); regs->r[0] &= regs->r[1];
    W32(0x8c0826b4u, regs->r[2] + 8u, regs->r[0]); regs->r[4] = R32(0x8c0826b6u, regs->r[15] + 12u);
    regs->cycles += 24u; regs->pr = 0x8C0826BCu; regs->pc = 0x8C0826B8u;
    INVOKE(0x8C082330u);
    regs->r[0] = 1u; regs->r[15] += 16u;
    regs->pr = R32(0x8c0826c0u, regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];

L_8c0826c6:
    regs->r[0] = (uint32_t)-1; regs->r[15] += 16u;
    regs->pr = R32(0x8c0826cau, regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef INVOKE
