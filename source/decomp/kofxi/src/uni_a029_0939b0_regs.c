#include "uni.h"
#include <stdlib.h>

/* This transcription keeps the helper's private 16-byte frame (PR slot plus
 * 12 bytes of arguments) and every emitted memory form. The single direct
 * callee stays an explicit live-context invoke_regs callback: it runs on this
 * same register file and frame, exactly like the emitted `bsr`. Entry only:
 * the generated unit's internal resume dispatch is not reproduced. */
#define R32(a) memory->read_fast(memory->context, (a), 32u)
#define W32(pc,a,v) memory->write(memory->context, (pc), (a), (v), 32u)
#define CALL(site,target,ret,charge) do { regs->cycles += (charge); regs->pr = (ret); \
    regs->pc = (site); calls->invoke_regs(calls->context, (target), regs); } while (0)

/* 0x8C0939B0 | uni_a029_0939b0_regs | lifted
 * Integer state, exact memory-access forms and emitted cycle charges. Spills
 * the three arguments, calls 0x8C092C28 with r4 reloaded, then stores both
 * trailing words in the caller-supplied descriptor. One return path. */
uint32_t uni_a029_0939b0_regs(UniSec4Regs *regs, const UniSec4Calls *calls,
                              const UniExtraMemory *memory)
{
    if (!regs || !calls || !calls->invoke_regs || !memory ||
        !memory->read_fast || !memory->write) abort();
    regs->r[15] -= 4u; W32(0x8c0939b0u, regs->r[15], regs->pr);
    regs->r[15] -= 12u;
    W32(0x8c0939b4u, regs->r[15] + 8u, regs->r[4]);
    W32(0x8c0939b6u, regs->r[15] + 4u, regs->r[5]);
    W32(0x8c0939b8u, regs->r[15], regs->r[6]);
    regs->r[4] = R32(regs->r[15] + 8u);
    CALL(0x8c0939bcu, 0x8c092c28u, 0x8c0939c0u, 8u);
L_8c0939c0:
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[3] = R32(regs->r[15] + 4u);
    W32(0x8c0939c4u, regs->r[2] + 4u, regs->r[3]);
    regs->r[2] = R32(regs->r[15] + 8u);
    regs->r[3] = R32(regs->r[15]);
    W32(0x8c0939cau, regs->r[2], regs->r[3]);
    regs->r[0] = 0u;
    regs->r[15] += 12u;
    regs->pr = R32(regs->r[15]); regs->r[15] += 4u;
    regs->cycles += 11u;
    regs->pc = regs->pr;
    return regs->r[0];
}

#undef R32
#undef W32
#undef CALL
