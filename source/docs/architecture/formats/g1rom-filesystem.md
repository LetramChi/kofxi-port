# G1ROM Filesystem - Investigación y Documentación

## Resumen

El **G1ROM FILESYSTEM** es un sistema de archivos simple (flat filesystem) usado
en los cartuchos Atomiswave para almacenar los assets del juego dentro de los
datos de los mask ROMs (MPR). Se encontró analizando los datos desencriptados de
King of Fighters XI (KOFXI).

Este filesystem es leído por el hardware/software del cartucho mediante DMA
(Direct Memory Access) a través de registros mapeados en memoria del sistema
Atomiswave.

## Ubicación en el ROM

```
Espacio de direcciones completo KOFXI:
  0x00000000 - 0x007FFFFF  FMEM1 (EPR flash, 8 MB) - código del programa
  0x02000000 - 0x13FFFFFF  MROM1-MROM7 (7 × 32 MB) - datos MPR
                            ^^^^^^^^^^^^^^^^^^^^^^^^
                            El filesystem G1ROM comienza aquí (offset 0x02000000)
```

El header del EPR (flash) contiene un campo `mpr_offset` en los bytes
desencriptados 0x58-0x5B (u32 LE) que indica dónde comienzan los datos MPR.
Para KOFXI, `mpr_offset = 0x02000000`.

Los archivos .dec desencriptados de los MROMs se concatenan **secuencialmente**
(sin gaps) formando un espacio continuo de 224 MB donde los offsets del
filesystem son directamente aplicables:

| Archivo              | Offset relativo (en buffer MPR) |
|----------------------|:-------------------------------:|
| ax3201m01.mrom1.dec  | 0x00000000                      |
| ax3202m01.mrom2.dec  | 0x02000000                      |
| ax3203m01.mrom3.dec  | 0x04000000                      |
| ax3204m01.mrom4.dec  | 0x06000000                      |
| ax3205m01.mrom5.dec  | 0x08000000                      |
| ax3206m01.mrom6.dec  | 0x0A000000                      |
| ax3207m01.mrom7.dec  | 0x0C000000                      |

**Nota importante:** Aunque el espacio de direcciones del hardware tiene gaps
(entre mrom3/mrom4 y mrom6/mrom7), el filesystem G1ROM usa offsets secuenciales.
El controlador DMA del cartucho maneja la traducción de direcciones de forma
transparente. Los MROMs se concatenan directamente sin gaps para formar el
buffer de datos del filesystem (7 × 32 MB = 224 MB).

## Estructura del Filesystem

### Record 0 — Header

El primer record (64 bytes) es el header del filesystem:

```
Offset  Tamaño  Tipo    Descripción
0x00    16      ASCII   Magic: "G1ROM FILESYSTEM"
0x10    4       u32 LE  entry_count: número total de records (incluyendo header)
0x14    44      -       Reservado (ceros)
```

Para KOFXI: `entry_count = 0x0424 = 1060`

### Records 1-2 — Directorios

Los records 1 y 2 son entradas de directorio estándar:

| Record | Nombre | Atributo | Offset     | Size       |
|--------|--------|----------|------------|------------|
| 1      | `.`    | 0x40     | 0x00000000 | 0x00010940 |
| 2      | `..`   | 0x40     | 0x00000000 | 0x00000000 |

El campo "size" del record `.` (0x10940 = 67904 bytes) coincide con
`entry_count × RECORD_SIZE = 1060 × 64 = 67840 ≈ 67904`.

### Records 3-N — Archivos

Cada record de archivo ocupa 64 bytes (0x40):

```
Offset  Tamaño  Tipo    Descripción
0x00    7       u8[7]   Reservado / padding (típicamente 0x00)
0x07    1       u8      Atributo: 0x00 = archivo, 0x40 = directorio
0x08    4       u32 LE  File offset (relativo al inicio del área MPR)
0x0C    4       u32 LE  File size (en bytes)
0x10    16      ASCII   Filename (null-terminated, máx 16 caracteres)
0x20    32      u8[32]  Reservado / padding (ceros)
```

### Records después de entry_count — Padding

Los records después del último válido se rellenan con `0xFF`.

## Archivos en KOFXI

El filesystem de KOFXI contiene **1058 archivos** (records 3-1060).
El primer archivo comienza en el offset `0x00011000` y el último
(`Win_Movie.Mdp`) está en `0x0DD92000`.

### Tipos de archivo encontrados

| Extensión | Descripción probable                          | Cantidad |
|-----------|------------------------------------------------|----------|
| `.PAL`    | Paleta de colores                              | ~530     |
| `.UNI`    | Sprite/animación de personaje (UNI format)     | ~530     |
| `.ADX`    | Audio CRI ADX (voz, efectos, música)           | ~50      |
| `.lz`     | Datos comprimidos (LZ)                         | varios   |
| `.txb`    | Texturas batch                                 | varios   |
| `.acb`    | Animation control block                        | varios   |
| `.cvb`    | Collision/curve data                           | varios   |
| `.fcb`    | Frame control block                            | varios   |
| `.pvr`    | PowerVR texture (formato nativo Dreamcast/AW)  | varios   |
| `.bin`    | Datos binarios genéricos                        | varios   |
| `.Mdp`    | Movie data file                                | varios   |
| `.mes`    | Mensajes / texto                               | varios   |
| `.mlt`    | Multi-layer texture                            | varios   |
| `.snb`    | Sound bank                                     | varios   |
| `.spb`    | Sprite bank                                    | varios   |
| `.dm`     | Demo data                                      | varios   |
| `.dmb`    | Demo bank                                      | varios   |
| `.dmx`    | Demo extra                                     | varios   |
| `.drv`    | Driver / script                                | varios   |
| `.dsb`    | Data sound bank                                | varios   |
| `.fob`    | Font object                                    | varios   |
| `.fpb`    | Font/frame palette bank                        | varios   |
| `.pvp`    | PVR palette                                    | varios   |
| `.pk`     | Package/packed data                            | varios   |
| `.OSB`    | Object sound bank                              | varios   |
| `.LZ`     | LZ compressed (mayúscula)                      | varios   |
| `.cib`    | Collision info block                           | varios   |
| `.lv`     | Level data                                     | varios   |

### Patrón de nombres

Los archivos de personajes siguen un patrón numérico:

```
0000.PAL  0000.UNI    → Personaje 0
0001.PAL  0001.UNI    → Personaje 1
...
0034.PAL  0034.UNI    → Personaje 34
```

Cada personaje tiene su paleta (`.PAL`) y sus datos de sprite/animación (`.UNI`).

## Código fuente en Flycast

En el emulador Flycast, el filesystem G1ROM **NO tiene un parser dedicado**.
Los datos del cartucho se acceden a nivel de hardware mediante:

- **`AWCartridge::GetDmaPtr()`** — Retorna un puntero a los datos del ROM en
  la dirección DMA solicitada, desencriptando en el proceso
- **`AWCartridge::recalc_dma_offset()`** — Calcula qué archivo de ROM contiene
  la dirección y ajusta el offset local
- **Registros DMA** (`awave_regs.h`) — El juego programa los registros de DMA
  del Atomiswave para leer datos del cartucho

El juego mismo parsea el filesystem G1ROM en runtime usando su propio código,
que accede a los datos a través del hardware DMA.

## Pipeline de extracción

```
kofxi.zip
  ↓ extraer ZIP
ax3201p01.fmem1 + ax32XXm01.mromX (8 archivos encriptados)
  ↓ desencriptar (aw_crypto.py, key=0xD3)
*.dec (8 archivos desencriptados)
  ↓ concatenar MROMs en orden
Buffer MPR continuo (~288 MB)
  ↓ parsear G1ROM filesystem (g1rom_fs.py)
1058 archivos individuales (.PAL, .UNI, .ADX, etc.)
```

### Pipeline de reempaquetado

```
Archivos modificados (.PAL, .UNI, etc.)
  ↓ repack (g1rom_fs.py)
Buffer MPR modificado
  ↓ dividir en archivos .dec individuales
*.dec modificados
  ↓ encriptar (aw_crypto.py, key=0xD3)
ax3201p01.fmem1 + ax32XXm01.mromX (archivos re-encriptados)
  ↓ comprimir en ZIP
kofxi_modified.zip
```

## Herramientas

### Comandos CLI disponibles

```bash
# Listar todos los archivos del filesystem
python main.py fs-list

# Filtrar por extensión
python main.py fs-list --ext PAL

# Extraer todos los archivos
python main.py fs-extract

# Extraer a directorio específico
python main.py fs-extract -o ./mis_archivos

# Reempaquetar archivos modificados
python main.py fs-repack -i ./mis_archivos

# Pipeline completo de modificación:
python main.py decrypt                # 1. Desencriptar ROMs
python main.py fs-extract             # 2. Extraer archivos del filesystem
# ... modificar archivos ...
python main.py fs-repack              # 3. Reempaquetar
python main.py encrypt -i decrypted_modified  # 4. Re-encriptar
```

### Módulos Python

- **`g1rom_fs.py`** — Parser, extractor y repacker del G1ROM filesystem
- **`aw_crypto.py`** — Motor de encriptación/desencriptación Atomiswave
- **`kofxi_tool.py`** — Manager del ROM KOFXI
- **`main.py`** — Interfaz CLI

## Limitaciones conocidas

1. **Solo filesystem plano**: No hay soporte para subdirectorios (el filesystem
   de KOFXI no usa subdirectorios, solo `.` y `..` en los records 1-2)
2. **Gaps en el espacio de direcciones**: Los gaps entre mrom3/mrom4 y 
   mrom6/mrom7 se representan como ceros. Archivos que crucen estos gaps
   podrían no extraerse correctamente (en la práctica ningún archivo cruza gaps)
3. **Alignment**: El repacker alinea archivos a 0x800 (2048 bytes). Si el
   original usa alignment diferente, los offsets cambiarán, pero esto no
   debería causar problemas ya que la tabla de filesystem se actualiza
4. **Nombres de 16 bytes**: El filesystem solo soporta nombres de hasta 15
   caracteres (16 bytes incluyendo null terminator)
