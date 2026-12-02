/*
 * smoke_boot.c — recorrido host del arranque normal hasta el entry point del
 * cartucho. La prueba observa una secuencia pequeña de eventos y deja que el
 * callback descarte inmediatamente el resto de los accesos del memtest.
 */

#include <inttypes.h>
#include <stdio.h>

#include "hal_regs.h"
#include "hal_stub.h"

enum smoke_stage {
    SMOKE_EXPECT_RESET_WCR2,
    SMOKE_EXPECT_RESET_CCR,
    SMOKE_EXPECT_GDUNLOCK,
    SMOKE_EXPECT_HEADER_GDSTAR,
    SMOKE_EXPECT_HEADER_GDST,
    SMOKE_EXPECT_GAME_GDSTAR,
    SMOKE_EXPECT_FINAL_CCR,
    SMOKE_SEQUENCE_COMPLETE
};

struct smoke_trace {
    enum smoke_stage stage;
};

static void smoke_event(const HalStubEvent *event, void *opaque)
{
    struct smoke_trace *trace = (struct smoke_trace *)opaque;

    if (event->kind != HAL_STUB_EVENT_WRITE || event->width != 32u) {
        return;
    }

    switch (trace->stage) {
    case SMOKE_EXPECT_RESET_WCR2:
        if (event->addr == SH4_WCR2 && event->value == 0x618066D8u) {
            trace->stage = SMOKE_EXPECT_RESET_CCR;
        }
        break;
    case SMOKE_EXPECT_RESET_CCR:
        if (event->addr == SH4_CCR && event->value == 0x0000090Du) {
            trace->stage = SMOKE_EXPECT_GDUNLOCK;
        }
        break;
    case SMOKE_EXPECT_GDUNLOCK:
        if (event->addr == SB_GDUNLOCK && event->value == 0x0000A677u) {
            trace->stage = SMOKE_EXPECT_HEADER_GDSTAR;
        }
        break;
    case SMOKE_EXPECT_HEADER_GDSTAR:
        if (event->addr == SB_GDSTAR && event->value == 0x0C010000u) {
            trace->stage = SMOKE_EXPECT_HEADER_GDST;
        }
        break;
    case SMOKE_EXPECT_HEADER_GDST:
        if (event->addr == SB_GDST && event->value == 1u) {
            trace->stage = SMOKE_EXPECT_GAME_GDSTAR;
        }
        break;
    case SMOKE_EXPECT_GAME_GDSTAR:
        if (event->addr == SB_GDSTAR && event->value == 0x0C020000u) {
            trace->stage = SMOKE_EXPECT_FINAL_CCR;
        }
        break;
    case SMOKE_EXPECT_FINAL_CCR:
        if (event->addr == SH4_CCR && event->value == 0x00000808u) {
            trace->stage = SMOKE_SEQUENCE_COMPLETE;
        }
        break;
    case SMOKE_SEQUENCE_COMPLETE:
        break;
    }
}

static const char *rom_path_from_argv(int argc, char **argv)
{
    if (argc > 1) {
        return argv[1];
    }
#ifdef ATOMISWAVE_BIOS_ROM
    return ATOMISWAVE_BIOS_ROM;
#else
    return NULL;
#endif
}

int main(int argc, char **argv)
{
    static const uint32_t coins[] = {0u, 3u};
    HalStubConfig config;
    struct smoke_trace trace;
    HalStub *stub;
    const char *rom_path;
    FILE *rom_file;
    HalStubStopReason reason;

    rom_path = rom_path_from_argv(argc, argv);
    if (rom_path == NULL) {
        puts("smoke boot: SKIP (pass bios0.ic23 as argv[1] or set ATOMISWAVE_BIOS_ROM)");
        return 77;
    }

    rom_file = fopen(rom_path, "rb");
    if (rom_file == NULL) {
        fprintf(stderr, "smoke boot: SKIP (ROM not found: %s)\n", rom_path);
        return 77;
    }
    fclose(rom_file);

    stub = hal_stub_create();
    if (stub == NULL) {
        fputs("smoke boot: cannot allocate HAL stub\n", stderr);
        return 1;
    }

    config.pdtra = 0u;
    config.coin_values = coins;
    config.coin_count = sizeof(coins) / sizeof(coins[0]);
    config.gdst_busy_reads = 1u;
    config.header_offset = 0x2468ACE0u;
    config.header_destination = 0x0C020000u;
    config.header_length = 0x00100000u;
    config.header_entry = 0x0C020000u;

    trace.stage = SMOKE_EXPECT_RESET_WCR2;
    hal_stub_set_event_callback(stub, smoke_event, &trace);
    if (hal_stub_configure(stub, &config) != 0 ||
        hal_stub_load_rom(stub, rom_path) != 0) {
        fprintf(stderr, "smoke boot: cannot load 128 KiB ROM: %s\n", rom_path);
        hal_stub_destroy(stub);
        return 1;
    }

    reason = hal_stub_run_boot(stub);
    if (reason != HAL_STUB_STOP_JUMP ||
        hal_stub_get_jump_target(stub) != 0xAC020000u ||
        hal_stub_get_sr(stub) != 0x700000F0u ||
        trace.stage != SMOKE_SEQUENCE_COMPLETE ||
        hal_stub_get_event_count(stub) == 0u) {
        fprintf(stderr,
                "smoke boot: FAIL reason=%d jump=%08" PRIx32
                " sr=%08" PRIx32 " stage=%d events=%" PRIu64 "\n",
                (int)reason, hal_stub_get_jump_target(stub),
                hal_stub_get_sr(stub), (int)trace.stage,
                hal_stub_get_event_count(stub));
        hal_stub_destroy(stub);
        return 1;
    }

    printf("smoke boot: PASS jump=%08" PRIx32 " sr=%08" PRIx32
           " events=%" PRIu64 "\n",
           hal_stub_get_jump_target(stub), hal_stub_get_sr(stub),
           hal_stub_get_event_count(stub));
    hal_stub_destroy(stub);
    return 0;
}
