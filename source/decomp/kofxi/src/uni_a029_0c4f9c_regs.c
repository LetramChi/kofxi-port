#include "uni.h"
#include <stdlib.h>

/* Private 32-byte frame plus the two saved dwords, the camera coordinate
 * pair and the two temporary pushes of each 0B16D4 call. The first effect is
 * forwarded from +16; the second one is stored at +12. Callees stay explicit
 * live-context callbacks. Entry only. */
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

/* 0x8C0C4F9C | uni_a029_0c4f9c_regs | lifted
 * Two effects centred on the 0x8C27CAA8/AA camera pair: the first at
 * (+320,+230), the second at the same x and y-512. Each node is tagged
 * u16[+234]=49, drives 0BCA62/0939B0, requests animation 10+8, copies the
 * parent placement word (+220 &63 |0x10000), variant 0x8C12CC72, the actor
 * byte +140, its 08D170 float at +4, and publishes u16[+614]=300. A null
 * first allocation returns 0 silently; a null second one releases the first
 * through 0B1788 and returns 0. Frame 32 bytes plus r8/pr; the healthy path
 * returns the first node. */
uint32_t uni_a029_0c4f9c_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C4F9Cu, fpu);
    regs->r[15] -= 4; W32(0x8c0c4f9cu, regs->r[15], regs->r[8]);
    regs->r[15] -= 4; W32(0x8c0c4f9eu, regs->r[15], regs->pr);
    regs->r[15] -= 32u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 31u;
    W8(0x8c0c4fa6u, regs->r[3], regs->r[4]);
    W32(0x8c0c4fa8u, regs->r[15] + 24u, regs->r[5]);
    W32(0x8c0c4faau, regs->r[15] + 20u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c4fb0u, regs->r[15] + 8u, regs->r[3]);
    regs->r[3] = 320u;
    regs->r[2] = 0x8c27caa8u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[2]);
    regs->r[0] += regs->r[3];
    W16(0x8c0c4fbau, regs->r[15] + 2u, regs->r[0]);
    regs->r[2] = 230u;
    regs->r[3] = 0x8c27caaau;
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3]);
    regs->r[1] += regs->r[2];
    W16(0x8c0c4fc4u, regs->r[15], regs->r[1]);
    regs->r[3] = 0u;
    regs->r[15] -= 4; W32(0x8c0c4fc8u, regs->r[15], regs->r[3]);
    regs->r[15] -= 4; W32(0x8c0c4fcau, regs->r[15], regs->r[3]);
    regs->r[7] = regs->r[3];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[3];
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 31u; INVOKE(0x8c0c4fd6u, 0x8c0b16d4u, 0x8c0c4fdau);
L_8c0c4fda:
    regs->r[15] += 8u;
    W32(0x8c0c4fdcu, regs->r[15] + 16u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c50c4; }
L_8c0c4fe4:
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c4fe8u, regs->r[15] + 4u, regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 49u;
    regs->r[0] = 234u;
    W16(0x8c0c4ff0u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[4] = 49u;
    regs->r[3] = 0x8c0bca62u;
    regs->cycles += 11u; INVOKE(0x8c0c4ff6u, 0x8c0bca62u, 0x8c0c4ffau);
L_8c0c4ffa:
    regs->r[6] = regs->r[0];
    regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 4u);
    regs->r[3] = 156u;
    regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c5006u, 0x8c0939b0u, 0x8c0c500au);
L_8c0c500a:
    regs->r[5] = R32(regs->r[15] + 4u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[0] = 31u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[4] += 8u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c501au, 0x8c0825e4u, 0x8c0c501eu);
L_8c0c501e:
    regs->cycles += 2u;
    goto L_8c0c504c;
L_8c0c504c:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c505au, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 220u;
    regs->r[2] = 0x00010000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c5066u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 0x8c12cc72u;
    regs->r[0] = 1512u;
    W32(0x8c0c506eu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[0] = 140u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    regs->r[0] = 140u;
    W8(0x8c0c507au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    W16(0x8c0c5080u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    W16(0x8c0c5086u, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c508eu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c5096u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 10u;
    W8(0x8c0c509cu, regs->r[3] + 8u, regs->r[0]);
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
    regs->cycles += 53u; INVOKE(0x8c0c50b2u, 0x8c08d170u, 0x8c0c50b6u);
L_8c0c50b6:
    ec94_store_fr0(fpu, memory, 0x8c0c50b6u, regs->r[8]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 300u;
    regs->r[0] = 614u;
    W16(0x8c0c50beu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 7u;
    goto L_8c0c50f0;
L_8c0c50c4:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c50f0:
    regs->r[2] = 0u;
    regs->r[15] -= 4; W32(0x8c0c50f2u, regs->r[15], regs->r[2]);
    regs->r[15] -= 4; W32(0x8c0c50f4u, regs->r[15], regs->r[2]);
    regs->r[7] = regs->r[2];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[2];
    regs->r[4] = R32(regs->r[15] + 32u);
    regs->r[3] = 0x8c0b16d4u;
    regs->cycles += 10u; INVOKE(0x8c0c5100u, 0x8c0b16d4u, 0x8c0c5104u);
L_8c0c5104:
    regs->r[15] += 8u;
    W32(0x8c0c5106u, regs->r[15] + 12u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->t = (regs->r[3] & regs->r[3]) == 0u;
    regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c51fe; }
L_8c0c510e:
    regs->r[3] = R32(regs->r[15] + 12u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c5112u, regs->r[15] + 4u, regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 49u;
    regs->r[0] = 234u;
    W16(0x8c0c511au, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[4] = 49u;
    regs->r[3] = 0x8c0bca62u;
    regs->cycles += 11u; INVOKE(0x8c0c5120u, 0x8c0bca62u, 0x8c0c5124u);
L_8c0c5124:
    regs->r[6] = regs->r[0];
    regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 4u);
    regs->r[3] = 156u;
    regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c5130u, 0x8c0939b0u, 0x8c0c5134u);
L_8c0c5134:
    regs->r[5] = R32(regs->r[15] + 4u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[0] = 31u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[4] += 8u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c5144u, 0x8c0825e4u, 0x8c0c5148u);
L_8c0c5148:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c5156u, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 220u;
    regs->r[2] = 0x00010000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c5162u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 0x8c12cc72u;
    regs->r[0] = 1512u;
    W32(0x8c0c516au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[0] = 140u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    regs->r[0] = 140u;
    W8(0x8c0c5176u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    W16(0x8c0c517cu, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = (uint32_t)(-512);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] += regs->r[2];
    W16(0x8c0c5186u, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c518eu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->cycles += 39u;
    goto L_8c0c51cc;
L_8c0c51cc:
    regs->r[1] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c51d0u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 10u;
    W8(0x8c0c51d6u, regs->r[3] + 8u, regs->r[0]);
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
    regs->cycles += 18u; INVOKE(0x8c0c51ecu, 0x8c08d170u, 0x8c0c51f0u);
L_8c0c51f0:
    ec94_store_fr0(fpu, memory, 0x8c0c51f0u, regs->r[8]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 300u;
    regs->r[0] = 614u;
    W16(0x8c0c51f8u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 7u;
    goto L_8c0c5212;
L_8c0c51fe:
    regs->r[4] = R32(regs->r[15] + 16u);
    regs->r[3] = 0x8c0b1788u;
    regs->cycles += 4u; INVOKE(0x8c0c5202u, 0x8c0b1788u, 0x8c0c5206u);
L_8c0c5206:
    regs->r[0] = 0u;
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c5212:
    regs->r[0] = R32(regs->r[15] + 16u);
    regs->r[15] += 32u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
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
