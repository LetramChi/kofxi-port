// Original emitted function, body unchanged.
// Source SHA256: 9493d76869cbd8eef65fe5f8f57e4fbf2df5581f31e3f06b4332aa1c877d3da4
namespace aux_fpu_original {
using dream::sh4::Ctx;using dream::Memory;using namespace dream::sh4;
static void fn_8c084c2e__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = resume_pc ? resume_pc : 0x8c084c2eu; deliver_irq(c, m); }
    if (resume_pc) {
        switch (resume_pc) {
            case 0x8c084c2eu: goto L_8c084c2e;
            case 0x8c084c42u: goto L_8c084c42;
            case 0x8c084c46u: goto L_8c084c46;
            case 0x8c084c4au: goto L_8c084c4a;
            case 0x8c084c60u: goto L_8c084c60;
            case 0x8c084c78u: goto L_8c084c78;
            default: resume_miss(c, m, resume_pc); return;
        }
    }
L_8c084c2e:
    // block 0x8c084c2e fp mode pr=? sz=?
    // 0x8c084c2e: add #-12,r15
    c.r[15] += static_cast<std::uint32_t>((-12));
    // 0x8c084c30: mov.l r4,@(8,r15)
    m.write32_at(0x8c084c30u, c.r[15] + 8u, c.r[4]);
    // 0x8c084c32: mov.l r5,@(4,r15)
    m.write32_at(0x8c084c32u, c.r[15] + 4u, c.r[5]);
    // 0x8c084c34: mov r15,r3
    c.r[3] = c.r[15];
    // 0x8c084c36: add #3,r3
    c.r[3] += static_cast<std::uint32_t>(3);
    // 0x8c084c38: mov.b r6,@r3
    m.write8_at(0x8c084c38u, c.r[3], static_cast<std::uint8_t>(c.r[6]));
    // 0x8c084c3a: mov.b @(3,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_at(0x8c084c3au, c.r[15] + 3u))));
    // 0x8c084c3c: extu.b r0,r0
    c.r[0] = c.r[0] & 0xffu;
    // 0x8c084c3e: cmp/eq #1,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(1);
    // 0x8c084c40: bt 0x8c084c4a
    c.cycles += 10;
    if (c.t) { c.cycles += 1; goto L_8c084c4a; }
L_8c084c42:
    // block 0x8c084c42 fp mode pr=? sz=?
    // 0x8c084c42: cmp/eq #2,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(2);
    // 0x8c084c44: bt 0x8c084c60
    c.cycles += 2;
    if (c.t) { c.cycles += 1; goto L_8c084c60; }
L_8c084c46:
    // block 0x8c084c46 fp mode pr=? sz=?
    // 0x8c084c46: bra 0x8c084c78
    c.cycles += 2;
    {
        // 0x8c084c48: nop (delay slot)
        /* nop */
        goto L_8c084c78;
    }
L_8c084c4a:
    // block 0x8c084c4a fp mode pr=? sz=?
    // 0x8c084c4a: mov.l @(4,r15),r3
    c.r[3] = m.read32_at(0x8c084c4au, c.r[15] + 4u);
    // 0x8c084c4c: fldi1 fr3
    c.fr[3] = 1.0f;
    // 0x8c084c4e: fmov fr3,@r3
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[3], fmov_pair_store(c, 3)); } else { m.write32_at(0x8c084c4eu, c.r[3], f2u(c.fr[3])); }
    // 0x8c084c50: mov.l @(4,r15),r3
    c.r[3] = m.read32_at(0x8c084c50u, c.r[15] + 4u);
    // 0x8c084c52: mov #0,r2
    c.r[2] = static_cast<std::uint32_t>(0);
    // 0x8c084c54: mov.l r2,@(8,r3)
    m.write32_at(0x8c084c54u, c.r[3] + 8u, c.r[2]);
    // 0x8c084c56: mov.l @(4,r15),r3
    c.r[3] = m.read32_at(0x8c084c56u, c.r[15] + 4u);
    // 0x8c084c58: mov #0,r2
    c.r[2] = static_cast<std::uint32_t>(0);
    // 0x8c084c5a: mov.l r2,@(16,r3)
    m.write32_at(0x8c084c5au, c.r[3] + 16u, c.r[2]);
    // 0x8c084c5c: bra 0x8c084c78
    c.cycles += 11;
    {
        // 0x8c084c5e: nop (delay slot)
        /* nop */
        goto L_8c084c78;
    }
L_8c084c60:
    // block 0x8c084c60 fp mode pr=? sz=?
    // 0x8c084c60: mov.l @(4,r15),r1
    c.r[1] = m.read32_at(0x8c084c60u, c.r[15] + 4u);
    // 0x8c084c62: fldi1 fr3
    c.fr[3] = 1.0f;
    // 0x8c084c64: mov #4,r0
    c.r[0] = static_cast<std::uint32_t>(4);
    // 0x8c084c66: fmov fr3,@(r0,r1)
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[1] + c.r[0], fmov_pair_store(c, 3)); } else { m.write32_at(0x8c084c66u, c.r[1] + c.r[0], f2u(c.fr[3])); }
    // 0x8c084c68: mov.l @(4,r15),r3
    c.r[3] = m.read32_at(0x8c084c68u, c.r[15] + 4u);
    // 0x8c084c6a: mov #0,r2
    c.r[2] = static_cast<std::uint32_t>(0);
    // 0x8c084c6c: mov.l r2,@(12,r3)
    m.write32_at(0x8c084c6cu, c.r[3] + 12u, c.r[2]);
    // 0x8c084c6e: mov.l @(4,r15),r3
    c.r[3] = m.read32_at(0x8c084c6eu, c.r[15] + 4u);
    // 0x8c084c70: mov #0,r2
    c.r[2] = static_cast<std::uint32_t>(0);
    // 0x8c084c72: mov.l r2,@(20,r3)
    m.write32_at(0x8c084c72u, c.r[3] + 20u, c.r[2]);
    // 0x8c084c74: bra 0x8c084c78
    c.cycles += 12;
    {
        // 0x8c084c76: nop (delay slot)
        /* nop */
        goto L_8c084c78;
    }
L_8c084c78:
    // block 0x8c084c78 fp mode pr=? sz=?
    // 0x8c084c78: mov #0,r0
    c.r[0] = static_cast<std::uint32_t>(0);
    // 0x8c084c7a: add #12,r15
    c.r[15] += static_cast<std::uint32_t>(12);
    // 0x8c084c7c: rts
    c.cycles += 4;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c084c7e: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
void fn_8c084c2e(Ctx& c, Memory& m) { fn_8c084c2e__resume(c, m, 0); }
}
