#include "uni.h"
#include <stdlib.h>

/* Private 48-byte frame plus the two saved dwords, the four node slots at
 * +12..+27, the loop counter at +32 and the release counter at +28. Both loop
 * back-edges keep the emitted interrupt poll through the caller callback.
 * Callees stay explicit live-context callbacks. Entry only. */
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

/* 0x8C0C4D9C | uni_a029_0c4d9c_regs | lifted
 * Up to four effects centred on the camera words: x starts at camera+320 and
 * is shifted by -84 when the actor byte +140 has bit 1 (else +84) per
 * iteration, y at camera+230+256. Each node is tagged u16[+234]=49, driven by
 * 0BCA62/0939B0, requests animation 10+6, copies the parent word
 * (+220 &63 |0x10000), variant 0x8C12CC6E, the actor byte +140 and the
 * 08D170 float, then calls 0BF808(0) and publishes u16[+614]=60. A null
 * allocation releases the nodes already built through 0B1788 and returns 0;
 * the healthy loop returns the first slot. Frame 48 bytes plus r8/pr. */
uint32_t uni_a029_0c4d9c_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C4D9Cu, fpu);
    regs->r[15] -= 4; W32(0x8c0c4d9cu, regs->r[15], regs->r[8]);
    regs->r[15] -= 4; W32(0x8c0c4d9eu, regs->r[15], regs->pr);
    regs->r[15] -= 48u;
    regs->r[3] = regs->r[15];
    regs->r[3] += 47u;
    W8(0x8c0c4da6u, regs->r[3], regs->r[4]);
    W32(0x8c0c4da8u, regs->r[15] + 40u, regs->r[5]);
    W32(0x8c0c4daau, regs->r[15] + 36u, regs->r[6]);
    regs->r[2] = R32(regs->r[15] + 40u);
    regs->r[3] = R32(regs->r[2] + 16u);
    W32(0x8c0c4db0u, regs->r[15] + 8u, regs->r[3]);
    regs->r[3] = 320u;
    regs->r[2] = 0x8c27caa8u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[2]);
    regs->r[0] += regs->r[3];
    W16(0x8c0c4dbau, regs->r[15] + 2u, regs->r[0]);
    regs->r[2] = 230u;
    regs->r[3] = 0x8c27caaau;
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[3]);
    regs->r[1] += regs->r[2];
    W16(0x8c0c4dc4u, regs->r[15], regs->r[1]);
    regs->r[3] = 0u;
    W32(0x8c0c4dc8u, regs->r[15] + 32u, regs->r[3]);
    regs->cycles += 25u;
    goto L_8c0c4f78;
L_8c0c4ddc:
    regs->r[2] = R32(regs->r[15] + 32u);
    regs->r[2] <<= 2;
    regs->r[3] = regs->r[15];
    regs->r[3] += 12u;
    regs->r[2] += regs->r[3];
    regs->r[8] = regs->r[2];
    regs->r[1] = 0u;
    regs->r[15] -= 4; W32(0x8c0c4deau, regs->r[15], regs->r[1]);
    regs->r[15] -= 4; W32(0x8c0c4decu, regs->r[15], regs->r[1]);
    regs->r[7] = regs->r[1];
    regs->r[6] = 0x8c0c6056u;
    regs->r[5] = regs->r[1];
    regs->r[4] = R32(regs->r[15] + 48u);
    regs->r[2] = 0x8c0b16d4u;
    regs->cycles += 16u; INVOKE(0x8c0c4df8u, 0x8c0b16d4u, 0x8c0c4dfcu);
L_8c0c4dfc:
    regs->r[15] += 8u;
    W32(0x8c0c4dfeu, regs->r[8], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 32u);
    regs->r[3] <<= 2;
    regs->r[2] = regs->r[15];
    regs->r[2] += 12u;
    regs->r[3] += regs->r[2];
    regs->r[1] = R32(regs->r[3]);
    regs->t = (regs->r[1] & regs->r[1]) == 0u;
    regs->cycles += 10u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4f02; }
L_8c0c4e10:
    regs->r[1] = R32(regs->r[15] + 32u);
    regs->r[1] <<= 2;
    regs->r[1] += regs->r[2];
    regs->r[3] = R32(regs->r[1]);
    regs->r[0] = R32(regs->r[3] + 16u);
    W32(0x8c0c4e1au, regs->r[15] + 4u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 49u;
    regs->r[0] = 234u;
    W16(0x8c0c4e22u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[4] = 49u;
    regs->r[3] = 0x8c0bca62u;
    regs->cycles += 14u; INVOKE(0x8c0c4e28u, 0x8c0bca62u, 0x8c0c4e2cu);
L_8c0c4e2c:
    regs->r[6] = regs->r[0];
    regs->r[5] = 0x8c12afecu;
    regs->r[4] = R32(regs->r[15] + 4u);
    regs->r[3] = 156u;
    regs->r[4] += regs->r[3];
    regs->r[2] = 0x8c0939b0u;
    regs->cycles += 8u; INVOKE(0x8c0c4e38u, 0x8c0939b0u, 0x8c0c4e3cu);
L_8c0c4e3c:
    regs->r[5] = R32(regs->r[15] + 4u);
    regs->r[3] = 616u;
    regs->r[5] += regs->r[3];
    regs->r[0] = 47u;
    regs->r[4] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[4] &= 0xffu;
    regs->r[4] += 6u;
    regs->r[2] = 0x8c0825e4u;
    regs->cycles += 10u; INVOKE(0x8c0c4e4cu, 0x8c0825e4u, 0x8c0c4e50u);
L_8c0c4e50:
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = R32(regs->r[15] + 8u);
    regs->r[1] = 220u;
    regs->r[0] = R32(regs->r[1] + regs->r[0]);
    regs->r[0] &= 63u;
    regs->r[2] = 220u;
    regs->r[2] += regs->r[3];
    W32(0x8c0c4e5eu, regs->r[2], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 220u;
    regs->r[2] = 0x00010000u;
    regs->r[1] = R32(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W32(0x8c0c4e6au, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[1] = 0x8c12cc6eu;
    regs->r[0] = 1512u;
    W32(0x8c0c4e72u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[0] = 140u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[2] + regs->r[0]);
    regs->r[0] = 140u;
    W8(0x8c0c4e7eu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    W16(0x8c0c4e84u, regs->r[3], regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->cycles += 31u;
    goto L_8c0c4ebc;
L_8c0c4ebc:
    W16(0x8c0c4ebcu, regs->r[3] + 2u, regs->r[0]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0x0000ffffu;
    regs->r[0] = 242u;
    W16(0x8c0c4ec4u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[2] = 0u;
    regs->r[0] = 1504u;
    W16(0x8c0c4eccu, regs->r[3] + regs->r[0], regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 4u);
    regs->r[0] = 10u;
    W8(0x8c0c4ed2u, regs->r[3] + 8u, regs->r[0]);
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
    regs->cycles += 24u; INVOKE(0x8c0c4ee8u, 0x8c08d170u, 0x8c0c4eecu);
L_8c0c4eec:
    ec94_store_fr0(fpu, memory, 0x8c0c4eecu, regs->r[8]);
    regs->r[4] = 0u;
    regs->r[3] = 0x8c0bf808u;
    regs->cycles += 5u; INVOKE(0x8c0c4ef2u, 0x8c0bf808u, 0x8c0c4ef6u);
L_8c0c4ef6:
    regs->r[2] = R32(regs->r[15] + 4u);
    regs->r[3] = 60u;
    regs->r[0] = 614u;
    W16(0x8c0c4efcu, regs->r[2] + regs->r[0], regs->r[3]);
    regs->cycles += 6u;
    goto L_8c0c4f34;
L_8c0c4f02:
    regs->r[1] = R32(regs->r[15] + 32u);
    W32(0x8c0c4f04u, regs->r[15] + 28u, regs->r[1]);
    regs->cycles += 4u;
    goto L_8c0c4f22;
L_8c0c4f0a:
    regs->r[4] = R32(regs->r[15] + 28u);
    regs->r[4] <<= 2;
    regs->r[3] = regs->r[15];
    regs->r[3] += 12u;
    regs->r[4] += regs->r[3];
    regs->r[4] = R32(regs->r[4]);
    regs->r[2] = 0x8c0b1788u;
    regs->cycles += 9u; INVOKE(0x8c0c4f18u, 0x8c0b1788u, 0x8c0c4f1cu);
L_8c0c4f1c:
    regs->r[3] = R32(regs->r[15] + 28u);
    regs->r[3] -= 1u;
    W32(0x8c0c4f20u, regs->r[15] + 28u, regs->r[3]);
    regs->cycles += 3u;
L_8c0c4f22:
    regs->r[2] = R32(regs->r[15] + 28u);
    regs->t = (int32_t)regs->r[2] > 0;
    regs->cycles += 3u;
    if (regs->t) { regs->cycles += 1u; if (calls->poll) calls->poll(calls->context, 0x8c0c4f0au, fpu); goto L_8c0c4f0a; }
L_8c0c4f28:
    regs->r[0] = 0u;
    regs->r[15] += 48u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4;
    regs->r[8] = R32(regs->r[15]); regs->r[15] += 4;
    regs->cycles += 6u; regs->pc = regs->pr;
    return regs->r[0];
L_8c0c4f34:
    regs->r[0] = R32(regs->r[15] + 4u);
    regs->r[1] = 140u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[1] + regs->r[0]);
    regs->r[0] &= 0xffu;
    regs->t = (regs->r[0] & 2u) == 0u;
    regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4f64; }
L_8c0c4f40:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[0] -= 84u;
    W16(0x8c0c4f44u, regs->r[15] + 2u, regs->r[0]);
    regs->cycles += 5u;
    goto L_8c0c4f6a;
L_8c0c4f64:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[0] += 84u;
    W16(0x8c0c4f68u, regs->r[15] + 2u, regs->r[0]);
    regs->cycles += 3u;
L_8c0c4f6a:
    regs->r[3] = 256u;
    regs->r[2] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[2] += regs->r[3];
    W16(0x8c0c4f70u, regs->r[15], regs->r[2]);
    regs->r[1] = R32(regs->r[15] + 32u);
    regs->r[1] += 1u;
    W32(0x8c0c4f76u, regs->r[15] + 32u, regs->r[1]);
    regs->cycles += 7u;
L_8c0c4f78:
    regs->r[3] = 4u;
    regs->r[2] = R32(regs->r[15] + 32u);
    regs->t = (int32_t)regs->r[2] >= (int32_t)regs->r[3];
    regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c4f84; }
L_8c0c4f80:
    regs->cycles += 2u;
    if (calls->poll) calls->poll(calls->context, 0x8c0c4ddcu, fpu);
    goto L_8c0c4ddc;
L_8c0c4f84:
    regs->r[0] = R32(regs->r[15] + 12u);
    regs->r[15] += 48u;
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
