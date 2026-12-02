/*
 * boot_init.c — arranque del bootrom Atomiswave (bios0.ic23), unidades
 * 0x0000-0x02A1. Fuente principal: docs/decomp/bios/boot_init.md (tablas
 * decodificadas leyendo roms/bios0.ic23 con python3, valores confirmados
 * contra ~/Coding/flycast). ASM de referencia:
 * decomp/_ghidra_export/bios/{00000000,0000005C,00000084,00000204}_*.asm
 *
 * Las 4 unidades son bloques de asm SH-4 sin prólogo ni `rts`: en el
 * original se encadenan con jmp/bra puro. Se modelan como funciones C
 * NORETURN que terminan en un tail call a la unidad siguiente (ver
 * decomp/CONVENTIONS.md).
 */

#include <stdint.h>

#include "bios_common.h"
#include "boot.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_rom.h"
#include "hal_sh4.h"

/* ------------------------------------------------------------------------
 * 0x00000000 | boot_reset | lifted
 * ------------------------------------------------------------------------
 * Vector de reset (corre en P2, 0xA0000000). Valores confirmados leyendo el
 * literal pool en ROM 0x38-0x5B (python3, ver boot_init.md):
 *   0x38/0x3C -> *0xFF80000C = 0x618066D8  (SH4_WCR2, Wait Control Register 2)
 *   0x40/0x44 -> *0xFF00001C = 0x0000090D  (SH4_CCR: OCE|CB|OCI|ICE|ICI,
 *                activa I-cache/D-cache copy-back e invalida ambas)
 *   0x48/0x4C -> *0xA05F74E4 = 0xA678-1 = 0xA677 (SB_GDUNLOCK, Holly/system
 *                bus; flycast: sb_write_gdrom_unlock, "GDROM unlock
 *                register, bios checksumming etc")
 *   0x50/0x54/0x58 -> jmp @((0x5C & 0x00FFFFFF) | 0x00000000): el AND/OR
 *                fuerza el target a la ventana P0 (0x0000005C) sin importar
 *                si el reset corrió desde el espejo P1/P2. El resultado es
 *                un valor fijo (0x5C) igual a boot_bootrom_readsweep, así
 *                que se modela directamente como el tail call de la unidad
 *                siguiente en vez de pasar por un hal_sh4_jump_to genérico.
 */

#define BOOT_RESET_WCR2_VAL     0x618066D8u /* ROM 0x3C */
#define BOOT_RESET_CCR_VAL      0x0000090Du /* ROM 0x44 */
#define BOOT_RESET_GDUNLOCK_VAL 0x0000A677u /* ROM 0x4C (0xA678) menos 1, calculado en asm */

void boot_reset(void)
{
    hal_mmio_write32(SH4_WCR2, BOOT_RESET_WCR2_VAL);
    hal_mmio_write32(SH4_CCR, BOOT_RESET_CCR_VAL);
    hal_mmio_write32(SB_GDUNLOCK, BOOT_RESET_GDUNLOCK_VAL);

    boot_bootrom_readsweep();
}

/* ------------------------------------------------------------------------
 * 0x0000005C | boot_bootrom_readsweep | lifted
 * ------------------------------------------------------------------------
 * Barrido de lectura secuencial (P2, sin caché) sobre el propio bootrom:
 * lee cada word desde 0xA0000080 hasta (sin incluir) 0xA000A678 y descarta
 * el valor (mov.l @r1,r0 sin uso posterior). Rango confirmado por el pool
 * ROM 0x74/0x78/0x7C (0x80 | 0xA0000000 .. 0xA678 | 0xA0000000).
 * Hipótesis abiertas sobre el propósito (ver boot_init.md): sacar la flash
 * de un estado de comando latente, o solo insumir tiempo de bus fijo. No se
 * puede decidir estáticamente.
 */

#define BOOTROM_READSWEEP_START 0xA0000080u
#define BOOTROM_READSWEEP_END   0xA000A678u /* límite exclusivo: última lectura en END-4 */

void boot_bootrom_readsweep(void)
{
    uint32_t addr = BOOTROM_READSWEEP_START;

    do {
        (void)hal_mmio_read32(addr); /* valor descartado, igual que el original */
        addr += 4u;
    } while (addr < BOOTROM_READSWEEP_END);

    boot_bsc_sdram_init();
}

/* ------------------------------------------------------------------------
 * 0x00000084 | boot_bsc_sdram_init | lifted
 * ------------------------------------------------------------------------
 * Enmascara interrupciones (SR = 0x700000F0) e inicializa el BSC completo
 * (BCR1/BCR2/WCR1-3/RTCSR/RTCOR/RTCNT/RFCR/MCR) con los valores fijos del
 * literal pool ROM 0x150-0x17B (struct BscRegValues, ver boot_init.md;
 * direcciones destino = struct BscRegAddrTable, ROM 0x124-0x14F — ambas
 * coinciden con las direcciones estándar SH7750 ya nombradas en
 * hal_regs.h). Dispara el "SDRAM mode register set" (SDMR3: escritura de 1
 * byte a una dirección en 0xFF940000-0xFF97FFFC cuyo VALOR codifica el
 * modo, el dato escrito no importa) y espera (poll) a que RFCR supere 8.
 *
 * IMPORTANTE (confirmado leyendo el ASM instrucción a instrucción, difiere
 * de una lectura superficial del decompilado de Ghidra): el bloque se
 * ejecuta dos veces pero NO es una repetición idéntica.
 *   - 1a pasada (0x88-0xE8): BCR1, BCR2, WCR1, WCR2, WCR3, RTCSR, RTCOR,
 *     RTCNT, RFCR, MCR&mask (0xFFFFFFFB), trigger SDMR3 (byte=0xFF), MCR sin
 *     máscara, poll RFCR>8.
 *   - 2a pasada (0xE0-0x116): MCR&mask, trigger SDMR3 (repite ambos, en ese
 *     orden, ANTES de los RTC esta vez), RTCSR, RTCOR, RTCNT, RFCR, MCR sin
 *     máscara, poll RFCR>8.
 */

#define BOOT_BSC_SR_INIT       0x700000F0u /* ROM 0x11C */

#define BOOT_BSC_BCR1_VAL      0xA3020008u /* ROM 0x150 -> SH4_BCR1 (32 bit) */
#define BOOT_BSC_BCR2_VAL      0x0001u     /* ROM 0x154 -> SH4_BCR2 (16 bit) */
#define BOOT_BSC_WCR1_VAL      0x01110111u /* ROM 0x158 -> SH4_WCR1 (32 bit) */
#define BOOT_BSC_WCR2_VAL      0x618066D8u /* ROM 0x15C -> SH4_WCR2 (32 bit, igual a boot_reset) */
#define BOOT_BSC_WCR3_VAL      0x07777777u /* ROM 0x160 -> SH4_WCR3 (32 bit) */
#define BOOT_BSC_RTCSR_VAL     0xA594u     /* ROM 0x164 -> SH4_RTCSR (16 bit, firma 0xA5) */
#define BOOT_BSC_RTCOR_VAL     0xA55Eu     /* ROM 0x168 -> SH4_RTCOR (16 bit, firma 0xA5) */
#define BOOT_BSC_RTCNT_VAL     0xA521u     /* ROM 0x16C -> SH4_RTCNT (16 bit, firma 0xA5) */
#define BOOT_BSC_RFCR_VAL      0x03ECu     /* ROM 0x170 -> SH4_RFCR (16 bit, sin firma 0xA4) */
#define BOOT_BSC_MCR_VAL       0xC00A0E24u /* ROM 0x174 -> SH4_MCR (32 bit) */
#define BOOT_BSC_MCR_MASK      0xFFFFFFFBu /* ROM 0x148 (campo mcr_mask de BscRegAddrTable) */
#define BOOT_BSC_SDMR3_TRIGGER_ADDR 0xFF940190u /* ROM 0x178: la dirección codifica el modo SDRAM */
#define BOOT_BSC_SDMR3_TRIGGER_VAL  0xFFu       /* mov #-1,r0 -> mov.b r0,@r2; el dato no importa */
#define BOOT_BSC_RFCR_POLL_THRESHOLD 8u /* cmp/hi r3,r0 con r3=8: espera hasta RFCR>8 */

void boot_bsc_sdram_init(void)
{
    hal_sh4_write_sr(BOOT_BSC_SR_INIT);

    /* 1a pasada */
    hal_mmio_write32(SH4_BCR1, BOOT_BSC_BCR1_VAL);
    hal_mmio_write16(SH4_BCR2, (uint16_t)BOOT_BSC_BCR2_VAL);
    hal_mmio_write32(SH4_WCR1, BOOT_BSC_WCR1_VAL);
    hal_mmio_write32(SH4_WCR2, BOOT_BSC_WCR2_VAL);
    hal_mmio_write32(SH4_WCR3, BOOT_BSC_WCR3_VAL);
    hal_mmio_write16(SH4_RTCSR, (uint16_t)BOOT_BSC_RTCSR_VAL);
    hal_mmio_write16(SH4_RTCOR, (uint16_t)BOOT_BSC_RTCOR_VAL);
    hal_mmio_write16(SH4_RTCNT, (uint16_t)BOOT_BSC_RTCNT_VAL);
    hal_mmio_write16(SH4_RFCR, (uint16_t)BOOT_BSC_RFCR_VAL);
    hal_mmio_write32(SH4_MCR, BOOT_BSC_MCR_VAL & BOOT_BSC_MCR_MASK);
    hal_mmio_write8(BOOT_BSC_SDMR3_TRIGGER_ADDR, BOOT_BSC_SDMR3_TRIGGER_VAL);
    hal_mmio_write32(SH4_MCR, BOOT_BSC_MCR_VAL);
    while (hal_mmio_read16(SH4_RFCR) <= BOOT_BSC_RFCR_POLL_THRESHOLD) {
        /* poll */
    }

    /* 2a pasada: repite MCR enmascarado + trigger SDMR3, esta vez ANTES de los RTC */
    hal_mmio_write32(SH4_MCR, BOOT_BSC_MCR_VAL & BOOT_BSC_MCR_MASK);
    hal_mmio_write8(BOOT_BSC_SDMR3_TRIGGER_ADDR, BOOT_BSC_SDMR3_TRIGGER_VAL);
    hal_mmio_write16(SH4_RTCSR, (uint16_t)BOOT_BSC_RTCSR_VAL);
    hal_mmio_write16(SH4_RTCOR, (uint16_t)BOOT_BSC_RTCOR_VAL);
    hal_mmio_write16(SH4_RTCNT, (uint16_t)BOOT_BSC_RTCNT_VAL);
    hal_mmio_write16(SH4_RFCR, (uint16_t)BOOT_BSC_RFCR_VAL);
    hal_mmio_write32(SH4_MCR, BOOT_BSC_MCR_VAL);
    while (hal_mmio_read16(SH4_RFCR) <= BOOT_BSC_RFCR_POLL_THRESHOLD) {
        /* poll */
    }

    boot_regtable_init();
}

/* ------------------------------------------------------------------------
 * 0x00000204 | boot_regtable_init | lifted
 * ------------------------------------------------------------------------
 * Seis bloques (ver docs/decomp/bios/boot_init.md para el detalle
 * registro-por-registro, ya confirmado contra ~/Coding/flycast):
 *
 * 1) 0x204-0x218: copia genérica tabla->registros. g_reg_tbl1_count_and_ptrs
 *    (ROM 0x0A10: dword count + `count` punteros destino) recibe los
 *    valores de g_reg_tbl1_values (ROM 0x0A80), uno a uno, todos con store
 *    de 32 bit. 27 registros Holly(SB)/G1-timing/PVR2/SH4-DMAC.
 *
 * 2) 0x21A-0x226: lee PDTRA (SH4_PDTRA, 16 bit) y aísla bits 9:8 = tipo de
 *    cable de video (config::Cable en flycast: 0/1=VGA, 2=RGB,
 *    3=Composite). Elige la tabla PVR2 de 20 registros (SPG/VO/FB) a
 *    aplicar en el bloque 3 y escribe un tag en PDTRA_TAG_DST_ADDR
 *    (0xA0702C00, registro propio de AW sin identificar — no aparece en
 *    flycast, ver boot_init.md).
 *      bits==0        -> tag=1,               tabla en ROM 0x0B40 (case "0")
 *      bits==2         -> tag=0x201,            tabla en ROM 0x0B90 (case "RGB")
 *      bits==1 o 3     -> tag=0x301,            tabla en ROM 0x0B90 (misma que RGB)
 *
 * 3) 0x26A-0x27C: copia genérica tabla->registros igual que el bloque 1,
 *    pero con g_reg_tbl2_count_and_ptrs (ROM 0x0AEC, 20 punteros PVR2) y la
 *    tabla de valores elegida en el bloque 2.
 *
 * 4) 0x27E-0x28C: copia 12 halfwords desde g_ram_stub_src (ROM 0x017C) a
 *    0xAC000000 (base física SDRAM), halfword a halfword. Los 24 bytes son
 *    instrucciones SH-4 válidas (nop*3; sleep; bra $-2; nop; 0;0; nop*2;
 *    rte; nop) — un stub mínimo de emergencia, no ejecutado por el
 *    bootrom mismo.
 *
 * 5) 0x28E-0x292: *PVR_VO_BORDER_COL = 0.
 *
 * 6) 0x294-0x2A0: lee AW_COIN_INPUT (32 bit) y prueba bits 0-1: si !=0
 *    (monedas 1P/2P no activas) -> boot_memtest_run (0x2C0); si ==0 (monedas
 *    activas) -> boot_hw_init (0x350), saltándose el test de RAM.
 */

#define REG_TBL1_COUNT_AND_PTRS_OFF 0x0A10u /* ROM: dword count + count punteros dest (uint32 LE) */
#define REG_TBL1_VALUES_OFF         0x0A80u /* ROM: count valores uint32 LE, mismo orden */

#define PDTRA_TAG_DST_ADDR 0xA0702C00u /* g_hw_mode_tag_dst: sin identificar, ver boot_init.md */

#define HW_MODE_TABLE0_OFF  0x0B40u /* g_hw_mode_table0, 20 dwords */
#define HW_MODE_TABLE13_OFF 0x0B90u /* g_hw_mode_table2 == g_hw_mode_table13, 20 dwords */
#define HW_MODE_TAG_CASE0   1u
#define HW_MODE_TAG_CASE2   0x201u
#define HW_MODE_TAG_CASE13  0x301u

#define REG_TBL2_COUNT_AND_PTRS_OFF 0x0AECu /* ROM: dword count + count punteros dest PVR2 */

#define RAM_STUB_SRC_OFF   0x017Cu    /* ROM: 12 halfwords LE (stub sleep/rte, ver arriba) */
#define RAM_STUB_DST_ADDR  0xAC000000u
#define RAM_STUB_HALFWORDS 12u

#define VO_BORDER_COL_VAL 0x00000000u

void boot_regtable_init(void)
{
    uint32_t i;
    uint32_t pdtra;
    uint32_t bits;
    uint32_t hw_tag;
    uint32_t hw_table_off;
    uint32_t coin;

    /* 1) tabla genérica #1: 27 registros Holly/G1/PVR2/SH4-DMAC */
    {
        uint32_t count1 = rom_rd_u32le(REG_TBL1_COUNT_AND_PTRS_OFF);
        for (i = 0; i < count1; i++) {
            uint32_t dest = rom_rd_u32le(REG_TBL1_COUNT_AND_PTRS_OFF + 4u + 4u * i);
            uint32_t value = rom_rd_u32le(REG_TBL1_VALUES_OFF + 4u * i);
            hal_mmio_write32(dest, value);
        }
    }

    /* 2) strap PDTRA bits 9:8 = tipo de cable de video -> elige tabla PVR2 */
    pdtra = hal_mmio_read16(SH4_PDTRA);
    bits = (pdtra >> 8) & 0x3u;
    if (bits == 0u) {
        hw_tag = HW_MODE_TAG_CASE0;
        hw_table_off = HW_MODE_TABLE0_OFF;
    } else if ((bits & 0x1u) == 0u) {
        /* bits == 2 (RGB) */
        hw_tag = HW_MODE_TAG_CASE2;
        hw_table_off = HW_MODE_TABLE13_OFF;
    } else {
        /* bits == 1 o 3 (VGA/Composite) */
        hw_tag = HW_MODE_TAG_CASE13;
        hw_table_off = HW_MODE_TABLE13_OFF;
    }
    hal_mmio_write32(PDTRA_TAG_DST_ADDR, hw_tag);

    /* 3) tabla genérica #2: 20 registros PVR2 (SPG/VO/FB), tabla según el cable */
    {
        uint32_t count2 = rom_rd_u32le(REG_TBL2_COUNT_AND_PTRS_OFF);
        for (i = 0; i < count2; i++) {
            uint32_t dest = rom_rd_u32le(REG_TBL2_COUNT_AND_PTRS_OFF + 4u + 4u * i);
            uint32_t value = rom_rd_u32le(hw_table_off + 4u * i);
            hal_mmio_write32(dest, value);
        }
    }

    /* 4) stub de emergencia sleep/rte a la base de SDRAM, halfword a halfword */
    for (i = 0; i < RAM_STUB_HALFWORDS; i++) {
        uint16_t w = rom_rd_u16le(RAM_STUB_SRC_OFF + 2u * i);
        hal_mmio_write16(RAM_STUB_DST_ADDR + 2u * i, w);
    }

    /* 5) VO_BORDER_COL = 0 */
    hal_mmio_write32(PVR_VO_BORDER_COL, VO_BORDER_COL_VAL);

    /* 6) lector de monedas JAMMA/EX-IO: bits 0-1 == 0 (monedas activas) -> salta el test de RAM */
    coin = hal_mmio_read32(AW_COIN_INPUT);
    if ((coin & 0x3u) != 0u) {
        boot_memtest_run();
    } else {
        boot_hw_init();
    }
}
