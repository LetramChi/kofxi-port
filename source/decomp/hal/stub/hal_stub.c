/*
 * hal_stub.c — modelo determinista del mínimo de SH-4/Holly que necesita el
 * flujo normal de arranque de la BIOS. No intenta ser un emulador general:
 * conserva la semántica observada por los ocho módulos lifted y deja pasar
 * cada acceso mediante un callback opcional.
 */

#include "hal_stub.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

#include "bios_common.h"
#include "boot.h"
#include "hal_regs.h"
#include "hal_rom.h"
#include "hal_sh4.h"

#define HAL_STUB_SDRAM_PHYS       0x0C000000u
#define HAL_STUB_SDRAM_SIZE       0x01000000u
#define HAL_STUB_CART_HEADER_PHYS 0x0C010000u
#define HAL_STUB_CART_HEADER_SIZE 0x00000100u
#define HAL_STUB_FLASH_PHYS       0x00000000u
#define HAL_STUB_FLASH_SIZE       BIOS_ROM_SIZE
#define HAL_STUB_FLASH_ID_PHYS    0x00018000u
#define HAL_STUB_REG_SLOTS        256u
#define HAL_STUB_SEED_SLOTS       32u
#define HAL_STUB_FLASH_PRESET_MAX 256u

typedef struct HalStubReg {
    uint32_t addr;
    uint32_t value;
    uint8_t width;
    uint8_t used;
} HalStubReg;

struct HalStub {
    uint8_t rom[BIOS_ROM_SIZE];
    uint8_t *sdram;
    uint8_t flash[HAL_STUB_FLASH_SIZE];

    uint32_t coin_values[HAL_STUB_COIN_SEQUENCE_MAX];
    size_t coin_count;
    size_t coin_index;
    uint16_t pdtra;
    uint32_t gdst_busy_reads;
    uint32_t header_offset;
    uint32_t header_destination;
    uint32_t header_length;
    uint32_t header_entry;

    uint32_t gdst_busy_remaining;
    /* Modelo del bit VSYNC de SPG_STATUS (ver spg_read()). */
    uint32_t spg_state;
    uint32_t spg_blank_events;
    uint32_t sr;
    uint32_t jump_target;
    HalStubStopReason stop_reason;
    uint64_t event_count;
    int rom_loaded;
    int header_loaded;

    /* Estado del protocolo de comandos AMD de la flash de la BIOS. */
    uint32_t flash_cmd_state;

    /* Escenarios de validación (ver hal_stub.h). */
    uint64_t event_limit;          /* 0 = sin límite */
    uint32_t sdram_fault_phys;     /* 0 = sin falla */
    uint8_t flash_preset[HAL_STUB_FLASH_PRESET_MAX];
    uint32_t flash_preset_offset;
    uint32_t flash_preset_length;

    HalStubReg regs[HAL_STUB_REG_SLOTS];

    /* Valores iniciales de registros (estado de reset del hardware), que
       hal_stub_reset() vuelve a aplicar antes de cada corrida. */
    HalStubReg seeds[HAL_STUB_SEED_SLOTS];

    /* Registros cuya lectura no refleja lo escrito (contadores, bits de solo
       lectura del hardware real): devuelven siempre este valor. */
    HalStubReg forced_reads[HAL_STUB_SEED_SLOTS];

    /* Header de cart real (opcional). Si está presente reemplaza al sintético
       y la flash de backup se deja como venga de la ROM. */
    uint8_t cart_header[HAL_STUB_CART_HEADER_SIZE];
    int has_cart_header;

    HalStubEventCallback callback;
    void *callback_opaque;
    jmp_buf stop_env;
};

static HalStub *active_stub;

static void put_u32le(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)value;
    dst[1] = (uint8_t)(value >> 8);
    dst[2] = (uint8_t)(value >> 16);
    dst[3] = (uint8_t)(value >> 24);
}

static uint32_t get_u32le(const uint8_t *src)
{
    return (uint32_t)src[0] |
           ((uint32_t)src[1] << 8) |
           ((uint32_t)src[2] << 16) |
           ((uint32_t)src[3] << 24);
}

/* P0/P1/P2/P3 all address the same physical bus space. P4 is kept intact. */
static uint32_t physical_addr(uint32_t addr)
{
    uint32_t segment = addr >> 29;

    if (segment == 0u || segment == 4u || segment == 5u || segment == 6u) {
        return addr & 0x1FFFFFFFu;
    }
    return addr;
}

static int is_physical_alias(uint32_t addr)
{
    uint32_t segment = addr >> 29;

    return segment == 0u || segment == 4u || segment == 5u || segment == 6u;
}

static int in_range(uint32_t addr, uint32_t base, uint32_t size)
{
    return addr >= base && addr - base < size;
}

/*
 * Bit VSYNC de SPG_STATUS, sin reloj: el "tiempo" son los accesos a la HAL.
 *   SPG_LOW  : mitad de frame, VSYNC = 0. La siguiente lectura ve la subida.
 *   SPG_RISE : la lectura devuelve VSYNC = 1 (empieza el blanking).
 *   SPG_HIGH : sigue el blanking: la próxima lectura aún ve VSYNC = 1, salvo que
 *              en el medio haya habido muchos otros accesos (el blanking terminó).
 * Así una espera empieza siempre a mitad de frame (primera lectura 0), cada
 * vsync de gfx_wait_vsync_n son dos transiciones 0 -> 1, y unas pocas
 * escrituras justo después de un vsync (el parpadeo de ERROR 01) todavía caen
 * dentro del blanking, como en flycast.
 */
enum { SPG_LOW = 0, SPG_RISE, SPG_HIGH };
#define SPG_BLANK_MAX_EVENTS 16u

static void spg_other_access(HalStub *stub)
{
    if (stub->spg_state == SPG_RISE) {
        stub->spg_state = SPG_LOW;
    } else if (stub->spg_state == SPG_HIGH &&
               ++stub->spg_blank_events > SPG_BLANK_MAX_EVENTS) {
        stub->spg_state = SPG_LOW;
    }
}

static uint32_t spg_read(HalStub *stub)
{
    switch (stub->spg_state) {
    case SPG_LOW:
        stub->spg_state = SPG_RISE;
        return 0u;
    case SPG_RISE:
        stub->spg_state = SPG_HIGH;
        stub->spg_blank_events = 0u;
        return PVR_SPG_STATUS_VSYNC;
    default:
        stub->spg_state = SPG_LOW;
        return PVR_SPG_STATUS_VSYNC;
    }
}

static void emit_event(HalStub *stub, HalStubEventKind kind, uint8_t width,
                       uint32_t addr, uint32_t value)
{
    HalStubEvent event;

    stub->event_count++;
    if (stub->event_limit != 0u && stub->event_count > stub->event_limit) {
        stub->stop_reason = HAL_STUB_STOP_LIMIT;
        longjmp(stub->stop_env, 1);
    }
    if (!(kind == HAL_STUB_EVENT_READ &&
          physical_addr(addr) == physical_addr(PVR_SPG_STATUS))) {
        spg_other_access(stub);
    }
    if (stub->callback == NULL) {
        return;
    }

    event.kind = kind;
    event.width = width;
    event.addr = addr;
    event.value = value;
    stub->callback(&event, stub->callback_opaque);
}

static HalStubReg *find_reg(HalStub *stub, uint32_t addr, uint8_t width,
                            int create)
{
    uint32_t i;
    HalStubReg *free_slot = NULL;

    for (i = 0u; i < HAL_STUB_REG_SLOTS; ++i) {
        HalStubReg *reg = &stub->regs[i];

        if (!reg->used) {
            if (free_slot == NULL) {
                free_slot = reg;
            }
            continue;
        }
        if (reg->addr == addr && reg->width == width) {
            return reg;
        }
    }

    if (!create || free_slot == NULL) {
        return NULL;
    }
    free_slot->addr = addr;
    free_slot->width = width;
    free_slot->value = 0u;
    free_slot->used = 1u;
    return free_slot;
}

static const HalStubReg *find_forced_read(const HalStub *stub, uint32_t addr,
                                          uint8_t width)
{
    uint32_t i;

    for (i = 0u; i < HAL_STUB_SEED_SLOTS; ++i) {
        const HalStubReg *reg = &stub->forced_reads[i];

        if (reg->used && reg->addr == addr && reg->width == width) {
            return reg;
        }
    }
    return NULL;
}

static uint32_t read_reg(HalStub *stub, uint32_t addr, uint8_t width)
{
    const HalStubReg *forced = find_forced_read(stub, addr, width);
    HalStubReg *reg;

    if (forced != NULL) {
        return forced->value;
    }
    reg = find_reg(stub, addr, width, 0);

    return reg == NULL ? 0u : reg->value;
}

static void write_reg(HalStub *stub, uint32_t addr, uint8_t width,
                      uint32_t value)
{
    HalStubReg *reg = find_reg(stub, addr, width, 1);

    if (reg != NULL) {
        reg->value = value;
    }
}

static uint32_t read_sdram32(const HalStub *stub, uint32_t physical)
{
    uint32_t offset = physical - HAL_STUB_SDRAM_PHYS;

    return get_u32le(stub->sdram + offset);
}

static void write_sdram8(HalStub *stub, uint32_t physical, uint8_t value)
{
    stub->sdram[physical - HAL_STUB_SDRAM_PHYS] = value;
}

static void write_sdram16(HalStub *stub, uint32_t physical, uint16_t value)
{
    uint32_t offset = physical - HAL_STUB_SDRAM_PHYS;

    stub->sdram[offset] = (uint8_t)value;
    stub->sdram[offset + 1u] = (uint8_t)(value >> 8);
}

static void write_sdram32(HalStub *stub, uint32_t physical, uint32_t value)
{
    put_u32le(stub->sdram + physical - HAL_STUB_SDRAM_PHYS, value);
}

static void prepare_cart_header(HalStub *stub)
{
    uint8_t *header;

    header = stub->sdram + (HAL_STUB_CART_HEADER_PHYS - HAL_STUB_SDRAM_PHYS);
    if (stub->has_cart_header) {
        memcpy(header, stub->cart_header, HAL_STUB_CART_HEADER_SIZE);
        stub->header_loaded = 1;
        return;
    }
    memset(header, 0, HAL_STUB_CART_HEADER_SIZE);

    /* The four words checked by boot_cart_check are copied from this BIOS. */
    memcpy(header, stub->rom + 0xA00u, 0x10u);
    put_u32le(header + 0x60u, stub->header_offset);
    put_u32le(header + 0x64u, stub->header_destination);
    put_u32le(header + 0x68u, stub->header_length);
    put_u32le(header + 0x6Cu, stub->header_entry);

    /* The backup comparison reads the sixteen words beginning at +0x10. */
    memcpy(stub->flash + HAL_STUB_FLASH_ID_PHYS, header + 0x10u, 0x40u);
    stub->header_loaded = 1;
}

static void complete_gdst_if_header(HalStub *stub)
{
    uint32_t gdstar = read_reg(stub, physical_addr(SB_GDSTAR), 32u);

    if (gdstar == HAL_STUB_CART_HEADER_PHYS && !stub->header_loaded) {
        prepare_cart_header(stub);
    }
}

static uint32_t next_coin(HalStub *stub)
{
    uint32_t value;

    if (stub->coin_count == 0u) {
        return 1u;
    }
    value = stub->coin_values[stub->coin_index < stub->coin_count
                                  ? stub->coin_index
                                  : stub->coin_count - 1u];
    if (stub->coin_index < stub->coin_count) {
        stub->coin_index++;
    }
    return value;
}

static uint8_t read_flash8(const HalStub *stub, uint32_t physical)
{
    return stub->flash[physical - HAL_STUB_FLASH_PHYS];
}

static uint32_t read_flash32(const HalStub *stub, uint32_t physical)
{
    return get_u32le(stub->flash + physical - HAL_STUB_FLASH_PHYS);
}

static void write_flash8(HalStub *stub, uint32_t physical, uint8_t value)
{
    stub->flash[physical - HAL_STUB_FLASH_PHYS] = value;
}

static int flash_range(uint32_t physical, uint32_t width)
{
    return physical - HAL_STUB_FLASH_PHYS + width <= HAL_STUB_FLASH_SIZE;
}

/*
 * Modelo mínimo de la flash AMD de la BIOS para escrituras de 8 bits:
 *   AA@555, 55@2AA, 80@555, AA@555, 55@2AA, 30@sector -> borra el sector (0xFF)
 *   AA@555, 55@2AA, A0@555, dato@dir                  -> programa (flash &= dato)
 *   F0 en cualquier dirección                         -> vuelve a lectura
 * Las operaciones terminan de inmediato, así que el poll de fin (lectura del
 * sector hasta 0xFF) sale en la primera lectura.
 *
 * Sectores (chip de 1 Mbit con boot sectors arriba; mismas particiones que
 * flycast usa para la flash de Dreamcast/AW, core/hw/flashrom/flashrom.h):
 *   0x00000-0x07FFF 32 KB, 0x08000-0x0FFFF 32 KB  (bootrom y datos)
 *   0x10000-0x17FFF 32 KB  GAME
 *   0x18000-0x19FFF  8 KB  RESERVED (ID del último cart)
 *   0x1A000-0x1BFFF  8 KB  FACTORY, protegido: el borrado no lo afecta
 *   0x1C000-0x1FFFF 16 KB  USER
 */
enum {
    FLASH_READ = 0,
    FLASH_UNLOCK1,
    FLASH_UNLOCK2,
    FLASH_ERASE_SETUP,
    FLASH_ERASE_UNLOCK1,
    FLASH_ERASE_UNLOCK2,
    FLASH_PROGRAM
};

static void flash_erase_sector(HalStub *stub, uint32_t physical)
{
    static const uint32_t starts[] = {0x00000u, 0x08000u, 0x10000u, 0x18000u,
                                      0x1A000u, 0x1C000u, 0x20000u};
    uint32_t i;

    for (i = 0u; i + 1u < sizeof(starts) / sizeof(starts[0]); ++i) {
        if (physical >= starts[i] && physical < starts[i + 1u]) {
            if (starts[i] == 0x1A000u) {
                return; /* sector FACTORY protegido */
            }
            memset(stub->flash + starts[i], 0xFF, starts[i + 1u] - starts[i]);
            return;
        }
    }
}

static void flash_command_write8(HalStub *stub, uint32_t physical, uint8_t value)
{
    uint32_t cmd_addr = physical & 0xFFFu;

    if (value == 0xF0u) {
        stub->flash_cmd_state = FLASH_READ;
        return;
    }
    switch (stub->flash_cmd_state) {
    case FLASH_READ:
    case FLASH_ERASE_SETUP:
        if (cmd_addr == 0x555u && value == 0xAAu) {
            stub->flash_cmd_state = stub->flash_cmd_state == FLASH_READ
                                        ? FLASH_UNLOCK1 : FLASH_ERASE_UNLOCK1;
            return;
        }
        break;
    case FLASH_UNLOCK1:
    case FLASH_ERASE_UNLOCK1:
        if (cmd_addr == 0x2AAu && value == 0x55u) {
            stub->flash_cmd_state = stub->flash_cmd_state == FLASH_UNLOCK1
                                        ? FLASH_UNLOCK2 : FLASH_ERASE_UNLOCK2;
            return;
        }
        break;
    case FLASH_UNLOCK2:
        if (cmd_addr == 0x555u && value == 0x80u) {
            stub->flash_cmd_state = FLASH_ERASE_SETUP;
            return;
        }
        if (cmd_addr == 0x555u && value == 0xA0u) {
            stub->flash_cmd_state = FLASH_PROGRAM;
            return;
        }
        break;
    case FLASH_ERASE_UNLOCK2:
        if (value == 0x30u) {
            flash_erase_sector(stub, physical);
        }
        break;
    case FLASH_PROGRAM:
        stub->flash[physical - HAL_STUB_FLASH_PHYS] &= value;
        break;
    default:
        break;
    }
    stub->flash_cmd_state = FLASH_READ;
}

HalStub *hal_stub_create(void)
{
    HalStub *stub = (HalStub *)calloc(1u, sizeof(*stub));

    if (stub == NULL) {
        return NULL;
    }
    stub->sdram = (uint8_t *)calloc(1u, HAL_STUB_SDRAM_SIZE);
    if (stub->sdram == NULL) {
        free(stub);
        return NULL;
    }

    stub->coin_values[0] = 1u;
    stub->coin_count = 1u;
    stub->gdst_busy_reads = 1u;
    stub->header_offset = 0x2468ACE0u;
    stub->header_destination = 0x0C020000u;
    stub->header_length = 0x00100000u;
    stub->header_entry = 0x0C020000u;
    stub->stop_reason = HAL_STUB_STOP_NONE;
    return stub;
}

void hal_stub_destroy(HalStub *stub)
{
    if (stub == NULL) {
        return;
    }
    if (active_stub == stub) {
        active_stub = NULL;
    }
    free(stub->sdram);
    free(stub);
}

void hal_stub_reset(HalStub *stub)
{
    if (stub == NULL) {
        return;
    }
    memset(stub->sdram, 0, HAL_STUB_SDRAM_SIZE);
    /* La flash de la BIOS es la propia ROM: arranca con su contenido. */
    if (stub->rom_loaded) {
        memcpy(stub->flash, stub->rom, sizeof(stub->flash));
    } else {
        memset(stub->flash, 0, sizeof(stub->flash));
    }
    if (stub->flash_preset_length != 0u) {
        memcpy(stub->flash + stub->flash_preset_offset, stub->flash_preset,
               stub->flash_preset_length);
    }
    memset(stub->regs, 0, sizeof(stub->regs));
    {
        uint32_t i;

        for (i = 0u; i < HAL_STUB_SEED_SLOTS; ++i) {
            if (stub->seeds[i].used) {
                write_reg(stub, stub->seeds[i].addr, stub->seeds[i].width,
                          stub->seeds[i].value);
            }
        }
    }
    stub->coin_index = 0u;
    stub->gdst_busy_remaining = 0u;
    stub->spg_state = 0u;
    stub->spg_blank_events = 0u;
    stub->sr = 0u;
    stub->jump_target = 0u;
    stub->stop_reason = HAL_STUB_STOP_NONE;
    stub->event_count = 0u;
    stub->header_loaded = 0;
    stub->flash_cmd_state = 0u;
}

int hal_stub_set_coin_sequence(HalStub *stub, const uint32_t *values,
                               size_t count)
{
    if (stub == NULL || (count != 0u && values == NULL) ||
        count > HAL_STUB_COIN_SEQUENCE_MAX) {
        return -1;
    }
    if (count == 0u) {
        stub->coin_values[0] = 1u;
        stub->coin_count = 1u;
    } else {
        memcpy(stub->coin_values, values, count * sizeof(values[0]));
        stub->coin_count = count;
    }
    stub->coin_index = 0u;
    return 0;
}

int hal_stub_configure(HalStub *stub, const HalStubConfig *config)
{
    if (stub == NULL || config == NULL ||
        config->coin_count > HAL_STUB_COIN_SEQUENCE_MAX ||
        (config->coin_count != 0u && config->coin_values == NULL)) {
        return -1;
    }

    stub->pdtra = config->pdtra;
    stub->gdst_busy_reads = config->gdst_busy_reads;
    stub->header_offset = config->header_offset;
    stub->header_destination = config->header_destination;
    stub->header_length = config->header_length;
    stub->header_entry = config->header_entry;
    return hal_stub_set_coin_sequence(stub, config->coin_values,
                                       config->coin_count);
}

void hal_stub_set_event_callback(HalStub *stub, HalStubEventCallback callback,
                                 void *opaque)
{
    if (stub == NULL) {
        return;
    }
    stub->callback = callback;
    stub->callback_opaque = opaque;
}

int hal_stub_seed_register(HalStub *stub, uint32_t addr, uint8_t width,
                           uint32_t value)
{
    uint32_t i;
    uint32_t physical;
    HalStubReg *slot = NULL;

    if (stub == NULL || (width != 8u && width != 16u && width != 32u)) {
        return -1;
    }
    physical = physical_addr(addr);
    for (i = 0u; i < HAL_STUB_SEED_SLOTS; ++i) {
        HalStubReg *seed = &stub->seeds[i];

        if (seed->used && seed->addr == physical && seed->width == width) {
            slot = seed;
            break;
        }
        if (!seed->used && slot == NULL) {
            slot = seed;
        }
    }
    if (slot == NULL) {
        return -1;
    }
    slot->addr = physical;
    slot->width = width;
    slot->value = value;
    slot->used = 1u;
    return 0;
}

void hal_stub_set_event_limit(HalStub *stub, uint64_t limit)
{
    if (stub != NULL) {
        stub->event_limit = limit;
    }
}

void hal_stub_set_sdram_fault(HalStub *stub, uint32_t addr)
{
    if (stub != NULL) {
        stub->sdram_fault_phys = addr == 0u ? 0u : physical_addr(addr);
    }
}

int hal_stub_preset_flash(HalStub *stub, uint32_t offset, const uint8_t *data,
                          size_t length)
{
    if (stub == NULL || length > HAL_STUB_FLASH_PRESET_MAX ||
        offset > HAL_STUB_FLASH_SIZE || length > HAL_STUB_FLASH_SIZE - offset ||
        (length != 0u && data == NULL)) {
        return -1;
    }
    memcpy(stub->flash_preset, data, length);
    stub->flash_preset_offset = offset;
    stub->flash_preset_length = (uint32_t)length;
    return 0;
}

int hal_stub_force_read(HalStub *stub, uint32_t addr, uint8_t width,
                        uint32_t value)
{
    uint32_t i;
    uint32_t physical;
    HalStubReg *slot = NULL;

    if (stub == NULL || (width != 8u && width != 16u && width != 32u)) {
        return -1;
    }
    physical = physical_addr(addr);
    for (i = 0u; i < HAL_STUB_SEED_SLOTS; ++i) {
        HalStubReg *reg = &stub->forced_reads[i];

        if (reg->used && reg->addr == physical && reg->width == width) {
            slot = reg;
            break;
        }
        if (!reg->used && slot == NULL) {
            slot = reg;
        }
    }
    if (slot == NULL) {
        return -1;
    }
    slot->addr = physical;
    slot->width = width;
    slot->value = value;
    slot->used = 1u;
    return 0;
}

int hal_stub_set_cart_header(HalStub *stub, const uint8_t *header,
                             size_t length)
{
    if (stub == NULL) {
        return -1;
    }
    if (header == NULL) {
        stub->has_cart_header = 0;
        return 0;
    }
    if (length != HAL_STUB_CART_HEADER_SIZE) {
        return -1;
    }
    memcpy(stub->cart_header, header, HAL_STUB_CART_HEADER_SIZE);
    stub->has_cart_header = 1;
    return 0;
}

int hal_stub_load_rom(HalStub *stub, const char *path)
{
    FILE *file;
    size_t length;

    if (stub == NULL || path == NULL) {
        return -1;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return -1;
    }
    length = fread(stub->rom, 1u, BIOS_ROM_SIZE, file);
    if (fclose(file) != 0 || length != BIOS_ROM_SIZE) {
        return -1;
    }
    stub->rom_loaded = 1;
    return 0;
}

HalStubStopReason hal_stub_run_boot(HalStub *stub)
{
    HalStub *previous;

    if (stub == NULL) {
        return HAL_STUB_STOP_NONE;
    }
    hal_stub_reset(stub);
    previous = active_stub;
    active_stub = stub;
    if (setjmp(stub->stop_env) == 0) {
        boot_reset();
        stub->stop_reason = HAL_STUB_STOP_RETURNED;
    }
    active_stub = previous;
    return stub->stop_reason;
}

HalStubStopReason hal_stub_get_stop_reason(const HalStub *stub)
{
    return stub == NULL ? HAL_STUB_STOP_NONE : stub->stop_reason;
}

uint32_t hal_stub_get_jump_target(const HalStub *stub)
{
    return stub == NULL ? 0u : stub->jump_target;
}

uint32_t hal_stub_get_sr(const HalStub *stub)
{
    return stub == NULL ? 0u : stub->sr;
}

uint64_t hal_stub_get_event_count(const HalStub *stub)
{
    return stub == NULL ? 0u : stub->event_count;
}

const uint8_t *hal_rom_data(void)
{
    static const uint8_t empty_rom[BIOS_ROM_SIZE] = {0};

    return active_stub == NULL ? empty_rom : active_stub->rom;
}

uint8_t hal_mmio_read8(uint32_t addr)
{
    uint32_t physical = physical_addr(addr);
    uint8_t value;

    if (active_stub == NULL) {
        return 0u;
    }
    if (is_physical_alias(addr) && flash_range(physical, 1u)) {
        value = read_flash8(active_stub, physical);
    } else {
        value = (uint8_t)read_reg(active_stub, physical, 8u);
    }
    emit_event(active_stub, HAL_STUB_EVENT_READ, 8u, addr, value);
    return value;
}

uint16_t hal_mmio_read16(uint32_t addr)
{
    uint32_t physical = physical_addr(addr);
    uint16_t value;

    if (active_stub == NULL) {
        return 0u;
    }
    if (physical == SH4_PDTRA) {
        value = active_stub->pdtra;
    } else if (physical == SH4_RFCR) {
        /* Contador de refresco: por defecto un valor > 8, que termina el poll
           de inmediato; hal_stub_force_read() lo reemplaza. */
        const HalStubReg *forced = find_forced_read(active_stub, physical, 16u);
        value = forced == NULL ? 0x20u : (uint16_t)forced->value;
    } else if (is_physical_alias(addr) &&
               in_range(physical, HAL_STUB_SDRAM_PHYS, HAL_STUB_SDRAM_SIZE)) {
        uint32_t offset = physical - HAL_STUB_SDRAM_PHYS;
        value = (uint16_t)(active_stub->sdram[offset] |
                           ((uint16_t)active_stub->sdram[offset + 1u] << 8));
    } else if (is_physical_alias(addr) && flash_range(physical, 2u)) {
        value = (uint16_t)(read_flash8(active_stub, physical) |
                           ((uint16_t)read_flash8(active_stub, physical + 1u) << 8));
    } else {
        value = (uint16_t)read_reg(active_stub, physical, 16u);
    }
    emit_event(active_stub, HAL_STUB_EVENT_READ, 16u, addr, value);
    return value;
}

uint32_t hal_mmio_read32(uint32_t addr)
{
    uint32_t physical = physical_addr(addr);
    uint32_t value;

    if (active_stub == NULL) {
        return 0u;
    }
    if (physical == physical_addr(AW_COIN_INPUT)) {
        value = next_coin(active_stub);
    } else if (physical == physical_addr(SB_GDST)) {
        if (active_stub->gdst_busy_remaining != 0u) {
            active_stub->gdst_busy_remaining--;
            value = 1u;
        } else {
            value = 0u;
        }
    } else if (physical == physical_addr(PVR_SPG_STATUS)) {
        value = spg_read(active_stub);
    } else if (is_physical_alias(addr) &&
               in_range(physical, HAL_STUB_SDRAM_PHYS, HAL_STUB_SDRAM_SIZE)) {
        value = read_sdram32(active_stub, physical);
    } else if (is_physical_alias(addr) && flash_range(physical, 4u)) {
        value = read_flash32(active_stub, physical);
    } else if (is_physical_alias(addr) && physical < BIOS_ROM_SIZE) {
        value = get_u32le(active_stub->rom + physical);
    } else {
        value = read_reg(active_stub, physical, 32u);
    }
    emit_event(active_stub, HAL_STUB_EVENT_READ, 32u, addr, value);
    return value;
}

void hal_mmio_write8(uint32_t addr, uint8_t value)
{
    uint32_t physical = physical_addr(addr);

    if (active_stub == NULL) {
        return;
    }
    if (is_physical_alias(addr) && flash_range(physical, 1u)) {
        flash_command_write8(active_stub, physical, value);
    } else if (is_physical_alias(addr) &&
               in_range(physical, HAL_STUB_SDRAM_PHYS, HAL_STUB_SDRAM_SIZE)) {
        write_sdram8(active_stub, physical, value);
    } else {
        write_reg(active_stub, physical, 8u, value);
    }
    emit_event(active_stub, HAL_STUB_EVENT_WRITE, 8u, addr, value);
}

void hal_mmio_write16(uint32_t addr, uint16_t value)
{
    uint32_t physical = physical_addr(addr);

    if (active_stub == NULL) {
        return;
    }
    if (is_physical_alias(addr) &&
        in_range(physical, HAL_STUB_SDRAM_PHYS, HAL_STUB_SDRAM_SIZE)) {
        write_sdram16(active_stub, physical, value);
    } else if (is_physical_alias(addr) && flash_range(physical, 2u)) {
        write_flash8(active_stub, physical, (uint8_t)value);
        write_flash8(active_stub, physical + 1u, (uint8_t)(value >> 8));
    } else {
        write_reg(active_stub, physical, 16u, value);
    }
    emit_event(active_stub, HAL_STUB_EVENT_WRITE, 16u, addr, value);
}

void hal_mmio_write32(uint32_t addr, uint32_t value)
{
    uint32_t physical = physical_addr(addr);

    if (active_stub == NULL) {
        return;
    }
    if (is_physical_alias(addr) &&
        in_range(physical, HAL_STUB_SDRAM_PHYS, HAL_STUB_SDRAM_SIZE)) {
        if (physical == active_stub->sdram_fault_phys) {
            value ^= 1u;   /* celda defectuosa simulada (ERROR 00) */
        }
        write_sdram32(active_stub, physical, value);
    } else if (is_physical_alias(addr) && flash_range(physical, 4u)) {
        put_u32le(active_stub->flash + physical - HAL_STUB_FLASH_PHYS, value);
    } else {
        write_reg(active_stub, physical, 32u, value);
    }
    emit_event(active_stub, HAL_STUB_EVENT_WRITE, 32u, addr, value);

    if (physical == physical_addr(SB_GDST) && (value & 1u) != 0u) {
        active_stub->gdst_busy_remaining = active_stub->gdst_busy_reads;
        complete_gdst_if_header(active_stub);
    }
}

void hal_sh4_write_sr(uint32_t value)
{
    if (active_stub != NULL) {
        active_stub->sr = value;
    }
}

void hal_sh4_sleep(void)
{
    /* The normal boot path only copies the sleep opcode as data. */
}

void hal_sh4_halt(void)
{
    if (active_stub == NULL) {
        abort();
    }
    active_stub->stop_reason = HAL_STUB_STOP_HALT;
    longjmp(active_stub->stop_env, 1);
}

void hal_sh4_jump_to(uint32_t addr)
{
    if (active_stub == NULL) {
        abort();
    }
    active_stub->jump_target = addr;
    active_stub->stop_reason = HAL_STUB_STOP_JUMP;
    longjmp(active_stub->stop_env, 1);
}
