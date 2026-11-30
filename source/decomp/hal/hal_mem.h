/*
 * hal_mem.h — acceso a la memoria del guest por dirección de 32 bits.
 *
 * Diferencia con hal_mmio.h: eso es para registros de hardware, donde la
 * dirección ES el dato. Esto es para RAM normal del SH-4 (SDRAM de 16 MiB) a
 * la que el código original llega por una dirección absoluta: variables
 * globales, la pila, los stubs de RAM baja, las marcas de agua del CRT.
 *
 * Regla de decomp/CONVENTIONS.md y de docs/decomp/PROMPT_kofxi.md: **no
 * reutilizar punteros host para direcciones guest de 32 bits**. Una dirección
 * del SH-4 es un `uint32_t`, nunca un `void *`, porque el host puede ser de
 * 64 bits y porque la misma dirección física se ve por varios alias (P0
 * 0x0C..., P1 0x8C..., P2 0xAC..., P3 0xCC...) que el original usa a
 * propósito. Esa regla vale para la API: el puntero base de aquí abajo es un
 * detalle de la implementación y la lógica del juego nunca lo toca.
 *
 * Los accesores son `static inline` a propósito: el juego lee y escribe
 * globales por dirección absoluta constantemente, así que una llamada a
 * función por acceso no se podría inlinear entre unidades de traducción. Con
 * esta forma cada acceso compila a un `base[addr & mask]`. Ver
 * docs/plans/plan_port_multiplataforma.md § Decisión 1: no es una
 * optimización especulativa, es que la forma de esta API es lo caro de
 * cambiar más adelante.
 */
#ifndef HAL_MEM_H
#define HAL_MEM_H

#include <stdint.h>
#include <string.h>

/*
 * El SH-4 de esta placa es little-endian, igual que las cinco plataformas
 * destino (Windows, Linux, macOS, Switch, PS4). Los accesores de abajo
 * dependen de eso: copian los bytes crudos y los interpretan en el orden del
 * host. Si alguna vez se compila en big-endian hay que reemplazarlos por
 * lecturas byte a byte explícitas, así que mejor fallar ruidosamente aquí.
 */
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && \
    __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#error "hal_mem.h asume un host little-endian; ver el comentario de arriba."
#endif

/*
 * Traza opt-in de accesos. Se activa con -DHAL_MEM_TRACE y se compila
 * completamente fuera si no está definida, así que no cuesta nada en release.
 *
 * Existe porque los tests comprueban propiedades que el estado final de la
 * memoria no distingue: el volumen exacto de escrituras, el orden de las
 * fases del arranque, y que un bucle relea su puntero de límite en cada
 * iteración. Antes eso se lograba interponiendo en los accesores cuando eran
 * funciones `extern`; al pasarlos a `inline` hace falta este hook explícito.
 * Misma idea que la traza MMIO de la BIOS (decomp/hal/stub/).
 *
 * Ojo: la traza de LECTURAS es de volumen muy alto (el arranque hace cientos
 * de miles), así que quien la implemente debe contar o filtrar, no acumular.
 */
#if defined(HAL_MEM_TRACE)
void hal_mem_trace_read(uint8_t width, uint32_t addr, uint32_t value);
void hal_mem_trace_write(uint8_t width, uint32_t addr, uint32_t value);
#define HAL_MEM_TRACED_READ(w, a, v)  hal_mem_trace_read((w), (a), (uint32_t)(v))
#define HAL_MEM_TRACED_WRITE(w, a, v) hal_mem_trace_write((w), (a), (uint32_t)(v))
#else
#define HAL_MEM_TRACED_READ(w, a, v)  ((void)0)
#define HAL_MEM_TRACED_WRITE(w, a, v) ((void)0)
#endif

/* Tamaño de la SDRAM del Atomiswave y máscara de los alias P0-P3. */
#define HAL_MEM_SDRAM_SIZE  0x01000000u
#define HAL_MEM_SDRAM_MASK  0x00FFFFFFu

/*
 * Base de los 16 MiB de SDRAM del guest. La instala la plataforma antes de
 * ejecutar cualquier cosa del juego (hal_mem_set_ram). La lógica levantada
 * nunca la lee directamente.
 */
extern uint8_t *g_hal_mem_ram;

void hal_mem_set_ram(uint8_t *ram);

/*
 * hal_mem_resolve — offset dentro de la SDRAM para una dirección del guest.
 *
 * Colapsa los alias P0/P1/P2/P3 al mismo almacenamiento, igual que el
 * hardware. En builds de debug, una dirección fuera de la SDRAM aborta con un
 * mensaje; en release solo se aplica la máscara, que es lo que hace el
 * hardware de todos modos (la SDRAM se repite dentro de su ventana).
 */
#if defined(HAL_MEM_CHECKED)
void hal_mem_fail(uint32_t addr, const char *what);

static inline uint32_t hal_mem_resolve(uint32_t addr, const char *what)
{
    uint32_t physical = addr & 0x1FFFFFFFu;

    if (physical < 0x0C000000u || physical >= 0x0D000000u) {
        hal_mem_fail(addr, what);
    }
    return physical & HAL_MEM_SDRAM_MASK;
}
#else
static inline uint32_t hal_mem_resolve(uint32_t addr, const char *what)
{
    (void)what;
    return addr & HAL_MEM_SDRAM_MASK;
}
#endif

static inline uint8_t hal_mem_read8(uint32_t addr)
{
    uint8_t value = g_hal_mem_ram[hal_mem_resolve(addr, "read8")];

    HAL_MEM_TRACED_READ(8u, addr, value);
    return value;
}

static inline uint16_t hal_mem_read16(uint32_t addr)
{
    uint16_t value;

    memcpy(&value, g_hal_mem_ram + hal_mem_resolve(addr, "read16"),
           sizeof value);
    HAL_MEM_TRACED_READ(16u, addr, value);
    return value;
}

static inline uint32_t hal_mem_read32(uint32_t addr)
{
    uint32_t value;

    memcpy(&value, g_hal_mem_ram + hal_mem_resolve(addr, "read32"),
           sizeof value);
    HAL_MEM_TRACED_READ(32u, addr, value);
    return value;
}

static inline void hal_mem_write8(uint32_t addr, uint8_t value)
{
    HAL_MEM_TRACED_WRITE(8u, addr, value);
    g_hal_mem_ram[hal_mem_resolve(addr, "write8")] = value;
}

static inline void hal_mem_write16(uint32_t addr, uint16_t value)
{
    HAL_MEM_TRACED_WRITE(16u, addr, value);
    memcpy(g_hal_mem_ram + hal_mem_resolve(addr, "write16"), &value,
           sizeof value);
}

static inline void hal_mem_write32(uint32_t addr, uint32_t value)
{
    HAL_MEM_TRACED_WRITE(32u, addr, value);
    memcpy(g_hal_mem_ram + hal_mem_resolve(addr, "write32"), &value,
           sizeof value);
}

#endif /* HAL_MEM_H */
