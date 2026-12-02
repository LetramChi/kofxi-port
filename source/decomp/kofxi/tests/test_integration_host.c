/*
 * test_integration_host.c — código del juego levantado contra el backend REAL
 * de la HAL.
 *
 * Es la primera vez que las dos mitades del port se tocan. Hasta ahora el
 * código levantado sólo se probaba contra `kofxi_stub.c`, que registra
 * accesos y devuelve valores fijos; y el backend `hal_host` sólo se probaba
 * con un test sintético. Aquí corre `timer_*` de verdad contra el modelo de
 * TMU del backend, y la cadena de interrupciones de punta a punta.
 *
 * El recorrido de `registry_dispatch_category` se comprueba en los dos
 * sentidos: con una categoría vacía (que es un caso real y tiene su propio
 * detalle de fidelidad) y con una lista poblada de handlers de verdad, que es
 * lo que hace observable el `id >> 4`.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "hal_host.h"
#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"
#include "registry.h"
#include "startup.h"
#include "timer.h"

/*
 * `crt_entry` termina llamando al coordinador principal (0x8C05AA44), que no
 * está levantado. Este test no ejecuta el arranque, pero enlaza la
 * biblioteca entera, así que hace falta la definición. Aborta si alguien la
 * llama: es mejor que un no-op silencioso, que dejaría pasar un test que
 * cree estar arrancando el juego y no arranca nada.
 */
void kofxi_main_coordinator(void)
{
    printf("kofxi_main_coordinator: no levantado; este test no arranca el juego\n");
    abort();
}


static void not_lifted(const char *name);


void FUN_8c053278(uint32_t a, uint32_t *b) { (void)a; (void)b; not_lifted("FUN_8c053278"); }
void FUN_8c053060(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; not_lifted("FUN_8c053060"); }
void FUN_8c053220(uint32_t a, uint32_t b) { (void)a; (void)b; not_lifted("FUN_8c053220"); }

void FUN_8c041460(uint32_t arg)
{
    printf("FUN_8c041460(0x%08X): no levantado\n", (unsigned)arg);
    abort();
}

static void not_lifted(const char *name)
{
    printf("%s: no levantado\n", name);
    abort();
}

void FUN_8c04108a(uint32_t a) { (void)a; not_lifted("FUN_8c04108a"); }


static int g_failures;

#define CHECK(cond, ...)                                                   \
    do {                                                                   \
        if (!(cond)) {                                                     \
            g_failures++;                                                  \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                    \
            printf(__VA_ARGS__);                                           \
            printf("\n");                                                  \
        }                                                                  \
    } while (0)

static uint8_t *g_ram;

/*
 * El tick del juego tiene que ASCENDER con el tiempo, aunque TCNT0 del TMU
 * descuente. Si el backend o el lifting invirtieran el sentido, todos los
 * timeouts del original saldrían negativos y el juego se colgaría esperando.
 */
static void test_el_tick_del_juego_asciende(void)
{
    uint32_t t0;
    uint32_t t1;

    hal_host_init(g_ram, 1000000u); /* 1 tick por microsegundo */

    t0 = timer_get_ticks();
    hal_host_advance_time(5000u);
    t1 = timer_get_ticks();

    CHECK(t1 > t0, "el tick debe ascender: 0x%08X -> 0x%08X",
          (unsigned)t0, (unsigned)t1);
    CHECK(timer_elapsed_ticks(t0, t1) == 5000u,
          "5000 us a 1 MHz deben ser 5000 ticks, dio %u",
          (unsigned)timer_elapsed_ticks(t0, t1));
}

/*
 * El contador da la vuelta a los 2^32. El original sólo mira diferencias, así
 * que el wrap no le afecta — pero sólo si la resta es sin signo, como en el
 * `sub` del SH-4.
 */
static void test_el_wrap_no_rompe_la_diferencia(void)
{
    uint32_t t0;
    uint32_t t1;

    hal_host_init(g_ram, 1000000u);

    /* Colocar TCNT0 para que ~TCNT0 esté a punto de dar la vuelta. */
    hal_mmio_write32(SH4_TMU_TCNT0, ~0xFFFFFF00u);
    t0 = timer_get_ticks();
    hal_host_advance_time(1000u);
    t1 = timer_get_ticks();

    CHECK(t1 < t0, "el tick debe haber dado la vuelta en este caso");
    CHECK(timer_elapsed_ticks(t0, t1) == 1000u,
          "la diferencia debe seguir siendo 1000 pese al wrap, dio %u",
          (unsigned)timer_elapsed_ticks(t0, t1));
}

/* El factor es 128/100, calculado sin desbordar. */
static void test_escala_de_ticks(void)
{
    hal_host_init(g_ram, 1000000u);

    CHECK(timer_scale_ticks(100u) == 128u,
          "100 ticks -> 128, dio %u", (unsigned)timer_scale_ticks(100u));
    CHECK(timer_scale_ticks(0u) == 0u, "0 -> 0");
    /* Un valor grande que desbordaría si se multiplicara antes de dividir:
     * 0x04000000 * 128 no cabe en 32 bits. */
    CHECK(timer_scale_ticks(0x04000000u) == 85899345u,
          "valor grande sin desbordar, dio %u",
          (unsigned)timer_scale_ticks(0x04000000u));
}

/*
 * Una categoría sin handlers no debe llamar a nadie. El ASM salta al test del
 * bucle ANTES de la primera iteración (`bra` al `tst`), así que la lista
 * vacía es un caso normal, no un borde. Si el lifting hubiera puesto un
 * do-while, aquí intentaría despachar la dirección 0 y abortaría.
 */
static void test_categoria_vacia_no_despacha(void)
{
    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    CHECK(registry_dispatch_category(0x900) == 0,
          "una categoria vacia debe devolver 0 sin despachar");
}

/* El recorrido usa `id >> 4` como categoría, con extensión de signo. */
static void test_categoria_se_deriva_del_id(void)
{
    uint32_t heads = REGISTRY_CATEGORY_HEADS_ADDR;

    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    /* Poner una lista no vacía en la categoría 0x90 y comprobar que un id de
     * OTRA categoría no la ve. Si la viera, despacharía y abortaría. */
    hal_mem_write32(heads + 0x90u * 4u, 0x8C200000u);

    CHECK(registry_dispatch_category(0xA00) == 0,
          "el id 0xA00 es categoria 0xA0 y no debe tocar la 0x90");
}

/*
 * El otro sentido del `id >> 4`: que la categoría CORRECTA sí despacha.
 *
 * Hasta que hubo una función del juego levantada con firma `void(uint32_t)`
 * esto no se podía probar, y era un hueco conocido: con todas las listas
 * vacías, `id >> 4` e `id >> 8` dan el mismo resultado observable (ninguno
 * despacha), así que esa mutación escapaba.
 *
 * El handler que se planta es `libc_srand` (0x8C0FC970). No es un handler
 * real del registro — los reales son cosas como `gfx_irq_handler`, que
 * todavía no está levantado — pero tiene la firma exacta que el registro
 * usa y deja su `user_data` en un global, que es justo lo que hace falta
 * para ver que la llamada ocurrió y con qué argumento.
 */
#define LIBC_SRAND_ADDR     0x8C0FC970u
#define LIBC_RNG_STATE_ADDR 0x8C1327ECu   /* privado de src/libc.c */

/* Escribe una entrada del registro (16 bytes) en memoria del guest. */
static void plant_entry(uint32_t at, uint32_t handler, uint32_t user_data,
                        uint32_t next)
{
    hal_mem_write32(at + REGISTRY_OFF_HANDLER, handler);
    hal_mem_write32(at + REGISTRY_OFF_NEXT, next);
    hal_mem_write32(at + REGISTRY_OFF_USER_DATA, user_data);
}

static void test_la_categoria_correcta_si_despacha(void)
{
    uint32_t heads = REGISTRY_CATEGORY_HEADS_ADDR;
    uint32_t first = 0x8C200000u;
    uint32_t second = first + REGISTRY_ENTRY_SIZE;

    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    /* Un solo handler: el id 0xA00 es categoría 0xA0. Con `id >> 8` la
     * categoría sería 0xA, que está vacía, y no se llamaría a nadie. */
    plant_entry(first, LIBC_SRAND_ADDR, 0xCAFE0001u, 0u);
    hal_mem_write32(heads + 0xA0u * 4u, first);

    CHECK(registry_dispatch_category(0xA00) == 0,
          "el broadcast devuelve 0 aunque haya despachado");
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xCAFE0001u,
          "el handler de la categoria 0xA0 debe correr con SU user_data, "
          "quedo 0x%08X", (unsigned)hal_mem_read32(LIBC_RNG_STATE_ADDR));

    /* Y el recorrido sigue el `next` hasta el final de la lista. */
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);
    plant_entry(first, LIBC_SRAND_ADDR, 0xCAFE0001u, second);
    plant_entry(second, LIBC_SRAND_ADDR, 0xCAFE0002u, 0u);
    hal_mem_write32(heads + 0xA0u * 4u, first);

    CHECK(registry_dispatch_category(0xA00) == 0, "dos handlers, devuelve 0");
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xCAFE0002u,
          "el recorrido debe llegar a la segunda entrada, quedo 0x%08X",
          (unsigned)hal_mem_read32(LIBC_RNG_STATE_ADDR));
}

/*
 * La cadena de gráficos, con un handler de verdad al final.
 *
 * `gfx_hblank_in_handler` es uno de los 14 callbacks de IRQ del driver de
 * gráficos y el primero que se levanta: llama a `gfx_frame_phase_dispatch`
 * con su id de fase, y ése resuelve la tabla de fases en RAM y despacha por
 * dirección. Aquí corre contra el backend real, con la tabla plantada en la
 * SDRAM del host como la deja el arranque del juego.
 */
static void test_el_handler_de_hblank_despacha_su_fase(void)
{
    uint32_t entry = GFX_FRAME_PHASE_TABLE_ADDR +
                     (uint32_t)GFX_PHASE_HBLANK_IN * GFX_FRAME_PHASE_ENTRY_SIZE;

    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    hal_mem_write32(entry + GFX_FRAME_PHASE_OFF_PFN, LIBC_SRAND_ADDR);
    hal_mem_write32(entry + GFX_FRAME_PHASE_OFF_ARG, 0xB1A5C0DEu);

    /* Los dos parámetros son los que pasa gfx_irq_handler y los dos se
     * ignoran; el 1 de vuelta lo fija el delay slot del `rts`. */
    CHECK(gfx_hblank_in_handler(0x8C148F00u, 0u) == 1,
          "gfx_hblank_in_handler devuelve 1, no el 0 del despachador");
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xB1A5C0DEu,
          "la fase 2 debe haber despachado con su arg, quedo 0x%08X",
          (unsigned)hal_mem_read32(LIBC_RNG_STATE_ADDR));
}

/*
 * La cadena de interrupciones, de punta a punta: el juego pone la máscara,
 * el hardware levanta el bit, el IMASK decide, y el sink recibe el código de
 * excepción correcto. Es lo que en el original hace el salto por la tabla de
 * VBR.
 */
static int g_sink_calls;
static int32_t g_sink_code;

static void sink(int32_t code)
{
    g_sink_calls++;
    g_sink_code = code;
}

static void test_cadena_de_interrupciones(void)
{
    hal_host_init(g_ram, 1000000u);
    hal_host_set_irq_sink(sink);
    g_sink_calls = 0;

    /* El juego habilita el V Blank-in (bit 3) en la mascara de nivel 6, que
     * es lo que hace registry_register_handler con priority == 0x10. */
    hal_mmio_write32(SB_IML6NRM, 1u << 3);
    hal_sh4_write_sr(0x00000000u); /* IMASK = 0: todo permitido */

    CHECK(hal_host_pump_irqs() == 0, "sin nada pendiente no se entrega nada");

    /* El hardware levanta el vblank. */
    hal_host_raise_irq(1u << 3, 0);
    CHECK(hal_host_pump_irqs() == 1, "el vblank pendiente debe entregarse");
    CHECK(g_sink_code == HAL_HOST_INTEVT_LVL6,
          "el vblank es nivel 6 (INTEVT 0x320), llego 0x%X",
          (unsigned)g_sink_code);

    /* El handler reconoce la interrupcion, como hace gfx_irq_handler. */
    hal_mmio_write32(SB_ISTNRM, 1u << 3);
    CHECK(hal_host_pump_irqs() == 0,
          "tras el ack ya no debe quedar nada pendiente");

    /* Y durante una seccion critica del juego no entra nada. */
    hal_host_raise_irq(1u << 3, 0);
    hal_sh4_write_sr(0x000000F0u); /* IMASK = 0xF */
    CHECK(hal_host_pump_irqs() == 0,
          "con IMASK=0xF la interrupcion debe esperar");
    hal_sh4_write_sr(0x00000000u);
    CHECK(hal_host_pump_irqs() == 1,
          "al salir de la seccion critica debe entregarse");
}

/*
 * Registro y despacho, los dos extremos levantados, sin plantar nada a mano:
 * `registry_register_handler` construye la lista y pone el bit en la máscara
 * del backend, el backend entrega la interrupción, y
 * `registry_dispatch_category` recorre lo que el registro construyó.
 */
static void test_registro_y_despacho_de_punta_a_punta(void)
{
    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);
    hal_host_set_irq_sink(sink);
    hal_sh4_write_vbr(0x8C00F400u);
    hal_sh4_write_sr(0x00000000u);
    g_sink_calls = 0;

    /* Como el cluster de gráficos registra el V Blank-in: id 0x900, que el
     * swap convierte en 0x930 = bit 3 de SB_IML6NRM. */
    CHECK(registry_register_handler(0x900, LIBC_SRAND_ADDR, 0x10u,
                                    0xCAFE0930u) == 1,
          "primer slot del pool");
    CHECK(hal_mmio_read32(SB_IML6NRM) == (1u << 3),
          "el registro debe habilitar el vblank en IML6NRM, quedo 0x%08X",
          (unsigned)hal_mmio_read32(SB_IML6NRM));
    CHECK(hal_mem_read32(0x8C00F400u + REGISTRY_VBR_OFF_LEVEL6) ==
          REGISTRY_IRQ_TRAMPOLINE_ADDR,
          "el trampolin debe quedar en VBR+0x224");
    CHECK((hal_sh4_read_sr() & 0xF0u) == 0u,
          "al salir, IMASK vuelve a su valor previo");

    hal_host_raise_irq(1u << 3, 0);
    CHECK(hal_host_pump_irqs() == 1 && g_sink_code == HAL_HOST_INTEVT_LVL6,
          "el vblank habilitado por el registro debe entregarse en nivel 6");

    CHECK(registry_dispatch_category(0x930) == 0, "el broadcast devuelve 0");
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xCAFE0930u,
          "el handler registrado debe correr con su user_data, quedo 0x%08X",
          (unsigned)hal_mem_read32(LIBC_RNG_STATE_ADDR));
}

/* El sink que en el hardware sería el salto por VBR: el trampolín del juego. */
static void trampoline_sink(int32_t code)
{
    g_sink_calls++;
    g_sink_code = code;
    irq_dispatch_trampoline((int16_t)code);
}

/*
 * La cadena de gráficos completa, todo con código levantado:
 * registry_register_handler instala gfx_irq_handler para el H Blank-in
 * como lo hace el driver (id 0x920, userdata 0x1E), el backend levanta el
 * bit y lo entrega a irq_dispatch_trampoline, que despacha la categoría, y
 * gfx_irq_handler reconoce la IRQ en el backend y despacha hasta la fase 2.
 * Lo único plantado es lo que en el juego rellena el arranque: la tabla de
 * callbacks por fuente, la entrada de ACK (datos de la imagen) y la tabla de
 * fases.
 */
static void test_cadena_de_graficos_hasta_la_fase(void)
{
    uint32_t cb = GFX_IRQ_STATE_ADDR + GFX_IRQ_OFF_CALLBACKS +
                  0x1Eu * GFX_IRQ_CALLBACK_SIZE;
    uint32_t ack = GFX_IRQ_ACK_TABLE_ADDR + (0x1Eu - 16u) * 8u;
    uint32_t phase = GFX_FRAME_PHASE_TABLE_ADDR +
                     (uint32_t)GFX_PHASE_HBLANK_IN * GFX_FRAME_PHASE_ENTRY_SIZE;

    hal_host_init(g_ram, 1000000u);
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);
    hal_host_set_irq_sink(trampoline_sink);
    hal_sh4_write_vbr(0x8C00F400u);
    hal_sh4_write_sr(0x00000000u);
    g_sink_calls = 0;

    hal_mem_write32(cb + GFX_IRQ_CB_OFF_PFN, 0x8C026FE0u); /* hblank */
    hal_mem_write32(ack, SB_ISTNRM);
    hal_mem_write32(ack + 4u, 1u << 5);
    hal_mem_write32(phase + GFX_FRAME_PHASE_OFF_PFN, LIBC_SRAND_ADDR);
    hal_mem_write32(phase + GFX_FRAME_PHASE_OFF_ARG, 0x4B1A0005u);

    CHECK(registry_register_handler(0x920, 0x8C042AA0u, 0x10u, 0x1Eu) == 1,
          "gfx_irq_handler registrado en el primer slot");
    CHECK(hal_mmio_read32(SB_IML6NRM) == (1u << 5),
          "0x920 pasa a 0x950 por el swap: bit 5 (H Blank-in)");

    hal_host_raise_irq(1u << 5, 0);
    CHECK(hal_host_pump_irqs() == 1 && g_sink_code == HAL_HOST_INTEVT_LVL6,
          "el hblank debe entregarse en nivel 6");
    CHECK((hal_sh4_read_sr() & 0xF0u) == 0u,
          "el trampolin sube IMASK a 6; al volver (rte) debe quedar en 0");

    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0x4B1A0005u,
          "la fase 2 debe haber corrido, quedo 0x%08X",
          (unsigned)hal_mem_read32(LIBC_RNG_STATE_ADDR));
    CHECK(hal_host_pump_irqs() == 0,
          "gfx_irq_handler debe haber reconocido la IRQ en el backend");
}

int main(void)
{
    g_ram = (uint8_t *)malloc(HAL_MEM_SDRAM_SIZE);
    if (g_ram == NULL) {
        printf("sin memoria para la SDRAM\n");
        return 1;
    }
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    test_el_tick_del_juego_asciende();
    test_el_wrap_no_rompe_la_diferencia();
    test_escala_de_ticks();
    test_categoria_vacia_no_despacha();
    test_categoria_se_deriva_del_id();
    test_la_categoria_correcta_si_despacha();
    test_el_handler_de_hblank_despacha_su_fase();
    test_cadena_de_interrupciones();
    test_registro_y_despacho_de_punta_a_punta();
    test_cadena_de_graficos_hasta_la_fase();

    free(g_ram);
    hal_host_shutdown();

    if (g_failures != 0) {
        printf("%d comprobaciones fallaron\n", g_failures);
        return 1;
    }
    printf("integracion HAL: todas las comprobaciones pasaron\n");
    return 0;
}

/* Sin levantar: el backend real no debe alcanzarlo. */
uint32_t uni_extern_8c079a54(uint32_t a)
{
    (void)a;
    abort();
}
