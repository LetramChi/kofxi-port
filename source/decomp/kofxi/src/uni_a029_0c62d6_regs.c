#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the helper's private 12-byte frame and every
 * emitted memory form. The body has no callees and no FPU state: it spills the
 * record arguments, then either returns early (null actor) or appends the
 * 32-bit word to the actor's pointer table while bumping the 8-bit table
 * counter. Entry only: the generated unit's internal resume dispatch is not
 * reproduced. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)

/* 0x8C0C62D6 | uni_a029_0c62d6_regs | lifted
 * Integer state, exact memory-access forms and emitted cycle charges. Three
 * return paths: null actor, full 256-entry table, and the normal append. */
uint32_t uni_a029_0c62d6_regs(UniSec4Regs *regs, const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 12u;
    W32(0x8c0c62d8u, regs->r[15] + 8u, regs->r[4]);
    regs->r[2] = regs->r[15]; regs->r[2] += 6u;
    W16(0x8c0c62deu, regs->r[2], regs->r[5]);
    regs->r[3] = regs->r[15]; regs->r[3] += 4u;
    W16(0x8c0c62e4u, regs->r[3], regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->t = (regs->r[2] & regs->r[2]) == 0u; regs->cycles += 11u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6326; }
L_8c0c62ec:
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c62f0u, regs->r[15], regs->r[2]);
    regs->r[1] = 0x8c35bd60u;
    regs->r[3] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1]);
    regs->r[3] &= 0xffu;
    regs->r[2] = 32u;
    regs->t = (int32_t)regs->r[3] >= (int32_t)regs->r[2]; regs->cycles += 9u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6312; }
L_8c0c62fe:
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1]);
    regs->r[0] &= 0xffu;
    regs->r[0] <<= 2;
    regs->r[3] = R32(regs->r[15]);
    regs->r[2] = 0x8c35bd64u;
    regs->r[2] += regs->r[0];
    W32(0x8c0c630au, regs->r[2], regs->r[3]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1]);
    regs->r[0] += 1u;
    W8(0x8c0c6310u, regs->r[1], regs->r[0]);
    regs->cycles += 10u;
L_8c0c6312:
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u);
    regs->r[1] = 1516u;
    regs->r[1] += regs->r[3];
    W16(0x8c0c631au, regs->r[1], regs->r[0]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u);
    regs->r[1] = 1518u;
    regs->r[1] += regs->r[3];
    W16(0x8c0c6324u, regs->r[1], regs->r[0]);
    regs->cycles += 10u;
L_8c0c6326:
    regs->r[15] += 12u;
    regs->cycles += 3u;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
