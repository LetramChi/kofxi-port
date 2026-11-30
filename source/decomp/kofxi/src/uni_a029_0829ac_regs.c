#include "uni.h"
#include <stdlib.h>

#define S8(pc,a) ((uint32_t)(int32_t)(int8_t)memory->read(memory->context, (pc), (a), 8u))
#define S16(pc,a) ((uint32_t)(int32_t)(int16_t)memory->read(memory->context, (pc), (a), 16u))
#define R32(pc,a) memory->read(memory->context, (pc), (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define CALL(site,target,ret,charge) do { regs->cycles += (charge); \
    regs->pr = (ret); regs->pc = (site); \
    calls->invoke_regs(calls->context, (target), regs); } while (0)

/* 0x8C0829AC | uni_a029_0829ac_regs | lifted
 * Entry-only register/frame transcription. Every original read is retained,
 * including rereads of the private frame between the five outgoing pushes.
 * 082D78 takes r4=state, r5=row, r6=actor+668, r7=actor, plus three words
 * at its entry SP: actor+788, context, actor. All callees remain explicit.
 * No internal resume dispatcher or runtime/IRQ acceptance is implied. */
uint32_t uni_a029_0829ac_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !calls || !calls->invoke_regs || !memory || !memory->read || !memory->write) abort();
    if (calls->poll) calls->poll(calls->context, 0x8c0829acu, regs);
    regs->r[15] -= 4u; W32(0x8c0829acu, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    W32(0x8c0829b0u, regs->r[15]+28u, regs->r[4]);
    W32(0x8c0829b2u, regs->r[15]+24u, regs->r[5]);
    regs->r[3] = R32(0x8c0829b4u, regs->r[15]+28u);
    regs->r[2] = 616u; regs->r[2] += regs->r[3];
    W32(0x8c0829bau, regs->r[15]+20u, regs->r[2]);
    regs->r[3] = (uint32_t)-49; regs->r[1] = R32(0x8c0829beu, regs->r[2]+8u);
    regs->r[1] &= regs->r[3]; W32(0x8c0829c2u, regs->r[2]+8u, regs->r[1]);
    regs->r[4] = R32(0x8c0829c4u, regs->r[15]+28u);
    CALL(0x8c0829c6u, 0x8c08249au, 0x8c0829cau, 15u);
    regs->r[4] = R32(0x8c0829cau, regs->r[15]+28u);
    CALL(0x8c0829ccu, 0x8c082574u, 0x8c0829d0u, 3u);
    regs->r[2] = R32(0x8c0829d0u, regs->r[15]+20u);
    regs->r[3] = 0x49200u; regs->r[1] = R32(0x8c0829d4u, regs->r[2]+8u);
    regs->t = (regs->r[1] & regs->r[3]) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0829de; }
    regs->cycles += 2u; goto L_8c082d0e;
L_8c0829de:
    regs->r[0] = R32(0x8c0829deu, regs->r[15]+20u);
    regs->r[2] = 0x200000u; regs->r[1] = R32(0x8c0829e2u, regs->r[0]+8u);
    regs->t = (regs->r[1] & regs->r[2]) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0829ec; }
    regs->cycles += 2u; goto L_8c082d04;
L_8c0829ec:
    regs->r[1] = R32(0x8c0829ecu, regs->r[15]+20u);
    regs->r[0] = 25u; regs->r[0] = S8(0x8c0829f0u, regs->r[1]+regs->r[0]);
    regs->r[0] &= 114u; regs->r[3] = 25u; regs->r[3] += regs->r[1];
    W8(0x8c0829f8u, regs->r[3], regs->r[0]);
    regs->r[1] = R32(0x8c0829fau, regs->r[15]+28u);
    regs->r[3] = 788u; regs->r[3] += regs->r[1]; W32(0x8c082a00u, regs->r[15], regs->r[3]);
    regs->r[1] = R32(0x8c082a02u, regs->r[15]+20u);
    regs->r[0] = 32u; regs->r[3] = S16(0x8c082a06u, regs->r[1]+regs->r[0]);
    regs->r[3] &= 0xffffu; regs->r[1] = 0xffffu;
    regs->t = regs->r[3] == regs->r[1]; regs->cycles += 18u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082acc; }
    regs->r[6] = R32(0x8c082a10u, regs->r[15]+20u);
    regs->r[0] = 32u; regs->r[6] = S16(0x8c082a14u, regs->r[6]+regs->r[0]);
    regs->r[5] = 1u; regs->r[4] = R32(0x8c082a18u, regs->r[15]+28u);
    regs->r[0] = 234u; regs->r[4] = S16(0x8c082a1cu, regs->r[4]+regs->r[0]);
    regs->r[3] = 0x8c0bd30eu; CALL(0x8c082a20u, 0x8c0bd30eu, 0x8c082a24u, 10u);
    W32(0x8c082a24u, regs->r[15]+8u, regs->r[0]);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 4u;
    regs->cycles += 1u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c082a4a; }
    regs->r[2] = 0x8c12a7c6u; W32(0x8c082a48u, regs->r[15]+8u, regs->r[2]);
    regs->cycles += 2u;
L_8c082a4a:
    regs->r[3] = R32(0x8c082a4au, regs->r[15]+8u);
    regs->r[2] = S16(0x8c082a4cu, regs->r[3]); regs->r[2] &= 0xffffu;
    W32(0x8c082a50u, regs->r[15]+4u, regs->r[2]);
    regs->r[3] = R32(0x8c082a52u, regs->r[15]); regs->r[2] = R32(0x8c082a54u, regs->r[15]+4u);
    regs->r[2] >>= 8; regs->r[0] = 44u; W8(0x8c082a5au, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082a5cu, regs->r[15]); regs->r[2] = R32(0x8c082a5eu, regs->r[15]+4u);
    regs->r[0] = 46u; W8(0x8c082a62u, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082a64u, regs->r[15]); regs->r[2] = 0u;
    regs->r[0] = 45u; W8(0x8c082a6au, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082a6cu, regs->r[15]+8u);
    regs->r[0] = S16(0x8c082a6eu, regs->r[3]+2u); regs->r[0] &= 0xffffu;
    W32(0x8c082a72u, regs->r[15]+4u, regs->r[0]);
    regs->r[2] = R32(0x8c082a74u, regs->r[15]); regs->r[3] = R32(0x8c082a76u, regs->r[15]+4u);
    regs->r[3] >>= 8; regs->r[3] = (uint32_t)(int32_t)(int8_t)regs->r[3];
    regs->r[0] = 40u; W16(0x8c082a7eu, regs->r[2]+regs->r[0], regs->r[3]);
    regs->r[2] = R32(0x8c082a80u, regs->r[15]); regs->r[3] = R32(0x8c082a82u, regs->r[15]+4u);
    regs->r[3] = (uint32_t)(int32_t)(int8_t)regs->r[3];
    regs->r[0] = 42u; W16(0x8c082a88u, regs->r[2]+regs->r[0], regs->r[3]);
    regs->r[2] = R32(0x8c082a8au, regs->r[15]); regs->r[0] = 40u;
    regs->r[3] = S16(0x8c082a8eu, regs->r[2]+regs->r[0]);
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    W16(0x8c082a92u, regs->r[2]+regs->r[0], regs->r[3]);
    regs->r[2] = R32(0x8c082a94u, regs->r[15]); regs->r[0] = 42u;
    regs->r[3] = S16(0x8c082a98u, regs->r[2]+regs->r[0]);
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    W16(0x8c082a9cu, regs->r[2]+regs->r[0], regs->r[3]);
    regs->r[2] = R32(0x8c082a9eu, regs->r[15]+8u);
    regs->r[0] = S16(0x8c082aa0u, regs->r[2]+4u); regs->r[0] &= 0xffffu;
    W32(0x8c082aa4u, regs->r[15]+4u, regs->r[0]);
    regs->r[3] = R32(0x8c082aa6u, regs->r[15]); regs->r[2] = R32(0x8c082aa8u, regs->r[15]+4u);
    regs->r[2] >>= 8; regs->r[0] = 47u; W8(0x8c082aaeu, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082ab0u, regs->r[15]); regs->r[2] = R32(0x8c082ab2u, regs->r[15]+4u);
    regs->r[0] = 48u; W8(0x8c082ab6u, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082ab8u, regs->r[15]); regs->r[2] = R32(0x8c082abau, regs->r[15]+20u);
    regs->r[0] = 32u; regs->r[1] = S8(0x8c082abeu, regs->r[2]+regs->r[0]);
    regs->r[0] = 49u; W8(0x8c082ac2u, regs->r[3]+regs->r[0], regs->r[1]);
    regs->cycles += 63u; goto L_8c082afc;
L_8c082acc:
    regs->r[2] = R32(0x8c082accu, regs->r[15]); regs->r[0] = 49u;
    regs->r[3] = S8(0x8c082ad0u, regs->r[2]+regs->r[0]);
    regs->t = (int32_t)regs->r[3] >= 0; regs->cycles += 5u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c082afc; }
    regs->r[2] = R32(0x8c082ad6u, regs->r[15]); regs->r[0] = 49u;
    regs->r[3] = S8(0x8c082adau, regs->r[2]+regs->r[0]); regs->r[2] = 3u;
    regs->t = (int32_t)regs->r[3] > (int32_t)regs->r[2]; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082afc; }
    regs->r[3] = R32(0x8c082ae2u, regs->r[15]+20u); regs->r[0] = 29u;
    regs->r[0] = S8(0x8c082ae6u, regs->r[3]+regs->r[0]); regs->r[0] &= 239u;
    regs->r[1] = 29u; regs->r[1] += regs->r[3]; W8(0x8c082aeeu, regs->r[1], regs->r[0]);
    regs->r[3] = R32(0x8c082af0u, regs->r[15]); regs->r[0] = 138u; regs->r[1] = 239u;
    regs->r[2] = S8(0x8c082af6u, regs->r[3]+regs->r[0]); regs->r[2] &= regs->r[1];
    W8(0x8c082afau, regs->r[3]+regs->r[0], regs->r[2]); regs->cycles += 13u;
L_8c082afc:
    regs->r[3] = R32(0x8c082afcu, regs->r[15]+20u); regs->r[0] = 20u;
    regs->r[2] = S8(0x8c082b00u, regs->r[3]+regs->r[0]);
    regs->r[3] = R32(0x8c082b02u, regs->r[15]+20u); regs->r[0] = 21u;
    regs->r[1] = S8(0x8c082b06u, regs->r[3]+regs->r[0]);
    regs->t = regs->r[2] >= regs->r[1]; regs->cycles += 8u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082b10; }
    regs->cycles += 2u; goto L_8c082c14;
L_8c082b10:
    regs->r[0] = R32(0x8c082b10u, regs->r[15]+20u); regs->r[0] = R32(0x8c082b12u, regs->r[0]+8u);
    regs->t = (regs->r[0] & 8u) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082b94; }
    regs->r[4] = R32(0x8c082b18u, regs->r[15]+28u); regs->r[3] = 788u; regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0b18c0u; CALL(0x8c082b20u, 0x8c0b18c0u, 0x8c082b24u, 6u);
    regs->r[3] = R32(0x8c082b24u, regs->r[15]+20u); regs->r[2] = 0u; regs->r[0] = 20u;
    W8(0x8c082b2au, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082b2cu, regs->r[15]+20u); regs->r[2] = regs->r[3];
    regs->r[2] += 18u; regs->r[3] = 0u; W8(0x8c082b34u, regs->r[2], regs->r[3]);
    regs->r[2] = R32(0x8c082b36u, regs->r[15]+20u); regs->r[0] = S16(0x8c082b38u, regs->r[2]+14u);
    regs->r[0] &= 0xffffu; regs->r[3] = 0xc000u;
    regs->t = (regs->r[0] & regs->r[3]) == 0u; regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082b58; }
    regs->r[1] = R32(0x8c082b42u, regs->r[15]+20u); regs->r[2] = regs->r[1];
    regs->r[2] += 18u; regs->r[1] = 0u; W8(0x8c082b4au, regs->r[2], regs->r[1]);
    regs->r[2] = R32(0x8c082b4cu, regs->r[15]+20u); regs->r[0] = 19u;
    regs->r[1] = S8(0x8c082b50u, regs->r[2]+regs->r[0]); regs->r[1] += 1u;
    regs->r[0] = 19u; W8(0x8c082b56u, regs->r[2]+regs->r[0], regs->r[1]); regs->cycles += 11u;
L_8c082b58:
    regs->r[3] = R32(0x8c082b58u, regs->r[15]+20u); regs->r[2] = (uint32_t)-9;
    regs->r[1] = R32(0x8c082b5cu, regs->r[3]+8u); regs->r[1] &= regs->r[2];
    W32(0x8c082b60u, regs->r[3]+8u, regs->r[1]);
    regs->r[3] = R32(0x8c082b62u, regs->r[15]+20u); regs->r[0] = R32(0x8c082b64u, regs->r[3]+8u);
    regs->r[0] |= 16u; W32(0x8c082b68u, regs->r[3]+8u, regs->r[0]);
    regs->r[3] = R32(0x8c082b6au, regs->r[15]+28u); regs->r[1] = 0xff81ffffu; regs->r[0] = 1172u;
    regs->r[0] = R32(0x8c082b70u, regs->r[3]+regs->r[0]); regs->r[0] &= regs->r[1];
    regs->r[2] = 1172u; regs->r[2] += regs->r[3]; W32(0x8c082b78u, regs->r[2], regs->r[0]);
    regs->cycles += 19u; goto L_8c082bca;
L_8c082b94:
    regs->r[3] = R32(0x8c082b94u, regs->r[15]+20u); regs->r[2] = 0u; regs->r[0] = 20u;
    W8(0x8c082b9au, regs->r[3]+regs->r[0], regs->r[2]);
    regs->r[3] = R32(0x8c082b9cu, regs->r[15]+20u); regs->r[2] = regs->r[3]; regs->r[2] += 18u;
    regs->r[3] = S8(0x8c082ba2u, regs->r[2]); regs->r[3] += 1u; W8(0x8c082ba6u, regs->r[2], regs->r[3]);
    regs->r[2] = R32(0x8c082ba8u, regs->r[15]+20u); regs->r[0] = S16(0x8c082baau, regs->r[2]+14u);
    regs->r[0] &= 0xffffu; regs->r[3] = 0xc000u;
    regs->t = (regs->r[0] & regs->r[3]) == 0u; regs->cycles += 16u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082bca; }
    regs->r[1] = R32(0x8c082bb4u, regs->r[15]+20u); regs->r[2] = regs->r[1];
    regs->r[2] += 18u; regs->r[1] = 0u; W8(0x8c082bbcu, regs->r[2], regs->r[1]);
    regs->r[2] = R32(0x8c082bbeu, regs->r[15]+20u); regs->r[0] = 19u;
    regs->r[1] = S8(0x8c082bc2u, regs->r[2]+regs->r[0]); regs->r[1] += 1u;
    regs->r[0] = 19u; W8(0x8c082bc8u, regs->r[2]+regs->r[0], regs->r[1]); regs->cycles += 11u;
L_8c082bca:
    regs->r[3] = R32(0x8c082bcau, regs->r[15]+20u); regs->r[0] = R32(0x8c082bccu, regs->r[3]+8u);
    regs->r[0] |= 32u; W32(0x8c082bd0u, regs->r[3]+8u, regs->r[0]);
    /* Keep frame-relative reads after each push: SP changes at every store. */
    regs->r[3] = R32(0x8c082bd2u, regs->r[15]+28u);
    regs->r[15] -= 4u; W32(0x8c082bd4u, regs->r[15], regs->r[3]);
    regs->r[2] = R32(0x8c082bd6u, regs->r[15]+28u);
    regs->r[15] -= 4u; W32(0x8c082bd8u, regs->r[15], regs->r[2]);
    regs->r[3] = R32(0x8c082bdau, regs->r[15]+36u); regs->r[2] = 788u; regs->r[2] += regs->r[3];
    regs->r[15] -= 4u; W32(0x8c082be0u, regs->r[15], regs->r[2]);
    regs->r[3] = R32(0x8c082be2u, regs->r[15]+40u);
    regs->r[15] -= 4u; W32(0x8c082be4u, regs->r[15], regs->r[3]);
    regs->r[2] = R32(0x8c082be6u, regs->r[15]+44u); regs->r[3] = 668u; regs->r[3] += regs->r[2];
    regs->r[15] -= 4u; W32(0x8c082becu, regs->r[15], regs->r[3]);
    regs->r[4] = R32(0x8c082beeu, regs->r[15]+48u); regs->r[0] = 234u;
    regs->r[4] = S16(0x8c082bf2u, regs->r[4]+regs->r[0]); regs->r[3] = 0x8c0bc7b8u;
    CALL(0x8c082bf6u, 0x8c0bc7b8u, 0x8c082bfau, 24u);
    regs->r[5] = regs->r[0]; regs->r[4] = R32(0x8c082bfcu, regs->r[15]+40u);
    regs->r[6] = R32(0x8c082bfeu, regs->r[15]); regs->r[15] += 4u;
    regs->r[7] = R32(0x8c082c00u, regs->r[15]); regs->r[15] += 4u;
    CALL(0x8c082c02u, 0x8c082d78u, 0x8c082c06u, 6u);
    regs->r[15] += 12u; regs->r[4] = R32(0x8c082c08u, regs->r[15]+28u);
    regs->r[3] = 788u; regs->r[4] += regs->r[3]; regs->r[2] = 0x8c0b18a4u;
    CALL(0x8c082c10u, 0x8c0b18a4u, 0x8c082c14u, 7u);
L_8c082c14:
    regs->r[3] = R32(0x8c082c14u, regs->r[15]+20u); regs->r[0] = 32u;
    regs->r[2] = S16(0x8c082c18u, regs->r[3]+regs->r[0]); regs->r[2] &= 0xffffu;
    regs->r[3] = 0xffffu; regs->t = regs->r[2] == regs->r[3]; regs->cycles += 7u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082c4a; }
    regs->r[1] = R32(0x8c082c22u, regs->r[15]+20u); regs->r[0] = 32u;
    W16(0x8c082c26u, regs->r[1]+regs->r[0], regs->r[3]);
    regs->r[3] = R32(0x8c082c28u, regs->r[15]+20u); regs->r[0] = 29u;
    regs->r[0] = S8(0x8c082c2cu, regs->r[3]+regs->r[0]); regs->r[0] |= 16u;
    regs->r[1] = 29u; regs->r[1] += regs->r[3]; W8(0x8c082c34u, regs->r[1], regs->r[0]);
    regs->r[3] = R32(0x8c082c36u, regs->r[15]); regs->r[0] = 138u; regs->r[3] += regs->r[0];
    regs->r[0] = R32(0x8c082c3cu, regs->r[15]+20u); regs->r[1] = 29u;
    regs->r[0] = S8(0x8c082c40u, regs->r[1]+regs->r[0]); regs->r[0] &= 16u;
    regs->r[2] = S8(0x8c082c44u, regs->r[3]); regs->r[2] |= regs->r[0];
    W8(0x8c082c48u, regs->r[3], regs->r[2]); regs->cycles += 20u;
L_8c082c4a:
    regs->r[0] = R32(0x8c082c4au, regs->r[15]+20u); regs->r[1] = 34u;
    regs->r[0] = S8(0x8c082c4eu, regs->r[1]+regs->r[0]); regs->r[0] &= 0xffu;
    regs->cycles += 6u; goto L_8c082c70;
L_8c082c70:
    regs->r[3] = R32(0x8c082c70u, regs->r[15]+20u); regs->r[2] = 27u; regs->r[2] += regs->r[3];
    regs->r[3] = S8(0x8c082c76u, regs->r[2]); regs->r[3] &= 0xffu; regs->r[0] ^= regs->r[3];
    regs->t = (regs->r[0] & 32u) == 0u; regs->cycles += 8u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082cac; }
    regs->r[0] = R32(0x8c082c80u, regs->r[15]+20u); regs->r[2] = 27u;
    regs->r[0] = S8(0x8c082c84u, regs->r[2]+regs->r[0]); regs->r[0] &= 0xffu;
    regs->t = (regs->r[0] & 32u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082c9e; }
    regs->r[5] = 1u; regs->r[4] = R32(0x8c082c8eu, regs->r[15]+28u); regs->r[0] = 220u;
    regs->r[4] = R32(0x8c082c92u, regs->r[4]+regs->r[0]); regs->r[3] = 0x8c08d490u;
    CALL(0x8c082c96u, 0x8c08d490u, 0x8c082c9au, 7u);
    regs->cycles += 2u; goto L_8c082cac;
L_8c082c9e:
    regs->r[5] = 0u; regs->r[4] = R32(0x8c082ca0u, regs->r[15]+28u); regs->r[0] = 220u;
    regs->r[4] = R32(0x8c082ca4u, regs->r[4]+regs->r[0]); regs->r[3] = 0x8c08d490u;
    CALL(0x8c082ca8u, 0x8c08d490u, 0x8c082cacu, 7u);
L_8c082cac:
    regs->r[2] = R32(0x8c082cacu, regs->r[15]+20u); regs->r[3] = R32(0x8c082caeu, regs->r[15]+20u);
    regs->r[0] = 27u; regs->r[1] = S8(0x8c082cb2u, regs->r[3]+regs->r[0]);
    regs->r[0] = 34u; W8(0x8c082cb6u, regs->r[2]+regs->r[0], regs->r[1]);
    regs->r[0] = R32(0x8c082cb8u, regs->r[15]+20u); regs->r[0] = S16(0x8c082cbau, regs->r[0]+14u);
    regs->r[0] &= 0xffffu; regs->t = (regs->r[0] & 64u) == 0u; regs->cycles += 11u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082cd0; }
    regs->r[2] = R32(0x8c082cc2u, regs->r[15]+20u); regs->r[0] = 20u;
    regs->r[3] = S8(0x8c082cc6u, regs->r[2]+regs->r[0]); regs->r[3] += 5u;
    W8(0x8c082ccau, regs->r[2]+regs->r[0], regs->r[3]); regs->cycles += 7u; goto L_8c082cda;
L_8c082cd0:
    regs->r[1] = R32(0x8c082cd0u, regs->r[15]+20u); regs->r[0] = 20u;
    regs->r[3] = S8(0x8c082cd4u, regs->r[1]+regs->r[0]); regs->r[3] += 1u;
    W8(0x8c082cd8u, regs->r[1]+regs->r[0], regs->r[3]); regs->cycles += 5u;
L_8c082cda:
    regs->r[2] = R32(0x8c082cdau, regs->r[15]+28u); regs->r[3] = 0x08000000u; regs->r[0] = 1172u;
    regs->r[1] = R32(0x8c082ce0u, regs->r[2]+regs->r[0]);
    regs->t = (regs->r[1] & regs->r[3]) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082cf0; }
    regs->r[2] = R32(0x8c082ce6u, regs->r[15]+20u); regs->r[1] = 0x200000u;
    regs->r[0] = R32(0x8c082ceau, regs->r[2]+8u); regs->r[0] |= regs->r[1];
    W32(0x8c082ceeu, regs->r[2]+8u, regs->r[0]); regs->cycles += 5u;
L_8c082cf0:
    regs->cycles += 2u; goto L_8c082d0e;
L_8c082d04:
    regs->r[1] = R32(0x8c082d04u, regs->r[15]+20u); regs->r[0] = 0xffdfffffu;
    regs->r[3] = R32(0x8c082d08u, regs->r[1]+8u); regs->r[3] &= regs->r[0];
    W32(0x8c082d0cu, regs->r[1]+8u, regs->r[3]); regs->cycles += 5u;
L_8c082d0e:
    regs->r[2] = R32(0x8c082d0eu, regs->r[15]+20u); regs->r[0] = S16(0x8c082d10u, regs->r[2]+14u);
    regs->r[0] &= 0xffffu; regs->r[3] = 0xc000u;
    regs->t = (regs->r[0] & regs->r[3]) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c082d4e; }
    regs->r[1] = R32(0x8c082d1au, regs->r[15]+20u); regs->r[0] = 20u;
    regs->r[2] = S8(0x8c082d1eu, regs->r[1]+regs->r[0]);
    regs->r[1] = R32(0x8c082d20u, regs->r[15]+20u); regs->r[0] = 21u;
    regs->r[1] = S8(0x8c082d24u, regs->r[1]+regs->r[0]);
    regs->t = regs->r[2] >= regs->r[1]; regs->cycles += 8u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c082d4e; }
    regs->r[3] = R32(0x8c082d2au, regs->r[15]+20u); regs->r[0] = S16(0x8c082d2cu, regs->r[3]+14u);
    regs->r[0] |= 128u; W16(0x8c082d30u, regs->r[3]+14u, regs->r[0]);
    regs->r[3] = R32(0x8c082d32u, regs->r[15]+20u); regs->r[0] = S16(0x8c082d34u, regs->r[3]+14u);
    regs->r[0] &= 0xffffu; regs->r[3] = 0xc000u; regs->r[0] &= regs->r[3];
    regs->t = regs->r[0] == regs->r[3]; regs->cycles += 11u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c082d4a; }
    regs->r[2] = R32(0x8c082d40u, regs->r[15]+20u); regs->r[1] = 2176u;
    regs->r[0] = R32(0x8c082d44u, regs->r[2]+8u); regs->r[0] |= regs->r[1];
    W32(0x8c082d48u, regs->r[2]+8u, regs->r[0]); regs->cycles += 5u;
L_8c082d4a:
    regs->cycles += 2u; goto L_8c082d58;
L_8c082d4e:
    regs->r[3] = R32(0x8c082d4eu, regs->r[15]+20u); regs->r[2] = 0xff7fu;
    regs->r[0] = S16(0x8c082d52u, regs->r[3]+14u); regs->r[0] &= regs->r[2];
    W16(0x8c082d56u, regs->r[3]+14u, regs->r[0]); regs->cycles += 5u;
L_8c082d58:
    regs->r[0] = 0u; regs->r[15] += 32u;
    regs->pr = R32(0x8c082d5cu, regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef S8
#undef S16
#undef R32
#undef W8
#undef W16
#undef W32
#undef CALL
