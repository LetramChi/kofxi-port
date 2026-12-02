/*
 * kofxi_stub.h — plataforma host mínima para ejecutar el arranque de KOF XI.
 *
 * Modela los 16 MiB de SDRAM del Atomiswave como un array del host y colapsa
 * los alias P0/P1/P2/P3 al mismo almacenamiento, igual que el hardware. Los
 * accesos MMIO se guardan en una lista corta (el arranque hace pocos).
 */
#ifndef KOFXI_STUB_H
#define KOFXI_STUB_H

#include <stddef.h>
#include <stdint.h>

#define KOFXI_SDRAM_SIZE   0x01000000u  /* 16 MiB */
#define KOFXI_MMIO_MAX     1200u
#define KOFXI_MMIO_SEED_MAX 8u
#define KOFXI_REGION_MAX   16u
#define KOFXI_SR_WRITE_MAX 8u

typedef struct kofxi_mmio_event {
    uint8_t is_write;
    uint8_t width;
    uint32_t addr;
    uint32_t value;
    /* Escrituras a memoria del guest ocurridas ANTES de este acceso MMIO.
       Hace observable el ORDEN entre un store a un registro de hardware y uno
       a un global en SDRAM, que ni el estado final ni los contadores por
       separado distinguen. */
    uint32_t mem_writes_before;
} KofxiMmioEvent;

/* Estado observable tras una corrida. */
typedef struct kofxi_stub_state {
    KofxiMmioEvent mmio[KOFXI_MMIO_MAX];
    size_t mmio_count;

    /* Contador monotónico de escrituras a memoria del guest; sella cada
       KofxiMmioEvent para fijar el orden relativo MMIO vs SDRAM. */
    uint32_t mem_write_seq;

    /* Lecturas de SR. Algunas rutinas del original leen SR más de una vez y
       el número de accesos es observable, aunque el valor final no cambie. */
    size_t sr_read_count;
    size_t vbr_read_count;
    size_t cache_invalidate_count;
    uint32_t cache_addr;
    uint32_t cache_length;
    uint32_t cache_mem_writes_before;
    size_t cache_mmio_before;

    uint32_t sr;
    uint32_t vbr;
    uint32_t fpscr;
    uint32_t ccr;

    /* Cada valor escrito en SR, en orden: un paso intermedio que luego se
       sobreescribe sigue siendo observable en el hardware real. */
    uint32_t sr_writes[KOFXI_SR_WRITE_MAX];
    size_t sr_write_count;

    /* Inicio de cada región contigua escrita con write32, en orden. Fija el
       ORDEN de las fases del arranque, que el estado final no distingue. */
    uint32_t region_starts[KOFXI_REGION_MAX];
    size_t region_count;

    uint32_t stack_writes[8];
    size_t stack_write_count;

    size_t coordinator_calls;

    /* Llamadas a funciones de gráficos sin levantar, en orden: dirección
       original y hasta dos argumentos. Hace observable el ORDEN entre ellas
       y respecto a lo que sí está levantado. */
    struct {
        uint32_t fn;
        uint32_t a;
        uint32_t b;
        uint32_t c;
        uint32_t d;
        uint32_t e;
        uint32_t f;
        uint64_t mem_writes_before;
    } unlifted_calls[64];
    size_t unlifted_call_count;
    int halted;

    /* Cuentas de escrituras a la SDRAM. Fijan el VOLUMEN de trabajo, no solo
       el estado final: un rango mal calculado que acabe en el mismo
       contenido igual cambia estas cuentas. */
    uint64_t mem_write8_count;
    uint64_t mem_write16_count;
    uint64_t mem_write32_count;

    /* Valores escritos (32 bits) a la dirección vigilada, en orden. Hace
       observable un valor TRANSITORIO —un flag que se pone y se quita
       alrededor de otra escritura— que el estado final no distingue. */
    uint32_t watch_addr;
    int watch_on;
    uint32_t watch_values[16];
    uint32_t watch_seq[16];   /* mem_write_seq justo después de cada escritura vigilada */
    size_t watch_count;

    /* Marca por lectura: cada read32 de esta dirección deja una entrada en el
       log de llamadas (fn = tag, a = dirección, b = valor leído). Conserva el
       ORDEN respecto a las llamadas a funciones sin levantar. */
    uint32_t mark_addr;
    uint32_t mark_tag;
    int mark_on;
    uint32_t mark2_addr;   /* una segunda dirección vigilada */
    uint32_t mark2_tag;
    int mark2_on;

    /* Cuentas de lecturas. Permiten comprobar propiedades como "el bucle
       relee su puntero de límite en cada iteración", que el estado final de
       la memoria no distingue. */
    uint64_t mem_read8_count;
    uint64_t mem_read16_count;
    uint64_t mem_read32_count;

    /* Campos de la cabecera SYSTEM_X_APP que se usaron para cargar. */
    uint32_t cart_destination;
    uint32_t cart_length;
    uint32_t cart_entry;
} KofxiStubState;

void kofxi_stub_reset(void);

/* Empieza a registrar los write32 a `addr` (hasta el próximo reset). */
void kofxi_stub_watch_write32(uint32_t addr);

/* Registra en el log de llamadas cada read32 de `addr` con el `tag` como fn. */
void kofxi_stub_mark_reads32(uint32_t addr, uint32_t tag);
void kofxi_stub_mark2_reads32(uint32_t addr, uint32_t tag);

/* Valores que devuelven los stubs de funciones sin levantar. */

/* Valor inicial de CCR, como lo deja la BIOS. Sin esto el registro arranca en
   cero y la máscara de read/modify/write no se puede comprobar. */
void kofxi_stub_seed_ccr(uint32_t value);

/*
 * Siembra el valor que devolverá hal_mmio_read32 para `addr` hasta el
 * próximo kofxi_stub_reset(). Sin esto no hay forma de ejercitar una rama de
 * lectura de MMIO cuyo valor no sea 0 (p.ej. "DMA ocupado" en
 * cart_io_dma_abort_if_idle) ni las direcciones especiales ya modeladas
 * (como CCR, que sigue teniendo su propio camino en kofxi_stub_seed_ccr).
 * No afecta hal_mmio_read8/16, que siguen devolviendo siempre 0.
 */
void kofxi_stub_seed_mmio(uint32_t addr, uint32_t value);

KofxiStubState *kofxi_stub_state(void);

/* Acceso directo a la SDRAM modelada, sin registrar eventos. */
uint8_t *kofxi_stub_sdram(void);
int kofxi_stub_addr_to_offset(uint32_t addr, uint32_t *offset);

/* Carga la imagen descifrada del cart como hace el GD-DMA de la BIOS: lee la
   cabecera SYSTEM_X_APP y copia exactamente la longitud declarada al destino
   que indica, dejando el resto de la SDRAM intacto. Devuelve 0 en éxito. */
int kofxi_stub_load_cart(const char *path);

/* Corren el arranque bajo setjmp/longjmp; vuelven cuando el coordinador
   principal es llamado (que es donde termina el arranque). */
void kofxi_stub_run_crt_entry(void);
void kofxi_stub_run_start(void);

#endif /* KOFXI_STUB_H */
