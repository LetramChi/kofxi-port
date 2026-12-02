#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the dispatcher's private frame and every emitted
 * memory form. The low-selector call site routes 0x8C0C3B34 to the verified
 * register body, which needs the same live register file and frame; every other
 * target stays an original guest callback. */
#define R8(a) memory->read_fast(memory->context, (a), 8u)
#define R16(a) memory->read_fast(memory->context, (a), 16u)
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W8(pc,a,v) memory->write(memory->context, (pc), (a), (uint8_t)(v), 8u)
#define W16(pc,a,v) memory->write(memory->context, (pc), (a), (uint16_t)(v), 16u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define INVOKE(call_pc,target,ret) do { regs->pr = (ret); regs->pc = (call_pc); \
    calls->invoke(calls->context, (target), fpu); } while (0)

/* 0x8C0C6338 | uni_a029_0c6338_regs | lifted
 * Integer state, exact memory-access forms and emitted cycle charges. The four
 * callee call sites stay explicit through the live-context callbacks. At the
 * low-selector site (0x8c0c647e) target 0x8C0C3B34 is routed to the verified
 * register body uni_a029_0c3b34_regs by the caller's override table, exactly as
 * the emitted code routes it; every other target stays an original guest call.
 * Entry only: the generated unit's internal resume dispatch is not reproduced. */
uint32_t uni_a029_0c6338_regs(UniExtraFpuRegs *fpu, const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs = &fpu->integer;
    if (!calls || !calls->invoke || !memory || !memory->read_fast ||
        !memory->write || !memory->write32_plain) abort();
    if (calls->poll) calls->poll(calls->context, 0x8C0C6338u, fpu);
    regs->r[15] -= 4u; W32(0x8c0c6338u, regs->r[15], regs->pr);
    regs->r[15] -= 36u;
    regs->r[3] = regs->r[15]; regs->r[3] += 34u;
    W16(0x8c0c6340u, regs->r[3], regs->r[4]);
    regs->r[2] = 0u;
    W32(0x8c0c6344u, regs->r[15] + 24u, regs->r[2]);
    regs->r[0] = 34u;
    regs->r[0] = (uint32_t)(int32_t)(int8_t)R8(regs->r[15] + regs->r[0]);
    regs->r[0] &= 255u;
    W16(0x8c0c634cu, regs->r[15] + 14u, regs->r[0]);
    W16(0x8c0c634eu, regs->r[15] + 10u, regs->r[0]);
    regs->r[3] = 0x0000ff00u;
    regs->r[0] = 34u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + regs->r[0]);
    regs->r[0] &= regs->r[3];
    W16(0x8c0c6358u, regs->r[15] + 12u, regs->r[0]);
    regs->r[0] = regs->r[15]; regs->r[0] += 40u; regs->r[0] += 4u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 22u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6370; }
L_8c0c6364:
    regs->r[1] = regs->r[15]; regs->r[1] += 40u;
    regs->r[2] = regs->r[1]; regs->r[2] += 8u;
    regs->cycles += 6u; goto L_8c0c6378;
L_8c0c6370:
    regs->r[0] = regs->r[15]; regs->r[0] += 40u;
    regs->r[2] = regs->r[0]; regs->r[2] += 4u;
    regs->cycles += 4u;
L_8c0c6378:
    W32(0x8c0c6378u, regs->r[15] + 4u, regs->r[2]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 12u);
    regs->r[0] &= 0xffffu; regs->r[3] = 4096u;
    regs->t = (regs->r[0] & regs->r[3]) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6404; }
L_8c0c6384:
    regs->r[0] = regs->r[2]; regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 4u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6394; }
L_8c0c638c:
    regs->r[0] = regs->r[2]; regs->r[0] += 4u;
    regs->cycles += 4u; goto L_8c0c6398;
L_8c0c6394:
    regs->r[0] = regs->r[2]; regs->r[0] += 2u;
    regs->cycles += 2u;
L_8c0c6398:
    W32(0x8c0c6398u, regs->r[15] + 4u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 4u); regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c63b0; }
L_8c0c63a2:
    regs->r[0] = R32(regs->r[15] + 4u); regs->r[0] -= 4u;
    regs->cycles += 4u; goto L_8c0c63b4;
L_8c0c63b0:
    regs->r[0] = R32(regs->r[15] + 4u); regs->r[0] -= 2u;
    regs->cycles += 2u;
L_8c0c63b4:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[0]);
    W16(0x8c0c63b6u, regs->r[15] + 2u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 4u); regs->r[0] += 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 6u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c63c8; }
L_8c0c63c0:
    regs->r[3] = R32(regs->r[15] + 4u); regs->r[3] += 4u;
    regs->cycles += 4u; goto L_8c0c63cc;
L_8c0c63c8:
    regs->r[3] = R32(regs->r[15] + 4u); regs->r[3] += 2u;
    regs->cycles += 2u;
L_8c0c63cc:
    W32(0x8c0c63ccu, regs->r[15] + 4u, regs->r[3]);
    regs->r[0] = regs->r[3]; regs->r[0] -= 2u;
    regs->t = (regs->r[0] & 3u) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c63de; }
L_8c0c63d6:
    regs->r[2] = regs->r[3]; regs->r[2] -= 4u;
    regs->cycles += 4u; goto L_8c0c63e2;
L_8c0c63de:
    regs->r[2] = regs->r[3]; regs->r[2] -= 2u;
    regs->cycles += 2u;
L_8c0c63e2:
    regs->r[1] = (uint32_t)(int32_t)(int16_t)R16(regs->r[2]);
    W16(0x8c0c63e4u, regs->r[15], regs->r[1]);
    regs->r[3] = 0x0000efffu;
    regs->r[0] = 34u;
    regs->r[2] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + regs->r[0]);
    regs->r[2] &= regs->r[3];
    regs->r[0] = 34u;
    W16(0x8c0c63f0u, regs->r[15] + regs->r[0], regs->r[2]);
    regs->r[7] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 2u);
    regs->r[6] = regs->r[0];
    regs->r[5] = R32(regs->r[15] + 40u);
    regs->r[4] = regs->r[2];
    regs->cycles += 15u; INVOKE(0x8c0c63fcu, 0x8c0c6200u, 0x8c0c6400u);
L_8c0c6400:
    regs->cycles += 2u; goto L_8c0c64d4;
L_8c0c6404:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 12u);
    regs->r[0] &= 0xffffu; regs->r[1] = 256u;
    regs->r[0] &= regs->r[1]; regs->r[1] = 256u;
    regs->t = regs->r[0] == regs->r[1]; regs->cycles += 7u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6416; }
L_8c0c6412:
    regs->cycles += 2u; goto L_8c0c643c;
L_8c0c6416:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] &= 0xffffu; regs->r[0] <<= 2;
    regs->r[1] = 0x8c12ca70u;
    regs->r[2] = R32(regs->r[1] + regs->r[0]);
    regs->r[6] = R32(regs->r[15] + 4u);
    regs->r[5] = R32(regs->r[15] + 40u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[4] = regs->r[0];
    regs->cycles += 11u; INVOKE(0x8c0c6428u, regs->r[2], 0x8c0c642cu);
L_8c0c642c:
    W32(0x8c0c642cu, regs->r[15] + 24u, regs->r[0]);
    regs->cycles += 3u; goto L_8c0c64d4;
L_8c0c643c:
    regs->r[2] = R32(regs->r[15] + 40u);
    regs->r[1] = R32(regs->r[2] + 16u);
    W32(0x8c0c6440u, regs->r[15] + 20u, regs->r[1]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] &= 0xffffu; regs->r[2] = 224u;
    regs->t = (int32_t)regs->r[0] >= (int32_t)regs->r[2]; regs->cycles += 8u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6494; }
L_8c0c644c:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 12u);
    regs->r[0] &= 0xffffu; regs->r[1] = 2048u;
    regs->t = (regs->r[0] & regs->r[1]) == 0u; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6462; }
L_8c0c6456:
    regs->r[3] = R32(regs->r[15] + 20u); regs->r[0] = 1436u; regs->r[2] = 4u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[1] |= regs->r[2];
    W8(0x8c0c6460u, regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 6u;
L_8c0c6462:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] &= 0xffffu; regs->r[3] = 96u;
    regs->t = (int32_t)regs->r[0] >= (int32_t)regs->r[3]; regs->cycles += 5u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c6484; }
L_8c0c646c:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] &= 0xffffu; regs->r[0] <<= 2;
    regs->r[1] = 0x8c12cae8u;
    regs->r[2] = R32(regs->r[1] + regs->r[0]);
    regs->r[6] = R32(regs->r[15] + 4u);
    regs->r[5] = R32(regs->r[15] + 40u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[4] = regs->r[0];
    regs->cycles += 11u;
    {
        const uint32_t target = regs->r[2];
        regs->pr = 0x8c0c6482u; regs->pc = 0x8c0c647eu;
        calls->invoke(calls->context, target, fpu);
    }
L_8c0c6482:
    W32(0x8c0c6482u, regs->r[15] + 24u, regs->r[0]);
    regs->cycles += 1u;
L_8c0c6484:
    regs->r[3] = R32(regs->r[15] + 20u); regs->r[0] = 1436u; regs->r[2] = 251u;
    regs->r[1] = (uint32_t)(int32_t)(int8_t)R8(regs->r[3] + regs->r[0]);
    regs->r[1] &= regs->r[2];
    W8(0x8c0c648eu, regs->r[3] + regs->r[0], regs->r[1]);
    regs->cycles += 8u; goto L_8c0c64be;
L_8c0c6494:
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] -= regs->r[2];
    W16(0x8c0c6498u, regs->r[15] + 14u, regs->r[0]);
    regs->r[0] = R32(regs->r[15] + 20u); regs->r[1] = 234u;
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[1] + regs->r[0]);
    regs->r[0] &= 0xffffu; regs->r[0] <<= 2;
    regs->r[3] = 0x8c12ec94u;
    regs->r[3] = R32(regs->r[3] + regs->r[0]);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[0] &= 0xffffu; regs->r[0] <<= 2;
    regs->r[2] = R32(regs->r[3] + regs->r[0]);
    regs->r[6] = R32(regs->r[15] + 4u);
    regs->r[5] = R32(regs->r[15] + 40u);
    regs->r[0] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + 14u);
    regs->r[4] = regs->r[0];
    regs->cycles += 20u; INVOKE(0x8c0c64b8u, regs->r[2], 0x8c0c64bcu);
L_8c0c64bc:
    W32(0x8c0c64bcu, regs->r[15] + 24u, regs->r[0]);
    regs->cycles += 1u;
L_8c0c64be:
    regs->cycles += 2u; goto L_8c0c64d4;
L_8c0c64d4:
    regs->r[2] = R32(regs->r[15] + 24u);
    regs->t = (regs->r[2] & regs->r[2]) == 0u; regs->cycles += 3u;
    if (regs->t) { regs->cycles += 1u; goto L_8c0c64ea; }
L_8c0c64da:
    regs->r[3] = R32(regs->r[15] + 24u);
    regs->r[2] = R32(regs->r[3] + 16u);
    W32(0x8c0c64deu, regs->r[15] + 16u, regs->r[2]);
    regs->r[3] = R32(regs->r[15] + 16u);
    regs->r[0] = 34u;
    regs->r[2] = (uint32_t)(int32_t)(int16_t)R16(regs->r[15] + regs->r[0]);
    regs->r[0] = 1546u;
    W16(0x8c0c64e8u, regs->r[3] + regs->r[0], regs->r[2]);
    regs->cycles += 8u;
L_8c0c64ea:
    regs->r[0] = R32(regs->r[15] + 24u);
    regs->r[15] += 36u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 5u; regs->pc = regs->pr;
    return regs->r[0];
}

#undef R8
#undef R16
#undef R32
#undef W8
#undef W16
#undef W32
#undef INVOKE
