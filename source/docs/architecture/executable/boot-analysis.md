# SH-4 Boot Analysis: Atomiswave / KOFXI

This document describes how the Flycast emulator loads and boots Atomiswave games—specifically **The King of Fighters XI (KOFXI)**—from ROM data into SH-4 main memory.

---

## 1. Platform Detection

When a ROM is loaded, Flycast determines the platform from the game database:

**`core/hw/naomi/naomi_cart.cpp` → `naomi_cart_GetPlatform()`**

```cpp
if (game->cart_type == AW)
    return DC_PLATFORM_ATOMISWAVE;
```

KOFXI's database entry (`core/hw/naomi/naomi_roms.cpp`):

| Field        | Value        |
|--------------|--------------|
| `name`       | `"kofxi"`    |
| `cart_type`  | `AW`         |
| `bios`       | `"awbios"`   |
| `key`        | `0xD3`       |
| `size`       | `0x14000000` (320 MB total ROM space) |

Key helper functions in `core/types.h`:
```cpp
bool isNaomi()       → true for Naomi1/Naomi2 ONLY
bool isAtomiswave()  → true for DC_PLATFORM_ATOMISWAVE
```

**`isNaomi()` returns `false` for Atomiswave.** This is critical for boot path selection.

---

## 2. Boot Path Selection: Real BIOS vs REIOS

The SH-4 CPU starts execution after reset at PC = `0xA0000000` (uncached BIOS ROM area).

### REIOS (HLE BIOS Replacement)

In `core/reios/reios.cpp`, the hook at `0xA0000000` calls `reios_boot()`:

```cpp
static void reios_boot() {
    // ...
    if (settings.platform.isConsole()) {
        // Dreamcast path
        return;
    }
    verify(settings.platform.isNaomi());  // ← CRASHES for Atomiswave!
    // ... Naomi-only boot code
}
```

Since `isNaomi()` returns false for Atomiswave, **REIOS cannot boot Atomiswave games**. The `verify()` assertion would fail.

### Real BIOS (awbios.zip) — REQUIRED for Atomiswave

Atomiswave games **must** use the real Atomiswave BIOS firmware (`awbios.zip`). The BIOS is loaded into `sys_rom` memory:

**`core/hw/flashrom/nvmem.cpp` → `init()`:**
```cpp
case DC_PLATFORM_ATOMISWAVE:
    sys_rom = new DCFlashChip(settings.platform.bios_size,
                              settings.platform.bios_size / 2);
    // Note: DCFlashChip is WRITABLE (unlike RomChip for Naomi)
```

The BIOS is loaded via `loadBios()` in `naomi_cart.cpp`, which reads `awbios.zip` and copies the firmware into `sys_rom->data` (mapped at physical address `0x00000000`, accessible at `0xA0000000` in the SH-4 P2 uncached area).

The SH-4 CPU then executes the **actual BIOS firmware code**, which handles everything:
1. Hardware initialization
2. Reading the boot header from the cartridge
3. Copying program code from EPR to main RAM
4. Jumping to the game entry point

---

## 3. AWCartridge: The Hardware Interface

The BIOS accesses the Atomiswave cartridge through a memory-mapped register interface. The `AWCartridge` class (`core/hw/naomi/awcartridge.cpp`) emulates the ROM board hardware.

### Register Interface

| Register | Address | Description |
|----------|---------|-------------|
| `AW_EPR_OFFSETL` | `0x5F7000` | EPR offset low word |
| `AW_EPR_OFFSETH` | `0x5F7004` | EPR offset high word |
| `AW_MPR_RECORD_INDEX` | `0x5F700C` | MPR filesystem record index |
| `AW_MPR_FIRST_FILE_INDEX` | `0x5F7010` | First file record index |
| `AW_MPR_FILE_OFFSETL` | `0x5F7014` | MPR file offset low word |
| `AW_MPR_FILE_OFFSETH` | `0x5F7018` | MPR file offset high word |
| `AW_PIO_DATA` | `0x5F7080` | Direct read/write to ROM board |

The BIOS writes to these registers (via `AWCartridge::WriteMem()`) to select which region of the ROM to read, then reads decrypted data via DMA (`GetDmaPtr()`).

### Three Access Modes

```cpp
void AWCartridge::recalc_dma_offset(int mode) {
    switch(mode) {
    case EPR:           // Program code + header
        dma_offset = epr_offset * 2;
        dma_limit  = mpr_offset;
        break;
    case MPR_RECORD:    // Filesystem record table
        dma_offset = mpr_offset + mpr_record_index * 0x40;
        break;
    case MPR_FILE:      // Individual file data
        // Calculates absolute offset from filesystem record
        break;
    }
}
```

### On-the-fly Decryption

All data returned by the cartridge is **automatically decrypted** using the Atomiswave cipher. The encryption key for KOFXI is `0xD3`, which selects:
- Permutation table index: 3
- S-box set index: 1
- XOR value: `0x4BE3`

```cpp
void *AWCartridge::GetDmaPtr(u32 &size) {
    for (u32 i = 0; i < size / 2; i++)
        decrypted_buf[i] = decrypt16(offset + i);
    return decrypted_buf;
}
```

---

## 4. Boot Header: AtomiswaveBootID

The BIOS reads the boot header from the beginning of the EPR flash. Flycast mirrors this in `AWCartridge::GetBootId()`:

```cpp
struct AtomiswaveBootID {
    char  boardName[16];    // 0x00: "SYSTEM_X_APP"
    char  vendorName[32];   // 0x10
    char  gameTitle[32];    // 0x30
    char  year[4];          // 0x50
    char  month[2];         // 0x54
    char  day[2];           // 0x56
    u32   _unkn0;           // 0x58: mpr_offset
    u32   _unkn1;           // 0x5C
    u32   _unkn2;           // 0x60
    u32   gamePC;           // 0x64: game entry point
    u32   _unkn3;           // 0x68
    u32   testPC;           // 0x6C: test mode entry point
};
```

### KOFXI Header Values

| Field       | Offset | Value          | Meaning |
|-------------|--------|----------------|---------|
| `boardName` | 0x00   | `SYSTEM_X_APP` | Atomiswave identifier |
| `_unkn0`    | 0x58   | `0x02000000`   | MPR offset (where mask ROM data begins) |
| `gamePC`    | 0x64   | `0x8C010000`   | Game entry point (SH-4 P1 cached address) |
| `testPC`    | 0x6C   | `0x8C010000`   | Test mode entry point (same as gamePC) |

The `_unkn0` field at offset `0x58` is the `mpr_offset`—used by `AWCartridge::Init()`:
```cpp
void AWCartridge::Init(...) {
    mpr_offset = decrypt16(0x58 / 2) | (decrypt16(0x5a / 2) << 16);
}
```

---

## 5. SH-4 Memory Map

The SH-4 CPU uses a 32-bit address space with multiple regions:

### Physical Memory Areas

| Physical Address | Size | Description |
|-----------------|------|-------------|
| `0x00000000` | 2 MB | BIOS ROM (awbios) |
| `0x00200000` | 128 KB | Flash memory / SRAM |
| `0x005F7000` | — | G1 bus registers (cartridge interface) |
| `0x0C000000` | 16 MB | **Main system RAM** (Area 3) |
| `0x10000000` | 8 MB | Video RAM |

### SH-4 Virtual Address Translation

The SH-4 uses the top 3 bits of the 32-bit address to select the memory region:

| Virtual Range | Name | Translation |
|---------------|------|-------------|
| `0x00000000–0x7FFFFFFF` | U0/P0 | Through TLB (user space) |
| `0x80000000–0x9FFFFFFF` | **P1** | **Cached**: `physical = virtual & 0x1FFFFFFF` |
| `0xA0000000–0xBFFFFFFF` | P2 | Uncached: `physical = virtual & 0x1FFFFFFF` |
| `0xC0000000–0xDFFFFFFF` | P3 | Through TLB (kernel space) |
| `0xE0000000–0xFFFFFFFF` | P4 | Control registers |

**Address translation examples for KOFXI:**

| SH-4 Address | Mask `& 0x1FFFFFFF` | Physical | Location |
|-------------|---------------------|----------|----------|
| `0x8C010000` (gamePC) | `0x0C010000` | Main RAM + 0x10000 | 64 KB into RAM |
| `0x8C000000` | `0x0C000000` | Main RAM base | Start of RAM |
| `0xA0000000` | `0x00000000` | BIOS ROM base | Start of BIOS |
| `0xA05F7000` | `0x005F7000` | G1 bus regs | Cartridge registers |

### Memory Map Definition in Flycast

`core/hw/mem/addrspace.cpp`:
```cpp
{0x0C000000, 0x10000000, MAP_RAM_START_OFFSET, RAM_SIZE, true},  // Area 3 (main RAM + 3 mirrors)
```

Main RAM occupies physical `0x0C000000–0x0CFFFFFF` (16 MB) and is mirrored 3 additional times up to `0x0FFFFFFF`.

---

## 6. Program Loading and Execution

### Boot Sequence (Real BIOS)

The actual Atomiswave BIOS firmware performs these steps:

```
┌─────────────────────────────────────────────────────────────────┐
│ 1. SH-4 Reset                                                  │
│    └─ PC = 0xA0000000 (BIOS ROM, uncached)                     │
│                                                                 │
│ 2. BIOS Initialization                                          │
│    └─ Hardware setup, interrupt vectors, etc.                   │
│                                                                 │
│ 3. Read Boot Header from Cartridge                              │
│    ├─ Write EPR offset registers (0x5F7000/0x5F7004)            │
│    ├─ DMA reads decrypted AtomiswaveBootID from EPR             │
│    └─ Extract: gamePC = 0x8C010000, mpr_offset = 0x02000000    │
│                                                                 │
│ 4. Copy Program Code: EPR → Main RAM                            │
│    ├─ Source: EPR flash (8 MB, decrypted on-the-fly)            │
│    ├─ Destination: SH-4 main RAM (0x0C000000)                   │
│    └─ DMA transfer via G1 bus (27 cycles/word for Atomiswave)   │
│                                                                 │
│ 5. Jump to Game Entry Point                                     │
│    └─ PC = gamePC = 0x8C010000 (physical 0x0C010000)            │
│         = Main RAM + 64 KB, P1 cached region                    │
└─────────────────────────────────────────────────────────────────┘
```

### What the REIOS Path Would Do (Naomi only, NOT Atomiswave)

For reference, the REIOS path (`core/reios/reios.cpp`) for Naomi games:

```cpp
// Read program size from ROM header offset 0x368
u32* sz = (u32*)CurrentCartridge->GetPtr(0x368, data_size);
const u32 size = *sz;

// Copy ROM to RAM at fixed address 0x0C020000
WriteMemBlock_nommu_ptr(0x0c020000, (u32*)CurrentCartridge->GetPtr(0, data_size), size);

// Set PC to fixed address 0x0C021000
reios_setup_naomi(0x0c021000);
```

This path uses hardcoded addresses (`0x0C020000` load base, `0x0C021000` entry point) and ignores the `gamePC`/`gameLoad` fields from the boot header.

**This path is NOT available for Atomiswave games** due to the `verify(settings.platform.isNaomi())` check.

### RomBootID.gamePC and gameLoad: Used or Not?

The `RomBootID` struct defines two key fields for program loading:

```cpp
u32  gameLoad[8][3];  // ROM→RAM copy regions: {offset, RAM_addr, length} × 8
u32  gamePC;          // Game entry point
```

**Finding**: In Flycast, `gamePC` and `gameLoad` are **populated** by `GetBootId()` but **never consumed by the emulator's C++ code** for actual program loading. They exist for metadata purposes only:

- `gamePC` is assigned from the Atomiswave header but never read to set the CPU's PC
- `gameLoad` entries are not set at all for Atomiswave (zeroed by memset)

The real BIOS firmware running on the emulated SH-4 handles the actual loading internally—Flycast just provides the hardware emulation layer.

---

## 7. ROM Board Memory Layout (KOFXI)

KOFXI uses a **Type 2** Atomiswave ROM board:

```
ROM Address Space (Type 2 board)
┌──────────────────────────────────┐ 0x00000000
│ FMEM1 (EPR flash)               │ 8 MB  ← ax3201p01.fmem1
│ Contains: boot header + code    │
├──────────────────────────────────┤ 0x00800000
│ Mirror of FMEM1                 │ 8 MB
├──────────────────────────────────┤ 0x01000000
│ (unused in KOFXI)               │
├──────────────────────────────────┤ 0x02000000  ← mpr_offset
│ MROM1 (mask ROM)                │ 32 MB ← ax3201m01.mrom1
├──────────────────────────────────┤ 0x04000000
│ MROM2                           │ 32 MB ← ax3202m01.mrom2
├──────────────────────────────────┤ 0x06000000
│ MROM3                           │ 32 MB ← ax3203m01.mrom3
├──────────────────────────────────┤ 0x08000000
│ (gap: address space hole)       │
├──────────────────────────────────┤ 0x0A000000
│ MROM4                           │ 32 MB ← ax3204m01.mrom4
├──────────────────────────────────┤ 0x0C000000
│ MROM5                           │ 32 MB ← ax3205m01.mrom5
├──────────────────────────────────┤ 0x0E000000
│ MROM6                           │ 32 MB ← ax3206m01.mrom6
├──────────────────────────────────┤ 0x10000000
│ (gap: address space hole)       │
├──────────────────────────────────┤ 0x12000000
│ MROM7                           │ 32 MB ← ax3207m01.mrom7
└──────────────────────────────────┘ 0x14000000
```

The MPR mask ROMs contain the **G1ROM Filesystem** with game assets (sprites, sounds, etc.). The EPR flash contains the executable program code.

---

## 8. Summary

| Aspect | Value | Source |
|--------|-------|--------|
| **Platform** | `DC_PLATFORM_ATOMISWAVE` | `naomi_cart.cpp:naomi_cart_GetPlatform()` |
| **BIOS** | `awbios.zip` (real firmware, required) | `naomi_roms.cpp` |
| **BIOS load address** | Physical `0x00000000` / Virtual `0xA0000000` | `nvmem.cpp:init()` |
| **SH-4 reset PC** | `0xA0000000` | `sh4_interpreter.cpp:sh4_cpu_Reset()` |
| **Main RAM** | Physical `0x0C000000` (16 MB) | `addrspace.cpp` |
| **Program load destination** | `0x0C000000+` (main RAM) | BIOS firmware (opaque) |
| **Game entry point (gamePC)** | `0x8C010000` = physical `0x0C010000` | EPR header offset `0x64` |
| **Entry point offset in RAM** | 64 KB (`0x10000`) from RAM base | `0x0C010000 - 0x0C000000` |
| **REIOS support** | **NO** — `verify(isNaomi())` blocks it | `reios.cpp:reios_boot()` |
| **Encryption key** | `0xD3` | `naomi_roms.cpp` |
| **MPR offset** | `0x02000000` | EPR header offset `0x58` |

### Key Source Files

| File | Role |
|------|------|
| `core/hw/naomi/awcartridge.cpp` | AWCartridge: cipher, DMA, register interface, GetBootId() |
| `core/hw/naomi/naomi_cart.cpp` | ROM loading, BIOS loading, platform detection |
| `core/hw/naomi/naomi_cart.h` | RomBootID struct definition |
| `core/hw/naomi/naomi_roms.cpp` | Game database (ROM file specs, keys, BIOS assignments) |
| `core/hw/flashrom/nvmem.cpp` | BIOS/Flash memory initialization |
| `core/hw/mem/addrspace.cpp` | SH-4 memory map (RAM at 0x0C000000) |
| `core/hw/sh4/sh4_mem.cpp` | WriteMemBlock_nommu_ptr (RAM block writes) |
| `core/hw/sh4/interpr/sh4_interpreter.cpp` | SH-4 CPU reset (initial PC = 0xA0000000) |
| `core/reios/reios.cpp` | REIOS HLE BIOS (Naomi only, not Atomiswave) |
