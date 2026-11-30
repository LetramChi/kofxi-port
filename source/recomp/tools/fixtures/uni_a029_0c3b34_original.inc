// Generated unchanged emitted reference. Source SHA256: d7f2ef6e28b464dde67a1030c204977bffdad175243085bb32c2453a1f5094cd
namespace resource_original {
using dream::sh4::Ctx; using dream::Memory; using namespace dream::sh4;
static void fn_8c0c3b34__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {
    [[maybe_unused]] const std::uint32_t entry_pr = c.pr;
    if (c.cycles >= c.next_event) { c.pc = resume_pc ? resume_pc : 0x8c0c3b34u; deliver_irq(c, m); }
    if (resume_pc) {
        switch (resume_pc) {
            case 0x8c0c3b34u: goto L_8c0c3b34;
            case 0x8c0c3b52u: goto L_8c0c3b52;
            case 0x8c0c3b5au: goto L_8c0c3b5a;
            case 0x8c0c3b5eu: goto L_8c0c3b5e;
            case 0x8c0c3b68u: goto L_8c0c3b68;
            case 0x8c0c3b70u: goto L_8c0c3b70;
            case 0x8c0c3b74u: goto L_8c0c3b74;
            case 0x8c0c3b80u: goto L_8c0c3b80;
            case 0x8c0c3b88u: goto L_8c0c3b88;
            case 0x8c0c3b8cu: goto L_8c0c3b8c;
            case 0x8c0c3b96u: goto L_8c0c3b96;
            case 0x8c0c3b9eu: goto L_8c0c3b9e;
            case 0x8c0c3ba2u: goto L_8c0c3ba2;
            case 0x8c0c3bc2u: goto L_8c0c3bc2;
            case 0x8c0c3bceu: goto L_8c0c3bce;
            case 0x8c0c3becu: goto L_8c0c3bec;
            case 0x8c0c3bf0u: goto L_8c0c3bf0;
            case 0x8c0c3c00u: goto L_8c0c3c00;
            case 0x8c0c3c24u: goto L_8c0c3c24;
            case 0x8c0c3c60u: goto L_8c0c3c60;
            case 0x8c0c3d10u: goto L_8c0c3d10;
            case 0x8c0c3d1cu: goto L_8c0c3d1c;
            case 0x8c0c3d28u: goto L_8c0c3d28;
            case 0x8c0c3d46u: goto L_8c0c3d46;
            case 0x8c0c3d4au: goto L_8c0c3d4a;
            case 0x8c0c3d5au: goto L_8c0c3d5a;
            case 0x8c0c3d80u: goto L_8c0c3d80;
            case 0x8c0c3dbeu: goto L_8c0c3dbe;
            case 0x8c0c3e6cu: goto L_8c0c3e6c;
            case 0x8c0c3e80u: goto L_8c0c3e80;
            case 0x8c0c3e94u: goto L_8c0c3e94;
            case 0x8c0c3ea0u: goto L_8c0c3ea0;
            case 0x8c0c3eb4u: goto L_8c0c3eb4;
            case 0x8c0c3bbeu: goto L_8c0c3bbe;
            case 0x8c0c3be2u: goto L_8c0c3be2;
            case 0x8c0c3c0eu: goto L_8c0c3c0e;
            case 0x8c0c3c34u: goto L_8c0c3c34;
            case 0x8c0c3c44u: goto L_8c0c3c44;
            case 0x8c0c3d16u: goto L_8c0c3d16;
            case 0x8c0c3d3cu: goto L_8c0c3d3c;
            case 0x8c0c3d68u: goto L_8c0c3d68;
            case 0x8c0c3d90u: goto L_8c0c3d90;
            case 0x8c0c3da0u: goto L_8c0c3da0;
            case 0x8c0c3e72u: goto L_8c0c3e72;
            case 0x8c0c3e7cu: goto L_8c0c3e7c;
            case 0x8c0c3e88u: goto L_8c0c3e88;
            case 0x8c0c3ec4u: goto L_8c0c3ec4;
            case 0x8c0c3ed4u: goto L_8c0c3ed4;
            default: resume_miss(c, m, resume_pc); return;
        }
    }
L_8c0c3b34:
    // block 0x8c0c3b34 fp mode pr=? sz=?
    // 0x8c0c3b34: mov.l r8,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3b34u, c.r[15], c.r[8]);
    // 0x8c0c3b36: sts.l pr,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3b36u, c.r[15], c.pr);
    // 0x8c0c3b38: add #-44,r15
    c.r[15] += static_cast<std::uint32_t>((-44));
    // 0x8c0c3b3a: mov r15,r3
    c.r[3] = c.r[15];
    // 0x8c0c3b3c: add #43,r3
    c.r[3] += static_cast<std::uint32_t>(43);
    // 0x8c0c3b3e: mov.b r4,@r3
    m.write8_at(0x8c0c3b3eu, c.r[3], static_cast<std::uint8_t>(c.r[4]));
    // 0x8c0c3b40: mov.l r5,@(36,r15)
    m.write32_at(0x8c0c3b40u, c.r[15] + 36u, c.r[5]);
    // 0x8c0c3b42: mov.l r6,@(32,r15)
    m.write32_at(0x8c0c3b42u, c.r[15] + 32u, c.r[6]);
    // 0x8c0c3b44: mov.l @(36,r15),r2
    c.r[2] = m.read32_fast(c.r[15] + 36u);
    // 0x8c0c3b46: mov.l @(16,r2),r3
    c.r[3] = m.read32_fast(c.r[2] + 16u);
    // 0x8c0c3b48: mov.l r3,@(20,r15)
    m.write32_at(0x8c0c3b48u, c.r[15] + 20u, c.r[3]);
    // 0x8c0c3b4a: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b4c: add #2,r0
    c.r[0] += static_cast<std::uint32_t>(2);
    // 0x8c0c3b4e: tst #3,r0
    c.t = (c.r[0] & 3u) == 0;
    // 0x8c0c3b50: bt 0x8c0c3b5a
    c.cycles += 15;
    if (c.t) { c.cycles += 1; goto L_8c0c3b5a; }
L_8c0c3b52:
    // block 0x8c0c3b52 fp mode pr=? sz=?
    // 0x8c0c3b52: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b54: add #4,r0
    c.r[0] += static_cast<std::uint32_t>(4);
    // 0x8c0c3b56: bra 0x8c0c3b5e
    c.cycles += 4;
    {
        // 0x8c0c3b58: nop (delay slot)
        /* nop */
        goto L_8c0c3b5e;
    }
L_8c0c3b5a:
    // block 0x8c0c3b5a fp mode pr=? sz=?
    // 0x8c0c3b5a: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b5c: add #2,r0
    c.r[0] += static_cast<std::uint32_t>(2);
    c.cycles += 2;
L_8c0c3b5e:
    // block 0x8c0c3b5e fp mode pr=? sz=?
    // 0x8c0c3b5e: mov.l r0,@(32,r15)
    m.write32_at(0x8c0c3b5eu, c.r[15] + 32u, c.r[0]);
    // 0x8c0c3b60: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b62: add #-2,r0
    c.r[0] += static_cast<std::uint32_t>((-2));
    // 0x8c0c3b64: tst #3,r0
    c.t = (c.r[0] & 3u) == 0;
    // 0x8c0c3b66: bt 0x8c0c3b70
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c0c3b70; }
L_8c0c3b68:
    // block 0x8c0c3b68 fp mode pr=? sz=?
    // 0x8c0c3b68: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b6a: add #-4,r0
    c.r[0] += static_cast<std::uint32_t>((-4));
    // 0x8c0c3b6c: bra 0x8c0c3b74
    c.cycles += 4;
    {
        // 0x8c0c3b6e: nop (delay slot)
        /* nop */
        goto L_8c0c3b74;
    }
L_8c0c3b70:
    // block 0x8c0c3b70 fp mode pr=? sz=?
    // 0x8c0c3b70: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b72: add #-2,r0
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.cycles += 2;
L_8c0c3b74:
    // block 0x8c0c3b74 fp mode pr=? sz=?
    // 0x8c0c3b74: mov.w @r0,r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[0]))));
    // 0x8c0c3b76: mov.w r0,@(10,r15)
    m.write16_at(0x8c0c3b76u, c.r[15] + 10u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3b78: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b7a: add #2,r0
    c.r[0] += static_cast<std::uint32_t>(2);
    // 0x8c0c3b7c: tst #3,r0
    c.t = (c.r[0] & 3u) == 0;
    // 0x8c0c3b7e: bt 0x8c0c3b88
    c.cycles += 6;
    if (c.t) { c.cycles += 1; goto L_8c0c3b88; }
L_8c0c3b80:
    // block 0x8c0c3b80 fp mode pr=? sz=?
    // 0x8c0c3b80: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b82: add #4,r0
    c.r[0] += static_cast<std::uint32_t>(4);
    // 0x8c0c3b84: bra 0x8c0c3b8c
    c.cycles += 4;
    {
        // 0x8c0c3b86: nop (delay slot)
        /* nop */
        goto L_8c0c3b8c;
    }
L_8c0c3b88:
    // block 0x8c0c3b88 fp mode pr=? sz=?
    // 0x8c0c3b88: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b8a: add #2,r0
    c.r[0] += static_cast<std::uint32_t>(2);
    c.cycles += 2;
L_8c0c3b8c:
    // block 0x8c0c3b8c fp mode pr=? sz=?
    // 0x8c0c3b8c: mov.l r0,@(32,r15)
    m.write32_at(0x8c0c3b8cu, c.r[15] + 32u, c.r[0]);
    // 0x8c0c3b8e: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b90: add #-2,r0
    c.r[0] += static_cast<std::uint32_t>((-2));
    // 0x8c0c3b92: tst #3,r0
    c.t = (c.r[0] & 3u) == 0;
    // 0x8c0c3b94: bt 0x8c0c3b9e
    c.cycles += 5;
    if (c.t) { c.cycles += 1; goto L_8c0c3b9e; }
L_8c0c3b96:
    // block 0x8c0c3b96 fp mode pr=? sz=?
    // 0x8c0c3b96: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3b98: add #-4,r0
    c.r[0] += static_cast<std::uint32_t>((-4));
    // 0x8c0c3b9a: bra 0x8c0c3ba2
    c.cycles += 4;
    {
        // 0x8c0c3b9c: nop (delay slot)
        /* nop */
        goto L_8c0c3ba2;
    }
L_8c0c3b9e:
    // block 0x8c0c3b9e fp mode pr=? sz=?
    // 0x8c0c3b9e: mov.l @(32,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 32u);
    // 0x8c0c3ba0: add #-2,r0
    c.r[0] += static_cast<std::uint32_t>((-2));
    c.cycles += 2;
L_8c0c3ba2:
    // block 0x8c0c3ba2 fp mode pr=? sz=?
    // 0x8c0c3ba2: mov.w @r0,r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[0]))));
    // 0x8c0c3ba4: mov.w r0,@(8,r15)
    m.write16_at(0x8c0c3ba4u, c.r[15] + 8u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3ba6: mov.w @(10,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 10u))));
    // 0x8c0c3ba8: mov.w r0,@(6,r15)
    m.write16_at(0x8c0c3ba8u, c.r[15] + 6u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3baa: mov.w @(8,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 8u))));
    // 0x8c0c3bac: mov.w r0,@(4,r15)
    m.write16_at(0x8c0c3bacu, c.r[15] + 4u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3bae: mov r15,r6
    c.r[6] = c.r[15];
    // 0x8c0c3bb0: add #8,r6
    c.r[6] += static_cast<std::uint32_t>(8);
    // 0x8c0c3bb2: mov r15,r5
    c.r[5] = c.r[15];
    // 0x8c0c3bb4: add #10,r5
    c.r[5] += static_cast<std::uint32_t>(10);
    // 0x8c0c3bb6: mov.l @(20,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3bb8: mov.l 0x8c0c3c14,r3
    c.r[3] = 0x8c0bf2b8u;
    // 0x8c0c3bba: jsr @r3
    c.cycles += 14;
    {
        c.pr = 0x8c0c3bbeu;
        // 0x8c0c3bbc: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3bbau; call_guest_direct(c, m, 0x8c0bf2b8u, &fn_8c0bf2b8);
    }
L_8c0c3bbe:;
    // 0x8c0c3bbe: tst r0,r0
    c.t = (c.r[0] & c.r[0]) == 0;
    // 0x8c0c3bc0: bf 0x8c0c3bce
    c.cycles += 2;
    if (!c.t) { c.cycles += 1; goto L_8c0c3bce; }
L_8c0c3bc2:
    // block 0x8c0c3bc2 fp mode pr=? sz=?
    // 0x8c0c3bc2: mov #0,r0
    c.r[0] = static_cast<std::uint32_t>(0);
    // 0x8c0c3bc4: add #44,r15
    c.r[15] += static_cast<std::uint32_t>(44);
    // 0x8c0c3bc6: lds.l @r15+,pr
    c.pr = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3bc8: mov.l @r15+,r8
    c.r[8] = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3bca: rts
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c0c3bcc: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0c3bce:
    // block 0x8c0c3bce fp mode pr=? sz=?
    // 0x8c0c3bce: mov #0,r3
    c.r[3] = static_cast<std::uint32_t>(0);
    // 0x8c0c3bd0: mov.l r3,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3bd0u, c.r[15], c.r[3]);
    // 0x8c0c3bd2: mov.l r3,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3bd2u, c.r[15], c.r[3]);
    // 0x8c0c3bd4: mov r3,r7
    c.r[7] = c.r[3];
    // 0x8c0c3bd6: mov.l 0x8c0c3c18,r6
    c.r[6] = 0x8c0c6056u;
    // 0x8c0c3bd8: mov r3,r5
    c.r[5] = c.r[3];
    // 0x8c0c3bda: mov.l @(44,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 44u);
    // 0x8c0c3bdc: mov.l 0x8c0c3c1c,r2
    c.r[2] = 0x8c0b16d4u;
    // 0x8c0c3bde: jsr @r2
    c.cycles += 10;
    {
        c.pr = 0x8c0c3be2u;
        // 0x8c0c3be0: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3bdeu; call_guest_direct(c, m, 0x8c0b16d4u, &fn_8c0b16d4);
    }
L_8c0c3be2:;
    // 0x8c0c3be2: add #8,r15
    c.r[15] += static_cast<std::uint32_t>(8);
    // 0x8c0c3be4: mov.l r0,@(28,r15)
    m.write32_at(0x8c0c3be4u, c.r[15] + 28u, c.r[0]);
    // 0x8c0c3be6: mov.l @(28,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 28u);
    // 0x8c0c3be8: tst r3,r3
    c.t = (c.r[3] & c.r[3]) == 0;
    // 0x8c0c3bea: bf 0x8c0c3bf0
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c0c3bf0; }
L_8c0c3bec:
    // block 0x8c0c3bec fp mode pr=? sz=?
    // 0x8c0c3bec: bra 0x8c0c3d1c
    c.cycles += 2;
    {
        // 0x8c0c3bee: nop (delay slot)
        /* nop */
        goto L_8c0c3d1c;
    }
L_8c0c3bf0:
    // block 0x8c0c3bf0 fp mode pr=? sz=?
    // 0x8c0c3bf0: mov.l @(28,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 28u);
    // 0x8c0c3bf2: mov.l @(16,r3),r2
    c.r[2] = m.read32_fast(c.r[3] + 16u);
    // 0x8c0c3bf4: mov.l r2,@(12,r15)
    m.write32_at(0x8c0c3bf4u, c.r[15] + 12u, c.r[2]);
    // 0x8c0c3bf6: mov #43,r0
    c.r[0] = static_cast<std::uint32_t>(43);
    // 0x8c0c3bf8: mov.b @(r0,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15] + c.r[0]))));
    // 0x8c0c3bfa: extu.b r0,r0
    c.r[0] = c.r[0] & 0xffu;
    // 0x8c0c3bfc: cmp/eq #74,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(74);
    // 0x8c0c3bfe: bf 0x8c0c3c24
    c.cycles += 8;
    if (!c.t) { c.cycles += 1; goto L_8c0c3c24; }
L_8c0c3c00:
    // block 0x8c0c3c00 fp mode pr=? sz=?
    // 0x8c0c3c00: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c02: mov.w 0x8c0c3c12,r3
    c.r[3] = static_cast<std::uint32_t>(616);
    // 0x8c0c3c04: add r3,r5
    c.r[5] += c.r[3];
    // 0x8c0c3c06: mov #67,r4
    c.r[4] = static_cast<std::uint32_t>(67);
    // 0x8c0c3c08: mov.l 0x8c0c3c20,r2
    c.r[2] = 0x8c0825e4u;
    // 0x8c0c3c0a: jsr @r2
    c.cycles += 7;
    {
        c.pr = 0x8c0c3c0eu;
        // 0x8c0c3c0c: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3c0au; call_guest_direct(c, m, 0x8c0825e4u, &fn_8c0825e4);
    }
L_8c0c3c0e:;
    // 0x8c0c3c0e: bra 0x8c0c3c60
    c.cycles += 2;
    {
        // 0x8c0c3c10: nop (delay slot)
        /* nop */
        goto L_8c0c3c60;
    }
L_8c0c3c24:
    // block 0x8c0c3c24 fp mode pr=? sz=?
    // 0x8c0c3c24: mov.l @(12,r15),r2
    c.r[2] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c26: mov #49,r3
    c.r[3] = static_cast<std::uint32_t>(49);
    // 0x8c0c3c28: mov.w 0x8c0c3cdc,r0
    c.r[0] = static_cast<std::uint32_t>(234);
    // 0x8c0c3c2a: mov.w r3,@(r0,r2)
    m.write16_at(0x8c0c3c2au, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[3]));
    // 0x8c0c3c2c: mov #49,r4
    c.r[4] = static_cast<std::uint32_t>(49);
    // 0x8c0c3c2e: mov.l 0x8c0c3cf0,r3
    c.r[3] = 0x8c0bca62u;
    // 0x8c0c3c30: jsr @r3
    c.cycles += 8;
    {
        c.pr = 0x8c0c3c34u;
        // 0x8c0c3c32: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3c30u; call_guest_direct(c, m, 0x8c0bca62u, &fn_8c0bca62);
    }
L_8c0c3c34:;
    // 0x8c0c3c34: mov r0,r6
    c.r[6] = c.r[0];
    // 0x8c0c3c36: mov.l 0x8c0c3cf4,r5
    c.r[5] = 0x8c12afecu;
    // 0x8c0c3c38: mov.l @(12,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c3a: mov.w 0x8c0c3cde,r3
    c.r[3] = static_cast<std::uint32_t>(156);
    // 0x8c0c3c3c: add r3,r4
    c.r[4] += c.r[3];
    // 0x8c0c3c3e: mov.l 0x8c0c3cf8,r2
    c.r[2] = 0x8c0939b0u;
    // 0x8c0c3c40: jsr @r2
    c.cycles += 8;
    {
        c.pr = 0x8c0c3c44u;
        // 0x8c0c3c42: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3c40u; call_guest_direct(c, m, 0x8c0939b0u, &fn_8c0939b0);
    }
L_8c0c3c44:;
    // 0x8c0c3c44: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c46: mov.w 0x8c0c3ce0,r3
    c.r[3] = static_cast<std::uint32_t>(616);
    // 0x8c0c3c48: add r3,r5
    c.r[5] += c.r[3];
    // 0x8c0c3c4a: mov #43,r0
    c.r[0] = static_cast<std::uint32_t>(43);
    // 0x8c0c3c4c: mov.b @(r0,r15),r4
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15] + c.r[0]))));
    // 0x8c0c3c4e: extu.b r4,r4
    c.r[4] = c.r[4] & 0xffu;
    // 0x8c0c3c50: mov.l 0x8c0c3cfc,r2
    c.r[2] = 0x0000ffc6u;
    // 0x8c0c3c52: add r2,r4
    c.r[4] += c.r[2];
    // 0x8c0c3c54: mov r4,r1
    c.r[1] = c.r[4];
    // 0x8c0c3c56: shll r4
    c.t = c.r[4] >> 31; c.r[4] <<= 1;
    // 0x8c0c3c58: add r1,r4
    c.r[4] += c.r[1];
    // 0x8c0c3c5a: mov.l 0x8c0c3d00,r1
    c.r[1] = 0x8c0825e4u;
    // 0x8c0c3c5c: jsr @r1
    c.cycles += 14;
    {
        c.pr = 0x8c0c3c60u;
        // 0x8c0c3c5e: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3c5cu; call_guest_direct(c, m, 0x8c0825e4u, &fn_8c0825e4);
    }
L_8c0c3c60:
    // block 0x8c0c3c60 fp mode pr=? sz=?
    // 0x8c0c3c60: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c62: mov.l 0x8c0c3d04,r2
    c.r[2] = 0x8c12cac5u;
    // 0x8c0c3c64: mov.w 0x8c0c3ce2,r0
    c.r[0] = static_cast<std::uint32_t>(1512);
    // 0x8c0c3c66: mov.l r2,@(r0,r3)
    m.write32_at(0x8c0c3c66u, c.r[3] + c.r[0], c.r[2]);
    // 0x8c0c3c68: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c6a: mov.l @(20,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3c6c: mov.w 0x8c0c3ce4,r1
    c.r[1] = static_cast<std::uint32_t>(220);
    // 0x8c0c3c6e: mov.l @(r0,r1),r0
    c.r[0] = m.read32_fast(c.r[1] + c.r[0]);
    // 0x8c0c3c70: and #63,r0
    c.r[0] &= 63u;
    // 0x8c0c3c72: mov.w 0x8c0c3ce4,r2
    c.r[2] = static_cast<std::uint32_t>(220);
    // 0x8c0c3c74: add r3,r2
    c.r[2] += c.r[3];
    // 0x8c0c3c76: mov.l r0,@r2
    m.write32_at(0x8c0c3c76u, c.r[2], c.r[0]);
    // 0x8c0c3c78: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c7a: mov.w 0x8c0c3ce4,r0
    c.r[0] = static_cast<std::uint32_t>(220);
    // 0x8c0c3c7c: mov.l 0x8c0c3d08,r2
    c.r[2] = 0x00010000u;
    // 0x8c0c3c7e: mov.l @(r0,r3),r1
    c.r[1] = m.read32_fast(c.r[3] + c.r[0]);
    // 0x8c0c3c80: or r2,r1
    c.r[1] |= c.r[2];
    // 0x8c0c3c82: mov.l r1,@(r0,r3)
    m.write32_at(0x8c0c3c82u, c.r[3] + c.r[0], c.r[1]);
    // 0x8c0c3c84: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c86: mov.w 0x8c0c3ce6,r0
    c.r[0] = static_cast<std::uint32_t>(140);
    // 0x8c0c3c88: mov.w 0x8c0c3ce8,r1
    c.r[1] = static_cast<std::uint32_t>(253);
    // 0x8c0c3c8a: mov.b @(r0,r3),r2
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[3] + c.r[0]))));
    // 0x8c0c3c8c: and r1,r2
    c.r[2] &= c.r[1];
    // 0x8c0c3c8e: mov.b r2,@(r0,r3)
    m.write8_at(0x8c0c3c8eu, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    // 0x8c0c3c90: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3c92: mov.w 0x8c0c3ce6,r0
    c.r[0] = static_cast<std::uint32_t>(140);
    // 0x8c0c3c94: add r0,r3
    c.r[3] += c.r[0];
    // 0x8c0c3c96: mov.l @(20,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3c98: mov.w 0x8c0c3ce6,r2
    c.r[2] = static_cast<std::uint32_t>(140);
    // 0x8c0c3c9a: mov.b @(r0,r2),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[2] + c.r[0]))));
    // 0x8c0c3c9c: and #2,r0
    c.r[0] &= 2u;
    // 0x8c0c3c9e: mov.b @r3,r1
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[3]))));
    // 0x8c0c3ca0: or r0,r1
    c.r[1] |= c.r[0];
    // 0x8c0c3ca2: mov.b r1,@r3
    m.write8_at(0x8c0c3ca2u, c.r[3], static_cast<std::uint8_t>(c.r[1]));
    // 0x8c0c3ca4: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3ca6: mov.l 0x8c0c3d0c,r1
    c.r[1] = 0x0000ffffu;
    // 0x8c0c3ca8: mov.w 0x8c0c3cea,r0
    c.r[0] = static_cast<std::uint32_t>(242);
    // 0x8c0c3caa: mov.w r1,@(r0,r3)
    m.write16_at(0x8c0c3caau, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    // 0x8c0c3cac: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cae: mov #0,r1
    c.r[1] = static_cast<std::uint32_t>(0);
    // 0x8c0c3cb0: mov.w 0x8c0c3cec,r0
    c.r[0] = static_cast<std::uint32_t>(1504);
    // 0x8c0c3cb2: mov.w r1,@(r0,r3)
    m.write16_at(0x8c0c3cb2u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    // 0x8c0c3cb4: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cb6: mov.w @(10,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 10u))));
    // 0x8c0c3cb8: mov.w r0,@r3
    m.write16_at(0x8c0c3cb8u, c.r[3], static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3cba: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cbc: mov.w @(8,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 8u))));
    // 0x8c0c3cbe: mov.w r0,@(2,r3)
    m.write16_at(0x8c0c3cbeu, c.r[3] + 2u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3cc0: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cc2: mov #10,r0
    c.r[0] = static_cast<std::uint32_t>(10);
    // 0x8c0c3cc4: mov.b r0,@(8,r3)
    m.write8_at(0x8c0c3cc4u, c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    // 0x8c0c3cc6: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cc8: mov r3,r8
    c.r[8] = c.r[3];
    // 0x8c0c3cca: add #4,r8
    c.r[8] += static_cast<std::uint32_t>(4);
    // 0x8c0c3ccc: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cce: mov.b @(8,r5),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[5] + 8u))));
    // 0x8c0c3cd0: mov r0,r5
    c.r[5] = c.r[0];
    // 0x8c0c3cd2: mov.l @(12,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3cd4: mov.w 0x8c0c3ce4,r0
    c.r[0] = static_cast<std::uint32_t>(220);
    // 0x8c0c3cd6: mov.l @(r0,r4),r4
    c.r[4] = m.read32_fast(c.r[4] + c.r[0]);
    // 0x8c0c3cd8: bra 0x8c0c3d10
    c.cycles += 62;
    {
        // 0x8c0c3cda: nop (delay slot)
        /* nop */
        goto L_8c0c3d10;
    }
L_8c0c3d10:
    // block 0x8c0c3d10 fp mode pr=? sz=?
    // 0x8c0c3d10: mov.l 0x8c0c3d70,r3
    c.r[3] = 0x8c08d170u;
    // 0x8c0c3d12: jsr @r3
    c.cycles += 3;
    {
        c.pr = 0x8c0c3d16u;
        // 0x8c0c3d14: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3d12u; call_guest_direct(c, m, 0x8c08d170u, &fn_8c08d170);
    }
L_8c0c3d16:;
    // 0x8c0c3d16: fmov fr0,@r8
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c0c3d16u, c.r[8], f2u(c.fr[0])); }
    // 0x8c0c3d18: bra 0x8c0c3d28
    c.cycles += 3;
    {
        // 0x8c0c3d1a: nop (delay slot)
        /* nop */
        goto L_8c0c3d28;
    }
L_8c0c3d1c:
    // block 0x8c0c3d1c fp mode pr=? sz=?
    // 0x8c0c3d1c: mov #0,r0
    c.r[0] = static_cast<std::uint32_t>(0);
    // 0x8c0c3d1e: add #44,r15
    c.r[15] += static_cast<std::uint32_t>(44);
    // 0x8c0c3d20: lds.l @r15+,pr
    c.pr = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3d22: mov.l @r15+,r8
    c.r[8] = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3d24: rts
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c0c3d26: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0c3d28:
    // block 0x8c0c3d28 fp mode pr=? sz=?
    // 0x8c0c3d28: mov #0,r2
    c.r[2] = static_cast<std::uint32_t>(0);
    // 0x8c0c3d2a: mov.l r2,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3d2au, c.r[15], c.r[2]);
    // 0x8c0c3d2c: mov.l r2,@-r15
    c.r[15] -= 4; m.write32_at(0x8c0c3d2cu, c.r[15], c.r[2]);
    // 0x8c0c3d2e: mov r2,r7
    c.r[7] = c.r[2];
    // 0x8c0c3d30: mov.l 0x8c0c3d74,r6
    c.r[6] = 0x8c0c6056u;
    // 0x8c0c3d32: mov r2,r5
    c.r[5] = c.r[2];
    // 0x8c0c3d34: mov.l @(44,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 44u);
    // 0x8c0c3d36: mov.l 0x8c0c3d78,r3
    c.r[3] = 0x8c0b16d4u;
    // 0x8c0c3d38: jsr @r3
    c.cycles += 10;
    {
        c.pr = 0x8c0c3d3cu;
        // 0x8c0c3d3a: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3d38u; call_guest_direct(c, m, 0x8c0b16d4u, &fn_8c0b16d4);
    }
L_8c0c3d3c:;
    // 0x8c0c3d3c: add #8,r15
    c.r[15] += static_cast<std::uint32_t>(8);
    // 0x8c0c3d3e: mov.l r0,@(24,r15)
    m.write32_at(0x8c0c3d3eu, c.r[15] + 24u, c.r[0]);
    // 0x8c0c3d40: mov.l @(24,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 24u);
    // 0x8c0c3d42: tst r3,r3
    c.t = (c.r[3] & c.r[3]) == 0;
    // 0x8c0c3d44: bf 0x8c0c3d4a
    c.cycles += 5;
    if (!c.t) { c.cycles += 1; goto L_8c0c3d4a; }
L_8c0c3d46:
    // block 0x8c0c3d46 fp mode pr=? sz=?
    // 0x8c0c3d46: bra 0x8c0c3e80
    c.cycles += 2;
    {
        // 0x8c0c3d48: nop (delay slot)
        /* nop */
        goto L_8c0c3e80;
    }
L_8c0c3d4a:
    // block 0x8c0c3d4a fp mode pr=? sz=?
    // 0x8c0c3d4a: mov.l @(24,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 24u);
    // 0x8c0c3d4c: mov.l @(16,r3),r2
    c.r[2] = m.read32_fast(c.r[3] + 16u);
    // 0x8c0c3d4e: mov.l r2,@(12,r15)
    m.write32_at(0x8c0c3d4eu, c.r[15] + 12u, c.r[2]);
    // 0x8c0c3d50: mov #43,r0
    c.r[0] = static_cast<std::uint32_t>(43);
    // 0x8c0c3d52: mov.b @(r0,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15] + c.r[0]))));
    // 0x8c0c3d54: extu.b r0,r0
    c.r[0] = c.r[0] & 0xffu;
    // 0x8c0c3d56: cmp/eq #74,r0
    c.t = c.r[0] == static_cast<std::uint32_t>(74);
    // 0x8c0c3d58: bf 0x8c0c3d80
    c.cycles += 8;
    if (!c.t) { c.cycles += 1; goto L_8c0c3d80; }
L_8c0c3d5a:
    // block 0x8c0c3d5a fp mode pr=? sz=?
    // 0x8c0c3d5a: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3d5c: mov.w 0x8c0c3d6c,r3
    c.r[3] = static_cast<std::uint32_t>(616);
    // 0x8c0c3d5e: add r3,r5
    c.r[5] += c.r[3];
    // 0x8c0c3d60: mov #68,r4
    c.r[4] = static_cast<std::uint32_t>(68);
    // 0x8c0c3d62: mov.l 0x8c0c3d7c,r2
    c.r[2] = 0x8c0825e4u;
    // 0x8c0c3d64: jsr @r2
    c.cycles += 7;
    {
        c.pr = 0x8c0c3d68u;
        // 0x8c0c3d66: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3d64u; call_guest_direct(c, m, 0x8c0825e4u, &fn_8c0825e4);
    }
L_8c0c3d68:;
    // 0x8c0c3d68: bra 0x8c0c3dbe
    c.cycles += 2;
    {
        // 0x8c0c3d6a: nop (delay slot)
        /* nop */
        goto L_8c0c3dbe;
    }
L_8c0c3d80:
    // block 0x8c0c3d80 fp mode pr=? sz=?
    // 0x8c0c3d80: mov.l @(12,r15),r2
    c.r[2] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3d82: mov #49,r3
    c.r[3] = static_cast<std::uint32_t>(49);
    // 0x8c0c3d84: mov.w 0x8c0c3e3a,r0
    c.r[0] = static_cast<std::uint32_t>(234);
    // 0x8c0c3d86: mov.w r3,@(r0,r2)
    m.write16_at(0x8c0c3d86u, c.r[2] + c.r[0], static_cast<std::uint16_t>(c.r[3]));
    // 0x8c0c3d88: mov #49,r4
    c.r[4] = static_cast<std::uint32_t>(49);
    // 0x8c0c3d8a: mov.l 0x8c0c3e4c,r3
    c.r[3] = 0x8c0bca62u;
    // 0x8c0c3d8c: jsr @r3
    c.cycles += 8;
    {
        c.pr = 0x8c0c3d90u;
        // 0x8c0c3d8e: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3d8cu; call_guest_direct(c, m, 0x8c0bca62u, &fn_8c0bca62);
    }
L_8c0c3d90:;
    // 0x8c0c3d90: mov r0,r6
    c.r[6] = c.r[0];
    // 0x8c0c3d92: mov.l 0x8c0c3e50,r5
    c.r[5] = 0x8c12afecu;
    // 0x8c0c3d94: mov.l @(12,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3d96: mov.w 0x8c0c3e3c,r3
    c.r[3] = static_cast<std::uint32_t>(156);
    // 0x8c0c3d98: add r3,r4
    c.r[4] += c.r[3];
    // 0x8c0c3d9a: mov.l 0x8c0c3e54,r2
    c.r[2] = 0x8c0939b0u;
    // 0x8c0c3d9c: jsr @r2
    c.cycles += 8;
    {
        c.pr = 0x8c0c3da0u;
        // 0x8c0c3d9e: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3d9cu; call_guest_direct(c, m, 0x8c0939b0u, &fn_8c0939b0);
    }
L_8c0c3da0:;
    // 0x8c0c3da0: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3da2: mov.w 0x8c0c3e3e,r3
    c.r[3] = static_cast<std::uint32_t>(616);
    // 0x8c0c3da4: add r3,r5
    c.r[5] += c.r[3];
    // 0x8c0c3da6: mov #43,r0
    c.r[0] = static_cast<std::uint32_t>(43);
    // 0x8c0c3da8: mov.b @(r0,r15),r4
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15] + c.r[0]))));
    // 0x8c0c3daa: extu.b r4,r4
    c.r[4] = c.r[4] & 0xffu;
    // 0x8c0c3dac: mov.l 0x8c0c3e58,r2
    c.r[2] = 0x0000ffc6u;
    // 0x8c0c3dae: add r2,r4
    c.r[4] += c.r[2];
    // 0x8c0c3db0: mov r4,r1
    c.r[1] = c.r[4];
    // 0x8c0c3db2: shll r4
    c.t = c.r[4] >> 31; c.r[4] <<= 1;
    // 0x8c0c3db4: add r1,r4
    c.r[4] += c.r[1];
    // 0x8c0c3db6: add #1,r4
    c.r[4] += static_cast<std::uint32_t>(1);
    // 0x8c0c3db8: mov.l 0x8c0c3e5c,r1
    c.r[1] = 0x8c0825e4u;
    // 0x8c0c3dba: jsr @r1
    c.cycles += 15;
    {
        c.pr = 0x8c0c3dbeu;
        // 0x8c0c3dbc: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3dbau; call_guest_direct(c, m, 0x8c0825e4u, &fn_8c0825e4);
    }
L_8c0c3dbe:
    // block 0x8c0c3dbe fp mode pr=? sz=?
    // 0x8c0c3dbe: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3dc0: mov.l 0x8c0c3e60,r2
    c.r[2] = 0x8c12cac5u;
    // 0x8c0c3dc2: mov.w 0x8c0c3e40,r0
    c.r[0] = static_cast<std::uint32_t>(1512);
    // 0x8c0c3dc4: mov.l r2,@(r0,r3)
    m.write32_at(0x8c0c3dc4u, c.r[3] + c.r[0], c.r[2]);
    // 0x8c0c3dc6: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3dc8: mov.l @(20,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3dca: mov.w 0x8c0c3e42,r1
    c.r[1] = static_cast<std::uint32_t>(220);
    // 0x8c0c3dcc: mov.l @(r0,r1),r0
    c.r[0] = m.read32_fast(c.r[1] + c.r[0]);
    // 0x8c0c3dce: and #63,r0
    c.r[0] &= 63u;
    // 0x8c0c3dd0: mov.w 0x8c0c3e42,r2
    c.r[2] = static_cast<std::uint32_t>(220);
    // 0x8c0c3dd2: add r3,r2
    c.r[2] += c.r[3];
    // 0x8c0c3dd4: mov.l r0,@r2
    m.write32_at(0x8c0c3dd4u, c.r[2], c.r[0]);
    // 0x8c0c3dd6: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3dd8: mov.w 0x8c0c3e42,r0
    c.r[0] = static_cast<std::uint32_t>(220);
    // 0x8c0c3dda: mov.l 0x8c0c3e64,r2
    c.r[2] = 0x00010000u;
    // 0x8c0c3ddc: mov.l @(r0,r3),r1
    c.r[1] = m.read32_fast(c.r[3] + c.r[0]);
    // 0x8c0c3dde: or r2,r1
    c.r[1] |= c.r[2];
    // 0x8c0c3de0: mov.l r1,@(r0,r3)
    m.write32_at(0x8c0c3de0u, c.r[3] + c.r[0], c.r[1]);
    // 0x8c0c3de2: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3de4: mov.w 0x8c0c3e44,r0
    c.r[0] = static_cast<std::uint32_t>(140);
    // 0x8c0c3de6: mov.w 0x8c0c3e46,r1
    c.r[1] = static_cast<std::uint32_t>(253);
    // 0x8c0c3de8: mov.b @(r0,r3),r2
    c.r[2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[3] + c.r[0]))));
    // 0x8c0c3dea: and r1,r2
    c.r[2] &= c.r[1];
    // 0x8c0c3dec: mov.b r2,@(r0,r3)
    m.write8_at(0x8c0c3decu, c.r[3] + c.r[0], static_cast<std::uint8_t>(c.r[2]));
    // 0x8c0c3dee: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3df0: mov.w 0x8c0c3e44,r0
    c.r[0] = static_cast<std::uint32_t>(140);
    // 0x8c0c3df2: add r0,r3
    c.r[3] += c.r[0];
    // 0x8c0c3df4: mov.l @(20,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3df6: mov.w 0x8c0c3e44,r2
    c.r[2] = static_cast<std::uint32_t>(140);
    // 0x8c0c3df8: mov.b @(r0,r2),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[2] + c.r[0]))));
    // 0x8c0c3dfa: and #2,r0
    c.r[0] &= 2u;
    // 0x8c0c3dfc: mov.b @r3,r1
    c.r[1] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[3]))));
    // 0x8c0c3dfe: or r0,r1
    c.r[1] |= c.r[0];
    // 0x8c0c3e00: mov.b r1,@r3
    m.write8_at(0x8c0c3e00u, c.r[3], static_cast<std::uint8_t>(c.r[1]));
    // 0x8c0c3e02: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e04: mov.l 0x8c0c3e68,r1
    c.r[1] = 0x0000ffffu;
    // 0x8c0c3e06: mov.w 0x8c0c3e48,r0
    c.r[0] = static_cast<std::uint32_t>(242);
    // 0x8c0c3e08: mov.w r1,@(r0,r3)
    m.write16_at(0x8c0c3e08u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    // 0x8c0c3e0a: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e0c: mov #0,r1
    c.r[1] = static_cast<std::uint32_t>(0);
    // 0x8c0c3e0e: mov.w 0x8c0c3e4a,r0
    c.r[0] = static_cast<std::uint32_t>(1504);
    // 0x8c0c3e10: mov.w r1,@(r0,r3)
    m.write16_at(0x8c0c3e10u, c.r[3] + c.r[0], static_cast<std::uint16_t>(c.r[1]));
    // 0x8c0c3e12: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e14: mov.w @(10,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 10u))));
    // 0x8c0c3e16: mov.w r0,@r3
    m.write16_at(0x8c0c3e16u, c.r[3], static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3e18: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e1a: mov.w @(8,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 8u))));
    // 0x8c0c3e1c: mov.w r0,@(2,r3)
    m.write16_at(0x8c0c3e1cu, c.r[3] + 2u, static_cast<std::uint16_t>(c.r[0]));
    // 0x8c0c3e1e: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e20: mov #9,r0
    c.r[0] = static_cast<std::uint32_t>(9);
    // 0x8c0c3e22: mov.b r0,@(8,r3)
    m.write8_at(0x8c0c3e22u, c.r[3] + 8u, static_cast<std::uint8_t>(c.r[0]));
    // 0x8c0c3e24: mov.l @(12,r15),r3
    c.r[3] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e26: mov r3,r8
    c.r[8] = c.r[3];
    // 0x8c0c3e28: add #4,r8
    c.r[8] += static_cast<std::uint32_t>(4);
    // 0x8c0c3e2a: mov.l @(12,r15),r5
    c.r[5] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e2c: mov.b @(8,r5),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[5] + 8u))));
    // 0x8c0c3e2e: mov r0,r5
    c.r[5] = c.r[0];
    // 0x8c0c3e30: mov.l @(12,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 12u);
    // 0x8c0c3e32: mov.w 0x8c0c3e42,r0
    c.r[0] = static_cast<std::uint32_t>(220);
    // 0x8c0c3e34: mov.l @(r0,r4),r4
    c.r[4] = m.read32_fast(c.r[4] + c.r[0]);
    // 0x8c0c3e36: bra 0x8c0c3e6c
    c.cycles += 62;
    {
        // 0x8c0c3e38: nop (delay slot)
        /* nop */
        goto L_8c0c3e6c;
    }
L_8c0c3e6c:
    // block 0x8c0c3e6c fp mode pr=? sz=?
    // 0x8c0c3e6c: mov.l 0x8c0c3ef0,r3
    c.r[3] = 0x8c08d170u;
    // 0x8c0c3e6e: jsr @r3
    c.cycles += 3;
    {
        c.pr = 0x8c0c3e72u;
        // 0x8c0c3e70: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3e6eu; call_guest_direct(c, m, 0x8c08d170u, &fn_8c08d170);
    }
L_8c0c3e72:;
    // 0x8c0c3e72: fmov fr0,@r8
    if (c.fpscr & FPSCR_SZ) { write_pair(m, c.r[8], fmov_pair_store(c, 0)); } else { m.write32_at(0x8c0c3e72u, c.r[8], f2u(c.fr[0])); }
    // 0x8c0c3e74: mov #0,r4
    c.r[4] = static_cast<std::uint32_t>(0);
    // 0x8c0c3e76: mov.l 0x8c0c3ef4,r3
    c.r[3] = 0x8c0bf808u;
    // 0x8c0c3e78: jsr @r3
    c.cycles += 5;
    {
        c.pr = 0x8c0c3e7cu;
        // 0x8c0c3e7a: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3e78u; call_guest_direct(c, m, 0x8c0bf808u, &fn_8c0bf808);
    }
L_8c0c3e7c:;
    // 0x8c0c3e7c: bra 0x8c0c3e94
    c.cycles += 2;
    {
        // 0x8c0c3e7e: nop (delay slot)
        /* nop */
        goto L_8c0c3e94;
    }
L_8c0c3e80:
    // block 0x8c0c3e80 fp mode pr=? sz=?
    // 0x8c0c3e80: mov.l @(28,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 28u);
    // 0x8c0c3e82: mov.l 0x8c0c3ef8,r3
    c.r[3] = 0x8c0b1788u;
    // 0x8c0c3e84: jsr @r3
    c.cycles += 4;
    {
        c.pr = 0x8c0c3e88u;
        // 0x8c0c3e86: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3e84u; call_guest_direct(c, m, 0x8c0b1788u, &fn_8c0b1788);
    }
L_8c0c3e88:;
    // 0x8c0c3e88: mov #0,r0
    c.r[0] = static_cast<std::uint32_t>(0);
    // 0x8c0c3e8a: add #44,r15
    c.r[15] += static_cast<std::uint32_t>(44);
    // 0x8c0c3e8c: lds.l @r15+,pr
    c.pr = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3e8e: mov.l @r15+,r8
    c.r[8] = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3e90: rts
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c0c3e92: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
L_8c0c3e94:
    // block 0x8c0c3e94 fp mode pr=? sz=?
    // 0x8c0c3e94: mov.l @(20,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 20u);
    // 0x8c0c3e96: mov.w 0x8c0c3eea,r1
    c.r[1] = static_cast<std::uint32_t>(1436);
    // 0x8c0c3e98: mov.b @(r0,r1),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[1] + c.r[0]))));
    // 0x8c0c3e9a: extu.b r0,r0
    c.r[0] = c.r[0] & 0xffu;
    // 0x8c0c3e9c: tst #4,r0
    c.t = (c.r[0] & 4u) == 0;
    // 0x8c0c3e9e: bf 0x8c0c3eb4
    c.cycles += 6;
    if (!c.t) { c.cycles += 1; goto L_8c0c3eb4; }
L_8c0c3ea0:
    // block 0x8c0c3ea0 fp mode pr=? sz=?
    // 0x8c0c3ea0: mov #0,r5
    c.r[5] = static_cast<std::uint32_t>(0);
    // 0x8c0c3ea2: mov #43,r0
    c.r[0] = static_cast<std::uint32_t>(43);
    // 0x8c0c3ea4: mov.b @(r0,r15),r4
    c.r[4] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(m.read8_fast(c.r[15] + c.r[0]))));
    // 0x8c0c3ea6: extu.b r4,r4
    c.r[4] = c.r[4] & 0xffu;
    // 0x8c0c3ea8: add #-23,r4
    c.r[4] += static_cast<std::uint32_t>((-23));
    // 0x8c0c3eaa: mov.w 0x8c0c3eec,r3
    c.r[3] = static_cast<std::uint32_t>(256);
    // 0x8c0c3eac: or r3,r4
    c.r[4] |= c.r[3];
    // 0x8c0c3eae: mov.l 0x8c0c3efc,r2
    c.r[2] = 0x8c0a2060u;
    // 0x8c0c3eb0: jsr @r2
    c.cycles += 10;
    {
        c.pr = 0x8c0c3eb4u;
        // 0x8c0c3eb2: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3eb0u; call_guest_direct(c, m, 0x8c0a2060u, &fn_8c0a2060);
    }
L_8c0c3eb4:
    // block 0x8c0c3eb4 fp mode pr=? sz=?
    // 0x8c0c3eb4: mov.w @(4,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 4u))));
    // 0x8c0c3eb6: mov r0,r6
    c.r[6] = c.r[0];
    // 0x8c0c3eb8: mov.w @(6,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 6u))));
    // 0x8c0c3eba: mov r0,r5
    c.r[5] = c.r[0];
    // 0x8c0c3ebc: mov.l @(28,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 28u);
    // 0x8c0c3ebe: mov.l 0x8c0c3f00,r3
    c.r[3] = 0x8c0c62d6u;
    // 0x8c0c3ec0: jsr @r3
    c.cycles += 8;
    {
        c.pr = 0x8c0c3ec4u;
        // 0x8c0c3ec2: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3ec0u; call_guest_direct(c, m, 0x8c0c62d6u, &fn_8c0c62d6);
    }
L_8c0c3ec4:;
    // 0x8c0c3ec4: mov.w @(4,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 4u))));
    // 0x8c0c3ec6: mov r0,r6
    c.r[6] = c.r[0];
    // 0x8c0c3ec8: mov.w @(6,r15),r0
    c.r[0] = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(m.read16_fast(c.r[15] + 6u))));
    // 0x8c0c3eca: mov r0,r5
    c.r[5] = c.r[0];
    // 0x8c0c3ecc: mov.l @(24,r15),r4
    c.r[4] = m.read32_fast(c.r[15] + 24u);
    // 0x8c0c3ece: mov.l 0x8c0c3f00,r3
    c.r[3] = 0x8c0c62d6u;
    // 0x8c0c3ed0: jsr @r3
    c.cycles += 8;
    {
        c.pr = 0x8c0c3ed4u;
        // 0x8c0c3ed2: nop (delay slot)
        /* nop */
        c.pc = 0x8c0c3ed0u; call_guest_direct(c, m, 0x8c0c62d6u, &fn_8c0c62d6);
    }
L_8c0c3ed4:;
    // 0x8c0c3ed4: mov.l @(28,r15),r0
    c.r[0] = m.read32_fast(c.r[15] + 28u);
    // 0x8c0c3ed6: add #44,r15
    c.r[15] += static_cast<std::uint32_t>(44);
    // 0x8c0c3ed8: lds.l @r15+,pr
    c.pr = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3eda: mov.l @r15+,r8
    c.r[8] = m.read32_fast(c.r[15]); c.r[15] += 4;
    // 0x8c0c3edc: rts
    c.cycles += 6;
    {
        const std::uint32_t rts_target = c.pr;
        // 0x8c0c3ede: nop (delay slot)
        /* nop */
        if (!resume_pc && rts_target != entry_pr) nonlocal_return(c, m, rts_target);
        return;
    }
}
void fn_8c0c3b34(Ctx& c, Memory& m) { fn_8c0c3b34__resume(c, m, 0); }
}
