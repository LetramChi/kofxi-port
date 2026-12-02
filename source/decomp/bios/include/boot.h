/*
 * boot.h — prototipos de todas las unidades del flujo de arranque del bootrom
 * Atomiswave (bios0.ic23, 0x0000–0x0968). Ver docs/decomp/bios/README.md
 * (tabla "Flujo del boot") y docs/decomp/bios/boot_init.md.
 *
 * Cada unidad es un bloque de asm SH-4 sin prólogo ni `rts`: en el original
 * los bloques se encadenan con jmp/bra puro y nunca retornan. Se modelan
 * aquí como funciones C `NORETURN` que terminan en un tail call a la
 * siguiente unidad — ver decomp/CONVENTIONS.md, sección "Reglas para el C".
 *
 * Unidades ya lifted en decomp/bios/src/boot_init.c:
 *   0x0000 boot_reset · 0x005C boot_bootrom_readsweep ·
 *   0x0084 boot_bsc_sdram_init · 0x0204 boot_regtable_init
 *
 * Unidades de otros lotes: se declaran aquí para que cada unidad pueda
 * saltar a la siguiente. Actualizar la
 * firma si el lote que las implemente descubre parámetros/retorno distintos
 * — hasta entonces se asume `void f(void)` noreturn, como el resto del
 * bootrom.
 */
#ifndef BOOT_H
#define BOOT_H

#include "bios_common.h"

/* --- decomp/bios/src/boot_init.c --- */
void boot_reset(void) NORETURN;               /* 0x00000000 */
void boot_bootrom_readsweep(void) NORETURN;   /* 0x0000005C */
void boot_bsc_sdram_init(void) NORETURN;      /* 0x00000084 */
void boot_regtable_init(void) NORETURN;       /* 0x00000204 */

/* --- decomp/bios/src/boot_memtest.c --- */
void boot_memtest_run(void) NORETURN;         /* 0x000002C0 */

/* --- decomp/bios/src/boot_hw.c --- */
void boot_hw_init(void) NORETURN;             /* 0x00000350 */

/* --- decomp/bios/src/boot_video.c --- */
void boot_video_show_logo(void) NORETURN;     /* 0x000003D0 */
void boot_video_splash_wait(void) NORETURN;   /* 0x00000484 */

/* --- siguientes lotes (aún no escritas en C) --- */
extern void boot_cart_check(void) NORETURN;   /* 0x00000538 */
extern void boot_backup_check(void) NORETURN; /* 0x000007A4 */
extern void boot_launch_game(void) NORETURN;  /* 0x000008C0 */

#endif /* BOOT_H */
