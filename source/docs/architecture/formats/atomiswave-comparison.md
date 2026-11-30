# Comparación de Formatos — KOF NeoWave vs KOF XI vs NGBC

## Resumen de ROMs Atomiswave

| | KOF NeoWave | KOF XI | NGBC |
|---|---|---|---|
| **Clave crypto** | `0x99` | `0xd3` | `0xa0` |
| **Board type** | Type 1 (IC) | Type 2 (MROM) | Type 2 (MROM) |
| **ROM total** | 104 MB | 320 MB | 320 MB |
| **MROMs** | 6 × 16 MB | 7 × 32 MB | 7 × 32 MB |
| **HW gaps** | Ninguno | 2 (@ 0x06/0x0C M) | 2 (@ 0x06/0x0C M) |
| **Archivos FS** | 194 | ~1,400+ | 1,199 |
| **Engine gráfico** | Manatee (INGS) | Custom SNK | Custom SNK |

## Mapeo de Formatos por Función

| Función | KOF NeoWave | KOF XI | NGBC |
|---------|-------------|--------|------|
| **Sprites de personaje** | `pXX.grc` (VQ) | `ps_XXX.lz` (LZSS+PVR) | `ps_XXX.lz` |
| **Datos de personaje** | Dentro del `.grc` | `.UNI` (separado) | `.uni` (separado) |
| **Paletas** | Dentro del `.grc` | `.PAL` / `.pvp` | `.pal` / `.pvp` |
| **Fondos de stage** | `bgXX.grc` (VQ) | `bg_*.lz` | `bg_*.lz` |
| **Portraits** | `pbXX.grc` (VQ+PVRT) | `.lz` + `.pvp` | `.lz` + `.pvp` |
| **Texturas standalone** | `.pvr` (PVRT) | `.pvr` (PVRT) | `.pvr` (PVRT) |
| **Paletas standalone** | `.pvp` (PVPL) | `.pvp` (PVPL) | `.pvp` (PVPL) |
| **Música BGM** | `.p04` (AICA ADPCM) | `.adx` (CRI ADX) | `.adx` (CRI ADX) |
| **Voces/SFX** | `.osb` (SOSB) | `.osb` (SOSB) | `.osb` (SOSB) |
| **Contenedor audio** | `.mlt` (SMLT) | `.mlt` (SMLT) | `.mlt` (SMLT) |
| **Sound driver** | `.drv` (SDRV Manatee) | `.drv` (SDRV Manatee) | `.drv` (SDRV Manatee) |
| **Mensajes/texto** | `.bin` (indices tile u16 LE) | `.mes` (custom) | `.mes` (custom) |
| **Pixel data crudo** | `.pvm` | — | — |
| **Modelos 3D** | — | — | `.nj` / `.njm` / `.njt` |
| **Secuencias** | — | — | `.seb` / `.ssb` / `.stb` |

## Compatibilidad de Herramientas

### Herramientas compartidas (los 3 juegos)

| Herramienta | NeoWave | KOF XI | NGBC |
|-------------|---------|--------|------|
| `aw_crypto.py` | ✅ (key=0x99) | ✅ (key=0xd3) | ✅ (key=0xa0) |
| `g1rom_fs.py` | ✅ | ✅ | ✅ |
| `unpack.py` | ✅ (`-g kofnw`) | ✅ (`-g kofxi`) | ✅ (`-g ngbc`) |

### Herramientas específicas de KOF XI / NGBC

| Herramienta | NeoWave | KOF XI | NGBC |
|-------------|---------|--------|------|
| `lz_tool.py` | ❌ (no usa LZSS) | ✅ | ✅ |
| `pal_uni_parser.py` | ❌ (no usa UNI) | ✅ | ✅ (por verificar) |
| `mes_tool.py` | ❌ (formato BIN distinto) | ✅ | ✅ (por verificar) |
| `sprite_viewer.py` | ❌ (formato VQ) | ✅ | ✅ (por verificar) |
| `uni_editor.py` | ❌ (no hay UNI) | ✅ | ✅ (por verificar) |

### Herramientas específicas de KOF NeoWave

| Herramienta | Formato | Estado | Resultado |
|-------------|---------|--------|-----------|
| `pvr_tool.py` | PVR/PVP -> PNG | ✅ Funcional | 3/3 PVR convertidos |
| `aica_tool.py` | P04/OSB/MLT -> WAV | ✅ Funcional | 3,062 WAVs extraidos |
| `grc_tool.py` | GRC scanner/extractor | ⚠️ Parcial | 107 clasificados, PVRT-directo sin renderizar |
| `kofnw_msg_tool.py` | BIN -> indices tile | ✅ Funcional | 103 mensajes extraidos |

> **Nota sobre `pvr_tool.py` y `aica_tool.py`:** Estas herramientas implementan
> formatos estándar de Dreamcast (PVRT/PVPL y AICA ADPCM) y podrían funcionar
> con archivos similares de KOFXI/NGBC (los `.pvr`, `.pvp` standalone y los
> bancos `.osb`/`.mlt` usan el mismo formato SOSB/SMLT).

## Evolución del Engine

```
KOF 2002 (Dreamcast)   ─── herencia directa ──→  KOF NeoWave (Atomiswave)
     │                                                  │
     │  Engine: INGS "Manatee"                          │  Engine: Manatee (mismo)
     │  Sprites: VQ nativo PowerVR                      │  Sprites: VQ nativo
     │  Audio: AICA ADPCM (.p04)                        │  Audio: AICA ADPCM (.p04)
     │                                                  │
     └─────── rediseño engine SNK ──────────────────────┘
                         │
                         ▼
              KOF XI / NGBC (Atomiswave)
                  │
                  │  Engine: Custom SNK
                  │  Sprites: LZSS + PVR (.lz)
                  │  Datos: UNI (separado)
                  │  Audio: CRI ADX (.adx) + SOSB (.osb)
                  │  Modelos 3D: Ninja (.nj) [solo NGBC]
```

### Observaciones

1. **KOF NeoWave es esencialmente KOF 2002 portado al Atomiswave**. Usa el
   mismo engine Manatee de INGS que el port de Dreamcast, con formatos VQ
   nativos del PowerVR y audio AICA directo.

2. **KOF XI y NGBC representan un rediseño completo** por parte de SNK. Aunque
   siguen usando el hardware Atomiswave (PowerVR CLX2 + AICA), implementaron
   su propio engine con:
   - Compresión LZSS software en lugar de VQ por hardware
   - Archivos UNI separados para datos de animación/hitboxes
   - Audio CRI ADX en vez de ADPCM crudo
   - Soporte para modelos 3D Ninja (NGBC usa fondos 3D)

3. **El sound driver Manatee es común a los tres juegos**, lo que indica que
   SNK mantuvo la capa de sonido de SEGA/INGS aunque rediseñó el engine gráfico.

4. **NGBC y KOF XI son muy similares en formato**. Las herramientas de este
   proyecto para KOF XI deberían funcionar con NGBC con mínimas modificaciones.
   NGBC añade formatos 3D (`.nj`, `.njm`, `.njt`) para fondos que no existen
   en KOF XI.
