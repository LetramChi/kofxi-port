# Análisis de Formatos de Archivo - KOF NeoWave (Atomiswave)

## Información General

| Campo | Valor |
|-------|-------|
| **Juego** | The King of Fighters NeoWave |
| **Plataforma** | Sammy Atomiswave (Type 1 board) |
| **Desarrollador** | SNK Playmore |
| **Engine** | INGS "Manatee" (middleware Dreamcast/NAOMI/Atomiswave) |
| **Clave de cifrado** | `0x99` |
| **Tamaño ROM** | 104 MB (8 MB EPR + 96 MB MROM) |
| **Archivos en filesystem** | 194 archivos (197 entradas, 3 vacías) |

## Resumen de Formatos

| Extensión | Cantidad | Tamaño Total | Descripción |
|-----------|----------|-------------|-------------|
| `.grc` | 107 | ~59.2 MB | Graphics Resource Container (sprites, fondos, UI) |
| `.osb` | 51 | ~14.7 MB | SOSB Sound Bank (voces y efectos por personaje) |
| `.p04` | 21 | ~11.3 MB | AICA ADPCM audio (música BGM y stages) |
| `.mlt` | 3 | ~974 KB | SMLT Multi-Sound Container |
| `.pvr` | 3 | ~256 KB | PVRT Sega PVR Texture (logos) |
| `.pvp` | 2 | ~2 KB | PVPL Sega PVR Palette |
| `.pvm` | 2 | ~39 KB | Pixel data crudo (menú/red) |
| `.bin` | 2 | ~3 KB | Datos de mensajes binarios (indices de tile u16 LE) |
| `.txt` | 1 | ~18 KB | Mapa de archivos del desarrollador |
| `.drv` | 1 | ~36 KB | SDRV Sound Driver (AICA DSP) |
| `.dat` | 1 | 512 B | Área temporal (todo ceros) |

---

## Formato GRC (Graphics Resource Container)

El formato `.grc` es el más abundante (107 archivos, ~59 MB) y tiene **cuatro sub-tipos** según su contenido:

### Sub-tipo A: Character GRC (`pXX.grc`)
**50 archivos** — Datos gráficos de personajes jugables.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Offset al inicio de datos gráficos (LE u32)
0x04    N       Metadatos/parámetros (tamaño variable)
[off]   ...     Datos VQ-comprimidos de sprites
```

**Estructura del header:**
- El primer `u32` indica el offset donde comienzan los datos gráficos
- Valores observados: `0x0C` (12 bytes), `0x10` (16 bytes), `0x14` (20 bytes)
- Los bytes entre `0x04` y el offset contienen parámetros internos del engine
  (referencias a secciones, tamaños de datos descomprimidos, etc.)
- La región de datos gráficos contiene texturas VQ-comprimidas del Dreamcast
  (codebook de 256 entradas × 8 bytes + índices VQ)

**Ejemplo — `p00.grc` (Kyo Kusanagi, 1,082,505 bytes):**
```
Header: 14 00 00 00 9C 3F 00 00 20 A4 16 00 64 15 17 00 4C 25 17 00
         │           │           │           │           │
         │           │           │           │           └─ Parámetro 4
         │           │           │           └───────────── Parámetro 3
         │           │           └───────────────────────── Parámetro 2
         │           └───────────────────────────────────── Offset VQ data = 0x3F9C
         └───────────────────────────────────────────────── Data offset = 0x14

Región de índice: bytes 0x14 a 0x3F9B (16,264 bytes)
Región de sprites VQ: bytes 0x3F9C a EOF (1,066,221 bytes)
```

### Sub-tipo B: Portrait/Background GRC (`pbXX.grc`)
**9 archivos** — Imágenes de fondo de personajes (portraits en pantalla de selección).

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Offset al PVRT embebido (siempre 0x08)
0x04    4       Descriptor (siempre 0x00040018)
0x08    ...     Textura PVRT embebida (Dreamcast PVR)
```

Estos archivos son esencialmente texturas PVR con un wrapper de 8 bytes.

### Sub-tipo C: PVRT directo
**10 archivos** — Inician directamente con magic `PVRT`, sin wrapper GRC.

Archivos: `kusanagi.grc`, `title_01.grc`, `title_mozi.grc`, `now00-now06.grc`, `win.grc`

**IMPORTANTE — Compresión INGS desconocida:**
El header PVRT describe el formato destino (pixel format, data format, dimensiones),
pero los datos de imagen están comprimidos con un algoritmo propietario del motor
INGS "Manatee". Por ejemplo:

| Archivo | Dimensiones | Pixel fmt | Data fmt | Tamaño real | Tamaño esperado |
|---------|-------------|-----------|----------|-------------|------------------|
| `now00.grc` | 1024x512 | RGB565 | RECTANGLE | 271,996 B | 1,048,576 B |
| `title_01.grc` | 256x256 | ARGB4444 | TWIDDLED | 38,501 B | 131,072 B |
| `title_mozi.grc` | 256x512 | ARGB1555 | RECTANGLE | 19,889 B | 262,144 B |

Se probaron exhaustivamente:
- LZSS con 7 variantes de codificación (12/4, 11/5, cont_swap, etc.)
- zlib / deflate
- VQ estándar de Dreamcast

Algunas variantes de LZSS producen tamaños de salida correctos pero datos
incorrectos (ruido visual). Esto indica que el ratio de expansión es similar
por coincidencia, pero el algoritmo real es diferente. Se requiere
ingeniería inversa del ejecutable SH-4 para decodificar este formato.

`grc_tool.py` extrae los datos crudos comprimidos para análisis futuro.

### Sub-tipo D: Raw VQ
**38 archivos** — Datos VQ sin header reconocible.

Archivos: `bg00-bg09.grc`, `boss.grc`, `cont.grc`, etc.
- Datos VQ-comprimidos sin header reconocible
- Alta entropía (>235 valores únicos en primeros 8KB)
- Usados para fondos de stages, UI, pantallas de título, etc.

### Clasificación de archivos GRC por función

| Prefijo | Archivos | Tipo | Función |
|---------|----------|------|---------|
| `bg00-bg09` | 10 | Raw VQ | Fondos de stages |
| `p00-p32` | 50 | Character | Sprites de personajes |
| `pb00-pb08` | 9 | Portrait | Portraits de personajes |
| `now00-now06` | 7 | PVRT directo | Pantallas "Now Loading" |
| `kusanagi` | 1 | PVRT directo | Textura boss |
| `title_*` | 2 | PVRT directo | Pantalla de titulo |
| `psel*` | 4 | Pantalla de selección de personaje |
| `title*` | 4 | Pantalla de título |
| `BGM/ST*` | — | (No son GRC, son P04) |
| Otros | ~26 | UI miscelánea (boss, continue, ending, etc.) |

---

## Formato OSB (SOSB Sound Bank)

**51 archivos, ~14.7 MB** — Formato de sonido SEGA para el chip AICA.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "SOSB" (53 4F 53 42)
0x04    4       Versión (siempre 2)
0x08    4       Tamaño total de datos (LE u32)
0x0C    4       Número de programas/secciones (LE u32)
0x10    N×4     Tabla de offsets a cada programa (LE u32)
[off]   ...     Datos SOSP (Sound Programs)
```

**Cada SOSP (Sound Program, 64 bytes header):**
```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "SOSP" (53 4F 53 50)
0x04    2       Flags
0x06    2       SA — offset relativo al archivo (NO registro AICA)
0x08    ...     Parámetros AICA del programa
...     ...     Datos ADPCM de la muestra
...     4       Terminador: "ENDP" (45 4E 44 50)
```

**Notas técnicas SOSB:**
- `format_flags=0x0100` es un valor específico de INGS, NO un registro directo AICA
- Todos los programas en KOFNW usan ADPCM 4-bit (no hay PCM16 ni ADPCM8)
- SA (Sample Address) a offset 0x06-0x07 del SOSP es un offset relativo al archivo,
  no una dirección cruda del chip AICA
- LEA (Loop End Address) indica la cantidad de samples (cuenta de muestras)

**Distribución:**
- **1 OSB por personaje** (`P00.osb` a `P32.osb`): voces y efectos de cada luchador
  - Contienen 40-60 programas de sonido cada uno (gritos, golpes, movimientos especiales)
  - Rango de tamaños: 149 KB (P11/King) a 512 KB (P29/Kusanagi)
- **1 OSB general** (`AWLosb01.osb`): efectos de sistema del Atomiswave
- **1 OSB referencia** (`kof2002.osb`): referencia heredada de KOF 2002

---

## Formato MLT (SMLT Multi-Sound Container)

**3 archivos** — Contenedor de múltiples bancos de sonido OSB.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "SMLT" (53 4D 4C 54)
0x04    4       Versión (siempre 2)
0x08    4       Número de bancos (LE u32)
0x0C    4       ID/flags
0x10    16      Metadatos adicionales
0x20    N×32    Entradas de banco (32 bytes cada una)
```

**Cada entrada de banco (32 bytes):**
```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic del banco ("SOSB" o "SMSB" o "SPSR")
0x04    4       ID del banco
0x08    4       Offset en ROM (dirección absoluta)
0x0C    4       Tamaño del banco
0x10    16      Parámetros adicionales
```

**Archivos MLT:**

| Archivo | Tamaño | Bancos | Contenido |
|---------|--------|--------|-----------|
| `AWLMap.mlt` | 64 B | 1 | Mapa de audio del sistema Atomiswave |
| `kofaw.mlt` | 997 KB | 5 | Banco principal de sonido del juego (4 SOSB + 1 SPSR) |
| `TestSound.mlt` | 160 B | 1 | Sonido de prueba (SMSB) |

**Detalle de `kofaw.mlt`:**
```
Bank 0: SOSB @ 0x18000,  732 KB — Efectos de sonido principales
Bank 1: SOSB @ 0xCACA0, 260 KB — Efectos adicionales
Bank 2: SOSB @ 0x10BCA0, 480 KB — Voces/samples 1
Bank 3: SOSB @ 0x183BA0, 480 KB — Voces/samples 2
Bank 4: SPSR @ 0x1FBAA0,  16 KB — Programa de secuenciador
```

---

## Formato P04 (AICA ADPCM Audio Stream)

**21 archivos, ~11.3 MB** — Audio comprimido en formato AICA 4-bit ADPCM.

Este formato **no tiene header** — es datos ADPCM crudos diseñados para
reproducción directa en el chip de sonido AICA del Dreamcast/Atomiswave.

**Características:**
- Codificación: 4-bit ADPCM (Adaptive Differential Pulse Code Modulation)
- Sin metadatos de tasa de muestreo (hardcodeado en el engine)
- Típicamente 22050 Hz o 44100 Hz mono
- Alta entropía (200-230 valores únicos en primeros 4KB)

**Categorías:**

| Prefijo | Archivos | Descripción | Rango de tamaño |
|---------|----------|-------------|-----------------|
| `BGM01-BGM11` | 11 | Música de fondo (menús, cutscenes) | 60-1,014 KB |
| `ST01-ST08` | 8 | Música de stages de pelea | 802-992 KB |
| `134B`, `686` | 2 | Efectos/jingles cortos | 40-47 KB |

---

## Formato PVR (PVRT Sega PVR Texture)

**3 archivos** — Formato estándar de textura PowerVR de Dreamcast.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "PVRT" (50 56 52 54)
0x04    4       Tamaño de datos (excluyendo header de 8 bytes)
0x08    1       Formato de píxel
0x09    1       Formato de datos (VQ, twiddled, etc.)
0x0A    2       Padding/flags
0x0C    2       Ancho (LE u16)
0x0E    2       Alto (LE u16)
0x10    ...     Datos de textura
```

**Formatos de píxel conocidos:**
| Valor | Formato |
|-------|---------|
| 0x00 | ARGB1555 |
| 0x01 | RGB565 |
| 0x02 | ARGB4444 |

**Archivos PVR:**

| Archivo | Tamaño | Dimensiones | Descripción |
|---------|--------|-------------|-------------|
| `aw_logo1.pvr` | 64 KB | 256×256 | Logo Atomiswave 1 |
| `aw_logo2.pvr` | 64 KB | 256×256 | Logo Atomiswave 2 |
| `aw_logo3.pvr` | 128 KB | 256×256 | Logo Atomiswave 3 (16-bit) |

---

## Formato PVP (PVPL Sega PVR Palette)

**2 archivos** — Paleta de colores para texturas PVR indexadas.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "PVPL" (50 56 50 4C)
0x04    4       Tamaño de datos (LE u32)
0x08    2       Formato de píxel (6 = ARGB8888)
0x0A    2       Reservado
0x0C    2       Número de entradas de color
0x0E    2       Reservado
0x10    N×4     Entradas de color (R, G, B, A — 1 byte cada una)
```

Los dos archivos PVP (`aw_logo1.pvp`, `aw_logo2.pvp`) tienen 256 entradas
de color ARGB8888 (1,024 bytes de datos de paleta), emparejados con los PVR.

---

## Formato PVM (Pixel Data)

**2 archivos** — Datos de píxeles crudos sin header estándar PVMH.

| Archivo | Tamaño | Descripción |
|---------|--------|-------------|
| `mn19.pvm` | 36 KB | Datos de textura para menú (16-bit RGB555) |
| `ONLINE.pvm` | 3 KB | Iconos de modo online (16-bit RGB555) |

A diferencia de los PVM estándar de SEGA (que tienen header PVMH con tabla
de texturas), estos archivos son datos de píxeles RGB555 crudos.

---

## Formato DRV (SDRV Sound Driver)

**1 archivo** — Driver de sonido para el DSP AICA.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    4       Magic: "SDRV" (53 44 52 56)
0x04    4       Versión (0x00010002)
0x08    4       Tamaño del programa
0x0C    4       Reserved (0xFFFFFFFF)
0x10    ...     Descriptores DSP
0x50    ...     Copyright string (ASCII)
...     ...     Código ARM7 para procesador AICA
```

**`manatee.drv` (36,960 bytes):**
- Motor de sonido "Manatee" por INGS/SEGA
- Copyright: `"2000,(C)SEGA ENTERPRISES 2000.07.11:Y.Kashima/K.Suyama"`
- Contiene código ARM7TDMI para el procesador de sonido AICA
- Gestiona reproducción ADPCM, secuenciación, mezcla de audio

---

## Formato BIN (Binary Message Data)

**2 archivos** — Tablas de mensajes con indices de tile/font u16 LE.

**NOTA:** Los BIN de KOFNW **NO contienen texto Shift-JIS**. Cada mensaje es una
secuencia de valores u16 LE que son indices al tileset de fuente del juego.
Sin la tabla de mapeo del font, solo se pueden extraer los indices crudos.

```
Offset  Tamaño  Descripción
──────  ──────  ────────────────────────────────
0x00    2       Offset al primer mensaje (= N*2, indica N mensajes)
0x02    (N-1)*2 Offsets a mensajes subsiguientes (LE u16)
[off]   ...     Datos: secuencias de u16 LE (indices de tile)
                0x000D = salto de linea
                0xFFFF = terminador
```

Ejemplo de un mensaje decodificado (indices hex):
```
[03FB] [0691] [0422] [000D] [0358] [0155] ...
```
Cada valor de 16 bits referencia un glifo en el tileset de la fuente del juego.

| Archivo | Tamaño | Mensajes | Descripción |
|---------|--------|----------|-------------|
| `fmes.bin` | 262 B | 6 | Mensajes del modo arcade (fight messages) |
| `mdmes.bin` | 2,710 B | 97 | Mensajes del modo de juego (mode messages) |

---

## Formato TXT (Developer Map File)

**1 archivo: `kofaw.txt` (18,001 bytes)**

Archivo de mapa del desarrollador en formato ASCII. Documenta todos los
archivos del ROM con sus direcciones, tamaños y rutas originales del sistema
de desarrollo:

```
MAP :KOFAW
   : ID:   Address(H)   : FileSize(H) : BlockSize(H) : Name
---------------------------------------------------
DRV:000:000000 - 017fff :    009060   :    018000    : MANATEE.DRV(Ver.02.50.04.00)
OSB:000:018000 - 0cac9f :     -       :    0b2ca0    : セット01
...
```

**Rutas de desarrollo revelan:**
- Desarrollo en `D:\DEAMECAST\KING2002\` (herencia de KOF 2002 para Dreamcast)
- Herramientas de audio SEGA ("Manatee" sound system)
- Assets de PCM en `PCM16K\SE*` (efectos de sonido 16-bit)

---

## Formato DAT

**1 archivo: `temp.dat` (512 bytes)** — 512 bytes de ceros. Área de scratch/temporal
usada por el engine en runtime (posiblemente para save state o configuración).

---

## Estructura de Personajes

Cada personaje en KOF NeoWave tiene un par de archivos:

| Componente | Formato | Contenido |
|------------|---------|-----------|
| `pXX.grc` | GRC Character | Sprites, paletas, datos de animación |
| `PXX.osb` | SOSB Sound Bank | Voces y efectos de sonido |

Adicionalmente, los personajes tienen un portrait de fondo en `pbNN.grc`.

### Roster Completo (47 GRC + 51 OSB)

| ID | Personaje | GRC | OSB | Notas |
|----|-----------|-----|-----|-------|
| p00 | Kyo Kusanagi | 1,082 KB | 326 KB | |
| p01 | Benimaru Nikaido | 621 KB | 213 KB | |
| p02 | Goro Daimon | 703 KB | 155 KB | |
| p03 | Terry Bogard | 738 KB | 184 KB | |
| p04 | Andy Bogard | 838 KB | 168 KB | |
| p05 | Joe Higashi | 723 KB | 192 KB | |
| p06 | Ryo Sakazaki | 731 KB | 217 KB | |
| p07 | Robert Garcia | 1,020 KB | 216 KB | |
| p08 | Yuri Sakazaki | 523 KB | 245 KB | |
| p09 | Leona Heidern | 1,045 KB | 354 KB | |
| p0a | Ralf Jones | 929 KB | 236 KB | |
| p0b | Clark Still | 779 KB | 186 KB | |
| p0c | Athena Asamiya | 865 KB | 294 KB | |
| p0d | Sie Kensou | 833 KB | 406 KB | |
| p0e | Chin Gentsai | 789 KB | 419 KB | |
| p0f | Chizuru Kagura | 690 KB | 203 KB | |
| p10 | Mai Shiranui | 698 KB | 164 KB | |
| p11 | King | 751 KB | 149 KB | |
| p12 | Kim Kaphwan | 994 KB | 231 KB | |
| p13 | Chang Koehan | 740 KB | 271 KB | |
| p14 | Choi Bounge | 1,274 KB | 371 KB | |
| p15 | Iori Yagami | 1,108 KB | 371 KB | |
| p16 | Mature | 788 KB | 304 KB | |
| p17 | Vice | 736 KB | 336 KB | |
| p18 | K' | 966 KB | 317 KB | |
| p19 | Maxima | 925 KB | 215 KB | |
| p1a | Whip | 1,114 KB | 273 KB | |
| p1b | Vanessa | 1,054 KB | 407 KB | |
| p1c | Seth | 1,193 KB | 468 KB | |
| p1d | Ramon | 1,081 KB | 420 KB | |
| p1e | Lin | 1,047 KB | 304 KB | |
| p1f | Shingo Yabuki | 1,440 KB | 244 KB | |
| p20 | Jhun Hoon | 1,289 KB | 308 KB | |
| p21 | Bao | 851 KB | 241 KB | |
| p22 | Hinako Shijou | 889 KB | — | Solo GRC |
| p23 | May Lee | 613 KB | 364 KB | |
| p24 | Angel | 1,064 KB | 471 KB | |
| p25 | K9999 | 763 KB | 376 KB | |
| p26 | Kula Diamond | 1,115 KB | 448 KB | |
| p27 | Foxy | 1,033 KB | 491 KB | |
| p28 | Nameless | 979 KB | 413 KB | |
| p29 | Kusanagi | 1,873 KB | 512 KB | Boss/clone — GRC más grande |
| p2b | (Boss/Extra) | — | 444 KB | Solo OSB |
| p2c | (Boss/Extra) | — | 490 KB | Solo OSB |
| p2d | (Boss/Extra) | — | 420 KB | Solo OSB |
| p2e | (Extra) | 814 KB | 470 KB | |
| p2f | (Extra) | 508 KB | 230 KB | |
| p30 | (Extra) | 882 KB | 269 KB | |
| p31 | (Extra) | 958 KB | 280 KB | |
| p32 | (Extra) | 889 KB | 165 KB | |

> **Nota:** Los slots p2a-p32 corresponden a versiones extra, bosses, o personajes
> alternativos. p2b-p2d tienen solo audio (posiblemente reutilizan sprites de otro slot).
> p22 (Hinako) no tiene OSB propio.

### Portraits de fondo (`pbXX.grc`)

9 archivos portrait (176-235 KB cada uno), correspondientes a grupos/teams
de personajes para la pantalla de selección. Cada uno contiene una textura
PVRT embebida con wrapper de 8 bytes.

---

## Comparación con KOF XI y NGBC

| Característica | KOF NeoWave | KOF XI | NGBC |
|---------------|-------------|--------|------|
| **Plataforma** | AW Type 1 | AW Type 2 | AW Type 2 |
| **Engine** | Manatee | Custom SNK | Custom SNK |
| **Sprites** | `.grc` (VQ) | `.lz` (LZSS) + `.pvp`/`.pvr` | `.lz` + `.pvp`/`.pvr` |
| **Personaje data** | `.grc` | `.UNI` | `.uni` |
| **Audio SFX** | `.osb`/`.mlt` (SOSB/SMLT) | `.osb`/`.mlt` | `.osb`/`.mlt` |
| **Audio BGM** | `.p04` (AICA ADPCM) | `.adx` (CRI ADX) | `.adx` (CRI ADX) |
| **Mensajes** | `.bin` (indices tile u16) | `.mes` | `.mes` |
| **Compresión** | INGS propietaria (desconocida) | LZSS custom | LZSS custom |
| **Sound driver** | SDRV Manatee | SDRV Manatee | SDRV Manatee |
| **Formato paleta** | Embebido en GRC | `.PAL` / `.pvp` separado | `.pal` / `.pvp` |

### Diferencias clave:

1. **KOF NeoWave usa el engine "Manatee" de INGS** (herencia de KOF 2002 Dreamcast),
   mientras que KOFXI y NGBC usan un engine custom de SNK.

2. **Los sprites en NeoWave están en formato VQ** (Vector Quantization) nativo de
   PowerVR, empaquetados directamente en archivos GRC. En KOFXI/NGBC, los sprites
   usan compresión LZSS custom con texturas PVR separadas.

3. **NeoWave no tiene archivos `.UNI`** (datos de animación/hitbox). Toda la
   información de personaje (sprites, animaciones, hitboxes) está contenida
   dentro del GRC. Esto hace que el modding de hitboxes sea más complejo
   que en KOFXI donde los `.UNI` están separados.

4. **El audio BGM en NeoWave es AICA ADPCM** nativo (`.p04`), mientras que
   KOFXI/NGBC usan CRI ADX (`.adx`), un formato más moderno con mejor
   compresión.

5. **NGBC comparte la mayoría de formatos con KOFXI**: archivos `.uni`, `.lz`,
   `.pvp`, `.pvr`, `.mes`, `.pal`, `.adx` — las herramientas existentes del
   proyecto (`lz_tool.py`, `pal_uni_parser.py`, `mes_tool.py`) deberían
   funcionar directamente con NGBC.

---

## Notas Técnicas

### Sobre VQ (Vector Quantization)
La compresión VQ es nativa del GPU PowerVR del Dreamcast/NAOMI/Atomiswave:
- Codebook de 256 entradas × 8 bytes (2,048 bytes)
- Cada entrada contiene 4 píxeles de 16-bit (bloque 2×2)
- Los índices VQ (1 byte por bloque 2×2) referencian el codebook
- Ratio de compresión efectivo: ~8:1 para texturas 16-bit
- Decompresión por hardware en el GPU PowerVR CLX2

### Sobre el chip AICA
- Procesador ARM7TDMI dedicado a audio
- 64 canales de ADPCM
- El driver "Manatee" maneja la secuenciación y mezcla
- Los archivos `.p04` son streams ADPCM crudos sin header
- El sample rate está hardcodeado en el binario del driver

### Sobre la estructura del ROM
```
ROM Layout (128 MB address space, ~104 MB de datos):
  0x00000000 - 0x007FFFFF : EPR (ax2201en_p01.ic18) — 8 MB, ejecutable + G1ROM FS
  0x01000000 - 0x01FFFFFF : MROM1 (ax2201m01.ic11) — 16 MB
  0x02000000 - 0x02FFFFFF : MROM2 (ax2202m01.ic12) — 16 MB
  0x03000000 - 0x03FFFFFF : MROM3 (ax2203m01.ic13) — 16 MB
  0x04000000 - 0x04FFFFFF : MROM4 (ax2204m01.ic14) — 16 MB
  0x05000000 - 0x05FFFFFF : MROM5 (ax2205m01.ic15) — 16 MB
  0x06000000 - 0x06FFFFFF : MROM6 (ax2206m01.ic16) — 16 MB
```

> A diferencia del Type 2 board (KOFXI/NGBC) que usa MROMs de 32 MB con
> gaps de hardware, el Type 1 board usa MROMs de 16 MB sin gaps, lo que
> simplifica el mapeo de direcciones.

### Sobre la compresión INGS
Los archivos GRC de tipo PVRT-directo usan un algoritmo de compresión
propietario del motor INGS "Manatee" (heredado de KOF 2002 Dreamcast).
Se probaron exhaustivamente las siguientes alternativas sin éxito:
- **LZSS**: 7 variantes de codificación (12/4, 11/5, cont_swap, hi5, swap_hi5,
  hilo, lohi) con 2 órdenes de bits y 2 posiciones de inicio. Algunas variantes
  producen tamaños exactos pero datos incorrectos (ruido visual).
- **zlib/deflate**: Falla en todos los archivos.
- **VQ estándar**: Los datos no siguen el formato VQ de Dreamcast.

Para decodificar este formato se requiere ingeniería inversa del ejecutable
SH-4 (Hitachi SuperH) del juego usando un emulador con debugger (Demul/Flycast).

---

## Herramientas Disponibles

### `pvr_tool.py` — Conversor de texturas PVR/PVP

Convierte texturas PVRT y paletas PVPL a formato PNG.

**Formatos soportados:**
- 8BPP paletted con twiddle (Y-even/X-odd — opuesto a 16-bit)
- ARGB1555, RGB565, ARGB4444 twiddled (X-even/Y-odd)
- VQ (Vector Quantization)
- Rectangle (lineal sin twiddle)

**Comandos:**
```bash
python src/pvr_tool.py info <archivo.pvr|.pvp|.grc>
python src/pvr_tool.py convert <archivo.pvr> [-p paleta.pvp] [-o salida.png]
python src/pvr_tool.py palette <archivo.pvp> [-o salida.png]
python src/pvr_tool.py batch <directorio> [-o dir_salida]
```

**Resultado batch:** 3/3 archivos PVR convertidos a PNG (logos Atomiswave).

**Dependencias:** Pillow (`pip install Pillow`)

---

### `aica_tool.py` — Conversor de audio AICA ADPCM

Decodifica audio AICA 4-bit ADPCM y extrae bancos de sonido SOSB/SMLT a WAV.

**Formatos soportados:**
- P04: streams ADPCM 4-bit crudos (música BGM y stages)
- OSB (SOSB): bancos de sonido con múltiples programas (voces/SFX)
- MLT (SMLT): contenedores multi-banco

**Comandos:**
```bash
python src/aica_tool.py p04-to-wav <archivo.p04> [-r 22050] [-o salida.wav]
python src/aica_tool.py osb-info <archivo.osb>
python src/aica_tool.py osb-extract <archivo.osb> [-o dir_salida] [-r 22050]
python src/aica_tool.py mlt-info <archivo.mlt>
python src/aica_tool.py mlt-extract <archivo.mlt> [-o dir_salida]
python src/aica_tool.py batch <directorio> [-o dir_salida] [-r 22050]
```

**Resultado batch:** 3,062 archivos WAV extraidos:
- 21 archivos P04 (música BGM/stages)
- 2,913 WAVs de 51 bancos OSB (voces y efectos por personaje)
- 128 WAVs de MLT (banco principal de sonido)

---

### `grc_tool.py` — Scanner/extractor de contenedores GRC

Escanea, clasifica y extrae datos de archivos GRC.

**Capacidades:**
- Clasificación automática de 107 archivos GRC en 4 sub-tipos
- Extracción de datos VQ crudos de character y portrait GRC
- Extracción de datos comprimidos PVRT-directo (para análisis futuro)

**Limitación:** Los datos PVRT-directo están comprimidos con algoritmo INGS
propietario y no pueden renderizarse a imagen.

**Comandos:**
```bash
python src/grc_tool.py info <archivo.grc>
python src/grc_tool.py extract <archivo.grc> [-o dir_salida]
python src/grc_tool.py scan <directorio>
```

**Resultado scan:** 107 archivos clasificados:
- 50 Character (sprites VQ de personajes)
- 9 Portrait (texturas VQ con wrapper)
- 10 PVRT-directo (compresión INGS desconocida)
- 38 Raw VQ (datos VQ sin header)

**Dependencias:** pvr_tool.py

---

### `kofnw_msg_tool.py` — Extractor de mensajes BIN

Extrae tablas de mensajes de archivos BIN con indices de tile u16 LE.

**NOTA:** Los valores extraidos son indices al tileset de fuente del juego,
no texto legible. Para convertir a texto se necesitaría mapear el font.

**Comandos:**
```bash
python src/kofnw_msg_tool.py info <archivo.bin>
python src/kofnw_msg_tool.py extract <archivo.bin> [-o salida.json]
python src/kofnw_msg_tool.py batch <directorio> [-o dir_salida]
```

**Resultado:** 103 mensajes extraidos total (6 de fmes.bin + 97 de mdmes.bin).
