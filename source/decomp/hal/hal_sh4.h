/*
 * hal_sh4.h — operaciones de CPU del SH-4 que no son acceso a un registro
 * mapeado en memoria (eso es hal_mmio.h/hal_regs.h). El bootrom Atomiswave
 * las usa para tocar estado interno del núcleo directamente con
 * instrucciones privilegiadas.
 *
 * Igual que el resto de la HAL: solo declaraciones aquí, sin implementación
 * por plataforma todavía.
 */
#ifndef HAL_SH4_H
#define HAL_SH4_H

#include <stdint.h>

#include "hal_common.h"

/*
 * hal_sh4_write_sr — reemplaza `ldc rN,SR`. Escribe el registro de estado
 * completo (incluye IMASK bits 4-7, el bit que el bootrom usa para
 * enmascarar interrupciones antes de tocar el BSC en boot_bsc_sdram_init,
 * 0x00000084: `ldc r0,SR` con r0=0x700000F0).
 */
void hal_sh4_write_sr(uint32_t value);

/*
 * hal_sh4_read_sr — reemplaza `stc SR,rN`. KOF XI lo usa en kofxi_start
 * (0x8C010042) para el read/modify/write que fija IMASK:
 * `SR = (SR & 0xFFFFFF0F) | 0xF0`.
 */
uint32_t hal_sh4_read_sr(void);

/*
 * hal_sh4_write_vbr — reemplaza `ldc rN,VBR` (base de la tabla de vectores de
 * excepción). KOF XI lo usa en kofxi_start (0x8C0100BC) con
 * VBR = 0x8C00F400.
 */
void hal_sh4_write_vbr(uint32_t value);

/*
 * hal_sh4_read_vbr — reemplaza `stc VBR,rN`. KOF XI lo usa en
 * registry_register_handler (0x8C0390FC) para instalar el trampolín de IRQ en
 * una tabla relativa a VBR: `*(VBR + 0x224)` o `*(VBR + 0x22C)`.
 */
uint32_t hal_sh4_read_vbr(void);

/*
 * hal_sh4_write_fpscr — reemplaza `lds rN,FPSCR` (control de la FPU: bits PR
 * de precisión y SZ de tamaño de transferencia). KOF XI lo usa en kofxi_start
 * (0x8C0100C0) con FPSCR = 0x00040000, es decir PR = 1: la FPU trabaja en
 * doble precisión. Importa para el port: las operaciones de punto flotante
 * del juego heredan ese modo.
 */
void hal_sh4_write_fpscr(uint32_t value);

/*
 * hal_sh4_set_stack_pointer — reemplaza un `mov rN,r15` que instala una pila
 * nueva (no un ajuste de marco, que el C modela solo). KOF XI lo hace tres
 * veces durante el arranque: pila temporal sin caché 0xAC00F400
 * (0x8C01005E), luego 0x8C00F400 (0x8C0100B8) y por último la definitiva
 * 0x8C00F000 leída de *0x8C1164B4 (0x8C01021C).
 *
 * En un port host la pila es la del host, así que la implementación puede
 * ignorar el valor; se declara para que el C conserve el acceso y su orden,
 * y para que la HAL stub pueda comprobar la secuencia.
 */
void hal_sh4_set_stack_pointer(uint32_t value);

/* Contrato de FUN_8c04eb9a (KOF XI): invalidación D-cache, sin writeback.
 * Invalida las líneas que intersectan [addr, addr+length), sin escribir
 * datos sucios sobre el destino DMA. length == 0: ninguna operación.
 * El helper original usa ocbi para length < 0x30000 y un camino de tags
 * de caché para rangos mayores; esos detalles son responsabilidad backend.
 * Un backend host coherente puede implementarlo como no-op. El helper SH-4
 * se abstrae aquí; no se considera una función adicional levantada.
 */
void hal_sh4_dcache_invalidate_range(uint32_t addr, uint32_t length);

/*
 * hal_sh4_sleep — reemplaza la instrucción `sleep` (detiene el core hasta la
 * próxima interrupción). No la ejecuta ningún bloque de boot_init.c: en
 * 0x00000204 (boot_regtable_init) el bootrom copia un `sleep` como DATO
 * (parte del stub de emergencia instalado en 0xAC000000, ver
 * docs/decomp/bios/boot_init.md bloque 4) sin ejecutarlo él mismo. Se
 * declara igual porque otros lotes del bootrom sí la ejecutan directamente.
 */
void hal_sh4_sleep(void);

/*
 * hal_sh4_jump_to — reemplaza un `jmp @rN` cuyo destino se calcula en
 * tiempo de ejecución (no es un salto fijo a la siguiente unidad lifted, que
 * se modela como tail call directo — ver decomp/CONVENTIONS.md). El bootrom
 * lo usa, por ejemplo, para el salto final al entry point del cartucho
 * (0x000008C0..0x00000968, otro lote: `jmp @r?` con r?=0xA0000000|entry leído
 * del header). NORETURN: nunca vuelve.
 */
void hal_sh4_jump_to(uint32_t addr) NORETURN;

/*
 * hal_sh4_halt — reemplaza un `bra .` (salto a sí mismo sin efectos): la CPU
 * queda en bucle para siempre. El bootrom lo usa tras mostrar ERROR 00
 * (0x000004EA). Como función de la HAL, una plataforma host puede detenerse
 * ahí en vez de quedar colgada (la HAL stub corta la corrida). NORETURN.
 */
void hal_sh4_halt(void) NORETURN;

#endif /* HAL_SH4_H */
