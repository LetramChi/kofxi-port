# King of Fighters XI (kofxi) — Investigación de ROMs en Flycast

## 1. Datos del Juego en `naomi_roms.cpp`

La entrada de KOFXI se encuentra en `core/hw/naomi/naomi_roms.cpp` línea ~6627:

```c
// The King of Fighters XI
{
    "kofxi",              // nombre interno (MAME-compatible)
    nullptr,              // parent_name (no tiene parent ROM)
    "The King of Fighters XI",
    0x14000000,           // tamaño total del ROM: 320 MB (0x14000000 = 335,544,320 bytes)
    0xd3,                 // clave de desencriptación (encryption key)
    "awbios",             // BIOS requerido: Atomiswave BIOS
    AW,                   // tipo de cartucho: Atomiswave
    ROT0,                 // sin rotación de pantalla
    {
        // Archivos que componen el ROM:
        { "ax3201p01.fmem1", 0x00000000, 0x0800000, 0x6dbdd71b },  // EPR flash (8 MB) - código del programa
        { "ax3201m01.mrom1", 0x02000000, 0x2000000, 0x7f9d6af9 },  // MPR mask ROM 1 (32 MB) - datos
        { "ax3202m01.mrom2", 0x04000000, 0x2000000, 0x1ae40afa },  // MPR mask ROM 2 (32 MB)
        { "ax3203m01.mrom3", 0x06000000, 0x2000000, 0x8c5e3bfd },  // MPR mask ROM 3 (32 MB)
        { "ax3204m01.mrom4", 0x0a000000, 0x2000000, 0xba97f80c },  // MPR mask ROM 4 (32 MB)
        { "ax3205m01.mrom5", 0x0c000000, 0x2000000, 0xcb81e5f5 },  // MPR mask ROM 5 (32 MB)
        { "ax3206m01.mrom6", 0x0e000000, 0x2000000, 0x3c747067 },  // MPR mask ROM 6 (32 MB)
        { "ax3207m01.mrom7", 0x12000000, 0x2000000, 0x164f6329 },  // MPR mask ROM 7 (32 MB)
    },
    nullptr,              // no tiene GD-ROM asociado
    &kofxi_inputs,        // descriptor de inputs del juego
},
```

### Controles (inputs)

Definidos en `core/hw/naomi/naomi_roms_input.h` línea 708:

```c
static InputDescriptors kofxi_inputs = AW_5_BUTTONS("LP", "SP", "Blow-off", "LK", "SK");
```

5 botones: Light Punch, Strong Punch, Blow-off, Light Kick, Strong Kick + D-Pad + Start.

---

## 2. Estructura de Datos Clave

### `struct Game` (en `core/hw/naomi/naomi_roms.h`)

```c
struct Game {
    const char* name;            // "kofxi"
    const char* parent_name;     // ROM padre (nullptr si es standalone)
    const char* description;     // "The King of Fighters XI"
    u32 size;                    // tamaño total del espacio ROM
    u32 key;                     // clave de desencriptación del cartucho
    const char *bios;            // "awbios"
    CartridgeType cart_type;     // AW (Atomiswave)
    RotationType rotation_flag;  // ROT0
    struct {
        const char* filename;    // nombre del archivo dentro del ZIP/7z
        u32 offset;              // offset donde se carga en el espacio de ROM
        u32 length;              // tamaño del archivo
        u32 crc;                 // CRC32 para verificación
        BlobType blob_type;      // Normal, InterleavedWord, Copy, Key, Eeprom
        u32 src_offset;          // para blob_type == Copy
    } blobs[MAX_GAME_FILES];     // máximo 40 archivos
    const char *gdrom_name;
    InputDescriptors *inputs;
    u8 *eeprom_dump;
    int multiboard;
};
```

### `enum CartridgeType`
```c
enum CartridgeType { M1, M2, M4, AW, GD };
```
KOFXI usa **AW** (Atomiswave).

### `enum BlobType`
```c
enum BlobType {
    Normal = 0,           // carga directa en memoria
    SwapWordBytes = 0,    // alias de Normal
    InterleavedWord,      // intercalado cada 2 bytes
    Copy,                 // copia de otra región
    Key,                  // datos de clave de encriptación
    Eeprom,               // datos de EEPROM
    EepromBE16            // EEPROM big-endian 16-bit
};
```
Todos los blobs de KOFXI son de tipo **Normal** (0).

---

## 3. Flujo de Carga del ROM

### 3.1 Punto de entrada

```
naomi_cart_LoadRom(path, fileName, progress)   // core/hw/naomi/naomi_cart.cpp:631
    ├── Si extensión es .zip o .7z → loadMameRom()
    └── Si es otro formato         → loadDecryptedRom()
```

KOFXI se distribuye como un archivo `kofxi.zip` (formato MAME), así que se usa `loadMameRom()`.

### 3.2 `loadMameRom()` — paso a paso

1. **`FindGame(fileName)`**: Busca en el array `Games[]` una entrada cuyo `name` coincida con el basename del archivo (ej: `"kofxi"` de `kofxi.zip`).

2. **`OpenArchive(path)`**: Abre el archivo ZIP o 7z. Soporta ambos formatos. El código está en `core/archive/archive.cpp`. Primero intenta abrir como 7z (`SzArchive`), si falla, reintenta como ZIP (`ZipArchive`).

3. **Carga del BIOS**: Llama a `naomi_cart_LoadBios()` que busca el BIOS `"awbios"` (archivo `awbios.zip`). Lo busca en la carpeta de BIOS del sistema usando `hostfs::findNaomiBios()`.

4. **Creación del cartucho**: Como `cart_type == AW`:
   ```c
   CurrentCartridge = new AWCartridge(game->size);  // 0x14000000 bytes
   ```
   Esto asigna un buffer (`RomPtr`) de 320 MB.

5. **Carga de cada blob**: Para cada archivo en `game->blobs[]`:
   - Busca el archivo dentro del ZIP/7z **primero por CRC32**, luego por nombre.
   - Lo lee y lo copia al offset correspondiente en `RomPtr`.
   
   ```
   RomPtr[0x00000000..0x007FFFFF] ← ax3201p01.fmem1 (EPR, código del programa)
   RomPtr[0x02000000..0x03FFFFFF] ← ax3201m01.mrom1 (datos)
   RomPtr[0x04000000..0x05FFFFFF] ← ax3202m01.mrom2
   RomPtr[0x06000000..0x07FFFFFF] ← ax3203m01.mrom3
   RomPtr[0x0A000000..0x0BFFFFFF] ← ax3204m01.mrom4
   RomPtr[0x0C000000..0x0DFFFFFF] ← ax3205m01.mrom5
   RomPtr[0x0E000000..0x0FFFFFFF] ← ax3206m01.mrom6
   RomPtr[0x12000000..0x13FFFFFF] ← ax3207m01.mrom7
   ```

6. **`CurrentCartridge->SetKey(0xd3)`**: Establece la clave de desencriptación.

7. **`CurrentCartridge->Init()`**: En `AWCartridge::Init()`:
   ```c
   mpr_offset = decrypt16(0x58/2) | (decrypt16(0x5a/2) << 16);
   ```
   Lee el offset de los MPR-ROMs desencriptando las palabras en las posiciones 0x58 y 0x5a del header.

8. **`GetBootId()`**: Lee el header del ROM (estructura `AtomiswaveBootID`) para obtener nombre del juego, vendor, fecha, entry points, etc.

---

## 4. Desencriptación de Atomiswave (AWCartridge)

El código de desencriptación está en `core/hw/naomi/awcartridge.cpp`.

### Clave: `0xd3`

La clave de 8 bits se descompone así:
- **Bits 0-3** (`0x3`): Índice en `xor_table` → `xor_table[3] = 0x4BE3`
- **Bits 4-5** (`0x1`): Índice en `sboxes_table` → usa S-boxes del set 1
- **Bits 6-7** (`0x3`): Índice en `permutation_table` → usa la permutación 3

### Algoritmo `decrypt(cipherText, address, key)`

```
1. Aplica permutación de bits al cipherText según permutation_table[key>>6]
2. XOR con la dirección (con sus bits reordenados)
3. Divide el resultado en 4 sub-campos: b0 (5 bits), b1 (4 bits), b2 (4 bits), b3 (3 bits)
4. Sustituye cada sub-campo usando las S-boxes correspondientes (S0, S1, S2, S3)
5. Recombina y aplica XOR final con xor_table[key & 0xf]
```

Cada lectura DMA de datos del cartucho pasa por esta desencriptación.

### Función de ayuda: `decrypt16(address)`
```c
u16 decrypt16(u32 address) {
    return decrypt(((u16 *)RomPtr)[address % (RomSize / 2)], address, rombd_key);
}
```
Lee una palabra de 16 bits del buffer y la desencripta.

---

## 5. Layout de Memoria del ROM Atomiswave (Tipo 2)

KOFXI usa un ROM board tipo 2 (tiene `fmem1` + `mrom*`):

```
Dirección          Contenido
0x00000000-0x007FFFFF  FMEM1 flash ROM (EPR) - 8 MB
                        ├── 0x000-0x0FF: Header (AtomiswaveBootID, sin encriptar)
                        ├── Código del programa (encriptado)
                        └── Contiene metadata del file system MPR
0x00800000-0x00FFFFFF  Mirror de FMEM1
0x02000000-0x03FFFFFF  MROM1 (banco 0, mask ROM)
0x04000000-0x05FFFFFF  MROM2
0x06000000-0x07FFFFFF  MROM3
0x0A000000-0x0BFFFFFF  MROM4
0x0C000000-0x0DFFFFFF  MROM5
0x0E000000-0x0FFFFFFF  MROM6
0x12000000-0x13FFFFFF  MROM7
```

### Modos de acceso DMA

El cartucho tiene 3 modos de acceso (`recalc_dma_offset()`):

| Modo | Registro | Descripción |
|------|----------|-------------|
| `EPR` | `AW_EPR_OFFSET` | Lee del EPR flash ROM (header + código) |
| `MPR_RECORD` | `AW_MPR_RECORD_INDEX` | Lee records del filesystem en los MPR (64 bytes c/u) |
| `MPR_FILE` | `AW_MPR_FILE_OFFSET` + `AW_MPR_FIRST_FILE_INDEX` | Lee archivos de datos desde los MPR |

---

## 6. Header del ROM (AtomiswaveBootID)

Estructura del header en los primeros ~112 bytes del EPR (sin encriptar):

```c
struct AtomiswaveBootID {
    char boardName[16];    // "SYSTEM_X_APP" para Atomiswave
    char vendorName[32];   // ej: "SNK PLAYMORE"
    char gameTitle[32];    // ej: "THE KING OF FIGHTERS XI"
    char year[4];          // ej: "2005"
    char month[2];         // ej: "10"
    char day[2];           // ej: "12"
    u32  _unkn0;
    u32  _unkn1;
    u32  _unkn2;
    u32  gamePC;           // entry point del juego
    u32  _unkn3;
    u32  testPC;           // entry point del modo test
};
```

---

## 7. Cómo Extraer/Analizar los ROMs Manualmente

### 7.1 Extraer los archivos del ZIP

```bash
# El archivo kofxi.zip contiene los blobs individuales
unzip -l kofxi.zip
# Debería listar:
#   ax3201p01.fmem1   (8 MB)   - EPR flash
#   ax3201m01.mrom1   (32 MB)  - datos
#   ax3202m01.mrom2   (32 MB)
#   ... etc

unzip kofxi.zip -d kofxi_extracted/
```

### 7.2 Leer el header (primeros 112 bytes del EPR, sin encriptar)

```python
import struct

with open("kofxi_extracted/ax3201p01.fmem1", "rb") as f:
    data = f.read(112)

board_name = data[0:16].decode('ascii', errors='replace').rstrip('\x00')
vendor_name = data[16:48].decode('ascii', errors='replace').rstrip('\x00')
game_title = data[48:80].decode('ascii', errors='replace').rstrip('\x00')
year = data[80:84].decode('ascii', errors='replace')
month = data[84:86].decode('ascii', errors='replace')
day = data[86:88].decode('ascii', errors='replace')
# 3 unknowns (12 bytes)
game_pc = struct.unpack_from('<I', data, 100)[0]
# 1 unknown (4 bytes)
test_pc = struct.unpack_from('<I', data, 108)[0]

print(f"Board: {board_name}")
print(f"Vendor: {vendor_name}")
print(f"Title: {game_title}")
print(f"Date: {year}-{month}-{day}")
print(f"Game Entry Point: 0x{game_pc:08X}")
print(f"Test Entry Point: 0x{test_pc:08X}")
```

### 7.3 Desencriptar datos del programa (después del header)

Implementación en Python de la desencriptación AW (portada de `awcartridge.cpp`):

```python
KEY = 0xd3

permutation_table = [
    [14,1,11,15,7,3,8,13,0,4,2,12,6,10,5,9],
    [8,10,1,3,7,4,11,2,5,15,6,0,12,13,9,14],
    [4,5,9,6,1,13,7,11,10,0,14,12,8,15,2,3],
    [12,7,11,2,0,5,15,6,1,8,14,4,9,13,3,10],
]

sboxes_table = [
    {
        'S0': [11,8,6,25,2,7,23,28,5,10,21,20,1,26,17,19,14,27,22,30,15,4,9,24,31,3,16,12,0,18,29,13],
        'S1': [13,5,9,6,4,2,11,10,12,0,8,1,3,14,15,7],
        'S2': [1,13,11,3,8,7,9,10,12,15,4,14,0,5,6,2],
        'S3': [3,0,5,6,2,4,1,7],
    },
    {
        'S0': [9,15,28,7,13,24,2,23,21,1,22,16,18,8,17,31,27,6,30,12,4,20,5,19,0,25,3,29,10,14,11,26],
        'S1': [5,2,13,11,8,6,12,1,4,3,0,10,14,15,7,9],
        'S2': [11,6,10,0,12,1,8,14,2,9,13,3,7,4,15,5],
        'S3': [1,5,6,2,4,7,3,0],
    },
    {
        'S0': [17,25,29,27,5,11,10,21,2,8,13,0,30,3,14,16,22,1,7,15,31,18,4,20,9,19,26,24,23,28,12,6],
        'S1': [15,3,2,11,7,14,6,12,1,13,0,8,9,4,10,5],
        'S2': [6,12,5,7,4,8,2,3,1,14,13,11,9,10,0,15],
        'S3': [5,1,0,3,4,6,2,7],
    },
    {
        'S0': [7,21,9,20,10,28,31,11,16,15,14,30,27,23,5,25,0,22,24,2,6,17,3,18,4,12,13,19,26,1,29,8],
        'S1': [10,6,5,1,13,0,9,2,15,14,7,11,8,3,12,4],
        'S2': [8,6,15,13,2,7,1,3,11,0,14,10,4,5,12,9],
        'S3': [6,5,4,1,0,2,3,7],
    },
]

xor_table = [0x0000, -1, 0x97CF, 0x4BE3, 0x2255, 0x8DD6, -1, 0xC6A2,
             0xA1E8, 0xB3BF, 0x3B1A, 0x547A, -1, 0x935F, -1, -1]

def bitswap16(val, vec):
    result = 0
    for i in range(16):
        result |= ((val >> vec[i]) & 1) << (15 - i)
    return result

def decrypt(cipher_text, address, key):
    pbox = permutation_table[key >> 6]
    ss = sboxes_table[(key >> 4) & 3]

    text_swap_vec = [pbox[15-i] for i in range(16)]
    aux = bitswap16(cipher_text, text_swap_vec)

    addr_swap_vec = [13, 5, 2, 14, 10, 9, 4, 15, 11, 6, 1, 12, 8, 7, 3, 0]
    aux ^= bitswap16(address & 0xFFFF, addr_swap_vec)

    b0 = aux & 0x1f
    b1 = (aux >> 5) & 0xf
    b2 = (aux >> 9) & 0xf
    b3 = aux >> 13

    b0 = ss['S0'][b0]
    b1 = ss['S1'][b1]
    b2 = ss['S2'][b2]
    b3 = ss['S3'][b3]

    return ((b3 << 13) | (b2 << 9) | (b1 << 5) | b0) ^ xor_table[key & 0xf]

def decrypt_rom(rom_data, key):
    """Desencripta un ROM AW completo. rom_data es bytes del archivo EPR."""
    import struct
    words = len(rom_data) // 2
    result = bytearray(len(rom_data))
    for addr in range(words):
        cipher = struct.unpack_from('<H', rom_data, addr * 2)[0]
        plain = decrypt(cipher, addr, key)
        struct.pack_into('<H', result, addr * 2, plain)
    return bytes(result)

# Uso:
# with open("ax3201p01.fmem1", "rb") as f:
#     epr_data = f.read()
# decrypted = decrypt_rom(epr_data, KEY)
# Los primeros 256 bytes (header) NO están encriptados,
# así que puedes compararlos para verificar.
```

### 7.4 Reconstruir el espacio completo de ROM

```python
import struct

ROM_SIZE = 0x14000000  # 320 MB

blobs = [
    ("ax3201p01.fmem1", 0x00000000, 0x0800000),
    ("ax3201m01.mrom1", 0x02000000, 0x2000000),
    ("ax3202m01.mrom2", 0x04000000, 0x2000000),
    ("ax3203m01.mrom3", 0x06000000, 0x2000000),
    ("ax3204m01.mrom4", 0x0a000000, 0x2000000),
    ("ax3205m01.mrom5", 0x0c000000, 0x2000000),
    ("ax3206m01.mrom6", 0x0e000000, 0x2000000),
    ("ax3207m01.mrom7", 0x12000000, 0x2000000),
]

rom = bytearray(ROM_SIZE)

for filename, offset, length in blobs:
    with open(f"kofxi_extracted/{filename}", "rb") as f:
        data = f.read(length)
    rom[offset:offset+len(data)] = data

# Ahora `rom` contiene el espacio de ROM completo tal como Flycast lo ve
# Para leer el filesystem MPR, primero necesitas el mpr_offset:
# mpr_offset está en las palabras desencriptadas en offset 0x58 y 0x5a del EPR
```

### 7.5 Leer el filesystem MPR

```python
# Después de reconstruir el rom y tener la función decrypt():

def read_u16_decrypted(rom_data, rom_size, addr_in_words, key):
    """Lee una palabra de 16 bits desencriptada del ROM."""
    byte_offset = (addr_in_words % (rom_size // 2)) * 2
    cipher = struct.unpack_from('<H', rom_data, byte_offset)[0]
    return decrypt(cipher, addr_in_words, key)

# Obtener mpr_offset (como hace AWCartridge::Init)
mpr_offset_lo = read_u16_decrypted(rom, ROM_SIZE, 0x58 // 2, KEY)
mpr_offset_hi = read_u16_decrypted(rom, ROM_SIZE, 0x5a // 2, KEY)
mpr_offset = mpr_offset_lo | (mpr_offset_hi << 16)

print(f"MPR offset: 0x{mpr_offset:08X}")

# Los records del filesystem MPR empiezan en rom[mpr_offset]
# Cada record tiene 64 bytes (0x40)
# El record contiene: nombre del archivo, offset absoluto, tamaño, etc.
# Estos records están encriptados también
```

---

## 8. Uso de CRC32

Flycast usa el CRC32 como **identificador** para localizar cada blob, no como
verificación de integridad. Si ningún CRC coincide, cae al nombre y carga el
archivo igual. Los CRCs esperados para KOFXI:

| Archivo | CRC32 |
|---------|-------|
| ax3201p01.fmem1 | `0x6dbdd71b` |
| ax3201m01.mrom1 | `0x7f9d6af9` |
| ax3202m01.mrom2 | `0x1ae40afa` |
| ax3203m01.mrom3 | `0x8c5e3bfd` |
| ax3204m01.mrom4 | `0xba97f80c` |
| ax3205m01.mrom5 | `0x3c747067` |
| ax3206m01.mrom6 | `0xcb81e5f5` |
| ax3207m01.mrom7 | `0x164f6329` |

Nota: Flycast busca archivos **primero por CRC32** y luego por nombre. Esto
significa que un archivo con nombre distinto se acepta si el CRC coincide, y
que un archivo con el nombre correcto se carga aunque su CRC no coincida (por
ejemplo, un mod). Ese CRC no autentica el contenido ni demuestra que el set sea
el original. Ver
[`cifrado-firmas-verificacion-2026-11-14.md`](cifrado-firmas-verificacion-2026-11-14.md).

---

## 9. Archivos Relevantes del Codebase

| Archivo | Rol |
|---------|-----|
| [core/hw/naomi/naomi_roms.h](../core/hw/naomi/naomi_roms.h) | Definición de structs `Game`, `BIOS_t`, enums |
| [core/hw/naomi/naomi_roms.cpp](../core/hw/naomi/naomi_roms.cpp) | Base de datos de todos los ROMs (incluye kofxi) |
| [core/hw/naomi/naomi_roms_input.h](../core/hw/naomi/naomi_roms_input.h) | Descriptores de input por juego |
| [core/hw/naomi/naomi_cart.h](../core/hw/naomi/naomi_cart.h) | Clases base `Cartridge`, `NaomiCartridge`, struct `RomBootID` |
| [core/hw/naomi/naomi_cart.cpp](../core/hw/naomi/naomi_cart.cpp) | Lógica de carga de ROMs (`loadMameRom`, `FindGame`, `naomi_cart_LoadRom`) |
| [core/hw/naomi/awcartridge.h](../core/hw/naomi/awcartridge.h) | Clase `AWCartridge` (header) |
| [core/hw/naomi/awcartridge.cpp](../core/hw/naomi/awcartridge.cpp) | Implementación de AWCartridge con desencriptación completa |
| [core/archive/archive.h](../core/archive/archive.h) | Interfaz `Archive` y `ArchiveFile` |
| [core/archive/archive.cpp](../core/archive/archive.cpp) | `OpenArchive()` — abre ZIP y 7z |

---

## 10. Resumen del Pipeline

```
kofxi.zip
  │
  ├─── OpenArchive() ──→ ZipArchive / SzArchive
  │
  ├─── FindGame("kofxi") ──→ Game struct con metadatos
  │
  ├─── loadBios("awbios") ──→ Carga awbios.zip en memoria BIOS
  │
  ├─── new AWCartridge(0x14000000) ──→ Aloca 320 MB
  │
  ├─── Para cada blob:
  │     ├── archive->OpenFileByCrc(crc) o OpenFile(name)
  │     └── file->Read(dst, length) ──→ copia a RomPtr[offset]
  │
  ├─── SetKey(0xd3) ──→ configura clave de desencriptación
  │
  ├─── Init() ──→ lee mpr_offset desencriptando offsets 0x58-0x5a
  │
  └─── GetBootId() ──→ lee header (vendorName, gameTitle, entryPoints)
        │
        └─── Durante emulación: GetDmaPtr() desencripta datos on-the-fly
```
