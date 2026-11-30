/*
 * timer.h — base de tiempo del juego, sobre el TMU del SH-4.
 *
 * Tres hojas diminutas con ~60 call sites en ~25 módulos: es el reloj de
 * todo el binario, no un detalle de un subsistema. El mecanismo de timeout
 * de los loaders de `cart_io` es exactamente este trío.
 *
 * Análisis completo: docs/decomp/kofxi/timer.md
 */
#ifndef KOFXI_TIMER_H
#define KOFXI_TIMER_H

#include <stdint.h>

/* 0x8C021DFE | timer_get_ticks | lifted */
uint32_t timer_get_ticks(void);

/* 0x8C021E08 | timer_elapsed_ticks | lifted */
uint32_t timer_elapsed_ticks(uint32_t start, uint32_t end);

/* 0x8C021E0E | timer_scale_ticks | lifted */
uint32_t timer_scale_ticks(uint32_t ticks);

#endif /* KOFXI_TIMER_H */
