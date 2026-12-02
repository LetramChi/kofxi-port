/*
 * hal_stub.h — plataforma host mínima para ejecutar la BIOS de Atomiswave.
 *
 * La implementación mantiene un único contexto activo mientras se ejecuta
 * boot_reset(). Los accesos MMIO se entregan al callback inmediatamente; no
 * se conserva una lista de eventos, porque el memtest genera millones.
 */
#ifndef HAL_STUB_H
#define HAL_STUB_H

#include <stddef.h>
#include <stdint.h>

#include "hal_mmio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HAL_STUB_COIN_SEQUENCE_MAX 16u

typedef enum hal_stub_event_kind {
    HAL_STUB_EVENT_READ = 0,
    HAL_STUB_EVENT_WRITE = 1
} HalStubEventKind;

typedef struct hal_stub_event {
    HalStubEventKind kind;
    uint8_t width;
    uint32_t addr;
    uint32_t value;
} HalStubEvent;

typedef void (*HalStubEventCallback)(const HalStubEvent *event, void *opaque);

typedef enum hal_stub_stop_reason {
    HAL_STUB_STOP_NONE = 0,
    HAL_STUB_STOP_JUMP = 1,
    HAL_STUB_STOP_RETURNED = 2,
    HAL_STUB_STOP_HALT = 3,     /* hal_sh4_halt(): `bra .` (p. ej. ERROR 00) */
    HAL_STUB_STOP_LIMIT = 4     /* se alcanzó hal_stub_set_event_limit() */
} HalStubStopReason;

typedef struct hal_stub_config {
    /* PDTRA bits 9:8. 0 selects the first video timing table. */
    uint16_t pdtra;

    /* Values returned by successive reads of AW_COIN_INPUT. */
    const uint32_t *coin_values;
    size_t coin_count;

    /* Number of busy reads after each GDST start. One is enough to exercise
       the polling loop while keeping the smoke test deterministic. */
    uint32_t gdst_busy_reads;

    /* Synthetic values placed in the cart header when its initial DMA starts. */
    uint32_t header_offset;
    uint32_t header_destination;
    uint32_t header_length;
    uint32_t header_entry;
} HalStubConfig;

typedef struct HalStub HalStub;

HalStub *hal_stub_create(void);
void hal_stub_destroy(HalStub *stub);

/* Reset runtime state while retaining the loaded ROM, configuration and
   callback. The next run starts with an empty SDRAM and unloaded cart header. */
void hal_stub_reset(HalStub *stub);

/* Returns zero on success, -1 for an invalid configuration. */
int hal_stub_configure(HalStub *stub, const HalStubConfig *config);
int hal_stub_set_coin_sequence(HalStub *stub, const uint32_t *values,
                               size_t count);
void hal_stub_set_event_callback(HalStub *stub, HalStubEventCallback callback,
                                 void *opaque);

/* Initial hardware register value (the hardware's reset state), re-applied
   by every hal_stub_reset(). Width is 8, 16 or 32. The address may be any
   P0-P3 alias. */
int hal_stub_seed_register(HalStub *stub, uint32_t addr, uint8_t width,
                           uint32_t value);

/* Fixed value returned by every read of a register whose read-back does not
   reflect writes on real hardware (e.g. the SH4_RFCR refresh counter, or
   PVR registers with read-only bits). Takes precedence over written values. */
int hal_stub_force_read(HalStub *stub, uint32_t addr, uint8_t width,
                        uint32_t value);

/* Uses the real 256-byte cart header instead of the synthetic one built from
   HalStubConfig. In that mode the backup-ID flash is left exactly as loaded
   from the ROM, so an erased flash takes the NOTICE path like real hardware.
   Pass NULL to go back to the synthetic header. */
int hal_stub_set_cart_header(HalStub *stub, const uint8_t *header,
                             size_t length);

/* Stops the run with HAL_STUB_STOP_LIMIT after this many HAL events (for
   paths that never end, like the ERROR 01 blink loop). 0 = no limit. */
void hal_stub_set_event_limit(HalStub *stub, uint64_t limit);

/* Simulates a faulty SDRAM cell: every 32-bit write to this address stores the
   value with bit 0 flipped (makes the BIOS RAM test fail). 0 = no fault. */
void hal_stub_set_sdram_fault(HalStub *stub, uint32_t addr);

/* Bytes written over the BIOS flash (a copy of the ROM) on every reset, e.g.
   the cart ID at 0x18000 so the backup check takes the "ID matches" path. */
int hal_stub_preset_flash(HalStub *stub, uint32_t offset, const uint8_t *data,
                          size_t length);

/* Loads exactly BIOS_ROM_SIZE bytes from a raw bios0.ic23 image. */
int hal_stub_load_rom(HalStub *stub, const char *path);

/* Executes boot_reset() under setjmp/longjmp. The normal cold boot ends at
   hal_sh4_jump_to(), yielding HAL_STUB_STOP_JUMP. */
HalStubStopReason hal_stub_run_boot(HalStub *stub);

HalStubStopReason hal_stub_get_stop_reason(const HalStub *stub);
uint32_t hal_stub_get_jump_target(const HalStub *stub);
uint32_t hal_stub_get_sr(const HalStub *stub);
uint64_t hal_stub_get_event_count(const HalStub *stub);

#ifdef __cplusplus
}
#endif

#endif /* HAL_STUB_H */
