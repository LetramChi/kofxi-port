# Inventario de roster y clases UNI para F4 (2026-10-11)

> Destino previsto: `docs/research/f4-roster-inventory-2026-10-11.md`. Documento de sólo lectura sobre código;
> no se modificó ningún archivo fuente, ROM, UNI ni base de la webapp.
>
> Alcance: los **43 archivos `.UNI`** del corpus (`fs_extracted/`) y las clases/excepciones que F4
> exige. El plan pide, para el lote *Personajes*, «Código compartido, scripts y comportamientos
> especiales de todo el roster AW — Inventario completo y pruebas de cada clase y excepción»
> (`docs/plans/plan-maestro-decomp-port.md:234`), y la auditoría de cierre lo deja abierto como
> «Clases justificadas y excepciones de todo el roster; datos y callbacks necesarios»
> (`docs/research/runtime/f4-closure-audit-2026-10-10.md:13`). Este documento cubre el inventario y
> los huecos de prueba; **no cierra** el lote.

---

## 1. Convenciones, identidad y direcciones

**Nombres y `charID`.** La tabla local de roster está en `lua/game/pcsx2/kof_xi/roster.lua:1-45`
(`count = 0x2F, -- excludes 0x28`). El empaquetado del corpus asigna nombre de catálogo a 40 de los
43 sidecars; los tres índices `0x28`, `0x30` y `0x31` quedan sin nombre `catalogued-roster-name`
(`docs/research/uni-mapped/corpus-index.json`, campos `character.roster_index` / `character.name`
/ `character.name_status`; README: `docs/research/uni-mapped/README.md:10-14`).

**Fórmula de indexación ROM (válida sólo para `charID` 0x00–0x27).**
`PAL_idx = 2*charID + 3`, `UNI_idx = 2*charID + 4`
(`docs/architecture/runtime/uni-ram.md:287-300`). El nombre de archivo del corpus es
`NNNN_XXXX.UNI` con `NNNN = UNI_idx` y `XXXX = charID` hex. **Los tres archivos no-roster rompen la
fórmula**: `0083_0028.UNI` (file_index 131 ≠ 2·0x28+4 = 84), `0087_0030.UNI` (135 ≠ 100) y
`0089_0031.UNI` (137 ≠ 102) — evidencia en `corpus-index.json` (`character.file_index`).

**Dirección guest de la clase de descriptor (tabla runtime).** El clasificador de personaje es la
**tabla de bytes `0x8C35B058`** (`docs/decomp/kofxi/uni.md:35`; `docs/research/animation/uni-ghidra-mapping-2026-09-21.md:66-71`,
`:225-229`: `class = byte[0x8C35B058 + selector]`, `base = u32(0x8C35B1FC + class*0x98)`). Las
filas miden `0x98` (152) bytes y el campo `+0x9C` del actor apunta a la **entrada de descriptor**
(`docs/architecture/runtime/uni-ram.md:249-282` y `docs/research/animation/sec4-a028-2026-10-04.md:362-366`).
Direcciones observadas: Ash `0x8C35B308`, Oswald `0x8C35B3A0`, Shen `0x8C35B438`
(`docs/architecture/runtime/uni-ram.md:274-278`); de esas filas, el **primer word es el puntero al fin
bloque UNI** del personaje: Ash `0x8CD92BC0`, Oswald `0x8CBFA740`, Shen `0x8CA44FC0`
(`docs/architecture/runtime/uni-ram.md:253-266`). Clases de tabla observadas: Ash=2, Oswald=3,
Shen=4 (`docs/research/runtime/ash-damage-tables-2026-09-21.json`, `table_class` con base `0x8C35B34C`,
`0x8C35B3E4`, `0x8C35B47C`).

**Dirección guest de la familia de guion.** `uni_select_script_section` (`0x8C0BC8E8`) elige la tabla
de scripts por máscara: Sec4 → `0x8C35B200` (másc. `0x00008300`), Sec6 → `0x8C35B208` (`0x00600C00`),
Sec8 → `0x8C35B210` (`0x01803000`); si nada coincide devuelve el byte remapeado con signo
(`docs/decomp/kofxi/uni.md:34-38`; `docs/research/animation/uni-ghidra-mapping-2026-09-21.md:62-71`).
La resolución de una entrada es `uni_resolve_script_entry` (`0x8C096016`, `docs/decomp/kofxi/uni.md:10,28-31`)
y el **despacho de opcodes Sec4** usa la tabla de 157 punteros **`0x8C12B0B0`**
(`docs/reports/f2-sec4-handler-inventory-2026-10-08.md:7-9`; `decomp/kofxi/src/uni.c:2979-2983,3241-3242`).

**Fuentes de estructura.** Presencia de secciones y ausencias: `docs/research/animation/uni-structure-corpus.md:12-18`
(se re-derivó por sidecar en `corpus-index.json.section_ids`); config opcional y capacidad variable de
Sec10: `docs/research/animation/uni-experiment-findings.md:22-37`; fronteras de Sec2 y variante de 320 B:
`docs/research/animation/uni-sec2-corpus.md:66-68`; mapa de guiones por archivo (Actions/Sec4/enlazadas):
`docs/research/animation/uni-sec4-action-links.md:39-83`.

---

## 2. Tabla A — los 43 UNI por slot y clase

Columnas: `# = archivo`; `ID = charID/roster_index`; `Clase estructural` (ver §3);
`Fam. = subconjunto de secciones de script opcionales {6,7,8,9,20} presentes`; `Sec4 = entradas
enlazadas/sin enlace`; `Exc. = excepción` (ver §5). La evidencia por fila: `corpus-index.json`
(`section_ids`) + `uni-sec4-action-links.md:39-82` (Sec4), salvo que se indique otra.

| # | ID | Nombre | Clase estructural | Fam. {6,7,8,9,20} | Sec4 enl./sin | Exc. | Evidencia |
|---|---|---|---|---|---|---|---|
| 0004_0000 | 0x00 | Ash Crimson | Completa | 6,7,8,9,20 | 213 / 154 / 59 | Sí — proyectil 188/189; piloto F3 | `uni-sec4-action-links.md:41`; `projectile-clash-ash-iori-2026-10-10.md:14-24` |
| 0006_0001 | 0x01 | Oswald | Completa | 6,7,8,9,20 | 212 / 186 / 26 | Sí — P2 base de F3 | `uni-sec4-action-links.md:42` |
| 0008_0002 | 0x02 | Shen Woo | Completa | 6,7,8,9,20 | 213 / 169 / 44 | Sí — command grab 206→207; SC 216 | `f4-shen-command-grab-2026-10-10.md:27-33` |
| 0010_0003 | 0x03 | Elisabeth Blanctorche | Completa | 6,7,8,9,20 | 172 / 162 / 10 | — | `uni-sec4-action-links.md:44` |
| 0012_0004 | 0x04 | Duo Lon | Completa | 6,7,8,9,20 | 213 / 159 / 54 | — | `uni-sec4-action-links.md:45` |
| 0014_0005 | 0x05 | Benimaru Nikaido | Completa | 6,7,8,9,20 | 212 / 169 / 43 | Sí — receptor de Shen; Sec12 25303 | `f4-shen-benimaru-warmup-2026-10-10.json`; `plan_debugging_runtime.md:2682` |
| 0016_0006 | 0x06 | Terry Bogard | Completa | 6,7,8,9,20 | 213 / 155 / 58 | — | `uni-sec4-action-links.md:47` |
| 0018_0007 | 0x07 | Kim Kaphwan | Completa | — | 214 / 168 / 46 | Sí — P2 del input F3 | `uni-sec4-action-links.md:48`; `recomp/scenarios/ash-vs-kim.toml` |
| 0020_0008 | 0x08 | Duck King | Completa | — | 213 / 179 / 34 | Excepción de familia (sin 6–9,20) | `uni-sec4-action-links.md:49` |
| 0022_0009 | 0x09 | Ryo Sakazaki | Completa | 6,7,8,9,20 | 177 / 160 / 17 | — | `uni-sec4-action-links.md:50` |
| 0024_000A | 0x0A | Yuri Sakazaki | Completa | 6,7,8,9,20 | 213 / 164 / 49 | — | `uni-sec4-action-links.md:51` |
| 0026_000B | 0x0B | King | Completa | 6,7,20 | 213 / 169 / 44 | Excepción (sin 8,9) | `uni-sec4-action-links.md:52` |
| 0028_000C | 0x0C | B. Jenet | Completa | 6,7,8,9,20 | 212 / 159 / 53 | — | `uni-sec4-action-links.md:53` |
| 0030_000D | 0x0D | Gato | Completa | 6,7,8,9,20 | 174 / 157 / 17 | Sí — acción 91 capturada | `uni-sec4-action-links.md:54`; `recomp/scenarios/ash-action91-gato-f3.toml` |
| 0032_000E | 0x0E | Tizoc / The Griffon | Completa | 8,9 | 212 / 169 / 43 | Excepción (sin 6,7,20) | `uni-sec4-action-links.md:55` |
| 0034_000F | 0x0F | Ralf Jones | Completa | — | 212 / 169 / 43 | Excepción de familia | `uni-sec4-action-links.md:56` |
| 0036_0010 | 0x10 | Clark Still | Completa | — | 185 / 168 / 17 | Sí — excepción Sec1[0] (2 casos) | `uni-sec4-action-links.md:57`; `plan-uni-secciones-abiertas.md:875-880` |
| 0038_0011 | 0x11 | Whip | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:58` |
| 0040_0012 | 0x12 | Athena Asamiya | Completa | 6,7,8,9,20 | 212 / 170 / 42 | — | `uni-sec4-action-links.md:59` |
| 0042_0013 | 0x13 | Kensou | Completa | 6,7,8,9,20 | 213 / 155 / 58 | — | `uni-sec4-action-links.md:60` |
| 0044_0014 | 0x14 | Momoko | Completa | 6,7,8,9,20 | 213 / 198 / 15 | — | `uni-sec4-action-links.md:61` |
| 0046_0015 | 0x15 | Vanessa | Completa | 8,9 | 213 / 170 / 43 | Excepción (sin 6,7,20) | `uni-sec4-action-links.md:62` |
| 0048_0016 | 0x16 | Blue Mary | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:63` |
| 0050_0017 | 0x17 | Ramon | Completa | 7,9 | 212 / 183 / 29 | Excepción (sin 6,8,20) | `uni-sec4-action-links.md:64` |
| 0052_0018 | 0x18 | Malin | Completa | 6,7,20 | 213 / 172 / 41 | Sí — Sec12 21557 (salto máximo); Sec2 no-256 | `uni-sec4-action-links.md:65`; `plan_debugging_runtime.md:2682` |
| 0054_0019 | 0x19 | Kasumi Todoh | Completa | 6,7,8,9,20 | 213 / 168 / 45 | — | `uni-sec4-action-links.md:66` |
| 0056_001A | 0x1A | Eiji Kisaragi | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:67` |
| 0058_001B | 0x1B | K' | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:68` |
| 0060_001C | 0x1C | Kula Diamond | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:69` |
| 0062_001D | 0x1D | Maxima | Completa | 6,7,8,9,20 | 180 / 163 / 17 | — | `uni-sec4-action-links.md:70` |
| 0064_001E | 0x1E | Kyo Kusanagi | Completa | 6,7,8,9,20 | 213 / 190 / 23 | — | `uni-sec4-action-links.md:71` |
| 0066_001F | 0x1F | Iori Yagami | Completa | 6,7,8,9,20 | 213 / 163 / 50 | Sí — proyectil 191 | `uni-sec4-action-links.md:72`; `projectile-clash-ash-iori-2026-10-10.md:15` |
| 0068_0020 | 0x20 | Shingo Yabuki | Completa | 8,9 | 212 / 169 / 43 | Excepción (sin 6,7,20) | `uni-sec4-action-links.md:73` |
| 0070_0021 | 0x21 | Gai Tendo | Completa | — | 213 / 199 / 14 | Excepción de familia | `uni-sec4-action-links.md:74` |
| 0072_0022 | 0x22 | Hayate | Completa | 6,7,8,9,20 | 212 / 170 / 42 | — | `uni-sec4-action-links.md:75` |
| 0074_0023 | 0x23 | Adel Bernstein | Completa | 6,7,8,9,20 | 212 / 169 / 43 | Sí — receptor de Shen (agarre+SC) | `shen-warmup-grab-supercancel-adelheid.toml` |
| 0076_0024 | 0x24 | Silber | Completa | 8,9 | 214 / 160 / 54 | Excepción (sin 6,7,20) | `uni-sec4-action-links.md:77` |
| 0078_0025 | 0x25 | Jyazu | Completa | 6,7,8,9,20 | 212 / 169 / 43 | — | `uni-sec4-action-links.md:78` |
| 0080_0026 | 0x26 | Shion | Completa | 6,7,20 | 321 / 175 / 146 | Sí — Sec4 321 entradas/146 sin enlace | `uni-sec4-action-links.md:79` |
| 0082_0027 | 0x27 | Magaki | Completa | 6,7,8,9,20 | 163 / 163 / 0 | Sí — Sec4 163 entradas/0 sin enlace | `uni-sec4-action-links.md:80` |
| 0083_0028 | 0x28 | (sin nombre) | **Reducida** | — (sólo 2,3,4,5,10,11,12,17,22) | 43 / 39 / 4 | Sí — Sec2 de 320 B; ID no usado por el juego | `uni-sec4-action-links.md:81`; `uni-sec2-corpus.md:66-68`; `roster.lua:31` |
| 0087_0030 | 0x30 | (sin nombre) | **Reducida** | — (sólo 10,11,12,22) | sin Sec4 analizable | Sí — sin Sec4; sin Sec2 | `docs/reports/f2-sec4-handler-inventory-2026-10-08.md:12` |
| 0089_0031 | 0x31 | (sin nombre) | **Reducida** | — (sólo 10,11,12,22) | sin Sec4 analizable | Sí — sin Sec4; sin Sec2 | `docs/reports/f2-sec4-handler-inventory-2026-10-08.md:12` |

**Correspondencia de los 40 nombres con el selector de escenarios:** las 40 cadenas del roster están
idénticas en `lua/game/pcsx2/kof_xi/roster.lua:1-45` y en la lista `ROSTER` de
`scripts/run_recomp_versus.py:14-17`, así que cualquier personaje jugable del corpus es seleccionable
por ese runner. Los tres sin nombre **no** están en esa lista.

---

## 3. Tabla B — clases estructurales (variantes de UNI)

| Clase | Definición | Miembros | Dirección guest asociada | Evidencia |
|---|---|---|---|---|
| **Completa** (40) | Entrada de configuración ID 0 presente; secciones 1,13–16,18–19 presentes; Sec10 con capacidad ~1024 | los 40 con nombre (0x00–0x27) | descriptor `0x8C35B1FC + class*0x98`; selector de guion `0x8C0BC8E8` | `uni-experiment-findings.md:22-37`; `uni-structure-corpus.md:12-18` |
| **Reducida** (3) | Sin entrada de configuración; sin Sec1,13–16,18–20 (varía); Sec10 de capacidad pequeña | 0083_0028, 0087_0030, 0089_0031 | misma tabla runtime; **clase/entrada no observada** | `uni-experiment-findings.md:27-37`; `uni-sec2-corpus.md:66-68` |
| **Sub-clase Sec6** (30) | Añade el bloque de guiones Sec6 | 27 completas + King, Malin, Shion | tabla Sec6 `0x8C35B208` | `uni.md:36`; `uni-structure-corpus.md:16-17` |
| **Sub-clase Sec7** (31) | Añade Sec7 | las 30 de Sec6 + Ramon | — (inventario parcial) | `uni-structure-corpus.md:16-17` |
| **Sub-clase Sec8** (31) | Añade el bloque de guiones Sec8 | las de «familia completa» + Tizoc, Vanessa, Shingo, Silber | tabla Sec8 `0x8C35B210` | `uni.md:38`; `uni-ghidra-mapping-2026-09-21.md:62-71` |
| **Sub-clase Sec9** (32) | Añade Sec9 | las 31 de Sec8 + Ramon | — (inventario parcial) | `uni-structure-corpus.md:16-17` |
| **Sub-clase Sec20** (30) | Añade Sec20 | 27 completas + King, Malin, Shion | — (inventario parcial) | `uni-structure-corpus.md:16-17` |

Las sub-clases de familia de guion no son excluyentes entre sí y **no** implican comportamiento de
combate: la alineación de Sec6/Sec8 con la gramática Sec4 es «candidata», no semántica ejecutada
(`uni-auxiliary-opcodes.md:12-15,190-191`; `uni-ghidra-mapping-2026-09-21.md:105-107`).

---

## 4. Tabla C — clases de comportamiento compartido (direcciones guest)

F4 pide clases *de comportamiento*, no sólo variantes de archivo. El código compartido y sus
adaptadores C están en `decomp/kofxi/src/uni.c`/`include/uni.h` y las constantes de override en
`recomp/devices/uni_manual.cpp`. Estas son las direcciones por las que se agrupa el roster:

| Clase de comportamiento | Rutina(s) guest | Estado C | Evidencia |
|---|---|---|---|
| Movimiento/estado del actor | `0x8C075A2C` (driver), `0x8C06E3A8`, `0x8C076870`, `0x8C0DC6B4` | Transcritos (`UniSec4Regs`) | `uni.h:148-196`; `uni.c:881-992,4232-4239,5256-5264,5691-5701` |
| Selector cercano/lejano de normal | `0x8C07FF10` | C verificado | `recomp/devices/uni_manual.cpp` (`kNormalAttackIsFar`); `f4-mechanic-matrix-spec.toml:45-51` |
| Despacho de acción de input | `0x8C0A4410` | C (tabla de candidatos) | `uni.h:160-164,428-431`; `uni.c:921,3640-3643` |
| Registro de pareja de contacto | `0x8C0B4C86` | C | `recomp/devices/uni_manual.cpp` (`kRecordContactPair`) |
| Parámetro/daño por receptor | `0x8C0A500C`, `0x8C0A522C`, `0x8C0A52CA`, `0x8C0A5378` | C | `recomp/devices/uni_manual.cpp` (`kCombatScaledParameter`, `kCombatReceiverScale`, `kCombatDamageBucketScale`, `kCombatComputeDamageEffect`) |
| Gate de recursos (supercancel) | `0x8C07E94C` | C + adaptador | `f4-shen-warmup-supercancel-2026-10-10.md:309-325` |
| Clasificación de acción/cancel | `0x8C0B6388`, `0x8C07EE94` | C + adaptador | `f4-shen-warmup-supercancel-2026-10-10.md:239-247,305-307` |
| Despacho de opcodes Sec4 | tabla `0x8C12B0B0` (157 punteros) | 14 handlers C (A001,A010,A015,A01A,A01B,A01C,A024,A028,A02C,A05C,A06A,A06B,A080; A029 parcial) | `f2-sec4-handler-inventory-2026-10-08.md:16-22`; `uni.c:2979-2983,3241-3242` |
| Familia de guion | `0x8C0BC8E8` + `0x8C35B200/208/210`; resolver `0x8C096016` | C verificado | `uni.md:9-11,34-38` |
| Clase de descriptor | clasificador `0x8C35B058`, base `0x8C35B1FC` (stride `0x98`) | Getters C (`0x8C0BCA26`, `0x8C0BCEE8`, `0x8C0BCF20`) | `uni-ghidra-mapping-2026-09-21.md:225-229`; `plan-uni-secciones-abiertas.md:407-410` |

---

## 5. Notas por clase

### 5.1 Clase estructural **Completa** (40 UNI)

Es la clase mayoritaria y la única con censo Sec5/Sec4 homogéneo: 642 actions y ~212–214 entradas
Sec4 (`uni-sec4-action-links.md:41-80`). El parser actual asume su layout (config en +4, capacidad
1024 de Sec10); esa es la razón por la que **no es un lector general** de las tres variantes
(`uni-experiment-findings.md:29-37`). Ninguna fila de la matriz F4 usa un personaje fuera de
{Ash, Oswald, Shen, Kim, Iori, Benimaru, Adelheid,Gato} (ver §6).

### 5.2 Clase estructural **Reducida** (3 UNI)

- `0083_0028.UNI`: **único** con Sec2 de 320 bytes; conserva las cuatro fronteras `8/104/200/216`
  pero con cola de 104 bytes en vez de 40, y pertenece al «grupo reducido sin Sec1, Sec6–9,
  Sec13–16, Sec18–20» (`uni-sec2-corpus.md:66-68`). Tiene 63 actions y 43 entradas Sec4 con 31
  familias A0xx — la mayor diversidad de familias pese al tamaño mínimo (`uni-sec4-action-links.md:81`).
  La cola adicional sólo contiene `0x00`/`0xFF` (reserva, no semántica; `uni-sec2-corpus.md:68`).
  Su `charID` `0x28` está marcado como *no usado* por el juego (`roster.lua:31`).
- `0087_0030.UNI` y `0089_0031.UNI`: sólo tienen secciones `{10,11,12,22}`; **no tienen Sec4 ni Sec2**.
  No aparecen en el censo Sec4 de la tabla A (41 de 43 censos disponibles;
  `f2-sec4-handler-inventory-2026-10-08.md:12`). Sec10 recupera 38 y 12 animaciones parseables
  respectivamente con la capacidad declarada en la cabecera (`uni-experiment-findings.md:32-37`).

### 5.3 Sub-clases de familia de guion (Sec6/Sec7/Sec8/Sec9/Sec20)

Los personajes de la clase Completa se reparten entre «familia completa» (las 27 que tienen
6,7,8,9,20) y subconjuntos. Esto es una **clase estructural**, no una clase de comportamiento:
la presencia de Sec6/Sec8 abre una **ruta auxiliar candidata** hacia animaciones que no llegan por
Sec4 (p. ej. Sec8 de Ash aporta anims 145/165/192; `uni-experiment-findings.md:54-60`), pero no hay
prueba de dispatch ni de semántica de combate para esas rutas. Doce personajes carecen de Sec6
(0018/0020/0032/0034/0036/0046/0050/0068/0070/0076 en la tabla A); ocho carecen de Sec20.

### 5.4 Clase de descriptor runtime

El mapeo `selector → clase de tabla` vive en `0x8C35B058` y se reescribe por boot (la tabla es
`cursor→char_group`, con ~4–8 slots activos; `reverse-engineering.md:169,208`). Por eso la
«clase de tabla» **no es una propiedad estática del `.UNI`** sino del estado cargado: el repositorio
sólo la ha observado para **3 personajes** en capturas de slot (Ash=2, Oswald=3, Shen=4;
`ash-damage-tables-2026-09-21.json`), y las capturas de slot3/slot4 dan clases 6/7/5 para otros
personajes sin atribuirlos por nombre (`ash-damage-tables-slot3-2026-09-21.json`).

---

## 6. Excepciones con evidencia en el repositorio

| Excepción | Personaje(s) | Qué la hace especial | Dirección/evidencia |
|---|---|---|---|
| Proyectil fuerte | Ash (188 «Ventose LP», 189) | Dos contactos recíprocos tipo `0x10` en +88; choque con Iori 191 neutraliza ambos | `projectile-clash-ash-iori-2026-10-10.md:14-24,70-72`; `f4-ash-strong-projectile-2026-10-10.md` |
| Proyectil | Iori (191) | Acción sin nombre confirmado; golpea Ash 112→101 en +39 | `projectile-clash-ash-iori-2026-10-10.md:31,126` |
| Command grab + supercancel | Shen Woo (206→207→216) | Agarre por comando y SC con coste observado 112 en contexto `+0x38/+0x3C`; gate exige ≥112 en ambos | `f4-shen-command-grab-2026-10-10.md:27-33`; `f4-shen-warmup-supercancel-2026-10-10.md:19-24,309-325` |
| Receptor de agarre/SC | Adelheid, Benimaru | Benimaru termina en 68 de vida, Adelheid en 66; la causa (RNG/selector de tabla del receptor) sigue abierta | `f4-shen-receptor-damage-components-2026-10-10.json` |
| Sec1[0] fuera de rango | Clark (0036_0010) | Dos entradas con byte alto ≥ conteo de Sec1[4]; únicos 2 casos entre 40 archivos | `plan-uni-secciones-abiertas.md:875-880` |
| Sec4 anómalo | Shion (0080_0026) 321/175/146; Magaki (0082_0027) 163/163/0 | Extremos de entradas Sec4 y de sin-enlace | `uni-sec4-action-links.md:79-80` |
| Sec2 de 320 B | 0083_0028 | Único archivo con cola extendida de Sec2 | `uni-sec2-corpus.md:66-68` |
| Sec12 extremo | Malin (21557), Benimaru (25303) | Valores de salto más bajos del roster | `plan_debugging_runtime.md:2680-2683` |
| Índices sin nombre/roster | 0083_0028, 0087_0030, 0089_0031 | Rompen `UNI_idx = 2*charID+4`; `0x28` no usado; `0x30/0x31` fuera del dominio de `roster.lua` | `corpus-index.json`; `roster.lua:1-45` |
| Roster ausente en el corpus | 0x29–0x2F (Mai, Robert, Mr. Big, Geese, Hotaru, Tung Fu Rue, Kyo EX) | `roster.lua` los lista pero no hay `.UNI` en `fs_extracted/`; son exclusivos de PS2 | `roster.lua:36-45`; `recomp/offline-versus.md:29-31` |

---

## 7. Huecos de datos del roster (lo que falta en el repo)

1. **Clase/entrada de descriptor por personaje.** Faltan las direcciones de fila `0x8C35B1FC + class*0x98`
   (y el puntero al fin de bloque UNI) para 37 de los 40 personajes con nombre; sólo hay Ash/Oswald/Shen
   (`uni-ram.md:247-278`). Además, `+0x9C` (`0x8C35B308`) «no tiene cobertura» en el arnés de creación
   (`sec4-a028-2026-10-04.md:362-366`).
   *Productor:* captura runtime del clasificador `0x8C35B058` y del campo `+0x9C` por personaje (misma
   receta que `ash-descriptor-sec3-slot2-2026-09-23.json`), o volcar la tabla de descriptores durante un
   boot con cada personaje cargado.
2. **Identidad de los 3 UNI sin nombre** (`0083_0028`, `0087_0030`, `0089_0031`). `roster.lua` termina en
   `0x2F` (`roster.lua:45`) y el ejecutable no expone un nombre para `0x28/0x30/0x31`.
   *Productor:* extender la tabla `ROSTER` de `scripts/run_recomp_versus.py:14-17` a partir del
   directorio de archivos G1ROM/EPR y/o de la tabla runtime `charID→nombre`; mientras no exista, la
   atribución está ausente.
3. **Clase de comportamiento por personaje.** No existe en el repositorio ninguna tabla que asigne
   personajes a clases de mecánica; el agrupamiento actual es por evidencia de pilotos puntuales
   (§6). *Productor:* correr las mecánicas compartidas (Tabla C) sobre cada personaje y registrar en qué
   clase cae, en una matriz como la de §8.
4. **Cobertura de rutas auxiliares Sec6/Sec8** y semántica de Sec5/Sec7/Sec9/Sec18–20/Sec22: declaradas
   abiertas en `uni-structure-corpus.md` (§Límites) y `uni-experiment-findings.md:62-77`.
5. **Recomp base**: la auditoría de cierre de F4 (`f4-closure-audit-2026-10-10.md:1-17`) mantiene el lote
   *Personajes* como pendiente; no se debe tratar la matriz de 15 celdas como cierre de roster.

---

## 8. Huecos de prueba por clase (con el tooling existente)

Herramientas disponibles: `scripts/uni_wire.py` (inserta cuerpo C + prototipo + rama del verificador;
`uni_wire.py:1-12`), `scripts/uni_verify_probe.py` (diferencial de estado por entrada capturada;
`uni_verify_probe.py:1-14`), `scripts/run_recomp_versus.py` (escenarios vs, selección de los 40 nombres;
`run_recomp_versus.py:14-19`), `scripts/run_f4_matrix.py` + `docs/research/runtime/f4-mechanic-matrix-spec.toml`
(celdas base-vs-candidato), y `scripts/compare_recomp_manual_c.py` (comparador).

Recordatorio de ejecución: la línea base debe ser **`KOFXI_C_FUNCS=none`** (nunca `env -u`;
`f4-mechanic-matrix-spec.toml:15`).

| Clase (Tabla B/C) | Hueco para probarla de extremo a extremo | Herramienta |
|---|---|---|
| Completa / movimiento-estado | Cobertura de un personaje ≠ Ash (p. ej. Oswald en P1) con el lote transcrito de 12 cuerpos; sólo hay entrada real de Ash/Oswald en `f4-movement-ash-oswald` | `run_recomp_versus.py` + `uni_verify_probe.py` sobre nueva captura por personaje |
| Normal cercano/lejano | Generalizar `0x8C07FF10` a un personaje que no sea Ash | celda nueva en `f4-mechanic-matrix-spec.toml` |
| Input de combate | Los 23/26 cuerpos del grupo transcrito sólo tienen ruta de captura para Ash/Kim; faltan buffers/ventanas para otro roster | `run_f4_matrix.py` |
| Contacto (proyectil) | Sólo Ash 188/189 e Iori 191 tienen escenario; falta otro personaje con proyectil y otros choques | escenarios `projectile-*.toml` + `compare_recomp_manual_c.py` |
| Contacto (agarre)/recursos | Shen 206→207→216 cubierto contra Adelheid/Benimaru; falta un segundo personaje con command grab y sus receptores | `shen-warmup-supercancel-*.toml` como plantilla |
| Reducida (0083_0028/0087_0030/0089_0031) | **Ninguna** mecánica está probada sobre estos archivos: el parser no generaliza (config opcional, capacidad variable) y no hay escenario que cargue un UNI reducido | `uni_coverage.py`, `audit_uni_structure.py` para estructura; falta ruta runtime |
| Sub-clase Sec6/Sec8 (rutas auxiliares) | Falta dispatch demostrado de Sec7→Sec6 y Sec9→Sec8, y lectura runtime de una animación de Sec6/Sec8 | todavía no hay herramienta de captura de esa ruta |
| Descriptor/clase de tabla | Sólo 3 personajes con `table_class` observado; falta el resto | captura de `0x8C35B058`/`+0x9C` por personaje |
| Excepción Sec1[0] (Clark) | Falta control de las dos entradas fuera de rango | `plan-uni-secciones-abiertas.md:875-880` (sin herramienta dedicada aún) |
| Excepción Sec4 (Shion/Magaki) | Las entradas sin enlace no se han ejecutado | `uni_coverage.py` sobre el árbol Sec4 |
| Excepción Sec2 320 B | La cola de 104 B no tiene consumidor demostrado | `uni-sec2-corpus.md` (offline) |
| IA/partida por personaje | Las celdas aceptadas son de conducta, no de roster; el lote IA sigue sin celda | `run_f4_matrix.py` (condición *roster* en `uncovered_conditions`, `f4-mechanic-matrix-spec.toml:29`) |

**Estado de la matriz F4 al 2026-10-11:** 15/15 celdas aceptadas pero **ninguna es una celda de roster**;
los personajes cubiertos son Ash, Oswald, Shen Woo, Kim, Iori, Benimaru, Adelheid y Gato
(`f4-matrix-accepted-2026-10-11.md:1-25`). La condición `roster: clases compartidas y excepciones del
resto de personajes` sigue listada como no cubierta (`f4-mechanic-matrix-spec.toml:29`).

---

## 9. Resumen

- **43 UNI**: 40 con nombre (charID 0x00–0x27), 3 variantes sin nombre (0x28/0x30/0x31).
- **Clases estructurales**: Completa (40) vs Reducida (3); sub-clases por familia de guion
  {Sec6:30, Sec7:31, Sec8:31, Sec9:32, Sec20:30}.
- **Clase de descriptor runtime**: clasificador `0x8C35B058`, base `0x8C35B1FC`, stride `0x98`;
  sólo 3 personajes con clase observada (Ash=2, Oswald=3, Shen=4).
- **Clases de comportamiento**: movimiento/estado, normal cercano/lejano, input, contacto, daño por
  receptor, gate de recursos, clasificación; dirección guest por rutina en la Tabla C.
- **Excepciones**: proyectiles (Ash/Iori), command grab+SC (Shen), receptores (Adelheid/Benimaru),
  Sec1[0] (Clark), Sec4 (Shion/Magaki), Sec2 320 B (0083_0028), Sec12 (Malin/Benimaru), índices sin nombre.
- **Huecos**: identidad de los 3 UNI, descriptor por personaje, tabla de clases de comportamiento,
  rutas auxiliares Sec6/Sec8; ninguno de ellos se cierra con lo que hoy hay en el repositorio.
