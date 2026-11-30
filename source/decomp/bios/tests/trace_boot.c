/*
 * trace_boot.c — corre el boot completo contra la HAL stub y escribe la traza
 * de accesos MMIO en el mismo formato y con el mismo filtro que la
 * instrumentación de flycast (core/hw/sh4/sh4_mem.cpp, KOFXI_BIOS_MMIO_TRACE):
 *
 *   - solo P4 (>= 0xFF000000) y la ventana física Holly/AW 0x005F0000-0x0070FFFF;
 *   - accesos consecutivos idénticos (op, ancho, dirección, valor) colapsados;
 *   - lecturas de SPG_STATUS reducidas al bit VSYNC, como el normalizador.
 *
 * Las condiciones de la corrida replican la captura de referencia
 * (tests/fixtures/kofxi_boot_mmio_rle.jsonl): header real del cart, flash de
 * backup borrada (camino NOTICE), monedas 0 y luego 0xF (salta el test de RAM
 * y muestra el logo), PDTRA = 0 y los valores de reset de flycast para los
 * registros que el boot lee.
 *
 * Uso: trace_boot <bios0.ic23> <imagen del cart descifrada> <salida.jsonl> [opciones]
 *   --coins A,B       valores de las lecturas de AW_COIN_INPUT (def. 0,0xF)
 *   --pdtra N         bits 9:8 de PDTRA = tipo de cable (def. 0)
 *   --flash-id-match  pre-graba el ID del cart en la flash 0x18000 (sin NOTICE)
 *   --ram-fault ADDR  celda de SDRAM defectuosa (ERROR 00)
 *   --header-xor OFF  invierte el byte OFF del header del cart (ERROR 01 si OFF<16)
 *   --event-limit N   corta tras N eventos de HAL (caminos que no terminan)
 * Sale con 77 (SKIP) si falta alguna de las dos imágenes.
 */

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_regs.h"
#include "hal_stub.h"

#define CART_HEADER_SIZE 0x100u

typedef struct TraceState {
    FILE *out;
    int have_previous;
    HalStubEvent previous;
    uint64_t written;
} TraceState;

static int traced_address(uint32_t addr)
{
    uint32_t physical = addr & 0x1FFFFFFFu;

    return addr >= 0xFF000000u ||
           (physical >= 0x005F0000u && physical <= 0x0070FFFFu);
}

static void trace_event(const HalStubEvent *event, void *opaque)
{
    TraceState *state = (TraceState *)opaque;
    HalStubEvent current = *event;

    if (!traced_address(current.addr)) {
        return;
    }
    if (current.kind == HAL_STUB_EVENT_READ && current.addr == PVR_SPG_STATUS) {
        current.value &= PVR_SPG_STATUS_VSYNC;
    }
    if (state->have_previous && state->previous.kind == current.kind &&
        state->previous.width == current.width &&
        state->previous.addr == current.addr &&
        state->previous.value == current.value) {
        return;
    }
    state->previous = current;
    state->have_previous = 1;
    state->written++;
    fprintf(state->out,
            "{\"addr\":\"0x%08" PRIX32 "\",\"op\":\"%c\",\"value\":\"0x%08" PRIX32
            "\",\"width\":%u}\n",
            current.addr, current.kind == HAL_STUB_EVENT_WRITE ? 'W' : 'R',
            current.value, (unsigned)current.width);
}

static int read_cart_header(const char *path, uint8_t header[CART_HEADER_SIZE])
{
    FILE *file = fopen(path, "rb");
    size_t length;

    if (file == NULL) {
        return -1;
    }
    length = fread(header, 1u, CART_HEADER_SIZE, file);
    fclose(file);
    return length == CART_HEADER_SIZE ? 0 : -1;
}

int main(int argc, char **argv)
{
    uint32_t coins[HAL_STUB_COIN_SEQUENCE_MAX] = {0x0u, 0xFu};
    size_t coin_count = 2u;
    uint16_t pdtra = 0u;
    int flash_id_match = 0;
    uint32_t ram_fault = 0u;
    long header_xor = -1;
    unsigned long long event_limit = 0u;
    int i;
    uint8_t header[CART_HEADER_SIZE];
    HalStubConfig config;
    TraceState state;
    HalStub *stub;
    HalStubStopReason reason;
    FILE *probe;

    if (argc < 4) {
        fputs("uso: trace_boot <bios0.ic23> <cart.dec> <salida.jsonl> [opciones]\n", stderr);
        return 2;
    }
    for (i = 4; i < argc; ++i) {
        const char *opt = argv[i];
        const char *val = i + 1 < argc ? argv[i + 1] : NULL;

        if (strcmp(opt, "--flash-id-match") == 0) {
            flash_id_match = 1;
            continue;
        }
        if (val == NULL) {
            fprintf(stderr, "falta el valor de %s\n", opt);
            return 2;
        }
        ++i;
        if (strcmp(opt, "--coins") == 0) {
            char *end = (char *)val;
            coin_count = 0u;
            while (*end != '\0' && coin_count < HAL_STUB_COIN_SEQUENCE_MAX) {
                coins[coin_count++] = (uint32_t)strtoul(end, &end, 0);
                if (*end == ',') {
                    ++end;
                }
            }
        } else if (strcmp(opt, "--pdtra") == 0) {
            pdtra = (uint16_t)(strtoul(val, NULL, 0) << 8);
        } else if (strcmp(opt, "--ram-fault") == 0) {
            ram_fault = (uint32_t)strtoul(val, NULL, 0);
        } else if (strcmp(opt, "--header-xor") == 0) {
            header_xor = strtol(val, NULL, 0);
        } else if (strcmp(opt, "--event-limit") == 0) {
            event_limit = strtoull(val, NULL, 0);
        } else {
            fprintf(stderr, "opción desconocida: %s\n", opt);
            return 2;
        }
    }
    probe = fopen(argv[1], "rb");
    if (probe == NULL) {
        printf("trace boot: SKIP (no está la ROM %s)\n", argv[1]);
        return 77;
    }
    fclose(probe);
    if (read_cart_header(argv[2], header) != 0) {
        printf("trace boot: SKIP (no está la imagen del cart %s)\n", argv[2]);
        return 77;
    }

    stub = hal_stub_create();
    if (stub == NULL) {
        return 1;
    }
    if (header_xor >= 0 && header_xor < (long)CART_HEADER_SIZE) {
        header[header_xor] ^= 0xFFu;
    }
    memset(&config, 0, sizeof(config));
    config.pdtra = pdtra;
    config.coin_values = coins;
    config.coin_count = coin_count;
    config.gdst_busy_reads = 1u;
    if (hal_stub_configure(stub, &config) != 0 ||
        hal_stub_load_rom(stub, argv[1]) != 0 ||
        hal_stub_set_cart_header(stub, header, sizeof(header)) != 0 ||
        /* Lo que devuelve flycast al leer registros cuyo valor leído no es
           el escrito (ver tests/fixtures/kofxi_boot_mmio_rle.jsonl). */
        hal_stub_force_read(stub, SH4_RFCR, 16u, 0x0011u) != 0 ||
        /* lo que graba el camino NOTICE: header+0x10, 64 bytes */
        (flash_id_match && hal_stub_preset_flash(stub, 0x18000u, header + 0x10u, 0x40u) != 0)) {
        fputs("trace boot: no se pudo configurar la stub\n", stderr);
        hal_stub_destroy(stub);
        return 1;
    }

    memset(&state, 0, sizeof(state));
    state.out = fopen(argv[3], "w");
    if (state.out == NULL) {
        perror(argv[3]);
        hal_stub_destroy(stub);
        return 1;
    }
    hal_stub_set_event_callback(stub, trace_event, &state);
    hal_stub_set_sdram_fault(stub, ram_fault);
    hal_stub_set_event_limit(stub, (uint64_t)event_limit);
    reason = hal_stub_run_boot(stub);
    fclose(state.out);

    printf("trace boot: stop=%d jump=%08" PRIX32 " transiciones=%" PRIu64 "\n",
           (int)reason, hal_stub_get_jump_target(stub), state.written);
    hal_stub_destroy(stub);
    /* JUMP: llegó al juego; HALT (ERROR 00) y LIMIT (bucle de ERROR 01) son
       finales válidos de los caminos de error. */
    return reason == HAL_STUB_STOP_JUMP || reason == HAL_STUB_STOP_HALT ||
                   reason == HAL_STUB_STOP_LIMIT ? 0 : 1;
}
