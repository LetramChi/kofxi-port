// Original emitted functions, copied without body changes. Test-only namespace.
// Source SHA256: 9493d76869cbd8eef65fe5f8f57e4fbf2df5581f31e3f06b4332aa1c877d3da4
namespace relative_original {
using dream::sh4::Ctx; using dream::Memory; using namespace dream::sh4;
void fn_8c0840fa(Ctx&, Memory&);
static void fn_8c0840fa__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = resume_pc ? resume_pc : 0x8c0840fau; deliver_irq(c, m); }
    if (resume_pc) {
        switch (resume_pc) {
            case 0x8c0840fau: goto L_8c0840fa;
            default: resume_miss(c, m, resume_pc); return;
        }
    }
L_8c0840fa:
    // block 0x8c0840fa fp mode pr=? sz=?
    // 0x8c0840fa: add #-20,r15
    c.r[15] += static_cast<std::uint32_t>((-20));
    // 0x8c0840fc: mov.l r4,@(16,r15)
    m.write32_at(0x8c0840fcu, c.r[15] + 16u, c.r[4]);
    // 0x8c0840fe: mov.l r5,@(12,r15)
    m.write32_at(0x8c0840feu, c.r[15] + 12u, c.r[5]);
    // 0x8c084100: mov.l @(16,r15),r3
    c.r[3] = m.read32_at(0x8c084100u, c.r[15] + 16u);
    // 0x8c084102: shlr16 r3
    c.r[3] >>= 16;
    // 0x8c084104: exts.w r3,r3
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(c.r[3])));
    // 0x8c084106: mov.l @(12,r15),r1
    c.r[1] = m.read32_at(0x8c084106u, c.r[15] + 12u);
    // 0x8c084108: mul.l r1,r3
    c.macl = c.r[3] * c.r[1];
    // 0x8c08410a: sts macl,r3
    c.r[3] = c.macl;
    // 0x8c08410c: mov.l r3,@(8,r15)
    m.write32_at(0x8c08410cu, c.r[15] + 8u, c.r[3]);
    // 0x8c08410e: mov.l @(16,r15),r2
    c.r[2] = m.read32_at(0x8c08410eu, c.r[15] + 16u);
    // 0x8c084110: mov #-8,r0
    c.r[0] = static_cast<std::uint32_t>((-8));
    // 0x8c084112: shad r0,r2
    c.r[2] = shad(c.r[2], c.r[0]);
    // 0x8c084114: extu.b r2,r2
    c.r[2] = c.r[2] & 0xffu;
    // 0x8c084116: mov.l @(12,r15),r0
    c.r[0] = m.read32_at(0x8c084116u, c.r[15] + 12u);
    // 0x8c084118: mul.l r0,r2
    c.macl = c.r[2] * c.r[0];
    // 0x8c08411a: sts macl,r2
    c.r[2] = c.macl;
    // 0x8c08411c: mov.l r2,@(4,r15)
    m.write32_at(0x8c08411cu, c.r[15] + 4u, c.r[2]);
    // 0x8c08411e: mov.l @(16,r15),r1
    c.r[1] = m.read32_at(0x8c08411eu, c.r[15] + 16u);
    // 0x8c084120: extu.b r1,r1
    c.r[1] = c.r[1] & 0xffu;
    // 0x8c084122: mov.l @(12,r15),r0
    c.r[0] = m.read32_at(0x8c084122u, c.r[15] + 12u);
    // 0x8c084124: mul.l r0,r1
    c.macl = c.r[1] * c.r[0];
    // 0x8c084126: sts macl,r1
    c.r[1] = c.macl;
    // 0x8c084128: mov.l r1,@r15
    m.write32_at(0x8c084128u, c.r[15], c.r[1]);
    // 0x8c08412a: shlr8 r2
    c.r[2] >>= 8;
    // 0x8c08412c: shlr16 r1
    c.r[1] >>= 16;
    // 0x8c08412e: mov r2,r0
    c.r[0] = c.r[2];
    // 0x8c084130: add r1,r0
    c.r[0] += c.r[1];
    // 0x8c084132: mov.l @(8,r15),r3
    c.r[3] = m.read32_at(0x8c084132u, c.r[15] + 8u);
    // 0x8c084134: add r3,r0
    c.r[0] += c.r[3];
    // 0x8c084136: add #20,r15
    c.r[15] += static_cast<std::uint32_t>(20);
    // 0x8c084138: rts
    c.cycles += 33;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c08413a: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
void fn_8c0840fa(Ctx& c, Memory& m) { fn_8c0840fa__resume(c, m, 0); }
static void fn_8c083c20__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = resume_pc ? resume_pc : 0x8c083c20u; deliver_irq(c, m); }
    if (resume_pc) {
        switch (resume_pc) {
            case 0x8c083c20u: goto L_8c083c20;
            case 0x8c083c44u: goto L_8c083c44;
            case 0x8c083c48u: goto L_8c083c48;
            case 0x8c083c4cu: goto L_8c083c4c;
            case 0x8c083c94u: goto L_8c083c94;
            case 0x8c083cdcu: goto L_8c083cdc;
            case 0x8c083c8eu: goto L_8c083c8e;
            case 0x8c083cd6u: goto L_8c083cd6;
            default: resume_miss(c, m, resume_pc); return;
        }
    }
L_8c083c20:
    // block 0x8c083c20 fp mode pr=? sz=?
    // 0x8c083c20: mov.l r8,@-r15
    c.r[15] -= 4; m.write32_at(0x8c083c20u, c.r[15], c.r[8]);
    // 0x8c083c22: sts.l pr,@-r15
    c.r[15] -= 4; m.write32_at(0x8c083c22u, c.r[15], c.pr);
    // 0x8c083c24: add #-16,r15
    c.r[15] += static_cast<std::uint32_t>((-16));
    // 0x8c083c26: mov.l r4,@(12,r15)
    m.write32_at(0x8c083c26u, c.r[15] + 12u, c.r[4]);
    // 0x8c083c28: mov.l r5,@(8,r15)
    m.write32_at(0x8c083c28u, c.r[15] + 8u, c.r[5]);
    // 0x8c083c2a: mov r15,r3
    c.r[3] = c.r[15];
    // 0x8c083c2c: add #7,r3
    c.r[3] += static_cast<std::uint32_t>(7);
    // 0x8c083c2e: mov.b r6,@r3
    m.write8_at(0x8c083c2eu, c.r[3], static_cast<std::uint8_t>(c.r[6]));
    // 0x8c083c30: mov.l @(12,r15),r2
    c.r[2] = m.read32_at(0x8c083c30u, c.r[15] + 12u);
    // 0x8c083c32: add #2,r2
    c.r[2] += static_cast<std::uint32_t>(2);
    // 0x8c083c34: mov.l r2,@(12,r15)
    m.write32_at(0x8c083c34u, c.r[15] + 12u, c.r[2]);
    // 0x8c083c36: add #-2,r2
    c.r[2] += static_cast<std::uint32_t>((-2));
    // 0x8c083c38: mov.w @r2,r3
    c.r[3] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_at(0x8c083c38u, c.r[2]))));
    // 0x8c083c3a: mov.l r3,@r15
    m.write32_at(0x8c083c3au, c.r[15], c.r[3]);
    // 0x8c083c3c: mov.b @(7,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_at(0x8c083c3cu, c.r[15] + 7u))));
    // 0x8c083c3e: extu.b r0,r0
    c.r[0] = c.r[0] & 0xffu;
    // 0x8c083c40: cmp/eq #1,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(1);
    // 0x8c083c42: bt 0x8c083c4c
    c.cycles += 18;
    if (c.t) { c.cycles += 1; goto L_8c083c4c; }
L_8c083c44:
    // block 0x8c083c44 fp mode pr=? sz=?
    // 0x8c083c44: cmp/eq #2,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(2);
    // 0x8c083c46: bt 0x8c083c94
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c083c94; }
L_8c083c48:
    // block 0x8c083c48 fp mode pr=? sz=?
    // 0x8c083c48: bra 0x8c083cdc
    c.cycles += 2;
    {
        // 0x8c083c4a: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083c4c:
    // block 0x8c083c4c fp mode pr=? sz=?
    // 0x8c083c4c: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c4cu, c.r[15] + 8u);
    // 0x8c083c4e: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083c50: mov.l r3,@(40,r2)
    m.write32_at(0x8c083c50u, c.r[2] + 40u, c.r[3]);
    // 0x8c083c52: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c52u, c.r[15] + 8u);
    // 0x8c083c54: mov.l @r15,r3
    c.r[3] = m.read32_at(0x8c083c54u, c.r[15]);
    // 0x8c083c56: shll8 r3
    c.r[3] <<= 8;
    // 0x8c083c58: mov.l r3,@(24,r2)
    m.write32_at(0x8c083c58u, c.r[2] + 24u, c.r[3]);
    // 0x8c083c5a: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c5au, c.r[15] + 8u);
    // 0x8c083c5c: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083c5e: mov.l r3,@(32,r2)
    m.write32_at(0x8c083c5eu, c.r[2] + 32u, c.r[3]);
    // 0x8c083c60: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c60u, c.r[15] + 8u);
    // 0x8c083c62: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083c64: mov #64,r0
    c.r[0] = static_cast<std::uint32_t>(64);
    // 0x8c083c66: mov.l r3,@(r0,r2)
    m.write32_at(0x8c083c66u, c.r[2] + c.r[0], c.r[3]);
    // 0x8c083c68: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c68u, c.r[15] + 8u);
    // 0x8c083c6a: mov.l @(12,r15),r3
    c.r[3] = m.read32_at(0x8c083c6au, c.r[15] + 12u);
    // 0x8c083c6c: mov.w @r3,r1
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_at(0x8c083c6cu, c.r[3]))));
    // 0x8c083c6e: extu.w r1,r1
    c.r[1] = c.r[1] & 0xffffu;
    // 0x8c083c70: shll r1
    c.t = c.r[1] >> 31; c.r[1] <<= 1;
    // 0x8c083c72: mov.l r1,@(52,r2)
    m.write32_at(0x8c083c72u, c.r[2] + 52u, c.r[1]);
    // 0x8c083c74: mov.l @(8,r15),r3
    c.r[3] = m.read32_at(0x8c083c74u, c.r[15] + 8u);
    // 0x8c083c76: mov #2,r2
    c.r[2] = static_cast<std::uint32_t>(2);
    // 0x8c083c78: mov #48,r0
    c.r[0] = static_cast<std::uint32_t>(48);
    // 0x8c083c7a: mov.b r2,@(r0,r3)
    m.write8_at(0x8c083c7au, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    // 0x8c083c7c: mov.l @(8,r15),r3
    c.r[3] = m.read32_at(0x8c083c7cu, c.r[15] + 8u);
    // 0x8c083c7e: mov r3,r8
    c.r[8] = c.r[3];
    // 0x8c083c80: add #24,r8
    c.r[8] += static_cast<std::uint32_t>(24);
    // 0x8c083c82: mov.l @(8,r15),r5
    c.r[5] = m.read32_at(0x8c083c82u, c.r[15] + 8u);
    // 0x8c083c84: mov.l @(52,r5),r5
    c.r[5] = m.read32_at(0x8c083c84u, c.r[5] + 52u);
    // 0x8c083c86: mov.l @(8,r15),r4
    c.r[4] = m.read32_at(0x8c083c86u, c.r[15] + 8u);
    // 0x8c083c88: mov.l @(24,r4),r4
    c.r[4] = m.read32_at(0x8c083c88u, c.r[4] + 24u);
    // 0x8c083c8a: bsr 0x8c0840fa
    c.cycles += 33;
    {
        c.pr = 0x8c083c8eu;
        // 0x8c083c8c: nop (delay slot)
        /* nop */
        c.pc = 0x8c083c8au; call_guest_direct(c, m, 0x8c0840fau, &fn_8c0840fa);
    }
L_8c083c8e:;
    // 0x8c083c8e: mov.l r0,@r8
    m.write32_at(0x8c083c8eu, c.r[8], c.r[0]);
    // 0x8c083c90: bra 0x8c083cdc
    c.cycles += 3;
    {
        // 0x8c083c92: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083c94:
    // block 0x8c083c94 fp mode pr=? sz=?
    // 0x8c083c94: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c94u, c.r[15] + 8u);
    // 0x8c083c96: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083c98: mov.l r3,@(44,r2)
    m.write32_at(0x8c083c98u, c.r[2] + 44u, c.r[3]);
    // 0x8c083c9a: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083c9au, c.r[15] + 8u);
    // 0x8c083c9c: mov.l @r15,r3
    c.r[3] = m.read32_at(0x8c083c9cu, c.r[15]);
    // 0x8c083c9e: shll8 r3
    c.r[3] <<= 8;
    // 0x8c083ca0: mov.l r3,@(28,r2)
    m.write32_at(0x8c083ca0u, c.r[2] + 28u, c.r[3]);
    // 0x8c083ca2: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083ca2u, c.r[15] + 8u);
    // 0x8c083ca4: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083ca6: mov.l r3,@(36,r2)
    m.write32_at(0x8c083ca6u, c.r[2] + 36u, c.r[3]);
    // 0x8c083ca8: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083ca8u, c.r[15] + 8u);
    // 0x8c083caa: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c083cac: mov #68,r0
    c.r[0] = static_cast<std::uint32_t>(68);
    // 0x8c083cae: mov.l r3,@(r0,r2)
    m.write32_at(0x8c083caeu, c.r[2] + c.r[0], c.r[3]);
    // 0x8c083cb0: mov.l @(8,r15),r2
    c.r[2] = m.read32_at(0x8c083cb0u, c.r[15] + 8u);
    // 0x8c083cb2: mov.l @(12,r15),r3
    c.r[3] = m.read32_at(0x8c083cb2u, c.r[15] + 12u);
    // 0x8c083cb4: mov.w @r3,r1
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_at(0x8c083cb4u, c.r[3]))));
    // 0x8c083cb6: extu.w r1,r1
    c.r[1] = c.r[1] & 0xffffu;
    // 0x8c083cb8: shll r1
    c.t = c.r[1] >> 31; c.r[1] <<= 1;
    // 0x8c083cba: mov.l r1,@(56,r2)
    m.write32_at(0x8c083cbau, c.r[2] + 56u, c.r[1]);
    // 0x8c083cbc: mov.l @(8,r15),r3
    c.r[3] = m.read32_at(0x8c083cbcu, c.r[15] + 8u);
    // 0x8c083cbe: mov #2,r2
    c.r[2] = static_cast<std::uint32_t>(2);
    // 0x8c083cc0: mov #49,r0
    c.r[0] = static_cast<std::uint32_t>(49);
    // 0x8c083cc2: mov.b r2,@(r0,r3)
    m.write8_at(0x8c083cc2u, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    // 0x8c083cc4: mov.l @(8,r15),r3
    c.r[3] = m.read32_at(0x8c083cc4u, c.r[15] + 8u);
    // 0x8c083cc6: mov r3,r8
    c.r[8] = c.r[3];
    // 0x8c083cc8: add #28,r8
    c.r[8] += static_cast<std::uint32_t>(28);
    // 0x8c083cca: mov.l @(8,r15),r5
    c.r[5] = m.read32_at(0x8c083ccau, c.r[15] + 8u);
    // 0x8c083ccc: mov.l @(56,r5),r5
    c.r[5] = m.read32_at(0x8c083cccu, c.r[5] + 56u);
    // 0x8c083cce: mov.l @(8,r15),r4
    c.r[4] = m.read32_at(0x8c083cceu, c.r[15] + 8u);
    // 0x8c083cd0: mov.l @(28,r4),r4
    c.r[4] = m.read32_at(0x8c083cd0u, c.r[4] + 28u);
    // 0x8c083cd2: bsr 0x8c0840fa
    c.cycles += 33;
    {
        c.pr = 0x8c083cd6u;
        // 0x8c083cd4: nop (delay slot)
        /* nop */
        c.pc = 0x8c083cd2u; call_guest_direct(c, m, 0x8c0840fau, &fn_8c0840fa);
    }
L_8c083cd6:;
    // 0x8c083cd6: mov.l r0,@r8
    m.write32_at(0x8c083cd6u, c.r[8], c.r[0]);
    // 0x8c083cd8: bra 0x8c083cdc
    c.cycles += 3;
    {
        // 0x8c083cda: nop (delay slot)
        /* nop */
        goto L_8c083cdc;
    }
L_8c083cdc:
    // block 0x8c083cdc fp mode pr=? sz=?
    // 0x8c083cdc: mov #4,r0
    c.r[0] = static_cast<std::uint32_t>(4);
    // 0x8c083cde: add #16,r15
    c.r[15] += static_cast<std::uint32_t>(16);
    // 0x8c083ce0: lds.l @r15+,pr
    c.pr = m.read32_at(0x8c083ce0u, c.r[15]); c.r[15] += 4;
    // 0x8c083ce2: mov.l @r15+,r8
    c.r[8] = m.read32_at(0x8c083ce2u, c.r[15]); c.r[15] += 4;
    // 0x8c083ce4: rts
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c083ce6: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
void fn_8c083c20(Ctx& c, Memory& m) { fn_8c083c20__resume(c, m, 0); }
}
