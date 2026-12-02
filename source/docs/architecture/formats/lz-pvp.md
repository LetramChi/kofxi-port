# Análisis de Archivos lz y pvp — Demos y Texturas Comprimidas

## Resumen

Los archivos `.lz` son **texturas PowerVR comprimidas con LZSS**, y los archivos
`.pvp` son **paletas PowerVR (PVPL)**. Juntos forman los assets gráficos para las
pantallas de demostración/tutorial ("How to Play") de KOF XI.

## Archivos Analizados

| Archivo | Tamaño | Tipo | Contenido |
|---------|--------|------|-----------|
| `0597_HOW_ASH_000.lz` | 29,713 bytes | Textura LZSS | Atlas de sprites 512×256, 8bpp |
| `0598_HOW_ASH_000.pvp` | 528 bytes | Paleta PVPL | 256 colores ARGB1555 |
| `0599_HOW_ASH_001.lz` | 30,127 bytes | Textura LZSS | Atlas de sprites 512×256, 8bpp |
| `0600_HOW_ASH_002.lz` | 10,786 bytes | Textura LZSS | Atlas de sprites 256×256, 8bpp |

**Convención de nombres:** `XXXX_HOW_ASH_NNN.ext` donde:
- `XXXX` = índice en el filesystem del ROM
- `HOW` = categoría "How to Play" (tutorial/demo)
- `ASH` = personaje Ash Crimson
- `NNN` = número de página/frame del asset

Los IDs consecutivos (0597–0600) forman un **grupo de assets**: 3 páginas de
texturas comprimidas + 1 paleta compartida.

## Archivo PVP — Paleta PowerVR (PVPL)

### Estructura

```
Offset  Tamaño  Contenido
0x00    4       Magic: "PVPL" (PowerVR Palette)
0x04    12      Header (metadatos de versión/formato)
0x10    512     256 × colores ARGB1555 (2 bytes cada uno)
```

**Tamaño total:** 16 bytes header + 512 bytes datos = **528 bytes**

### Formato de Color: ARGB1555

Igual que los archivos PAL de personajes (ver [analisis_PAL.md](analisis_PAL.md)):

```
Bit:  15   14-10    9-5     4-0
      A    RRRRR   GGGGG   BBBBB
```

### Contenido de la Paleta

- **256 colores** (sprites de 8 bits por píxel / 8bpp)
- **22 colores activos** (usados realmente por los sprites)
- **234 colores no usados** rellenados con `0x83E0` (verde chroma key)
- **Color 0**: Alpha = 0 (transparente, fondo)
- **Colores 1–7**: Coinciden con la paleta principal del personaje (tonos de piel, rojos/llamas, azules)

### Diferencia con archivos PAL

| Característica | PAL | PVP |
|---------------|-----|-----|
| Magic number | Ninguno (datos crudos) | "PVPL" |
| Colores por paleta | 16 (4bpp) | 256 (8bpp) |
| Sub-paletas | 187–192 por archivo | 1 por archivo |
| Header | Sin header | 16 bytes |
| Uso | Sprites de pelea | Texturas de demo/UI |

## Archivos LZ — Texturas Comprimidas LZSS

### Estructura del Formato

```
Offset  Tamaño  Contenido
0x00    4       Tamaño descomprimido (u32 little-endian)
0x04    var     Datos comprimidos LZSS
```

### Parámetros de Compresión LZSS

| Parámetro | Valor |
|-----------|-------|
| Flag byte | LSB-first (bit menos significativo primero) |
| Bit = 1 | Byte literal (copiar 1 byte directamente) |
| Bit = 0 | Back-reference de 2 bytes (referencia hacia atrás) |
| Ventana deslizante | 4096 bytes |
| Posición inicial | 0xFEE (estándar de LZSS arcade) |

### Datos Descomprimidos

Los datos descomprimidos **NO contienen cabeceras GBIX/PVRT**. Son datos crudos
del juego en un formato propietario. La mayoría comienzan con ~60 bytes de ceros
(header del formato interno), seguidos de datos dispersos de textura/sprite.

Tres categorías de contenido identificadas:
- **maz** (131 archivos): Contenedores multi-textura, inician con byte `0x6D` ('m')
- **zero-header** (119 archivos): Datos de textura con ~60 bytes de zeros iniciales
- **otros** (51 archivos): Datos con headers variables

**Nota:** El tamaño en el header del `.lz` representa el **tamaño del buffer
asignado**, no necesariamente el tamaño real de los datos. La descompresión puede
terminar antes de llenar el buffer completo (189/301 archivos producen salida
menor que el header indica).

### Dimensiones de los Datos

| Archivo | Comprimido | Descomprimido | Header indica | Estado |
|---------|-----------|---------------|--------------|--------|
| `0597_HOW_ASH_000.lz` | 29,713 B | 96,489 B | 131,104 B | Parcial |
| `0599_HOW_ASH_001.lz` | 30,127 B | 98,383 B | 131,104 B | Parcial |
| `0600_HOW_ASH_002.lz` | 10,786 B | 30,079 B | 65,568 B | Parcial |
| `0668_ps_c_00.lz` | 34,195 B | 65,568 B | 65,568 B | Exacto |
| `0906_ST_00_GP.lz` | 1,012,828 B | 1,573,634 B | 1,573,634 B | Exacto |
| `0931_win_b_00.lz` | 266,692 B | 589,888 B | 589,888 B | Exacto |

### Ratio de Compresión

```
Archivo 000: 29,713 → 96,489  = ratio 3.25×
Archivo 001: 30,127 → 98,383  = ratio 3.27×
Archivo 002: 10,786 → 30,079  = ratio 2.79×
ps_c_00:     34,195 → 65,568  = ratio 1.92×
ST_00_GP:  1,012,828 → 1,573,634 = ratio 1.55×
```

### Formato de los Datos

- Los datos descomprimidos son **datos crudos del motor del juego**
- La estructura interna varía según el tipo de asset
- Los archivos PVP asociados proporcionan la paleta de colores (256 × ARGB1555)
- La relación textura-paleta se mantiene por convención de nombres

## Relación entre los Archivos

```
┌──────────────────────────────────────────────────────────┐
│            Grupo de Assets: HOW_ASH (Demo de Ash)        │
├──────────────────────────────────────────────────────────┤
│                                                          │
│  0598_HOW_ASH_000.pvp  ─── Paleta compartida (256 col)  │
│         │                                                │
│         ├──→  0597_HOW_ASH_000.lz  (atlas 512×256)      │
│         ├──→  0599_HOW_ASH_001.lz  (atlas 512×256)      │
│         └──→  0600_HOW_ASH_002.lz  (atlas 256×256)      │
│                                                          │
│  Todas las texturas comparten la misma paleta PVP        │
│  Los 3 atlas forman las páginas de la demo del personaje │
│                                                          │
└──────────────────────────────────────────────────────────┘
```

## Algoritmo de Descompresión LZSS

```python
def decompress_lzss(data):
    """Descomprime datos LZSS del formato usado en KOF XI Atomiswave."""
    import struct

    # Leer tamaño descomprimido (primeros 4 bytes)
    decompressed_size = struct.unpack_from('<I', data, 0)[0]

    # Inicializar ventana deslizante
    window = bytearray(4096)
    win_pos = 0xFEE  # Posición inicial estándar

    output = bytearray()
    pos = 4  # Empezar después del header de tamaño

    while pos < len(data) and len(output) < decompressed_size:
        # Leer flag byte
        flags = data[pos]
        pos += 1

        for bit in range(8):
            if pos >= len(data) or len(output) >= decompressed_size:
                break

            if flags & (1 << bit):  # Bit = 1: byte literal
                byte = data[pos]
                pos += 1
                output.append(byte)
                window[win_pos] = byte
                win_pos = (win_pos + 1) & 0xFFF

            else:  # Bit = 0: back-reference
                if pos + 1 >= len(data):
                    break
                b0 = data[pos]
                b1 = data[pos + 1]
                pos += 2

                offset = b0 | ((b1 & 0xF0) << 4)
                length = (b1 & 0x0F) + 3

                for i in range(length):
                    byte = window[(offset + i) & 0xFFF]
                    output.append(byte)
                    window[win_pos] = byte
                    win_pos = (win_pos + 1) & 0xFFF

    return bytes(output[:decompressed_size])
```

> **Nota:** El algoritmo exacto puede tener variaciones menores específicas del
> juego. La posición inicial de la ventana (0xFEE) es el valor estándar usado en
> implementaciones clásicas de LZSS en juegos arcade.

## Contexto en el Juego

Las pantallas "How to Play" son las demos automáticas que se muestran cuando el
juego está en modo atraer (attract mode) sin que nadie esté jugando. Muestran
los movimientos especiales y combos de cada personaje con imágenes ilustrativas.

Los atlas de sprites contienen:
- Siluetas del personaje ejecutando movimientos
- Flechas de dirección e iconos de botones
- Texto descriptivo de los movimientos
- Efectos visuales de las técnicas especiales

## Ubicación en el Repositorio

Los archivos de demo de ejemplo se encuentran en:

```
rom_samples/demos/
├── 0597_HOW_ASH_000.lz    (Atlas comprimido 512×256)
├── 0598_HOW_ASH_000.pvp   (Paleta PVPL, 256 colores)
├── 0599_HOW_ASH_001.lz    (Atlas comprimido 512×256)
└── 0600_HOW_ASH_002.lz    (Atlas comprimido 256×256)
```
