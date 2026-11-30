/* bootrom.s — bootrom de la BIOS Atomiswave (bios0.ic23), 0x0000-0x09FF.
 *
 * Generado una vez por scripts/bios/gen_bootrom_asm.py y desde entonces es
 * la FUENTE: se edita a mano. El build (decomp/bios/asm/Makefile) lo ensambla
 * con binutils sh-linux-gnu y arma la ROM completa; `make check` compara el
 * SHA1 con la ROM original. Nombres y semántica: docs/decomp/bios/*.md.
 */

	.section .text
	.little


	.global boot_reset
boot_reset:
	mov.l .L_0038,r2            /* 0000: D20D */
	mov.l .L_003C,r0            /* 0002: D00E */
	mov.l r0,@r2                /* 0004: 2202 */
	nop                         /* 0006: 0009 */
	nop                         /* 0008: 0009 */
	mov.l .L_0040,r2            /* 000A: D20D */
	mov.l .L_0044,r1            /* 000C: D10D */
	mov.l r1,@r2                /* 000E: 2212 */
	nop                         /* 0010: 0009 */
	nop                         /* 0012: 0009 */
	nop                         /* 0014: 0009 */
	nop                         /* 0016: 0009 */
	nop                         /* 0018: 0009 */
	nop                         /* 001A: 0009 */
	nop                         /* 001C: 0009 */
	nop                         /* 001E: 0009 */
	mov.l .L_0048,r2            /* 0020: D209 */
	mov.l .L_004C,r1            /* 0022: D10A */
	add #-1,r1                  /* 0024: 71FF */
	mov.l r1,@r2                /* 0026: 2212 */
	mov.l .L_0050,r0            /* 0028: D009 */
	mov.l .L_0054,r1            /* 002A: D10A */
	mov.l .L_0058,r2            /* 002C: D20A */
	and r2,r0                   /* 002E: 2029 */
	or r1,r0                    /* 0030: 201B */
	jmp @r0                     /* 0032: 402B */
	nop                         /* 0034: 0009 */
	.word 0x0000                /* 0036 */
.L_0038:
	.long 0xFF80000C            /* 0038 */
.L_003C:
	.long 0x618066D8            /* 003C */
.L_0040:
	.long 0xFF00001C            /* 0040 */
.L_0044:
	.long 0x0000090D            /* 0044 */
.L_0048:
	.long 0xA05F74E4            /* 0048 */
.L_004C:
	.long 0x0000A678            /* 004C */
.L_0050:
	.long boot_bootrom_readsweep/* 0050 */
.L_0054:
	.long 0x00000000            /* 0054 */
.L_0058:
	.long 0x00FFFFFF            /* 0058 */

	.global boot_bootrom_readsweep
boot_bootrom_readsweep:
	mov.l .L_0074,r1            /* 005C: D105 */
	mov.l .L_0078,r0            /* 005E: D006 */
	or r0,r1                    /* 0060: 210B */
	mov.l .L_007C,r2            /* 0062: D206 */
	or r0,r2                    /* 0064: 220B */
.L_0066:
	mov.l @r1,r0                /* 0066: 6012 */
	add #4,r1                   /* 0068: 7104 */
	cmp/hi r1,r2                /* 006A: 3216 */
	bt .L_0066                  /* 006C: 89FB */
	bra boot_bsc_sdram_init     /* 006E: A009 */
	nop                         /* 0070: 0009 */
	.word 0x0000                /* 0072 */
.L_0074:
	.long 0x00000080            /* 0074 */
.L_0078:
	.long 0xA0000000            /* 0078 */
.L_007C:
	.long 0x0000A678            /* 007C */
	.word 0x0000                /* 0080 */
	.word 0x0000                /* 0082 */

	.global boot_bsc_sdram_init
boot_bsc_sdram_init:
	mov.l g_boot_bsc_sr_init,r0 /* 0084: D025 */
	ldc r0,sr                   /* 0086: 400E */
	mov.l g_boot_bsc_values_ptr,r1/* 0088: D125 */
	mov.l @r1,r0                /* 008A: 6012 */
	mov.l g_boot_bsc_addr_table,r2/* 008C: D225 */
	mov.l r0,@r2                /* 008E: 2202 */
	mov.l @(4,r1),r0            /* 0090: 5011 */
	mov.l .L_0128,r2            /* 0092: D225 */
	mov.w r0,@r2                /* 0094: 2201 */
	mov.l @(8,r1),r0            /* 0096: 5012 */
	mov.l .L_012C,r2            /* 0098: D224 */
	mov.l r0,@r2                /* 009A: 2202 */
	mov.l @(12,r1),r0           /* 009C: 5013 */
	mov.l .L_0130,r2            /* 009E: D224 */
	mov.l r0,@r2                /* 00A0: 2202 */
	mov.l @(16,r1),r0           /* 00A2: 5014 */
	mov.l .L_0134,r2            /* 00A4: D223 */
	mov.l r0,@r2                /* 00A6: 2202 */
	mov.l @(20,r1),r0           /* 00A8: 5015 */
	mov.l .L_0138,r2            /* 00AA: D223 */
	mov.w r0,@r2                /* 00AC: 2201 */
	mov.l @(24,r1),r0           /* 00AE: 5016 */
	mov.l .L_013C,r2            /* 00B0: D222 */
	mov.w r0,@r2                /* 00B2: 2201 */
	mov.l @(28,r1),r0           /* 00B4: 5017 */
	mov.l .L_0140,r2            /* 00B6: D222 */
	mov.w r0,@r2                /* 00B8: 2201 */
	mov.l @(32,r1),r0           /* 00BA: 5018 */
	mov.l .L_0144,r2            /* 00BC: D221 */
	mov.w r0,@r2                /* 00BE: 2201 */
	mov.l @(36,r1),r0           /* 00C0: 5019 */
	mov.l .L_0148,r2            /* 00C2: D221 */
	and r2,r0                   /* 00C4: 2029 */
	mov.l .L_014C,r2            /* 00C6: D221 */
	mov.l r0,@r2                /* 00C8: 2202 */
	mov #-1,r0                  /* 00CA: E0FF */
	mov.l @(40,r1),r2           /* 00CC: 521A */
	mov.b r0,@r2                /* 00CE: 2200 */
	mov.l @(36,r1),r0           /* 00D0: 5019 */
	mov.l .L_014C,r2            /* 00D2: D21E */
	mov.l r0,@r2                /* 00D4: 2202 */
	mov.l .L_0144,r2            /* 00D6: D21B */
	mov #8,r3                   /* 00D8: E308 */
.L_00DA:
	mov.w @r2,r0                /* 00DA: 6021 */
	cmp/hi r3,r0                /* 00DC: 3036 */
	bf .L_00DA                  /* 00DE: 8BFC */
	mov.l @(36,r1),r0           /* 00E0: 5019 */
	mov.l .L_0148,r2            /* 00E2: D219 */
	and r2,r0                   /* 00E4: 2029 */
	mov.l .L_014C,r2            /* 00E6: D219 */
	mov.l r0,@r2                /* 00E8: 2202 */
	mov #-1,r0                  /* 00EA: E0FF */
	mov.l @(40,r1),r2           /* 00EC: 521A */
	mov.b r0,@r2                /* 00EE: 2200 */
	mov.l @(20,r1),r0           /* 00F0: 5015 */
	mov.l .L_0138,r2            /* 00F2: D211 */
	mov.w r0,@r2                /* 00F4: 2201 */
	mov.l @(24,r1),r0           /* 00F6: 5016 */
	mov.l .L_013C,r2            /* 00F8: D210 */
	mov.w r0,@r2                /* 00FA: 2201 */
	mov.l @(28,r1),r0           /* 00FC: 5017 */
	mov.l .L_0140,r2            /* 00FE: D210 */
	mov.w r0,@r2                /* 0100: 2201 */
	mov.l @(32,r1),r0           /* 0102: 5018 */
	mov.l .L_0144,r2            /* 0104: D20F */
	mov.w r0,@r2                /* 0106: 2201 */
	mov.l @(36,r1),r0           /* 0108: 5019 */
	mov.l .L_014C,r2            /* 010A: D210 */
	mov.l r0,@r2                /* 010C: 2202 */
	mov.l .L_0144,r2            /* 010E: D20D */
	mov #8,r3                   /* 0110: E308 */
.L_0112:
	mov.w @r2,r0                /* 0112: 6021 */
	cmp/hi r3,r0                /* 0114: 3036 */
	bf .L_0112                  /* 0116: 8BFC */
	bra boot_regtable_init      /* 0118: A074 */
	nop                         /* 011A: 0009 */

	.global g_boot_bsc_sr_init
g_boot_bsc_sr_init:
	.long 0x700000F0            /* 011C */

	.global g_boot_bsc_values_ptr
g_boot_bsc_values_ptr:
	.long g_boot_bsc_values     /* 0120 */

	.global g_boot_bsc_addr_table
g_boot_bsc_addr_table:
	.long 0xFF800000            /* 0124 */
.L_0128:
	.long 0xFF800004            /* 0128 */
.L_012C:
	.long 0xFF800008            /* 012C */
.L_0130:
	.long 0xFF80000C            /* 0130 */
.L_0134:
	.long 0xFF800010            /* 0134 */
.L_0138:
	.long 0xFF80001C            /* 0138 */
.L_013C:
	.long 0xFF800024            /* 013C */
.L_0140:
	.long 0xFF800020            /* 0140 */
.L_0144:
	.long 0xFF800028            /* 0144 */
.L_0148:
	.long 0xFFFFFFFB            /* 0148 */
.L_014C:
	.long 0xFF800014            /* 014C */

	.global g_boot_bsc_values
g_boot_bsc_values:
	.word 0x0008                /* 0150 */
	.word 0xA302                /* 0152 */
	.word 0x0001                /* 0154 */
	.word 0x0000                /* 0156 */
	.word 0x0111                /* 0158 */
	.word 0x0111                /* 015A */
	.word 0x66D8                /* 015C */
	.word 0x6180                /* 015E */
	.word 0x7777                /* 0160 */
	.word 0x0777                /* 0162 */
	.word 0xA594                /* 0164 */
	.word 0x0000                /* 0166 */
	.word 0xA55E                /* 0168 */
	.word 0x0000                /* 016A */
	.word 0xA521                /* 016C */
	.word 0x0000                /* 016E */
	.word 0x03EC                /* 0170 */
	.word 0x0000                /* 0172 */
	.word 0x0E24                /* 0174 */
	.word 0xC00A                /* 0176 */
	.word 0x0190                /* 0178 */
	.word 0xFF94                /* 017A */

	.global tbl_ram_stub_code
tbl_ram_stub_code:
	.word 0x0009                /* 017C */
	.word 0x0009                /* 017E */
	.word 0x0009                /* 0180 */
	.word 0x001B                /* 0182 */
	.word 0xAFFD                /* 0184 */
	.word 0x0009                /* 0186 */
	.word 0x0000                /* 0188 */
	.word 0x0000                /* 018A */
	.word 0x0009                /* 018C */
	.word 0x0009                /* 018E */
	.word 0x002B                /* 0190 */
	.word 0x0009                /* 0192 */
	.word 0x0000                /* 0194 */
	.word 0x0000                /* 0196 */
	.word 0x0000                /* 0198 */
	.word 0x0000                /* 019A */
	.word 0x0000                /* 019C */
	.word 0x0000                /* 019E */
	.word 0x0000                /* 01A0 */
	.word 0x0000                /* 01A2 */
	.word 0x0000                /* 01A4 */
	.word 0x0000                /* 01A6 */
	.word 0x0000                /* 01A8 */
	.word 0x0000                /* 01AA */
	.word 0x0000                /* 01AC */
	.word 0x0000                /* 01AE */
	.word 0x0000                /* 01B0 */
	.word 0x0000                /* 01B2 */
	.word 0x0000                /* 01B4 */
	.word 0x0000                /* 01B6 */
	.word 0x0000                /* 01B8 */
	.word 0x0000                /* 01BA */
	.word 0x0000                /* 01BC */
	.word 0x0000                /* 01BE */
	.word 0x0000                /* 01C0 */
	.word 0x0000                /* 01C2 */
	.word 0x0000                /* 01C4 */
	.word 0x0000                /* 01C6 */
	.word 0x0000                /* 01C8 */
	.word 0x0000                /* 01CA */
	.word 0x0000                /* 01CC */
	.word 0x0000                /* 01CE */
	.word 0x0000                /* 01D0 */
	.word 0x0000                /* 01D2 */
	.word 0x0000                /* 01D4 */
	.word 0x0000                /* 01D6 */
	.word 0x0000                /* 01D8 */
	.word 0x0000                /* 01DA */
	.word 0x0000                /* 01DC */
	.word 0x0000                /* 01DE */
	.word 0x0000                /* 01E0 */
	.word 0x0000                /* 01E2 */
	.word 0x0000                /* 01E4 */
	.word 0x0000                /* 01E6 */
	.word 0x0000                /* 01E8 */
	.word 0x0000                /* 01EA */
	.word 0x0000                /* 01EC */
	.word 0x0000                /* 01EE */
	.word 0x0000                /* 01F0 */
	.word 0x0000                /* 01F2 */
	.word 0x0000                /* 01F4 */
	.word 0x0000                /* 01F6 */
	.word 0x0000                /* 01F8 */
	.word 0x0000                /* 01FA */
	.word 0x0000                /* 01FC */
	.word 0x0000                /* 01FE */

	.global g_boot_unk_0x200
g_boot_unk_0x200:
	.word 0xA678                /* 0200 */
	.word 0x0000                /* 0202 */

	.global boot_regtable_init
boot_regtable_init:
	mov.l g_reg_tbl1_dest_ptrs,r1/* 0204: D10C */
	mov.l g_reg_tbl1_src_vals,r2/* 0206: D20D */
	mov.l @r1,r3                /* 0208: 6312 */
	add #4,r1                   /* 020A: 7104 */
.L_020C:
	mov.l @r2,r0                /* 020C: 6022 */
	mov.l @r1,r4                /* 020E: 6412 */
	add #4,r1                   /* 0210: 7104 */
	add #4,r2                   /* 0212: 7204 */
	mov.l r0,@r4                /* 0214: 2402 */
	dt r3                       /* 0216: 4310 */
	bf .L_020C                  /* 0218: 8BF8 */
	mov.l g_pdtra_addr,r1       /* 021A: D109 */
	mov.l g_hw_mode_tag_dst,r3  /* 021C: D309 */
	mov.w @r1,r0                /* 021E: 6011 */
	shlr8 r0                    /* 0220: 4019 */
	and #3,r0                   /* 0222: C903 */
	tst r0,r0                   /* 0224: 2008 */
	bt .L_0264                  /* 0226: 891D */
	and #1,r0                   /* 0228: C901 */
	tst r0,r0                   /* 022A: 2008 */
	bt .L_0250                  /* 022C: 8910 */
	mov.l g_hw_mode_table13,r2  /* 022E: D206 */
	mov.l g_hw_mode_tag13,r0    /* 0230: D006 */
	mov.l r0,@r3                /* 0232: 2302 */
	bra .L_026A                 /* 0234: A019 */
	nop                         /* 0236: 0009 */

	.global g_reg_tbl1_dest_ptrs
g_reg_tbl1_dest_ptrs:
	.long g_reg_tbl1_count_and_ptrs/* 0238 */

	.global g_reg_tbl1_src_vals
g_reg_tbl1_src_vals:
	.long g_reg_tbl1_values     /* 023C */

	.global g_pdtra_addr
g_pdtra_addr:
	.long 0xFF800030            /* 0240 */

	.global g_hw_mode_tag_dst
g_hw_mode_tag_dst:
	.long 0xA0702C00            /* 0244 */

	.global g_hw_mode_table13
g_hw_mode_table13:
	.long g_pvr_cfg_table_case123/* 0248 */

	.global g_hw_mode_tag13
g_hw_mode_tag13:
	.long 0x00000301            /* 024C */
.L_0250:
	mov.l g_hw_mode_table2,r2   /* 0250: D202 */
	mov.l g_hw_mode_tag2,r0     /* 0252: D003 */
	mov.l r0,@r3                /* 0254: 2302 */
	bra .L_026A                 /* 0256: A008 */
	nop                         /* 0258: 0009 */
	.word 0x0000                /* 025A */

	.global g_hw_mode_table2
g_hw_mode_table2:
	.long g_pvr_cfg_table_case123/* 025C */

	.global g_hw_mode_tag2
g_hw_mode_tag2:
	.long 0x00000201            /* 0260 */
.L_0264:
	mov.l g_hw_mode_table0,r2   /* 0264: D20F */
	mov #1,r0                   /* 0266: E001 */
	mov.l r0,@r3                /* 0268: 2302 */
.L_026A:
	mov.l g_reg_tbl2_dest_ptrs,r1/* 026A: D10F */
	mov.l @r1,r3                /* 026C: 6312 */
	add #4,r1                   /* 026E: 7104 */
.L_0270:
	mov.l @r2,r0                /* 0270: 6022 */
	mov.l @r1,r4                /* 0272: 6412 */
	add #4,r1                   /* 0274: 7104 */
	add #4,r2                   /* 0276: 7204 */
	mov.l r0,@r4                /* 0278: 2402 */
	dt r3                       /* 027A: 4310 */
	bf .L_0270                  /* 027C: 8BF8 */
	mov.l g_ram_stub_src,r1     /* 027E: D10B */
	mov.l g_ram_stub_dst,r2     /* 0280: D20B */
	mov #12,r3                  /* 0282: E30C */
.L_0284:
	mov.w @r1+,r0               /* 0284: 6015 */
	mov.w r0,@r2                /* 0286: 2201 */
	add #2,r2                   /* 0288: 7202 */
	dt r3                       /* 028A: 4310 */
	bf .L_0284                  /* 028C: 8BFA */
	mov.l g_vo_border_col_addr,r1/* 028E: D109 */
	mov.l g_vo_border_col_val,r0/* 0290: D009 */
	mov.l r0,@r1                /* 0292: 2102 */
	mov.l g_aw_coin_input_addr,r1/* 0294: D109 */
	mov.l @r1,r0                /* 0296: 6012 */
	and #3,r0                   /* 0298: C903 */
	tst r0,r0                   /* 029A: 2008 */
	bf boot_memtest_run         /* 029C: 8B10 */
	bra boot_hw_init            /* 029E: A057 */
	nop                         /* 02A0: 0009 */
	.word 0x0000                /* 02A2 */

	.global g_hw_mode_table0
g_hw_mode_table0:
	.long g_pvr_cfg_table_case0 /* 02A4 */

	.global g_reg_tbl2_dest_ptrs
g_reg_tbl2_dest_ptrs:
	.long g_reg_tbl2_count_and_ptrs/* 02A8 */

	.global g_ram_stub_src
g_ram_stub_src:
	.long tbl_ram_stub_code     /* 02AC */

	.global g_ram_stub_dst
g_ram_stub_dst:
	.long 0xAC000000            /* 02B0 */

	.global g_vo_border_col_addr
g_vo_border_col_addr:
	.long 0xA05F8040            /* 02B4 */

	.global g_vo_border_col_val
g_vo_border_col_val:
	.long 0x00000000            /* 02B8 */

	.global g_aw_coin_input_addr
g_aw_coin_input_addr:
	.long 0xA0600280            /* 02BC */

	.global boot_memtest_run
boot_memtest_run:
	mov.l .L_02EC,r0            /* 02C0: D00A */
	mov.l .L_02F0,r1            /* 02C2: D10B */
	mov.l .L_02F4,r2            /* 02C4: D20B */
.L_02C6:
	mov.l .L_02F8,r11           /* 02C6: DB0C */
	jsr @r11                    /* 02C8: 4B0B */
	nop                         /* 02CA: 0009 */
	mov.l r0,@r1                /* 02CC: 2102 */
	add #4,r1                   /* 02CE: 7104 */
	dt r2                       /* 02D0: 4210 */
	bf .L_02C6                  /* 02D2: 8BF8 */
	mov.l .L_02EC,r0            /* 02D4: D005 */
	mov.l .L_02F0,r1            /* 02D6: D106 */
	mov.l .L_02F4,r2            /* 02D8: D206 */
.L_02DA:
	mov.l .L_02F8,r11           /* 02DA: DB07 */
	jsr @r11                    /* 02DC: 4B0B */
	nop                         /* 02DE: 0009 */
	mov.l @r1,r3                /* 02E0: 6312 */
	cmp/eq r3,r0                /* 02E2: 3030 */
	bt .L_02FC                  /* 02E4: 890A */
	bra .L_0306                 /* 02E6: A00E */
	nop                         /* 02E8: 0009 */
	.word 0x0000                /* 02EA */
.L_02EC:
	.long 0x80000000            /* 02EC */
.L_02F0:
	.long 0xAC000000            /* 02F0 */
.L_02F4:
	.long 0x00400000            /* 02F4 */
.L_02F8:
	.long gfx_lfsr_next         /* 02F8 */
.L_02FC:
	add #4,r1                   /* 02FC: 7104 */
	dt r2                       /* 02FE: 4210 */
	bf .L_02DA                  /* 0300: 8BEB */
	bra boot_hw_init            /* 0302: A025 */
	nop                         /* 0304: 0009 */
.L_0306:
	mov.l .L_0310,r0            /* 0306: D002 */
	mov.l .L_0314,r1            /* 0308: D102 */
	mov.l r0,@r1                /* 030A: 2102 */
	bra boot_hw_init            /* 030C: A020 */
	nop                         /* 030E: 0009 */
.L_0310:
	.long 0x000000FF            /* 0310 */
.L_0314:
	.long 0x0CFFFFFC            /* 0314 */

	.global gfx_lfsr_next
gfx_lfsr_next:
	mov r0,r13                  /* 0318: 6D03 */
	mov r13,r11                 /* 031A: 6BD3 */
	mov.l .L_0340,r12           /* 031C: DC08 */
	shld r12,r11                /* 031E: 4BCD */
	xor r11,r0                  /* 0320: 20BA */
	mov r13,r11                 /* 0322: 6BD3 */
	mov.l .L_0344,r12           /* 0324: DC07 */
	shld r12,r11                /* 0326: 4BCD */
	xor r11,r0                  /* 0328: 20BA */
	mov r13,r11                 /* 032A: 6BD3 */
	mov.l .L_0348,r12           /* 032C: DC06 */
	shld r12,r11                /* 032E: 4BCD */
	xor r11,r0                  /* 0330: 20BA */
	xor #1,r0                   /* 0332: CA01 */
	mov.l .L_034C,r12           /* 0334: DC05 */
	and r12,r0                  /* 0336: 20C9 */
	shld r12,r13                /* 0338: 4DCD */
	or r13,r0                   /* 033A: 20DB */
	rts                         /* 033C: 000B */
	nop                         /* 033E: 0009 */
.L_0340:
	.long 0xFFFFFFFF            /* 0340 */
.L_0344:
	.long 0xFFFFFFEB            /* 0344 */
.L_0348:
	.long 0xFFFFFFE1            /* 0348 */
.L_034C:
	.long 0x00000001            /* 034C */

	.global boot_hw_init
boot_hw_init:
	mov.l .L_03A0,r1            /* 0350: D113 */
	mov.l .L_03A4,r0            /* 0352: D014 */
	mov.l r0,@r1                /* 0354: 2102 */
	mov.l .L_03A8,r1            /* 0356: D114 */
	mov.l .L_03AC,r0            /* 0358: D014 */
	mov.l r0,@r1                /* 035A: 2102 */
	mov.l .L_03B0,r1            /* 035C: D114 */
	mov.l .L_03B4,r0            /* 035E: D015 */
	mov.l r0,@r1                /* 0360: 2102 */
	mov.l .L_03B8,r1            /* 0362: D115 */
	mov.l .L_03BC,r0            /* 0364: D015 */
	mov.l r0,@r1                /* 0366: 2102 */
	add #4,r1                   /* 0368: 7104 */
	mov.l r0,@r1                /* 036A: 2102 */
	mov.l .L_03C0,r1            /* 036C: D114 */
	mov.l .L_03C4,r0            /* 036E: D015 */
	mov.l r0,@r1                /* 0370: 2102 */
	add #4,r1                   /* 0372: 7104 */
	mov.l .L_03C8,r0            /* 0374: D014 */
	mov.l r0,@r1                /* 0376: 2102 */
	add #4,r1                   /* 0378: 7104 */
	mov #1,r0                   /* 037A: E001 */
	mov.l r0,@r1                /* 037C: 2102 */
	add #8,r1                   /* 037E: 7108 */
	mov.l r0,@r1                /* 0380: 2102 */
	add #4,r1                   /* 0382: 7104 */
	mov.l r0,@r1                /* 0384: 2102 */
.L_0386:
	nop                         /* 0386: 0009 */
	nop                         /* 0388: 0009 */
	mov.l @r1,r0                /* 038A: 6012 */
	tst #1,r0                   /* 038C: C801 */
	bf .L_0386                  /* 038E: 8BFA */
	mov.l .L_03CC,r1            /* 0390: D10E */
	mov.l @r1,r0                /* 0392: 6012 */
	and #3,r0                   /* 0394: C903 */
	tst r0,r0                   /* 0396: 2008 */
	bf boot_video_show_logo     /* 0398: 8B1A */
	bra boot_cart_check         /* 039A: A0CD */
	nop                         /* 039C: 0009 */
	.word 0x0000                /* 039E */
.L_03A0:
	.long 0xA05F74B8            /* 03A0 */
.L_03A4:
	.long 0x8843007F            /* 03A4 */
.L_03A8:
	.long 0xA05F7490            /* 03A8 */
.L_03AC:
	.long 0x00000A32            /* 03AC */
.L_03B0:
	.long 0xA05F74A0            /* 03B0 */
.L_03B4:
	.long 0x0000600A            /* 03B4 */
.L_03B8:
	.long 0xA05F7000            /* 03B8 */
.L_03BC:
	.long 0x00000000            /* 03BC */
.L_03C0:
	.long 0xA05F7404            /* 03C0 */
.L_03C4:
	.long 0x0C010000            /* 03C4 */
.L_03C8:
	.long 0x00000100            /* 03C8 */
.L_03CC:
	.long 0xA0600280            /* 03CC */

	.global boot_video_show_logo
boot_video_show_logo:
	mov.l .L_0428,r1            /* 03D0: D115 */
	mov #0,r0                   /* 03D2: E000 */
	mov.l r0,@r1                /* 03D4: 2102 */
	add #80,r0                  /* 03D6: 7050 */
	shll2 r0                    /* 03D8: 4008 */
	shll2 r0                    /* 03DA: 4008 */
	add #4,r1                   /* 03DC: 7104 */
	mov.l r0,@r1                /* 03DE: 2102 */
	mov.l .L_042C,r1            /* 03E0: D112 */
	mov.l @r1,r0                /* 03E2: 6012 */
	mov #-9,r2                  /* 03E4: E2F7 */
	and r2,r0                   /* 03E6: 2029 */
	or #8,r0                    /* 03E8: CB08 */
	mov.l r0,@r1                /* 03EA: 2102 */
	mov.l .L_0430,r1            /* 03EC: D110 */
	mov.l .L_0434,r2            /* 03EE: D211 */
	mov #-1,r0                  /* 03F0: E0FF */
.L_03F2:
	mov.l r0,@r1                /* 03F2: 2102 */
	add #4,r1                   /* 03F4: 7104 */
	dt r2                       /* 03F6: 4210 */
	bf .L_03F2                  /* 03F8: 8BFB */
	mov.l .L_0438,r1            /* 03FA: D10F */
	mov.l .L_043C,r2            /* 03FC: D20F */
	mov.l .L_0440,r3            /* 03FE: D310 */
	mov.l .L_0444,r4            /* 0400: D410 */
	mov.l .L_0448,r5            /* 0402: D511 */
	mov.l .L_044C,r6            /* 0404: D611 */
	jsr @r1                     /* 0406: 410B */
	nop                         /* 0408: 0009 */
	mov.l .L_0450,r3            /* 040A: D311 */
	mov.l .L_0454,r4            /* 040C: D411 */
	mov.l .L_0458,r5            /* 040E: D512 */
	mov.l .L_045C,r6            /* 0410: D612 */
	jsr @r1                     /* 0412: 410B */
	nop                         /* 0414: 0009 */
	mov.l .L_0460,r3            /* 0416: D312 */
	mov.l .L_0464,r4            /* 0418: D412 */
	mov.l .L_0468,r5            /* 041A: D513 */
	mov.l .L_0468,r6            /* 041C: D612 */
	jsr @r1                     /* 041E: 410B */
	nop                         /* 0420: 0009 */
	bra boot_video_splash_wait  /* 0422: A02F */
	nop                         /* 0424: 0009 */
	.word 0x0000                /* 0426 */
.L_0428:
	.long 0xA05F8050            /* 0428 */
.L_042C:
	.long 0xA05F8048            /* 042C */
.L_0430:
	.long 0xA5000000            /* 0430 */
.L_0434:
	.long 0x00025800            /* 0434 */
.L_0438:
	.long gfx_blit_rom_to_vram  /* 0438 */
.L_043C:
	.long 0x00000500            /* 043C */
.L_0440:
	.long rom_logo_img1         /* 0440 */
.L_0444:
	.long 0xA503E458            /* 0444 */
.L_0448:
	.long 0x0000003C            /* 0448 */
.L_044C:
	.long 0x00000048            /* 044C */
.L_0450:
	.long rom_logo_img2         /* 0450 */
.L_0454:
	.long 0xA5043548            /* 0454 */
.L_0458:
	.long 0x00000058            /* 0458 */
.L_045C:
	.long 0x00000030            /* 045C */
.L_0460:
	.long rom_logo_img3         /* 0460 */
.L_0464:
	.long 0xA5052668            /* 0464 */
.L_0468:
	.long 0x00000010            /* 0468 */

	.global gfx_blit_rom_to_vram
gfx_blit_rom_to_vram:
	add r2,r4                   /* 046C: 342C */
	mov r4,r7                   /* 046E: 6743 */
	mov r5,r8                   /* 0470: 6853 */
.L_0472:
	mov.l @r3+,r0               /* 0472: 6036 */
	mov.l r0,@r7                /* 0474: 2702 */
	add #4,r7                   /* 0476: 7704 */
	dt r8                       /* 0478: 4810 */
	bf .L_0472                  /* 047A: 8BFA */
	dt r6                       /* 047C: 4610 */
	bf gfx_blit_rom_to_vram     /* 047E: 8BF5 */
	rts                         /* 0480: 000B */
	nop                         /* 0482: 0009 */

	.global boot_video_splash_wait
boot_video_splash_wait:
	mov.l .L_04F0,r1            /* 0484: D11A */
	mov.l @r1,r0                /* 0486: 6012 */
	or #5,r0                    /* 0488: CB05 */
	mov.l r0,@r1                /* 048A: 2102 */
	mov.l .L_04F4,r1            /* 048C: D119 */
	mov.l .L_04F8,r2            /* 048E: D21A */
.L_0490:
	mov.l @r1,r0                /* 0490: 6012 */
	tst r2,r0                   /* 0492: 2028 */
	bf .L_0490                  /* 0494: 8BFC */
	mov.l .L_04FC,r1            /* 0496: D119 */
	mov #-9,r2                  /* 0498: E2F7 */
	mov.l @r1,r0                /* 049A: 6012 */
	and r2,r0                   /* 049C: 2029 */
	mov.l r0,@r1                /* 049E: 2102 */
	mov.l .L_0500,r0            /* 04A0: D017 */
	mov.l .L_0504,r1            /* 04A2: D118 */
	jsr @r1                     /* 04A4: 410B */
	nop                         /* 04A6: 0009 */
	mov.l .L_04FC,r1            /* 04A8: D114 */
	mov #8,r2                   /* 04AA: E208 */
	mov.l @r1,r0                /* 04AC: 6012 */
	or r2,r0                    /* 04AE: 202B */
	mov.l r0,@r1                /* 04B0: 2102 */
	mov.l .L_0508,r1            /* 04B2: D115 */
	mov.l .L_050C,r2            /* 04B4: D215 */
	mov.l .L_0510,r0            /* 04B6: D016 */
.L_04B8:
	mov.l r0,@r1                /* 04B8: 2102 */
	add #4,r1                   /* 04BA: 7104 */
	dt r2                       /* 04BC: 4210 */
	bf .L_04B8                  /* 04BE: 8BFB */
	mov.l .L_04FC,r1            /* 04C0: D10E */
	mov #-9,r2                  /* 04C2: E2F7 */
	mov.l @r1,r0                /* 04C4: 6012 */
	and r2,r0                   /* 04C6: 2029 */
	mov.l r0,@r1                /* 04C8: 2102 */
	mov.l .L_0514,r1            /* 04CA: D112 */
	mov.l @r1,r0                /* 04CC: 6012 */
	mov.l .L_0518,r1            /* 04CE: D112 */
	cmp/eq r1,r0                /* 04D0: 3010 */
	bf boot_cart_check          /* 04D2: 8B31 */
	mov.l .L_051C,r11           /* 04D4: DB11 */
	mov.l .L_0520,r1            /* 04D6: D112 */
	mov.l .L_0524,r2            /* 04D8: D212 */
	mov.l .L_0528,r3            /* 04DA: D313 */
	jsr @r11                    /* 04DC: 4B0B */
	nop                         /* 04DE: 0009 */
	mov.l .L_052C,r1            /* 04E0: D112 */
	mov.l .L_0530,r2            /* 04E2: D213 */
	mov.l .L_0534,r3            /* 04E4: D313 */
	jsr @r11                    /* 04E6: 4B0B */
	nop                         /* 04E8: 0009 */
.L_04EA:
	bra .L_04EA                 /* 04EA: AFFE */
	nop                         /* 04EC: 0009 */
	.word 0x0000                /* 04EE */
.L_04F0:
	.long 0xA05F8044            /* 04F0 */
.L_04F4:
	.long 0xA05F810C            /* 04F4 */
.L_04F8:
	.long 0x00002000            /* 04F8 */
.L_04FC:
	.long 0xA05F80E8            /* 04FC */
.L_0500:
	.long 0x0000012C            /* 0500 */
.L_0504:
	.long gfx_wait_vsync_n      /* 0504 */
.L_0508:
	.long 0xA5000000            /* 0508 */
.L_050C:
	.long 0x00025800            /* 050C */
.L_0510:
	.long 0x528A528A            /* 0510 */
.L_0514:
	.long 0x0CFFFFFC            /* 0514 */
.L_0518:
	.long 0x000000FF            /* 0518 */
.L_051C:
	.long gfx_draw_string       /* 051C */
.L_0520:
	.long g_str_error00         /* 0520 */
.L_0524:
	.long 0xA5041200            /* 0524 */
.L_0528:
	.long 0x00000008            /* 0528 */
.L_052C:
	.long g_str_mainmem_error   /* 052C */
.L_0530:
	.long 0xA504B168            /* 0530 */
.L_0534:
	.long 0x00000011            /* 0534 */

	.global boot_cart_check
boot_cart_check:
	mov.l .L_054C,r4            /* 0538: D404 */
	mov.l .L_0550,r1            /* 053A: D105 */
	mov #4,r3                   /* 053C: E304 */
.L_053E:
	mov.l @r1+,r0               /* 053E: 6016 */
	mov.l @r4+,r2               /* 0540: 6246 */
	cmp/eq r0,r2                /* 0542: 3200 */
	bt .L_0554                  /* 0544: 8906 */
	bra .L_055C                 /* 0546: A009 */
	nop                         /* 0548: 0009 */
	.word 0x0000                /* 054A */
.L_054C:
	.long 0xAC010000            /* 054C */
.L_0550:
	.long rom_sysx_table        /* 0550 */
.L_0554:
	dt r3                       /* 0554: 4310 */
	bf .L_053E                  /* 0556: 8BF2 */
	bra boot_backup_check       /* 0558: A124 */
	nop                         /* 055A: 0009 */
.L_055C:
	mov.l .L_0674,r11           /* 055C: DB45 */
	mov.l .L_0678,r1            /* 055E: D146 */
	mov.l .L_067C,r2            /* 0560: D246 */
	mov.l .L_0680,r3            /* 0562: D347 */
	jsr @r11                    /* 0564: 4B0B */
	nop                         /* 0566: 0009 */
	mov.l .L_0684,r1            /* 0568: D146 */
	mov.l .L_0688,r2            /* 056A: D247 */
	mov.l .L_068C,r3            /* 056C: D347 */
	jsr @r11                    /* 056E: 4B0B */
	nop                         /* 0570: 0009 */
	mov.l .L_0690,r0            /* 0572: D047 */
	mov.l .L_0694,r1            /* 0574: D147 */
	jsr @r1                     /* 0576: 410B */
	nop                         /* 0578: 0009 */
	mov.l .L_0698,r1            /* 057A: D147 */
	mov.l .L_069C,r2            /* 057C: D247 */
	mov.l .L_06A0,r0            /* 057E: D048 */
.L_0580:
	mov.l r0,@r1                /* 0580: 2102 */
	add #4,r1                   /* 0582: 7104 */
	dt r2                       /* 0584: 4210 */
	bf .L_0580                  /* 0586: 8BFB */
	mov.l .L_0698,r1            /* 0588: D143 */
	mov.l .L_06A4,r2            /* 058A: D246 */
	mov.l .L_06A8,r3            /* 058C: D346 */
.L_058E:
	mov r1,r4                   /* 058E: 6413 */
	mov.l .L_06AC,r5            /* 0590: D546 */
	mov.l .L_06B0,r0            /* 0592: D047 */
	mov.l .L_06B4,r6            /* 0594: D647 */
	cmp/eq r6,r3                /* 0596: 3360 */
	bf .L_059C                  /* 0598: 8B00 */
	mov.l .L_06B8,r0            /* 059A: D047 */
.L_059C:
	mov.l r0,@r4                /* 059C: 2402 */
	add r2,r4                   /* 059E: 342C */
	dt r5                       /* 05A0: 4510 */
	bf .L_059C                  /* 05A2: 8BFB */
	mov.l .L_06BC,r0            /* 05A4: D045 */
	add r0,r1                   /* 05A6: 310C */
	mov.l .L_06C0,r0            /* 05A8: D045 */
	cmp/eq r0,r3                /* 05AA: 3300 */
	bf .L_05B2                  /* 05AC: 8B01 */
	mov.l .L_06C4,r0            /* 05AE: D045 */
	sub r0,r1                   /* 05B0: 3108 */
.L_05B2:
	dt r3                       /* 05B2: 4310 */
	bf .L_058E                  /* 05B4: 8BEB */
	mov.l .L_0698,r1            /* 05B6: D138 */
	mov.l .L_06C8,r2            /* 05B8: D243 */
.L_05BA:
	mov r1,r6                   /* 05BA: 6613 */
	mov.l .L_06CC,r5            /* 05BC: D543 */
.L_05BE:
	mov.l .L_06D0,r0            /* 05BE: D044 */
	mov.l .L_06C0,r7            /* 05C0: D73F */
	cmp/eq r5,r7                /* 05C2: 3750 */
	bf .L_05C8                  /* 05C4: 8B00 */
	mov.l .L_06D4,r0            /* 05C6: D043 */
.L_05C8:
	mov r6,r4                   /* 05C8: 6463 */
	mov.l .L_06D8,r3            /* 05CA: D343 */
.L_05CC:
	mov.l r0,@r4                /* 05CC: 2402 */
	add #4,r4                   /* 05CE: 7404 */
	dt r3                       /* 05D0: 4310 */
	bf .L_05CC                  /* 05D2: 8BFB */
	mov.l .L_06A4,r0            /* 05D4: D033 */
	add r0,r6                   /* 05D6: 360C */
	dt r5                       /* 05D8: 4510 */
	bf .L_05BE                  /* 05DA: 8BF0 */
	mov.l .L_06DC,r0            /* 05DC: D03F */
	add r0,r1                   /* 05DE: 310C */
	mov.l .L_06C0,r0            /* 05E0: D037 */
	cmp/eq r0,r2                /* 05E2: 3200 */
	bf .L_05EA                  /* 05E4: 8B01 */
	mov.l .L_06E0,r0            /* 05E6: D03E */
	sub r0,r1                   /* 05E8: 3108 */
.L_05EA:
	dt r2                       /* 05EA: 4210 */
	bf .L_05BA                  /* 05EC: 8BE5 */
	mov.l .L_06E4,r1            /* 05EE: D13D */
	mov.l .L_06E8,r2            /* 05F0: D23D */
.L_05F2:
	mov.l .L_06EC,r0            /* 05F2: D03E */
	mov r1,r4                   /* 05F4: 6413 */
	mov.l .L_06F0,r3            /* 05F6: D33E */
.L_05F8:
	mov.l r0,@r4                /* 05F8: 2402 */
	add #4,r4                   /* 05FA: 7404 */
	dt r3                       /* 05FC: 4310 */
	bf .L_05F8                  /* 05FE: 8BFB */
	mov.l .L_06A4,r0            /* 0600: D028 */
	add r0,r1                   /* 0602: 310C */
	dt r2                       /* 0604: 4210 */
	bf .L_05F2                  /* 0606: 8BF4 */
	mov.l .L_06F4,r1            /* 0608: D13A */
	mov.l .L_069C,r2            /* 060A: D224 */
	mov.l .L_06A0,r0            /* 060C: D024 */
.L_060E:
	mov.l r0,@r1                /* 060E: 2102 */
	add #4,r1                   /* 0610: 7104 */
	dt r2                       /* 0612: 4210 */
	bf .L_060E                  /* 0614: 8BFB */
	mov.l .L_06F8,r1            /* 0616: D138 */
	mov.l .L_06FC,r2            /* 0618: D238 */
	mov.l .L_06C4,r3            /* 061A: D32A */
.L_061C:
	mov r2,r7                   /* 061C: 6723 */
	mov.l .L_06C8,r4            /* 061E: D42A */
.L_0620:
	mov.w @r1+,r0               /* 0620: 6015 */
	mov.l .L_06B0,r8            /* 0622: D823 */
	and r8,r0                   /* 0624: 2089 */
	mov r0,r8                   /* 0626: 6803 */
	shll16 r0                   /* 0628: 4028 */
	or r8,r0                    /* 062A: 208B */
	mov r7,r8                   /* 062C: 6873 */
	mov.l .L_06BC,r5            /* 062E: D523 */
.L_0630:
	mov r8,r9                   /* 0630: 6983 */
	mov.l .L_06C8,r6            /* 0632: D625 */
.L_0634:
	mov.l r0,@r9                /* 0634: 2902 */
	add #4,r9                   /* 0636: 7904 */
	dt r6                       /* 0638: 4610 */
	bf .L_0634                  /* 063A: 8BFB */
	mov.l .L_06A4,r10           /* 063C: DA19 */
	add r10,r8                  /* 063E: 38AC */
	dt r5                       /* 0640: 4510 */
	bf .L_0630                  /* 0642: 8BF5 */
	mov.l .L_06BC,r0            /* 0644: D01D */
	add r0,r7                   /* 0646: 370C */
	dt r4                       /* 0648: 4410 */
	bf .L_0620                  /* 064A: 8BE9 */
	mov.l .L_0700,r0            /* 064C: D02C */
	add r0,r2                   /* 064E: 320C */
	dt r3                       /* 0650: 4310 */
	bf .L_061C                  /* 0652: 8BE3 */
.L_0654:
	mov.l .L_0704,r4            /* 0654: D42B */
	mov.l .L_06C0,r5            /* 0656: D51A */
.L_0658:
	mov.l @r4+,r0               /* 0658: 6046 */
	mov.l .L_0708,r2            /* 065A: D22B */
	mov.l r0,@r2                /* 065C: 2202 */
	mov.l @r4+,r0               /* 065E: 6046 */
	add #4,r2                   /* 0660: 7204 */
	mov.l r0,@r2                /* 0662: 2202 */
	mov.l .L_070C,r0            /* 0664: D029 */
	mov.l .L_0694,r1            /* 0666: D10B */
	jsr @r1                     /* 0668: 410B */
	nop                         /* 066A: 0009 */
	dt r5                       /* 066C: 4510 */
	bf .L_0658                  /* 066E: 8BF3 */
	bra .L_0654                 /* 0670: AFF0 */
	nop                         /* 0672: 0009 */
.L_0674:
	.long gfx_draw_string       /* 0674 */
.L_0678:
	.long g_str_error01         /* 0678 */
.L_067C:
	.long 0xA5041200            /* 067C */
.L_0680:
	.long 0x00000008            /* 0680 */
.L_0684:
	.long g_str_cart_fatal_error/* 0684 */
.L_0688:
	.long 0xA504B060            /* 0688 */
.L_068C:
	.long 0x00000022            /* 068C */
.L_0690:
	.long 0x000000B4            /* 0690 */
.L_0694:
	.long gfx_wait_vsync_n      /* 0694 */
.L_0698:
	.long 0xA5096000            /* 0698 */
.L_069C:
	.long 0x00025800            /* 069C */
.L_06A0:
	.long 0x10821082            /* 06A0 */
.L_06A4:
	.long 0x00000500            /* 06A4 */
.L_06A8:
	.long 0x00000015            /* 06A8 */
.L_06AC:
	.long 0x000001E0            /* 06AC */
.L_06B0:
	.long 0x0000FFFF            /* 06B0 */
.L_06B4:
	.long 0x00000001            /* 06B4 */
.L_06B8:
	.long 0xFFFF0000            /* 06B8 */
.L_06BC:
	.long 0x00000040            /* 06BC */
.L_06C0:
	.long 0x00000002            /* 06C0 */
.L_06C4:
	.long 0x00000004            /* 06C4 */
.L_06C8:
	.long 0x00000010            /* 06C8 */
.L_06CC:
	.long 0x00000003            /* 06CC */
.L_06D0:
	.long 0x528A528A            /* 06D0 */
.L_06D4:
	.long 0xAD55AD55            /* 06D4 */
.L_06D8:
	.long 0x00000140            /* 06D8 */
.L_06DC:
	.long 0x0000A000            /* 06DC */
.L_06E0:
	.long rom_sysx_table        /* 06E0 */
.L_06E4:
	.long 0xA50C86C0            /* 06E4 */
.L_06E8:
	.long 0x000000A2            /* 06E8 */
.L_06EC:
	.long 0xFFFFFFFF            /* 06EC */
.L_06F0:
	.long 0x00000060            /* 06F0 */
.L_06F4:
	.long 0xA5192000            /* 06F4 */
.L_06F8:
	.long tbl_error01_color_bars/* 06F8 */
.L_06FC:
	.long 0xA51B5080            /* 06FC */
.L_0700:
	.long 0x00014000            /* 0700 */
.L_0704:
	.long tbl_error01_blink_sof /* 0704 */
.L_0708:
	.long 0xA05F8050            /* 0708 */
.L_070C:
	.long 0x00000258            /* 070C */
	.word 0xAFFE                /* 0710 */
	.word 0x0009                /* 0712 */

	.global tbl_error01_color_bars
tbl_error01_color_bars:
	.word 0xF800                /* 0714 */
	.word 0xE800                /* 0716 */
	.word 0xD800                /* 0718 */
	.word 0xC800                /* 071A */
	.word 0xB800                /* 071C */
	.word 0xA800                /* 071E */
	.word 0x9800                /* 0720 */
	.word 0x8800                /* 0722 */
	.word 0x7800                /* 0724 */
	.word 0x6800                /* 0726 */
	.word 0x5800                /* 0728 */
	.word 0x4800                /* 072A */
	.word 0x3800                /* 072C */
	.word 0x2800                /* 072E */
	.word 0x1800                /* 0730 */
	.word 0x0800                /* 0732 */
	.word 0x07E0                /* 0734 */
	.word 0x07A0                /* 0736 */
	.word 0x0760                /* 0738 */
	.word 0x06E0                /* 073A */
	.word 0x0660                /* 073C */
	.word 0x05E0                /* 073E */
	.word 0x0560                /* 0740 */
	.word 0x04E0                /* 0742 */
	.word 0x0460                /* 0744 */
	.word 0x03E0                /* 0746 */
	.word 0x0360                /* 0748 */
	.word 0x02E0                /* 074A */
	.word 0x0260                /* 074C */
	.word 0x01E0                /* 074E */
	.word 0x0160                /* 0750 */
	.word 0x00E0                /* 0752 */
	.word 0x001F                /* 0754 */
	.word 0x001D                /* 0756 */
	.word 0x001B                /* 0758 */
	.word 0x0019                /* 075A */
	.word 0x0017                /* 075C */
	.word 0x0015                /* 075E */
	.word 0x0013                /* 0760 */
	.word 0x0011                /* 0762 */
	.word 0x000F                /* 0764 */
	.word 0x000D                /* 0766 */
	.word 0x000B                /* 0768 */
	.word 0x0009                /* 076A */
	.word 0x0007                /* 076C */
	.word 0x0005                /* 076E */
	.word 0x0003                /* 0770 */
	.word 0x0001                /* 0772 */
	.word 0xFFFF                /* 0774 */
	.word 0xEFBD                /* 0776 */
	.word 0xDF7B                /* 0778 */
	.word 0xCEF9                /* 077A */
	.word 0xBE77                /* 077C */
	.word 0xADF5                /* 077E */
	.word 0x9D73                /* 0780 */
	.word 0x8CF1                /* 0782 */
	.word 0x7C6F                /* 0784 */
	.word 0x6BED                /* 0786 */
	.word 0x5B6B                /* 0788 */
	.word 0x4AE9                /* 078A */
	.word 0x3A67                /* 078C */
	.word 0x29E5                /* 078E */
	.word 0x1963                /* 0790 */
	.word 0x08E1                /* 0792 */

	.global tbl_error01_blink_sof
tbl_error01_blink_sof:
	.word 0x6000                /* 0794 */
	.word 0x0009                /* 0796 */
	.word 0x6500                /* 0798 */
	.word 0x0009                /* 079A */
	.word 0x2000                /* 079C */
	.word 0x0019                /* 079E */
	.word 0x2500                /* 07A0 */
	.word 0x0019                /* 07A2 */

	.global boot_backup_check
boot_backup_check:
	mov.l .L_07BC,r1            /* 07A4: D105 */
	mov.l .L_07C0,r2            /* 07A6: D206 */
	mov #16,r3                  /* 07A8: E310 */
.L_07AA:
	mov.l @r1+,r0               /* 07AA: 6016 */
	mov.l @r2+,r4               /* 07AC: 6426 */
	cmp/eq r0,r4                /* 07AE: 3400 */
	bf .L_07C4                  /* 07B0: 8B08 */
	dt r3                       /* 07B2: 4310 */
	bf .L_07AA                  /* 07B4: 8BF9 */
	bra boot_launch_game        /* 07B6: A083 */
	nop                         /* 07B8: 0009 */
	.word 0x0000                /* 07BA */
.L_07BC:
	.long 0xA0018000            /* 07BC */
.L_07C0:
	.long 0xAC010010            /* 07C0 */
.L_07C4:
	mov.l .L_07EC,r11           /* 07C4: DB09 */
	mov.l .L_07F0,r1            /* 07C6: D10A */
	mov.l .L_07F4,r2            /* 07C8: D20A */
	mov.l .L_07F8,r3            /* 07CA: D30B */
	jsr @r11                    /* 07CC: 4B0B */
	nop                         /* 07CE: 0009 */
	mov.l .L_07FC,r1            /* 07D0: D10A */
	mov.l .L_0800,r2            /* 07D2: D20B */
	mov.l .L_0804,r3            /* 07D4: D30B */
	jsr @r11                    /* 07D6: 4B0B */
	nop                         /* 07D8: 0009 */
	mov.l .L_0808,r0            /* 07DA: D00B */
	mov.l .L_080C,r1            /* 07DC: D10B */
	mov.l .L_0810,r2            /* 07DE: D20C */
.L_07E0:
	mov.l r0,@r1                /* 07E0: 2102 */
	add #4,r1                   /* 07E2: 7104 */
	dt r2                       /* 07E4: 4210 */
	bf .L_07E0                  /* 07E6: 8BFB */
	bra .L_0814                 /* 07E8: A014 */
	nop                         /* 07EA: 0009 */
.L_07EC:
	.long gfx_draw_string       /* 07EC */
.L_07F0:
	.long g_str_notice          /* 07F0 */
.L_07F4:
	.long 0xA5041200            /* 07F4 */
.L_07F8:
	.long 0x00000006            /* 07F8 */
.L_07FC:
	.long g_str_backup_cleared  /* 07FC */
.L_0800:
	.long 0xA504B0C0            /* 0800 */
.L_0804:
	.long 0x0000001B            /* 0804 */
.L_0808:
	.long 0x00000000            /* 0808 */
.L_080C:
	.long 0xA0200000            /* 080C */
.L_0810:
	.long 0x00008000            /* 0810 */
.L_0814:
	mov.l .L_0840,r0            /* 0814: D00A */
	mov.l @r0+,r2               /* 0816: 6206 */
	mov.l @r0+,r3               /* 0818: 6306 */
	mov.l @r0+,r4               /* 081A: 6406 */
	mov.l @r0+,r5               /* 081C: 6506 */
	mov.l @r0+,r6               /* 081E: 6606 */
	mov.l @r0+,r7               /* 0820: 6706 */
.L_0822:
	mov.l @r0+,r1               /* 0822: 6106 */
	mov.b r3,@r2                /* 0824: 2230 */
	mov.b r2,@r3                /* 0826: 2320 */
	mov.b r4,@r2                /* 0828: 2240 */
	mov.b r3,@r2                /* 082A: 2230 */
	mov.b r2,@r3                /* 082C: 2320 */
	mov.b r6,@r1                /* 082E: 2160 */
.L_0830:
	mov.b @r1,r8                /* 0830: 6810 */
	cmp/eq r8,r5                /* 0832: 3580 */
	bf .L_0830                  /* 0834: 8BFC */
	dt r7                       /* 0836: 4710 */
	bf .L_0822                  /* 0838: 8BF3 */
	bra .L_0868                 /* 083A: A015 */
	nop                         /* 083C: 0009 */
	.word 0x0000                /* 083E */
.L_0840:
	.long tbl_flash_erase_params/* 0840 */

	.global tbl_flash_erase_params
tbl_flash_erase_params:
	.word 0x0555                /* 0844 */
	.word 0xA000                /* 0846 */
	.word 0x02AA                /* 0848 */
	.word 0xA000                /* 084A */
	.word 0x0080                /* 084C */
	.word 0x0000                /* 084E */
	.word 0xFFFF                /* 0850 */
	.word 0xFFFF                /* 0852 */
	.word 0x0030                /* 0854 */
	.word 0x0000                /* 0856 */
	.word 0x0003                /* 0858 */
	.word 0x0000                /* 085A */
	.word 0x0000                /* 085C */
	.word 0xA001                /* 085E */
	.word 0x8000                /* 0860 */
	.word 0xA001                /* 0862 */
	.word 0xC000                /* 0864 */
	.word 0xA001                /* 0866 */
.L_0868:
	mov.l .L_08A4,r2            /* 0868: D20E */
	mov.l .L_08A8,r3            /* 086A: D30F */
	mov.l .L_08AC,r4            /* 086C: D40F */
	mov.l .L_08B0,r5            /* 086E: D510 */
	mov #-86,r6                 /* 0870: E6AA */
	mov #85,r7                  /* 0872: E755 */
	mov #-96,r8                 /* 0874: E8A0 */
	mov #16,r9                  /* 0876: E910 */
.L_0878:
	mov.l @r2+,r0               /* 0878: 6026 */
	mov #4,r10                  /* 087A: EA04 */
.L_087C:
	mov.b r6,@r4                /* 087C: 2460 */
	mov.b r7,@r5                /* 087E: 2570 */
	mov.b r8,@r4                /* 0880: 2480 */
	mov.b r0,@r3                /* 0882: 2300 */
	mov.l .L_08B4,r1            /* 0884: D10B */
.L_0886:
	nop                         /* 0886: 0009 */
	dt r1                       /* 0888: 4110 */
	bf .L_0886                  /* 088A: 8BFC */
	add #1,r3                   /* 088C: 7301 */
	shlr8 r0                    /* 088E: 4019 */
	dt r10                      /* 0890: 4A10 */
	bf .L_087C                  /* 0892: 8BF3 */
	dt r9                       /* 0894: 4910 */
	bf .L_0878                  /* 0896: 8BEF */
	mov.l .L_08B8,r0            /* 0898: D007 */
	mov.l .L_08BC,r1            /* 089A: D108 */
	jsr @r1                     /* 089C: 410B */
	nop                         /* 089E: 0009 */
	bra boot_launch_game        /* 08A0: A00E */
	nop                         /* 08A2: 0009 */
.L_08A4:
	.long 0xAC010010            /* 08A4 */
.L_08A8:
	.long 0xA0018000            /* 08A8 */
.L_08AC:
	.long 0xA0000555            /* 08AC */
.L_08B0:
	.long 0xA00002AA            /* 08B0 */
.L_08B4:
	.long 0x00001FFF            /* 08B4 */
.L_08B8:
	.long 0x000000B4            /* 08B8 */
.L_08BC:
	.long gfx_wait_vsync_n      /* 08BC */

	.global boot_launch_game
boot_launch_game:
	mov.l .L_0918,r4            /* 08C0: D415 */
	mov.l .L_091C,r0            /* 08C2: D016 */
	add r0,r4                   /* 08C4: 340C */
	mov.l @r4,r2                /* 08C6: 6242 */
	shlr r2                     /* 08C8: 4201 */
	mov.l .L_0918,r4            /* 08CA: D413 */
	mov.l .L_0920,r0            /* 08CC: D014 */
	add r0,r4                   /* 08CE: 340C */
	mov.l @r4,r3                /* 08D0: 6342 */
	mov.l .L_0918,r4            /* 08D2: D411 */
	mov.l .L_0924,r0            /* 08D4: D013 */
	add r0,r4                   /* 08D6: 340C */
	mov.l @r4,r5                /* 08D8: 6542 */
	mov.l .L_0918,r4            /* 08DA: D40F */
	mov.l .L_0928,r0            /* 08DC: D012 */
	add r0,r4                   /* 08DE: 340C */
	mov.l @r4,r6                /* 08E0: 6642 */
	mov.l .L_092C,r1            /* 08E2: D112 */
	mov.l r2,@r1                /* 08E4: 2122 */
	add #4,r1                   /* 08E6: 7104 */
	shlr16 r2                   /* 08E8: 4229 */
	mov.l r2,@r1                /* 08EA: 2122 */
	mov.l .L_0930,r1            /* 08EC: D110 */
	mov.l r3,@r1                /* 08EE: 2132 */
	add #4,r1                   /* 08F0: 7104 */
	mov.l r5,@r1                /* 08F2: 2152 */
	add #4,r1                   /* 08F4: 7104 */
	mov #1,r0                   /* 08F6: E001 */
	mov.l r0,@r1                /* 08F8: 2102 */
	add #8,r1                   /* 08FA: 7108 */
	mov.l r0,@r1                /* 08FC: 2102 */
	add #4,r1                   /* 08FE: 7104 */
	mov.l r0,@r1                /* 0900: 2102 */
.L_0902:
	nop                         /* 0902: 0009 */
	nop                         /* 0904: 0009 */
	mov.l @r1,r0                /* 0906: 6012 */
	tst #1,r0                   /* 0908: C801 */
	bf .L_0902                  /* 090A: 8BFA */
	add #-4,r1                  /* 090C: 71FC */
	mov #0,r0                   /* 090E: E000 */
	mov.l r0,@r1                /* 0910: 2102 */
	bra .L_0948                 /* 0912: A019 */
	nop                         /* 0914: 0009 */
	.word 0x0000                /* 0916 */
.L_0918:
	.long 0xAC010000            /* 0918 */
.L_091C:
	.long 0x00000060            /* 091C */
.L_0920:
	.long 0x00000064            /* 0920 */
.L_0924:
	.long 0x00000068            /* 0924 */
.L_0928:
	.long 0x0000006C            /* 0928 */
.L_092C:
	.long 0xA05F7000            /* 092C */
.L_0930:
	.long 0xA05F7404            /* 0930 */
	.word 0xD102                /* 0934 */
	.word 0xD003                /* 0936 */
	.word 0x2102                /* 0938 */
	.word 0xAFFE                /* 093A */
	.word 0x0009                /* 093C */
	.word 0x0000                /* 093E */
	.word 0x8040                /* 0940 */
	.word 0xA05F                /* 0942 */
	.word 0xFF00                /* 0944 */
	.word 0x00FF                /* 0946 */
.L_0948:
	mov.l .L_096C,r2            /* 0948: D208 */
	mov.l .L_0970,r1            /* 094A: D109 */
	mov.l r1,@r2                /* 094C: 2212 */
	nop                         /* 094E: 0009 */
	nop                         /* 0950: 0009 */
	nop                         /* 0952: 0009 */
	nop                         /* 0954: 0009 */
	nop                         /* 0956: 0009 */
	nop                         /* 0958: 0009 */
	nop                         /* 095A: 0009 */
	nop                         /* 095C: 0009 */
	mov.l .L_0974,r0            /* 095E: D005 */
	ldc r0,sr                   /* 0960: 400E */
	mov.l .L_0978,r0            /* 0962: D005 */
	or r6,r0                    /* 0964: 206B */
	jmp @r0                     /* 0966: 402B */
	nop                         /* 0968: 0009 */
	.word 0x0000                /* 096A */
.L_096C:
	.long 0xFF00001C            /* 096C */
.L_0970:
	.long 0x00000808            /* 0970 */
.L_0974:
	.long 0x700000F0            /* 0974 */
.L_0978:
	.long 0xA0000000 + boot_reset/* 0978 */

	.global gfx_wait_vsync_n
gfx_wait_vsync_n:
	mov.l .L_0994,r1            /* 097C: D105 */
	mov.l .L_0998,r2            /* 097E: D206 */
.L_0980:
	mov.l @r1,r3                /* 0980: 6312 */
	tst r2,r3                   /* 0982: 2328 */
	bf .L_0980                  /* 0984: 8BFC */
.L_0986:
	mov.l @r1,r3                /* 0986: 6312 */
	tst r2,r3                   /* 0988: 2328 */
	bt .L_0986                  /* 098A: 89FC */
	dt r0                       /* 098C: 4010 */
	bf .L_0980                  /* 098E: 8BF7 */
	rts                         /* 0990: 000B */
	nop                         /* 0992: 0009 */
.L_0994:
	.long 0xA05F810C            /* 0994 */
.L_0998:
	.long 0x00002000            /* 0998 */

	.global gfx_draw_string
gfx_draw_string:
	mov.b @r1+,r8               /* 099C: 6814 */
	mov.l .L_09E4,r0            /* 099E: D011 */
	and r0,r8                   /* 09A0: 2809 */
	mov #32,r0                  /* 09A2: E020 */
	sub r0,r8                   /* 09A4: 3808 */
	shll2 r8                    /* 09A6: 4808 */
	shll2 r8                    /* 09A8: 4808 */
	shll r8                     /* 09AA: 4800 */
	mov.l .L_09E8,r0            /* 09AC: D00E */
	add r0,r8                   /* 09AE: 380C */
	mov r2,r6                   /* 09B0: 6623 */
	mov #16,r4                  /* 09B2: E410 */
.L_09B4:
	mov r6,r7                   /* 09B4: 6763 */
	mov.w @r8+,r9               /* 09B6: 6985 */
	mov.l .L_09EC,r10           /* 09B8: DA0C */
	mov #16,r5                  /* 09BA: E510 */
.L_09BC:
	mov.l .L_09F0,r0            /* 09BC: D00C */
	tst r10,r9                  /* 09BE: 29A8 */
	bt .L_09C4                  /* 09C0: 8900 */
	mov.l .L_09F4,r0            /* 09C2: D00C */
.L_09C4:
	mov.w r0,@r7                /* 09C4: 2701 */
	add #2,r7                   /* 09C6: 7702 */
	shlr r10                    /* 09C8: 4A01 */
	dt r5                       /* 09CA: 4510 */
	bf .L_09BC                  /* 09CC: 8BF6 */
	mov.l .L_09F8,r0            /* 09CE: D00A */
	add r0,r6                   /* 09D0: 360C */
	dt r4                       /* 09D2: 4410 */
	bf .L_09B4                  /* 09D4: 8BEE */
	mov.l .L_09FC,r0            /* 09D6: D009 */
	add r0,r2                   /* 09D8: 320C */
	dt r3                       /* 09DA: 4310 */
	bf gfx_draw_string          /* 09DC: 8BDE */
	rts                         /* 09DE: 000B */
	nop                         /* 09E0: 0009 */
	.word 0x0000                /* 09E2 */
.L_09E4:
	.long 0x000000FF            /* 09E4 */
.L_09E8:
	.long rom_font16            /* 09E8 */
.L_09EC:
	.long 0x00008000            /* 09EC */
.L_09F0:
	.long 0x0000528A            /* 09F0 */
.L_09F4:
	.long 0x0000FFFF            /* 09F4 */
.L_09F8:
	.long 0x00000500            /* 09F8 */
.L_09FC:
	.long 0x00000020            /* 09FC */

/* ---- datos de la ROM original (no versionados) ---- */

	.global rom_sysx_table
rom_sysx_table:	/* 0x00A00: "SYSTEM_X_APP" + tablas de registros (boot_regtable_init) */
	.incbin "baserom.bin", 0xA00, 0x10

	.global g_reg_tbl1_count_and_ptrs
g_reg_tbl1_count_and_ptrs:	/* 0x00A10 */
	.incbin "baserom.bin", 0xA10, 0x70

	.global g_reg_tbl1_values
g_reg_tbl1_values:	/* 0x00A80 */
	.incbin "baserom.bin", 0xA80, 0x6C

	.global g_reg_tbl2_count_and_ptrs
g_reg_tbl2_count_and_ptrs:	/* 0x00AEC */
	.incbin "baserom.bin", 0xAEC, 0x54

	.global g_pvr_cfg_table_case0
g_pvr_cfg_table_case0:	/* 0x00B40 */
	.incbin "baserom.bin", 0xB40, 0x50

	.global g_pvr_cfg_table_case123
g_pvr_cfg_table_case123:	/* 0x00B90 */
	.incbin "baserom.bin", 0xB90, 0x50

	.global rom_strings
rom_strings:	/* 0x00BE0: copyright y mensajes (ERROR 00/01, NOTICE) */
	.incbin "baserom.bin", 0xBE0, 0x54

	.global g_str_error00
g_str_error00:	/* 0x00C34 */
	.incbin "baserom.bin", 0xC34, 0x8

	.global g_str_mainmem_error
g_str_mainmem_error:	/* 0x00C3C */
	.incbin "baserom.bin", 0xC3C, 0x11

	.global g_str_error01
g_str_error01:	/* 0x00C4D: "ERROR 01" */
	.incbin "baserom.bin", 0xC4D, 0x8

	.global g_str_cart_fatal_error
g_str_cart_fatal_error:	/* 0x00C55: "ROM CARTRIDGE INCLUDES FATAL ERROR" */
	.incbin "baserom.bin", 0xC55, 0x22

	.global g_str_notice
g_str_notice:	/* 0x00C77: "NOTICE" */
	.incbin "baserom.bin", 0xC77, 0x6

	.global g_str_backup_cleared
g_str_backup_cleared:	/* 0x00C7D: "ALL BACKUP DATA WAS CLEARED" */
	.incbin "baserom.bin", 0xC7D, 0x1B

	.global rom_font16
rom_font16:	/* 0x00C98: fuente 16x16 1bpp, glifo (c-0x20)*0x20 */
	.incbin "baserom.bin", 0xC98, 0x800

	.global rom_logo_img1
rom_logo_img1:	/* 0x01498: logo 60x72 16bpp */
	.incbin "baserom.bin", 0x1498, 0x4380

	.global rom_logo_img2
rom_logo_img2:	/* 0x05818: logo 88x48 16bpp */
	.incbin "baserom.bin", 0x5818, 0x4200

	.global rom_logo_img3
rom_logo_img3:	/* 0x09A18: logo 16x16 16bpp y datos hasta el Bloque X */
	.incbin "baserom.bin", 0x9A18, 0x404

	.global rom_block_x
rom_block_x:	/* 0x09E1C: Bloque X: código C + syscalls. Nunca se ejecuta; probablemente
	   restos de la herramienta que grabó la BIOS (docs/decomp/bios/rom_regions.md) */
	.incbin "baserom.bin", 0x9E1C, 0x8B0

	.global rom_unknown_a6cc
rom_unknown_a6cc:	/* 0x0A6CC: ~22 KB sin identificar; nadie los lee (docs/decomp/bios/rom_regions.md) */
	.incbin "baserom.bin", 0xA6CC, 0x5934

	.global rom_flash_game
rom_flash_game:	/* 0x10000: flash GAME, 32 KB (la BIOS lo borra en NOTICE) */
	.incbin "baserom.bin", 0x10000, 0x8000

	.global rom_flash_reserved
rom_flash_reserved:	/* 0x18000: flash RESERVED, 8 KB: ID del último cart */
	.incbin "baserom.bin", 0x18000, 0x2000

	.global rom_flash_factory
rom_flash_factory:	/* 0x1A000: flash FACTORY, 8 KB, protegido: registro de fábrica de la placa */
	.incbin "baserom.bin", 0x1A000, 0x2000

	.global rom_flash_user
rom_flash_user:	/* 0x1C000: flash USER, 16 KB (la BIOS lo borra en NOTICE) */
	.incbin "baserom.bin", 0x1C000, 0x4000
