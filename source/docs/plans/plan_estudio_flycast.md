# Plan: Estudio Profundo de KOF XI en Runtime (Flycast / Atomiswave)

> Objetivo: usar el juego **corriendo en Flycast** como fuente de verdad para
> cerrar los "eslabones perdidos" del formato UNI, construir un **mapa de
> memoria runtime exhaustivo**, y alimentar con datos verificados el modelo de
> animaciones (`formato_UNI_animaciones.md`), el viewer y la futura DB SQL
> (`plan_refactor_webapp.md`).
>
> Este es un **plan**; no se implementa nada aún. Se apoya en lo ya construido
> en el repo hermano `kof-combo-hitboxes` (laboratorio de runtime) — no se
> reinventa: se extiende y se dirige a preguntas concretas.

---

## 0. Los dos repos y su rol

| Repo | Rol | Contenido clave |
|------|-----|-----------------|
| **`kof-combo-hitboxes`** | **Laboratorio de runtime** | `kof-hitboxes.exe` (overlay + logger F9 NDJSON), `tools/` (15 scripts: `flycast_ram_dumper.py`, `ram_watch.py`, `analyze_framecap*.py`, `memory_analyzer.py`, `uni_ram_correlate.py`…), `lua/game/flycast/kof_xi/` (módulo Atomiswave verificado), `docs/` (flycast_findings, framecap_full_analysis, uni_ram_mapping…), `aw_data/` (snapshots, sessions, NDJSON). |
| **`kofxi_aw_modding`** | **Datos + web app** | parsers (`src/`), modelo de animaciones verificado (`docs/architecture/formats/uni-animations.md`), viewer v2 (`/anims`), plan de DB SQL. |

> **Nota sobre "savestates":** lo que hay en el repo NO son savestates nativos
> de Flycast (`.state`), sino **RAM snapshots** de 16 MB capturados por
> `ReadProcessMemory` (`memorysnapshots/snapshots/*.bin`,
> `aw_data/snapshots/*.bin`) y **framecaps** (RAM + deltas por frame). El plan
> propone (Fase 1) añadir **savestates nativos de Flycast** para reproducibilidad
> determinista: poder volver al frame exacto y recapturar.

---

## 1. Acceso a memoria de Flycast — YA RESUELTO (base del estudio)

De `kof-combo-hitboxes/docs/flycast_findings.md`, verificado:

- **Detección**: `flycast.exe`, RAM base hallada por escaneo del patrón `MUTEKI`.
- **Traducción de direcciones**: `SH-4 0x8Cxxxxxx → &0x1FFFFFFF → −0x0C000000 → +RAMbase`.
- **EPR→RAM**: `RAM_offset = EPR_offset + 0xFF00` (código del juego en `0x10000`).
- **Structs verificados** (idénticos a PS2 salvo donde se indica):
  - `camera` (8 B) @ `0x27CAA8`; `team` (0x1F8 B) @ `0x27CB50`/`0x27CD48`.
  - `player` (~0x584 B); `hitbox` (10 B ×7 @ +0x314); `playerExtra` (0x20 B,
    charID en +0x001).
  - Acceso a player: **cadena de indirección** `team.entries[point] →
    entry.data → −0x614` (no hay `playerTable` plano como en PS2).
- **Campos del player ya mapeados**: `actionID +0xEC`, `animFrameIndex +0x2A4`
  (u16), `actionCategory +0x204`, `animDataPtr +0x200`, `spriteOffsetX/Y
  +0x2A8/+0x2AA`, `hitboxes +0x314`, `hitboxesActive +0x39E`,
  `charBankSelector +0x226`, `+0x3F8/+0x3FC` (punteros a Sec4), `+0x208/+0x250`
  (punteros a Sec18).

**Conclusión**: la infraestructura de captura existe y funciona. El estudio se
centra en **qué capturar y cómo correlacionarlo**, no en cómo leer la RAM.

---

## 2. Eslabones perdidos (objetivos priorizados)

Cada incógnita, dónde se observa en runtime y el método para resolverla.
(Estado de partida: el modelo `formato_UNI_animaciones.md` ya resolvió la cadena
actionID→Sec5→Sec4→animID→frames y los hitboxes; estos son los pendientes.)

| # | Incógnita | Señal runtime | Método | Entregable |
|---|-----------|---------------|--------|------------|
| **A** | **spriteOffsetX/Y** (anclaje exacto del sprite) | `+0x2A8/+0x2AA` cambian por frame | Capturar (char, frame_id) → (offX, offY) en un framecap que cubra todas las animaciones; buscar esa tabla en el UNI (candidatos: Sec18 sub-tabla 1, Sec14/16, Sec11 TD header) | Tabla `frame_id → (offX,offY)` y su fuente en el archivo → **render pixel-perfect** en el viewer (cierra Fase 2 del viewer) |
| **B** | **Frame timer** (contador que decrementa la duración) | No hallado en capturas previas | Capturar el **Gap B2** (`+0x18D..+0x1C1`, 53 B) que NO se incluyó en memlog v2; diff por-tick | Offset del frame timer → simulación de timing exacta |
| **C** | **Input buffer** | `team_block` resultó estático | Diff de RAM con inputs controlados (TAS); buscar bytes que cambian SOLO al presionar botones; revisar `playerExtra +0x150` y zona IOP | Ubicación del buffer de input → decodificar comandos (motiones 236, etc.) |
| **D** | **Sec18 "cues"** (sub-tabla 6) | `+0x208` recorre registros 0xFF-delimitados durante la acción | Trazar el cursor `+0x208` por frame contra el contenido de Sec18; correlacionar con eventos audibles/visuales | Semántica de los cues (¿SFX/voz/efectos?) |
| **E** | **Opcodes de Sec4** (`0xA01A/0xA01C/0xA02C` y args de `0xA029/0xA028/0xA05C`) | El cursor `+0x3FC` avanza por el script | Correlación opcode↔Δstruct: pausar antes/después de cada opcode y diffear el player struct | Tabla de opcodes decodificada → ejecutar scripts de move en el simulador |
| **F** | **Asignación de slots de hitbox** (registro → 7 slots runtime) | `hitboxes[7] +0x314` vs cajas del registro | Comparar cajas del registro UNI con los 7 slots en runtime frame a frame | Regla de slot-assignment → reconstrucción exacta de cajas activas (mejora el toggle "Heredadas") |
| **G** | **charBankSelector** (`+0x226`) | Cambia en supers/power-ups (Ash 0→20) | Capturar durante supers; ver si indexa la tabla del descriptor (+0x14..+0x64) para sprites alternativos | Significado del banco → sprites de super correctos |
| **H** | **Secciones 1, 3, 17** | Indexadas por frame_id global (sospecha) | Correlación: ¿`Sec1[frame_id]` o `Sec17[frame_id]` cambia con algún campo runtime? | Decodificación de esas secciones |
| **I** | **Registros compactos de 8 B** (flips) | frame que solo cambia sprite | Confirmar contra runtime que esos frames cambian solo `frame_id`/flip | Render de variantes espejadas |

Prioridad sugerida: **A → F → B → E → D** (A y F mejoran directamente el viewer;
B/E/D desbloquean simulación e inputs).

---

## 3. Metodología de captura (mejoras sobre lo existente)

### 3.1 Reproducibilidad: savestates + replay de inputs
- Crear un **set de savestates nativos de Flycast** etiquetados (training mode,
  P1=Ash/Oswald/Shen, dummy quieto), uno por situación base, versionados en
  `aw_data/savestates/`.
- Usar **replay de inputs determinista** (Flycast soporta grabación de inputs):
  grabar una secuencia que ejecute el **moveset completo** de un personaje, de
  modo que cada corrida sea idéntica y sincronizable con la captura.

### 3.2 Logger v3 (extender `frame_capture.lua` / `ram_watch.py anim`)
Campos nuevos a registrar por frame, además de los actuales (action, animFrame,
hitboxes, pos):
- **Gap B2** (`+0x18D`, 53 B) — candidato a frame timer (objetivo B).
- Punteros `+0x200/+0x208/+0x250/+0x3F8/+0x3FC` (cursores Sec4/Sec18/Sec19).
- `charBankSelector +0x226`, `actionSignal +0x0F2`, `spriteOffsetX/Y`.
- Bytes crudos de los 7 slots de hitbox (`+0x314`, 70 B) para objetivo F.

### 3.3 Framecap dirigido + diffing por campo
- Reusar el **framecap con deltas** (RAM completa por frame) ya probado
  (`framecap_20260408_201428`), pero con **una corrida por personaje** que
  cubra todo su moveset (vía 3.1).
- Herramienta de **diff por campo**: dado el framecap + el set de offsets
  conocidos, emitir una serie temporal por campo y detectar correlaciones
  (qué cambia junto con qué).

### 3.4 Cobertura sistemática del moveset
Matriz a capturar por personaje (mínimo Ash/Oswald/Shen, luego los 40):
idle, walk f/b, crouch, jumps (up/fwd/back/small), normales (5A-D, 2A-D,
j.A-D, cercanos/lejanos), command normals, specials A/B/C/D + EX, supers
(236236P/K/E…), tag, throw, guard, hitstun, KO. Cada uno con su actionID
anotado → completa la tabla de `move_names` del plan SQL.

---

## 4. Herramientas a extender / construir (en `kof-combo-hitboxes/tools`)

| Herramienta | Estado | Acción |
|-------------|--------|--------|
| `flycast_ram_dumper.py` | existe | reutilizar tal cual |
| `ram_watch.py anim` | existe | **extender** con los campos de §3.2 (logger v3) |
| `analyze_framecap_full.py` | existe | **extender** con diff-por-campo (§3.3) y export a JSON tabular |
| `uni_ram_correlate.py` | existe | base para correlaciones A/H |
| `field_differ.py` | **nuevo** | serie temporal por offset + matriz de correlación entre campos |
| `opcode_correlator.py` | **nuevo** | objetivo E: Δstruct alrededor de cada opcode de Sec4 |
| `slot_mapper.py` | **nuevo** | objetivo F: registro UNI ↔ 7 slots runtime |
| `moveset_capture.md` | **nuevo** | guion de inputs/replay por personaje (§3.4) |

Todas en Python stdlib (consistente con el toolset actual).

---

## 5. Análisis estático del ejecutable SH-4 (Ghidra) — confirmación desde el código

La correlación runtime prueba *qué* hace el juego; el desensamblado prueba
*por qué*. Para los eslabones difíciles (E, B, C) conviene leer el código:

- Cargar `rom_samples/ejecutable/ax3201p01.fmem1.dec_original` en **Ghidra**
  (SH-4, big-endian) — el dcdis lineal ya hecho (`docs/architecture/executable/disassembly.md`)
  es solo punto de partida.
- Rastrear las funciones que **leen Sec4/Sec5/Sec10/Sec19** (buscar accesos a
  los punteros del descriptor de personaje y a `animFrameIndex`).
- Identificar el **intérprete de opcodes 0xA0xx** (objetivo E) y el **avance del
  frame timer** (objetivo B) directamente en el código.
- Cross-ref de `spriteOffsetX/Y` (objetivo A): qué función los escribe y de
  dónde leen.

Entregable: anotaciones de funciones clave → `docs/disasm_animation_engine.md`.

---

## 6. Plan por fases

| Fase | Entregable | Depende de |
|------|-----------|-----------|
| **0** | Consolidar inventario: índice único de todas las capturas/tools/docs de runtime (qué hay, dónde, qué resolvió) | — |
| **1** | Set de savestates + replay de inputs deterministas (training, Ash/Oswald/Shen) | 0 |
| **2** | Logger v3 (campos §3.2) + framecap del moveset completo de 1 personaje | 1 |
| **3** | `field_differ.py` + resolver **A** (spriteOffsetX/Y) y **F** (slots) → mejora directa del viewer | 2 |
| **4** | Resolver **B** (frame timer, Gap B2) y **D** (cues Sec18) | 2 |
| **5** | `opcode_correlator.py` + resolver **E** (opcodes Sec4) | 2 |
| **6** | Ghidra: anotar motor de animación + confirmar B/E/C desde el código | 2 |
| **7** | Resolver **C** (input buffer) con TAS + write-diffing | 1,6 |
| **8** | Captura sistemática del moveset de los 40 personajes → poblar `move_names` y `v_action_framedata` de la DB SQL | 3-5 |
| **9** | Consolidar hallazgos en `formato_UNI_animaciones.md` y `uni_ram_analysis.md`; cerrar pendientes | 3-7 |

Las fases 3-5 son independientes entre sí (paralelizables tras la Fase 2).

---

## 7. Integración con el resto del proyecto

- **Modelo UNI** (`formato_UNI_animaciones.md`): cada eslabón resuelto se
  documenta ahí; los §9 "pendientes" se van cerrando.
- **Viewer v2**: A (anclaje) y F (slots) eliminan las limitaciones conocidas
  (Fase 2 del `plan_viewer_animaciones_v2.md`).
- **DB SQL** (`plan_refactor_webapp.md`): la captura del moveset (§3.4, Fase 8)
  llena `move_names` (nombres/inputs) y valida `v_action_framedata`
  (startup/active/recovery) contra el runtime real. El framecap sirve de
  **golden data** para `test_parity.py`.
- **Simulación 2D**: E (opcodes) y B (timing) permiten reproducir scripts de
  move completos en el playground, no solo secuencias de frames.

---

## 8. Consolidación de datos entre repos (deuda a ordenar)

Hoy hay **duplicación** entre `kof-combo-hitboxes/aw_data/` y `kofxi_aw_modding/`
(docs `analisis_UNI.md`, `sessions/`, `snapshots/`, NDJSON repetidos). Propuesta:

- **`kof-combo-hitboxes`** = fuente única de **captura de runtime** (overlay,
  tools, savestates, NDJSON/framecaps crudos).
- **`kofxi_aw_modding`** = fuente única de **modelo/datos derivados** (parsers,
  modelo verificado, viewer, DB).
- Establecer un **flujo claro**: runtime lab captura → exporta a un formato
  estable → el repo de datos consume. Evitar copiar docs entre ambos; enlazar.
- (Opcional) referenciar `kof-combo-hitboxes` como submódulo o documentar la
  relación en ambos README.

---

## 9. Riesgos y mitigaciones

- **Direcciones dinámicas de Flycast**: la RAM base cambia por ejecución → el
  toolset ya usa escaneo de patrones (`MUTEKI`); mantenerlo.
- **No determinismo**: sin savestates/replay, dos corridas difieren → Fase 1 lo
  resuelve.
- **Volumen de datos**: los framecaps son ~1.3 GB → capturar dirigido (moveset
  guionizado), no "todo siempre"; guardar deltas, no RAM completa por frame.
- **Ghidra (curva alta)**: usarlo solo para los eslabones que la correlación no
  cierre (B/E/C), no para todo.
- **Dependencia del emulador**: Flycast Dojo específico; documentar versión y
  config usada para reproducibilidad.

---

## 10. Primer paso concreto (cuando se apruebe)

Fase 0 + arranque de Fase 1: **inventariar** todas las capturas/tools de runtime
de ambos repos en un índice único (`docs/research/runtime/runtime-inventory.md`) y **crear el
primer savestate determinista** (training, Ash vs dummy, idle) como ancla
reproducible. A partir de ahí, logger v3 y el primer framecap dirigido.

---

## 11. ARRANQUE EJECUTADO (junio 2026)

**Fase 0 — hecha:** inventario en `docs/research/runtime/runtime-inventory.md`. Verificado que el
toolset hermano (`analysis_utils`, `ram_watch anim`, `flycast_ram_dumper`)
funciona y que `spriteOffsetX/Y` ya se capturan.

**Objetivo A (anclaje de sprites) — análisis con datos existentes (sin
emulador):** `scripts/correlate_sprite_offset.py` sobre el `anim_log` de Oswald
(67 frame_id). Resultado: `spriteOffsetX/Y` **NO** es un campo simple del header
del TileDescriptor (Sec11, LE) ni se deriva de `width/height_units` (los ataques
con sprites asimétricos rompen `offY ≈ -hu*8`). Es un dato por-sprite en una
ubicación aún no localizada. **67 frame_id de 1 personaje no bastan.**

**Capturador listo:** `scripts/capture_flycast_v3.py` — reusa el toolset hermano
con offsets corregidos (frame_id **u16** `&0xFFF`, actionID **u16**, animDataPtr
**u32**, charBank, spriteOffsetX/Y, y el **Gap B2** +0x18D para el objetivo B).
Verificado que importa y conecta (falla limpio sin Flycast).

**Lo que sigue (requiere el emulador, el usuario):** capturar el **moveset
completo** de Oswald (o Ash) → ~250 frame_id, y re-correr el correlador apuntando
al NDJSON nuevo. Con esa cobertura: o se localiza la tabla de offsets, o se
confirma que es el bounding box del sprite compuesto.

**Loop cerrado determinista (preparado):**
- **Guion de inputs** `docs/guides/runtime-capture-inputs.md`: bloque UNIVERSAL (acts
  ~0-100, compartidos entre los 40 personajes) + plantilla y ejemplos de
  specials/supers por personaje, en notación numpad.
- **Driver de inputs** `scripts/tas_driver.py`: traduce la notación a estados de
  gamepad con timing por frame; backends `vgamepad` (Xbox360 virtual, software,
  recomendado), `serial` (Arduino HID) o `null` (prueba). Verificada la lógica
  de parsing (236C→QCF+C, 623A→DP+A, 236236A→super, AB→roll).
- **Pendiente (fin de semana del usuario):** instalar `vgamepad`+ViGEmBus (o el
  Arduino), mapear los botones en Flycast, y escribir el **orquestador** que
  recorre el guion ejecutando inputs sincronizados con el capturador → dataset
  `move → actionID → frame_ids` etiquetado y reproducible. Eso permite que el
  agente mande inputs y lea el estado en bucle (mapeo input→acción empírico).
