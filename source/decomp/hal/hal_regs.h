/*
 * hal_regs.h — direcciones de registros de hardware, con los nombres de flycast
 * (~/Coding/flycast: core/hw/holly/sb.h, core/hw/pvr/pvr_regs.h,
 * core/hw/naomi/atomiswave.cpp, core/hw/sh4/modules/). Se usan con hal_mmio.h.
 *
 * Forma de la dirección: la que usa el código original (P2 = 0xA0000000 | física
 * para Holly/PVR/AW; área P4 0xFFxxxxxx para los módulos on-chip del SH-4).
 * Agregar registros aquí a medida que los lotes los necesiten, ordenados por dirección.
 */
#ifndef HAL_REGS_H
#define HAL_REGS_H

/* --- SH-4 on-chip (P4) --- */
#define SH4_CCR          0xFF00001Cu  /* Cache Control Register */
#define SH4_BCR1         0xFF800000u
#define SH4_BCR2         0xFF800004u  /* 16 bit */
#define SH4_WCR1         0xFF800008u
#define SH4_WCR2         0xFF80000Cu
#define SH4_WCR3         0xFF800010u
#define SH4_MCR          0xFF800014u
#define SH4_RTCSR        0xFF80001Cu  /* 16 bit, escritura con 0xA5 en el byte alto */
#define SH4_RTCNT        0xFF800020u  /* 16 bit, idem */

/*
 * TMU del SH-4. TCNT0 es la base de tiempo del juego: timer_get_ticks
 * (0x8C021DFE) devuelve `~TCNT0`, porque el contador DESCUENTA y el
 * complemento lo vuelve ascendente. Ver docs/decomp/kofxi/timer.md.
 * El prescaler de TCR0 no se ha leído todavía, así que la frecuencia real
 * de TCNT0 sigue sin confirmar.
 */
#define SH4_TMU_TOCR     0xFFD80000u  /* control de salida */
#define SH4_TMU_TSTR     0xFFD80004u  /* arranque de los tres canales */
#define SH4_TMU_TCOR0    0xFFD80008u  /* valor de recarga del canal 0 */
#define SH4_TMU_TCNT0    0xFFD8000Cu  /* contador del canal 0 (descuenta) */
#define SH4_TMU_TCR0     0xFFD80010u  /* control del canal 0, incl. prescaler */
#define SH4_RTCOR        0xFF800024u  /* 16 bit, idem */
#define SH4_RFCR         0xFF800028u  /* 16 bit, escritura con 0xA4 en bits 15:10 */
#define SH4_PDTRA        0xFF800030u  /* 16 bit; bits 9:8 = tipo de cable de video */
#define SH4_SDMR3_BASE   0xFF940000u  /* escritura de 8 bits: la dirección codifica el modo */
#define SH4_DMAC_SAR2    0xFFA00020u  /* origen del canal 2 */
#define SH4_DMAC_DMATCR2 0xFFA00028u  /* cuenta de transferencias del canal 2 */
#define SH4_DMAC_CHCR2   0xFFA0002Cu  /* control del canal 2 del DMAC; bits 1:0 = DE/TE */
#define SH4_DMAOR        0xFFA00040u

/* --- Atomiswave cart board (awcartridge.cpp / awave_regs.h) --- */
#define AW_EPR_OFFSETL   0xA05F7000u  /* offset (word lo) dentro de EPR-ROM del cart para el siguiente GD-DMA/PIO */
#define AW_EPR_OFFSETH   0xA05F7004u  /* offset (word hi) idem; boot_hw_init pone ambos a 0 = inicio del EPR-ROM (header) antes del GD-DMA */
#define AW_MPR_RECORD_INDEX 0xA05F700Cu
#define AW_MPR_FIRST_FILE_INDEX 0xA05F7010u  /* índice del primer archivo del record MPR actual (loader MPR_FILE, 0x8C03F218) */
#define AW_MPR_FILE_OFFSETL 0xA05F7014u  /* offset (word lo) dentro del archivo MPR para el siguiente GD-DMA/PIO */
#define AW_MPR_FILE_OFFSETH 0xA05F7018u  /* offset (word hi) idem */
#define AW_PIO_DATA      0xA05F7080u  /* acceso PIO directo (sin DMA) al espacio de la placa de cart, usado para reprogramar flash */

/* --- Flash AMD de la BIOS (aliases P2; comandos de 8 bits) --- */
#define BIOS_FLASH_CMD_UNLOCK1 0xA0000555u
#define BIOS_FLASH_CMD_UNLOCK2 0xA00002AAu
#define BIOS_FLASH_BACKUP_ID   0xA0018000u

/* --- System bus (Holly SB_*) --- */
#define SB_GDSTAR        0xA05F7404u  /* GD-DMA start address (destino SDRAM) */
#define SB_GDLEN         0xA05F7408u  /* GD-DMA length */
#define SB_GDDIR         0xA05F740Cu  /* GD-DMA direction */
#define SB_GDEN          0xA05F7414u  /* GD-DMA enable */
#define SB_GDST          0xA05F7418u  /* GD-DMA start; bit0 = busy, se hace poll hasta que se limpia */

/*
 * Mascaras de interrupcion del System Bus de Holly. Las usa
 * registry_register_handler (0x8C0390FC) cuando se registra un handler con
 * priority == 0x10, que es el sentinela de "esto es una IRQ de hardware
 * real": decodifica (id>>8) en {9,A,B,C} y pone un bit en el registro
 * correspondiente. Ver docs/decomp/kofxi/registry.md.
 *
 * Cuidado con IML4EXT vs IML4ERR: son registros distintos y contiguos, y
 * confundirlos cambia la clase de interrupcion. El juego usa EXT, no ERR.
 */
/*
 * Estado de interrupciones de Holly. Escribir un bit lo LIMPIA (acknowledge):
 * confirmado por gfx_irq_handler (0x8C042AA0), que hace `*reg = bits` para
 * reconocer cada una de sus 14 fuentes. Ver docs/decomp/kofxi/registry.md.
 */
#define SB_ISTNRM        0xA05F6900u  /* estado, interrupciones normales */
#define SB_ISTEXT        0xA05F6904u  /* estado, interrupciones externas */
#define SB_ISTERR        0xA05F6908u  /* estado, interrupciones de error */

#define SB_IML4NRM       0xA05F6920u  /* nivel 4, interrupciones normales */
#define SB_IML4EXT       0xA05F6924u  /* nivel 4, interrupciones EXTERNAS */
#define SB_IML4ERR       0xA05F6928u  /* nivel 4, interrupciones de error */
#define SB_IML6NRM       0xA05F6930u  /* nivel 6, interrupciones normales */
#define SB_IML6EXT       0xA05F6934u  /* nivel 6, interrupciones externas */
#define SB_IML6ERR       0xA05F6938u  /* nivel 6, interrupciones de error */

/* Canal 2 del DMAC hacia Holly (TA/texturas) y PVR-DMA (sb.h de flycast). */
#define SB_C2DSTAT       0xA05F6800u  /* destino del ch2-DMA */
#define SB_C2DLEN        0xA05F6804u  /* longitud del ch2-DMA */
#define SB_C2DST         0xA05F6808u  /* arranque del ch2-DMA */
#define SB_PDSTAP        0xA05F7C00u  /* PVR-DMA: dirección en el PVR */
#define SB_PDSTAR        0xA05F7C04u  /* PVR-DMA: dirección en la RAM */
#define SB_PDLEN         0xA05F7C08u
#define SB_PDDIR         0xA05F7C0Cu
#define SB_PDTSEL        0xA05F7C10u
#define SB_PDEN          0xA05F7C14u
#define SB_PDST          0xA05F7C18u
#define SB_PDAPRO        0xA05F7C80u  /* rango de direcciones protegido */
#define SB_G1RRC         0xA05F7480u
#define SB_G1RWC         0xA05F7484u
#define SB_G1FRC         0xA05F7488u
#define SB_G1FWC         0xA05F748Cu
#define SB_G1CRC         0xA05F7490u
#define SB_G1CWC         0xA05F7494u
#define SB_G1GDRC        0xA05F74A0u
#define SB_G1GDWC        0xA05F74A4u
#define SB_GDAPRO        0xA05F74B8u
#define SB_GDUNLOCK      0xA05F74E4u  /* flycast: sb_write_gdrom_unlock ("bios checksumming") */

/* --- PVR2 / video --- */
#define PVR_SOFTRESET    0xA05F8008u
#define PVR_VO_BORDER_COL 0xA05F8040u
#define PVR_FB_R_CTRL    0xA05F8044u
#define PVR_FB_W_CTRL    0xA05F8048u
#define PVR_FB_R_SOF1    0xA05F8050u
#define PVR_FB_R_SOF2    0xA05F8054u
#define PVR_VO_CONTROL   0xA05F80E8u
#define PVR_SPG_STATUS   0xA05F810Cu
#define PVR_SPG_STATUS_VSYNC 0x2000u
#define PVR_PT_ALPHA_REF 0xA05F811Cu  /* alpha de referencia para polígonos punch-through */

/* --- Atomiswave --- */
#define AW_COIN_INPUT    0xA0600280u  /* bits dcba = monedas 1P..4P, activas en bajo; ab==0 -> saltar test de RAM */

/* --- Memoria --- */
#define VRAM64_BASE      0xA5000000u  /* VRAM, acceso de 64 bits (framebuffer) */
#define SDRAM_P2_BASE    0xAC000000u

#endif /* HAL_REGS_H */
