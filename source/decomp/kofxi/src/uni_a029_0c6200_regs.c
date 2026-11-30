#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the helper's private 20-byte frame and every emitted
 * memory form. The function has no callees and no FPU state: it copies the
 * record arguments into the frame, and either returns early (null context or a
 * full 3-entry ring) or appends one entry to the actor's 24-byte table and bumps
 * both the ring counter and the actor flag byte. Entry only: the generated
 * unit's internal resume dispatch and its entry IRQ poll are not reproduced. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)

/* 0x8C0C6200 | uni_a029_0c6200_regs | lifted
 * Integer state, exact memory-access forms and emitted cycle charges. Three
 * return paths: null context, count >= 3, and the normal append. */
uint32_t uni_a029_0c6200_regs(UniSec4Regs *regs, const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 20u;
    regs->r[3] = regs->r[15]; regs->r[3] += 18u;
    W16(0x8c0c6206u, regs->r[3], regs->r[4]);
    W32(0x8c0c6208u, regs->r[15] + 12u, regs->r[5]);
    regs->r[3] = regs->r[15]; regs->r[3] += 10u;
    W16(0x8c0c620eu, regs->r[3], regs->r[6]);
    regs->r[1] = regs->r[15]; regs->r[1] += 8u;
    W16(0x8c0c6214u, regs->r[1], regs->r[7]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u; regs->cycles += 14u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c62cc; }
L_8c0c621c:
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c6220u, regs->r[15], regs->r[2]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = 1448u;
    regs->r[2] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[2] &= 255u;
    regs->r[3] = 3u;
    regs->t = (int32_t)regs->r[2] >= (int32_t)regs->r[3]; regs->cycles += 10u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c62cc; }
L_8c0c6230:
    regs->r[0] = R32(regs->r[15]);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    W8(0x8c0c623au, regs->r[15] + 7u, regs->r[0]);
    regs->r[0] = R32(regs->r[15]);
    regs->r[2] = 1448u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    W8(0x8c0c6242u, regs->r[15] + 6u, regs->r[0]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = 1436u;
    regs->r[1] = 1u;
    regs->r[2] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[2] |= regs->r[1];
    W8(0x8c0c624eu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + 6u);
    regs->r[0] &= 255u;
    regs->r[2] = regs->r[0];
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    regs->r[0] += regs->r[2];
    regs->r[0] <<= 2;
    regs->r[2] = 1452u;
    regs->r[3] += regs->r[2];
    regs->r[0] += regs->r[3];
    regs->r[3] = regs->r[0];
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 18u);
    W16(0x8c0c6268u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + 6u);
    regs->r[0] &= 255u;
    regs->r[1] = regs->r[0];
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    regs->r[0] += regs->r[1];
    regs->r[0] <<= 2;
    regs->r[1] = 1452u;
    regs->r[3] += regs->r[1];
    regs->r[0] += regs->r[3];
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->cycles += 42u; goto L_8c0c628c;
L_8c0c628c:
    W32(0x8c0c628cu, regs->r[0] + 4u, regs->r[3]);
    regs->r[0] = R32(regs->r[15]);
    regs->r[2] = 1452u;
    regs->r[2] += regs->r[0];
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + 6u);
    regs->r[0] &= 255u;
    regs->r[3] = regs->r[0];
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    regs->r[2] += regs->r[0];
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 10u);
    W16(0x8c0c62a4u, regs->r[2] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + 6u);
    regs->r[0] &= 255u;
    regs->r[2] = regs->r[0];
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    regs->r[0] += regs->r[2];
    regs->r[0] <<= 2;
    regs->r[2] = 1452u;
    regs->r[3] += regs->r[2];
    regs->r[0] += regs->r[3];
    regs->r[3] = regs->r[0];
    regs->r[3] += 10u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    W16(0x8c0c62c0u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15]);
    regs->r[0] = 1448u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[1] += 1u;
    W8(0x8c0c62cau, regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 32u;
L_8c0c62cc:
    regs->r[15] += 20u;
    regs->cycles += 3u;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
