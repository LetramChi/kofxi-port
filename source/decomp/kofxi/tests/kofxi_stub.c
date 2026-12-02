/* kofxi_stub.c — implementación de la HAL para los tests de host de KOF XI. */

#include "kofxi_stub.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_sh4.h"
#include "startup.h"

static uint32_t rd_u32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint8_t *g_sdram;
static KofxiStubState g_state;
static jmp_buf g_exit_point;
static int g_exit_armed;
static uint32_t g_last_write32_addr;

/* Valores sembrados para hal_mmio_read32 (ver kofxi_stub_seed_mmio). */
typedef struct kofxi_mmio_seed {
    uint32_t addr;
    uint32_t value;
} KofxiMmioSeed;

static KofxiMmioSeed g_mmio_seeds[KOFXI_MMIO_SEED_MAX];
static size_t g_mmio_seed_count;

void kofxi_stub_seed_mmio(uint32_t addr, uint32_t value)
{
    size_t i;

    for (i = 0u; i < g_mmio_seed_count; i++) {
        if (g_mmio_seeds[i].addr == addr) {
            g_mmio_seeds[i].value = value;
            return;
        }
    }
    if (g_mmio_seed_count < KOFXI_MMIO_SEED_MAX) {
        g_mmio_seeds[g_mmio_seed_count].addr = addr;
        g_mmio_seeds[g_mmio_seed_count].value = value;
        g_mmio_seed_count++;
    }
}

static int kofxi_stub_find_mmio_seed(uint32_t addr, uint32_t *value)
{
    size_t i;

    for (i = 0u; i < g_mmio_seed_count; i++) {
        if (g_mmio_seeds[i].addr == addr) {
            *value = g_mmio_seeds[i].value;
            return 1;
        }
    }
    return 0;
}

uint8_t *kofxi_stub_sdram(void)
{
    return g_sdram;
}

KofxiStubState *kofxi_stub_state(void)
{
    return &g_state;
}

void kofxi_stub_seed_ccr(uint32_t value)
{
    g_state.ccr = value;
}

void kofxi_stub_reset(void)
{
    if (g_sdram == NULL) {
        g_sdram = (uint8_t *)malloc(KOFXI_SDRAM_SIZE);
        if (g_sdram == NULL) {
            fprintf(stderr, "kofxi_stub: sin memoria para la SDRAM\n");
            exit(1);
        }
    }
    hal_mem_set_ram(g_sdram);
    memset(g_sdram, 0, KOFXI_SDRAM_SIZE);
    memset(&g_state, 0, sizeof(g_state));
    g_exit_armed = 0;
    g_last_write32_addr = 0u;
    g_mmio_seed_count = 0u;
}

/*
 * Colapsa los alias del SH-4. P0 0x0C..., P1 0x8C..., P2 0xAC... y P3
 * 0xCC... ven la misma SDRAM física en 0x0C000000; los 24 bits bajos son el
 * offset dentro de los 16 MiB.
 */
int kofxi_stub_addr_to_offset(uint32_t addr, uint32_t *offset)
{
    uint32_t physical = addr & 0x1FFFFFFFu;

    if (physical < 0x0C000000u || physical >= 0x0D000000u) {
        return -1;
    }
    *offset = physical & 0x00FFFFFFu;
    return 0;
}

/* --- hal_mem: los accesores son inline en el header; aquí solo la traza --- */

/*
 * Los contadores y el orden de fases que comprueba test_startup salían de
 * interponer en los accesores cuando eran funciones `extern`. Ahora son
 * `static inline`, así que se usa el hook HAL_MEM_TRACE del header (activado
 * por el CMakeLists de los tests).
 */

static void stub_log6(uint32_t fn, uint32_t a, uint32_t b, uint32_t c,
                      uint32_t d, uint32_t e, uint32_t f);

void kofxi_stub_mark_reads32(uint32_t addr, uint32_t tag)
{
    g_state.mark_addr = addr;
    g_state.mark_tag = tag;
    g_state.mark_on = 1;
}

void kofxi_stub_mark2_reads32(uint32_t addr, uint32_t tag)
{
    g_state.mark2_addr = addr;
    g_state.mark2_tag = tag;
    g_state.mark2_on = 1;
}

void hal_mem_trace_read(uint8_t width, uint32_t addr, uint32_t value)
{
    if (g_state.mark2_on && width == 32u && addr == g_state.mark2_addr) {
        stub_log6(g_state.mark2_tag, addr, value, 0u, 0u, 0u, 0u);
    }
    if (g_state.mark_on && width == 32u && addr == g_state.mark_addr) {
        stub_log6(g_state.mark_tag, addr, value, 0u, 0u, 0u, 0u);
    }
    switch (width) {
    case 8u:  g_state.mem_read8_count++;  break;
    case 16u: g_state.mem_read16_count++; break;
    default:  g_state.mem_read32_count++; break;
    }
}

void kofxi_stub_watch_write32(uint32_t addr)
{
    g_state.watch_addr = addr;
    g_state.watch_on = 1;
    g_state.watch_count = 0u;
}

void hal_mem_trace_write(uint8_t width, uint32_t addr, uint32_t value)
{

    g_state.mem_write_seq++;

    if (width == 8u) {
        g_state.mem_write8_count++;
        return;
    }
    if (width == 16u) {
        g_state.mem_write16_count++;
        return;
    }

    if (g_state.watch_on && addr == g_state.watch_addr) {
        if (g_state.watch_count < 16u) {
            g_state.watch_values[g_state.watch_count] = value;
            g_state.watch_seq[g_state.watch_count] = g_state.mem_write_seq;
        }
        g_state.watch_count++;
    }

    /* Una región nueva empieza donde la dirección no continúa la anterior. */
    if (g_state.mem_write32_count == 0u || addr != g_last_write32_addr + 4u) {
        if (g_state.region_count < KOFXI_REGION_MAX) {
            g_state.region_starts[g_state.region_count] = addr;
        }
        g_state.region_count++;
    }
    g_last_write32_addr = addr;
    g_state.mem_write32_count++;
}

/* --- hal_mmio: sólo se registra, con un modelo trivial de CCR --- */

static void stub_log_mmio(uint8_t is_write, uint8_t width, uint32_t addr,
                          uint32_t value)
{
    if (g_state.mmio_count < KOFXI_MMIO_MAX) {
        KofxiMmioEvent *e = &g_state.mmio[g_state.mmio_count];

        e->is_write = is_write;
        e->width = width;
        e->addr = addr;
        e->mem_writes_before = g_state.mem_write_seq;
        e->value = value;
    }
    g_state.mmio_count++;
}

uint8_t hal_mmio_read8(uint32_t addr)
{
    stub_log_mmio(0u, 8u, addr, 0u);
    return 0u;
}

uint16_t hal_mmio_read16(uint32_t addr)
{
    stub_log_mmio(0u, 16u, addr, 0u);
    return 0u;
}

uint32_t hal_mmio_read32(uint32_t addr)
{
    uint32_t value;

    if (addr == 0xFF00001Cu) {
        value = g_state.ccr;
    } else if (!kofxi_stub_find_mmio_seed(addr, &value)) {
        value = 0u;
    }

    stub_log_mmio(0u, 32u, addr, value);
    return value;
}

void hal_mmio_write8(uint32_t addr, uint8_t value)
{
    stub_log_mmio(1u, 8u, addr, value);
}

void hal_mmio_write16(uint32_t addr, uint16_t value)
{
    stub_log_mmio(1u, 16u, addr, value);
}

void hal_mmio_write32(uint32_t addr, uint32_t value)
{
    if (addr == 0xFF00001Cu) {
        g_state.ccr = value;
    }
    stub_log_mmio(1u, 32u, addr, value);
}

/* --- hal_sh4 --- */

void hal_sh4_dcache_invalidate_range(uint32_t addr, uint32_t length)
{
    g_state.cache_invalidate_count++;
    g_state.cache_addr = addr;
    g_state.cache_length = length;
    g_state.cache_mem_writes_before = g_state.mem_write_seq;
    g_state.cache_mmio_before = g_state.mmio_count;
}

void hal_sh4_write_sr(uint32_t value)
{
    if (g_state.sr_write_count < KOFXI_SR_WRITE_MAX) {
        g_state.sr_writes[g_state.sr_write_count] = value;
    }
    g_state.sr_write_count++;
    g_state.sr = value;
}

uint32_t hal_sh4_read_sr(void)
{
    g_state.sr_read_count++;
    return g_state.sr;
}

void hal_sh4_write_vbr(uint32_t value)
{
    g_state.vbr = value;
}

uint32_t hal_sh4_read_vbr(void)
{
    g_state.vbr_read_count++;
    return g_state.vbr;
}

void hal_sh4_write_fpscr(uint32_t value)
{
    g_state.fpscr = value;
}

void hal_sh4_set_stack_pointer(uint32_t value)
{
    if (g_state.stack_write_count <
        sizeof(g_state.stack_writes) / sizeof(g_state.stack_writes[0])) {
        g_state.stack_writes[g_state.stack_write_count] = value;
    }
    g_state.stack_write_count++;
}

void hal_sh4_sleep(void)
{
}

void hal_sh4_jump_to(uint32_t addr)
{
    (void)addr;
    if (g_exit_armed) {
        longjmp(g_exit_point, 1);
    }
    exit(1);
}

void hal_sh4_halt(void)
{
    g_state.halted = 1;
    if (g_exit_armed) {
        longjmp(g_exit_point, 2);
    }
    exit(1);
}

/*
 * 0x8C05AA44 — el coordinador principal todavía no está levantado. Para el
 * test cuenta la llamada y corta la corrida, que es exactamente donde termina
 * el arranque.
 */
void kofxi_main_coordinator(void)
{
    g_state.coordinator_calls++;
    if (g_exit_armed) {
        longjmp(g_exit_point, 3);
    }
}

static void stub_log6(uint32_t fn, uint32_t a, uint32_t b, uint32_t c,
                      uint32_t d, uint32_t e, uint32_t f)
{
    size_t i = g_state.unlifted_call_count;

    if (i < sizeof(g_state.unlifted_calls) / sizeof(g_state.unlifted_calls[0])) {
        g_state.unlifted_calls[i].fn = fn;
        g_state.unlifted_calls[i].a = a;
        g_state.unlifted_calls[i].b = b;
        g_state.unlifted_calls[i].c = c;
        g_state.unlifted_calls[i].d = d;
        g_state.unlifted_calls[i].e = e;
        g_state.unlifted_calls[i].f = f;
        g_state.unlifted_calls[i].mem_writes_before = g_state.mem_write_seq;
    }
    g_state.unlifted_call_count++;
}

static void stub_log_unlifted(uint32_t fn, uint32_t a, uint32_t b)
{
    stub_log6(fn, a, b, 0u, 0u, 0u, 0u);
}


/* 0x8C0298A0, 0x8C045860, 0x8C041460 — sin levantar; sólo se registran. */
/* De gfx_ctx_upload_fog_params, sin levantar. */
void FUN_8c053278(uint32_t ctx, uint32_t *handle_out)
{
    *handle_out = 0x4242u;
    stub_log_unlifted(0x8C053278u, ctx, 0u);
}
void FUN_8c053060(uint32_t handle, uint32_t data_addr, uint32_t bytes)
{
    stub_log6(0x8C053060u, handle, data_addr, bytes, 0u, 0u, 0u);
}
void FUN_8c053220(uint32_t ctx, uint32_t header) { stub_log_unlifted(0x8C053220u, ctx, header); }


void FUN_8c041460(uint32_t arg)
{
    stub_log_unlifted(0x8C041460u, arg, 0u);
}

/* De gfx_frame_node_start_render (estado 4). */
void FUN_8c04108a(uint32_t a) { stub_log_unlifted(0x8C04108Au, a, 0u); }





void kofxi_stub_run_crt_entry(void)
{
    g_exit_armed = 1;
    if (setjmp(g_exit_point) == 0) {
        crt_entry();
    }
    g_exit_armed = 0;
}

void kofxi_stub_run_start(void)
{
    g_exit_armed = 1;
    if (setjmp(g_exit_point) == 0) {
        kofxi_start();
    }
    g_exit_armed = 0;
}

int kofxi_stub_load_cart(const char *path)
{
    FILE *f = fopen(path, "rb");
    uint8_t header[0x100];
    uint32_t src_offset;
    uint32_t destination;
    uint32_t length;
    uint32_t entry;
    uint32_t offset;
    size_t got;

    if (f == NULL) {
        return -1;
    }
    if (fread(header, 1u, sizeof(header), f) != sizeof(header)) {
        fclose(f);
        return -1;
    }

    /*
     * Misma cabecera que usa boot_launch_game de la BIOS (decomp/bios):
     * +0x60 offset en la EPR, +0x64 destino, +0x68 longitud, +0x6C entry.
     * Se respeta la longitud declarada en vez de volcar el archivo entero,
     * para que la RAM fuera de la imagen quede como la deja el hardware.
     */
    src_offset = rd_u32le(header + 0x60);
    destination = rd_u32le(header + 0x64);
    length = rd_u32le(header + 0x68);
    entry = rd_u32le(header + 0x6C);

    if (length == 0u || length > KOFXI_SDRAM_SIZE) {
        fclose(f);
        return -1;
    }
    if (kofxi_stub_addr_to_offset(destination, &offset) != 0) {
        fclose(f);
        return -1;
    }
    if ((uint64_t)offset + (uint64_t)length > (uint64_t)KOFXI_SDRAM_SIZE) {
        fclose(f);
        return -1;
    }
    if (fseek(f, (long)src_offset, SEEK_SET) != 0) {
        fclose(f);
        return -1;
    }

    got = fread(g_sdram + offset, 1u, (size_t)length, f);
    fclose(f);
    if (got != (size_t)length) {
        return -1;
    }

    g_state.cart_destination = destination;
    g_state.cart_length = length;
    g_state.cart_entry = entry;
    return 0;
}

/* Callee del forwarding Sec4 sin levantar. */
uint32_t uni_extern_8c079a54(uint32_t a)
{
    (void)a;
    return 0u;
}
