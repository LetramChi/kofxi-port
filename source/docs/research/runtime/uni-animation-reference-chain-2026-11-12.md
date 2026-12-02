# UNI — cadena de referencia acción → animación → sprite (12-nov-2026)

**Alcance.** Explicar, con offsets y ejemplos, cómo se encadena un input con
la animación y los sprites de un personaje: qué parte del `.UNI` referencia a
qué, y dónde están los huecos (por ejemplo, Tizoc 202 apunta a animaciones que
no existen en su archivo). Incluye el caso del **botón Start** de Adelheid
(`0x20`), que resultó ser una máscara de botón más, no un caso especial del
motor.

## 1. La cadena completa

```text
pad (dirección + botón)
  │
  ├─ tabla de comandos (Sec1) + cmndlist.cib  ──> actionID
  │     f1 = forma del motion (CIB)
  │     f5 = botón requerido (A/B/C/D/E/Start)
  │
  ├─ Sec5 (dispatch)   actionID -> (entry Sec4, type, slot)
  │     offset = 0x16 + actionID*4
  │
  ├─ Sec4 (scripts)    entry -> lista de animIDs (opcode 0xA001)
  │     offset table en Sec4+0; entrada = base + u16[2+entry*2]
  │
  ├─ Sec10 (animaciones)  animID -> frames/registros
  │     offset table en Sec10+0; cada registro tiene frame_id
  │
  ├─ Sec11 (descriptores de sprite)  frame_id -> TD
  │     offset table en Sec11+0; TD = header + bitmask + tile_refs
  │
  ├─ Sec22 (tiles)     tile_ref -> 32 bytes (8x8, 4bpp, orden Morton)
  │
  └─ .PAL (paleta)     índice de color -> RGBA
```

## 2. Dónde vive cada referencia

| Paso | Archivo/sección | Campo | Fórmula |
|---|---|---|---|
| Comando por personaje | `.UNI` Sec1 | registro de 22 B | `meta + 2 + i*22`; campo 0 = actionID, campo 1 = `f1` (CIB), campo 5 = `f5` (botón) |
| Forma del motion | `cmndlist.cib` | entrada CIB | `(f1+221)&0xFF` → `u16[CIB+2+idx*2]` |
| Dispatch de acción | `.UNI` Sec5 | `(entry, type, slot)` | `0x16 + actionID*4` |
| Script de acción | `.UNI` Sec4 | lista de `animID` | `base + u16[2+entry*2]`, opcode `0xA001` |
| Animación | `.UNI` Sec10 | registros/frames | `Sec10 + u32[4+animID*4]` |
| Sprite | `.UNI` Sec11 | TD (descriptor) | `Sec11 + u32[4+frame_id*4]` |
| Tiles | `.UNI` Sec22 | 8×8 4bpp | `tile_ref*32` |
| Color | `.PAL` | 16 colores ARGB1555 | índice de palette |

**Todo el recorrido de animación vive en el mismo `.UNI` del personaje**
(Sec1, Sec4, Sec5, Sec10, Sec11 y Sec22). Sólo son archivos aparte el
`cmndlist.cib` global (forma del motion) y el `.PAL` del personaje (colores).

Los `animID` de Sec4 y los `frame_id` de Sec10 son **locales al archivo del
personaje**: no hay una tabla global de animaciones. Por eso un `animID` que
falta en el Sec10 de un personaje no se puede resolver desde otro `.UNI`.

## 3. El botón: `f5` (metadata) + CIB (motion)

El patrón se reparte entre dos sitios:

- **CIB** = forma del motion (direcciones, esperas, secuencia).
- **`f5` del registro Sec1** = botón concreto (permite que el mismo motion
  tenga variantes LP/LK/HP/HK/E/Start).

Codificación de botón deducida (byte alto de `f5`):

| Bit | Botón | Evidencia |
|---:|---|---|
| `0x01` | A (LP) | Ash 184 `6+LP` (runtime limpio; `f5=0x0101`) |
| `0x02` | B (LK) | Tizoc 203 `QCFx2+LK` (`f5=0x0202`) |
| `0x04` | C (HP) | Tizoc 191 (`DP+HP` observado; `f5=0x0404`) |
| `0x08` | D (HK) | Tizoc 204 `QCFx2+HK` (`f5=0x0808`) |
| `0x10` | E | Ash 208 `QCFx2+E` (`f5=0x1010`) |
| `0x20` | **Start** | Adelheid 206 (`f5=0x2020`); Shion 235/236 |
| `0x05` | P (A+C) | Ash 206 (`f5=0x0505`; patrón 236236P) |
| `0x0A` | K (B+D) | Ash 207 `QCFx2+K` (`f5=0x0A0A`) |

Solo **tres** registros de todo el roster usan `0x20`: Adelheid 206 y Shion
235/236. Es el botón Start, tal como se observó en el juego; no hay una ruta
especial para él, es una máscara más.

## 4. Ejemplo: Tizoc 209 (super)

```text
acción 209
  Sec5 +0x35A  -> entry 134 (type 1, slot 67)
  Sec4 +0xD5E..0xD70 (entry 134) -> anims [180]
  anim 180: Sec10 +0x6B0A, 194 B, 8 frames
    frame 0: dur 1, frame_id 241, xflags 0x4011
      TD 241: Sec11 +0x2CD00, 16x16 units, 264 tile_refs
      Sec22 base +0x862E0, tiles de 32 B (refs 185, 83, 103, 64, ...)
```

La animación 180 es la que el motor carga al ejecutar la acción 209; el
`frame_id` 241 selecciona el descriptor de sprite y este, a su vez, los tiles
de Sec22. El `.PAL` del personaje (mismo índice de personaje) pone el color.

## 5. Ejemplo: Adelheid 206 (botón Start)

```text
acción 206  (metadata: f1=38 -> CIB[3], f5=0x2020 -> botón Start)
  Sec5 +0x34E  -> entry 131 (type 1, slot 67)
  Sec4 +0xE90..0xEC8 (entry 131) -> anims [175]
  anim 175: Sec10 +0x6160, 32 B, 1 frame
    frame 0: dur 3, frame_id 0, hitbox_mask 0xC
      TD 0: Sec11 +0x1D7AC, 10x16 units, 0 tile_refs
```

El TD 0 no tiene tiles: la animación es de **status/cajas** (máscara `0xC`,
slots 2 y 3 con cajas de 63×50 y 63×24), no un sprite nuevo. El botón Start
se usa como disparador; la animación visible puede venir del estado anterior
o de otra ranura. Es el único sitio del roster (junto con Shion) que usa
`0x20`.

## 6. Huecos: Tizoc 202

```text
acción 202
  Sec5 +0x33E -> entry 127
  Sec4 +0xCB2..0xCD4 -> anims [138, 139]
  anim 138: FALTA en Sec10
  anim 139: FALTA en Sec10
```

Tizoc 202 apunta a animaciones que **no están** en su Sec10. No es un fallo
del parser: la tabla de offsets de Sec10 no contiene 138/139. En el resto del
roster esas animaciones existen en la mayoría de los personajes, pero no en
todos: Elisabeth, Tizoc y Kasumi no tienen ninguna de las dos, y otros (Duck
King, Yuri, King, Kensou, Mary, Malin, Kula, Iori, Shingo) tienen sólo una.
Por tanto, o la acción 202 de Tizoc es datos muertos (nunca se dispara), o la
animación se carga desde otra parte que no es el Sec10 del personaje. Queda
como hueco explícito, no como animación perdida.

## 7. Qué falta / límites

- **Tizoc 202:** anims 138/139 ausentes; no se sabe si es dato muerto o ruta
  externa.
- **Tizoc 209/211:** la cadena de animación existe (180 y 187/188), pero el
  input natural sigue sin identificarse.
- **Start:** la máscara `0x20` está confirmada por Adelheid/Shion; falta
  reproducir la acción 206 en runtime para ver el efecto exacto.
- **Paleta:** el `.PAL` es un archivo aparte; el `.UNI` no lleva colores.
- **Sin Mac/Flycast.** No cierra R01.

## 8. Herramienta

`scripts/trace_uni_action.py` imprime la cadena completa para una o todas las
acciones de la tabla de comandos:

```bash
python3 scripts/trace_uni_action.py fs_extracted/0032_000E.UNI --action 209
python3 scripts/trace_uni_action.py fs_extracted/0074_0023.UNI --action 206
python3 scripts/trace_uni_action.py fs_extracted/0032_000E.UNI --all-actions
```

## 9. Evidencia

- Script: `scripts/trace_uni_action.py`.
- Tizoc: `fs_extracted/0032_000E.UNI` (Sec4 `+0x1120`, Sec5 `+0x21E0`,
  Sec10 `+0x2CE0`, Sec11 `+0x1BCA0`, Sec22 `+0x862E0`).
- Adelheid: `fs_extracted/0074_0023.UNI` (Sec4 `+0x11E0`, Sec5 `+0x24E0`,
  Sec10 `+0x3700`, Sec11 `+0x1CEE0`, Sec22 `+0x6D180`).
- Botón: metadata de `command-tables-static.json`; runtime `ash-6btn`
  (6+LP=184), `tiz-q2-*` (203/204/191), `ash-207-b`/`ash-208-i`
  (206/207/208).
- Tablas de comandos:
  [`r01-command-tables-207-210-2026-11-12.md`](r01-command-tables-207-210-2026-11-12.md).
- Sección 1 y CIB:
  [`uni-command-list-and-effect-banks-2026-11-12.md`](uni-command-list-and-effect-banks-2026-11-12.md).
