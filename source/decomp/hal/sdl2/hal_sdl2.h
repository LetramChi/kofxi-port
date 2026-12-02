/*
 * hal_sdl2.h — plataforma SDL2 para el port. Ver hal_sdl2.c.
 *
 * Cubre Linux, Windows y macOS con el mismo código. Switch y PS4 quedan
 * fuera: no llevan SDL2 en el flujo oficial y además tienen las
 * restricciones de generación de código que documenta
 * docs/plans/plan_port_multiplataforma.md. Para esas dos habrá que escribir
 * una capa equivalente, pero SOLO esta capa: `decomp/hal/host/` es portable
 * tal cual, que es justo la razón de haberlo separado.
 */
#ifndef HAL_SDL2_H
#define HAL_SDL2_H

typedef struct {
    int width;
    int height;
    /* Cadencia del V-blank sintético. 0 = 60 Hz. El Atomiswave corre a
     * ~59,94 Hz; ajustar aquí cuando se mida contra el original. */
    double refresh_hz;
} HalSdl2Config;

/* Abre ventana y arranca el reloj. 0 si todo bien. `cfg` puede ser NULL. */
int hal_sdl2_init(const HalSdl2Config *cfg);

void hal_sdl2_shutdown(void);

/* 0 cuando el usuario ha pedido salir. */
int hal_sdl2_running(void);

/*
 * Una vuelta del bucle: eventos, avance del reloj del guest, V-blank si
 * toca, entrega de interrupciones y presentación del frame.
 */
void hal_sdl2_pump(void);

#endif /* HAL_SDL2_H */
