#include "uni.h"
#include <stdlib.h>

/* Private 28-byte frame plus the two saved dwords, the camera coordinate
 * pair and the two temporary pushes of the 0B16D4 call. The slot registration
 * at 0x8C35BE08 happens on both the allocated and the null path. Callees stay
 * explicit live-context callbacks. Entry only. */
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

/* 0x8C0C59E0 | uni_a029_0c59e0_regs | lifted
 * Spawn registered by slot: the node is placed at (+320,+424) from the
 * camera words, tagged u16[+234]=49, driven by 0825E4 with animation 170,
 * given the parent placement word (+220 &63 |0x1000), variant 0x8C12CC85, the
 * actor byte +140, u16[+1516]=310 when that byte has bit 1 set and 330
 * otherwise, u16[+1518]=424 and the 08D170 float. Both exits store the node
 * (null on allocation failure) at 0x8C35BE08 + ((parent+220 &12)>>2)*36 and
 * return it. Frame 28 bytes plus r8/pr; three live call sites. */
uint32_t uni_a029_0c59e0_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C59E0u, fpu);
    regs->r[15] -= 4; W32(0x8c0c59e0u, regs->r[15], regs->r[8]);
    regs->r[15] -= 4; W32(0x8c0c59e2u, regs->r[15], regs->pr);
    regs->r[15] -= 28u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 27u;
    W8(0x8c0c59eau, regs->r[3], regs->r[4]);
    W32(0x8c0c59ecu, regs->r[15] + 20u, regs->r[5]);
    W32(0x8c0c59eeu, regs->r[15] + 16u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 20u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c59f4u, regs->r[15] + 8u, regs->r[3]);
    regs->r[3] = 320u;
    regs->r[2] = 0x8c27caa8u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[2]);
    regs->r[0] += regs->r[3];
    W16(0x8c0c59feu, regs->r[15] + 2u, regs->r[0]);
    regs->r[2] = 424u;
    regs->r[3] = 0x8c27caaau;
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3]);
    regs->r[1] += regs->r[2];
    W16(0x8c0c5a08u, regs->r[15], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 8u);
    regs->r[15] -= 4; W32(0x8c0c5a0cu, regs->r[15], regs->r[3]);
    regs->r[3] = 0u;
    regs->r[15] -= 4; W32(0x8c0c5a10u, regs->r[15], regs->r[3]);
    regs->r[7] = regs->r[3];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[3];
    regs->r[4] = R32(regs->r[15] + 28u);
    regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 32u; INVOKE(0x8c0c5a1cu, 0x8c0b16d4u, 0x8c0c5a20u);
L_8c0c5a20:
    regs->r[15] += 8u;
    W32(0x8c0c5a22u, regs->r[15] + 12u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5aec; }
L_8c0c5a2a:
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c5a2eu, regs->r[15] + 4u, regs->r[2]);
    regs->r[5] = R32(regs->r[15] + 4u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[4] = 170u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c5a3au, 0x8c0825e4u, 0x8c0c5a3eu);
L_8c0c5a3e:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c5a4cu, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 220u;
    regs->r[2] = 4096u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c5a58u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 16u;
    goto L_8c0c5a80;
L_8c0c5a80:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 0x8c12cc85u;
    regs->r[0] = 1512u;
    W32(0x8c0c5a86u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    W16(0x8c0c5a8cu, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    W16(0x8c0c5a92u, regs->r[3] + 2u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[1] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->t = (regs->r[0] & 2u) == 0u;
    regs->cycles += 16u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c5aac; }
L_8c0c5aa0:
    regs->r[2] = R32(regs->r[15] + 4u);
    regs->r[3] = 310u;
    regs->r[0] = 1516u;
    W16(0x8c0c5aa6u, regs->r[2] + regs->r[0], regs->r[3]);
    regs->cycles += 6u;
    goto L_8c0c5ab4;
L_8c0c5aac:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 330u;
    regs->r[0] = 1516u;
    W16(0x8c0c5ab2u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 4u;
L_8c0c5ab4:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 424u;
    regs->r[0] = 1518u;
    W16(0x8c0c5abau, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c5ac2u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c5acau, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 10u;
    W8(0x8c0c5ad0u, regs->r[3] + 8u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[8] = regs->r[3];
    regs->r[8] += 4u;
    regs->r[5] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[5] + 8u);
    regs->r[5] = regs->r[0];
    regs->r[4] = R32(regs->r[15] + 4u);
    regs->r[0] = 220u;
    regs->r[4] = R32(regs->r[4] + regs->r[0]);
    regs->r[3] = 0x8c08d170u;
    regs->cycles += 27u; INVOKE(0x8c0c5ae6u, 0x8c08d170u, 0x8c0c5aeau);
L_8c0c5aea:
    ec94_store_fr0(fpu, memory, 0x8c0c5aeau, regs->r[8]);
    regs->cycles += 1u;
L_8c0c5aec:
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 12u;
    regs->r[0] >>= 2;
    regs->r[3] = regs->r[0];
    regs->r[0] <<= 2;
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    regs->r[0] += regs->r[3];
    regs->r[0] <<= 2;
    regs->r[2] = R32(regs->r[15] + 12u);
    regs->r[3] = 0x8c35be08u;
    regs->r[3] += regs->r[0];
    W32(0x8c0c5b06u, regs->r[3], regs->r[2]);
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[15] += 28u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 20u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef INVOKE
