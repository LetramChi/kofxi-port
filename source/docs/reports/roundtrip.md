# Round-Trip Verification Test

## Descripción

`roundtrip_test.py` ejecuta un pipeline completo de ida y vuelta para verificar
que **toda la cadena** de herramientas produce resultados correctos:

```
ROM encriptado → desencriptar → G1ROM extract → repack → encriptar → comparar con original
```

## Qué verifica

| Paso | Descripción | Verificación |
|------|-------------|--------------|
| 1 | Cargar ROMs originales | CRC32 de los 8 archivos originales |
| 2 | Desencriptar ROMs | Genera archivos .dec |
| 3 | Construir buffer MPR | Concatena 7 MROMs desencriptados (288 MB) |
| 4 | Parsear G1ROM filesystem | Magic correcto, 1060 entradas, 1057 archivos |
| 5 | Extraer todos los archivos | 1057 archivos extraídos con prefijo de índice |
| 6 | Verificar extracción | Cada archivo extraído es byte-idéntico al original en el buffer MPR |
| 7 | Reempaquetar archivos | Reconstruir buffer MPR desde archivos extraídos, verificar contenido 1:1 |
| 8 | Dividir buffer MPR | Escribir de vuelta como archivos .dec individuales (7 × 32 MB) |
| 9 | Encriptar .dec → ROM | Re-encriptar con clave Atomiswave 0xD3 |
| 10 | Comparar vs originales | CRC32 + byte-identical para los 8 archivos ROM |
| 11 | Integridad post-repack | encrypt→decrypt round-trip de MROMs repackeados + verificar cada archivo del filesystem |

## Uso

```bash
cd kofxi/

# Ejecutar con ROMs en el directorio actual
python3 roundtrip_test.py

# Ejecutar con ROMs en otro directorio
python3 roundtrip_test.py --rom-dir /ruta/a/roms
```

## Requisitos

Los archivos ROM de KOFXI deben estar en el directorio especificado:

- `ax3201p01.fmem1` — EPR Flash (8 MB)
- `ax3201m01.mrom1` — MROM 1 (32 MB)
- `ax3202m01.mrom2` — MROM 2 (32 MB)
- `ax3203m01.mrom3` — MROM 3 (32 MB)
- `ax3204m01.mrom4` — MROM 4 (32 MB)
- `ax3205m01.mrom5` — MROM 5 (32 MB)
- `ax3206m01.mrom6` — MROM 6 (32 MB)
- `ax3207m01.mrom7` — MROM 7 (32 MB)

## Salida esperada

```
======================================================================
RESUMEN
======================================================================
  Passed:   38
  Failed:   0
  Warnings: 0
======================================================================

  RESULTADO: TODOS LOS TESTS PASARON
```

### Desglose de los 38 tests

- 8 × CRC32 de archivos originales
- 1 × G1ROM filesystem válido
- 1 × Extracción completada
- 1 × Archivos extraídos byte-idénticos (1057/1057)
- 2 × Repacked filesystem correcto (entry_count + archivos)
- 1 × Contenido de archivos repacked idéntico (1047/1047)
- 2 × EPR CRC32 + byte-identical
- 14 × MROM CRC32 + byte-identical (7 archivos × 2 checks)
- 7 × Repack encrypt→decrypt round-trip
- 1 × Archivos post-repack intactos (1047/1047)

## Archivos temporales

El test usa un directorio temporal (`/tmp/kofxi_roundtrip_*`) que se limpia
automáticamente al finalizar. El espacio temporal necesario es
aproximadamente **1.5 GB** (desencriptados + extraídos + re-encriptados).

## Pipeline completo

```
┌─────────────────────┐
│  ROMs originales    │  8 archivos encriptados (232 MB)
│  (encriptados)      │
└────────┬────────────┘
         │ decrypt (aw_crypto.py, key=0xD3)
         ▼
┌─────────────────────┐
│  Archivos .dec      │  8 archivos desencriptados (232 MB)
│  (desencriptados)   │
└────────┬────────────┘
         │ build_mpr_data_from_decrypted()
         ▼
┌─────────────────────┐
│  Buffer MPR         │  288 MB continuo (con gaps)
│  (concatenado)      │
└────────┬────────────┘
         │ parse_filesystem() + extract_all()
         ▼
┌─────────────────────┐
│  1057 archivos      │  .PAL, .UNI, .ADX, .lz, .pvr, etc.
│  (G1ROM filesystem) │  con prefijo de índice: 0003_0000.PAL
└────────┬────────────┘
         │ repack()           ← gap-aware (salta 0x06-0x08, 0x0E-0x10)
         ▼
┌─────────────────────┐
│  Buffer MPR         │  288 MB (offsets recalculados)
│  (reempaquetado)    │
└────────┬────────────┘
         │ write_mpr_data_to_decrypted()
         ▼
┌─────────────────────┐
│  Archivos .dec      │  7 × 32 MB
│  (reempaquetados)   │
└────────┬────────────┘
         │ encrypt (aw_crypto.py, key=0xD3)
         ▼
┌─────────────────────┐
│  ROMs re-encriptados│  ← se comparan con los originales
│  (encriptados)      │
└─────────────────────┘
```

## Nota sobre gaps en el espacio de direcciones

El espacio de direcciones MPR tiene dos gaps (regiones sin MROM mapeado):

- `0x06000000 - 0x07FFFFFF` (entre MROM3 y MROM4)
- `0x0E000000 - 0x0FFFFFFF` (entre MROM6 y MROM7)

La función `repack()` es **gap-aware**: al asignar nuevos offsets para los
archivos reempaquetados, salta automáticamente sobre estas regiones para
evitar colocar datos en áreas que no están respaldadas por ningún MROM.
