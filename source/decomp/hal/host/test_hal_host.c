/*
 * test_hal_host.c — pruebas del backend de host. Headless, sin SDL.
 *
 * Fijan el comportamiento que el juego OBSERVA, no la implementación:
 * que TCNT0 descuenta al ritmo pedido, que escribir en el estado de
 * interrupciones lo limpia, y que el IMASK del SR decide si una
 * interrupción se entrega. Los tres salen del código ya analizado del
 * binario, no de suposiciones sobre Holly.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_host.h"
#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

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

static int g_sink_calls;
static int32_t g_last_code;

static void sink(int32_t code)
{
    g_sink_calls++;
    g_last_code = code;
}

static uint8_t *g_ram;

static void setup(uint32_t hz)
{
    hal_host_init(g_ram, hz);
    hal_host_set_irq_sink(sink);
    g_sink_calls = 0;
    g_last_code = 0;
}

/*
 * timer_get_ticks (0x8C021DFE) devuelve ~TCNT0, así que TCNT0 tiene que
 * DESCONTAR para que el tick del juego ascienda. Si se implementara al
 * revés, todos los timeouts del original saldrían negativos.
 */
static void test_tmu_descuenta(void)
{
    uint32_t t0;
    uint32_t t1;

    setup(1000000u); /* 1 tick por microsegundo, para cuentas exactas */

    t0 = hal_mmio_read32(SH4_TMU_TCNT0);
    hal_host_advance_time(1000u);
    t1 = hal_mmio_read32(SH4_TMU_TCNT0);

    CHECK(t1 == t0 - 1000u,
          "TCNT0 debe descontar 1000 ticks en 1000 us: 0x%08X -> 0x%08X",
          (unsigned)t0, (unsigned)t1);
    CHECK((uint32_t)~t1 > (uint32_t)~t0,
          "el tick del juego (~TCNT0) debe ASCENDER");
}

/* El acarreo evita que se pierdan fracciones: a 60 fps con un reloj que no
 * es múltiplo del periodo, sin acarreo el tiempo del guest se atrasaría. */
static void test_tmu_acarreo(void)
{
    uint32_t t0;
    uint32_t t1;
    int i;

    setup(100u); /* 100 Hz: 1 tick cada 10000 us */

    t0 = hal_mmio_read32(SH4_TMU_TCNT0);
    for (i = 0; i < 10; i++) {
        hal_host_advance_time(1000u); /* 10 x 1000 us = 1 tick exacto */
    }
    t1 = hal_mmio_read32(SH4_TMU_TCNT0);
    CHECK(t1 == t0 - 1u,
          "10 pasos de 1000us a 100Hz deben dar 1 tick, dio %u",
          (unsigned)(t0 - t1));
}

/*
 * gfx_irq_handler (0x8C042AA0) reconoce cada fuente con `*reg = bits`.
 * O sea escribir un bit lo LIMPIA. Si el backend lo tratara como
 * almacenamiento normal, la interrupción quedaría pendiente para siempre y
 * el juego se colgaría en el primer vblank.
 */
static void test_ack_limpia_bits(void)
{
    setup(1000000u);

    hal_host_raise_irq(0x00000008u | 0x00000020u, 0); /* vblank + hblank */
    CHECK(hal_mmio_read32(SB_ISTNRM) == 0x28u,
          "las dos fuentes deben quedar pendientes, hay 0x%08X",
          (unsigned)hal_mmio_read32(SB_ISTNRM));

    hal_mmio_write32(SB_ISTNRM, 0x00000008u); /* ack solo del vblank */
    CHECK(hal_mmio_read32(SB_ISTNRM) == 0x20u,
          "el ack debe limpiar SOLO el bit escrito, queda 0x%08X",
          (unsigned)hal_mmio_read32(SB_ISTNRM));

    hal_host_raise_irq(0x00000002u, 1); /* un error */
    hal_mmio_write32(SB_ISTERR, 0x00000002u);
    CHECK(hal_mmio_read32(SB_ISTERR) == 0u,
          "el ack tambien limpia en SB_ISTERR");
}

/*
 * Una interrupción solo se entrega si está sin enmascarar en Holly Y el
 * IMASK del SR la deja pasar. El juego sube IMASK a 0xF para hacer secciones
 * críticas (cart_io_set_irq_mask, registry_register_handler), y durante esas
 * no debe entrar nada.
 */
static void test_entrega_respeta_imask(void)
{
    setup(1000000u);

    /* Sin máscara de Holly no se entrega aunque haya pendiente. */
    hal_host_raise_irq(0x00000008u, 0);
    hal_sh4_write_sr(0x00000000u); /* IMASK = 0 */
    CHECK(hal_host_pump_irqs() == 0,
          "sin bit en SB_IML6NRM no debe entregarse nada");

    /* Con la máscara puesta, sí. */
    hal_mmio_write32(SB_IML6NRM, 0x00000008u);
    CHECK(hal_host_pump_irqs() == 1, "con la mascara puesta debe entregarse");
    CHECK(g_last_code == HAL_HOST_INTEVT_LVL6,
          "el vblank es nivel 6, INTEVT 0x320, llego 0x%X",
          (unsigned)g_last_code);

    /* Sección crítica: IMASK = 0xF bloquea la entrega. */
    hal_sh4_write_sr(0x000000F0u);
    g_sink_calls = 0;
    CHECK(hal_host_pump_irqs() == 0,
          "con IMASK=0xF no debe entregarse nada");
    CHECK(g_sink_calls == 0, "el sink no debe invocarse con IMASK=0xF");

    /* Al bajar IMASK vuelve a entregarse: la interrupción seguia pendiente. */
    hal_sh4_write_sr(0x00000000u);
    CHECK(hal_host_pump_irqs() == 1,
          "al bajar IMASK la interrupcion pendiente debe entregarse");
}

/* Lo que no modelamos se cuenta, para saber qué hardware toca implementar. */
static void test_desconocidos_se_cuentan(void)
{
    uint32_t addrs[4];
    size_t counts[4];
    size_t n;

    setup(1000000u);
    CHECK(hal_host_unknown_access_count() == 0, "arranca sin accesos raros");

    hal_mmio_write32(0xA05F8000u, 1u); /* PVR, no modelado */
    hal_mmio_write32(0xA05F8000u, 2u);
    (void)hal_mmio_read32(0xA05F8014u);

    CHECK(hal_host_unknown_access_count() == 3,
          "deben contarse los 3 accesos no modelados, hay %u",
          (unsigned)hal_host_unknown_access_count());

    n = hal_host_unknown_top(addrs, counts, 4);
    CHECK(n == 2, "deben verse 2 direcciones distintas, hay %u", (unsigned)n);
    CHECK(addrs[0] == 0xA05F8000u && counts[0] == 2,
          "la mas accedida debe ser 0xA05F8000 con 2, es 0x%08X con %u",
          (unsigned)addrs[0], (unsigned)counts[0]);
}

/* Los registros modelados no deben contarse como desconocidos. */
static void test_modelados_no_cuentan(void)
{
    setup(1000000u);
    (void)hal_mmio_read32(SH4_TMU_TCNT0);
    hal_mmio_write32(SB_IML4NRM, 0xFFu);
    (void)hal_mmio_read32(SB_ISTNRM);
    CHECK(hal_host_unknown_access_count() == 0,
          "los registros modelados no son desconocidos, se contaron %u",
          (unsigned)hal_host_unknown_access_count());
}
/*
 * Nivel 4 externo: se entrega por SB_ISTEXT & SB_IML4EXT, no por ISTNRM. Un
 * bit de ISTNRM con la misma posición que IML4EXT NO debe entregar nada.
 */
static void test_nivel4_externo_usa_istext(void)
{
    setup(1000000u);
    hal_sh4_write_sr(0x00000000u);
    hal_mmio_write32(SB_IML4EXT, 0x1u);

    hal_host_raise_irq(0x1u, 0);
    hal_mmio_write32(SB_IML6NRM, 0u);
    CHECK(hal_host_pump_irqs() == 0,
          "ISTNRM no alimenta la mascara externa");
    hal_mmio_write32(SB_ISTNRM, 0x1u);

    hal_host_set_ext_irq(0x1u);
    CHECK(hal_mmio_read32(SB_ISTEXT) == 0x1u, "ISTEXT se lee modelado");
    CHECK(hal_host_pump_irqs() == 1 && g_last_code == HAL_HOST_INTEVT_LVL4,
          "el externo es nivel 4, INTEVT 0x360");
    hal_host_set_ext_irq(0u);
    CHECK(hal_host_pump_irqs() == 0, "el dispositivo baja el nivel");
}

/* Lo que el handler deje en SR no sobrevive a la vuelta (SSR + rte). */
static void sink_sube_imask(int32_t code)
{
    g_sink_calls++;
    g_last_code = code;
    hal_sh4_write_sr(0x000000F0u);
}

static void test_sr_se_restaura_tras_el_sink(void)
{
    setup(1000000u);
    hal_host_set_irq_sink(sink_sube_imask);
    hal_sh4_write_sr(0x40000010u);
    hal_mmio_write32(SB_IML6NRM, 0x8u);
    hal_host_raise_irq(0x8u, 0);
    CHECK(hal_host_pump_irqs() == 1, "se entrega");
    CHECK(hal_sh4_read_sr() == 0x40000010u,
          "SR debe volver al valor previo, quedo 0x%08X",
          (unsigned)hal_sh4_read_sr());
    hal_host_set_irq_sink(sink);
}

int main(void)
{
    g_ram = (uint8_t *)malloc(HAL_MEM_SDRAM_SIZE);
    if (g_ram == NULL) {
        printf("sin memoria para la SDRAM\n");
        return 1;
    }
    memset(g_ram, 0, HAL_MEM_SDRAM_SIZE);

    test_tmu_descuenta();
    test_tmu_acarreo();
    test_ack_limpia_bits();
    test_entrega_respeta_imask();
    test_nivel4_externo_usa_istext();
    test_sr_se_restaura_tras_el_sink();
    test_desconocidos_se_cuentan();
    test_modelados_no_cuentan();

    free(g_ram);
    hal_host_shutdown();

    if (g_failures != 0) {
        printf("%d comprobaciones fallaron\n", g_failures);
        return 1;
    }
    printf("hal_host: todas las comprobaciones pasaron\n");
    return 0;
}
