#include "uni.h"
#include <stdlib.h>

/* This transcription deliberately retains the private frame: 0BF808/010978
 * exposes its earlier contents through command RAM. Do not replace spills by
 * host locals or call a callee with a fresh register context here. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(call_pc,target,ret) do { regs->pr = (ret); regs->pc = (call_pc); \
    calls->invoke(calls->context, (target), fpu); } while (0)

static void resource_store_fr0(UniExtraFpuRegs *fpu, const UniExtraMemory *memory,
                               uint32_t pc, uint32_t address)
{
    if ((fpu->fpscr & (1u << 20)) != 0u) {
        const uint32_t high = fpu->fr[0], low = fpu->fr[1];
        /* The emitted write_pair uses two ordinary stores, high half first. */
        memory->write32_plain(memory->context, address, high);
        memory->write32_plain(memory->context, address + 4u, low);
    } else W32(pc, address, fpu->fr[0]);
}

/* 0x8C0C3B34 | uni_a029_0c3b34_regs | lifted
 * Integer/FPU state, exact memory-access forms and emitted cycle charges.
 * All ten callee targets remain explicit through the live-context callback.
 * Entry only: the generated unit's internal resume dispatch is not reproduced. */
uint32_t uni_a029_0c3b34_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                            const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C3B34u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c3b34u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4u; W32(0x8c0c3b36u, regs->r[15], regs->pr);
    regs->r[15] -= 44u;
    regs->r[3] = regs->r[15]; regs->r[3] += 43u;
    W8(0x8c0c3b3eu, regs->r[3], regs->r[4]);
    W32(0x8c0c3b40u, regs->r[15] + 36u, regs->r[5]);
    W32(0x8c0c3b42u, regs->r[15] + 32u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 36u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c3b48u, regs->r[15] + 20u, regs->r[3]);
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 15u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c3b5a; }
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c3b5e;
L_8c0c3b5a:
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c3b5e:
    W32(0x8c0c3b5eu, regs->r[15] + 32u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c3b70; }
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c3b74;
L_8c0c3b70:
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c3b74:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c3b76u, regs->r[15] + 10u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c3b88; }
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c3b8c;
L_8c0c3b88:
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c3b8c:
    W32(0x8c0c3b8cu, regs->r[15] + 32u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c3b9e; }
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c3ba2;
L_8c0c3b9e:
    regs->r[0] = R32(regs->r[15] + 32u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c3ba2:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c3ba4u, regs->r[15] + 8u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 10u);
    W16(0x8c0c3ba8u, regs->r[15] + 6u, regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    W16(0x8c0c3bacu, regs->r[15] + 4u, regs->r[0]);
    regs->r[6] = regs->r[15]; regs->r[6] += 8u;
    regs->r[5] = regs->r[15]; regs->r[5] += 10u;
    regs->r[4] = R32(regs->r[15] + 20u); regs->r[3] = 0x8c0bf2b8u;
    regs->cycles += 14u; INVOKE(0x8c0c3bbau, 0x8c0bf2b8u, 0x8c0c3bbeu);
    regs->t = (regs->r[0] & regs->r[0]) == 0u; regs->cycles += 2u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3bce; }
    regs->r[0] = 0u; goto finish;
L_8c0c3bce:
    regs->r[3] = 0u;
    regs->r[15] -= 4u; W32(0x8c0c3bd0u, regs->r[15], regs->r[3]);
    regs->r[15] -= 4u; W32(0x8c0c3bd2u, regs->r[15], regs->r[3]);
    regs->r[7] = regs->r[3]; regs->r[6] = 0x8c0c6056u; regs->r[5] = regs->r[3];
    regs->r[4] = R32(regs->r[15] + 44u); regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 10u; INVOKE(0x8c0c3bdeu, 0x8c0b16d4u, 0x8c0c3be2u);
    regs->r[15] += 8u; W32(0x8c0c3be4u, regs->r[15] + 28u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 28u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u; regs->cycles += 5u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3bf0; }
    regs->cycles += 2u; goto first_failed;
L_8c0c3bf0:
    regs->r[3] = R32(regs->r[15] + 28u); regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c3bf4u, regs->r[15] + 12u, regs->r[2]);
    regs->r[0] = 43u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[0] &= 255u; regs->t = regs->r[0] == 74u; regs->cycles += 8u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3c24; }
    regs->r[5] = R32(regs->r[15] + 12u); regs->r[3] = 616u;
    regs->r[5] += regs->r[3]; regs->r[4] = 67u; regs->r[2] = 0x8c0825e4u;
    regs->cycles += 7u; INVOKE(0x8c0c3c0au, 0x8c0825e4u, 0x8c0c3c0eu);
    regs->cycles += 2u; goto L_8c0c3c60;
L_8c0c3c24:
    regs->r[2] = R32(regs->r[15] + 12u); regs->r[3] = 49u; regs->r[0] = 234u;
    W16(0x8c0c3c2au, regs->r[2] + regs->r[0], regs->r[3]);
    regs->r[4] = 49u; regs->r[3] = 0x8c0bca62u;
    regs->cycles += 8u; INVOKE(0x8c0c3c30u, 0x8c0bca62u, 0x8c0c3c34u);
    regs->r[6] = regs->r[0]; regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 12u); regs->r[3] = 156u;
    regs->r[4] += regs->r[3]; regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c3c40u, 0x8c0939b0u, 0x8c0c3c44u);
    regs->r[5] = R32(regs->r[15] + 12u); regs->r[3] = 616u; regs->r[5] += regs->r[3];
    regs->r[0] = 43u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 255u; regs->r[2] = 0xffc6u; regs->r[4] += regs->r[2];
    regs->r[1] = regs->r[4]; regs->t = regs->r[4] >> 31; regs->r[4] <<= 1;
    regs->r[4] += regs->r[1]; regs->r[1] = 0x8c0825e4u;
    regs->cycles += 14u; INVOKE(0x8c0c3c5cu, 0x8c0825e4u, 0x8c0c3c60u);
L_8c0c3c60:
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[2] = 0x8c12cac5u; regs->r[0] = 1512u;
    W32(0x8c0c3c66u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[1] = 220u; regs->r[0] = R32(regs->r[1] + regs->r[0]); regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c3c76u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 220u; regs->r[2] = 0x10000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]); regs->r[1] |= regs->r[2];
    W32(0x8c0c3c82u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 140u; regs->r[1] = 253u;
    regs->r[2] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[2] &= regs->r[1]; W8(0x8c0c3c8eu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 140u; regs->r[3] += regs->r[0];
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[2] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]); regs->r[0] &= 2u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3]); regs->r[1] |= regs->r[0];
    W8(0x8c0c3ca2u, regs->r[3], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[1] = 65535u; regs->r[0] = 242u;
    W16(0x8c0c3caau, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[1] = 0u; regs->r[0] = 1504u;
    W16(0x8c0c3cb2u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 10u);
    W16(0x8c0c3cb8u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    W16(0x8c0c3cbeu, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 10u;
    W8(0x8c0c3cc4u, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[8] = regs->r[3]; regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u); regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 12u); regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]); regs->cycles += 62u;
    regs->r[3] = 0x8c08d170u; regs->cycles += 3u;
    INVOKE(0x8c0c3d12u, 0x8c08d170u, 0x8c0c3d16u);
    resource_store_fr0(fpu, memory, 0x8c0c3d16u, regs->r[8]);
    regs->cycles += 3u; goto L_8c0c3d28;
first_failed:
    regs->r[0] = 0u; goto finish;
L_8c0c3d28:
    regs->r[2] = 0u;
    regs->r[15] -= 4u; W32(0x8c0c3d2au, regs->r[15], regs->r[2]);
    regs->r[15] -= 4u; W32(0x8c0c3d2cu, regs->r[15], regs->r[2]);
    regs->r[7] = regs->r[2]; regs->r[6] = 0x8c0c6056u; regs->r[5] = regs->r[2];
    regs->r[4] = R32(regs->r[15] + 44u); regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 10u; INVOKE(0x8c0c3d38u, 0x8c0b16d4u, 0x8c0c3d3cu);
    regs->r[15] += 8u; W32(0x8c0c3d3eu, regs->r[15] + 24u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 24u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u; regs->cycles += 5u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3d4a; }
    regs->cycles += 2u; goto second_failed;
L_8c0c3d4a:
    regs->r[3] = R32(regs->r[15] + 24u); regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c3d4eu, regs->r[15] + 12u, regs->r[2]);
    regs->r[0] = 43u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]); regs->r[0] &= 255u;
    regs->t = regs->r[0] == 74u; regs->cycles += 8u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3d80; }
    regs->r[5] = R32(regs->r[15] + 12u); regs->r[3] = 616u;
    regs->r[5] += regs->r[3]; regs->r[4] = 68u; regs->r[2] = 0x8c0825e4u;
    regs->cycles += 7u; INVOKE(0x8c0c3d64u, 0x8c0825e4u, 0x8c0c3d68u);
    regs->cycles += 2u; goto L_8c0c3dbe;
L_8c0c3d80:
    regs->r[2] = R32(regs->r[15] + 12u); regs->r[3] = 49u; regs->r[0] = 234u;
    W16(0x8c0c3d86u, regs->r[2] + regs->r[0], regs->r[3]);
    regs->r[4] = 49u; regs->r[3] = 0x8c0bca62u;
    regs->cycles += 8u; INVOKE(0x8c0c3d8cu, 0x8c0bca62u, 0x8c0c3d90u);
    regs->r[6] = regs->r[0]; regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 12u); regs->r[3] = 156u; regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c3d9cu, 0x8c0939b0u, 0x8c0c3da0u);
    regs->r[5] = R32(regs->r[15] + 12u); regs->r[3] = 616u; regs->r[5] += regs->r[3];
    regs->r[0] = 43u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]); regs->r[4] &= 255u;
    regs->r[2] = 0xffc6u; regs->r[4] += regs->r[2]; regs->r[1] = regs->r[4];
    regs->t = regs->r[4] >> 31; regs->r[4] <<= 1; regs->r[4] += regs->r[1]; regs->r[4] += 1u;
    regs->r[1] = 0x8c0825e4u;
    regs->cycles += 15u; INVOKE(0x8c0c3dbau, 0x8c0825e4u, 0x8c0c3dbeu);
L_8c0c3dbe:
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[2] = 0x8c12cac5u; regs->r[0] = 1512u;
    W32(0x8c0c3dc4u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = R32(regs->r[15] + 20u);
    regs->r[1] = 220u; regs->r[0] = R32(regs->r[1] + regs->r[0]); regs->r[0] &= 63u;
    regs->r[2] = 220u; regs->r[2] += regs->r[3];
    W32(0x8c0c3dd4u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 220u; regs->r[2] = 0x10000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]); regs->r[1] |= regs->r[2];
    W32(0x8c0c3de0u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 140u; regs->r[1] = 253u;
    regs->r[2] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]); regs->r[2] &= regs->r[1];
    W8(0x8c0c3decu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 140u; regs->r[3] += regs->r[0];
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[2] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]); regs->r[0] &= 2u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3]); regs->r[1] |= regs->r[0];
    W8(0x8c0c3e00u, regs->r[3], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[1] = 65535u; regs->r[0] = 242u;
    W16(0x8c0c3e08u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[1] = 0u; regs->r[0] = 1504u;
    W16(0x8c0c3e10u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 10u);
    W16(0x8c0c3e16u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 8u);
    W16(0x8c0c3e1cu, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[0] = 9u;
    W8(0x8c0c3e22u, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u); regs->r[8] = regs->r[3]; regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 12u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u); regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 12u); regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]); regs->cycles += 62u;
    regs->r[3] = 0x8c08d170u; regs->cycles += 3u;
    INVOKE(0x8c0c3e6eu, 0x8c08d170u, 0x8c0c3e72u);
    resource_store_fr0(fpu, memory, 0x8c0c3e72u, regs->r[8]);
    regs->r[4] = 0u; regs->r[3] = 0x8c0bf808u;
    regs->cycles += 5u; INVOKE(0x8c0c3e78u, 0x8c0bf808u, 0x8c0c3e7cu);
    regs->cycles += 2u; goto L_8c0c3e94;
second_failed:
    regs->r[4] = R32(regs->r[15] + 28u); regs->r[3] = 0x8c0b1788u;
    regs->cycles += 4u; INVOKE(0x8c0c3e84u, 0x8c0b1788u, 0x8c0c3e88u);
    regs->r[0] = 0u; goto finish;
L_8c0c3e94:
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[1] = 1436u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1] + regs->r[0]); regs->r[0] &= 255u;
    regs->t = (regs->r[0] & 4u) == 0u; regs->cycles += 6u;
    if (!regs->t) { regs->cycles += 1u; goto L_8c0c3eb4; }
    regs->r[5] = 0u; regs->r[0] = 43u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]); regs->r[4] &= 255u;
    regs->r[4] -= 23u; regs->r[3] = 256u; regs->r[4] |= regs->r[3]; regs->r[2] = 0x8c0a2060u;
    regs->cycles += 10u; INVOKE(0x8c0c3eb0u, 0x8c0a2060u, 0x8c0c3eb4u);
L_8c0c3eb4:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u); regs->r[6] = regs->r[0];
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u); regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 28u); regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 8u; INVOKE(0x8c0c3ec0u, 0x8c0c62d6u, 0x8c0c3ec4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 4u); regs->r[6] = regs->r[0];
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 6u); regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 24u); regs->r[3] = 0x8c0c62d6u;
    regs->cycles += 8u; INVOKE(0x8c0c3ed0u, 0x8c0c62d6u, 0x8c0c3ed4u);
    regs->r[0] = R32(regs->r[15] + 28u);
finish:
    regs->r[15] += 44u;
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
