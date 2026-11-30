#include "uni.h"
#include <stdlib.h>

/* Register-exact transcription of the four 0C3B34 callees that already had a
 * semantic C body but no entry-only register contract: 0x8C0BF2B8,
 * 0x8C0825E4, 0x8C0BCA62 and 0x8C0B1788. The emitted bodies were read from the
 * generated unit; every access form (tagged or fast), cycle charge and frame
 * spill is preserved. The entry poll stays in the live adapter, exactly like
 * the other _regs bodies. 0B1788 keeps its single 0x8C079A54 call explicit
 * through invoke_regs. No internal resume dispatch is reproduced. */

#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define T8(pc,a) memory->read(memory->context, (pc), (a), 8u)
#define T16(pc,a) memory->read(memory->context, (pc), (a), 16u)
#define T32(pc,a) memory->read(memory->context, (pc), (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define CALL(site,target,ret,charge) do { regs->cycles += (charge); regs->pr = (ret); \
    regs->pc = (site); calls->invoke_regs(calls->context, (target), regs); } while (0)

/* 0x8C0BF2B8 | uni_a029_0bf2b8_regs | lifted
 * 12-byte private frame, null-actor early exit and the two flag-gated
 * add/subtract word pairs. All reads are the emitted fast forms. */
uint32_t uni_a029_0bf2b8_regs(UniSec4Regs *regs, const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 12u;
    W32(0x8c0bf2bau, regs->r[15] + 8u, regs->r[4]);
    W32(0x8c0bf2bcu, regs->r[15] + 4u, regs->r[5]);
    W32(0x8c0bf2beu, regs->r[15], regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->t = (regs->r[2] & regs->r[2]) == 0u;
    regs->cycles += 7u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0bf2ce; }
L_8c0bf2c6:
    regs->r[0] = 0u;
    regs->r[15] += 12u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
L_8c0bf2ce:
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->t = (regs->r[0] & 2u) == 0u;
    regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0bf2ec; }
L_8c0bf2da:
    regs->r[2] = R32(regs->r[15] + 4u);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    regs->r[3] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3]);
    regs->r[3] += regs->r[0];
    W16(0x8c0bf2e6u, regs->r[2], regs->r[3]);
    regs->cycles += 9u;
    goto L_8c0bf2fa;
L_8c0bf2ec:
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[2] = R32(regs->r[15] + 4u);
    regs->r[2] = (uint32_t)(int32_t)(int16_t)R16(regs->r[2]);
    regs->r[3] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3]);
    regs->r[3] -= regs->r[2];
    W16(0x8c0bf2f8u, regs->r[0], regs->r[3]);
    regs->cycles += 7u;
L_8c0bf2fa:
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->t = (regs->r[0] & 1u) == 0u;
    regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0bf31a; }
L_8c0bf306:
    regs->r[2] = R32(regs->r[15]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15]);
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3] + 2u);
    regs->r[0] += regs->r[1];
    W16(0x8c0bf312u, regs->r[2], regs->r[0]);
    regs->cycles += 9u;
    goto L_8c0bf328;
L_8c0bf31a:
    regs->r[2] = R32(regs->r[15]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[0] = R32(regs->r[15]);
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3] + 2u);
    regs->r[0] -= regs->r[1];
    W16(0x8c0bf326u, regs->r[2], regs->r[0]);
    regs->cycles += 7u;
L_8c0bf328:
    regs->r[0] = 1u;
    regs->r[15] += 12u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* 0x8C0825E4 | uni_a029_0825e4_regs | lifted
 * 8-byte private frame; writes the animation id, then sets bit 8 of the state
 * word at state+8. No branches, no callees, no FPU. */
uint32_t uni_a029_0825e4_regs(UniSec4Regs *regs, const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read || !memory->write) abort();
    regs->r[15] -= 8u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 6u;
    W16(0x8c0825eau, regs->r[3], regs->r[4]);
    W32(0x8c0825ecu, regs->r[15], regs->r[5]);
    regs->r[3] = T32(0x8c0825eeu, regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)T16(0x8c0825f0u, regs->r[15] + 6u);
    W16(0x8c0825f2u, regs->r[3] + 12u, regs->r[0]);
    regs->r[3] = T32(0x8c0825f4u, regs->r[15]);
    regs->r[0] = T32(0x8c0825f6u, regs->r[3] + 8u);
    regs->r[0] |= 8u;
    W32(0x8c0825fau, regs->r[3] + 8u, regs->r[0]);
    regs->r[0] = 0u;
    regs->r[15] += 8u;
    regs->cycles += 16u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* 0x8C0BCA62 | uni_a029_0bca62_regs | lifted
 * 4-byte private frame; signed byte lookup at 0x8C35B058, multiplied by 152
 * and added to 0x8C35B1D8. No branches, no callees, no FPU. */
uint32_t uni_a029_0bca62_regs(UniSec4Regs *regs, const UniExtraMemory *memory)
{
    if (!regs || !memory || !memory->read || !memory->write) abort();
    regs->r[15] -= 4u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 2u;
    W16(0x8c0bca68u, regs->r[3], regs->r[4]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)T16(0x8c0bca6au, regs->r[15] + 2u);
    regs->r[0] &= 0xffffu;
    regs->r[1] = 0x8c35b058u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)T8(0x8c0bca70u, regs->r[1] + regs->r[0]);
    W8(0x8c0bca72u, regs->r[15] + 1u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)T8(0x8c0bca74u, regs->r[15] + 1u);
    regs->r[0] &= 0xffu;
    regs->r[3] = 152u;
    regs->macl = (regs->r[0] & 0xffffu) * (regs->r[3] & 0xffffu);
    regs->r[0] = regs->macl;
    regs->r[2] = 0x8c35b1d8u;
    regs->r[0] += regs->r[2];
    regs->r[15] += 4u;
    regs->cycles += 19u;
    regs->pc = regs->pr;
    return regs->r[0];
}

/* 0x8C0B1788 | uni_a029_0b1788_regs | lifted
 * 12-byte private frame (PR slot + 8 bytes of locals). Reads the object's +16
 * word, calls 0x8C079A54 with the object on the same register file, then
 * restores PR. The call stays an explicit invoke_regs callback. */
uint32_t uni_a029_0b1788_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !calls || !calls->invoke_regs || !memory ||
        !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 4u; W32(0x8c0b1788u, regs->r[15], regs->pr);
    regs->r[15] -= 8u;
    W32(0x8c0b178cu, regs->r[15] + 4u, regs->r[4]);
    regs->r[2] = R32(regs->r[15] + 4u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0b1792u, regs->r[15], regs->r[3]);
    regs->r[4] = R32(regs->r[15] + 4u);
    regs->r[3] = 0x8c079a54u;
    CALL(0x8c0b1798u, 0x8c079a54u, 0x8c0b179cu, 10u);
L_8c0b179c:
    regs->r[15] += 8u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 4u;
    regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef T8
#undef T16
#undef T32
#undef W8
#undef W16
#undef W32
#undef CALL
