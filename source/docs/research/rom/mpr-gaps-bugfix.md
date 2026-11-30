# Bug Fix: MPR Buffer Gap Mapping — Archivos corrompidos en la extracción

**Fecha:** 2026-03-18

## Problema reportado

Al abrir con `vgmstream-cli` los archivos ADX extraídos del filesystem G1ROM,
**39 archivos ADX consecutivos** (0268_ADX00B2 a 0306_ADX00D8) fallaban con
`failed opening`. Esto sugería un problema en la extracción, no en los archivos
de ROM originales.

## Diagnóstico

### 1. CRC32 de ROMs originales: TODOS OK

Todos los archivos ROM encriptados originales tienen CRC32 correcto:

| Archivo              | CRC32      | Estado |
|----------------------|------------|--------|
| ax3201p01.fmem1      | 0x6dbdd71b | OK     |
| ax3201m01.mrom1      | 0x7f9d6af9 | OK     |
| ax3202m01.mrom2      | 0x1ae40afa | OK     |
| ax3203m01.mrom3      | 0x8c5e3bfd | OK     |
| ax3204m01.mrom4      | 0xba97f80c | OK     |
| ax3205m01.mrom5      | 0x3c747067 | OK     |
| ax3206m01.mrom6      | 0xcb81e5f5 | OK     |
| ax3207m01.mrom7      | 0x164f6329 | OK     |

### 2. Causa raíz: gaps ficticios en el buffer MPR

La función `build_mpr_data_from_decrypted()` en `g1rom_fs.py` mapeaba los
7 MROMs según el espacio de direcciones del **hardware** del Atomiswave, que
tiene gaps (regiones no mapeadas) entre ciertos ROMs:

```
MAPEO INCORRECTO (antes):
  mrom1 → buffer 0x00000000    mrom4 → buffer 0x08000000  ← 2 GB gap anterior
  mrom2 → buffer 0x02000000    mrom5 → buffer 0x0A000000
  mrom3 → buffer 0x04000000    mrom6 → buffer 0x0C000000
  [GAP 0x06000000-0x07FFFFFF]  [GAP 0x0E000000-0x0FFFFFFF]
                                mrom7 → buffer 0x10000000
```

Esto producía un buffer de **288 MB** con 64 MB de ceros en los gaps.

Sin embargo, el filesystem **G1ROM** usa offsets **secuenciales** — los MROMs
se tratan como un bloque contiguo sin gaps. El controlador DMA del cartucho
Atomiswave maneja la traducción de direcciones transparentemente.

### 3. Impacto

- **169 archivos** tenían offsets que caían en las regiones de gap (zeros)
- Todos esos archivos se extraían como datos corrompidos (ceros)
- Incluía 39 archivos ADX y 130+ archivos de otros tipos (.UNI, .PAL, etc.)
- El último archivo válido antes del gap era 0267_ADX00B1.ADX
  (offset 0x05E30000, fin en 0x05FEE400 — justo dentro de mrom3)
- El primer archivo corrupto era 0268_ADX00B2.ADX
  (offset 0x06011000 — inicio del gap)

### 4. Verificación

Se comprobó que `mrom4.dec` en offset 0x11000 contiene un header ADX válido
(`0x80 0x00 ... (c)CRI`), confirmando que los offsets del filesystem asumen
concatenación secuencial:

```
Offset 0x06011000 con mapeo secuencial:
  → mrom4, posición interna 0x11000
  → Header ADX válido: 80 00 00 20 03 12 04 02 00 00 5d c0 ...

Offset 0x06011000 con mapeo con gaps:
  → Cae en gap (0x06000000-0x07FFFFFF)
  → Datos: 00 00 00 00 00 00 00 00 00 00 00 00 ...
```

El `max_offset + size` del último archivo del filesystem es `0x0DD91D8F`, que
cabe perfectamente en 7 × 32 MB = 224 MB = 0x0E000000 secuenciales.

## Fix aplicado

### `g1rom_fs.py` — 3 cambios:

#### 1. `build_mpr_data_from_decrypted()` — Concatenación secuencial

**Antes:** Insertaba gaps de 32 MB entre mrom3→mrom4 y mrom6→mrom7 (288 MB).
**Después:** Concatena los 7 MROMs directamente en orden (224 MB).

#### 2. `write_mpr_data_to_decrypted()` — División secuencial

**Antes:** Usaba offsets con gaps para dividir el buffer.
**Después:** Divide el buffer en chunks de 32 MB secuenciales.

#### 3. `repack()` — Eliminación de la lógica `skip_gaps`

**Antes:** Al recalcular offsets de archivos, saltaba las regiones de gap con
`skip_gaps()`.
**Después:** Coloca archivos secuencialmente sin saltar gaps.

### `g1rom_filesystem.md` — Documentación actualizada

Se actualizó la tabla de mapeo de MROMs y la nota sobre gaps.

## Resultados post-fix

| Métrica | Antes | Después |
|---------|-------|---------|
| Buffer MPR | 288 MB (con gaps) | 224 MB (secuencial) |
| ADX que abren con vgmstream | 320/359 | **359/359** |
| Archivos extraídos correctos | ~888/1057 | **1057/1057** |
| Roundtrip (extract→repack→extract) | No verificado | **100% match** |

## Nota sobre el espacio de direcciones del hardware

El hardware del Atomiswave **sí** tiene gaps en su espacio de direcciones
(mrom4 está mapeado en 0x0A000000, no en 0x08000000). Estos gaps son
relevantes para la **encriptación/desencriptación** (el base_word_addr usa
las direcciones del hardware), pero **NO** para el filesystem G1ROM.

El controlador DMA del cartucho traduce transparentemente entre:
- Direcciones de hardware (con gaps) ← usadas para crypto
- Offsets lógicos secuenciales (sin gaps) ← usadas por el filesystem
