# Herramientas ROM de Atomiswave

Desencriptar, analizar, extraer y volver a empaquetar las ROM de KOF XI, KOF NeoWave y NGBC.
Este contenido estaba en el README raíz hasta el 15-nov-2026; se movió sin cambios (salvo las rutas
relativas) para que el README sea una puerta de entrada corta. Volver al [README](../../README.md).

Herramientas para desencriptar, analizar y re-encriptar los archivos ROM de
juegos de pelea **Atomiswave** de SNK Playmore:

| Juego | Clave | Board | ROM | Archivos |
|-------|-------|-------|-----|----------|
| **KOF XI** | `0xD3` | Type 2 | 320 MB | ~1,400+ |
| **KOF NeoWave** | `0x99` | Type 1 | 104 MB | 194 |
| **NGBC** | `0xA0` | Type 2 | 320 MB | 1,199 |

## Requisitos

Estos requisitos corresponden a las herramientas ROM de esta sección. La
[webapp](../../webapp/README.md) requiere Python >=3.11 y dependencias propias;
el [runtime](../../recomp/README.md) tiene toolchain C/C++, SDL3/Vulkan y recursos locales.

- Python 3.7+
- Pillow (`pip install Pillow`) — solo para herramientas gráficas de NeoWave
- Sin otras dependencias externas (usa solo la librería estándar)

## Preparación

1. Coloca los archivos de ROM dentro de `roms/`:
   ```
   ax3201p01.fmem1   (8 MB)   - EPR flash (programa)
   ax3201m01.mrom1   (32 MB)  - Mask ROM 1
   ax3202m01.mrom2   (32 MB)  - Mask ROM 2
   ax3203m01.mrom3   (32 MB)  - Mask ROM 3
   ax3204m01.mrom4   (32 MB)  - Mask ROM 4
   ax3205m01.mrom5   (32 MB)  - Mask ROM 5
   ax3206m01.mrom6   (32 MB)  - Mask ROM 6
   ax3207m01.mrom7   (32 MB)  - Mask ROM 7
   ```

2. (Opcional) Extrae los archivos de `awbios.zip` si quieres analizar el BIOS.

## Uso

### Flujo rápido con Makefile (recomendado)
```bash
# Ver comandos disponibles
make help

# Flujo principal de modding
make unpack
# ... editar archivos en fs_extracted/ ...
make pack

# Si quieres hacer todo junto
make repack

# Limpiar carpetas generadas
make clean-intermediate   # repacked_dec, repacked_enc, decrypted_modified
make clean                # + decrypted, fs_extracted, encrypted, kofxi_mod.zip
make clean-all            # + __pycache__ y *.pyc
```

También puedes sobreescribir variables:
```bash
make unpack ROM_DIR=roms WORK_DIR=.
make pack ROM_DIR=roms ZIP=mi_kofxi_modificado.zip
```

### Ver información del ROM
```bash
python src/main.py info
```
Muestra el header Atomiswave (vendor, título, fecha, entry points),
el MPR offset, y la configuración de la clave de encriptación.

### Verificar integridad (CRC32)
```bash
python src/main.py verify
```

### Desencriptar
```bash
# Desencriptar todos los ROMs a ./decrypted/
python src/main.py decrypt

# Desencriptar a carpeta específica
python src/main.py decrypt -o /ruta/salida
```
Genera archivos `.dec` (ej: `ax3201p01.fmem1.dec`) con los datos desencriptados.

### Re-encriptar
```bash
# Después de modificar los archivos .dec:
python src/main.py encrypt

# Especificar directorios
python src/main.py encrypt -i ./decrypted -o ./encrypted
```
Los archivos resultantes tendrán los mismos nombres que los originales.
El CRC32 se verificará automáticamente (será diferente si modificaste datos).

### Hex dump
```bash
# Ver los primeros 256 bytes desencriptados
python src/main.py dump 0x0

# Ver 512 bytes a partir de offset 0x1000, desencriptados
python src/main.py dump 0x1000 0x200

# Ver datos sin desencriptar (raw)
python src/main.py dump 0x0 0x100 --raw
```

### Filesystem MPR
```bash
# Listar los primeros 16 records del filesystem
python src/main.py mpr

# Listar más records
python src/main.py mpr -n 32
```

### Tests
```bash
python src/main.py test
```
Verifica que el motor de encriptación/desencriptación funciona correctamente
con tests de round-trip.

## Estructura del Proyecto

```
kofxi/
├── src/
│   ├── main.py          # CLI avanzado (comandos individuales)
│   ├── unpack.py        # Desempacar/empacar completo (workflow principal)
│   ├── kofxi_tool.py    # Lógica de manejo del ROM de KOFXI
│   ├── kofnw_tool.py    # Lógica de manejo del ROM de KOF NeoWave
│   ├── ngbc_tool.py     # Lógica de manejo del ROM de NGBC
│   ├── aw_crypto.py     # Motor de encriptación/desencriptación Atomiswave
│   ├── g1rom_fs.py      # Parser/extractor/repacker del filesystem G1ROM
│   ├── lz_tool.py       # Compresor/descompresor LZSS (KOFXI/NGBC)
│   ├── mes_tool.py      # Editor de archivos .mes (KOFXI/NGBC)
│   ├── pal_uni_parser.py# Parser PAL/UNI (KOFXI/NGBC)
│   ├── uni_editor.py    # Editor de archivos UNI (KOFXI/NGBC)
│   ├── exe_editor.py    # Editor del ejecutable
│   ├── sprite_viewer.py # Visor PAL/UNI (KOFXI/NGBC)
│   ├── pvr_tool.py      # Conversor PVR/PVP -> PNG (NeoWave)
│   ├── aica_tool.py     # Conversor audio AICA ADPCM (NeoWave)
│   ├── grc_tool.py      # Scanner/extractor GRC (NeoWave)
│   └── kofnw_msg_tool.py# Extractor mensajes BIN (NeoWave)
├── roms/                # ROMs crudos (fmem1/mrom/bios/zip)
├── scripts/             # Utilidades agrupadas por función
├── docs/                # Arquitectura, investigación, planes y guías
├── lua/                 # Scripts Lua para hitbox viewer
├── decrypted/           # (generado) Archivos .dec desencriptados
├── fs_extracted/        # (generado) Archivos del filesystem G1ROM
├── repacked_dec/        # (generado) Archivos .dec reempaquetados
├── repacked_enc/        # (generado) Archivos ROM re-encriptados
└── README.md            # Este archivo
```

## Detalles Técnicos

### Encriptación Atomiswave

- **Clave KOFXI**: `0xD3`
  - Bits 6-7 = 3 → Permutation table 3
  - Bits 4-5 = 1 → S-box set 1
  - Bits 0-3 = 3 → XOR value 0x4BE3

- **Clave KOF NeoWave**: `0x99`
- **Clave NGBC**: `0xA0`

- La encriptación es **dependiente de la dirección**: la misma palabra encriptada
  en diferentes posiciones produce diferentes resultados al desencriptar.

- Solo los **16 bits bajos** de la dirección afectan el cifrado, por lo que
  el patrón se repite cada 128 KB (65536 palabras de 16 bits).

- Todos los archivos ROM de KOFXI comienzan en offsets alineados a 128 KB,
  por lo que el patrón de encriptación es el mismo para todos los archivos.

### Layout de Memoria

```
Offset          Archivo          Tamaño   Descripción
0x00000000      fmem1            8 MB     Código del programa (EPR)
0x02000000      mrom1            32 MB    Datos (MPR)
0x04000000      mrom2            32 MB    Datos
0x06000000      mrom3            32 MB    Datos
0x0A000000      mrom4            32 MB    Datos
0x0C000000      mrom5            32 MB    Datos
0x0E000000      mrom6            32 MB    Datos
0x12000000      mrom7            32 MB    Datos
```

### Rendimiento

La desencriptación se realiza en Python puro. Tiempos aproximados:

| Archivo | Tamaño | Tiempo aprox. |
|---------|--------|---------------|
| fmem1   | 8 MB   | ~20-30 seg    |
| mrom*   | 32 MB  | ~1-2 min c/u  |
| Total   | 232 MB | ~10-15 min    |

Para mejor rendimiento, usa **PyPy** en vez de CPython:
```bash
pypy3 src/main.py decrypt
```

## Flujo de Trabajo para Modding

Este es el flujo principal para modificar archivos del juego y probarlos
en un emulador:

```bash
# 1. Desempacar todo (decrypt + extraer filesystem G1ROM)
python3 src/unpack.py

# 2. Modificar los archivos que quieras en fs_extracted/
#    Los archivos tienen prefijo de índice para mantener el orden:
#      0003_0000.PAL  →  paleta del personaje 0
#      0004_0000.UNI  →  sprites del personaje 0
#      0143_BGM_00.ADX →  música
#    El manifiesto fs_extracted/_manifest.txt muestra el mapeo completo.

# 3. Empacar todo (repack + encrypt + crear ZIP)
python3 src/unpack.py pack

# 4. El archivo kofxi_mod.zip está listo para probar en Flycast
#    Copia kofxi_mod.zip a tu carpeta de ROMs del emulador
```

### Opciones adicionales

```bash
# Empacar con nombre de ZIP personalizado
python3 src/unpack.py pack -o mi_kofxi_modificado.zip

# Usar directorios distintos
python3 src/unpack.py -d /ruta/roms -w /ruta/trabajo
python3 src/unpack.py pack -d /ruta/roms -w /ruta/trabajo -o output.zip
```

### Modificar `fmem1.dec` (código del programa)

Si quieres cambiar el binario del programa (`ax3201p01.fmem1`), el archivo que
debes editar es:

```bash
decrypted/ax3201p01.fmem1.dec
```

Luego ejecuta el empaquetado normal:

```bash
python3 src/unpack.py pack -o mi_kofxi_modificado.zip
```

Notas importantes:

- `fmem1.dec` **no** pasa por el filesystem G1ROM (`fs_extracted/`).
- Durante `pack`, `unpack.py` copia `decrypted/ax3201p01.fmem1.dec` a
  `repacked_dec/ax3201p01.fmem1.dec` y desde ahí lo encripta para el ZIP.
- Evita editar `repacked_dec/ax3201p01.fmem1.dec` manualmente como fuente
  principal, porque se vuelve a generar en cada corrida de `pack`.

### Diagrama del pipeline

```
roms/kofxi.zip (original)
  │
  ├── ax3201p01.fmem1     (EPR flash, 8 MB)
  ├── ax3201m01.mrom1     (mask ROM, 32 MB)
  ├── ...                  ×7 MROMs
  │
  │  python3 src/unpack.py
  │  ═══════════════════
  │
  ▼
decrypted/
  ├── ax3201p01.fmem1.dec
  ├── ax3201m01.mrom1.dec
  ├── ...
  │
  ▼
fs_extracted/                    ← MODIFICA ARCHIVOS AQUÍ
  ├── _manifest.txt
  ├── 0003_0000.PAL
  ├── 0004_0000.UNI
  ├── 0005_0001.PAL
  ├── ...                       (1057 archivos)
  │
  │  python3 src/unpack.py pack
  │  ═══════════════════════
  │
  ▼
kofxi_mod.zip                   ← LISTO PARA EMULADOR
  ├── ax3201p01.fmem1
  ├── ax3201m01.mrom1
  ├── ...
```

## Flujo de Trabajo Avanzado (comandos individuales)

Si necesitas más control sobre cada paso, puedes usar `src/main.py` directamente:

```
1. Extraer kofxi.zip    →  archivos .fmem1 / .mrom*
2. python src/main.py info  →  ver header y metadata
3. python src/main.py decrypt  →  generar archivos .dec
4. Analizar .dec con hex editor / herramientas RE
5. Modificar archivos .dec según sea necesario
6. python src/main.py encrypt  →  generar ROMs encriptados
7. Empaquetar en .zip para probar en Flycast
```

### Comandos del filesystem G1ROM

```bash
# Listar todos los archivos del filesystem
python3 src/main.py fs-list

# Filtrar por extensión
python3 src/main.py fs-list --ext PAL

# Extraer archivos del filesystem
python3 src/main.py fs-extract

# Reempaquetar archivos modificados
python3 src/main.py fs-repack
```

### Verificación 1:1

```bash
# Ejecutar test round-trip completo (38 verificaciones)
python3 scripts/roundtrip_test.py
```

Ver [la documentación del round-trip](../../docs/reports/roundtrip.md) para detalles.

## Soporte Multi-Juego

### Desempacar otros juegos Atomiswave

```bash
# KOF NeoWave
python src/unpack.py -g kofnw

# NGBC
python src/unpack.py -g ngbc
```

Los archivos se extraen a `work_kofnw/fs_extracted/` y `work_ngbc/fs_extracted/`
respectivamente.

### Herramientas de KOF NeoWave

KOFNW usa el engine INGS "Manatee" (heredado de KOF 2002 Dreamcast), con formatos
distintos a KOFXI/NGBC. Se incluyen herramientas específicas:

#### Conversión de texturas PVR/PVP
```bash
python src/pvr_tool.py convert <archivo.pvr> [-p paleta.pvp] [-o salida.png]
python src/pvr_tool.py batch <directorio> [-o dir_salida]
```

#### Conversión de audio AICA ADPCM
```bash
python src/aica_tool.py p04-to-wav <archivo.p04> [-r 22050]
python src/aica_tool.py osb-extract <archivo.osb> [-o dir_salida]
python src/aica_tool.py mlt-extract <archivo.mlt> [-o dir_salida]
python src/aica_tool.py batch <directorio> [-o dir_salida]
```

#### Análisis de contenedores GRC
```bash
python src/grc_tool.py scan <directorio>
python src/grc_tool.py info <archivo.grc>
python src/grc_tool.py extract <archivo.grc> [-o dir_salida]
```

#### Extracción de mensajes BIN
```bash
python src/kofnw_msg_tool.py extract <archivo.bin> [-o salida.json]
python src/kofnw_msg_tool.py batch <directorio> [-o dir_salida]
```

### Documentación

- [docs/research/kofnw/file-formats.md](../../docs/research/kofnw/file-formats.md) — Análisis detallado de los 11 formatos de archivo
- [docs/architecture/formats/atomiswave-comparison.md](../../docs/architecture/formats/atomiswave-comparison.md) — Comparación de formatos entre los 3 juegos
