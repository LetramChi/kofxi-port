/*
 * hal_sdl2.c — capa de plataforma SDL2 encima de hal_host.
 *
 * Deliberadamente fina. Todo lo que tiene lógica de hardware (registros,
 * IMASK, entrega de interrupciones) vive en `decomp/hal/host/`, que no
 * depende de SDL y se prueba headless. Aquí solo hay:
 *
 *   - ventana y renderer
 *   - reloj de pared, que alimenta el TMU del guest
 *   - V-blank y H-blank sintéticos a la cadencia del vídeo
 *   - bombeo de eventos y cierre
 *
 * QUÉ NO HACE, Y POR QUÉ
 *
 * No dibuja nada del juego. No puede: eso requiere el PVR2, que es el eje C
 * de docs/reports/distancia-a-la-meta.md y está sin empezar. La ventana se
 * abre en negro a propósito, para que quede claro que el port arranca y
 * corre la máquina de tiempo e interrupciones, pero todavía no renderiza.
 * Fingir un dibujo aquí solo serviría para dar una falsa sensación de
 * avance.
 *
 * Lo que sí ejercita es exactamente lo que este repo tiene mapeado con
 * confianza alta: la base de tiempo (TMU TCNT0) y la cadena de
 * interrupciones (estado/máscaras de Holly -> IMASK -> handler del juego).
 */
#include "hal_sdl2.h"

#include <SDL2/SDL.h>
#include <stdio.h>

#include "hal_host.h"

/* Bits de SB_ISTNRM que genera el vídeo. Identificados en
 * docs/decomp/kofxi/registry.md § gfx_irq_handler. */
#define ISTNRM_VBLANK_IN (1u << 3)
#define ISTNRM_HBLANK_IN (1u << 5)

static struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Uint64 last_counter;
    double counter_per_us;
    double vblank_accum_us;
    double vblank_period_us;
    int running;
} s;

int hal_sdl2_init(const HalSdl2Config *cfg)
{
    double hz = (cfg != NULL && cfg->refresh_hz > 0.0) ? cfg->refresh_hz : 60.0;
    int w = (cfg != NULL && cfg->width > 0) ? cfg->width : 640;
    int h = (cfg != NULL && cfg->height > 0) ? cfg->height : 480;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "hal_sdl2: SDL_Init: %s\n", SDL_GetError());
        return -1;
    }
    s.window = SDL_CreateWindow("KOF XI (port en construcción)",
                                SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                w, h, SDL_WINDOW_SHOWN);
    if (s.window == NULL) {
        fprintf(stderr, "hal_sdl2: SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return -1;
    }
    s.renderer = SDL_CreateRenderer(s.window, -1, SDL_RENDERER_ACCELERATED);
    if (s.renderer == NULL) {
        /* Sin aceleración tampoco pasa nada: no dibujamos el juego. */
        s.renderer = SDL_CreateRenderer(s.window, -1, SDL_RENDERER_SOFTWARE);
    }

    s.counter_per_us = (double)SDL_GetPerformanceFrequency() / 1000000.0;
    s.last_counter = SDL_GetPerformanceCounter();
    s.vblank_period_us = 1000000.0 / hz;
    s.vblank_accum_us = 0.0;
    s.running = 1;
    return 0;
}

void hal_sdl2_shutdown(void)
{
    if (s.renderer != NULL) {
        SDL_DestroyRenderer(s.renderer);
        s.renderer = NULL;
    }
    if (s.window != NULL) {
        SDL_DestroyWindow(s.window);
        s.window = NULL;
    }
    SDL_Quit();
    s.running = 0;
}

int hal_sdl2_running(void)
{
    return s.running;
}

void hal_sdl2_pump(void)
{
    SDL_Event ev;
    Uint64 now;
    double elapsed_us;

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            s.running = 0;
        } else if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            s.running = 0;
        }
    }

    now = SDL_GetPerformanceCounter();
    elapsed_us = (double)(now - s.last_counter) / s.counter_per_us;
    s.last_counter = now;

    /* El reloj de pared alimenta el TMU del guest. */
    hal_host_advance_time((uint64_t)elapsed_us);

    /*
     * V-blank sintético. Se acumula el tiempo y se dispara una vez por
     * periodo, en vez de uno por vuelta del bucle: así la cadencia que ve el
     * juego no depende de lo rápido que gire el bucle del host.
     */
    s.vblank_accum_us += elapsed_us;
    while (s.vblank_accum_us >= s.vblank_period_us) {
        s.vblank_accum_us -= s.vblank_period_us;
        hal_host_raise_irq(ISTNRM_VBLANK_IN | ISTNRM_HBLANK_IN, 0);
    }

    hal_host_pump_irqs();

    if (s.renderer != NULL) {
        SDL_SetRenderDrawColor(s.renderer, 0, 0, 0, 255);
        SDL_RenderClear(s.renderer);
        SDL_RenderPresent(s.renderer);
    }
}
