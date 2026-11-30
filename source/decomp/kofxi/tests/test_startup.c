/*
 * test_startup.c — pruebas de host del arranque de KOF XI.
 *
 * Corre el arranque completo (kofxi_start → startup_vector_entry → crt_entry)
 * contra la HAL stub, con la imagen real del cart cargada en 0x8C010000 como
 * la deja el GD-DMA de la BIOS, y comprueba el estado observable contra los
 * valores documentados en docs/decomp/kofxi/startup.md.
 *
 * Antes de correr se envenenan con 0xAA las regiones que el arranque debe
 * limpiar o rellenar, para que las comprobaciones no pasen por el simple
 * hecho de que la SDRAM modelada arranca en cero.
 *
 * Si no está la imagen descifrada, sale con 77 (ctest lo cuenta como salto).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cart_io.h"
#include "dbgmenu.h"
#include "dispatch.h"
#include "hal_mem.h"
#include "hal_regs.h"
#include "hal_sh4.h"
#include "kofxi_stub.h"
#include "libc.h"
#include "startup.h"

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

#define CHECK_EQ32(got, want, what)                                        \
    CHECK((got) == (want), "%s: esperaba 0x%08X, obtuvo 0x%08X",           \
          (what), (unsigned)(want), (unsigned)(got))

/* Direcciones y valores documentados. */
#define SEGA_WORD            0x41474553u
#define STACK_MARK_BEG       0x8C00C000u
#define STACK_MARK_END       0x8C00F000u
#define CART_IMAGE_BEG       0x8C010000u
#define CART_IMAGE_END       0x8C132820u
#define BSS_ZERO_BYTE_BEG    0x8C132900u
#define BSS_ZERO_DWORD_BEG   0x8C15EA80u
#define BSS_ZERO_DWORD_END   0x8C38DC60u
#define BSS_GUARD_BEG        0x8C38DC60u
#define BSS_GUARD_END        0x8C38DC80u
#define COPY2_DST            0x8C132804u
#define COPY2_END            0x8C132820u
#define COPY2_SRC            0x8C1164B0u
#define LIBC_RNG_STATE_ADDR  0x8C1327ECu
#define LOW_RAM_DST          0x8C000000u
#define DBG_PROBE_ADDR       0x8C004000u
#define DBG_SIGNATURE        0x000B003Bu
#define DBG_HOOK_B_ADDR      0x8C000018u
#define POISON_BYTE          0xAAu
#define POISON_WORD          0xAAAAAAAAu

/*
 * Los 8 dwords de la tabla 0x8C108CBC, leídos byte a byte de la imagen. Como
 * halfwords del SH-4 son: nop nop nop sleep / bra .-6 nop / 0 0 /
 * nop nop rte nop / nop nop rts nop.
 */
static const uint32_t k_expected_stubs[8] = {
    0x00090009u, /* 0x00: nop ; nop      */
    0x001B0009u, /* 0x04: nop ; sleep    */
    0x0009AFFDu, /* 0x08: bra .-6 ; nop  */
    0x00000000u, /* 0x0C: relleno        */
    0x00090009u, /* 0x10: nop ; nop      */
    0x0009002Bu, /* 0x14: rte ; nop      */
    0x00090009u, /* 0x18: nop ; nop      */
    0x0009000Bu  /* 0x1C: rts ; nop      */
};

static uint32_t read32(uint32_t addr)
{
    uint32_t offset;
    const uint8_t *p;

    if (kofxi_stub_addr_to_offset(addr, &offset) != 0) {
        printf("FAIL: dirección fuera de la SDRAM: 0x%08X\n", (unsigned)addr);
        g_failures++;
        return 0u;
    }
    p = kofxi_stub_sdram() + offset;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void poison(uint32_t begin, uint32_t end)
{
    uint32_t begin_off;
    uint32_t end_off;

    if (kofxi_stub_addr_to_offset(begin, &begin_off) != 0 ||
        kofxi_stub_addr_to_offset(end - 1u, &end_off) != 0) {
        printf("FAIL: rango a envenenar fuera de la SDRAM\n");
        g_failures++;
        return;
    }
    memset(kofxi_stub_sdram() + begin_off, POISON_BYTE,
           (size_t)(end_off + 1u - begin_off));
}

static int range_all_eq32(uint32_t begin, uint32_t end, uint32_t value,
                          const char *what)
{
    uint32_t a;

    for (a = begin; a < end; a += 4u) {
        if (read32(a) != value) {
            printf("FAIL: %s: en 0x%08X esperaba 0x%08X, obtuvo 0x%08X\n",
                   what, (unsigned)a, (unsigned)value, (unsigned)read32(a));
            g_failures++;
            return 0;
        }
    }
    return 1;
}

/* --- Hojas de libc, sin depender de la imagen --- */

static void test_libc_memset(void)
{
    uint32_t ret;

    kofxi_stub_reset();

    /* len == 0 no escribe nada y devuelve dst. */
    hal_mem_write8(0x8C002000u, 0xAAu);
    ret = libc_memset(0x8C002000u, 0x55, 0u);
    CHECK_EQ32(ret, 0x8C002000u, "libc_memset devuelve dst");
    CHECK(hal_mem_read8(0x8C002000u) == 0xAAu,
          "libc_memset con len 0 no debe escribir");

    /* Sólo el byte bajo del valor, y exactamente len bytes. */
    hal_mem_write8(0x8C002014u, 0x11u);
    (void)libc_memset(0x8C002010u, (int32_t)0xFFFFFF7E, 4u);
    CHECK(hal_mem_read8(0x8C002010u) == 0x7Eu &&
          hal_mem_read8(0x8C002013u) == 0x7Eu,
          "libc_memset escribe el byte bajo del valor");
    CHECK(hal_mem_read8(0x8C002014u) == 0x11u,
          "libc_memset no debe pasarse de len");

    /* Con len > 0 también devuelve dst, no la dirección final. */
    ret = libc_memset(0x8C002020u, 0x33, 0x10u);
    CHECK_EQ32(ret, 0x8C002020u, "libc_memset devuelve dst con len > 0");
}

static void test_libc_movmem_words(void)
{
    uint32_t i;

    kofxi_stub_reset();

    for (i = 0u; i < 8u; i++) {
        hal_mem_write32(0x8C003000u + i * 4u, 0x1000u + i);
    }
    libc_movmem_words(0x8C003100u, 0x8C003000u, 0x20u);
    for (i = 0u; i < 8u; i++) {
        CHECK_EQ32(read32(0x8C003100u + i * 4u), 0x1000u + i,
                   "libc_movmem_words copia 0x20 bytes");
    }

    /*
     * Solape dst == src - 4: expone la segmentación del original. La escalera
     * lee src+k y src+(k-4) ANTES de escribir dst+k, así que cada destino
     * recibe el valor viejo. Una copia ingenua descendente (leer, escribir,
     * leer) propagaría el valor recién escrito.
     */
    for (i = 0u; i < 9u; i++) {
        hal_mem_write32(0x8C004000u + i * 4u, 0x2000u + i);
    }
    libc_movmem_words(0x8C004000u, 0x8C004004u, 0x20u);
    for (i = 0u; i < 8u; i++) {
        CHECK_EQ32(read32(0x8C004000u + i * 4u), 0x2001u + i,
                   "libc_movmem_words con dst = src - 4");
    }

    /* nbytes < 4 no copia nada. */
    hal_mem_write32(0x8C003200u, 0xDEADBEEFu);
    libc_movmem_words(0x8C003200u, 0x8C003000u, 0u);
    CHECK_EQ32(read32(0x8C003200u), 0xDEADBEEFu,
               "libc_movmem_words con nbytes 0 no copia");
}

static void test_libc_strlen(void)
{
    uint32_t base;

    kofxi_stub_reset();

    base = 0x8C005000u;
    hal_mem_write8(base, 0u);
    CHECK(libc_strlen(base) == 0u,
          "libc_strlen de una cadena vacía debe devolver 0");

    base = 0x8C005010u;
    hal_mem_write8(base + 0u, (uint8_t)'k');
    hal_mem_write8(base + 1u, (uint8_t)'o');
    hal_mem_write8(base + 2u, (uint8_t)'f');
    hal_mem_write8(base + 3u, (uint8_t)'x');
    hal_mem_write8(base + 4u, (uint8_t)'i');
    hal_mem_write8(base + 5u, 0u);
    CHECK(libc_strlen(base) == 5u,
          "libc_strlen debe contar una cadena ordinaria");

    base = 0x8C005020u;
    hal_mem_write8(base + 0u, 0x80u);
    hal_mem_write8(base + 1u, (uint8_t)'x');
    hal_mem_write8(base + 2u, 0u);
    CHECK(libc_strlen(base) == 2u,
          "libc_strlen debe tratar 0x80 como byte no NUL");
}

static void test_libc_strncmp(void)
{
    KofxiStubState *state;

    /* len == 0 devuelve 0 sin leer ninguno de los punteros guest. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    CHECK(libc_strncmp(0x8C005100u, 0x8C005200u, 0u) == 0,
          "libc_strncmp con len 0 debe devolver 0");
    CHECK(state->mem_read8_count == 0u && state->mem_read16_count == 0u &&
          state->mem_read32_count == 0u,
          "libc_strncmp con len 0 no debe leer memoria guest");

    /* Un prefijo igual limitado por len no alcanza los bytes siguientes. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_mem_write8(0x8C005100u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C005100u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C005100u + 2u, (uint8_t)'c');
    hal_mem_write8(0x8C005100u + 3u, (uint8_t)'x');
    hal_mem_write8(0x8C005200u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C005200u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C005200u + 2u, (uint8_t)'c');
    hal_mem_write8(0x8C005200u + 3u, (uint8_t)'y');
    CHECK(libc_strncmp(0x8C005100u, 0x8C005200u, 3u) == 0,
          "libc_strncmp debe respetar el límite tras el prefijo igual");
    CHECK(state->mem_read8_count == 11u,
          "libc_strncmp debe conservar las relecturas del último par");

    /* La resta final es de bytes sin signo, incluso para el bit alto. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_mem_write8(0x8C005100u, 0xFFu);
    hal_mem_write8(0x8C005200u, 0x01u);
    CHECK(libc_strncmp(0x8C005100u, 0x8C005200u, 1u) == 254,
          "libc_strncmp debe devolver diferencia positiva sin signo");
    CHECK(state->mem_read8_count == 4u,
          "libc_strncmp debe releer el par que no coincide");

    kofxi_stub_reset();
    hal_mem_write8(0x8C005100u, 0x01u);
    hal_mem_write8(0x8C005200u, 0xFFu);
    CHECK(libc_strncmp(0x8C005100u, 0x8C005200u, 1u) == -254,
          "libc_strncmp debe devolver diferencia negativa sin signo");

    /* Un NUL en lhs después de un par igual termina antes de len. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_mem_write8(0x8C005100u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C005100u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C005100u + 2u, 0u);
    hal_mem_write8(0x8C005200u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C005200u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C005200u + 2u, 0u);
    hal_mem_write8(0x8C005200u + 3u, (uint8_t)'x');
    CHECK(libc_strncmp(0x8C005100u, 0x8C005200u, 5u) == 0,
          "libc_strncmp debe terminar ante NUL en lhs");
    CHECK(state->mem_read8_count == 11u,
          "libc_strncmp relee el NUL pero no avanza al byte siguiente");
}

static void test_libc_strncpy(void)
{
    KofxiStubState *state;
    uint32_t ret;
    uint64_t reads_before;
    uint64_t writes_before;
    uint32_t i;

    /* len == 0 no lee la fuente, no escribe y devuelve dst. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_mem_write8(0x8C005300u, 0xA5u);
    reads_before = state->mem_read8_count;
    writes_before = state->mem_write8_count;
    ret = libc_strncpy(0x8C005300u, 0x8C005400u, 0u);
    CHECK_EQ32(ret, 0x8C005300u, "libc_strncpy con len 0 devuelve dst");
    CHECK(state->mem_read8_count == reads_before,
          "libc_strncpy con len 0 no debe leer la fuente");
    CHECK(state->mem_write8_count == writes_before,
          "libc_strncpy con len 0 no debe escribir");
    CHECK(hal_mem_read8(0x8C005300u) == 0xA5u,
          "libc_strncpy con len 0 debe dejar dst intacto");

    /* Si no cabe el NUL, trunca sin añadirlo y deja intacto el byte siguiente. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C005400u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C005400u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C005400u + 2u, (uint8_t)'c');
    hal_mem_write8(0x8C005400u + 3u, (uint8_t)'d');
    hal_mem_write8(0x8C005300u + 3u, 0xEEu);
    ret = libc_strncpy(0x8C005300u, 0x8C005400u, 3u);
    CHECK_EQ32(ret, 0x8C005300u, "libc_strncpy truncada devuelve dst");
    CHECK(hal_mem_read8(0x8C005300u + 0u) == (uint8_t)'a' &&
          hal_mem_read8(0x8C005300u + 1u) == (uint8_t)'b' &&
          hal_mem_read8(0x8C005300u + 2u) == (uint8_t)'c',
          "libc_strncpy debe copiar exactamente len bytes al truncar");
    CHECK(hal_mem_read8(0x8C005300u + 3u) == 0xEEu,
          "libc_strncpy truncada no debe añadir un NUL tras len");

    /* Una fuente corta sí escribe el NUL y rellena todos los bytes restantes. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C005400u + 0u, (uint8_t)'h');
    hal_mem_write8(0x8C005400u + 1u, (uint8_t)'i');
    hal_mem_write8(0x8C005400u + 2u, 0u);
    for (i = 0u; i <= 6u; i++) {
        hal_mem_write8(0x8C005300u + i, 0xEEu);
    }
    state = kofxi_stub_state();
    ret = libc_strncpy(0x8C005300u, 0x8C005400u, 6u);
    CHECK(state->mem_read8_count == 5u,
          "libc_strncpy debe leer h e i dos veces y el NUL una vez");
    CHECK_EQ32(ret, 0x8C005300u, "libc_strncpy con padding devuelve dst");
    CHECK(hal_mem_read8(0x8C005300u + 0u) == (uint8_t)'h' &&
          hal_mem_read8(0x8C005300u + 1u) == (uint8_t)'i' &&
          hal_mem_read8(0x8C005300u + 2u) == 0u &&
          hal_mem_read8(0x8C005300u + 3u) == 0u &&
          hal_mem_read8(0x8C005300u + 4u) == 0u &&
          hal_mem_read8(0x8C005300u + 5u) == 0u,
          "libc_strncpy debe rellenar con ceros hasta len");
    CHECK(hal_mem_read8(0x8C005300u + 6u) == 0xEEu,
          "libc_strncpy no debe escribir después de len");
}

static void test_libc_rand_srand(void)
{
    KofxiStubState *state;
    uint64_t reads_before;
    uint64_t writes_before;

    /* srand escribe la semilla exacta y no lee ningún ancho de memoria. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    libc_srand(0x12345678u);
    reads_before = state->mem_read32_count;
    writes_before = state->mem_write32_count;
    CHECK_EQ32(read32(LIBC_RNG_STATE_ADDR), 0x12345678u,
               "libc_srand almacena la semilla exacta");
    CHECK(state->mem_read8_count == 0u && state->mem_read16_count == 0u &&
          state->mem_read32_count == reads_before,
          "libc_srand no debe leer memoria guest");
    CHECK(state->mem_write8_count == 0u && state->mem_write16_count == 0u &&
          state->mem_write32_count == writes_before &&
          state->mem_write32_count == 1u,
          "libc_srand debe hacer una sola escritura de 32 bits");

    /* La secuencia de la semilla 1 es fija, y no depende de libc del host. */
    kofxi_stub_reset();
    libc_srand(1u);
    state = kofxi_stub_state();
    reads_before = state->mem_read32_count;
    writes_before = state->mem_write32_count;
    CHECK(libc_rand() == 16838,
          "libc_rand con semilla 1 debe devolver 16838 primero");
    CHECK(state->mem_read32_count == reads_before + 1u &&
          state->mem_write32_count == writes_before + 1u &&
          state->mem_read8_count == 0u && state->mem_read16_count == 0u &&
          state->mem_write8_count == 0u && state->mem_write16_count == 0u,
          "libc_rand debe hacer una lectura y una escritura de 32 bits");
    CHECK(libc_rand() == 5758,
          "libc_rand con semilla 1 debe devolver 5758 segundo");
    CHECK(libc_rand() == 10113,
          "libc_rand con semilla 1 debe devolver 10113 tercero");

    /* Volver a sembrar reinicia la secuencia, aunque ya haya avanzado. */
    kofxi_stub_reset();
    libc_srand(1u);
    (void)libc_rand();
    (void)libc_rand();
    libc_srand(1u);
    CHECK(libc_rand() == 16838,
          "libc_srand debe reiniciar la secuencia con semilla 1");

    /* 0xFFFFFFFF fuerza overflow de 32 bits y fija estado completo + salida. */
    kofxi_stub_reset();
    libc_srand(0xFFFFFFFFu);
    CHECK(libc_rand() == 15929,
          "libc_rand debe enmascarar la salida tras el wrap de 32 bits");
    CHECK_EQ32(read32(LIBC_RNG_STATE_ADDR), 0xBE39E1CCu,
               "libc_rand debe almacenar el estado completo tras el wrap");
}

#define LIBC_LAST_ERROR_ADDR 0x8C38DC58u
#define LIBC_ERR_DIV_BY_ZERO  0x0000044Eu

static void test_libc_sdiv_udiv(void)
{
    kofxi_stub_reset();

    /* Valores normales, signos mezclados: división truncada hacia cero. */
    CHECK(libc_sdiv(2, 7) == 3, "libc_sdiv 7/2 debe ser 3");
    CHECK(libc_sdiv(2, -7) == -3, "libc_sdiv -7/2 debe ser -3");
    CHECK(libc_sdiv(-2, 7) == -3, "libc_sdiv 7/-2 debe ser -3");
    CHECK(libc_sdiv(-2, -7) == 3, "libc_sdiv -7/-2 debe ser 3");
    CHECK(libc_sdiv(1, 0) == 0, "libc_sdiv 0/1 debe ser 0");

    /* INT_MIN / -1: sin trampa en el original, wraparound a INT_MIN. */
    CHECK(libc_sdiv(-1, (int32_t)0x80000000) == (int32_t)0x80000000,
          "libc_sdiv INT_MIN/-1 debe hacer wraparound a INT_MIN");
    CHECK(libc_sdiv(1, (int32_t)0x80000000) == (int32_t)0x80000000,
          "libc_sdiv INT_MIN/1 debe ser INT_MIN");

    /* División por cero: retorna 0 y deja el código de error en el global. */
    kofxi_stub_reset();
    CHECK(read32(LIBC_LAST_ERROR_ADDR) == 0u,
          "precondición: g_libc_last_error debe arrancar en 0");
    CHECK(libc_sdiv(0, 123) == 0, "libc_sdiv por 0 debe devolver 0");
    CHECK_EQ32(read32(LIBC_LAST_ERROR_ADDR), LIBC_ERR_DIV_BY_ZERO,
               "libc_sdiv por 0 debe escribir el código de error");

    /* libc_udiv: valores normales y división por cero. */
    kofxi_stub_reset();
    CHECK(libc_udiv(3u, 10u) == 3u, "libc_udiv 10/3 debe ser 3");
    CHECK(libc_udiv(0xFFFFFFFFu, 0xFFFFFFFEu) == 0u,
          "libc_udiv sin signo debe tratar el bit alto como magnitud");
    CHECK(libc_udiv(0u, 5u) == 0u, "libc_udiv por 0 debe devolver 0");
    CHECK_EQ32(read32(LIBC_LAST_ERROR_ADDR), LIBC_ERR_DIV_BY_ZERO,
               "libc_udiv por 0 debe escribir el código de error");
}

static void test_libc_smod_umod(void)
{
    kofxi_stub_reset();

    /* Resto con signo del dividendo (semántica de % en C99). */
    CHECK(libc_smod(2, -7) == -1, "libc_smod -7%%2 debe ser -1");
    CHECK(libc_smod(-2, 7) == 1, "libc_smod 7%%-2 debe ser 1");
    CHECK(libc_smod(-2, -7) == -1, "libc_smod -7%%-2 debe ser -1");
    CHECK(libc_smod(3, 7) == 1, "libc_smod 7%%3 debe ser 1");

    /* INT_MIN % -1: sin caso especial, wraparound normal da resto 0. */
    CHECK(libc_smod(-1, (int32_t)0x80000000) == 0,
          "libc_smod INT_MIN%%-1 debe ser 0");

    /* División/módulo por cero: devuelve 0 y marca el error. */
    kofxi_stub_reset();
    CHECK(libc_smod(0, 42) == 0, "libc_smod por 0 debe devolver 0");
    CHECK_EQ32(read32(LIBC_LAST_ERROR_ADDR), LIBC_ERR_DIV_BY_ZERO,
               "libc_smod por 0 debe escribir el código de error");

    /* libc_umod: resto sin signo, y división por cero. */
    kofxi_stub_reset();
    CHECK(libc_umod(3u, 10u) == 1u, "libc_umod 10%%3 debe ser 1");
    CHECK(libc_umod(5u, 5u) == 0u, "libc_umod 5%%5 debe ser 0");
    CHECK(libc_umod(0u, 7u) == 0u, "libc_umod por 0 debe devolver 0");
    CHECK_EQ32(read32(LIBC_LAST_ERROR_ADDR), LIBC_ERR_DIV_BY_ZERO,
               "libc_umod por 0 debe escribir el código de error");
}

static void test_libc_movmem_bytes(void)
{
    uint32_t i;

    kofxi_stub_reset();

    /* len == 0 no debe escribir nada. */
    hal_mem_write8(0x8C006000u, 0xAAu);
    libc_movmem_bytes(0u, 0x8C006000u, 0x8C006100u);
    CHECK(hal_mem_read8(0x8C006000u) == 0xAAu,
          "libc_movmem_bytes con len 0 no debe escribir");

    /* len no múltiplo de 4 (corta a mitad de un grupo de 4). */
    for (i = 0u; i < 8u; i++) {
        hal_mem_write8(0x8C006100u + i, (uint8_t)(0x10u + i));
    }
    hal_mem_write8(0x8C006205u, 0xEEu);
    libc_movmem_bytes(5u, 0x8C006200u, 0x8C006100u);
    for (i = 0u; i < 5u; i++) {
        CHECK(hal_mem_read8(0x8C006200u + i) == (uint8_t)(0x10u + i),
              "libc_movmem_bytes debe copiar exactamente len bytes");
    }
    CHECK(hal_mem_read8(0x8C006205u) == 0xEEu,
          "libc_movmem_bytes no debe escribir después de len");

    /* len == 1 (caso extremo del corte a mitad de grupo). */
    hal_mem_write8(0x8C006300u, 0x7Fu);
    hal_mem_write8(0x8C006301u, 0xCCu);
    libc_movmem_bytes(1u, 0x8C006301u, 0x8C006300u);
    CHECK(hal_mem_read8(0x8C006301u) == 0x7Fu,
          "libc_movmem_bytes con len 1 debe copiar un solo byte");
}

static void test_libc_memmove(void)
{
    uint32_t i;
    uint32_t ret;

    /* dst == src: no debe tocar memoria (ni siquiera leerla). */
    kofxi_stub_reset();
    hal_mem_write8(0x8C006400u, 0x11u);
    ret = libc_memmove(0x8C006400u, 0x8C006400u, 16u);
    CHECK_EQ32(ret, 0x8C006400u, "libc_memmove dst==src debe devolver dst");
    CHECK(hal_mem_read8(0x8C006400u) == 0x11u,
          "libc_memmove dst==src no debe tocar memoria");

    /* len == 0: idem. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C006400u, 0x22u);
    ret = libc_memmove(0x8C006400u, 0x8C006500u, 0u);
    CHECK_EQ32(ret, 0x8C006400u, "libc_memmove len==0 debe devolver dst");
    CHECK(hal_mem_read8(0x8C006400u) == 0x22u,
          "libc_memmove len==0 no debe tocar memoria");

    /* Copia simple sin solape, alineada a word. */
    kofxi_stub_reset();
    for (i = 0u; i < 8u; i++) {
        hal_mem_write32(0x8C006600u + i * 4u, 0x3000u + i);
    }
    ret = libc_memmove(0x8C006700u, 0x8C006600u, 0x20u);
    CHECK_EQ32(ret, 0x8C006700u, "libc_memmove debe devolver dst");
    for (i = 0u; i < 8u; i++) {
        CHECK_EQ32(read32(0x8C006700u + i * 4u), 0x3000u + i,
                   "libc_memmove copia sin solape");
    }

    /*
     * Solape con dst > src (desplazamiento a la derecha): el original debe
     * copiar de atrás hacia adelante para no pisar src antes de leerlo.
     * Buffer de 12 bytes en 0x8C006800, dst = base+2, src = base, len=10.
     * Resultado esperado (semántica estándar de memmove):
     *   base[0..1] intactos, base[2..11] = valores originales de base[0..9].
     */
    kofxi_stub_reset();
    for (i = 0u; i < 12u; i++) {
        hal_mem_write8(0x8C006800u + i, (uint8_t)i);
    }
    ret = libc_memmove(0x8C006802u, 0x8C006800u, 10u);
    CHECK_EQ32(ret, 0x8C006802u, "libc_memmove solape dst>src devuelve dst");
    CHECK(hal_mem_read8(0x8C006800u) == 0u && hal_mem_read8(0x8C006801u) == 1u,
          "libc_memmove solape dst>src no debe tocar bytes anteriores a dst");
    for (i = 0u; i < 10u; i++) {
        CHECK(hal_mem_read8(0x8C006802u + i) == (uint8_t)i,
              "libc_memmove solape dst>src debe preservar el orden original");
    }

    /*
     * Solape con dst < src (desplazamiento a la izquierda): copia hacia
     * adelante. Buffer de 12 bytes en 0x8C006900, dst = base, src = base+2,
     * len = 10. Resultado esperado: base[0..9] = original base[2..11],
     * base[10..11] intactos.
     */
    kofxi_stub_reset();
    for (i = 0u; i < 12u; i++) {
        hal_mem_write8(0x8C006900u + i, (uint8_t)i);
    }
    ret = libc_memmove(0x8C006900u, 0x8C006902u, 10u);
    CHECK_EQ32(ret, 0x8C006900u, "libc_memmove solape dst<src devuelve dst");
    for (i = 0u; i < 10u; i++) {
        CHECK(hal_mem_read8(0x8C006900u + i) == (uint8_t)(i + 2u),
              "libc_memmove solape dst<src debe desplazar hacia adelante");
    }
    CHECK(hal_mem_read8(0x8C00690Au) == 10u && hal_mem_read8(0x8C00690Bu) == 11u,
          "libc_memmove solape dst<src no debe tocar bytes tras src+len");

    /*
     * La comparación de dirección del ASM es `cmp/hs`, o sea SIN signo. Los
     * casos de arriba no lo distinguen: todas sus direcciones están en
     * 0x8Cxxxxxx, o sea del mismo lado de 0x80000000, así que una comparación
     * con signo daría el mismo resultado y la diferencia pasaría inadvertida
     * (lo detectó la revisión por mutación de este lote).
     *
     * Este caso sí la fija: el stub colapsa los alias del SH-4 (physical =
     * addr & 0x1FFFFFFF), así que dst por P1 (0x8C006A02) y src por P0
     * (0x0C006A00) son el MISMO buffer físico solapado, pero quedan a lados
     * opuestos de 0x80000000.
     *   - sin signo (correcto): dst >= src → copia hacia atrás → preserva.
     *   - con signo (erróneo):  dst < src  → copia hacia adelante → corrompe.
     * Resultado esperado, idéntico al del solape dst>src de arriba:
     * base[2..11] = valores originales de base[0..9].
     */
    kofxi_stub_reset();
    for (i = 0u; i < 12u; i++) {
        hal_mem_write8(0x8C006A00u + i, (uint8_t)i);
    }
    ret = libc_memmove(0x8C006A02u, 0x0C006A00u, 10u);
    CHECK_EQ32(ret, 0x8C006A02u,
               "libc_memmove alias P1/P0 debe devolver dst tal cual");
    CHECK(hal_mem_read8(0x8C006A00u) == 0u && hal_mem_read8(0x8C006A01u) == 1u,
          "libc_memmove alias P1/P0 no debe tocar bytes anteriores a dst");
    for (i = 0u; i < 10u; i++) {
        CHECK(hal_mem_read8(0x8C006A02u + i) == (uint8_t)i,
              "libc_memmove debe comparar dst/src SIN signo (cmp/hs)");
    }
}

/* --- cart_io (lote 1) --- */

#define CART_IO_DMA_ACTIVE_ADDR 0x8C148150u
#define CART_IO_OP_BUSY_ADDR    0x8C148154u

static void test_cart_io_release_init_lock(void)
{
    kofxi_stub_reset();

    hal_mem_write32(CART_IO_OP_BUSY_ADDR, 1u);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 1u);
    cart_io_release_init_lock();
    CHECK_EQ32(read32(CART_IO_OP_BUSY_ADDR), 0u,
               "cart_io_release_init_lock debe poner g_cart_io_op_busy a 0");
    CHECK_EQ32(read32(CART_IO_DMA_ACTIVE_ADDR), 1u,
               "cart_io_release_init_lock no debe tocar g_cart_io_dma_active");
}

static void test_cart_io_set_irq_mask(void)
{
    KofxiStubState *state;
    uint32_t old;

    /* Devuelve el IMASK anterior y solo toca los bits 7:4 de SR. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_sh4_write_sr(0x700000F0u); /* IMASK = 0xF, resto con bits fuera de 7:4 */
    old = cart_io_set_irq_mask(0x3u);
    CHECK_EQ32(old, 0xFu, "cart_io_set_irq_mask debe devolver el IMASK previo");
    CHECK_EQ32(state->sr, 0x70000030u,
               "cart_io_set_irq_mask solo debe cambiar los bits 7:4 de SR");

    /* new_mask fuera de 4 bits se enmascara antes de escribir. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_sh4_write_sr(0x00000000u);
    old = cart_io_set_irq_mask(0xFFu);
    CHECK_EQ32(old, 0x0u, "cart_io_set_irq_mask debe leer IMASK==0 al inicio");
    CHECK_EQ32(state->sr, 0x000000F0u,
               "cart_io_set_irq_mask debe enmascarar new_mask a 4 bits");

    /* Segunda llamada: el "anterior" es lo que dejó la primera. */
    old = cart_io_set_irq_mask(0x0u);
    CHECK_EQ32(old, 0xFu,
               "cart_io_set_irq_mask debe encadenar: anterior == lo último escrito");
    CHECK_EQ32(state->sr, 0x00000000u,
               "cart_io_set_irq_mask con mask 0 debe limpiar IMASK");
}

static void test_cart_io_dma_abort_if_idle(void)
{
    KofxiStubState *state;
    int ret;

    /* DMA ocupado (SB_GDST bit0 = 1): no debe escribir NADA. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    kofxi_stub_seed_mmio(SB_GDST, 0x1u);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 1u);
    ret = cart_io_dma_abort_if_idle();
    CHECK(ret == 0, "cart_io_dma_abort_if_idle con DMA ocupado debe devolver 0");
    CHECK_EQ32(read32(CART_IO_DMA_ACTIVE_ADDR), 1u,
               "cart_io_dma_abort_if_idle con DMA ocupado no debe tocar el global");
    {
        size_t i;
        int saw_gden_write = 0;

        for (i = 0u; i < state->mmio_count; i++) {
            if (state->mmio[i].is_write && state->mmio[i].addr == SB_GDEN) {
                saw_gden_write = 1;
            }
        }
        CHECK(!saw_gden_write,
              "cart_io_dma_abort_if_idle con DMA ocupado no debe escribir SB_GDEN");
        CHECK(state->mmio_count == 1u,
              "cart_io_dma_abort_if_idle con DMA ocupado solo debe leer SB_GDST");
    }

    /* DMA idle (bit0 = 0): debe hacer las dos escrituras y devolver 1. */
    kofxi_stub_reset();
    state = kofxi_stub_state();
    kofxi_stub_seed_mmio(SB_GDST, 0x0u);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 1u);
    ret = cart_io_dma_abort_if_idle();
    CHECK(ret == 1, "cart_io_dma_abort_if_idle con DMA idle debe devolver 1");
    CHECK_EQ32(read32(CART_IO_DMA_ACTIVE_ADDR), 0u,
               "cart_io_dma_abort_if_idle con DMA idle debe limpiar el global");
    {
        size_t i;
        int saw_gden_write = 0;

        for (i = 0u; i < state->mmio_count; i++) {
            if (state->mmio[i].is_write && state->mmio[i].addr == SB_GDEN &&
                state->mmio[i].value == 0u) {
                saw_gden_write = 1;
            }
        }
        CHECK(saw_gden_write,
              "cart_io_dma_abort_if_idle con DMA idle debe escribir SB_GDEN=0");
    }
}

/*
 * Los tres casos de abajo salieron de la revisión de equivalencia del lote 1
 * de cart_io: dos mutaciones escapaban a la batería original (orden de las
 * escrituras y relectura de SB_GDST) y dos funciones resultaron NEEDS CHANGES
 * por número de accesos. Fijan observables, no solo resultados.
 */
static void test_cart_io_orden_y_accesos(void)
{
    KofxiStubState *state;
    size_t i;
    size_t gdst_reads;
    int gden_seen;

    /*
     * cart_io_dma_abort escribe SB_GDEN ANTES del global en SDRAM. El estado
     * final es el mismo en los dos órdenes, así que hace falta el sello
     * mem_writes_before: en el momento del store a SB_GDEN todavía no puede
     * haber ninguna escritura a memoria del guest.
     */
    kofxi_stub_reset();
    cart_io_dma_abort();
    state = kofxi_stub_state();
    gden_seen = 0;
    for (i = 0u; i < state->mmio_count; i++) {
        if (state->mmio[i].is_write && state->mmio[i].addr == SB_GDEN) {
            gden_seen = 1;
            CHECK(state->mmio[i].mem_writes_before == 0u,
                  "cart_io_dma_abort debe escribir SB_GDEN ANTES del global "
                  "(mem_writes_before esperado 0, obtuvo %u)",
                  (unsigned)state->mmio[i].mem_writes_before);
        }
    }
    CHECK(gden_seen, "cart_io_dma_abort debe escribir SB_GDEN");

    /*
     * cart_io_dma_abort_if_idle lee SB_GDST UNA sola vez, también en la rama
     * idle. Una relectura no cambia el resultado pero sí es observable.
     */
    kofxi_stub_reset();
    kofxi_stub_seed_mmio(SB_GDST, 0u); /* idle */
    CHECK(cart_io_dma_abort_if_idle() == 1,
          "cart_io_dma_abort_if_idle con DMA libre debe devolver 1");
    state = kofxi_stub_state();
    gdst_reads = 0u;
    for (i = 0u; i < state->mmio_count; i++) {
        if (!state->mmio[i].is_write && state->mmio[i].addr == SB_GDST) {
            gdst_reads++;
        }
    }
    CHECK(gdst_reads == 1u,
          "cart_io_dma_abort_if_idle debe leer SB_GDST exactamente 1 vez en la "
          "rama idle, leyó %u", (unsigned)gdst_reads);

    /*
     * cart_io_set_irq_mask lee SR DOS veces (stc en 0x8C03F0FE y 0x8C03F110) y
     * lo escribe una. Reutilizar la primera lectura da el mismo valor final
     * pero distinto número de accesos.
     */
    kofxi_stub_reset();
    hal_sh4_write_sr(0x700000F0u);
    state = kofxi_stub_state();
    state->sr_read_count = 0u;
    state->sr_write_count = 0u;
    CHECK(cart_io_set_irq_mask(0x3u) == 0xFu,
          "cart_io_set_irq_mask debe devolver el IMASK anterior");
    CHECK(state->sr_read_count == 2u,
          "cart_io_set_irq_mask debe leer SR 2 veces, leyó %u",
          (unsigned)state->sr_read_count);
    CHECK(state->sr_write_count == 1u,
          "cart_io_set_irq_mask debe escribir SR 1 vez, escribió %u",
          (unsigned)state->sr_write_count);
    CHECK_EQ32(hal_sh4_read_sr(), 0x70000030u,
               "cart_io_set_irq_mask solo toca los bits 7:4 de SR");
}

/*
 * libc_strncasecmp es un do-while: con n == 0 el original IGUAL lee el primer
 * byte de cada cadena y puede devolver -1. Un for lo devolvería 0 sin tocar
 * memoria. Ver el comentario de la función.
 */
static void test_libc_strncasecmp_n_cero(void)
{
    KofxiStubState *state;
    size_t lecturas_antes;

    /* n == 0 con primer byte distinto: debe devolver -1, no 0. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, (uint8_t)'a');
    hal_mem_write8(0x8C007100u, (uint8_t)'b');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 0u) == -1,
          "libc_strncasecmp con n==0 debe comparar igual el primer par (-1)");

    /* n == 0 con primer byte igual salvo mayúsculas: debe devolver 0. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, (uint8_t)'a');
    hal_mem_write8(0x8C007100u, (uint8_t)'A');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 0u) == 0,
          "libc_strncasecmp con n==0 y primer par igual debe devolver 0");

    /* Y que efectivamente TOQUE memoria con n == 0. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, (uint8_t)'x');
    hal_mem_write8(0x8C007100u, (uint8_t)'x');
    state = kofxi_stub_state();
    lecturas_antes = state->mem_read8_count;
    (void)libc_strncasecmp(0x8C007000u, 0x8C007100u, 0u);
    CHECK(state->mem_read8_count > lecturas_antes,
          "libc_strncasecmp con n==0 debe leer memoria igualmente");
}

static void test_cart_io_dma_abort(void)
{
    KofxiStubState *state;
    size_t i;
    int saw_gden_write = 0;

    kofxi_stub_reset();
    state = kofxi_stub_state();
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 1u);
    cart_io_dma_abort();
    CHECK_EQ32(read32(CART_IO_DMA_ACTIVE_ADDR), 0u,
               "cart_io_dma_abort debe limpiar g_cart_io_dma_active");
    for (i = 0u; i < state->mmio_count; i++) {
        if (state->mmio[i].is_write && state->mmio[i].addr == SB_GDEN &&
            state->mmio[i].value == 0u) {
            saw_gden_write = 1;
        }
    }
    CHECK(saw_gden_write, "cart_io_dma_abort debe escribir SB_GDEN=0");
}

static void test_libc_strncasecmp(void)
{
    /* Igual, distinto caso. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u + 0u, (uint8_t)'K');
    hal_mem_write8(0x8C007000u + 1u, (uint8_t)'O');
    hal_mem_write8(0x8C007000u + 2u, (uint8_t)'F');
    hal_mem_write8(0x8C007100u + 0u, (uint8_t)'k');
    hal_mem_write8(0x8C007100u + 1u, (uint8_t)'o');
    hal_mem_write8(0x8C007100u + 2u, (uint8_t)'f');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 3u) == 0,
          "libc_strncasecmp debe ignorar mayúsculas/minúsculas");

    /* Distinto (sin relación de caso). */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, (uint8_t)'a');
    hal_mem_write8(0x8C007100u, (uint8_t)'b');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 1u) == -1,
          "libc_strncasecmp debe devolver -1 ante cualquier diferencia");

    /* n agotado sin diferencias -> 0. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u + 0u, (uint8_t)'a');
    hal_mem_write8(0x8C007000u + 1u, (uint8_t)'b');
    hal_mem_write8(0x8C007100u + 0u, (uint8_t)'A');
    hal_mem_write8(0x8C007100u + 1u, (uint8_t)'B');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 2u) == 0,
          "libc_strncasecmp con n agotado sin diferencias debe devolver 0");

    /* NUL en uno de los dos: difieren sin uppercasing, -1. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, 0u);
    hal_mem_write8(0x8C007100u, (uint8_t)'a');
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 4u) == -1,
          "libc_strncasecmp con NUL en un solo lado debe devolver -1");

    /* NUL en ambos: iguales, 0. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, 0u);
    hal_mem_write8(0x8C007100u, 0u);
    CHECK(libc_strncasecmp(0x8C007000u, 0x8C007100u, 4u) == 0,
          "libc_strncasecmp con NUL en ambos lados debe devolver 0");

    /* Nunca devuelve algo distinto de 0 o -1, incluso con diferencia grande. */
    kofxi_stub_reset();
    hal_mem_write8(0x8C007000u, 0x01u);
    hal_mem_write8(0x8C007100u, 0xFEu);
    {
        int32_t ret = libc_strncasecmp(0x8C007000u, 0x8C007100u, 1u);

        CHECK(ret == 0 || ret == -1,
              "libc_strncasecmp solo debe devolver 0 o -1, nunca el signo de la diferencia");
    }
}

/* --- Arranque completo --- */

static int load_and_poison(const char *cart_path)
{
    kofxi_stub_reset();
    if (kofxi_stub_load_cart(cart_path) != 0) {
        printf("FAIL: no se pudo cargar %s\n", cart_path);
        g_failures++;
        return -1;
    }

    /*
     * Valor inicial de CCR con todos los bits que la máscara 0x89AF debe
     * conservar, más bits que debe descartar (0x7650): así el read/modify/write
     * es comprobable.
     */
    kofxi_stub_seed_ccr(0xFFFFu);

    /* Regiones que el arranque debe rellenar o limpiar. */
    poison(STACK_MARK_BEG, STACK_MARK_END);
    poison(LOW_RAM_DST, LOW_RAM_DST + 0x20u);
    poison(BSS_ZERO_BYTE_BEG, BSS_GUARD_END);
    return 0;
}

/* El constructor debe consumir los 63 pares completos de sus dos pools. */
static void test_dbgmenu_init_labels(const char *cart_path)
{
    static const uint32_t pool_first[] = { 0x8C05D170u, 0x8C05D324u };
    static const uint32_t pool_last[] = { 0x8C05D238u, 0x8C05D444u };
    KofxiStubState *state;
    uint64_t reads_before;
    uint64_t writes_before;
    uint32_t installed = 0u;
    size_t range;

    if (load_and_poison(cart_path) != 0) {
        return;
    }

    state = kofxi_stub_state();
    reads_before = state->mem_read32_count;
    writes_before = state->mem_write32_count;
    dbgmenu_init_labels();

    CHECK(state->mem_read32_count == reads_before + 126u,
          "dbgmenu_init_labels debe leer dos dwords por cada una de 63 entradas");
    CHECK(state->mem_write32_count == writes_before + 63u,
          "dbgmenu_init_labels debe escribir exactamente las 63 entradas");
    CHECK(state->mem_read8_count == 0u && state->mem_read16_count == 0u &&
          state->mem_write8_count == 0u && state->mem_write16_count == 0u,
          "dbgmenu_init_labels sólo debe acceder con ancho de 32 bits");

    for (range = 0u; range < 2u; range++) {
        uint32_t pair;

        for (pair = pool_first[range]; pair <= pool_last[range]; pair += 8u) {
            uint32_t entry = read32(pair);
            uint32_t name = read32(pair + 4u);

            CHECK(read32(entry + DBGMENU_ENTRY_OFF_NAME) == name,
                  "par %u del pool del menú: esperaba 0x%08X, obtuvo 0x%08X",
                  (unsigned)installed, (unsigned)name,
                  (unsigned)read32(entry + DBGMENU_ENTRY_OFF_NAME));
            installed++;
        }
    }
    CHECK(installed == 63u,
          "los dos pools del menú deben contener 63 pares (fueron %u)",
          (unsigned)installed);
}

static void test_full_boot(const char *cart_path)
{
    const KofxiStubState *st;
    uint32_t i;

    if (load_and_poison(cart_path) != 0) {
        return;
    }

    kofxi_stub_run_start();
    st = kofxi_stub_state();

    /* 0. La cabecera SYSTEM_X_APP con la que se cargó la imagen. */
    CHECK_EQ32(st->cart_destination, CART_IMAGE_BEG, "destino de la cabecera");
    CHECK_EQ32(st->cart_length, 0x00122820u, "longitud de la cabecera");
    CHECK_EQ32(st->cart_entry, CART_IMAGE_BEG, "entry de la cabecera");
    CHECK_EQ32(st->cart_destination + st->cart_length, CART_IMAGE_END,
               "la imagen debe terminar en 0x8C132820");

    /* 1. El arranque llega al coordinador principal exactamente una vez. */
    CHECK(st->coordinator_calls == 1u,
          "el coordinador principal debe llamarse una vez (fueron %u)",
          (unsigned)st->coordinator_calls);
    CHECK(st->halted == 0,
          "crt_entry no debe llegar al bucle final si el coordinador no vuelve");

    /* 2. Registros de CPU con los valores de los pools. */
    CHECK_EQ32(st->sr, 0x700000F0u, "SR final");
    CHECK_EQ32(st->vbr, 0x8C00F400u, "VBR");
    CHECK_EQ32(st->fpscr, 0x00040000u, "FPSCR (PR = 1)");

    /* 3. Las tres pilas, en orden. */
    CHECK(st->stack_write_count == 3u,
          "deben instalarse 3 pilas (fueron %u)",
          (unsigned)st->stack_write_count);
    if (st->stack_write_count == 3u) {
        CHECK_EQ32(st->stack_writes[0], 0xAC00F400u, "pila temporal P2");
        CHECK_EQ32(st->stack_writes[1], 0x8C00F400u, "pila del paso 3");
        CHECK_EQ32(st->stack_writes[2], 0x8C00F000u, "pila definitiva");
    }

    /*
     * 3b. Volumen exacto de escrituras a la SDRAM. Esto fija el trabajo
     *     realizado, no solo el estado final: un rango mal calculado que
     *     termine con el mismo contenido (por ejemplo rellenar "SEGA" sobre
     *     todo el BSS y limpiarlo después) igual cambia estas cuentas.
     *
     *     write32 = marca de pila 0x3000/4 + guard 0x20/4 + stubs 0x20/4
     *               + zero de dwords (0x38DC60-0x15EA80)/4
     *     write8  = memset 0x400 + zero de bytes (0x15EA80-0x132900)
     *               + copia 4 (0x1C); la copia 2 tiene rango vacío.
     */
    CHECK(st->mem_write32_count == 575624u,
          "escrituras de 32 bits: esperaba 575624, obtuvo %llu",
          (unsigned long long)st->mem_write32_count);
    CHECK(st->mem_write8_count == 181660u,
          "escrituras de 8 bits: esperaba 181660, obtuvo %llu",
          (unsigned long long)st->mem_write8_count);
    CHECK(st->mem_write16_count == 0u,
          "el arranque no debe hacer escrituras de 16 bits (fueron %llu)",
          (unsigned long long)st->mem_write16_count);

    /*
     * 3c. Los dos valores escritos en SR, en orden. El primero es un paso
     *     intermedio que el segundo sobreescribe, pero en el hardware real es
     *     observable (con él corre todo el tramo hasta 0x8C010094).
     */
    CHECK(st->sr_write_count == 2u,
          "SR debe escribirse 2 veces (fueron %u)",
          (unsigned)st->sr_write_count);
    if (st->sr_write_count == 2u) {
        /* SR arranca en 0 en la stub: (0 & 0xFFFFFF0F) | 0xF0 = 0xF0. */
        CHECK_EQ32(st->sr_writes[0], 0x000000F0u, "SR intermedio (IMASK = 0xF)");
        CHECK_EQ32(st->sr_writes[1], 0x700000F0u, "SR final");
    }

    /*
     * 3d. Secuencia completa de escrituras a CCR. Con CCR sembrado en 0xFFFF
     *     la primera fija la máscara: (0xFFFF & 0x89AF) | 0x0800 = 0x89AF.
     *     Después startup_disable_cache lo deja en 0, así que la tercera, ya
     *     desde 0, vale sólo 0x0800.
     */
    {
        static const uint32_t k_ccr_writes[3] = {
            0x000089AFu, /* startup_configure_cache, desde 0xFFFF */
            0x00000000u, /* startup_disable_cache                 */
            0x00000800u  /* startup_vector_entry, desde 0          */
        };
        size_t seen = 0u;
        size_t k;

        for (k = 0u; k < st->mmio_count && k < KOFXI_MMIO_MAX; k++) {
            if (st->mmio[k].is_write == 1u && st->mmio[k].addr == 0xFF00001Cu) {
                if (seen < 3u) {
                    CHECK_EQ32(st->mmio[k].value, k_ccr_writes[seen],
                               "escritura a CCR");
                }
                seen++;
            }
        }
        CHECK(seen == 3u, "CCR debe escribirse 3 veces (fueron %u)",
              (unsigned)seen);
        CHECK_EQ32(st->ccr, 0x00000800u, "CCR final");
    }

    /*
     * 3e. Orden de las fases, por el inicio de cada región contigua escrita
     *     con write32. El estado final no distingue el orden; esto sí.
     */
    CHECK(st->region_count == 4u,
          "deben escribirse 4 regiones de 32 bits (fueron %u)",
          (unsigned)st->region_count);
    if (st->region_count == 4u) {
        CHECK_EQ32(st->region_starts[0], STACK_MARK_BEG,
                   "fase 1: marca de pila");
        CHECK_EQ32(st->region_starts[1], BSS_GUARD_BEG,
                   "fase 2: guard de BSS");
        CHECK_EQ32(st->region_starts[2], LOW_RAM_DST,
                   "fase 3: stubs de RAM baja (startup_install_vectors)");
        CHECK_EQ32(st->region_starts[3], BSS_ZERO_DWORD_BEG,
                   "fase 4: zero de dwords (crt_init_sections)");
    }

    /* 4. Primer acceso MMIO: PT_ALPHA_REF del PVR. */
    CHECK(st->mmio_count > 0u && st->mmio[0].is_write == 1u &&
          st->mmio[0].addr == 0xA05F811Cu && st->mmio[0].value == 0xFFu,
          "el primer MMIO debe ser PT_ALPHA_REF (*0xA05F811C) = 0xFF");

    /* 5. Los stubs SH-4 en RAM baja (sobre memoria envenenada). */
    for (i = 0u; i < 8u; i++) {
        CHECK_EQ32(read32(LOW_RAM_DST + i * 4u), k_expected_stubs[i],
                   "stub de RAM baja");
    }

    /* 6. La rama del monitor de depuración NO se toma con la imagen real. */
    CHECK_EQ32(read32(DBG_PROBE_ADDR), 0u,
               "0x8C004000 debe seguir en cero con la imagen real");
    CHECK_EQ32(read32(DBG_HOOK_B_ADDR), k_expected_stubs[6],
               "sin monitor, 0x8C000018 conserva el stub nop; nop");

    /* 7. Las dos marcas de agua "SEGA". */
    (void)range_all_eq32(STACK_MARK_BEG, STACK_MARK_END, SEGA_WORD,
                         "marca de pila 0x8C00C000..0x8C00F000");
    (void)range_all_eq32(BSS_GUARD_BEG, BSS_GUARD_END, SEGA_WORD,
                         "guard de BSS 0x8C38DC60..0x8C38DC80");

    /*
     * 8. El guard sobrevive a crt_init_sections porque el zero de dwords
     *    termina en 0x8C38DC60 exclusive: el dword justo anterior quedó en
     *    cero y el guard sigue con "SEGA".
     */
    CHECK_EQ32(read32(BSS_GUARD_BEG - 4u), 0u,
               "el dword anterior al guard debe quedar en cero");

    /* 9. Los dos rangos que crt_init_sections pone a cero, de punta a punta. */
    (void)range_all_eq32(BSS_ZERO_BYTE_BEG, BSS_ZERO_DWORD_BEG, 0u,
                         "zero de bytes 0x8C132900..0x8C15EA80");
    (void)range_all_eq32(BSS_ZERO_DWORD_BEG, BSS_ZERO_DWORD_END, 0u,
                         "zero de dwords 0x8C15EA80..0x8C38DC60");

    /* 10. La copia 4: 0x8C132804..0x8C132820 desde 0x8C1164B0. */
    for (i = 0u; i < (COPY2_END - COPY2_DST); i += 4u) {
        CHECK_EQ32(read32(COPY2_DST + i), read32(COPY2_SRC + i),
                   "copia 4 de crt_init_sections");
    }
    /* El SP inicial vive en 0x8C1164B4, dentro de la fuente de esa copia. */
    CHECK_EQ32(read32(0x8C1164B4u), 0x8C00F000u,
               "*0x8C1164B4 debe ser la pila definitiva");
}

/*
 * La rama del monitor de depuración sí se toma cuando la firma está puesta.
 * Es la única forma de cubrirla, porque en Atomiswave retail nunca ocurre.
 */
static void test_debug_monitor_branch(const char *cart_path)
{
    if (load_and_poison(cart_path) != 0) {
        return;
    }

    hal_mem_write32(DBG_PROBE_ADDR, DBG_SIGNATURE);
    startup_install_vectors();

    CHECK_EQ32(read32(0x8C001000u), 0x002B003Bu, "hook A (brk; rte)");
    CHECK_EQ32(read32(0x8C000018u), 0x402B9401u, "hook B (mov.w; jmp @r4)");
    CHECK_EQ32(read32(0x8C00001Cu), 0x0100E501u, "hook C (mov #1,r5)");

    /* Los stubs que el hook no pisa siguen igual. */
    CHECK_EQ32(read32(0x8C000000u), k_expected_stubs[0],
               "el stub de halt no se pisa");
    CHECK_EQ32(read32(0x8C000010u), k_expected_stubs[4],
               "el stub de excepción no se pisa");
}

/*
 * Las tablas de init/fini, ahora que el único constructor está levantado.
 *
 * Esto cierra el circuito completo: crt_run_init_arrays lee la tabla de
 * init 1, despacha 0x8C05D0D0 por kofxi_call_void, y ese constructor
 * (dbgmenu_init_labels) instala los 63 nombres del menú de debug.
 */
static void test_crt_callback_tables(const char *cart_path)
{
    if (load_and_poison(cart_path) != 0) {
        return;
    }

    /* La única entrada real de init 1, verificada en la imagen. */
    CHECK_EQ32(read32(0x8C132800u), 0x8C05D0D0u,
               "la única entrada de init 1 debe ser 0x8C05D0D0");

    /* Ya está levantada, así que el despachador la resuelve. */
    CHECK(kofxi_dispatch_status(0x8C05D0D0u) == KOFXI_DISPATCH_OK,
          "0x8C05D0D0 debe resolver (fue %d)",
          (int)kofxi_dispatch_status(0x8C05D0D0u));
    CHECK(kofxi_resolve_void(0x8C05D0D0u) == dbgmenu_init_labels,
          "0x8C05D0D0 debe resolver a dbgmenu_init_labels");

    /*
     * Antes de correr, el campo +0x8 de las entradas está en cero en la
     * imagen: el nombre lo instala el constructor en runtime.
     */
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_OFF_NAME), 0u,
               "el nombre de la entrada 0 debe venir en cero en la imagen");

    /* Recorre init 0 (vacía) y init 1 (una entrada, que ahora sí se llama). */
    crt_run_init_arrays();

    /*
     * Y quedó instalado. La entrada 0 es "MUTEKI": structs de 16 bytes desde
     * 0x8C126DF8 y buffers de nombre de 16 bytes desde 0x8C10FF50.
     */
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_OFF_NAME),
               DBGMENU_NAMES_BASE,
               "la entrada 0 debe apuntar al primer nombre");
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_SIZE +
                      DBGMENU_ENTRY_OFF_NAME),
               DBGMENU_NAMES_BASE + DBGMENU_ENTRY_SIZE,
               "la entrada 1 debe apuntar al segundo nombre");

    /* El layout de la entrada, leído byte a byte de la imagen. */
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_OFF_BIT), 1u,
               "el bit de la entrada 0 debe ser 1");
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_SIZE +
                      DBGMENU_ENTRY_OFF_BIT), 2u,
               "el bit de la entrada 1 debe ser 2");
    CHECK_EQ32(read32(DBGMENU_ENTRIES_BASE + DBGMENU_ENTRY_OFF_UNK_C),
               0xFFFFFFFFu, "unk_0xC de la entrada 0 debe ser -1");

    /* Las de fini siguen vacías, así que no despachan nada. */
    crt_run_fini_arrays();
}

/* El despachador en sí: los cuatro resultados de KofxiDispatchStatus. */
static void test_dispatch(void)
{
    size_t i;

    kofxi_stub_reset();

    /* 1. Las funciones levantadas resuelven, y a la función correcta. */
    CHECK(kofxi_resolve_void(0x8C010268u) == crt_entry,
          "0x8C010268 debe resolver a crt_entry");
    CHECK(kofxi_resolve_void(0x8C0102A0u) == crt_init_sections,
          "0x8C0102A0 debe resolver a crt_init_sections");

    /*
     * 2. Los tres stubs de RAM baja. Son la razón de que el despachador tenga
     *    que cubrir direcciones que no son funciones del binario:
     *    *0x8C1164C8 = 0x8C000000 es un puntero por defecto del juego.
     */
    CHECK(kofxi_resolve_void(0x8C000000u) == kofxi_stub_halt,
          "0x8C000000 debe resolver al stub de halt");
    CHECK(kofxi_resolve_void(0x8C000010u) == kofxi_stub_rte,
          "0x8C000010 debe resolver al stub de rte");
    CHECK(kofxi_resolve_void(0x8C000018u) == kofxi_stub_rts,
          "0x8C000018 debe resolver al stub de rts");

    /* 3. Una función conocida por Ghidra pero sin levantar. */
    CHECK(kofxi_dispatch_status(0x8C05AA44u) == KOFXI_DISPATCH_KNOWN_UNLIFTED,
          "el coordinador 0x8C05AA44 debe ser conocido-sin-levantar (fue %d)",
          (int)kofxi_dispatch_status(0x8C05AA44u));

    /* 4. Una dirección que no es nada. */
    CHECK(kofxi_dispatch_status(0xDEADBEEFu) == KOFXI_DISPATCH_UNKNOWN,
          "0xDEADBEEF debe ser desconocida (fue %d)",
          (int)kofxi_dispatch_status(0xDEADBEEFu));

    /*
     * 5. La tabla TIENE que estar ordenada: kofxi_resolve_void hace búsqueda
     *    binaria. Los stubs (0x8C000000...) van antes que las funciones del
     *    binario (0x8C010000...), así que concatenar en vez de mezclar rompe
     *    la búsqueda de forma silenciosa. Pasó al escribir el generador.
     */
    for (i = 1u; i < g_kofxi_dispatch_void_count; i++) {
        CHECK(g_kofxi_dispatch_void[i - 1u].addr <
              g_kofxi_dispatch_void[i].addr,
              "la tabla de despacho debe estar ordenada (i=%u: 0x%08X >= 0x%08X)",
              (unsigned)i, (unsigned)g_kofxi_dispatch_void[i - 1u].addr,
              (unsigned)g_kofxi_dispatch_void[i].addr);
    }
    for (i = 1u; i < g_kofxi_known_unlifted_count; i++) {
        CHECK(g_kofxi_known_unlifted[i - 1u] < g_kofxi_known_unlifted[i],
              "g_kofxi_known_unlifted debe estar ordenada (i=%u)", (unsigned)i);
    }
    for (i = 1u; i < g_kofxi_probable_unmapped_count; i++) {
        CHECK(g_kofxi_probable_unmapped[i - 1u] <
              g_kofxi_probable_unmapped[i],
              "g_kofxi_probable_unmapped debe estar ordenada (i=%u)",
              (unsigned)i);
    }

    /* 6. Cada entrada de la tabla resuelve a sí misma (búsqueda coherente). */
    for (i = 0u; i < g_kofxi_dispatch_void_count; i++) {
        CHECK(kofxi_resolve_void(g_kofxi_dispatch_void[i].addr) ==
              g_kofxi_dispatch_void[i].fn,
              "la entrada %u de la tabla debe resolver a sí misma",
              (unsigned)i);
    }
}


int main(int argc, char **argv)
{
    const char *cart_path = NULL;

    test_libc_memset();
    test_libc_movmem_words();
    test_libc_strlen();
    test_libc_strncmp();
    test_libc_strncpy();
    test_libc_rand_srand();
    test_libc_sdiv_udiv();
    test_libc_smod_umod();
    test_libc_movmem_bytes();
    test_libc_memmove();
    test_libc_strncasecmp();
    test_cart_io_release_init_lock();
    test_cart_io_set_irq_mask();
    test_cart_io_dma_abort_if_idle();
    test_cart_io_dma_abort();
    test_cart_io_orden_y_accesos();
    test_libc_strncasecmp_n_cero();
    test_dispatch();

    if (argc > 1) {
        cart_path = argv[1];
    }
#ifdef KOFXI_CART_IMAGE
    if (cart_path == NULL) {
        cart_path = KOFXI_CART_IMAGE;
    }
#endif

    if (cart_path == NULL) {
        printf("sin imagen del cart: se saltan las pruebas de arranque\n");
        return (g_failures == 0) ? 77 : 1;
    }

    test_full_boot(cart_path);
    test_debug_monitor_branch(cart_path);
    test_dbgmenu_init_labels(cart_path);
    test_crt_callback_tables(cart_path);

    if (g_failures != 0) {
        printf("%d comprobaciones fallaron\n", g_failures);
        return 1;
    }
    printf("startup: todas las comprobaciones pasaron\n");
    return 0;
}
