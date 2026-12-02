# Inventario de Runtime (Flycast) — Fase 0 del plan de estudio

> Índice único de lo que ya existe para capturar/analizar la RAM de KOF XI en
> Flycast, en ambos repos. Objetivo: no reinventar y saber con qué arrancar.
> Ver el plan completo en `plan_estudio_flycast.md`.

## 1. Herramientas de captura (en `kof-combo-hitboxes/tools/`)

| Herramienta | Qué hace | Estado |
|-------------|----------|--------|
| `analysis_utils.py` | Funciones base: `find_flycast_pid`, `find_ram_base` (escaneo `MUTEKI`), `dump_full_ram`, `resolve_player_offset`, `extract_player_fields`, `extract_hitboxes`. Define `PLAYER_OFFSETS`. | ✅ funciona |
| `ram_watch.py` | CLI: `snap` / `watch` / `compare` / `lztrack` / **`anim`** (captura frame-by-frame → `anim_log.ndjson`). | ✅ funciona |
| `flycast_ram_dumper.py` | Dump de 16 MB de RAM (completo o regiones clave). | ✅ funciona |
| `kof-hitboxes.exe` | Overlay en vivo + logger NDJSON (tecla **F9**). | ✅ funciona |

**Acceso a memoria** (resuelto, `docs/flycast_findings.md`): SH-4
`0x8Cxxxxxx → &0x1FFFFFFF → −0x0C000000 → +RAMbase`. Player struct ~0x584 B vía
cadena `team.entries[point] → entry.data → −0x614`.

## 2. Campos del player struct que ya se leen (`PLAYER_OFFSETS`)

`position, velocity, facing(+0x8C), actionID(+0xEC), actionSignal(+0xF2),
animDataPtr(+0x200), actionCategory(+0x204), charBankSelector(+0x226),
animFrameIndex(+0x2A4), spriteOffsetX(+0x2A8), spriteOffsetY(+0x2AA),
animPropertyA/B(+0x2B2/3), hitboxesActive(+0x39E), stunTimer(+0x582)` + 7 hitboxes
de 10 B en +0x314.

**Correcciones necesarias** (verificadas en `uni_ram_analysis.md` / modelo de
animación, pendientes de aplicar en el toolset):
- `animFrameIndex` es **u16** (10 bits útiles: el decoder escribe
  `word & 0x3FF` en `slot+8`, `uni.c:4007`), no u8 → con u8 se truncan los
  frame_id > 255 (varios personajes llegan a ~513). Los bits 10–11 del `u16` del
  registro **no** son parte del id: son flags y van a `slot+0x15`
  ([nota](../animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md)).
- `actionID` es **u16** (hay acciones > 255).
- `animDataPtr` es **u32** (puntero SH-4 completo), no u16.

## 3. Capturas existentes (datos ya en disco)

| Captura | Contenido | Ubicación |
|---------|-----------|-----------|
| `anim_20260408_192027/anim_log.ndjson` | 300 frames de **Oswald**, 24 acciones, **67 frame_id únicos** (0-242) con action/animFrame/**spriteOffsetX/Y**/hitboxes | `memorysnapshots/sessions/` |
| `framecap_20260408_201428` | 4800 frames, RAM completa + deltas (Ash/Oswald/Shen). Usado para verificar el modelo 142/142 | `memorysnapshots/sessions/` |
| `framecap_20260408_1952*` (×3) | framecaps cortos | idem |
| `lztrack_20260408_192114` | 122 descompresiones LZ rastreadas | idem |
| `snapshots/*.bin` | RAM de 16 MB en estados (título, char select, loading…) | `memorysnapshots/snapshots/` |
| `kof_xi_hitboxes_*.ndjson` (PS2, PCSX2) | 6007 frames de hitboxes; usados para el layout de hitbox | `rom_samples/` y repo hermano |
| `kof_xi_memlog_*.ndjson` (PS2) | memlogs v1/v2 | repo hermano |

> **Nota:** los "savestates" del repo son **RAM snapshots** (`.bin` 16 MB por
> `ReadProcessMemory`), no savestates nativos de Flycast (`.state`).

## 4. Qué resolvió cada captura (estado de los eslabones)

| Eslabón | Estado | Fuente |
|---------|--------|--------|
| Acceso a memoria Flycast | ✅ resuelto | flycast_findings |
| Cadena actionID→Sec5→Sec4→animID→frames | ✅ histórico 142/142; no reproducible localmente sin el framecap | framecap_201428; falta en este checkout |
| Layout de hitbox (6B↔10B runtime) | ✅ | NDJSON PS2 |
| Sec19 (categorías), Sec5 (dispatch) | ✅ | framecap |
| **A — spriteOffsetX/Y (anclaje sprite)** | 🔬 en curso | anim_log (insuficiente, ver §5) |
| B — frame timer (Gap B2) | ❌ pendiente | requiere captura |
| C — input buffer | ❌ pendiente | requiere captura |
| D — cues Sec18, E — opcodes Sec4, F — slots | ⏳ parcial | requiere captura dirigida |

## 5. Hallazgo del objetivo A (anclaje de sprites)

Con el `anim_log` existente (67 frame_id de Oswald) se descartó que
`spriteOffsetX/Y` sea: (a) un campo simple del header del TileDescriptor (Sec11,
LE); (b) derivable de `width_units/height_units` (los ataques con sprites
asimétricos rompen la relación `offY ≈ -hu*8`). Es un **dato por-sprite**
almacenado en una ubicación aún no localizada.

→ **Conclusión:** 67 frame_id de 1 personaje no bastan. Hay que **capturar más
cobertura** (el moveset completo → ~250 frame_id) para correlacionar de forma
concluyente o confirmar que es el bounding box del sprite compuesto. Esto es el
arranque natural de la captura real (ver `plan_estudio_flycast.md` §3 y el
script `scripts/capture_flycast_v3.py`).
