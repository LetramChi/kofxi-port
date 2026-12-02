/*
 * hal_host.h — backend real de `hal_mmio` y `hal_sh4` para un host moderno.
 *
 * Es la primera implementación de la HAL que no es un stub de tests: modela
 * el estado que el juego observa de verdad, en vez de registrar accesos y
 * devolver ceros.
 *
 * DELIBERADAMENTE SIN DEPENDENCIAS. C99 y nada más — ni SDL, ni hilos, ni
 * libc más allá de lo básico. La capa de SDL2 (`decomp/hal/sdl2/`) se
 * construye ENCIMA de ésta y solo aporta ventana, reloj de pared e input.
 * El motivo es que así la parte que importa (el modelo de registros y la
 * cadena de interrupciones) se puede probar headless, en CI, sin display.
 *
 * QUÉ MODELA, Y POR QUÉ ESOS Y NO OTROS
 *
 * Solo se modela el hardware cuyo comportamiento está DOCUMENTADO en este
 * repo a partir del binario. Lo demás se guarda en una tabla dispersa y se
 * cuenta, para que aparezca en cuanto el juego lo toque:
 *
 *  - TMU TCNT0 (0xFFD8000C): la base de tiempo del juego. `timer_get_ticks`
 *    (0x8C021DFE) devuelve `~TCNT0`, así que TCNT0 DESCUENTA y su
 *    complemento asciende. Ver docs/decomp/kofxi/timer.md.
 *  - SB_ISTNRM / SB_ISTERR: estado de interrupciones. Escribir un bit lo
 *    LIMPIA (acknowledge). Eso se sabe porque `gfx_irq_handler` (0x8C042AA0)
 *    hace exactamente `*reg = bits` para reconocer cada fuente.
 *    Ver docs/decomp/kofxi/registry.md.
 *  - SB_IML4NRM / IML4EXT / IML6NRM / IML6ERR: máscaras. Almacenamiento
 *    puro; su efecto está en qué interrupciones se entregan.
 *  - SR del SH-4, con el campo IMASK (bits 7:4), que el juego usa como
 *    sección crítica (`cart_io_set_irq_mask`, y en línea dentro de
 *    `registry_register_handler`).
 *
 * LO QUE NO MODELA, Y NO ES UN DESCUIDO
 *
 * Nada de PVR2, AICA ni el DMA del cart. Esos son el eje C de
 * docs/reports/distancia-a-la-meta.md y no se pueden inventar: cualquier
 * cosa que escribiéramos aquí sería ficción. Sus registros caen en la tabla
 * dispersa y quedan contados.
 *
 * EL PUNTO DE INTEGRACIÓN
 *
 * El backend NO reimplementa la cadena de interrupciones del juego
 * (trampolín de VBR -> despacho por categoría -> handler). No hace falta:
 * basta con avisar cuando hay una interrupción pendiente y no enmascarada, y
 * dejar que el código levantado haga el resto. Para eso está
 * `hal_host_set_irq_sink`.
 */
#ifndef HAL_HOST_H
#define HAL_HOST_H

#include <stdint.h>
#include <stddef.h>

/* Código de excepción que el SH-4 pone en INTEVT para cada nivel. Son los
 * tres que reconoce irq_dispatch_trampoline (0x8C039342). */
#define HAL_HOST_INTEVT_LVL6  0x320
#define HAL_HOST_INTEVT_LVL4  0x360
#define HAL_HOST_INTEVT_OTHER 0x3A0

/*
 * Callback que recibe el código de excepción cuando hay una interrupción
 * pendiente y el IMASK del SR la permite. Es el equivalente de lo que en el
 * hardware haría el salto por la tabla de VBR.
 */
typedef void (*HalHostIrqSink)(int32_t intevt_code);

/* --- Ciclo de vida --- */

/*
 * Prepara el backend. `sdram` son los 16 MiB del guest (los instala en
 * hal_mem). `tmu_hz` es a cuántos ticks por segundo descuenta TCNT0.
 *
 * OJO con tmu_hz: el valor correcto depende del prescaler de TCR0 del TMU,
 * que NO se ha leído del hardware todavía (ver timer.md § Pendiente). Es la
 * única constante de este backend que es una conjetura, y está aislada aquí
 * a propósito para que calibrarla sea cambiar un número.
 */
void hal_host_init(uint8_t *sdram, uint32_t tmu_hz);

void hal_host_shutdown(void);

/* Instala el destino de las interrupciones. NULL las desactiva. */
void hal_host_set_irq_sink(HalHostIrqSink sink);

/* --- Avance del tiempo --- */

/*
 * Avanza el reloj `micros` microsegundos: descuenta TCNT0 lo que toque.
 * La capa de SDL2 lo llama con el delta real entre frames; un test lo llama
 * con valores fijos y obtiene un resultado determinista.
 */
void hal_host_advance_time(uint64_t micros);

/*
 * Señala una interrupción: pone `bits` en SB_ISTNRM (o en SB_ISTERR si
 * `is_error`). Es lo que hace el hardware cuando termina un render, entra el
 * vblank, etc. Quien lo llama es la plataforma, no el juego.
 */
void hal_host_raise_irq(uint32_t bits, int is_error);

/*
 * Fija el estado de las interrupciones EXTERNAS (SB_ISTEXT). A diferencia de
 * ISTNRM/ISTERR, ISTEXT es de sólo lectura para el juego: el bit lo baja el
 * dispositivo que lo levantó (flycast, core/hw/holly/sb.h). Por eso aquí se
 * fija el nivel entero en vez de acumular bits.
 */
void hal_host_set_ext_irq(uint32_t bits);

/*
 * Entrega las interrupciones pendientes: si alguna está sin enmascarar y el
 * IMASK del SR lo permite, invoca el sink. Devuelve cuántas veces lo invocó.
 * Se llama una vez por vuelta del bucle principal.
 *
 * El SR se guarda antes de cada invocación y se restaura después, que es lo
 * que hace el SH-4 con SSR al entrar en la excepción y con `rte` al salir.
 * Hace falta: irq_dispatch_trampoline (0x8C039342) sube IMASK al nivel de la
 * interrupción y no lo baja, porque en el original lo baja el `rte`.
 */
int hal_host_pump_irqs(void);

/* --- Introspección, para tests y para diagnóstico --- */

/* Accesos a direcciones que este backend no modela. Que crezca indica
 * exactamente qué hardware hay que implementar a continuación. */
size_t hal_host_unknown_access_count(void);

/* Vuelca las N direcciones no modeladas más accedidas. Devuelve cuántas
 * escribió. Sirve para saber por dónde seguir sin adivinar. */
size_t hal_host_unknown_top(uint32_t *addrs, size_t *counts, size_t max);

/* Valor crudo actual de un registro modelado (o de la tabla dispersa). */
uint32_t hal_host_peek(uint32_t addr);

#endif /* HAL_HOST_H */
