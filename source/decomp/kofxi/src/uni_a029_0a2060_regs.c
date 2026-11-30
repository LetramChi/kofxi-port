#include "uni.h"
#include "uni_a029_event_ops.h"
#include <stdlib.h>

/* 0x8C0A2060 | uni_a029_0a2060_regs | lifted
 * Checked-in C99 entry-only register/frame/FPU body; not an independent
 * semantic reference. All 38 direct targets and the type5 indirect call
 * remain explicit live-context callbacks. Frame156, with outgoing pushes.
 * Source SHA-256: acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5
 * Not global recovery, transitive closure, internal resume or acceptance. */
uint32_t uni_a029_0a2060_regs(UniExtraFpuRegs *fpu,const UniExtraFpuCalls *calls,
                              const UniExtraMemory *memory)
{
    UniSec4Regs *regs=&fpu->integer;
    if(!calls || !calls->invoke || !memory || !memory->read_fast || !memory->write ||
       !memory->read_plain || !memory->write32_plain) abort();
    if(calls->poll) calls->poll(calls->context,0x8c0a2060u,fpu);
L_8c0a2060:
    // block 0x8c0a2060 fp mode pr=? sz=?
    // 0x8c0a2060: mov.l r8,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2060u, regs->r[15], regs->r[8], 32u);
    // 0x8c0a2062: sts.l pr,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2062u, regs->r[15], regs->pr, 32u);
    // 0x8c0a2064: mov.w 0x8c0a20a6,r0
    regs->r[0] = (uint32_t)((-148));
    // 0x8c0a2066: add r0,r15
    regs->r[15] += regs->r[0];
    // 0x8c0a2068: mov.w 0x8c0a20a8,r1
    regs->r[1] = (uint32_t)(144);
    // 0x8c0a206a: add r15,r1
    regs->r[1] += regs->r[15];
    // 0x8c0a206c: mov.l r4,@r1
    memory->write(memory->context, 0x8c0a206cu, regs->r[1], regs->r[4], 32u);
    // 0x8c0a206e: mov.w 0x8c0a20aa,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a2070: mov.l r5,@(r0,r15)
    memory->write(memory->context, 0x8c0a2070u, regs->r[15] + regs->r[0], regs->r[5], 32u);
    // 0x8c0a2072: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a2074: mov #124,r0
    regs->r[0] = (uint32_t)(124);
    // 0x8c0a2076: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2076u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a2078: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a207a: mov #31,r0
    regs->r[0] = (uint32_t)(31);
    // 0x8c0a207c: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a207cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a207e: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c0a2080: mov #30,r0
    regs->r[0] = (uint32_t)(30);
    // 0x8c0a2082: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2082u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2084: mov.l 0x8c0a20b0,r3
    regs->r[3] = 0x8c0a0a84u;
    // 0x8c0a2086: jsr @r3
    regs->cycles += 21;
    {
        regs->pr = 0x8c0a208au;
        // 0x8c0a2088: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2086u; calls->invoke(calls->context, 0x8c0a0a84u, fpu);
    }
L_8c0a208a:;
    // 0x8c0a208a: exts.b r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(regs->r[0])));
    // 0x8c0a208c: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a208e: bt 0x8c0a20b8
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c0a20b8; }
L_8c0a2090:
    // block 0x8c0a2090 fp mode pr=? sz=?
    // 0x8c0a2090: mov.l 0x8c0a20b4,r1
    regs->r[1] = 0x8c3599abu;
    // 0x8c0a2092: mov.b @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a2094: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a2096: bt 0x8c0a20b8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a20b8; }
L_8c0a2098:
    // block 0x8c0a2098 fp mode pr=? sz=?
    // 0x8c0a2098: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a209a: mov.w 0x8c0a20ac,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a209c: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a209e: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a20a0: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a20a2: rts
    regs->cycles += 7;
    {
        // 0x8c0a20a4: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a20b8:
    // block 0x8c0a20b8 fp mode pr=? sz=?
    // 0x8c0a20b8: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a20ba: mov.l 0x8c0a216c,r2
    regs->r[2] = 0x8c3599b8u;
    // 0x8c0a20bc: mov.l r3,@r2
    memory->write(memory->context, 0x8c0a20bcu, regs->r[2], regs->r[3], 32u);
    // 0x8c0a20be: mov.w 0x8c0a2162,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a20c0: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a20c2: mov.w 0x8c0a2164,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a20c4: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a20c4u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a20c6: mov.w 0x8c0a2166,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a20c8: mov.l 0x8c0a2170,r1
    regs->r[1] = 0x8c12b327u;
    // 0x8c0a20ca: mov.b r3,@r1
    memory->write(memory->context, 0x8c0a20cau, regs->r[1], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a20cc: mov.w 0x8c0a2168,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a20ce: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a20d0: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0a20d2: and #15,r0
    regs->r[0] &= 15u;
    // 0x8c0a20d4: cmp/eq #5,r0
    regs->t = regs->r[0] == (uint32_t)(5);
    // 0x8c0a20d6: bf 0x8c0a210a
    regs->cycles += 16;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a210a; }
L_8c0a20d8:
    // block 0x8c0a20d8 fp mode pr=? sz=?
    // 0x8c0a20d8: mov.w 0x8c0a2168,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a20da: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a20dc: mov.l r0,@(16,r15)
    memory->write(memory->context, 0x8c0a20dcu, regs->r[15] + 16u, regs->r[0], 32u);
    // 0x8c0a20de: mov.l @(16,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + 16u, 32u);
    // 0x8c0a20e0: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a20e2: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a20e4: mov.l 0x8c0a2174,r0
    regs->r[0] = 0x8c12b328u;
    // 0x8c0a20e6: mov.l @(r0,r3),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a20e8: mov.w 0x8c0a2164,r5
    regs->r[5] = (uint32_t)(132);
    // 0x8c0a20ea: add r15,r5
    regs->r[5] += regs->r[15];
    // 0x8c0a20ec: mov.l @(16,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + 16u, 32u);
    // 0x8c0a20ee: jsr @r3
    regs->cycles += 13;
    {
        const uint32_t target = regs->r[3];
        regs->pr = 0x8c0a20f2u;
        // 0x8c0a20f0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a20eeu; calls->invoke(calls->context, target, fpu);
    }
L_8c0a20f2:;
    // 0x8c0a20f2: mov.w 0x8c0a2168,r1
    regs->r[1] = (uint32_t)(144);
    // 0x8c0a20f4: add r15,r1
    regs->r[1] += regs->r[15];
    // 0x8c0a20f6: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a20f6u, regs->r[1], regs->r[0], 32u);
    // 0x8c0a20f8: cmp/eq #-1,r0
    regs->t = regs->r[0] == (uint32_t)((-1));
    // 0x8c0a20fa: bf 0x8c0a210a
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a210a; }
L_8c0a20fc:
    // block 0x8c0a20fc fp mode pr=? sz=?
    // 0x8c0a20fc: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a20fe: mov.w 0x8c0a216a,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2100: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2102: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2104: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2106: rts
    regs->cycles += 7;
    {
        // 0x8c0a2108: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a210a:
    // block 0x8c0a210a fp mode pr=? sz=?
    // 0x8c0a210a: mov.w 0x8c0a2168,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a210c: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a210e: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0a2110: and #15,r0
    regs->r[0] &= 15u;
    // 0x8c0a2112: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a2114: bt 0x8c0a2142
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2142; }
L_8c0a2116:
    // block 0x8c0a2116 fp mode pr=? sz=?
    // 0x8c0a2116: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a2118: bt 0x8c0a2152
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2152; }
L_8c0a211a:
    // block 0x8c0a211a fp mode pr=? sz=?
    // 0x8c0a211a: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a211c: bt 0x8c0a2180
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2180; }
L_8c0a211e:
    // block 0x8c0a211e fp mode pr=? sz=?
    // 0x8c0a211e: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c0a2120: bf 0x8c0a2126
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2126; }
L_8c0a2122:
    // block 0x8c0a2122 fp mode pr=? sz=?
    // 0x8c0a2122: bra 0x8c0a224c
    regs->cycles += 2;
    {
        // 0x8c0a2124: nop (delay slot)
        /* nop */
        goto L_8c0a224c;
    }
L_8c0a2126:
    // block 0x8c0a2126 fp mode pr=? sz=?
    // 0x8c0a2126: cmp/eq #4,r0
    regs->t = regs->r[0] == (uint32_t)(4);
    // 0x8c0a2128: bf 0x8c0a212e
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a212e; }
L_8c0a212a:
    // block 0x8c0a212a fp mode pr=? sz=?
    // 0x8c0a212a: bra 0x8c0a229c
    regs->cycles += 2;
    {
        // 0x8c0a212c: nop (delay slot)
        /* nop */
        goto L_8c0a229c;
    }
L_8c0a212e:
    // block 0x8c0a212e fp mode pr=? sz=?
    // 0x8c0a212e: cmp/eq #6,r0
    regs->t = regs->r[0] == (uint32_t)(6);
    // 0x8c0a2130: bf 0x8c0a2136
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2136; }
L_8c0a2132:
    // block 0x8c0a2132 fp mode pr=? sz=?
    // 0x8c0a2132: bra 0x8c0a22ac
    regs->cycles += 2;
    {
        // 0x8c0a2134: nop (delay slot)
        /* nop */
        goto L_8c0a22ac;
    }
L_8c0a2136:
    // block 0x8c0a2136 fp mode pr=? sz=?
    // 0x8c0a2136: cmp/eq #7,r0
    regs->t = regs->r[0] == (uint32_t)(7);
    // 0x8c0a2138: bf 0x8c0a213e
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a213e; }
L_8c0a213a:
    // block 0x8c0a213a fp mode pr=? sz=?
    // 0x8c0a213a: bra 0x8c0a22ac
    regs->cycles += 2;
    {
        // 0x8c0a213c: nop (delay slot)
        /* nop */
        goto L_8c0a22ac;
    }
L_8c0a213e:
    // block 0x8c0a213e fp mode pr=? sz=?
    // 0x8c0a213e: bra 0x8c0a22bc
    regs->cycles += 2;
    {
        // 0x8c0a2140: nop (delay slot)
        /* nop */
        goto L_8c0a22bc;
    }
L_8c0a2142:
    // block 0x8c0a2142 fp mode pr=? sz=?
    // 0x8c0a2142: mov.l 0x8c0a2178,r3
    regs->r[3] = 0x8c0bc688u;
    // 0x8c0a2144: jsr @r3
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a2148u;
        // 0x8c0a2146: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2144u; calls->invoke(calls->context, 0x8c0bc688u, fpu);
    }
L_8c0a2148:;
    // 0x8c0a2148: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a214a: add #112,r1
    regs->r[1] += (uint32_t)(112);
    // 0x8c0a214c: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a214cu, regs->r[1], regs->r[0], 32u);
    // 0x8c0a214e: bra 0x8c0a22ca
    regs->cycles += 5;
    {
        // 0x8c0a2150: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a2152:
    // block 0x8c0a2152 fp mode pr=? sz=?
    // 0x8c0a2152: mov.l 0x8c0a217c,r2
    regs->r[2] = 0x8c0bc694u;
    // 0x8c0a2154: jsr @r2
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a2158u;
        // 0x8c0a2156: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2154u; calls->invoke(calls->context, 0x8c0bc694u, fpu);
    }
L_8c0a2158:;
    // 0x8c0a2158: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a215a: add #112,r2
    regs->r[2] += (uint32_t)(112);
    // 0x8c0a215c: mov.l r0,@r2
    memory->write(memory->context, 0x8c0a215cu, regs->r[2], regs->r[0], 32u);
    // 0x8c0a215e: bra 0x8c0a22ca
    regs->cycles += 5;
    {
        // 0x8c0a2160: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a2180:
    // block 0x8c0a2180 fp mode pr=? sz=?
    // 0x8c0a2180: mov.w 0x8c0a2226,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2182: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2184: mov.l 0x8c0a2238,r3
    regs->r[3] = 0x01e08000u;
    // 0x8c0a2186: mov.w 0x8c0a2228,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a2188: mov.l @(r0,r1),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a218a: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a218c: bt 0x8c0a21ae
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a21ae; }
L_8c0a218e:
    // block 0x8c0a218e fp mode pr=? sz=?
    // 0x8c0a218e: mov.w 0x8c0a2226,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2190: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2192: mov.w 0x8c0a2228,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a2194: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2196: mov.l 0x8c0a223c,r2
    regs->r[2] = 0x8c0a3806u;
    // 0x8c0a2198: jsr @r2
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a219cu;
        // 0x8c0a219a: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2198u; calls->invoke(calls->context, 0x8c0a3806u, fpu);
    }
L_8c0a219c:;
    // 0x8c0a219c: mov.w 0x8c0a222a,r1
    regs->r[1] = (uint32_t)(128);
    // 0x8c0a219e: add r15,r1
    regs->r[1] += regs->r[15];
    // 0x8c0a21a0: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a21a0u, regs->r[1], regs->r[0], 32u);
    // 0x8c0a21a2: mov.w 0x8c0a222c,r2
    regs->r[2] = (uint32_t)(234);
    // 0x8c0a21a4: mov.b @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + regs->r[0], 8u))));
    // 0x8c0a21a6: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a21a8: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a21a8u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a21aa: bra 0x8c0a21ba
    regs->cycles += 9;
    {
        // 0x8c0a21ac: nop (delay slot)
        /* nop */
        goto L_8c0a21ba;
    }
L_8c0a21ae:
    // block 0x8c0a21ae fp mode pr=? sz=?
    // 0x8c0a21ae: mov.w 0x8c0a2226,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a21b0: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a21b2: mov.w 0x8c0a222c,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c0a21b4: mov.b @(r0,r2),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + regs->r[0], 8u))));
    // 0x8c0a21b6: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a21b8: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a21b8u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 6;
L_8c0a21ba:
    // block 0x8c0a21ba fp mode pr=? sz=?
    // 0x8c0a21ba: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a21bc: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a21be: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a21c0: mov.l 0x8c0a2240,r3
    regs->r[3] = 0x8c0bca98u;
    // 0x8c0a21c2: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0a21c6u;
        // 0x8c0a21c4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a21c2u; calls->invoke(calls->context, 0x8c0bca98u, fpu);
    }
L_8c0a21c6:;
    // 0x8c0a21c6: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a21c8: add #112,r1
    regs->r[1] += (uint32_t)(112);
    // 0x8c0a21ca: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a21cau, regs->r[1], regs->r[0], 32u);
    // 0x8c0a21cc: mov.w 0x8c0a222e,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a21ce: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a21d0: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a21d2: mov.w 0x8c0a2230,r2
    regs->r[2] = (uint32_t)(255);
    // 0x8c0a21d4: cmp/eq r2,r3
    regs->t = regs->r[3] == regs->r[2];
    // 0x8c0a21d6: bf 0x8c0a21f4
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a21f4; }
L_8c0a21d8:
    // block 0x8c0a21d8 fp mode pr=? sz=?
    // 0x8c0a21d8: mov.l 0x8c0a2244,r3
    regs->r[3] = 0xff0fff00u;
    // 0x8c0a21da: mov.w 0x8c0a222e,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a21dc: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a21de: and r3,r1
    regs->r[1] &= regs->r[3];
    // 0x8c0a21e0: mov.w 0x8c0a222e,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a21e2: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a21e2u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a21e4: mov.w 0x8c0a222e,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a21e6: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a21e8: or #47,r0
    regs->r[0] |= 47u;
    // 0x8c0a21ea: mov.w 0x8c0a222e,r2
    regs->r[2] = (uint32_t)(144);
    // 0x8c0a21ec: add r15,r2
    regs->r[2] += regs->r[15];
    // 0x8c0a21ee: mov.l r0,@r2
    memory->write(memory->context, 0x8c0a21eeu, regs->r[2], regs->r[0], 32u);
    // 0x8c0a21f0: bra 0x8c0a2222
    regs->cycles += 14;
    {
        // 0x8c0a21f2: nop (delay slot)
        /* nop */
        goto L_8c0a2222;
    }
L_8c0a21f4:
    // block 0x8c0a21f4 fp mode pr=? sz=?
    // 0x8c0a21f4: mov.w 0x8c0a2226,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a21f6: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a21f8: mov.w 0x8c0a2228,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a21fa: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a21fc: mov.l 0x8c0a2248,r3
    regs->r[3] = 0x8c0a3a18u;
    // 0x8c0a21fe: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a2202u;
        // 0x8c0a2200: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a21feu; calls->invoke(calls->context, 0x8c0a3a18u, fpu);
    }
L_8c0a2202:;
    // 0x8c0a2202: exts.w r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(regs->r[0])));
    // 0x8c0a2204: cmp/pz r0
    regs->t = (int32_t)(regs->r[0]) >= 0;
    // 0x8c0a2206: bt 0x8c0a2222
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2222; }
L_8c0a2208:
    // block 0x8c0a2208 fp mode pr=? sz=?
    // 0x8c0a2208: mov.w 0x8c0a2226,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a220a: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a220c: mov.w 0x8c0a2232,r1
    regs->r[1] = (uint32_t)(1172);
    // 0x8c0a220e: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2210: tst #1,r0
    regs->t = (regs->r[0] & 1u) == 0;
    // 0x8c0a2212: bt 0x8c0a2222
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2222; }
L_8c0a2214:
    // block 0x8c0a2214 fp mode pr=? sz=?
    // 0x8c0a2214: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2216: mov.w 0x8c0a2234,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2218: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a221a: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a221c: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a221e: rts
    regs->cycles += 7;
    {
        // 0x8c0a2220: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2222:
    // block 0x8c0a2222 fp mode pr=? sz=?
    // 0x8c0a2222: bra 0x8c0a22ca
    regs->cycles += 2;
    {
        // 0x8c0a2224: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a224c:
    // block 0x8c0a224c fp mode pr=? sz=?
    // 0x8c0a224c: mov.w 0x8c0a22e0,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a224e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2250: mov.l 0x8c0a22ec,r2
    regs->r[2] = 0x01e08000u;
    // 0x8c0a2252: mov.w 0x8c0a22e2,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a2254: mov.l @(r0,r3),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a2256: tst r2,r1
    regs->t = (regs->r[1] & regs->r[2]) == 0;
    // 0x8c0a2258: bt 0x8c0a227a
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a227a; }
L_8c0a225a:
    // block 0x8c0a225a fp mode pr=? sz=?
    // 0x8c0a225a: mov.w 0x8c0a22e0,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a225c: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a225e: mov.w 0x8c0a22e2,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a2260: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2262: mov.l 0x8c0a22f0,r3
    regs->r[3] = 0x8c0a3806u;
    // 0x8c0a2264: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a2268u;
        // 0x8c0a2266: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2264u; calls->invoke(calls->context, 0x8c0a3806u, fpu);
    }
L_8c0a2268:;
    // 0x8c0a2268: mov.w 0x8c0a22e4,r1
    regs->r[1] = (uint32_t)(128);
    // 0x8c0a226a: add r15,r1
    regs->r[1] += regs->r[15];
    // 0x8c0a226c: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a226cu, regs->r[1], regs->r[0], 32u);
    // 0x8c0a226e: mov.w 0x8c0a22e6,r2
    regs->r[2] = (uint32_t)(234);
    // 0x8c0a2270: mov.b @(r0,r2),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + regs->r[0], 8u))));
    // 0x8c0a2272: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a2274: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2274u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2276: bra 0x8c0a2286
    regs->cycles += 9;
    {
        // 0x8c0a2278: nop (delay slot)
        /* nop */
        goto L_8c0a2286;
    }
L_8c0a227a:
    // block 0x8c0a227a fp mode pr=? sz=?
    // 0x8c0a227a: mov.w 0x8c0a22e0,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a227c: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a227e: mov.w 0x8c0a22e6,r0
    regs->r[0] = (uint32_t)(234);
    // 0x8c0a2280: mov.b @(r0,r3),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + regs->r[0], 8u))));
    // 0x8c0a2282: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a2284: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2284u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 6;
L_8c0a2286:
    // block 0x8c0a2286 fp mode pr=? sz=?
    // 0x8c0a2286: mov #117,r0
    regs->r[0] = (uint32_t)(117);
    // 0x8c0a2288: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a228a: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a228c: mov.l 0x8c0a22f4,r3
    regs->r[3] = 0x8c0bcad0u;
    // 0x8c0a228e: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0a2292u;
        // 0x8c0a2290: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a228eu; calls->invoke(calls->context, 0x8c0bcad0u, fpu);
    }
L_8c0a2292:;
    // 0x8c0a2292: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2294: add #112,r1
    regs->r[1] += (uint32_t)(112);
    // 0x8c0a2296: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a2296u, regs->r[1], regs->r[0], 32u);
    // 0x8c0a2298: bra 0x8c0a22ca
    regs->cycles += 5;
    {
        // 0x8c0a229a: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a229c:
    // block 0x8c0a229c fp mode pr=? sz=?
    // 0x8c0a229c: mov.l 0x8c0a22f8,r2
    regs->r[2] = 0x8c0bc6d4u;
    // 0x8c0a229e: jsr @r2
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a22a2u;
        // 0x8c0a22a0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a229eu; calls->invoke(calls->context, 0x8c0bc6d4u, fpu);
    }
L_8c0a22a2:;
    // 0x8c0a22a2: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a22a4: add #112,r2
    regs->r[2] += (uint32_t)(112);
    // 0x8c0a22a6: mov.l r0,@r2
    memory->write(memory->context, 0x8c0a22a6u, regs->r[2], regs->r[0], 32u);
    // 0x8c0a22a8: bra 0x8c0a22ca
    regs->cycles += 5;
    {
        // 0x8c0a22aa: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a22ac:
    // block 0x8c0a22ac fp mode pr=? sz=?
    // 0x8c0a22ac: mov.l 0x8c0a22fc,r1
    regs->r[1] = 0x8c0bc714u;
    // 0x8c0a22ae: jsr @r1
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a22b2u;
        // 0x8c0a22b0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a22aeu; calls->invoke(calls->context, 0x8c0bc714u, fpu);
    }
L_8c0a22b2:;
    // 0x8c0a22b2: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a22b4: add #112,r1
    regs->r[1] += (uint32_t)(112);
    // 0x8c0a22b6: mov.l r0,@r1
    memory->write(memory->context, 0x8c0a22b6u, regs->r[1], regs->r[0], 32u);
    // 0x8c0a22b8: bra 0x8c0a22ca
    regs->cycles += 5;
    {
        // 0x8c0a22ba: nop (delay slot)
        /* nop */
        goto L_8c0a22ca;
    }
L_8c0a22bc:
    // block 0x8c0a22bc fp mode pr=? sz=?
    // 0x8c0a22bc: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a22be: mov.w 0x8c0a22e8,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a22c0: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a22c2: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a22c4: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a22c6: rts
    regs->cycles += 7;
    {
        // 0x8c0a22c8: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a22ca:
    // block 0x8c0a22ca fp mode pr=? sz=?
    // 0x8c0a22ca: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a22cc: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a22ce: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a22d0: bf 0x8c0a2300
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2300; }
L_8c0a22d2:
    // block 0x8c0a22d2 fp mode pr=? sz=?
    // 0x8c0a22d2: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a22d4: mov.w 0x8c0a22e8,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a22d6: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a22d8: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a22da: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a22dc: rts
    regs->cycles += 7;
    {
        // 0x8c0a22de: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2300:
    // block 0x8c0a2300 fp mode pr=? sz=?
    // 0x8c0a2300: mov.w 0x8c0a2388,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a2302: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2304: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2306: mov r3,r2
    regs->r[2] = regs->r[3];
    // 0x8c0a2308: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0a230a: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a230c: add r2,r3
    regs->r[3] += regs->r[2];
    // 0x8c0a230e: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2310: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2312: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a2314: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2316: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2316u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a2318: mov.w 0x8c0a2388,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a231a: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a231c: mov.l r3,@(24,r15)
    memory->write(memory->context, 0x8c0a231cu, regs->r[15] + 24u, regs->r[3], 32u);
    // 0x8c0a231e: mov.b @(1,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1] + 1u, 8u))));
    // 0x8c0a2320: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2322: shll8 r0
    regs->r[0] <<= 8;
    // 0x8c0a2324: mov.b @r1,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a2326: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2328: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a232a: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a232c: add #110,r2
    regs->r[2] += (uint32_t)(110);
    // 0x8c0a232e: mov.w r0,@r2
    memory->write(memory->context, 0x8c0a232eu, regs->r[2], (uint16_t)(regs->r[0]), 16u);
    // 0x8c0a2330: mov.w 0x8c0a2388,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a2332: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2334: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0a2336: and #15,r0
    regs->r[0] &= 15u;
    // 0x8c0a2338: cmp/eq #6,r0
    regs->t = regs->r[0] == (uint32_t)(6);
    // 0x8c0a233a: bf 0x8c0a235a
    regs->cycles += 30;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a235a; }
L_8c0a233c:
    // block 0x8c0a233c fp mode pr=? sz=?
    // 0x8c0a233c: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a233e: mov.w @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a2340: mov.l 0x8c0a2390,r3
    regs->r[3] = 0x8c0a0b28u;
    // 0x8c0a2342: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c0a2346u;
        // 0x8c0a2344: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2342u; calls->invoke(calls->context, 0x8c0a0b28u, fpu);
    }
L_8c0a2346:;
    // 0x8c0a2346: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2348: add #30,r1
    regs->r[1] += (uint32_t)(30);
    // 0x8c0a234a: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a234au, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a234c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a234e: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a2350: bt 0x8c0a235a
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a235a; }
L_8c0a2352:
    // block 0x8c0a2352 fp mode pr=? sz=?
    // 0x8c0a2352: mov.w 0x8c0a238a,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a2354: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2356: mov #124,r0
    regs->r[0] = (uint32_t)(124);
    // 0x8c0a2358: mov.l r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2358u, regs->r[15] + regs->r[0], regs->r[2], 32u);
    regs->cycles += 4;
L_8c0a235a:
    // block 0x8c0a235a fp mode pr=? sz=?
    // 0x8c0a235a: mov #124,r0
    regs->r[0] = (uint32_t)(124);
    // 0x8c0a235c: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a235e: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a2360: bt 0x8c0a2398
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2398; }
L_8c0a2362:
    // block 0x8c0a2362 fp mode pr=? sz=?
    // 0x8c0a2362: mov.l 0x8c0a2394,r3
    regs->r[3] = 0x10000000u;
    // 0x8c0a2364: mov.l @(24,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a2366: tst r3,r1
    regs->t = (regs->r[1] & regs->r[3]) == 0;
    // 0x8c0a2368: bt 0x8c0a2384
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2384; }
L_8c0a236a:
    // block 0x8c0a236a fp mode pr=? sz=?
    // 0x8c0a236a: mov #124,r0
    regs->r[0] = (uint32_t)(124);
    // 0x8c0a236c: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a236e: mov.w 0x8c0a238c,r0
    regs->r[0] = (uint32_t)(309);
    // 0x8c0a2370: mov.b @(r0,r2),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + regs->r[0], 8u))));
    // 0x8c0a2372: tst r1,r1
    regs->t = (regs->r[1] & regs->r[1]) == 0;
    // 0x8c0a2374: bt 0x8c0a2384
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2384; }
L_8c0a2376:
    // block 0x8c0a2376 fp mode pr=? sz=?
    // 0x8c0a2376: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2378: mov.w 0x8c0a238e,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a237a: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a237c: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a237e: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2380: rts
    regs->cycles += 7;
    {
        // 0x8c0a2382: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2384:
    // block 0x8c0a2384 fp mode pr=? sz=?
    // 0x8c0a2384: bra 0x8c0a2552
    regs->cycles += 2;
    {
        // 0x8c0a2386: nop (delay slot)
        /* nop */
        goto L_8c0a2552;
    }
L_8c0a2398:
    // block 0x8c0a2398 fp mode pr=? sz=?
    // 0x8c0a2398: mov.w 0x8c0a2442,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a239a: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a239c: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a239e: bf 0x8c0a23a4
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a23a4; }
L_8c0a23a0:
    // block 0x8c0a23a0 fp mode pr=? sz=?
    // 0x8c0a23a0: bra 0x8c0a2552
    regs->cycles += 2;
    {
        // 0x8c0a23a2: nop (delay slot)
        /* nop */
        goto L_8c0a2552;
    }
L_8c0a23a4:
    // block 0x8c0a23a4 fp mode pr=? sz=?
    // 0x8c0a23a4: mov.l 0x8c0a2454,r3
    regs->r[3] = 0x08000000u;
    // 0x8c0a23a6: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a23a8: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a23aa: bt 0x8c0a2464
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2464; }
L_8c0a23ac:
    // block 0x8c0a23ac fp mode pr=? sz=?
    // 0x8c0a23ac: mov.l 0x8c0a2458,r2
    regs->r[2] = 0xf7ffffffu;
    // 0x8c0a23ae: mov.w 0x8c0a2444,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a23b0: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23b2: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0a23b4: mov.w 0x8c0a2444,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a23b6: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a23b6u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a23b8: mov.w 0x8c0a2442,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a23ba: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23bc: mov.w 0x8c0a2446,r0
    regs->r[0] = (uint32_t)(1436);
    // 0x8c0a23be: mov #2,r1
    regs->r[1] = (uint32_t)(2);
    // 0x8c0a23c0: mov.b @(r0,r3),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + regs->r[0], 8u))));
    // 0x8c0a23c2: or r1,r2
    regs->r[2] |= regs->r[1];
    // 0x8c0a23c4: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a23c4u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a23c6: mov.w 0x8c0a2442,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a23c8: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23ca: mov.w 0x8c0a2444,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a23cc: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23ce: mov.w 0x8c0a2448,r0
    regs->r[0] = (uint32_t)(1444);
    // 0x8c0a23d0: mov.l r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a23d0u, regs->r[3] + regs->r[0], regs->r[2], 32u);
    // 0x8c0a23d2: mov.w 0x8c0a2442,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a23d4: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23d6: mov.w 0x8c0a244a,r0
    regs->r[0] = (uint32_t)(1500);
    // 0x8c0a23d8: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a23da: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a23dc: bt 0x8c0a2408
    regs->cycles += 25;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2408; }
L_8c0a23de:
    // block 0x8c0a23de fp mode pr=? sz=?
    // 0x8c0a23de: mov.w 0x8c0a2444,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a23e0: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a23e2: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c0a23e4: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a23e4u, regs->r[15], regs->r[2], 32u);
    // 0x8c0a23e6: mov.w 0x8c0a244c,r0
    regs->r[0] = (uint32_t)(148);
    // 0x8c0a23e8: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a23ea: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c0a23ec: shlr16 r3
    regs->r[3] >>= 16;
    // 0x8c0a23ee: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a23eeu, regs->r[15], regs->r[3], 32u);
    // 0x8c0a23f0: mov.w 0x8c0a244e,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a23f2: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a23f4: mov.w 0x8c0a244a,r2
    regs->r[2] = (uint32_t)(1500);
    // 0x8c0a23f6: mov.l @(r0,r2),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a23f8: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a23f8u, regs->r[15], regs->r[3], 32u);
    // 0x8c0a23fa: mov.w 0x8c0a2450,r4
    regs->r[4] = (uint32_t)(4356);
    // 0x8c0a23fc: mov.l 0x8c0a245c,r3
    regs->r[3] = 0x8c0c6338u;
    // 0x8c0a23fe: jsr @r3
    regs->cycles += 18;
    {
        regs->pr = 0x8c0a2402u;
        // 0x8c0a2400: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a23feu; calls->invoke(calls->context, 0x8c0c6338u, fpu);
    }
L_8c0a2402:;
    // 0x8c0a2402: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0a2404: bra 0x8c0a2434
    regs->cycles += 3;
    {
        // 0x8c0a2406: nop (delay slot)
        /* nop */
        goto L_8c0a2434;
    }
L_8c0a2408:
    // block 0x8c0a2408 fp mode pr=? sz=?
    // 0x8c0a2408: mov.w 0x8c0a2444,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a240a: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a240c: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c0a240e: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a240eu, regs->r[15], regs->r[3], 32u);
    // 0x8c0a2410: mov.w 0x8c0a244c,r0
    regs->r[0] = (uint32_t)(148);
    // 0x8c0a2412: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a2414: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c0a2416: shlr16 r2
    regs->r[2] >>= 16;
    // 0x8c0a2418: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2418u, regs->r[15], regs->r[2], 32u);
    // 0x8c0a241a: mov.w 0x8c0a244e,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a241c: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a241e: mov.w 0x8c0a2452,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a2420: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2422: mov.l 0x8c0a2460,r3
    regs->r[3] = 0x8c0a377au;
    // 0x8c0a2424: jsr @r3
    regs->cycles += 16;
    {
        regs->pr = 0x8c0a2428u;
        // 0x8c0a2426: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2424u; calls->invoke(calls->context, 0x8c0a377au, fpu);
    }
L_8c0a2428:;
    // 0x8c0a2428: mov.l r0,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2428u, regs->r[15], regs->r[0], 32u);
    // 0x8c0a242a: mov.w 0x8c0a2450,r4
    regs->r[4] = (uint32_t)(4356);
    // 0x8c0a242c: mov.l 0x8c0a245c,r2
    regs->r[2] = 0x8c0c6338u;
    // 0x8c0a242e: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c0a2432u;
        // 0x8c0a2430: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a242eu; calls->invoke(calls->context, 0x8c0c6338u, fpu);
    }
L_8c0a2432:;
    // 0x8c0a2432: add #12,r15
    regs->r[15] += (uint32_t)(12);
    regs->cycles += 1;
L_8c0a2434:
    // block 0x8c0a2434 fp mode pr=? sz=?
    // 0x8c0a2434: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2436: mov.w 0x8c0a244c,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2438: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a243a: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a243c: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a243e: rts
    regs->cycles += 7;
    {
        // 0x8c0a2440: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2464:
    // block 0x8c0a2464 fp mode pr=? sz=?
    // 0x8c0a2464: mov.l 0x8c0a251c,r3
    regs->r[3] = 0x01000000u;
    // 0x8c0a2466: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a2468: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a246a: bt 0x8c0a2488
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2488; }
L_8c0a246c:
    // block 0x8c0a246c fp mode pr=? sz=?
    // 0x8c0a246c: mov.w 0x8c0a250c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a246e: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2470: mov.w 0x8c0a250e,r1
    regs->r[1] = (uint32_t)(1436);
    // 0x8c0a2472: mov.b @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 8u))));
    // 0x8c0a2474: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2476: tst #8,r0
    regs->t = (regs->r[0] & 8u) == 0;
    // 0x8c0a2478: bf 0x8c0a2488
    regs->cycles += 7;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2488; }
L_8c0a247a:
    // block 0x8c0a247a fp mode pr=? sz=?
    // 0x8c0a247a: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a247c: mov.w 0x8c0a2510,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a247e: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2480: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2482: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2484: rts
    regs->cycles += 7;
    {
        // 0x8c0a2486: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2488:
    // block 0x8c0a2488 fp mode pr=? sz=?
    // 0x8c0a2488: mov.l 0x8c0a2520,r3
    regs->r[3] = 0x02000000u;
    // 0x8c0a248a: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a248c: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a248e: bt 0x8c0a2530
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2530; }
L_8c0a2490:
    // block 0x8c0a2490 fp mode pr=? sz=?
    // 0x8c0a2490: mov.l 0x8c0a2524,r2
    regs->r[2] = 0xfdffffffu;
    // 0x8c0a2492: mov.w 0x8c0a2512,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a2494: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2496: and r2,r1
    regs->r[1] &= regs->r[2];
    // 0x8c0a2498: mov.w 0x8c0a2512,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a249a: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a249au, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a249c: mov.w 0x8c0a250c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a249e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a24a0: mov.w 0x8c0a2514,r0
    regs->r[0] = (uint32_t)(1500);
    // 0x8c0a24a2: mov.l @(r0,r3),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a24a4: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a24a6: bt 0x8c0a24d2
    regs->cycles += 12;
    if (regs->t) { regs->cycles += 1; goto L_8c0a24d2; }
L_8c0a24a8:
    // block 0x8c0a24a8 fp mode pr=? sz=?
    // 0x8c0a24a8: mov.w 0x8c0a2512,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a24aa: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a24ac: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c0a24ae: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24aeu, regs->r[15], regs->r[2], 32u);
    // 0x8c0a24b0: mov.w 0x8c0a2510,r0
    regs->r[0] = (uint32_t)(148);
    // 0x8c0a24b2: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a24b4: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c0a24b6: shlr16 r3
    regs->r[3] >>= 16;
    // 0x8c0a24b8: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24b8u, regs->r[15], regs->r[3], 32u);
    // 0x8c0a24ba: mov.w 0x8c0a2516,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a24bc: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a24be: mov.w 0x8c0a2514,r0
    regs->r[0] = (uint32_t)(1500);
    // 0x8c0a24c0: mov.l @(r0,r1),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a24c2: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24c2u, regs->r[15], regs->r[3], 32u);
    // 0x8c0a24c4: mov.w 0x8c0a2518,r4
    regs->r[4] = (uint32_t)(4359);
    // 0x8c0a24c6: mov.l 0x8c0a2528,r3
    regs->r[3] = 0x8c0c6338u;
    // 0x8c0a24c8: jsr @r3
    regs->cycles += 18;
    {
        regs->pr = 0x8c0a24ccu;
        // 0x8c0a24ca: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a24c8u; calls->invoke(calls->context, 0x8c0c6338u, fpu);
    }
L_8c0a24cc:;
    // 0x8c0a24cc: add #12,r15
    regs->r[15] += (uint32_t)(12);
    // 0x8c0a24ce: bra 0x8c0a24fe
    regs->cycles += 3;
    {
        // 0x8c0a24d0: nop (delay slot)
        /* nop */
        goto L_8c0a24fe;
    }
L_8c0a24d2:
    // block 0x8c0a24d2 fp mode pr=? sz=?
    // 0x8c0a24d2: mov.w 0x8c0a2512,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a24d4: mov.w @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a24d6: extu.w r3,r3
    regs->r[3] = regs->r[3] & 0xffffu;
    // 0x8c0a24d8: mov.l r3,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24d8u, regs->r[15], regs->r[3], 32u);
    // 0x8c0a24da: mov.w 0x8c0a2510,r0
    regs->r[0] = (uint32_t)(148);
    // 0x8c0a24dc: mov.w @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a24de: extu.w r2,r2
    regs->r[2] = regs->r[2] & 0xffffu;
    // 0x8c0a24e0: shlr16 r2
    regs->r[2] >>= 16;
    // 0x8c0a24e2: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24e2u, regs->r[15], regs->r[2], 32u);
    // 0x8c0a24e4: mov.w 0x8c0a2516,r0
    regs->r[0] = (uint32_t)(140);
    // 0x8c0a24e6: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a24e8: mov.w 0x8c0a251a,r0
    regs->r[0] = (uint32_t)(220);
    // 0x8c0a24ea: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a24ec: mov.l 0x8c0a252c,r3
    regs->r[3] = 0x8c0a377au;
    // 0x8c0a24ee: jsr @r3
    regs->cycles += 16;
    {
        regs->pr = 0x8c0a24f2u;
        // 0x8c0a24f0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a24eeu; calls->invoke(calls->context, 0x8c0a377au, fpu);
    }
L_8c0a24f2:;
    // 0x8c0a24f2: mov.l r0,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a24f2u, regs->r[15], regs->r[0], 32u);
    // 0x8c0a24f4: mov.w 0x8c0a2518,r4
    regs->r[4] = (uint32_t)(4359);
    // 0x8c0a24f6: mov.l 0x8c0a2528,r2
    regs->r[2] = 0x8c0c6338u;
    // 0x8c0a24f8: jsr @r2
    regs->cycles += 5;
    {
        regs->pr = 0x8c0a24fcu;
        // 0x8c0a24fa: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a24f8u; calls->invoke(calls->context, 0x8c0c6338u, fpu);
    }
L_8c0a24fc:;
    // 0x8c0a24fc: add #12,r15
    regs->r[15] += (uint32_t)(12);
    regs->cycles += 1;
L_8c0a24fe:
    // block 0x8c0a24fe fp mode pr=? sz=?
    // 0x8c0a24fe: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2500: mov.w 0x8c0a2510,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2502: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2504: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2506: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2508: rts
    regs->cycles += 7;
    {
        // 0x8c0a250a: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2530:
    // block 0x8c0a2530 fp mode pr=? sz=?
    // 0x8c0a2530: mov.l 0x8c0a25dc,r3
    regs->r[3] = 0x10000000u;
    // 0x8c0a2532: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a2534: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a2536: bt 0x8c0a2552
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2552; }
L_8c0a2538:
    // block 0x8c0a2538 fp mode pr=? sz=?
    // 0x8c0a2538: mov.w 0x8c0a25d4,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a253a: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a253c: mov.w 0x8c0a25d6,r0
    regs->r[0] = (uint32_t)(635);
    // 0x8c0a253e: mov.b @(r0,r2),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + regs->r[0], 8u))));
    // 0x8c0a2540: tst r1,r1
    regs->t = (regs->r[1] & regs->r[1]) == 0;
    // 0x8c0a2542: bt 0x8c0a2552
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2552; }
L_8c0a2544:
    // block 0x8c0a2544 fp mode pr=? sz=?
    // 0x8c0a2544: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2546: mov.w 0x8c0a25d8,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2548: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a254a: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a254c: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a254e: rts
    regs->cycles += 7;
    {
        // 0x8c0a2550: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2552:
    // block 0x8c0a2552 fp mode pr=? sz=?
    // 0x8c0a2552: mov.l 0x8c0a25e0,r3
    regs->r[3] = 0x00f00000u;
    // 0x8c0a2554: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a2556: and r3,r2
    regs->r[2] &= regs->r[3];
    // 0x8c0a2558: shlr16 r2
    regs->r[2] >>= 16;
    // 0x8c0a255a: shlr2 r2
    regs->r[2] >>= 2;
    // 0x8c0a255c: shlr2 r2
    regs->r[2] >>= 2;
    // 0x8c0a255e: mov.l r2,@(20,r15)
    memory->write(memory->context, 0x8c0a255eu, regs->r[15] + 20u, regs->r[2], 32u);
    // 0x8c0a2560: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a2562: bf 0x8c0a2568
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2568; }
L_8c0a2564:
    // block 0x8c0a2564 fp mode pr=? sz=?
    // 0x8c0a2564: bra 0x8c0a265c
    regs->cycles += 2;
    {
        // 0x8c0a2566: nop (delay slot)
        /* nop */
        goto L_8c0a265c;
    }
L_8c0a2568:
    // block 0x8c0a2568 fp mode pr=? sz=?
    // 0x8c0a2568: fldi0 fr3
    event_set_fr(fpu, 3, 0.0f);
    // 0x8c0a256a: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a256c: fmov fr3,@(r0,r15)
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15] + regs->r[0], event_pair_store(fpu, 3)); } else { memory->write(memory->context, 0x8c0a256cu, regs->r[15] + regs->r[0], event_f2u(event_fr(fpu, 3)), 32u); }
    // 0x8c0a256e: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a2570: mov.w 0x8c0a25da,r0
    regs->r[0] = (uint32_t)(136);
    // 0x8c0a2572: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2572u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a2574: bra 0x8c0a2636
    regs->cycles += 8;
    {
        // 0x8c0a2576: nop (delay slot)
        /* nop */
        goto L_8c0a2636;
    }
L_8c0a2578:
    // block 0x8c0a2578 fp mode pr=? sz=?
    // 0x8c0a2578: mov.w 0x8c0a25da,r0
    regs->r[0] = (uint32_t)(136);
    // 0x8c0a257a: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a257c: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0a257e: shad r3,r2
    regs->r[2] = event_shad(regs->r[2], regs->r[3]);
    // 0x8c0a2580: mov.l @(20,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + 20u, 32u);
    // 0x8c0a2582: tst r1,r2
    regs->t = (regs->r[2] & regs->r[1]) == 0;
    // 0x8c0a2584: bt 0x8c0a262c
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a262c; }
L_8c0a2586:
    // block 0x8c0a2586 fp mode pr=? sz=?
    // 0x8c0a2586: mov r3,r0
    regs->r[0] = regs->r[3];
    // 0x8c0a2588: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a258a: bt 0x8c0a259c
    regs->cycles += 3;
    if (regs->t) { regs->cycles += 1; goto L_8c0a259c; }
L_8c0a258c:
    // block 0x8c0a258c fp mode pr=? sz=?
    // 0x8c0a258c: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a258e: bt 0x8c0a25b8
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a25b8; }
L_8c0a2590:
    // block 0x8c0a2590 fp mode pr=? sz=?
    // 0x8c0a2590: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a2592: bt 0x8c0a25f0
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a25f0; }
L_8c0a2594:
    // block 0x8c0a2594 fp mode pr=? sz=?
    // 0x8c0a2594: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c0a2596: bt 0x8c0a260c
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a260c; }
L_8c0a2598:
    // block 0x8c0a2598 fp mode pr=? sz=?
    // 0x8c0a2598: bra 0x8c0a2628
    regs->cycles += 2;
    {
        // 0x8c0a259a: nop (delay slot)
        /* nop */
        goto L_8c0a2628;
    }
L_8c0a259c:
    // block 0x8c0a259c fp mode pr=? sz=?
    // 0x8c0a259c: mov.l 0x8c0a25e4,r1
    regs->r[1] = 0x8c0fc8b8u;
    // 0x8c0a259e: jsr @r1
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a25a2u;
        // 0x8c0a25a0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a259eu; calls->invoke(calls->context, 0x8c0fc8b8u, fpu);
    }
L_8c0a25a2:;
    // 0x8c0a25a2: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a25a4: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a25a6: mova 0x8c0a25e8,r0
    regs->r[0] = 0x8c0a25e8u;
    // 0x8c0a25a8: fmov @r0,fr0
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 0, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 0, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a25aa: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a25ac: fmov @(r0,r15),fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[15] + regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u))); }
    // 0x8c0a25ae: fmac fr0,fr3,fr2
    event_set_fr(fpu, 2, fmaf(event_fr(fpu, 0), event_fr(fpu, 3), event_fr(fpu, 2)));
    // 0x8c0a25b0: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a25b2: fmov fr2,@(r0,r15)
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15] + regs->r[0], event_pair_store(fpu, 2)); } else { memory->write(memory->context, 0x8c0a25b2u, regs->r[15] + regs->r[0], event_f2u(event_fr(fpu, 2)), 32u); }
    // 0x8c0a25b4: bra 0x8c0a2628
    regs->cycles += 11;
    {
        // 0x8c0a25b6: nop (delay slot)
        /* nop */
        goto L_8c0a2628;
    }
L_8c0a25b8:
    // block 0x8c0a25b8 fp mode pr=? sz=?
    // 0x8c0a25b8: mov.l 0x8c0a25e4,r2
    regs->r[2] = 0x8c0fc8b8u;
    // 0x8c0a25ba: jsr @r2
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a25beu;
        // 0x8c0a25bc: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a25bau; calls->invoke(calls->context, 0x8c0fc8b8u, fpu);
    }
L_8c0a25be:;
    // 0x8c0a25be: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a25c0: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a25c2: mova 0x8c0a25ec,r0
    regs->r[0] = 0x8c0a25ecu;
    // 0x8c0a25c4: fmov @r0,fr0
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 0, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 0, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a25c6: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a25c8: fmov @(r0,r15),fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[15] + regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u))); }
    // 0x8c0a25ca: fmac fr0,fr3,fr2
    event_set_fr(fpu, 2, fmaf(event_fr(fpu, 0), event_fr(fpu, 3), event_fr(fpu, 2)));
    // 0x8c0a25cc: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a25ce: fmov fr2,@(r0,r15)
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15] + regs->r[0], event_pair_store(fpu, 2)); } else { memory->write(memory->context, 0x8c0a25ceu, regs->r[15] + regs->r[0], event_f2u(event_fr(fpu, 2)), 32u); }
    // 0x8c0a25d0: bra 0x8c0a2628
    regs->cycles += 11;
    {
        // 0x8c0a25d2: nop (delay slot)
        /* nop */
        goto L_8c0a2628;
    }
L_8c0a25f0:
    // block 0x8c0a25f0 fp mode pr=? sz=?
    // 0x8c0a25f0: mov.l 0x8c0a26a0,r2
    regs->r[2] = 0x8c0fc8b8u;
    // 0x8c0a25f2: jsr @r2
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a25f6u;
        // 0x8c0a25f4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a25f2u; calls->invoke(calls->context, 0x8c0fc8b8u, fpu);
    }
L_8c0a25f6:;
    // 0x8c0a25f6: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a25f8: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a25fa: mova 0x8c0a26a4,r0
    regs->r[0] = 0x8c0a26a4u;
    // 0x8c0a25fc: fmov @r0,fr0
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 0, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 0, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a25fe: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a2600: fmov @(r0,r15),fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[15] + regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u))); }
    // 0x8c0a2602: fmac fr0,fr3,fr2
    event_set_fr(fpu, 2, fmaf(event_fr(fpu, 0), event_fr(fpu, 3), event_fr(fpu, 2)));
    // 0x8c0a2604: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a2606: fmov fr2,@(r0,r15)
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15] + regs->r[0], event_pair_store(fpu, 2)); } else { memory->write(memory->context, 0x8c0a2606u, regs->r[15] + regs->r[0], event_f2u(event_fr(fpu, 2)), 32u); }
    // 0x8c0a2608: bra 0x8c0a2628
    regs->cycles += 11;
    {
        // 0x8c0a260a: nop (delay slot)
        /* nop */
        goto L_8c0a2628;
    }
L_8c0a260c:
    // block 0x8c0a260c fp mode pr=? sz=?
    // 0x8c0a260c: mov.l 0x8c0a26a0,r2
    regs->r[2] = 0x8c0fc8b8u;
    // 0x8c0a260e: jsr @r2
    regs->cycles += 3;
    {
        regs->pr = 0x8c0a2612u;
        // 0x8c0a2610: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a260eu; calls->invoke(calls->context, 0x8c0fc8b8u, fpu);
    }
L_8c0a2612:;
    // 0x8c0a2612: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a2614: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a2616: mova 0x8c0a26a8,r0
    regs->r[0] = 0x8c0a26a8u;
    // 0x8c0a2618: fmov @r0,fr0
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 0, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 0, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a261a: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a261c: fmov @(r0,r15),fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[15] + regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u))); }
    // 0x8c0a261e: fmac fr0,fr3,fr2
    event_set_fr(fpu, 2, fmaf(event_fr(fpu, 0), event_fr(fpu, 3), event_fr(fpu, 2)));
    // 0x8c0a2620: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a2622: fmov fr2,@(r0,r15)
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15] + regs->r[0], event_pair_store(fpu, 2)); } else { memory->write(memory->context, 0x8c0a2622u, regs->r[15] + regs->r[0], event_f2u(event_fr(fpu, 2)), 32u); }
    // 0x8c0a2624: bra 0x8c0a2628
    regs->cycles += 11;
    {
        // 0x8c0a2626: nop (delay slot)
        /* nop */
        goto L_8c0a2628;
    }
L_8c0a2628:
    // block 0x8c0a2628 fp mode pr=? sz=?
    // 0x8c0a2628: bra 0x8c0a2640
    regs->cycles += 2;
    {
        // 0x8c0a262a: nop (delay slot)
        /* nop */
        goto L_8c0a2640;
    }
L_8c0a262c:
    // block 0x8c0a262c fp mode pr=? sz=?
    // 0x8c0a262c: mov.w 0x8c0a269c,r0
    regs->r[0] = (uint32_t)(136);
    // 0x8c0a262e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2630: add #1,r3
    regs->r[3] += (uint32_t)(1);
    // 0x8c0a2632: mov.w 0x8c0a269c,r0
    regs->r[0] = (uint32_t)(136);
    // 0x8c0a2634: mov.l r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2634u, regs->r[15] + regs->r[0], regs->r[3], 32u);
    regs->cycles += 5;
L_8c0a2636:
    // block 0x8c0a2636 fp mode pr=? sz=?
    // 0x8c0a2636: mov #4,r2
    regs->r[2] = (uint32_t)(4);
    // 0x8c0a2638: mov.w 0x8c0a269c,r0
    regs->r[0] = (uint32_t)(136);
    // 0x8c0a263a: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a263c: cmp/ge r2,r1
    regs->t = (int32_t)(regs->r[1]) >= (int32_t)(regs->r[2]);
    // 0x8c0a263e: bf 0x8c0a2578
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; if (calls->poll) calls->poll(calls->context, 0x8c0a2578u, fpu); goto L_8c0a2578; }
L_8c0a2640:
    // block 0x8c0a2640 fp mode pr=? sz=?
    // 0x8c0a2640: mov #104,r0
    regs->r[0] = (uint32_t)(104);
    // 0x8c0a2642: fmov @(r0,r15),fr3
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 3, event_read_pair(memory, regs->r[15] + regs->r[0])); } else { event_set_fr(fpu, 3, event_u2f(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u))); }
    // 0x8c0a2644: ftrc fr3,fpul
    if (fpu->fpscr & FPSCR_PR) { fpu->fpul = event_ftrc(event_get_dr(fpu, 2)); } else { fpu->fpul = event_ftrc(event_fr(fpu, 3)); }
    // 0x8c0a2646: sts fpul,r3
    regs->r[3] = fpu->fpul;
    // 0x8c0a2648: exts.w r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int16_t)(regs->r[3])));
    // 0x8c0a264a: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a264c: bt 0x8c0a265c
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a265c; }
L_8c0a264e:
    // block 0x8c0a264e fp mode pr=? sz=?
    // 0x8c0a264e: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2650: mov.w 0x8c0a269e,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2652: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2654: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2656: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2658: rts
    regs->cycles += 7;
    {
        // 0x8c0a265a: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a265c:
    // block 0x8c0a265c fp mode pr=? sz=?
    // 0x8c0a265c: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a265e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2660: mov.b @(2,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 2u, 8u))));
    // 0x8c0a2662: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2664: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a2666: bt 0x8c0a26ac
    regs->cycles += 6;
    if (regs->t) { regs->cycles += 1; goto L_8c0a26ac; }
L_8c0a2668:
    // block 0x8c0a2668 fp mode pr=? sz=?
    // 0x8c0a2668: cmp/eq #7,r0
    regs->t = regs->r[0] == (uint32_t)(7);
    // 0x8c0a266a: bf 0x8c0a2670
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2670; }
L_8c0a266c:
    // block 0x8c0a266c fp mode pr=? sz=?
    // 0x8c0a266c: bra 0x8c0a2778
    regs->cycles += 2;
    {
        // 0x8c0a266e: nop (delay slot)
        /* nop */
        goto L_8c0a2778;
    }
L_8c0a2670:
    // block 0x8c0a2670 fp mode pr=? sz=?
    // 0x8c0a2670: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a2672: bf 0x8c0a2678
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2678; }
L_8c0a2674:
    // block 0x8c0a2674 fp mode pr=? sz=?
    // 0x8c0a2674: bra 0x8c0a2778
    regs->cycles += 2;
    {
        // 0x8c0a2676: nop (delay slot)
        /* nop */
        goto L_8c0a2778;
    }
L_8c0a2678:
    // block 0x8c0a2678 fp mode pr=? sz=?
    // 0x8c0a2678: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a267a: bf 0x8c0a2680
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2680; }
L_8c0a267c:
    // block 0x8c0a267c fp mode pr=? sz=?
    // 0x8c0a267c: bra 0x8c0a2890
    regs->cycles += 2;
    {
        // 0x8c0a267e: nop (delay slot)
        /* nop */
        goto L_8c0a2890;
    }
L_8c0a2680:
    // block 0x8c0a2680 fp mode pr=? sz=?
    // 0x8c0a2680: cmp/eq #3,r0
    regs->t = regs->r[0] == (uint32_t)(3);
    // 0x8c0a2682: bf 0x8c0a2688
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2688; }
L_8c0a2684:
    // block 0x8c0a2684 fp mode pr=? sz=?
    // 0x8c0a2684: bra 0x8c0a29a8
    regs->cycles += 2;
    {
        // 0x8c0a2686: nop (delay slot)
        /* nop */
        goto L_8c0a29a8;
    }
L_8c0a2688:
    // block 0x8c0a2688 fp mode pr=? sz=?
    // 0x8c0a2688: cmp/eq #4,r0
    regs->t = regs->r[0] == (uint32_t)(4);
    // 0x8c0a268a: bf 0x8c0a2690
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2690; }
L_8c0a268c:
    // block 0x8c0a268c fp mode pr=? sz=?
    // 0x8c0a268c: bra 0x8c0a2bd2
    regs->cycles += 2;
    {
        // 0x8c0a268e: nop (delay slot)
        /* nop */
        goto L_8c0a2bd2;
    }
L_8c0a2690:
    // block 0x8c0a2690 fp mode pr=? sz=?
    // 0x8c0a2690: cmp/eq #8,r0
    regs->t = regs->r[0] == (uint32_t)(8);
    // 0x8c0a2692: bf 0x8c0a2698
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2698; }
L_8c0a2694:
    // block 0x8c0a2694 fp mode pr=? sz=?
    // 0x8c0a2694: bra 0x8c0a2d4e
    regs->cycles += 2;
    {
        // 0x8c0a2696: nop (delay slot)
        /* nop */
        goto L_8c0a2d4e;
    }
L_8c0a2698:
    // block 0x8c0a2698 fp mode pr=? sz=?
    // 0x8c0a2698: bra 0x8c0a2ea0
    regs->cycles += 2;
    {
        // 0x8c0a269a: nop (delay slot)
        /* nop */
        goto L_8c0a2ea0;
    }
L_8c0a26ac:
    // block 0x8c0a26ac fp mode pr=? sz=?
    // 0x8c0a26ac: mov #1,r2
    regs->r[2] = (uint32_t)(1);
    // 0x8c0a26ae: mov #31,r0
    regs->r[0] = (uint32_t)(31);
    // 0x8c0a26b0: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a26b0u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a26b2: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a26b4: mov.w @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a26b6: extu.w r1,r1
    regs->r[1] = regs->r[1] & 0xffffu;
    // 0x8c0a26b8: mov.l r1,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a26b8u, regs->r[15], regs->r[1], 32u);
    // 0x8c0a26ba: mov.l 0x8c0a2768,r2
    regs->r[2] = 0x8c111480u;
    // 0x8c0a26bc: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a26bcu, regs->r[15], regs->r[2], 32u);
    // 0x8c0a26be: mov r15,r4
    regs->r[4] = regs->r[15];
    // 0x8c0a26c0: add #40,r4
    regs->r[4] += (uint32_t)(40);
    // 0x8c0a26c2: mov.l 0x8c0a276c,r1
    regs->r[1] = 0x8c0fc934u;
    // 0x8c0a26c4: jsr @r1
    regs->cycles += 14;
    {
        regs->pr = 0x8c0a26c8u;
        // 0x8c0a26c6: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a26c4u; calls->invoke(calls->context, 0x8c0fc934u, fpu);
    }
L_8c0a26c8:;
    // 0x8c0a26c8: add #8,r15
    regs->r[15] += (uint32_t)(8);
    // 0x8c0a26ca: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a26cc: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a26ce: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a26d0: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a26d2: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a26d4: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a26d6: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a26d8: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a26da: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a26dau, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a26dc: mov.w 0x8c0a2762,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a26de: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a26e0: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0a26e2: and #15,r0
    regs->r[0] &= 15u;
    // 0x8c0a26e4: cmp/eq #4,r0
    regs->t = regs->r[0] == (uint32_t)(4);
    // 0x8c0a26e6: bf 0x8c0a26f2
    regs->cycles += 16;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a26f2; }
L_8c0a26e8:
    // block 0x8c0a26e8 fp mode pr=? sz=?
    // 0x8c0a26e8: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a26ea: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a26ec: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a26ecu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a26ee: bra 0x8c0a2748
    regs->cycles += 5;
    {
        // 0x8c0a26f0: nop (delay slot)
        /* nop */
        goto L_8c0a2748;
    }
L_8c0a26f2:
    // block 0x8c0a26f2 fp mode pr=? sz=?
    // 0x8c0a26f2: mov.w 0x8c0a2762,r0
    regs->r[0] = (uint32_t)(144);
    // 0x8c0a26f4: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a26f6: shlr8 r0
    regs->r[0] >>= 8;
    // 0x8c0a26f8: and #15,r0
    regs->r[0] &= 15u;
    // 0x8c0a26fa: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a26fc: bf 0x8c0a2708
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2708; }
L_8c0a26fe:
    // block 0x8c0a26fe fp mode pr=? sz=?
    // 0x8c0a26fe: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0a2700: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2702: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2702u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2704: bra 0x8c0a2748
    regs->cycles += 5;
    {
        // 0x8c0a2706: nop (delay slot)
        /* nop */
        goto L_8c0a2748;
    }
L_8c0a2708:
    // block 0x8c0a2708 fp mode pr=? sz=?
    // 0x8c0a2708: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a270a: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a270c: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a270e: mov #2,r1
    regs->r[1] = (uint32_t)(2);
    // 0x8c0a2710: cmp/ge r1,r2
    regs->t = (int32_t)(regs->r[2]) >= (int32_t)(regs->r[1]);
    // 0x8c0a2712: bf 0x8c0a2720
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2720; }
L_8c0a2714:
    // block 0x8c0a2714 fp mode pr=? sz=?
    // 0x8c0a2714: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2716: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2718: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a271a: mov #5,r2
    regs->r[2] = (uint32_t)(5);
    // 0x8c0a271c: cmp/gt r2,r0
    regs->t = (int32_t)(regs->r[0]) > (int32_t)(regs->r[2]);
    // 0x8c0a271e: bf 0x8c0a2726
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2726; }
L_8c0a2720:
    // block 0x8c0a2720 fp mode pr=? sz=?
    // 0x8c0a2720: mov #31,r1
    regs->r[1] = (uint32_t)(31);
    // 0x8c0a2722: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2724: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2724u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 3;
L_8c0a2726:
    // block 0x8c0a2726 fp mode pr=? sz=?
    // 0x8c0a2726: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2728: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a272a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a272c: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a272e: bf 0x8c0a2748
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2748; }
L_8c0a2730:
    // block 0x8c0a2730 fp mode pr=? sz=?
    // 0x8c0a2730: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2732: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2734: mov.b @(3,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + 3u, 8u))));
    // 0x8c0a2736: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a2738: mov #6,r5
    regs->r[5] = (uint32_t)(6);
    // 0x8c0a273a: mov #2,r4
    regs->r[4] = (uint32_t)(2);
    // 0x8c0a273c: mov.l 0x8c0a2770,r3
    regs->r[3] = 0x8c0a04a8u;
    // 0x8c0a273e: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a2742u;
        // 0x8c0a2740: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a273eu; calls->invoke(calls->context, 0x8c0a04a8u, fpu);
    }
L_8c0a2742:;
    // 0x8c0a2742: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2744: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2746: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2746u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    regs->cycles += 3;
L_8c0a2748:
    // block 0x8c0a2748 fp mode pr=? sz=?
    // 0x8c0a2748: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a274a: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a274c: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a274e: mov.w 0x8c0a2764,r2
    regs->r[2] = (uint32_t)(255);
    // 0x8c0a2750: cmp/eq r2,r3
    regs->t = regs->r[3] == regs->r[2];
    // 0x8c0a2752: bf 0x8c0a2774
    regs->cycles += 6;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2774; }
L_8c0a2754:
    // block 0x8c0a2754 fp mode pr=? sz=?
    // 0x8c0a2754: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2756: mov.w 0x8c0a2766,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2758: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a275a: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a275c: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a275e: rts
    regs->cycles += 7;
    {
        // 0x8c0a2760: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2774:
    // block 0x8c0a2774 fp mode pr=? sz=?
    // 0x8c0a2774: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a2776: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a2778:
    // block 0x8c0a2778 fp mode pr=? sz=?
    // 0x8c0a2778: mov #14,r1
    regs->r[1] = (uint32_t)(14);
    // 0x8c0a277a: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a277c: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a277cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a277e: mov #14,r2
    regs->r[2] = (uint32_t)(14);
    // 0x8c0a2780: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2782: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2782u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2784: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a2786: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a2788: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a278a: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a278c: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a278e: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2790: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2790u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2792: mov.b @(5,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 5u, 8u))));
    // 0x8c0a2794: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2796: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2798: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a279a: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c0a279c: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c0a279e: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a27a0: bt 0x8c0a27ae
    regs->cycles += 21;
    if (regs->t) { regs->cycles += 1; goto L_8c0a27ae; }
L_8c0a27a2:
    // block 0x8c0a27a2 fp mode pr=? sz=?
    // 0x8c0a27a2: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a27a4: bt 0x8c0a27bc
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a27bc; }
L_8c0a27a6:
    // block 0x8c0a27a6 fp mode pr=? sz=?
    // 0x8c0a27a6: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a27a8: bt 0x8c0a27d4
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a27d4; }
L_8c0a27aa:
    // block 0x8c0a27aa fp mode pr=? sz=?
    // 0x8c0a27aa: bra 0x8c0a27ec
    regs->cycles += 2;
    {
        // 0x8c0a27ac: nop (delay slot)
        /* nop */
        goto L_8c0a27ec;
    }
L_8c0a27ae:
    // block 0x8c0a27ae fp mode pr=? sz=?
    // 0x8c0a27ae: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27b0: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27b2: add #5,r1
    regs->r[1] += (uint32_t)(5);
    // 0x8c0a27b4: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27b6: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a27b6u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a27b8: bra 0x8c0a27fa
    regs->cycles += 7;
    {
        // 0x8c0a27ba: nop (delay slot)
        /* nop */
        goto L_8c0a27fa;
    }
L_8c0a27bc:
    // block 0x8c0a27bc fp mode pr=? sz=?
    // 0x8c0a27bc: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a27be: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27c0: add #6,r2
    regs->r[2] += (uint32_t)(6);
    // 0x8c0a27c2: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a27c4: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a27c4u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a27c6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27c8: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27ca: add #9,r1
    regs->r[1] += (uint32_t)(9);
    // 0x8c0a27cc: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27ce: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a27ceu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a27d0: bra 0x8c0a27fa
    regs->cycles += 12;
    {
        // 0x8c0a27d2: nop (delay slot)
        /* nop */
        goto L_8c0a27fa;
    }
L_8c0a27d4:
    // block 0x8c0a27d4 fp mode pr=? sz=?
    // 0x8c0a27d4: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a27d6: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27d8: add #10,r2
    regs->r[2] += (uint32_t)(10);
    // 0x8c0a27da: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a27dc: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a27dcu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a27de: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27e0: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27e2: add #13,r1
    regs->r[1] += (uint32_t)(13);
    // 0x8c0a27e4: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27e6: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a27e6u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a27e8: bra 0x8c0a27fa
    regs->cycles += 12;
    {
        // 0x8c0a27ea: nop (delay slot)
        /* nop */
        goto L_8c0a27fa;
    }
L_8c0a27ec:
    // block 0x8c0a27ec fp mode pr=? sz=?
    // 0x8c0a27ec: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27ee: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27f0: add #5,r2
    regs->r[2] += (uint32_t)(5);
    // 0x8c0a27f2: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a27f4: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a27f4u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a27f6: bra 0x8c0a27fa
    regs->cycles += 7;
    {
        // 0x8c0a27f8: nop (delay slot)
        /* nop */
        goto L_8c0a27fa;
    }
L_8c0a27fa:
    // block 0x8c0a27fa fp mode pr=? sz=?
    // 0x8c0a27fa: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a27fc: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a27fe: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2800: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a2802: bt 0x8c0a283c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a283c; }
L_8c0a2804:
    // block 0x8c0a2804 fp mode pr=? sz=?
    // 0x8c0a2804: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2806: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2808: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a280a: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a280c: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a280e: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2810: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2812: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2814: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2816: sub r1,r3
    regs->r[3] -= regs->r[1];
    // 0x8c0a2818: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a281a: bf 0x8c0a282a
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a282a; }
L_8c0a281c:
    // block 0x8c0a281c fp mode pr=? sz=?
    // 0x8c0a281c: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a281e: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2820: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2822: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2824: sub r3,r2
    regs->r[2] -= regs->r[3];
    // 0x8c0a2826: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2828: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2828u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    regs->cycles += 7;
L_8c0a282a:
    // block 0x8c0a282a fp mode pr=? sz=?
    // 0x8c0a282a: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a282c: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a282e: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2830: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2832: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a2834: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2836: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2836u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2838: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a283a: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a283au, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 9;
L_8c0a283c:
    // block 0x8c0a283c fp mode pr=? sz=?
    // 0x8c0a283c: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a283e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2840: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a2842: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a2844: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2846: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2848: add #1,r5
    regs->r[5] += (uint32_t)(1);
    // 0x8c0a284a: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a284c: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a284e: mov.l 0x8c0a288c,r2
    regs->r[2] = 0x8c0a0576u;
    // 0x8c0a2850: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2854u;
        // 0x8c0a2852: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2850u; calls->invoke(calls->context, 0x8c0a0576u, fpu);
    }
L_8c0a2854:;
    // 0x8c0a2854: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2856: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2858: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2858u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a285a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a285c: mov.w 0x8c0a2886,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a285e: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c0a2860: bt 0x8c0a2874
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2874; }
L_8c0a2862:
    // block 0x8c0a2862 fp mode pr=? sz=?
    // 0x8c0a2862: mov #1,r1
    regs->r[1] = (uint32_t)(1);
    // 0x8c0a2864: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2866: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2866u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2868: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a286a: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a286c: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a286e: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a286eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2870: bra 0x8c0a2882
    regs->cycles += 9;
    {
        // 0x8c0a2872: nop (delay slot)
        /* nop */
        goto L_8c0a2882;
    }
L_8c0a2874:
    // block 0x8c0a2874 fp mode pr=? sz=?
    // 0x8c0a2874: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2876: mov.w 0x8c0a2888,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2878: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a287a: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a287c: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a287e: rts
    regs->cycles += 7;
    {
        // 0x8c0a2880: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2882:
    // block 0x8c0a2882 fp mode pr=? sz=?
    // 0x8c0a2882: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a2884: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a2890:
    // block 0x8c0a2890 fp mode pr=? sz=?
    // 0x8c0a2890: mov #14,r2
    regs->r[2] = (uint32_t)(14);
    // 0x8c0a2892: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2894: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2894u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2896: mov #14,r1
    regs->r[1] = (uint32_t)(14);
    // 0x8c0a2898: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a289a: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a289au, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a289c: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a289e: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a28a0: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a28a2: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a28a4: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a28a6: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a28a8: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a28a8u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a28aa: mov.b @(5,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 5u, 8u))));
    // 0x8c0a28ac: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a28ae: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a28b0: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a28b2: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c0a28b4: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c0a28b6: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a28b8: bt 0x8c0a28c6
    regs->cycles += 21;
    if (regs->t) { regs->cycles += 1; goto L_8c0a28c6; }
L_8c0a28ba:
    // block 0x8c0a28ba fp mode pr=? sz=?
    // 0x8c0a28ba: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a28bc: bt 0x8c0a28d4
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a28d4; }
L_8c0a28be:
    // block 0x8c0a28be fp mode pr=? sz=?
    // 0x8c0a28be: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a28c0: bt 0x8c0a28ec
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a28ec; }
L_8c0a28c2:
    // block 0x8c0a28c2 fp mode pr=? sz=?
    // 0x8c0a28c2: bra 0x8c0a2904
    regs->cycles += 2;
    {
        // 0x8c0a28c4: nop (delay slot)
        /* nop */
        goto L_8c0a2904;
    }
L_8c0a28c6:
    // block 0x8c0a28c6 fp mode pr=? sz=?
    // 0x8c0a28c6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28c8: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a28ca: add #5,r1
    regs->r[1] += (uint32_t)(5);
    // 0x8c0a28cc: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28ce: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a28ceu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a28d0: bra 0x8c0a2912
    regs->cycles += 7;
    {
        // 0x8c0a28d2: nop (delay slot)
        /* nop */
        goto L_8c0a2912;
    }
L_8c0a28d4:
    // block 0x8c0a28d4 fp mode pr=? sz=?
    // 0x8c0a28d4: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a28d6: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a28d8: add #6,r2
    regs->r[2] += (uint32_t)(6);
    // 0x8c0a28da: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a28dc: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a28dcu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a28de: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28e0: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a28e2: add #9,r1
    regs->r[1] += (uint32_t)(9);
    // 0x8c0a28e4: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28e6: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a28e6u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a28e8: bra 0x8c0a2912
    regs->cycles += 12;
    {
        // 0x8c0a28ea: nop (delay slot)
        /* nop */
        goto L_8c0a2912;
    }
L_8c0a28ec:
    // block 0x8c0a28ec fp mode pr=? sz=?
    // 0x8c0a28ec: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a28ee: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a28f0: add #10,r2
    regs->r[2] += (uint32_t)(10);
    // 0x8c0a28f2: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a28f4: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a28f4u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a28f6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28f8: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a28fa: add #13,r1
    regs->r[1] += (uint32_t)(13);
    // 0x8c0a28fc: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a28fe: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a28feu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2900: bra 0x8c0a2912
    regs->cycles += 12;
    {
        // 0x8c0a2902: nop (delay slot)
        /* nop */
        goto L_8c0a2912;
    }
L_8c0a2904:
    // block 0x8c0a2904 fp mode pr=? sz=?
    // 0x8c0a2904: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2906: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2908: add #5,r2
    regs->r[2] += (uint32_t)(5);
    // 0x8c0a290a: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a290c: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a290cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a290e: bra 0x8c0a2912
    regs->cycles += 7;
    {
        // 0x8c0a2910: nop (delay slot)
        /* nop */
        goto L_8c0a2912;
    }
L_8c0a2912:
    // block 0x8c0a2912 fp mode pr=? sz=?
    // 0x8c0a2912: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2914: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2916: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2918: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a291a: bt 0x8c0a2954
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2954; }
L_8c0a291c:
    // block 0x8c0a291c fp mode pr=? sz=?
    // 0x8c0a291c: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a291e: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2920: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a2922: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2924: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2926: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2928: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a292a: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a292c: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a292e: sub r1,r3
    regs->r[3] -= regs->r[1];
    // 0x8c0a2930: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a2932: bf 0x8c0a2942
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2942; }
L_8c0a2934:
    // block 0x8c0a2934 fp mode pr=? sz=?
    // 0x8c0a2934: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2936: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2938: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a293a: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a293c: sub r3,r2
    regs->r[2] -= regs->r[3];
    // 0x8c0a293e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2940: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2940u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    regs->cycles += 7;
L_8c0a2942:
    // block 0x8c0a2942 fp mode pr=? sz=?
    // 0x8c0a2942: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2944: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2946: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2948: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a294a: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a294c: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a294e: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a294eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2950: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2952: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2952u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 9;
L_8c0a2954:
    // block 0x8c0a2954 fp mode pr=? sz=?
    // 0x8c0a2954: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2956: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2958: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a295a: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a295c: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a295e: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2960: add #1,r5
    regs->r[5] += (uint32_t)(1);
    // 0x8c0a2962: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2964: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2966: mov.l 0x8c0a29a4,r2
    regs->r[2] = 0x8c0a0576u;
    // 0x8c0a2968: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a296cu;
        // 0x8c0a296a: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2968u; calls->invoke(calls->context, 0x8c0a0576u, fpu);
    }
L_8c0a296c:;
    // 0x8c0a296c: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a296e: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2970: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2970u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2972: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2974: mov.w 0x8c0a299e,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a2976: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c0a2978: bt 0x8c0a298c
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a298c; }
L_8c0a297a:
    // block 0x8c0a297a fp mode pr=? sz=?
    // 0x8c0a297a: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a297c: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a297e: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a297eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2980: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a2982: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2984: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a2986: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2986u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2988: bra 0x8c0a299a
    regs->cycles += 9;
    {
        // 0x8c0a298a: nop (delay slot)
        /* nop */
        goto L_8c0a299a;
    }
L_8c0a298c:
    // block 0x8c0a298c fp mode pr=? sz=?
    // 0x8c0a298c: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a298e: mov.w 0x8c0a29a0,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2990: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2992: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2994: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2996: rts
    regs->cycles += 7;
    {
        // 0x8c0a2998: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a299a:
    // block 0x8c0a299a fp mode pr=? sz=?
    // 0x8c0a299a: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a299c: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a29a8:
    // block 0x8c0a29a8 fp mode pr=? sz=?
    // 0x8c0a29a8: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a29aa: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a29ac: mov.w 0x8c0a2a7c,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a29ae: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a29b0: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a29b2: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a29b4: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c0a29b6: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c0a29b8: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a29ba: add #8,r0
    regs->r[0] += (uint32_t)(8);
    // 0x8c0a29bc: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a29be: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a29c0: mov.b r0,@r2
    memory->write(memory->context, 0x8c0a29c0u, regs->r[2], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a29c2: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a29c4: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a29c6: mov.w 0x8c0a2a7c,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a29c8: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a29ca: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a29cc: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a29ce: mov r0,r3
    regs->r[3] = regs->r[0];
    // 0x8c0a29d0: shll r0
    regs->t = regs->r[0] >> 31; regs->r[0] <<= 1;
    // 0x8c0a29d2: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a29d4: add #8,r0
    regs->r[0] += (uint32_t)(8);
    // 0x8c0a29d6: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a29d8: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a29da: mov.b r0,@r3
    memory->write(memory->context, 0x8c0a29dau, regs->r[3], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a29dc: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a29de: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a29e0: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a29e2: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c0a29e4: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a29e6: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a29e8: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a29ea: add #101,r3
    regs->r[3] += (uint32_t)(101);
    // 0x8c0a29ec: mov.b r0,@r3
    memory->write(memory->context, 0x8c0a29ecu, regs->r[3], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a29ee: mov.b @(5,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1] + 5u, 8u))));
    // 0x8c0a29f0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a29f2: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a29f4: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a29f6: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c0a29f8: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c0a29fa: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a29fc: bt 0x8c0a2a0a
    regs->cycles += 43;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2a0a; }
L_8c0a29fe:
    // block 0x8c0a29fe fp mode pr=? sz=?
    // 0x8c0a29fe: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a2a00: bt 0x8c0a2a42
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2a42; }
L_8c0a2a02:
    // block 0x8c0a2a02 fp mode pr=? sz=?
    // 0x8c0a2a02: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a2a04: bt 0x8c0a2a7e
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2a7e; }
L_8c0a2a06:
    // block 0x8c0a2a06 fp mode pr=? sz=?
    // 0x8c0a2a06: bra 0x8c0a2ab6
    regs->cycles += 2;
    {
        // 0x8c0a2a08: nop (delay slot)
        /* nop */
        goto L_8c0a2ab6;
    }
L_8c0a2a0a:
    // block 0x8c0a2a0a fp mode pr=? sz=?
    // 0x8c0a2a0a: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a0c: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a0e: mov.w 0x8c0a2a7c,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a2a10: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2a12: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2a14: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a16: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a18: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a2a1a: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a2a1c: mov.b @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a2a1e: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a2a20: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2a22: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2a22u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2a24: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a26: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a28: mov.w 0x8c0a2a7c,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a2a2a: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2a2c: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2a2e: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a30: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a32: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2a34: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a2a36: mov.b @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a2a38: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0a2a3a: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2a3c: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2a3cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2a3e: bra 0x8c0a2af2
    regs->cycles += 28;
    {
        // 0x8c0a2a40: nop (delay slot)
        /* nop */
        goto L_8c0a2af2;
    }
L_8c0a2a42:
    // block 0x8c0a2a42 fp mode pr=? sz=?
    // 0x8c0a2a42: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a44: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a46: mov.w 0x8c0a2a7c,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a2a48: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2a4a: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2a4c: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a4e: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a50: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a2a52: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a2a54: mov.b @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a2a56: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a2a58: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2a5a: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2a5au, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2a5c: mov.w 0x8c0a2a7a,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a5e: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a60: mov.w 0x8c0a2a7c,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a2a62: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2a64: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2a66: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a68: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a6a: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2a6c: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a2a6e: mov.b @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a2a70: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0a2a72: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2a74: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2a74u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2a76: bra 0x8c0a2af2
    regs->cycles += 28;
    {
        // 0x8c0a2a78: nop (delay slot)
        /* nop */
        goto L_8c0a2af2;
    }
L_8c0a2a7e:
    // block 0x8c0a2a7e fp mode pr=? sz=?
    // 0x8c0a2a7e: mov.w 0x8c0a2aee,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a80: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a82: mov.w 0x8c0a2af0,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a2a84: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2a86: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2a88: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a8a: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2a8c: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a2a8e: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a2a90: mov.b @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a2a92: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a2a94: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2a96: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2a96u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2a98: mov.w 0x8c0a2aee,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2a9a: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2a9c: mov.w 0x8c0a2af0,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a2a9e: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2aa0: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2aa2: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2aa4: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2aa6: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2aa8: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a2aaa: mov.b @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a2aac: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0a2aae: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2ab0: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2ab0u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2ab2: bra 0x8c0a2af2
    regs->cycles += 28;
    {
        // 0x8c0a2ab4: nop (delay slot)
        /* nop */
        goto L_8c0a2af2;
    }
L_8c0a2ab6:
    // block 0x8c0a2ab6 fp mode pr=? sz=?
    // 0x8c0a2ab6: mov.w 0x8c0a2aee,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2ab8: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2aba: mov.w 0x8c0a2af0,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a2abc: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2abe: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2ac0: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2ac2: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2ac4: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a2ac6: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a2ac8: mov.b @r2,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a2aca: add r0,r2
    regs->r[2] += regs->r[0];
    // 0x8c0a2acc: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2ace: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2aceu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2ad0: mov.w 0x8c0a2aee,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2ad2: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2ad4: mov.w 0x8c0a2af0,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a2ad6: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2ad8: and #48,r0
    regs->r[0] &= 48u;
    // 0x8c0a2ada: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2adc: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2ade: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2ae0: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a2ae2: mov.b @r3,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a2ae4: add r0,r3
    regs->r[3] += regs->r[0];
    // 0x8c0a2ae6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2ae8: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2ae8u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2aea: bra 0x8c0a2af2
    regs->cycles += 28;
    {
        // 0x8c0a2aec: nop (delay slot)
        /* nop */
        goto L_8c0a2af2;
    }
L_8c0a2af2:
    // block 0x8c0a2af2 fp mode pr=? sz=?
    // 0x8c0a2af2: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2af4: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2af6: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2af8: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a2afa: bt 0x8c0a2b34
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2b34; }
L_8c0a2afc:
    // block 0x8c0a2afc fp mode pr=? sz=?
    // 0x8c0a2afc: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2afe: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b00: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a2b02: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2b04: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b06: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2b08: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2b0a: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b0c: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2b0e: sub r1,r3
    regs->r[3] -= regs->r[1];
    // 0x8c0a2b10: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a2b12: bf 0x8c0a2b22
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2b22; }
L_8c0a2b14:
    // block 0x8c0a2b14 fp mode pr=? sz=?
    // 0x8c0a2b14: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2b16: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b18: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2b1a: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b1c: sub r3,r2
    regs->r[2] -= regs->r[3];
    // 0x8c0a2b1e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2b20: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2b20u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    regs->cycles += 7;
L_8c0a2b22:
    // block 0x8c0a2b22 fp mode pr=? sz=?
    // 0x8c0a2b22: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2b24: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b26: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2b28: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b2a: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a2b2c: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2b2e: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2b2eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2b30: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2b32: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2b32u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 9;
L_8c0a2b34:
    // block 0x8c0a2b34 fp mode pr=? sz=?
    // 0x8c0a2b34: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2b36: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2b38: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a2b3a: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a2b3c: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2b3e: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b40: add #1,r5
    regs->r[5] += (uint32_t)(1);
    // 0x8c0a2b42: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2b44: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b46: mov.l 0x8c0a2b80,r2
    regs->r[2] = 0x8c0a0576u;
    // 0x8c0a2b48: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2b4cu;
        // 0x8c0a2b4a: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2b48u; calls->invoke(calls->context, 0x8c0a0576u, fpu);
    }
L_8c0a2b4c:;
    // 0x8c0a2b4c: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2b4e: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2b50: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2b50u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2b52: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2b54: mov.w 0x8c0a2b7a,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a2b56: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c0a2b58: bt 0x8c0a2bc0
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2bc0; }
L_8c0a2b5a:
    // block 0x8c0a2b5a fp mode pr=? sz=?
    // 0x8c0a2b5a: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2b5c: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b5e: add #2,r1
    regs->r[1] += (uint32_t)(2);
    // 0x8c0a2b60: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2b62: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2b62u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2b64: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2b66: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c0a2b68: cmp/gt r3,r1
    regs->t = (int32_t)(regs->r[1]) > (int32_t)(regs->r[3]);
    // 0x8c0a2b6a: bf 0x8c0a2b84
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2b84; }
L_8c0a2b6c:
    // block 0x8c0a2b6c fp mode pr=? sz=?
    // 0x8c0a2b6c: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2b6e: mov.w 0x8c0a2b7c,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2b70: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2b72: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2b74: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2b76: rts
    regs->cycles += 7;
    {
        // 0x8c0a2b78: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2b84:
    // block 0x8c0a2b84 fp mode pr=? sz=?
    // 0x8c0a2b84: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a2b86: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a2b88: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2b88u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2b8a: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a2b8c: mov.w @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a2b8e: mov.l r5,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2b8eu, regs->r[15], regs->r[5], 32u);
    // 0x8c0a2b90: mov #121,r0
    regs->r[0] = (uint32_t)(121);
    // 0x8c0a2b92: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2b94: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a2b96: mov.l 0x8c0a2c4c,r3
    regs->r[3] = 0x8c0bcb58u;
    // 0x8c0a2b98: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2b9cu;
        // 0x8c0a2b9a: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2b98u; calls->invoke(calls->context, 0x8c0bcb58u, fpu);
    }
L_8c0a2b9c:;
    // 0x8c0a2b9c: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0a2b9e: mov.l @r15+,r5
    regs->r[5] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2ba0: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2ba2: mov.b @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2ba4: mov.l 0x8c0a2c50,r3
    regs->r[3] = 0x8c09f0acu;
    // 0x8c0a2ba6: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a2baau;
        // 0x8c0a2ba8: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2ba6u; calls->invoke(calls->context, 0x8c09f0acu, fpu);
    }
L_8c0a2baa:;
    // 0x8c0a2baa: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a2bac: bf 0x8c0a2bbc
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2bbc; }
L_8c0a2bae:
    // block 0x8c0a2bae fp mode pr=? sz=?
    // 0x8c0a2bae: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2bb0: mov.w 0x8c0a2c44,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2bb2: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2bb4: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2bb6: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2bb8: rts
    regs->cycles += 7;
    {
        // 0x8c0a2bba: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2bbc:
    // block 0x8c0a2bbc fp mode pr=? sz=?
    // 0x8c0a2bbc: bra 0x8c0a2bce
    regs->cycles += 2;
    {
        // 0x8c0a2bbe: nop (delay slot)
        /* nop */
        goto L_8c0a2bce;
    }
L_8c0a2bc0:
    // block 0x8c0a2bc0 fp mode pr=? sz=?
    // 0x8c0a2bc0: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2bc2: mov.w 0x8c0a2c44,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2bc4: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2bc6: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2bc8: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2bca: rts
    regs->cycles += 7;
    {
        // 0x8c0a2bcc: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2bce:
    // block 0x8c0a2bce fp mode pr=? sz=?
    // 0x8c0a2bce: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a2bd0: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a2bd2:
    // block 0x8c0a2bd2 fp mode pr=? sz=?
    // 0x8c0a2bd2: mov.w 0x8c0a2c46,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2bd4: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2bd6: mov.w 0x8c0a2c48,r1
    regs->r[1] = (uint32_t)(220);
    // 0x8c0a2bd8: mov.l @(r0,r1),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a2bda: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a2bdc: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2bde: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c0a2be0: mov r15,r2
    regs->r[2] = regs->r[15];
    // 0x8c0a2be2: add #103,r2
    regs->r[2] += (uint32_t)(103);
    // 0x8c0a2be4: mov.b r0,@r2
    memory->write(memory->context, 0x8c0a2be4u, regs->r[2], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2be6: mov.w 0x8c0a2c46,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a2be8: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2bea: mov.w 0x8c0a2c48,r2
    regs->r[2] = (uint32_t)(220);
    // 0x8c0a2bec: mov.l @(r0,r2),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2bee: and #12,r0
    regs->r[0] &= 12u;
    // 0x8c0a2bf0: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2bf2: shll2 r0
    regs->r[0] <<= 2;
    // 0x8c0a2bf4: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2bf6: add #102,r3
    regs->r[3] += (uint32_t)(102);
    // 0x8c0a2bf8: mov.b r0,@r3
    memory->write(memory->context, 0x8c0a2bf8u, regs->r[3], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2bfa: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2bfc: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2bfe: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a2c00: add r1,r0
    regs->r[0] += regs->r[1];
    // 0x8c0a2c02: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a2c04: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a2c06: mov r15,r3
    regs->r[3] = regs->r[15];
    // 0x8c0a2c08: add #101,r3
    regs->r[3] += (uint32_t)(101);
    // 0x8c0a2c0a: mov.b r0,@r3
    memory->write(memory->context, 0x8c0a2c0au, regs->r[3], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2c0c: mov.b @(5,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1] + 5u, 8u))));
    // 0x8c0a2c0e: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2c10: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2c12: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2c14: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c0a2c16: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c0a2c18: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a2c1a: bt 0x8c0a2c28
    regs->cycles += 37;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2c28; }
L_8c0a2c1c:
    // block 0x8c0a2c1c fp mode pr=? sz=?
    // 0x8c0a2c1c: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a2c1e: bt 0x8c0a2c36
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2c36; }
L_8c0a2c20:
    // block 0x8c0a2c20 fp mode pr=? sz=?
    // 0x8c0a2c20: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a2c22: bt 0x8c0a2c54
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2c54; }
L_8c0a2c24:
    // block 0x8c0a2c24 fp mode pr=? sz=?
    // 0x8c0a2c24: bra 0x8c0a2c62
    regs->cycles += 2;
    {
        // 0x8c0a2c26: nop (delay slot)
        /* nop */
        goto L_8c0a2c62;
    }
L_8c0a2c28:
    // block 0x8c0a2c28 fp mode pr=? sz=?
    // 0x8c0a2c28: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c2a: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c2c: add #3,r2
    regs->r[2] += (uint32_t)(3);
    // 0x8c0a2c2e: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c30: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2c30u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2c32: bra 0x8c0a2c70
    regs->cycles += 7;
    {
        // 0x8c0a2c34: nop (delay slot)
        /* nop */
        goto L_8c0a2c70;
    }
L_8c0a2c36:
    // block 0x8c0a2c36 fp mode pr=? sz=?
    // 0x8c0a2c36: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c38: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c3a: add #3,r1
    regs->r[1] += (uint32_t)(3);
    // 0x8c0a2c3c: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c3e: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2c3eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2c40: bra 0x8c0a2c70
    regs->cycles += 7;
    {
        // 0x8c0a2c42: nop (delay slot)
        /* nop */
        goto L_8c0a2c70;
    }
L_8c0a2c54:
    // block 0x8c0a2c54 fp mode pr=? sz=?
    // 0x8c0a2c54: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c56: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c58: add #3,r2
    regs->r[2] += (uint32_t)(3);
    // 0x8c0a2c5a: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c5c: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2c5cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2c5e: bra 0x8c0a2c70
    regs->cycles += 7;
    {
        // 0x8c0a2c60: nop (delay slot)
        /* nop */
        goto L_8c0a2c70;
    }
L_8c0a2c62:
    // block 0x8c0a2c62 fp mode pr=? sz=?
    // 0x8c0a2c62: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c64: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c66: add #3,r1
    regs->r[1] += (uint32_t)(3);
    // 0x8c0a2c68: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c6a: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2c6au, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2c6c: bra 0x8c0a2c70
    regs->cycles += 7;
    {
        // 0x8c0a2c6e: nop (delay slot)
        /* nop */
        goto L_8c0a2c70;
    }
L_8c0a2c70:
    // block 0x8c0a2c70 fp mode pr=? sz=?
    // 0x8c0a2c70: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2c72: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c74: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2c76: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a2c78: bt 0x8c0a2cb2
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2cb2; }
L_8c0a2c7a:
    // block 0x8c0a2c7a fp mode pr=? sz=?
    // 0x8c0a2c7a: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2c7c: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c7e: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a2c80: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c82: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c84: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2c86: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2c88: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c8a: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2c8c: sub r1,r3
    regs->r[3] -= regs->r[1];
    // 0x8c0a2c8e: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a2c90: bf 0x8c0a2ca0
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2ca0; }
L_8c0a2c92:
    // block 0x8c0a2c92 fp mode pr=? sz=?
    // 0x8c0a2c92: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2c94: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c96: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2c98: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2c9a: sub r3,r2
    regs->r[2] -= regs->r[3];
    // 0x8c0a2c9c: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2c9e: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2c9eu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    regs->cycles += 7;
L_8c0a2ca0:
    // block 0x8c0a2ca0 fp mode pr=? sz=?
    // 0x8c0a2ca0: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2ca2: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2ca4: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2ca6: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2ca8: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a2caa: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2cac: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2cacu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2cae: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2cb0: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2cb0u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 9;
L_8c0a2cb2:
    // block 0x8c0a2cb2 fp mode pr=? sz=?
    // 0x8c0a2cb2: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2cb4: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2cb6: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a2cb8: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a2cba: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2cbc: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2cbe: add #1,r5
    regs->r[5] += (uint32_t)(1);
    // 0x8c0a2cc0: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2cc2: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2cc4: mov.l 0x8c0a2cfc,r2
    regs->r[2] = 0x8c0a0576u;
    // 0x8c0a2cc6: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2ccau;
        // 0x8c0a2cc8: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2cc6u; calls->invoke(calls->context, 0x8c0a0576u, fpu);
    }
L_8c0a2cca:;
    // 0x8c0a2cca: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2ccc: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2cce: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2cceu, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2cd0: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2cd2: mov.w 0x8c0a2cf8,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a2cd4: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c0a2cd6: bt 0x8c0a2d3c
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2d3c; }
L_8c0a2cd8:
    // block 0x8c0a2cd8 fp mode pr=? sz=?
    // 0x8c0a2cd8: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2cda: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2cdc: add #2,r1
    regs->r[1] += (uint32_t)(2);
    // 0x8c0a2cde: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2ce0: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2ce0u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2ce2: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2ce4: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c0a2ce6: cmp/gt r3,r1
    regs->t = (int32_t)(regs->r[1]) > (int32_t)(regs->r[3]);
    // 0x8c0a2ce8: bf 0x8c0a2d00
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2d00; }
L_8c0a2cea:
    // block 0x8c0a2cea fp mode pr=? sz=?
    // 0x8c0a2cea: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2cec: mov.w 0x8c0a2cfa,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2cee: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2cf0: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2cf2: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2cf4: rts
    regs->cycles += 7;
    {
        // 0x8c0a2cf6: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2d00:
    // block 0x8c0a2d00 fp mode pr=? sz=?
    // 0x8c0a2d00: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a2d02: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a2d04: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2d04u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2d06: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a2d08: mov.w @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a2d0a: mov.l r5,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2d0au, regs->r[15], regs->r[5], 32u);
    // 0x8c0a2d0c: mov #121,r0
    regs->r[0] = (uint32_t)(121);
    // 0x8c0a2d0e: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2d10: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a2d12: mov.l 0x8c0a2db0,r3
    regs->r[3] = 0x8c0bcb90u;
    // 0x8c0a2d14: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2d18u;
        // 0x8c0a2d16: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2d14u; calls->invoke(calls->context, 0x8c0bcb90u, fpu);
    }
L_8c0a2d18:;
    // 0x8c0a2d18: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0a2d1a: mov.l @r15+,r5
    regs->r[5] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2d1c: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2d1e: mov.b @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2d20: mov.l 0x8c0a2db4,r3
    regs->r[3] = 0x8c09f0acu;
    // 0x8c0a2d22: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a2d26u;
        // 0x8c0a2d24: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2d22u; calls->invoke(calls->context, 0x8c09f0acu, fpu);
    }
L_8c0a2d26:;
    // 0x8c0a2d26: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a2d28: bf 0x8c0a2d38
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2d38; }
L_8c0a2d2a:
    // block 0x8c0a2d2a fp mode pr=? sz=?
    // 0x8c0a2d2a: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2d2c: mov.w 0x8c0a2dae,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2d2e: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2d30: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2d32: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2d34: rts
    regs->cycles += 7;
    {
        // 0x8c0a2d36: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2d38:
    // block 0x8c0a2d38 fp mode pr=? sz=?
    // 0x8c0a2d38: bra 0x8c0a2d4a
    regs->cycles += 2;
    {
        // 0x8c0a2d3a: nop (delay slot)
        /* nop */
        goto L_8c0a2d4a;
    }
L_8c0a2d3c:
    // block 0x8c0a2d3c fp mode pr=? sz=?
    // 0x8c0a2d3c: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2d3e: mov.w 0x8c0a2dae,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2d40: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2d42: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2d44: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2d46: rts
    regs->cycles += 7;
    {
        // 0x8c0a2d48: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2d4a:
    // block 0x8c0a2d4a fp mode pr=? sz=?
    // 0x8c0a2d4a: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a2d4c: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a2d4e:
    // block 0x8c0a2d4e fp mode pr=? sz=?
    // 0x8c0a2d4e: mov #8,r1
    regs->r[1] = (uint32_t)(8);
    // 0x8c0a2d50: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2d52: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2d52u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2d54: mov #8,r2
    regs->r[2] = (uint32_t)(8);
    // 0x8c0a2d56: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2d58: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2d58u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2d5a: mov #5,r0
    regs->r[0] = (uint32_t)(5);
    // 0x8c0a2d5c: add r3,r0
    regs->r[0] += regs->r[3];
    // 0x8c0a2d5e: mov.b @r0,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[0], 8u))));
    // 0x8c0a2d60: and #31,r0
    regs->r[0] &= 31u;
    // 0x8c0a2d62: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2d64: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2d66: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2d66u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2d68: mov.b @(5,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 5u, 8u))));
    // 0x8c0a2d6a: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2d6c: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2d6e: shlr2 r0
    regs->r[0] >>= 2;
    // 0x8c0a2d70: shlr r0
    regs->t = regs->r[0] & 1u; regs->r[0] >>= 1;
    // 0x8c0a2d72: and #7,r0
    regs->r[0] &= 7u;
    // 0x8c0a2d74: cmp/eq #0,r0
    regs->t = regs->r[0] == (uint32_t)(0);
    // 0x8c0a2d76: bt 0x8c0a2d84
    regs->cycles += 21;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2d84; }
L_8c0a2d78:
    // block 0x8c0a2d78 fp mode pr=? sz=?
    // 0x8c0a2d78: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a2d7a: bt 0x8c0a2d92
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2d92; }
L_8c0a2d7c:
    // block 0x8c0a2d7c fp mode pr=? sz=?
    // 0x8c0a2d7c: cmp/eq #2,r0
    regs->t = regs->r[0] == (uint32_t)(2);
    // 0x8c0a2d7e: bt 0x8c0a2da0
    regs->cycles += 2;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2da0; }
L_8c0a2d80:
    // block 0x8c0a2d80 fp mode pr=? sz=?
    // 0x8c0a2d80: bra 0x8c0a2db8
    regs->cycles += 2;
    {
        // 0x8c0a2d82: nop (delay slot)
        /* nop */
        goto L_8c0a2db8;
    }
L_8c0a2d84:
    // block 0x8c0a2d84 fp mode pr=? sz=?
    // 0x8c0a2d84: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2d86: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2d88: add #5,r1
    regs->r[1] += (uint32_t)(5);
    // 0x8c0a2d8a: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2d8c: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2d8cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2d8e: bra 0x8c0a2dc6
    regs->cycles += 7;
    {
        // 0x8c0a2d90: nop (delay slot)
        /* nop */
        goto L_8c0a2dc6;
    }
L_8c0a2d92:
    // block 0x8c0a2d92 fp mode pr=? sz=?
    // 0x8c0a2d92: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2d94: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2d96: add #5,r2
    regs->r[2] += (uint32_t)(5);
    // 0x8c0a2d98: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2d9a: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2d9au, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2d9c: bra 0x8c0a2dc6
    regs->cycles += 7;
    {
        // 0x8c0a2d9e: nop (delay slot)
        /* nop */
        goto L_8c0a2dc6;
    }
L_8c0a2da0:
    // block 0x8c0a2da0 fp mode pr=? sz=?
    // 0x8c0a2da0: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2da2: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2da4: add #5,r2
    regs->r[2] += (uint32_t)(5);
    // 0x8c0a2da6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2da8: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2da8u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2daa: bra 0x8c0a2dc6
    regs->cycles += 7;
    {
        // 0x8c0a2dac: nop (delay slot)
        /* nop */
        goto L_8c0a2dc6;
    }
L_8c0a2db8:
    // block 0x8c0a2db8 fp mode pr=? sz=?
    // 0x8c0a2db8: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2dba: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dbc: add #5,r2
    regs->r[2] += (uint32_t)(5);
    // 0x8c0a2dbe: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2dc0: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2dc0u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a2dc2: bra 0x8c0a2dc6
    regs->cycles += 7;
    {
        // 0x8c0a2dc4: nop (delay slot)
        /* nop */
        goto L_8c0a2dc6;
    }
L_8c0a2dc6:
    // block 0x8c0a2dc6 fp mode pr=? sz=?
    // 0x8c0a2dc6: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2dc8: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dca: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2dcc: cmp/eq #31,r0
    regs->t = regs->r[0] == (uint32_t)(31);
    // 0x8c0a2dce: bt 0x8c0a2e08
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2e08; }
L_8c0a2dd0:
    // block 0x8c0a2dd0 fp mode pr=? sz=?
    // 0x8c0a2dd0: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2dd2: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dd4: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a2dd6: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2dd8: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dda: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2ddc: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2dde: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2de0: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2de2: sub r1,r3
    regs->r[3] -= regs->r[1];
    // 0x8c0a2de4: cmp/gt r3,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[3]);
    // 0x8c0a2de6: bf 0x8c0a2df6
    regs->cycles += 12;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2df6; }
L_8c0a2de8:
    // block 0x8c0a2de8 fp mode pr=? sz=?
    // 0x8c0a2de8: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2dea: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dec: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2dee: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2df0: sub r3,r2
    regs->r[2] -= regs->r[3];
    // 0x8c0a2df2: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2df4: mov.b r2,@(r0,r15)
    memory->write(memory->context, 0x8c0a2df4u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    regs->cycles += 7;
L_8c0a2df6:
    // block 0x8c0a2df6 fp mode pr=? sz=?
    // 0x8c0a2df6: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2df8: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dfa: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2dfc: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2dfe: add r3,r1
    regs->r[1] += regs->r[3];
    // 0x8c0a2e00: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2e02: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2e02u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2e04: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2e06: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2e06u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    regs->cycles += 9;
L_8c0a2e08:
    // block 0x8c0a2e08 fp mode pr=? sz=?
    // 0x8c0a2e08: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2e0a: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2e0c: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a2e0e: mov r0,r6
    regs->r[6] = regs->r[0];
    // 0x8c0a2e10: mov #102,r0
    regs->r[0] = (uint32_t)(102);
    // 0x8c0a2e12: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2e14: add #1,r5
    regs->r[5] += (uint32_t)(1);
    // 0x8c0a2e16: mov #103,r0
    regs->r[0] = (uint32_t)(103);
    // 0x8c0a2e18: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2e1a: mov.l 0x8c0a2e54,r2
    regs->r[2] = 0x8c0a0576u;
    // 0x8c0a2e1c: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2e20u;
        // 0x8c0a2e1e: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2e1cu; calls->invoke(calls->context, 0x8c0a0576u, fpu);
    }
L_8c0a2e20:;
    // 0x8c0a2e20: mov r15,r1
    regs->r[1] = regs->r[15];
    // 0x8c0a2e22: add #101,r1
    regs->r[1] += (uint32_t)(101);
    // 0x8c0a2e24: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a2e24u, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a2e26: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2e28: mov.w 0x8c0a2e4e,r3
    regs->r[3] = (uint32_t)(255);
    // 0x8c0a2e2a: cmp/eq r3,r0
    regs->t = regs->r[0] == regs->r[3];
    // 0x8c0a2e2c: bt 0x8c0a2e8e
    regs->cycles += 7;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2e8e; }
L_8c0a2e2e:
    // block 0x8c0a2e2e fp mode pr=? sz=?
    // 0x8c0a2e2e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2e30: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2e32: add #2,r1
    regs->r[1] += (uint32_t)(2);
    // 0x8c0a2e34: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2e36: mov.b r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a2e36u, regs->r[15] + regs->r[0], (uint8_t)(regs->r[1]), 8u);
    // 0x8c0a2e38: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a2e3a: mov #16,r3
    regs->r[3] = (uint32_t)(16);
    // 0x8c0a2e3c: cmp/gt r3,r1
    regs->t = (int32_t)(regs->r[1]) > (int32_t)(regs->r[3]);
    // 0x8c0a2e3e: bf 0x8c0a2e58
    regs->cycles += 9;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2e58; }
L_8c0a2e40:
    // block 0x8c0a2e40 fp mode pr=? sz=?
    // 0x8c0a2e40: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2e42: mov.w 0x8c0a2e50,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2e44: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2e46: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e48: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e4a: rts
    regs->cycles += 7;
    {
        // 0x8c0a2e4c: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2e58:
    // block 0x8c0a2e58 fp mode pr=? sz=?
    // 0x8c0a2e58: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a2e5a: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a2e5c: mov.b r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a2e5cu, regs->r[15] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a2e5e: mov #110,r0
    regs->r[0] = (uint32_t)(110);
    // 0x8c0a2e60: mov.w @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 16u))));
    // 0x8c0a2e62: mov.l r5,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a2e62u, regs->r[15], regs->r[5], 32u);
    // 0x8c0a2e64: mov.l 0x8c0a2eb0,r3
    regs->r[3] = 0x8c0bc734u;
    // 0x8c0a2e66: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a2e6au;
        // 0x8c0a2e68: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2e66u; calls->invoke(calls->context, 0x8c0bc734u, fpu);
    }
L_8c0a2e6a:;
    // 0x8c0a2e6a: mov r0,r4
    regs->r[4] = regs->r[0];
    // 0x8c0a2e6c: mov.l @r15+,r5
    regs->r[5] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e6e: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a2e70: mov.b @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2e72: mov.l 0x8c0a2eb4,r3
    regs->r[3] = 0x8c09f0acu;
    // 0x8c0a2e74: jsr @r3
    regs->cycles += 7;
    {
        regs->pr = 0x8c0a2e78u;
        // 0x8c0a2e76: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2e74u; calls->invoke(calls->context, 0x8c09f0acu, fpu);
    }
L_8c0a2e78:;
    // 0x8c0a2e78: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a2e7a: bf 0x8c0a2e8a
    regs->cycles += 2;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2e8a; }
L_8c0a2e7c:
    // block 0x8c0a2e7c fp mode pr=? sz=?
    // 0x8c0a2e7c: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2e7e: mov.w 0x8c0a2eae,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2e80: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2e82: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e84: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e86: rts
    regs->cycles += 7;
    {
        // 0x8c0a2e88: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2e8a:
    // block 0x8c0a2e8a fp mode pr=? sz=?
    // 0x8c0a2e8a: bra 0x8c0a2e9c
    regs->cycles += 2;
    {
        // 0x8c0a2e8c: nop (delay slot)
        /* nop */
        goto L_8c0a2e9c;
    }
L_8c0a2e8e:
    // block 0x8c0a2e8e fp mode pr=? sz=?
    // 0x8c0a2e8e: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2e90: mov.w 0x8c0a2eae,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2e92: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2e94: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e96: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2e98: rts
    regs->cycles += 7;
    {
        // 0x8c0a2e9a: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2e9c:
    // block 0x8c0a2e9c fp mode pr=? sz=?
    // 0x8c0a2e9c: bra 0x8c0a2eb8
    regs->cycles += 2;
    {
        // 0x8c0a2e9e: nop (delay slot)
        /* nop */
        goto L_8c0a2eb8;
    }
L_8c0a2ea0:
    // block 0x8c0a2ea0 fp mode pr=? sz=?
    // 0x8c0a2ea0: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2ea2: mov.w 0x8c0a2eae,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2ea4: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2ea6: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2ea8: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2eaa: rts
    regs->cycles += 7;
    {
        // 0x8c0a2eac: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2eb8:
    // block 0x8c0a2eb8 fp mode pr=? sz=?
    // 0x8c0a2eb8: mov #31,r0
    regs->r[0] = (uint32_t)(31);
    // 0x8c0a2eba: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2ebc: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a2ebe: bf 0x8c0a2ec4
    regs->cycles += 4;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2ec4; }
L_8c0a2ec0:
    // block 0x8c0a2ec0 fp mode pr=? sz=?
    // 0x8c0a2ec0: bra 0x8c0a3198
    regs->cycles += 2;
    {
        // 0x8c0a2ec2: nop (delay slot)
        /* nop */
        goto L_8c0a3198;
    }
L_8c0a2ec4:
    // block 0x8c0a2ec4 fp mode pr=? sz=?
    // 0x8c0a2ec4: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2ec6: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2ec8: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2eca: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a2ecc: mov.l 0x8c0a2f40,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a2ece: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a2ed0: mov.l @r2,r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[2], 32u);
    // 0x8c0a2ed2: tst r1,r1
    regs->t = (regs->r[1] & regs->r[1]) == 0;
    // 0x8c0a2ed4: bt 0x8c0a2f1e
    regs->cycles += 9;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2f1e; }
L_8c0a2ed6:
    // block 0x8c0a2ed6 fp mode pr=? sz=?
    // 0x8c0a2ed6: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2ed8: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2eda: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a2edc: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a2ede: mov.l 0x8c0a2f44,r0
    regs->r[0] = 0x8c27d580u;
    // 0x8c0a2ee0: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2ee2: mov.l @r4,r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4], 32u);
    // 0x8c0a2ee4: mov.l 0x8c0a2f48,r3
    regs->r[3] = 0x8c0a0648u;
    // 0x8c0a2ee6: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c0a2eeau;
        // 0x8c0a2ee8: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2ee6u; calls->invoke(calls->context, 0x8c0a0648u, fpu);
    }
L_8c0a2eea:;
    // 0x8c0a2eea: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2eec: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2eee: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a2ef0: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a2ef2: mov.l 0x8c0a2f40,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a2ef4: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2ef6: mov.l @r4,r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4], 32u);
    // 0x8c0a2ef8: mov.l 0x8c0a2f4c,r3
    regs->r[3] = 0x8c079a54u;
    // 0x8c0a2efa: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c0a2efeu;
        // 0x8c0a2efc: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2efau; calls->invoke(calls->context, 0x8c079a54u, fpu);
    }
L_8c0a2efe:;
    // 0x8c0a2efe: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2f00: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2f02: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a2f04: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a2f06: mov.l 0x8c0a2f40,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a2f08: mov.l @(r0,r2),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a2f0a: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a2f0c: mov.l r1,@r3
    memory->write(memory->context, 0x8c0a2f0cu, regs->r[3], regs->r[1], 32u);
    // 0x8c0a2f0e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2f10: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2f12: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a2f14: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a2f16: mov.l 0x8c0a2f40,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a2f18: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a2f1a: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a2f1c: mov.b r0,@(4,r2)
    memory->write(memory->context, 0x8c0a2f1cu, regs->r[2] + 4u, (uint8_t)(regs->r[0]), 8u);
    regs->cycles += 16;
L_8c0a2f1e:
    // block 0x8c0a2f1e fp mode pr=? sz=?
    // 0x8c0a2f1e: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c0a2f20: mov r15,r4
    regs->r[4] = regs->r[15];
    // 0x8c0a2f22: add #32,r4
    regs->r[4] += (uint32_t)(32);
    // 0x8c0a2f24: mov.l 0x8c0a2f50,r3
    regs->r[3] = 0x8c020168u;
    // 0x8c0a2f26: jsr @r3
    regs->cycles += 6;
    {
        regs->pr = 0x8c0a2f2au;
        // 0x8c0a2f28: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2f26u; calls->invoke(calls->context, 0x8c020168u, fpu);
    }
L_8c0a2f2a:;
    // 0x8c0a2f2a: mov.l r0,@(4,r15)
    memory->write(memory->context, 0x8c0a2f2au, regs->r[15] + 4u, regs->r[0], 32u);
    // 0x8c0a2f2c: tst r0,r0
    regs->t = (regs->r[0] & regs->r[0]) == 0;
    // 0x8c0a2f2e: bf 0x8c0a2f54
    regs->cycles += 3;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a2f54; }
L_8c0a2f30:
    // block 0x8c0a2f30 fp mode pr=? sz=?
    // 0x8c0a2f30: mov #-1,r0
    regs->r[0] = (uint32_t)((-1));
    // 0x8c0a2f32: mov.w 0x8c0a2f3e,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a2f34: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a2f36: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2f38: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a2f3a: rts
    regs->cycles += 7;
    {
        // 0x8c0a2f3c: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
L_8c0a2f54:
    // block 0x8c0a2f54 fp mode pr=? sz=?
    // 0x8c0a2f54: mov.l @(4,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + 4u, 32u);
    // 0x8c0a2f56: mov.l 0x8c0a2fb4,r3
    regs->r[3] = 0x8c020450u;
    // 0x8c0a2f58: jsr @r3
    regs->cycles += 4;
    {
        regs->pr = 0x8c0a2f5cu;
        // 0x8c0a2f5a: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2f58u; calls->invoke(calls->context, 0x8c020450u, fpu);
    }
L_8c0a2f5c:;
    // 0x8c0a2f5c: mov r15,r5
    regs->r[5] = regs->r[15];
    // 0x8c0a2f5e: add #32,r5
    regs->r[5] += (uint32_t)(32);
    // 0x8c0a2f60: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2f62: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2f64: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a2f66: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a2f68: mov.l 0x8c0a2fb8,r0
    regs->r[0] = 0x8c27d580u;
    // 0x8c0a2f6a: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a2f6c: mov.l @r4,r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4], 32u);
    // 0x8c0a2f6e: mov.l 0x8c0a2fbc,r3
    regs->r[3] = 0x8c01e8fcu;
    // 0x8c0a2f70: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a2f74u;
        // 0x8c0a2f72: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2f70u; calls->invoke(calls->context, 0x8c01e8fcu, fpu);
    }
L_8c0a2f74:;
    // 0x8c0a2f74: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a2f76: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a2f78: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a2f7a: bt 0x8c0a2fd0
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a2fd0; }
L_8c0a2f7c:
    // block 0x8c0a2f7c fp mode pr=? sz=?
    // 0x8c0a2f7c: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2f7e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2f80: mov.b @(4,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 4u, 8u))));
    // 0x8c0a2f82: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2f84: mov.l 0x8c0a2fc0,r1
    regs->r[1] = 0x8c3599aau;
    // 0x8c0a2f86: mov.b @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a2f88: mov.w 0x8c0a2fb2,r3
    regs->r[3] = (uint32_t)(144);
    // 0x8c0a2f8a: add r3,r2
    regs->r[2] += regs->r[3];
    // 0x8c0a2f8c: mul.l r2,r0
    regs->macl = regs->r[0] * regs->r[2];
    // 0x8c0a2f8e: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a2f90: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a2f92: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a2f94: mova 0x8c0a2fc4,r0
    regs->r[0] = 0x8c0a2fc4u;
    // 0x8c0a2f96: fmov @r0,fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a2f98: fmov fr3,fr4
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 4, event_pair_store(fpu, 3)); } else { event_set_fr(fpu, 4, event_fr(fpu, 3)); }
    // 0x8c0a2f9a: fdiv fr2,fr4
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 4, event_get_dr(fpu, 4) / event_get_dr(fpu, 2)); } else { event_set_fr(fpu, 4, event_fr(fpu, 4) / (event_fr(fpu, 2))); }
    // 0x8c0a2f9c: mov.l 0x8c0a2fc8,r2
    regs->r[2] = 0x8c0fc790u;
    // 0x8c0a2f9e: jsr @r2
    regs->cycles += 19;
    {
        regs->pr = 0x8c0a2fa2u;
        // 0x8c0a2fa0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2f9eu; calls->invoke(calls->context, 0x8c0fc790u, fpu);
    }
L_8c0a2fa2:;
    // 0x8c0a2fa2: mova 0x8c0a2fcc,r0
    regs->r[0] = 0x8c0a2fccu;
    // 0x8c0a2fa4: fmov @r0,fr3
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 3, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 3, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a2fa6: fmul fr3,fr0
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 0, event_get_dr(fpu, 0) * event_get_dr(fpu, 2)); } else { event_set_fr(fpu, 0, event_fr(fpu, 0) * (event_fr(fpu, 3))); }
    // 0x8c0a2fa8: ftrc fr0,fpul
    if (fpu->fpscr & FPSCR_PR) { fpu->fpul = event_ftrc(event_get_dr(fpu, 0)); } else { fpu->fpul = event_ftrc(event_fr(fpu, 0)); }
    // 0x8c0a2faa: sts fpul,r3
    regs->r[3] = fpu->fpul;
    // 0x8c0a2fac: mov.l r3,@(8,r15)
    memory->write(memory->context, 0x8c0a2facu, regs->r[15] + 8u, regs->r[3], 32u);
    // 0x8c0a2fae: bra 0x8c0a3002
    regs->cycles += 8;
    {
        // 0x8c0a2fb0: nop (delay slot)
        /* nop */
        goto L_8c0a3002;
    }
L_8c0a2fd0:
    // block 0x8c0a2fd0 fp mode pr=? sz=?
    // 0x8c0a2fd0: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a2fd2: mov.l @(r0,r15),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a2fd4: mov.b @(4,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1] + 4u, 8u))));
    // 0x8c0a2fd6: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a2fd8: mov.l 0x8c0a30b4,r2
    regs->r[2] = 0x8c3599a9u;
    // 0x8c0a2fda: mov.b @r2,r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a2fdc: mov.w 0x8c0a30b0,r1
    regs->r[1] = (uint32_t)(144);
    // 0x8c0a2fde: add r1,r3
    regs->r[3] += regs->r[1];
    // 0x8c0a2fe0: mul.l r3,r0
    regs->macl = regs->r[0] * regs->r[3];
    // 0x8c0a2fe2: sts macl,r0
    regs->r[0] = regs->macl;
    // 0x8c0a2fe4: lds r0,fpul
    fpu->fpul = regs->r[0];
    // 0x8c0a2fe6: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a2fe8: mova 0x8c0a30b8,r0
    regs->r[0] = 0x8c0a30b8u;
    // 0x8c0a2fea: fmov @r0,fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 2, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a2fec: fmov fr3,fr4
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 4, event_pair_store(fpu, 3)); } else { event_set_fr(fpu, 4, event_fr(fpu, 3)); }
    // 0x8c0a2fee: fdiv fr2,fr4
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 4, event_get_dr(fpu, 4) / event_get_dr(fpu, 2)); } else { event_set_fr(fpu, 4, event_fr(fpu, 4) / (event_fr(fpu, 2))); }
    // 0x8c0a2ff0: mov.l 0x8c0a30bc,r3
    regs->r[3] = 0x8c0fc790u;
    // 0x8c0a2ff2: jsr @r3
    regs->cycles += 19;
    {
        regs->pr = 0x8c0a2ff6u;
        // 0x8c0a2ff4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a2ff2u; calls->invoke(calls->context, 0x8c0fc790u, fpu);
    }
L_8c0a2ff6:;
    // 0x8c0a2ff6: mova 0x8c0a30c0,r0
    regs->r[0] = 0x8c0a30c0u;
    // 0x8c0a2ff8: fmov @r0,fr3
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 3, event_read_pair(memory, regs->r[0])); } else { event_set_fr(fpu, 3, event_u2f(memory->read_fast(memory->context, regs->r[0], 32u))); }
    // 0x8c0a2ffa: fmul fr3,fr0
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 0, event_get_dr(fpu, 0) * event_get_dr(fpu, 2)); } else { event_set_fr(fpu, 0, event_fr(fpu, 0) * (event_fr(fpu, 3))); }
    // 0x8c0a2ffc: ftrc fr0,fpul
    if (fpu->fpscr & FPSCR_PR) { fpu->fpul = event_ftrc(event_get_dr(fpu, 0)); } else { fpu->fpul = event_ftrc(event_fr(fpu, 0)); }
    // 0x8c0a2ffe: sts fpul,r3
    regs->r[3] = fpu->fpul;
    // 0x8c0a3000: mov.l r3,@(8,r15)
    memory->write(memory->context, 0x8c0a3000u, regs->r[15] + 8u, regs->r[3], 32u);
    regs->cycles += 6;
L_8c0a3002:
    // block 0x8c0a3002 fp mode pr=? sz=?
    // 0x8c0a3002: mov.l @(8,r15),r5
    regs->r[5] = memory->read_fast(memory->context, regs->r[15] + 8u, 32u);
    // 0x8c0a3004: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3006: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3008: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a300a: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a300c: mov.l 0x8c0a30c4,r0
    regs->r[0] = 0x8c27d580u;
    // 0x8c0a300e: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a3010: mov.l @r4,r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4], 32u);
    // 0x8c0a3012: mov.l 0x8c0a30c8,r3
    regs->r[3] = 0x8c01e202u;
    // 0x8c0a3014: jsr @r3
    regs->cycles += 11;
    {
        regs->pr = 0x8c0a3018u;
        // 0x8c0a3016: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3014u; calls->invoke(calls->context, 0x8c01e202u, fpu);
    }
L_8c0a3018:;
    // 0x8c0a3018: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a301a: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a301c: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a301e: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a3020: mov.l 0x8c0a30cc,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a3022: mov.l @(r0,r2),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[2] + regs->r[0], 32u);
    // 0x8c0a3024: mov r3,r8
    regs->r[8] = regs->r[3];
    // 0x8c0a3026: mov #0,r1
    regs->r[1] = (uint32_t)(0);
    // 0x8c0a3028: mov.l r1,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a3028u, regs->r[15], regs->r[1], 32u);
    // 0x8c0a302a: mov #36,r7
    regs->r[7] = (uint32_t)(36);
    // 0x8c0a302c: mov #57,r6
    regs->r[6] = (uint32_t)(57);
    // 0x8c0a302e: mov.l 0x8c0a30d0,r5
    regs->r[5] = 0x8c11148cu;
    // 0x8c0a3030: mov.l 0x8c0a30d4,r4
    regs->r[4] = 0x8c0a0ed4u;
    // 0x8c0a3032: mov.l 0x8c0a30d8,r3
    regs->r[3] = 0x8c079918u;
    // 0x8c0a3034: jsr @r3
    regs->cycles += 16;
    {
        regs->pr = 0x8c0a3038u;
        // 0x8c0a3036: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3034u; calls->invoke(calls->context, 0x8c079918u, fpu);
    }
L_8c0a3038:;
    // 0x8c0a3038: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0a303a: mov.l r0,@r8
    memory->write(memory->context, 0x8c0a303au, regs->r[8], regs->r[0], 32u);
    // 0x8c0a303c: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a303e: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3040: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a3042: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a3044: mov.l 0x8c0a30cc,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a3046: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a3048: mov.l @r2,r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[2], 32u);
    // 0x8c0a304a: tst r1,r1
    regs->t = (regs->r[1] & regs->r[1]) == 0;
    // 0x8c0a304c: bf 0x8c0a3052
    regs->cycles += 11;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a3052; }
L_8c0a304e:
    // block 0x8c0a304e fp mode pr=? sz=?
    // 0x8c0a304e: bra 0x8c0a3164
    regs->cycles += 2;
    {
        // 0x8c0a3050: nop (delay slot)
        /* nop */
        goto L_8c0a3164;
    }
L_8c0a3052:
    // block 0x8c0a3052 fp mode pr=? sz=?
    // 0x8c0a3052: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3054: mov.b @(r0,r15),r1
    regs->r[1] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3056: extu.b r1,r1
    regs->r[1] = regs->r[1] & 0xffu;
    // 0x8c0a3058: shll2 r1
    regs->r[1] <<= 2;
    // 0x8c0a305a: mov.l 0x8c0a30cc,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a305c: mov.l @(r0,r1),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[1] + regs->r[0], 32u);
    // 0x8c0a305e: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a3060: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3062: mov.b @(3,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + 3u, 8u))));
    // 0x8c0a3064: mov.b r0,@(4,r3)
    memory->write(memory->context, 0x8c0a3064u, regs->r[3] + 4u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a3066: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3068: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a306a: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a306c: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a306e: mov.l 0x8c0a30cc,r0
    regs->r[0] = 0x8c27d598u;
    // 0x8c0a3070: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a3072: mov.l @r2,r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[2], 32u);
    // 0x8c0a3074: mov.l @(16,r1),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[1] + 16u, 32u);
    // 0x8c0a3076: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3078: mov.l r3,@(r0,r15)
    memory->write(memory->context, 0x8c0a3078u, regs->r[15] + regs->r[0], regs->r[3], 32u);
    // 0x8c0a307a: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a307c: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a307e: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a3080: bt 0x8c0a3160
    regs->cycles += 24;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3160; }
L_8c0a3082:
    // block 0x8c0a3082 fp mode pr=? sz=?
    // 0x8c0a3082: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3084: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3086: mov.w 0x8c0a30b2,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3088: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a308a: mov.l r3,@(12,r2)
    memory->write(memory->context, 0x8c0a308au, regs->r[2] + 12u, regs->r[3], 32u);
    // 0x8c0a308c: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a308e: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3090: mov #31,r0
    regs->r[0] = (uint32_t)(31);
    // 0x8c0a3092: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3094: mov.b r3,@r2
    memory->write(memory->context, 0x8c0a3094u, regs->r[2], (uint8_t)(regs->r[3]), 8u);
    // 0x8c0a3096: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3098: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a309a: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a309c: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a309e: mov.b r0,@(8,r2)
    memory->write(memory->context, 0x8c0a309eu, regs->r[2] + 8u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a30a0: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a30a2: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a30a4: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c0a30a6: mov.b r0,@(1,r3)
    memory->write(memory->context, 0x8c0a30a6u, regs->r[3] + 1u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a30a8: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a30aa: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a30ac: bra 0x8c0a30dc
    regs->cycles += 23;
    {
        // 0x8c0a30ae: nop (delay slot)
        /* nop */
        goto L_8c0a30dc;
    }
L_8c0a30dc:
    // block 0x8c0a30dc fp mode pr=? sz=?
    // 0x8c0a30dc: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a30de: mov.l r2,@(4,r3)
    memory->write(memory->context, 0x8c0a30deu, regs->r[3] + 4u, regs->r[2], 32u);
    // 0x8c0a30e0: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a30e2: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a30e4: mov.l 0x8c0a3180,r1
    regs->r[1] = 0x8c12b327u;
    // 0x8c0a30e6: mov.b @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a30e8: mov #22,r0
    regs->r[0] = (uint32_t)(22);
    // 0x8c0a30ea: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a30eau, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a30ec: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a30ee: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a30f0: mov.b @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a30f2: mov #23,r0
    regs->r[0] = (uint32_t)(23);
    // 0x8c0a30f4: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a30f4u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a30f6: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a30f8: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a30fa: mov #30,r0
    regs->r[0] = (uint32_t)(30);
    // 0x8c0a30fc: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a30fe: mov #24,r0
    regs->r[0] = (uint32_t)(24);
    // 0x8c0a3100: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a3100u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a3102: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3104: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3106: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a3108: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a310a: mov.b @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + 4u, 8u))));
    // 0x8c0a310c: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a310e: mov.w r0,@(26,r3)
    memory->write(memory->context, 0x8c0a310eu, regs->r[3] + 26u, (uint16_t)(regs->r[0]), 16u);
    // 0x8c0a3110: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3112: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3114: mov.l 0x8c0a3184,r0
    regs->r[0] = 0x8c3599b8u;
    // 0x8c0a3116: mov.l @r0,r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[0], 32u);
    // 0x8c0a3118: mov.l r2,@(28,r3)
    memory->write(memory->context, 0x8c0a3118u, regs->r[3] + 28u, regs->r[2], 32u);
    // 0x8c0a311a: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a311c: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a311e: mov #10,r2
    regs->r[2] = (uint32_t)(10);
    // 0x8c0a3120: mov #32,r0
    regs->r[0] = (uint32_t)(32);
    // 0x8c0a3122: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a3122u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a3124: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3126: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3128: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a312a: mov.b r0,@(9,r3)
    memory->write(memory->context, 0x8c0a312au, regs->r[3] + 9u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a312c: mov.w 0x8c0a317c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a312e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3130: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a3132: bt 0x8c0a3160
    regs->cycles += 44;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3160; }
L_8c0a3134:
    // block 0x8c0a3134 fp mode pr=? sz=?
    // 0x8c0a3134: mov.l 0x8c0a3188,r3
    regs->r[3] = 0x20000000u;
    // 0x8c0a3136: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a3138: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a313a: bt 0x8c0a314a
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a314a; }
L_8c0a313c:
    // block 0x8c0a313c fp mode pr=? sz=?
    // 0x8c0a313c: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a313e: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3140: mov.w 0x8c0a317c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3142: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3144: mov.w 0x8c0a317e,r1
    regs->r[1] = (uint32_t)(236);
    // 0x8c0a3146: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a3148: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a3148u, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a314a:
    // block 0x8c0a314a fp mode pr=? sz=?
    // 0x8c0a314a: mov.l 0x8c0a318c,r3
    regs->r[3] = 0x40000000u;
    // 0x8c0a314c: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a314e: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a3150: bt 0x8c0a3160
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3160; }
L_8c0a3152:
    // block 0x8c0a3152 fp mode pr=? sz=?
    // 0x8c0a3152: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3154: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3156: mov.w 0x8c0a317c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3158: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a315a: mov.w 0x8c0a317e,r1
    regs->r[1] = (uint32_t)(236);
    // 0x8c0a315c: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a315e: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a315eu, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a3160:
    // block 0x8c0a3160 fp mode pr=? sz=?
    // 0x8c0a3160: bra 0x8c0a3178
    regs->cycles += 2;
    {
        // 0x8c0a3162: nop (delay slot)
        /* nop */
        goto L_8c0a3178;
    }
L_8c0a3164:
    // block 0x8c0a3164 fp mode pr=? sz=?
    // 0x8c0a3164: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3166: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3168: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a316a: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a316c: mov.l 0x8c0a3190,r0
    regs->r[0] = 0x8c27d580u;
    // 0x8c0a316e: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a3170: mov.l @r4,r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4], 32u);
    // 0x8c0a3172: mov.l 0x8c0a3194,r3
    regs->r[3] = 0x8c0a0648u;
    // 0x8c0a3174: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c0a3178u;
        // 0x8c0a3176: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3174u; calls->invoke(calls->context, 0x8c0a0648u, fpu);
    }
L_8c0a3178:
    // block 0x8c0a3178 fp mode pr=? sz=?
    // 0x8c0a3178: bra 0x8c0a35e2
    regs->cycles += 2;
    {
        // 0x8c0a317a: nop (delay slot)
        /* nop */
        goto L_8c0a35e2;
    }
L_8c0a3198:
    // block 0x8c0a3198 fp mode pr=? sz=?
    // 0x8c0a3198: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a319a: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a319c: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a319e: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a31a0: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0a31a2: mov.l 0x8c0a3260,r0
    regs->r[0] = 0x8c27d480u;
    // 0x8c0a31a4: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a31a6: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a31a8: bt 0x8c0a321e
    regs->cycles += 9;
    if (regs->t) { regs->cycles += 1; goto L_8c0a321e; }
L_8c0a31aa:
    // block 0x8c0a31aa fp mode pr=? sz=?
    // 0x8c0a31aa: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a31ac: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a31ae: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a31b0: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a31b2: mov.l 0x8c0a3264,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a31b4: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a31b6: mov.l 0x8c0a3268,r3
    regs->r[3] = 0x8c01cfa8u;
    // 0x8c0a31b8: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a31bcu;
        // 0x8c0a31ba: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a31b8u; calls->invoke(calls->context, 0x8c01cfa8u, fpu);
    }
L_8c0a31bc:;
    // 0x8c0a31bc: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a31be: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a31c0: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a31c2: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a31c4: mov.l 0x8c0a3264,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a31c6: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a31c8: mov.l 0x8c0a326c,r3
    regs->r[3] = 0x8c01cf44u;
    // 0x8c0a31ca: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a31ceu;
        // 0x8c0a31cc: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a31cau; calls->invoke(calls->context, 0x8c01cf44u, fpu);
    }
L_8c0a31ce:;
    // 0x8c0a31ce: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c0a31d0: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a31d2: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a31d4: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a31d6: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a31d8: mov.l 0x8c0a3264,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a31da: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a31dc: mov.l 0x8c0a3270,r3
    regs->r[3] = 0x8c01d114u;
    // 0x8c0a31de: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c0a31e2u;
        // 0x8c0a31e0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a31deu; calls->invoke(calls->context, 0x8c01d114u, fpu);
    }
L_8c0a31e2:;
    // 0x8c0a31e2: mov #2,r4
    regs->r[4] = (uint32_t)(2);
    // 0x8c0a31e4: mov.l 0x8c0a3274,r2
    regs->r[2] = 0x8c01d66cu;
    // 0x8c0a31e6: jsr @r2
    regs->cycles += 4;
    {
        regs->pr = 0x8c0a31eau;
        // 0x8c0a31e8: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a31e6u; calls->invoke(calls->context, 0x8c01d66cu, fpu);
    }
L_8c0a31ea:;
    // 0x8c0a31ea: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a31ec: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a31ee: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a31f0: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a31f2: shll r4
    regs->t = regs->r[4] >> 31; regs->r[4] <<= 1;
    // 0x8c0a31f4: mov.l 0x8c0a3260,r0
    regs->r[0] = 0x8c27d480u;
    // 0x8c0a31f6: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a31f8: mov.l 0x8c0a3278,r3
    regs->r[3] = 0x8c079a54u;
    // 0x8c0a31fa: jsr @r3
    regs->cycles += 10;
    {
        regs->pr = 0x8c0a31feu;
        // 0x8c0a31fc: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a31fau; calls->invoke(calls->context, 0x8c079a54u, fpu);
    }
L_8c0a31fe:;
    // 0x8c0a31fe: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3200: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3202: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a3204: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a3206: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0a3208: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a320a: mov.l 0x8c0a3260,r0
    regs->r[0] = 0x8c27d480u;
    // 0x8c0a320c: mov.l r3,@(r0,r2)
    memory->write(memory->context, 0x8c0a320cu, regs->r[2] + regs->r[0], regs->r[3], 32u);
    // 0x8c0a320e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3210: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3212: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a3214: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a3216: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0a3218: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a321a: mov.l 0x8c0a327c,r0
    regs->r[0] = 0x8c27d484u;
    // 0x8c0a321c: mov.b r3,@(r0,r2)
    memory->write(memory->context, 0x8c0a321cu, regs->r[2] + regs->r[0], (uint8_t)(regs->r[3]), 8u);
    regs->cycles += 16;
L_8c0a321e:
    // block 0x8c0a321e fp mode pr=? sz=?
    // 0x8c0a321e: mov #0,r7
    regs->r[7] = (uint32_t)(0);
    // 0x8c0a3220: mov #99,r0
    regs->r[0] = (uint32_t)(99);
    // 0x8c0a3222: mov.b @(r0,r15),r6
    regs->r[6] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3224: mov #100,r0
    regs->r[0] = (uint32_t)(100);
    // 0x8c0a3226: mov.b @(r0,r15),r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3228: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a322a: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a322c: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a322e: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a3230: mov.l 0x8c0a3264,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a3232: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a3234: mov.l 0x8c0a3280,r3
    regs->r[3] = 0x8c01ce54u;
    // 0x8c0a3236: jsr @r3
    regs->cycles += 14;
    {
        regs->pr = 0x8c0a323au;
        // 0x8c0a3238: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3236u; calls->invoke(calls->context, 0x8c01ce54u, fpu);
    }
L_8c0a323a:;
    // 0x8c0a323a: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a323c: mov #0,r5
    regs->r[5] = (uint32_t)(0);
    // 0x8c0a323e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3240: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3242: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a3244: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a3246: mov.l 0x8c0a3264,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a3248: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a324a: mov.l 0x8c0a3284,r3
    regs->r[3] = 0x8c01d188u;
    // 0x8c0a324c: jsr @r3
    regs->cycles += 11;
    {
        regs->pr = 0x8c0a3250u;
        // 0x8c0a324e: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a324cu; calls->invoke(calls->context, 0x8c01d188u, fpu);
    }
L_8c0a3250:;
    // 0x8c0a3250: mov #30,r0
    regs->r[0] = (uint32_t)(30);
    // 0x8c0a3252: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3254: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3256: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a3258: bt 0x8c0a3288
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3288; }
L_8c0a325a:
    // block 0x8c0a325a fp mode pr=? sz=?
    // 0x8c0a325a: bra 0x8c0a33be
    regs->cycles += 2;
    {
        // 0x8c0a325c: nop (delay slot)
        /* nop */
        goto L_8c0a33be;
    }
L_8c0a3288:
    // block 0x8c0a3288 fp mode pr=? sz=?
    // 0x8c0a3288: mov.w 0x8c0a3336,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a328a: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a328c: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a328e: bt 0x8c0a337c
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a337c; }
L_8c0a3290:
    // block 0x8c0a3290 fp mode pr=? sz=?
    // 0x8c0a3290: mov.w 0x8c0a3336,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3292: mov.l @(r0,r15),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3294: mov.l 0x8c0a333c,r3
    regs->r[3] = 0x8c0a0dd6u;
    // 0x8c0a3296: jsr @r3
    regs->cycles += 5;
    {
        regs->pr = 0x8c0a329au;
        // 0x8c0a3298: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3296u; calls->invoke(calls->context, 0x8c0a0dd6u, fpu);
    }
L_8c0a329a:;
    // 0x8c0a329a: fmov fr0,@r15
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15], event_pair_store(fpu, 0)); } else { memory->write(memory->context, 0x8c0a329au, regs->r[15], event_f2u(event_fr(fpu, 0)), 32u); }
    // 0x8c0a329c: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a329e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a32a0: mov.b @(4,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 4u, 8u))));
    // 0x8c0a32a2: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a32a4: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c0a32a6: cmp/gt r0,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[0]);
    // 0x8c0a32a8: addc r2,r0
    regs->r[0] = event_addc(regs, regs->r[0], regs->r[2]);
    // 0x8c0a32aa: shar r0
    regs->t = regs->r[0] & 1u; regs->r[0] = (uint32_t)((int32_t)(regs->r[0]) >> 1);
    // 0x8c0a32ac: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0a32ae: add #-127,r5
    regs->r[5] += (uint32_t)((-127));
    // 0x8c0a32b0: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a32b2: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a32b4: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a32b6: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a32b8: mov.l 0x8c0a3340,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a32ba: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a32bc: mov.l 0x8c0a3344,r2
    regs->r[2] = 0x8c01d114u;
    // 0x8c0a32be: jsr @r2
    regs->cycles += 20;
    {
        regs->pr = 0x8c0a32c2u;
        // 0x8c0a32c0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a32beu; calls->invoke(calls->context, 0x8c01d114u, fpu);
    }
L_8c0a32c2:;
    // 0x8c0a32c2: mov.l 0x8c0a3348,r3
    regs->r[3] = 0x40000000u;
    // 0x8c0a32c4: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a32c6: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a32c8: bt 0x8c0a32d6
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a32d6; }
L_8c0a32ca:
    // block 0x8c0a32ca fp mode pr=? sz=?
    // 0x8c0a32ca: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a32cc: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a32ce: fmov @r15,fr4
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 4, event_read_pair(memory, regs->r[15])); } else { event_set_fr(fpu, 4, event_u2f(memory->read_fast(memory->context, regs->r[15], 32u))); }
    // 0x8c0a32d0: mov.l 0x8c0a334c,r2
    regs->r[2] = 0x8c0a0e28u;
    // 0x8c0a32d2: jsr @r2
    regs->cycles += 6;
    {
        regs->pr = 0x8c0a32d6u;
        // 0x8c0a32d4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a32d2u; calls->invoke(calls->context, 0x8c0a0e28u, fpu);
    }
L_8c0a32d6:
    // block 0x8c0a32d6 fp mode pr=? sz=?
    // 0x8c0a32d6: mov.l 0x8c0a3350,r3
    regs->r[3] = 0x20000000u;
    // 0x8c0a32d8: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a32da: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a32dc: bt 0x8c0a3360
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3360; }
L_8c0a32de:
    // block 0x8c0a32de fp mode pr=? sz=?
    // 0x8c0a32de: fmov @r15,fr4
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 4, event_read_pair(memory, regs->r[15])); } else { event_set_fr(fpu, 4, event_u2f(memory->read_fast(memory->context, regs->r[15], 32u))); }
    // 0x8c0a32e0: mov.l 0x8c0a3354,r2
    regs->r[2] = 0x8c0a0e9cu;
    // 0x8c0a32e2: jsr @r2
    regs->cycles += 4;
    {
        regs->pr = 0x8c0a32e6u;
        // 0x8c0a32e4: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a32e2u; calls->invoke(calls->context, 0x8c0a0e9cu, fpu);
    }
L_8c0a32e6:;
    // 0x8c0a32e6: fmov fr0,@r15
    if (fpu->fpscr & FPSCR_SZ) { event_write_pair(memory, regs->r[15], event_pair_store(fpu, 0)); } else { memory->write(memory->context, 0x8c0a32e6u, regs->r[15], event_f2u(event_fr(fpu, 0)), 32u); }
    // 0x8c0a32e8: fldi0 fr3
    event_set_fr(fpu, 3, 0.0f);
    // 0x8c0a32ea: fcmp/eq fr3,fr0
    if (fpu->fpscr & FPSCR_PR) { regs->t = event_get_dr(fpu, 0) == event_get_dr(fpu, 2); } else { regs->t = event_fr(fpu, 0) == event_fr(fpu, 3); }
    // 0x8c0a32ec: bt 0x8c0a331c
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a331c; }
L_8c0a32ee:
    // block 0x8c0a32ee fp mode pr=? sz=?
    // 0x8c0a32ee: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a32f0: mov.l 0x8c0a3358,r3
    regs->r[3] = 0x8c3599aau;
    // 0x8c0a32f2: mov.b @r3,r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a32f4: mov.w 0x8c0a3338,r2
    regs->r[2] = (uint32_t)(128);
    // 0x8c0a32f6: add r2,r5
    regs->r[5] += regs->r[2];
    // 0x8c0a32f8: lds r5,fpul
    fpu->fpul = regs->r[5];
    // 0x8c0a32fa: float fpul,fr3
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, (double)((int32_t)(fpu->fpul))); } else { event_set_fr(fpu, 3, (float)((int32_t)(fpu->fpul))); }
    // 0x8c0a32fc: fmov fr3,fr2
    if (fpu->fpscr & FPSCR_SZ) { event_pair_load(fpu, 2, event_pair_store(fpu, 3)); } else { event_set_fr(fpu, 2, event_fr(fpu, 3)); }
    // 0x8c0a32fe: fmul fr0,fr2
    if (fpu->fpscr & FPSCR_PR) { event_set_dr(fpu, 2, event_get_dr(fpu, 2) * event_get_dr(fpu, 0)); } else { event_set_fr(fpu, 2, event_fr(fpu, 2) * (event_fr(fpu, 0))); }
    // 0x8c0a3300: ftrc fr2,fpul
    if (fpu->fpscr & FPSCR_PR) { fpu->fpul = event_ftrc(event_get_dr(fpu, 2)); } else { fpu->fpul = event_ftrc(event_fr(fpu, 2)); }
    // 0x8c0a3302: sts fpul,r5
    regs->r[5] = fpu->fpul;
    // 0x8c0a3304: add #-128,r5
    regs->r[5] += (uint32_t)((-128));
    // 0x8c0a3306: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3308: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a330a: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a330c: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a330e: mov.l 0x8c0a3340,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a3310: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a3312: mov.l 0x8c0a335c,r1
    regs->r[1] = 0x8c01d23cu;
    // 0x8c0a3314: jsr @r1
    regs->cycles += 21;
    {
        regs->pr = 0x8c0a3318u;
        // 0x8c0a3316: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3314u; calls->invoke(calls->context, 0x8c01d23cu, fpu);
    }
L_8c0a3318:;
    // 0x8c0a3318: bra 0x8c0a3332
    regs->cycles += 2;
    {
        // 0x8c0a331a: nop (delay slot)
        /* nop */
        goto L_8c0a3332;
    }
L_8c0a331c:
    // block 0x8c0a331c fp mode pr=? sz=?
    // 0x8c0a331c: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a331e: mov #-128,r5
    regs->r[5] = (uint32_t)((-128));
    // 0x8c0a3320: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3322: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3324: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a3326: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a3328: mov.l 0x8c0a3340,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a332a: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a332c: mov.l 0x8c0a335c,r3
    regs->r[3] = 0x8c01d23cu;
    // 0x8c0a332e: jsr @r3
    regs->cycles += 11;
    {
        regs->pr = 0x8c0a3332u;
        // 0x8c0a3330: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a332eu; calls->invoke(calls->context, 0x8c01d23cu, fpu);
    }
L_8c0a3332:
    // block 0x8c0a3332 fp mode pr=? sz=?
    // 0x8c0a3332: bra 0x8c0a3378
    regs->cycles += 2;
    {
        // 0x8c0a3334: nop (delay slot)
        /* nop */
        goto L_8c0a3378;
    }
L_8c0a3360:
    // block 0x8c0a3360 fp mode pr=? sz=?
    // 0x8c0a3360: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a3362: mov.l 0x8c0a3400,r1
    regs->r[1] = 0x8c3599aau;
    // 0x8c0a3364: mov.b @r1,r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a3366: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3368: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a336a: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a336c: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a336e: mov.l 0x8c0a3404,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a3370: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a3372: mov.l 0x8c0a3408,r3
    regs->r[3] = 0x8c01d23cu;
    // 0x8c0a3374: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a3378u;
        // 0x8c0a3376: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a3374u; calls->invoke(calls->context, 0x8c01d23cu, fpu);
    }
L_8c0a3378:
    // block 0x8c0a3378 fp mode pr=? sz=?
    // 0x8c0a3378: bra 0x8c0a33ba
    regs->cycles += 2;
    {
        // 0x8c0a337a: nop (delay slot)
        /* nop */
        goto L_8c0a33ba;
    }
L_8c0a337c:
    // block 0x8c0a337c fp mode pr=? sz=?
    // 0x8c0a337c: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a337e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3380: mov.b @(4,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 4u, 8u))));
    // 0x8c0a3382: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3384: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c0a3386: cmp/gt r0,r2
    regs->t = (int32_t)(regs->r[2]) > (int32_t)(regs->r[0]);
    // 0x8c0a3388: addc r2,r0
    regs->r[0] = event_addc(regs, regs->r[0], regs->r[2]);
    // 0x8c0a338a: shar r0
    regs->t = regs->r[0] & 1u; regs->r[0] = (uint32_t)((int32_t)(regs->r[0]) >> 1);
    // 0x8c0a338c: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0a338e: add #-127,r5
    regs->r[5] += (uint32_t)((-127));
    // 0x8c0a3390: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3392: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3394: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a3396: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a3398: mov.l 0x8c0a3404,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a339a: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a339c: mov.l 0x8c0a340c,r2
    regs->r[2] = 0x8c01d114u;
    // 0x8c0a339e: jsr @r2
    regs->cycles += 19;
    {
        regs->pr = 0x8c0a33a2u;
        // 0x8c0a33a0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a339eu; calls->invoke(calls->context, 0x8c01d114u, fpu);
    }
L_8c0a33a2:;
    // 0x8c0a33a2: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a33a4: mov.l 0x8c0a3400,r3
    regs->r[3] = 0x8c3599aau;
    // 0x8c0a33a6: mov.b @r3,r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a33a8: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a33aa: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a33ac: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a33ae: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a33b0: mov.l 0x8c0a3404,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a33b2: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a33b4: mov.l 0x8c0a3408,r2
    regs->r[2] = 0x8c01d23cu;
    // 0x8c0a33b6: jsr @r2
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a33bau;
        // 0x8c0a33b8: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a33b6u; calls->invoke(calls->context, 0x8c01d23cu, fpu);
    }
L_8c0a33ba:
    // block 0x8c0a33ba fp mode pr=? sz=?
    // 0x8c0a33ba: bra 0x8c0a3410
    regs->cycles += 2;
    {
        // 0x8c0a33bc: nop (delay slot)
        /* nop */
        goto L_8c0a3410;
    }
L_8c0a33be:
    // block 0x8c0a33be fp mode pr=? sz=?
    // 0x8c0a33be: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a33c0: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a33c2: mov.b @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + 4u, 8u))));
    // 0x8c0a33c4: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a33c6: mov #0,r3
    regs->r[3] = (uint32_t)(0);
    // 0x8c0a33c8: cmp/gt r0,r3
    regs->t = (int32_t)(regs->r[3]) > (int32_t)(regs->r[0]);
    // 0x8c0a33ca: addc r3,r0
    regs->r[0] = event_addc(regs, regs->r[0], regs->r[3]);
    // 0x8c0a33cc: shar r0
    regs->t = regs->r[0] & 1u; regs->r[0] = (uint32_t)((int32_t)(regs->r[0]) >> 1);
    // 0x8c0a33ce: mov r0,r5
    regs->r[5] = regs->r[0];
    // 0x8c0a33d0: add #-127,r5
    regs->r[5] += (uint32_t)((-127));
    // 0x8c0a33d2: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a33d4: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a33d6: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a33d8: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a33da: mov.l 0x8c0a3404,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a33dc: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a33de: mov.l 0x8c0a340c,r3
    regs->r[3] = 0x8c01d114u;
    // 0x8c0a33e0: jsr @r3
    regs->cycles += 19;
    {
        regs->pr = 0x8c0a33e4u;
        // 0x8c0a33e2: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a33e0u; calls->invoke(calls->context, 0x8c01d114u, fpu);
    }
L_8c0a33e4:;
    // 0x8c0a33e4: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a33e6: mov.l 0x8c0a3400,r2
    regs->r[2] = 0x8c3599aau;
    // 0x8c0a33e8: mov.b @r2,r5
    regs->r[5] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2], 8u))));
    // 0x8c0a33ea: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a33ec: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a33ee: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a33f0: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a33f2: mov.l 0x8c0a3404,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a33f4: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a33f6: mov.l 0x8c0a3408,r3
    regs->r[3] = 0x8c01d23cu;
    // 0x8c0a33f8: jsr @r3
    regs->cycles += 12;
    {
        regs->pr = 0x8c0a33fcu;
        // 0x8c0a33fa: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a33f8u; calls->invoke(calls->context, 0x8c01d23cu, fpu);
    }
L_8c0a33fc:;
    // 0x8c0a33fc: bra 0x8c0a3410
    regs->cycles += 2;
    {
        // 0x8c0a33fe: nop (delay slot)
        /* nop */
        goto L_8c0a3410;
    }
L_8c0a3410:
    // block 0x8c0a3410 fp mode pr=? sz=?
    // 0x8c0a3410: mov.l 0x8c0a34ec,r3
    regs->r[3] = 0x8c369e19u;
    // 0x8c0a3412: mov.b @r3,r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3], 8u))));
    // 0x8c0a3414: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3416: tst #16,r0
    regs->t = (regs->r[0] & 16u) == 0;
    // 0x8c0a3418: bf 0x8c0a3430
    regs->cycles += 5;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a3430; }
L_8c0a341a:
    // block 0x8c0a341a fp mode pr=? sz=?
    // 0x8c0a341a: mov #0,r6
    regs->r[6] = (uint32_t)(0);
    // 0x8c0a341c: mov #-127,r5
    regs->r[5] = (uint32_t)((-127));
    // 0x8c0a341e: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3420: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3422: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a3424: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a3426: mov.l 0x8c0a34f0,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a3428: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a342a: mov.l 0x8c0a34f4,r2
    regs->r[2] = 0x8c01d188u;
    // 0x8c0a342c: jsr @r2
    regs->cycles += 11;
    {
        regs->pr = 0x8c0a3430u;
        // 0x8c0a342e: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a342cu; calls->invoke(calls->context, 0x8c01d188u, fpu);
    }
L_8c0a3430:
    // block 0x8c0a3430 fp mode pr=? sz=?
    // 0x8c0a3430: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3432: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3434: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a3436: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a3438: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0a343a: mov.l 0x8c0a34f8,r8
    regs->r[8] = 0x8c27d480u;
    // 0x8c0a343c: add r3,r8
    regs->r[8] += regs->r[3];
    // 0x8c0a343e: mov #0,r2
    regs->r[2] = (uint32_t)(0);
    // 0x8c0a3440: mov.l r2,@-r15
    regs->r[15] -= 4; memory->write(memory->context, 0x8c0a3440u, regs->r[15], regs->r[2], 32u);
    // 0x8c0a3442: mov #36,r7
    regs->r[7] = (uint32_t)(36);
    // 0x8c0a3444: mov #57,r6
    regs->r[6] = (uint32_t)(57);
    // 0x8c0a3446: mov.l 0x8c0a34fc,r5
    regs->r[5] = 0x8c11148cu;
    // 0x8c0a3448: mov.l 0x8c0a3500,r4
    regs->r[4] = 0x8c0a0ed4u;
    // 0x8c0a344a: mov.l 0x8c0a3504,r3
    regs->r[3] = 0x8c079918u;
    // 0x8c0a344c: jsr @r3
    regs->cycles += 16;
    {
        regs->pr = 0x8c0a3450u;
        // 0x8c0a344e: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a344cu; calls->invoke(calls->context, 0x8c079918u, fpu);
    }
L_8c0a3450:;
    // 0x8c0a3450: add #4,r15
    regs->r[15] += (uint32_t)(4);
    // 0x8c0a3452: mov.l r0,@r8
    memory->write(memory->context, 0x8c0a3452u, regs->r[8], regs->r[0], 32u);
    // 0x8c0a3454: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3456: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3458: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a345a: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a345c: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0a345e: mov.l 0x8c0a34f8,r0
    regs->r[0] = 0x8c27d480u;
    // 0x8c0a3460: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a3462: tst r2,r2
    regs->t = (regs->r[2] & regs->r[2]) == 0;
    // 0x8c0a3464: bf 0x8c0a346a
    regs->cycles += 11;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a346a; }
L_8c0a3466:
    // block 0x8c0a3466 fp mode pr=? sz=?
    // 0x8c0a3466: bra 0x8c0a35d0
    regs->cycles += 2;
    {
        // 0x8c0a3468: nop (delay slot)
        /* nop */
        goto L_8c0a35d0;
    }
L_8c0a346a:
    // block 0x8c0a346a fp mode pr=? sz=?
    // 0x8c0a346a: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a346c: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a346e: extu.b r2,r2
    regs->r[2] = regs->r[2] & 0xffu;
    // 0x8c0a3470: shll2 r2
    regs->r[2] <<= 2;
    // 0x8c0a3472: shll r2
    regs->t = regs->r[2] >> 31; regs->r[2] <<= 1;
    // 0x8c0a3474: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a3476: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3478: mov.b @(3,r3),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[3] + 3u, 8u))));
    // 0x8c0a347a: mov.l 0x8c0a3508,r1
    regs->r[1] = 0x8c27d484u;
    // 0x8c0a347c: add r2,r1
    regs->r[1] += regs->r[2];
    // 0x8c0a347e: mov.b r0,@r1
    memory->write(memory->context, 0x8c0a347eu, regs->r[1], (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a3480: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a3482: mov.b @(r0,r15),r3
    regs->r[3] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3484: extu.b r3,r3
    regs->r[3] = regs->r[3] & 0xffu;
    // 0x8c0a3486: shll2 r3
    regs->r[3] <<= 2;
    // 0x8c0a3488: shll r3
    regs->t = regs->r[3] >> 31; regs->r[3] <<= 1;
    // 0x8c0a348a: mov.l 0x8c0a34f8,r0
    regs->r[0] = 0x8c27d480u;
    // 0x8c0a348c: mov.l @(r0,r3),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[3] + regs->r[0], 32u);
    // 0x8c0a348e: mov.l @(16,r2),r1
    regs->r[1] = memory->read_fast(memory->context, regs->r[2] + 16u, 32u);
    // 0x8c0a3490: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3492: mov.l r1,@(r0,r15)
    memory->write(memory->context, 0x8c0a3492u, regs->r[15] + regs->r[0], regs->r[1], 32u);
    // 0x8c0a3494: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3496: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3498: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a349a: bf 0x8c0a34a0
    regs->cycles += 25;
    if (!regs->t) { regs->cycles += 1; goto L_8c0a34a0; }
L_8c0a349c:
    // block 0x8c0a349c fp mode pr=? sz=?
    // 0x8c0a349c: bra 0x8c0a35cc
    regs->cycles += 2;
    {
        // 0x8c0a349e: nop (delay slot)
        /* nop */
        goto L_8c0a35cc;
    }
L_8c0a34a0:
    // block 0x8c0a34a0 fp mode pr=? sz=?
    // 0x8c0a34a0: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34a2: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34a4: mov.w 0x8c0a34e8,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a34a6: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34a8: mov.l r2,@(12,r3)
    memory->write(memory->context, 0x8c0a34a8u, regs->r[3] + 12u, regs->r[2], 32u);
    // 0x8c0a34aa: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34ac: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34ae: mov #31,r0
    regs->r[0] = (uint32_t)(31);
    // 0x8c0a34b0: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a34b2: mov.b r2,@r3
    memory->write(memory->context, 0x8c0a34b2u, regs->r[3], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a34b4: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34b6: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34b8: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a34ba: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a34bc: mov.b r0,@(8,r3)
    memory->write(memory->context, 0x8c0a34bcu, regs->r[3] + 8u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a34be: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34c0: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34c2: mov #2,r0
    regs->r[0] = (uint32_t)(2);
    // 0x8c0a34c4: mov.b r0,@(1,r3)
    memory->write(memory->context, 0x8c0a34c4u, regs->r[3] + 1u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a34c6: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34c8: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34ca: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a34cc: mov.l r2,@(4,r3)
    memory->write(memory->context, 0x8c0a34ccu, regs->r[3] + 4u, regs->r[2], 32u);
    // 0x8c0a34ce: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34d0: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34d2: mov.l 0x8c0a350c,r1
    regs->r[1] = 0x8c12b327u;
    // 0x8c0a34d4: mov.b @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a34d6: mov #22,r0
    regs->r[0] = (uint32_t)(22);
    // 0x8c0a34d8: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a34d8u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a34da: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a34dc: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a34de: mov.b @r1,r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[1], 8u))));
    // 0x8c0a34e0: mov #23,r0
    regs->r[0] = (uint32_t)(23);
    // 0x8c0a34e2: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a34e2u, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a34e4: bra 0x8c0a3510
    regs->cycles += 36;
    {
        // 0x8c0a34e6: nop (delay slot)
        /* nop */
        goto L_8c0a3510;
    }
L_8c0a3510:
    // block 0x8c0a3510 fp mode pr=? sz=?
    // 0x8c0a3510: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3512: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3514: mov #30,r0
    regs->r[0] = (uint32_t)(30);
    // 0x8c0a3516: mov.b @(r0,r15),r2
    regs->r[2] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3518: mov #24,r0
    regs->r[0] = (uint32_t)(24);
    // 0x8c0a351a: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a351au, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a351c: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a351e: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3520: mov #112,r0
    regs->r[0] = (uint32_t)(112);
    // 0x8c0a3522: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3524: mov.b @(4,r2),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[2] + 4u, 8u))));
    // 0x8c0a3526: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3528: mov.w r0,@(26,r3)
    memory->write(memory->context, 0x8c0a3528u, regs->r[3] + 26u, (uint16_t)(regs->r[0]), 16u);
    // 0x8c0a352a: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a352c: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a352e: mov.l 0x8c0a3590,r0
    regs->r[0] = 0x8c3599b8u;
    // 0x8c0a3530: mov.l @r0,r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[0], 32u);
    // 0x8c0a3532: mov.l r2,@(28,r3)
    memory->write(memory->context, 0x8c0a3532u, regs->r[3] + 28u, regs->r[2], 32u);
    // 0x8c0a3534: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3536: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3538: mov #10,r2
    regs->r[2] = (uint32_t)(10);
    // 0x8c0a353a: mov #32,r0
    regs->r[0] = (uint32_t)(32);
    // 0x8c0a353c: mov.b r2,@(r0,r3)
    memory->write(memory->context, 0x8c0a353cu, regs->r[3] + regs->r[0], (uint8_t)(regs->r[2]), 8u);
    // 0x8c0a353e: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3540: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3542: mov #0,r0
    regs->r[0] = (uint32_t)(0);
    // 0x8c0a3544: mov.b r0,@(9,r3)
    memory->write(memory->context, 0x8c0a3544u, regs->r[3] + 9u, (uint8_t)(regs->r[0]), 8u);
    // 0x8c0a3546: mov.w 0x8c0a358c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3548: mov.l @(r0,r15),r3
    regs->r[3] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a354a: tst r3,r3
    regs->t = (regs->r[3] & regs->r[3]) == 0;
    // 0x8c0a354c: bt 0x8c0a35cc
    regs->cycles += 31;
    if (regs->t) { regs->cycles += 1; goto L_8c0a35cc; }
L_8c0a354e:
    // block 0x8c0a354e fp mode pr=? sz=?
    // 0x8c0a354e: mov #30,r0
    regs->r[0] = (uint32_t)(30);
    // 0x8c0a3550: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a3552: extu.b r0,r0
    regs->r[0] = regs->r[0] & 0xffu;
    // 0x8c0a3554: cmp/eq #1,r0
    regs->t = regs->r[0] == (uint32_t)(1);
    // 0x8c0a3556: bt 0x8c0a355c
    regs->cycles += 5;
    if (regs->t) { regs->cycles += 1; goto L_8c0a355c; }
L_8c0a3558:
    // block 0x8c0a3558 fp mode pr=? sz=?
    // 0x8c0a3558: bra 0x8c0a359c
    regs->cycles += 2;
    {
        // 0x8c0a355a: nop (delay slot)
        /* nop */
        goto L_8c0a359c;
    }
L_8c0a355c:
    // block 0x8c0a355c fp mode pr=? sz=?
    // 0x8c0a355c: mov.l 0x8c0a3594,r3
    regs->r[3] = 0x20000000u;
    // 0x8c0a355e: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a3560: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a3562: bt 0x8c0a3572
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3572; }
L_8c0a3564:
    // block 0x8c0a3564 fp mode pr=? sz=?
    // 0x8c0a3564: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a3566: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3568: mov.w 0x8c0a358c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a356a: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a356c: mov.w 0x8c0a358e,r1
    regs->r[1] = (uint32_t)(134);
    // 0x8c0a356e: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a3570: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a3570u, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a3572:
    // block 0x8c0a3572 fp mode pr=? sz=?
    // 0x8c0a3572: mov.l 0x8c0a3598,r3
    regs->r[3] = 0x40000000u;
    // 0x8c0a3574: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a3576: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a3578: bt 0x8c0a3588
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a3588; }
L_8c0a357a:
    // block 0x8c0a357a fp mode pr=? sz=?
    // 0x8c0a357a: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a357c: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a357e: mov.w 0x8c0a358c,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a3580: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a3582: mov.w 0x8c0a358e,r1
    regs->r[1] = (uint32_t)(134);
    // 0x8c0a3584: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a3586: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a3586u, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a3588:
    // block 0x8c0a3588 fp mode pr=? sz=?
    // 0x8c0a3588: bra 0x8c0a35cc
    regs->cycles += 2;
    {
        // 0x8c0a358a: nop (delay slot)
        /* nop */
        goto L_8c0a35cc;
    }
L_8c0a359c:
    // block 0x8c0a359c fp mode pr=? sz=?
    // 0x8c0a359c: mov.l 0x8c0a3604,r3
    regs->r[3] = 0x20000000u;
    // 0x8c0a359e: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a35a0: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a35a2: bt 0x8c0a35b2
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a35b2; }
L_8c0a35a4:
    // block 0x8c0a35a4 fp mode pr=? sz=?
    // 0x8c0a35a4: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a35a6: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a35a8: mov.w 0x8c0a35fe,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a35aa: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a35ac: mov.w 0x8c0a3600,r1
    regs->r[1] = (uint32_t)(236);
    // 0x8c0a35ae: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a35b0: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a35b0u, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a35b2:
    // block 0x8c0a35b2 fp mode pr=? sz=?
    // 0x8c0a35b2: mov.l 0x8c0a3608,r3
    regs->r[3] = 0x40000000u;
    // 0x8c0a35b4: mov.l @(24,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + 24u, 32u);
    // 0x8c0a35b6: tst r3,r2
    regs->t = (regs->r[2] & regs->r[3]) == 0;
    // 0x8c0a35b8: bt 0x8c0a35c8
    regs->cycles += 4;
    if (regs->t) { regs->cycles += 1; goto L_8c0a35c8; }
L_8c0a35ba:
    // block 0x8c0a35ba fp mode pr=? sz=?
    // 0x8c0a35ba: mov #120,r0
    regs->r[0] = (uint32_t)(120);
    // 0x8c0a35bc: mov.l @(r0,r15),r2
    regs->r[2] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a35be: mov.w 0x8c0a35fe,r0
    regs->r[0] = (uint32_t)(132);
    // 0x8c0a35c0: mov.l @(r0,r15),r0
    regs->r[0] = memory->read_fast(memory->context, regs->r[15] + regs->r[0], 32u);
    // 0x8c0a35c2: mov.w 0x8c0a3600,r1
    regs->r[1] = (uint32_t)(236);
    // 0x8c0a35c4: mov.w @(r0,r1),r0
    regs->r[0] = (uint32_t)((int32_t)((int16_t)(memory->read_fast(memory->context, regs->r[1] + regs->r[0], 16u))));
    // 0x8c0a35c6: mov.w r0,@(20,r2)
    memory->write(memory->context, 0x8c0a35c6u, regs->r[2] + 20u, (uint16_t)(regs->r[0]), 16u);
    regs->cycles += 7;
L_8c0a35c8:
    // block 0x8c0a35c8 fp mode pr=? sz=?
    // 0x8c0a35c8: bra 0x8c0a35cc
    regs->cycles += 2;
    {
        // 0x8c0a35ca: nop (delay slot)
        /* nop */
        goto L_8c0a35cc;
    }
L_8c0a35cc:
    // block 0x8c0a35cc fp mode pr=? sz=?
    // 0x8c0a35cc: bra 0x8c0a35e2
    regs->cycles += 2;
    {
        // 0x8c0a35ce: nop (delay slot)
        /* nop */
        goto L_8c0a35e2;
    }
L_8c0a35d0:
    // block 0x8c0a35d0 fp mode pr=? sz=?
    // 0x8c0a35d0: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a35d2: mov.b @(r0,r15),r4
    regs->r[4] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a35d4: extu.b r4,r4
    regs->r[4] = regs->r[4] & 0xffu;
    // 0x8c0a35d6: shll2 r4
    regs->r[4] <<= 2;
    // 0x8c0a35d8: mov.l 0x8c0a360c,r0
    regs->r[0] = 0x8c27d3f0u;
    // 0x8c0a35da: mov.l @(r0,r4),r4
    regs->r[4] = memory->read_fast(memory->context, regs->r[4] + regs->r[0], 32u);
    // 0x8c0a35dc: mov.l 0x8c0a3610,r3
    regs->r[3] = 0x8c01cfa8u;
    // 0x8c0a35de: jsr @r3
    regs->cycles += 9;
    {
        regs->pr = 0x8c0a35e2u;
        // 0x8c0a35e0: nop (delay slot)
        /* nop */
        regs->pc = 0x8c0a35deu; calls->invoke(calls->context, 0x8c01cfa8u, fpu);
    }
L_8c0a35e2:
    // block 0x8c0a35e2 fp mode pr=? sz=?
    // 0x8c0a35e2: mov #101,r0
    regs->r[0] = (uint32_t)(101);
    // 0x8c0a35e4: mov.b @(r0,r15),r0
    regs->r[0] = (uint32_t)((int32_t)((int8_t)(memory->read_fast(memory->context, regs->r[15] + regs->r[0], 8u))));
    // 0x8c0a35e6: mov.w 0x8c0a3602,r1
    regs->r[1] = (uint32_t)(148);
    // 0x8c0a35e8: add r1,r15
    regs->r[15] += regs->r[1];
    // 0x8c0a35ea: lds.l @r15+,pr
    regs->pr = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a35ec: mov.l @r15+,r8
    regs->r[8] = memory->read_fast(memory->context, regs->r[15], 32u); regs->r[15] += 4;
    // 0x8c0a35ee: rts
    regs->cycles += 8;
    {
        // 0x8c0a35f0: nop (delay slot)
        /* nop */
        regs->pc = regs->pr; return regs->r[0];
    }
}