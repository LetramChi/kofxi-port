# Close normals: rangos de activación y empuje (12-nov-2026)

**Alcance.** Medir en Linux headless, sobre `kofxi_boot`, dos propiedades de los
cuatro normales cercanos (`88` = A, `91` = B, `94` = C, `97` = D):

1. el **rango de activación**: los frames de acción en que la caja ofensiva
   está activa;
2. el **empuje**: cuánto se desplaza el defensor en `world_x` en golpe y en
   guardia.

Se contrasta el dato estático de `Section 10` de la UNI con la observación
runtime, y se añade un censo estático de los cuatro normales para los 40
personajes jugables. **No** se cierra ninguna fase ni se declara aceptación
runtime; es una celda dirigida con límites explícitos (§7).

## 1. Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `93e3688` (sin commit ni push en este lote) |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `24433a32…5d9917` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…5cc9657` |
| Escenarios | patrón `recomp/scenarios/ash-close-{hit,block,whiff}.toml`; copias en `/tmp/opencode/scen/` y `/tmp/opencode/oscen/` |
| Semilla / duración | `1` / 400 frames de pelea |
| Ejecución | `--headless`, muestreo por frame con `KOFXI_VERSUS_SAMPLE_OBJECTS` |
| Piloto | Ash (P1) vs Kim (P2) |
| Spot-check | Oswald (P1) vs Kim (P2) |

## 2. Método

### 2.1 Definición de «rango de activación»

Se llama activación al conjunto de frames de acción (0 = primer frame de la
acción) en que la caja ofensiva del atacante está presente.

- **Estático:** `src/pal_uni_parser.py` decodifica los registros de `Section
  10`. Un registro está activo si `hitbox_active & 1` (slot 0, la caja
  ofensiva). Se suman las duraciones de los registros contiguos activos.
  Criterio importante: un registro puede **mantener** el slot 0 activo sin
  repetir la geometría de la caja; por eso no sirve exigir una caja
  `box_type == "attack"` explícita en cada registro (Oswald `94`/`97` la
  conservan en el registro siguiente). Script:
  `scripts/census_close_normal_activation.py`.
- **Runtime:** cada muestra expone `players[].actionID` y
  `active_box_mask`; la activación se lee como `mask & 1`, que es exactamente
  el mismo bit. En **whiff** (el rival salta y no hay contacto) el reloj de la
  acción no se congela, así que el whiff aísla la ventana real. En
  golpe/guardia el hitstop congela el reloj y la máscara permanece encendida
  más frames (§4.2).

### 2.2 Definición de «empuje»

El escenario hace caminar al atacante 44 frames y pulsar el botón en el frame
75. El defensor retrocede (`right`) en el bloqueo o recibe de pie. El empuje se
mide como:

```text
pushback = max(world_x_defensor durante la reacción) − world_x_defensor en el frame de contacto
```

`world_x` es `players[].x` del muestreo de versus, no la coordenada de cámara.
El atacante no se desplaza durante el ataque (se comprueba en cada corrida).

### 2.3 Receta

```sh
BIN=build/recomp-docker/games/kofxi/kofxi_boot
KOFXI_VERSUS_SAMPLE_OBJECTS=1 python3 scripts/run_recomp_versus.py --headless \
  --scenario /tmp/opencode/scen/lp-hit.toml --binary "$BIN" \
  --out /tmp/opencode/lp-hit
```

Los doce escenarios del piloto (4 normales × golpe/bloqueo/whiff) y los ocho
del spot-check (4 normales × golpe/whiff) siguen ese patrón. El análisis se
hace con un lector de `events.ndjson` que empareja `players[]` con `objects[]`
por el puntero `object`.

## 3. Estático vs runtime — Ash

Ventana en frames de acción (0-based). «Estático» procede de
`fs_extracted/0004_0000.UNI`; «runtime» de la corrida whiff.

| Normal | Acción | Anim | Estático | Runtime whiff | ¿Coincide? |
|---|---:|---:|---|---|---|
| A (LP) | 88 | 80 | f6–8 (3f) | f6–8 (3f) | sí |
| B (LK) | 91 | 86 | f8–10 (3f) | f8–10 (3f) | sí |
| C (HP) | 94 | 92 | f5–6 (2f) | f5–6 (2f) | sí |
| D (HK) | 97 | 98 | f5–7 (3f) | f5–7 (3f) | sí |

La coincidencia es exacta en los cuatro: el dato estático de `Section 10`
predice la ventana runtime del piloto sin ajuste.

## 4. Empuje — Ash vs Kim

### 4.1 Golpe y guardia

| Normal | Escenario | Contacto | Acción del defensor | Daño | Empuje (`world_x`) |
|---|---|---|---:|---:|---:|
| A (88) | golpe | f85 | 304 (hitstun) | 3 | **+57** (937→994) |
| B (91) | golpe | f87 | 304 | 7 | **+57** (937→994) |
| C (94) | golpe | f84 | 305 | 11 | **+97** (937→1034) |
| D (97) | golpe | f84 | 305 | 11 | **+97** (937→1034) |
| A (88) | guardia | f85 | 41 | 0 | **+59** (967→1026) |
| B (91) | guardia | f87 | 304 | 7 | *no es guardia* (ver §7) |
| C (94) | guardia | f79 | 47→49→48 | 0 | **+127** (973→1100) |
| D (97) | guardia | f79 | 47→49→48 | 0 | **+127** (973→1100) |

Lectura: los ligeros empujan ~57 px al golpear y ~59 px al bloquear; los
pesados empujan ~97 px al golpear y ~127 px al bloquear. Bloquear un pesado
desplaza **más** que recibirlo, porque la guardia en pie entra en la secuencia
47→49→48 y desliza al defensor durante más frames.

### 4.2 Hitstop y ventana observada

En golpe/guardia la máscara ofensiva sigue encendida más allá de la ventana
estática porque el reloj de la acción se congela durante el hitstop:

| Normal | Ventana estática | Ventana observada con golpe | Delta |
|---|---|---|---|
| A (88) | f6–8 (3f) | f6–15 (10f) | +7 |
| B (91) | f8–10 (3f) | f8–20 (13f) | +10 |
| C (94) | f5–6 (2f) | f5–16 (12f) | +10 |
| D (97) | f5–7 (3f) | f5–17 (13f) | +10 |

Por eso el whiff, y no el golpe, es la fuente correcta para el rango de
activación. La ventana con golpe no es una ventana distinta: es la misma
ventana con el contador de frames detenido.

## 5. Spot-check — Oswald

Mismo patrón, Oswald (P1) vs Kim (P2). Sirve para mostrar que el método no es
específico de Ash.

| Normal | Acción | Anim | Estático | Runtime whiff | ¿Coincide? |
|---|---:|---:|---|---|---|
| A (LP) | 88 | 80 | f4–5 (2f) | f4–5 (2f) | sí |
| B (LK) | 91 | 86 | f6–10 (5f) | f6–10 (5f) | sí |
| C (HP) | 94 | 92 | f7–14 (8f) | inicio f7 (fin contaminado) | inicio sí |
| D (HK) | 97 | 98 | f4–11 (8f) | f4–11 (8f) | sí |

`94` y `97` ocupan **dos registros** (`f7–10` + `f11–14`, y `f4–7` +
`f8–11`): el segundo mantiene `hitbox_active bit 0` sin repetir la caja. Ese
es el caso que obligó a corregir el criterio estático (§2.1). En `94` la
corrida whiff acabó conectando en f91 (acción 362, 9 de daño), así que el
**inicio** f7 es válido pero el fin está alargado por hitstop; `97` no conectó
y confirma la ventana completa f4–11.

Empuje (golpe):

| Normal | Contacto | Acción | Daño | Empuje |
|---|---|---|---:|---:|
| A (88) | f83 | 304 | 4 | **+57** (928→985) |
| B (91) | f85 | 304 | 5 | **+57** (928→985) |
| C (94) | f86 | 305 | 9 | **+97** (928→1025) |
| D (97) | f83 | 308 | 9 | **+97** (928→1025) |

Oswald reproduce la misma separación ligero/pesado: 57 px para `88`/`91` y
97 px para `94`/`97`, con ventanas estáticas distintas a las de Ash.

## 6. Censo estático del roster

`scripts/census_close_normal_activation.py` recorre los 43 `.UNI` de
`fs_extracted`. **40 archivos resuelven las cuatro acciones**; `0083_0028.UNI`
(charID sin nombre) no tiene dispatch para ellas, y `0087_0030.UNI` /
`0089_0031.UNI` no tienen las secciones necesarias. Las 40 filas jugables:

| Personaje | charID | 88 (A) | 91 (B) | 94 (C) | 97 (D) |
|---|---|---|---|---|---|
| Ash | 0x00 | f6–8 (3f) | f8–10 (3f) | f5–6 (2f) | f5–7 (3f) |
| Oswald | 0x01 | f4–5 (2f) | f6–10 (5f) | f7–14 (8f) | f4–11 (8f) |
| Shen Woo | 0x02 | f4–5 (2f) | f4–7 (4f) | f4–5 (2f) | f6–8 (3f) |
| Elisabeth | 0x03 | f4–5 (2f) | f11–14 (4f) | f5–7 (3f) / f16–18 (3f) | f9–14 (6f) |
| Duo Lon | 0x04 | f3–4 (2f) | f4–6 (3f) | f4–5 (2f) | f5–7 (3f) |
| Benimaru | 0x05 | f4–5 (2f) | f4–8 (5f) | f5–10 (6f) | f4–7 (4f) |
| Terry | 0x06 | f3–5 (3f) | f5–9 (5f) | f6–7 (2f) | f6–14 (9f) |
| Kim | 0x07 | f4–7 (4f) | f6–8 (3f) / f14–15 (2f) | f4–5 (2f) / f8–10 (3f) | f10–14 (5f) / f18–20 (3f) |
| Duck King | 0x08 | f4–6 (3f) | f4–6 (3f) | f5–7 (3f) | f5–9 (5f) |
| Ryo | 0x09 | f3–5 (3f) | f6–11 (6f) | f3–8 (6f) | f5–12 (8f) |
| Yuri | 0x0A | f4–7 (4f) | f5–8 (4f) | f7–14 (8f) | f6–13 (8f) |
| King | 0x0B | f6–8 (3f) | f5–10 (6f) | f8–13 (6f) | f5–7 (3f) / f12–18 (7f) |
| B. Jenet | 0x0C | f4–7 (4f) | f4–7 (4f) | f3–4 (2f) / f6–9 (4f) | f5–5 (1f) / f7–10 (4f) |
| Gato | 0x0D | f2–3 (2f) | f5–6 (2f) | f4–7 (4f) | f4–5 (2f) / f7–10 (4f) |
| Tizoc | 0x0E | f2–3 (2f) | f6–10 (5f) | f9–12 (4f) | f4–6 (3f) |
| Ralf | 0x0F | f3–7 (5f) | f3–7 (5f) | f4–7 (4f) | f8–11 (4f) |
| Clark | 0x10 | f4–7 (4f) | f3–5 (3f) | f4–14 (11f) | f9–11 (3f) |
| Whip | 0x11 | f4–7 (4f) | f4–6 (3f) | f8–12 (5f) | f10–12 (3f) |
| Athena | 0x12 | f4–10 (7f) | f5–9 (5f) | f6–10 (5f) | f8–13 (6f) |
| Kensou | 0x13 | f5–8 (4f) | f4–7 (4f) | f5–8 (4f) | f5–8 (4f) |
| Momoko | 0x14 | f4–6 (3f) / f11–13 (3f) | f6–7 (2f) | f6–8 (3f) | f5–7 (3f) |
| Vanessa | 0x15 | f6–9 (4f) | f7–9 (3f) | f4–5 (2f) / f17–18 (2f) | f6–8 (3f) / f17–19 (3f) |
| Mary | 0x16 | f3–6 (4f) | f4–5 (2f) | f4–10 (7f) | f12–19 (8f) |
| Ramon | 0x17 | f4–6 (3f) | f4–6 (3f) | f5–10 (6f) | f7–12 (6f) |
| Malin | 0x18 | f3–4 (2f) | f6–8 (3f) | f4–7 (4f) | f4–7 (4f) |
| Kasumi | 0x19 | f4–5 (2f) | f8–10 (3f) | f5–7 (3f) | f10–14 (5f) |
| Eiji | 0x1A | f3–6 (4f) | f5–10 (6f) | f4–11 (8f) | f5–8 (4f) / f20–25 (6f) |
| K' | 0x1B | f6–8 (3f) | f7–10 (4f) | f5–16 (12f) | f8–10 (3f) |
| Kula | 0x1C | f6–9 (4f) | f7–9 (3f) | f3–5 (3f) / f15–20 (6f) | f7–7 (1f) / f10–13 (4f) |
| Maxima | 0x1D | f5–7 (3f) | f5–7 (3f) | f6–9 (4f) / f12–18 (7f) | f4–8 (5f) |
| Kyo | 0x1E | f4–7 (4f) | f7–10 (4f) | f3–8 (6f) | f5–7 (3f) |
| Iori | 0x1F | f5–8 (4f) | f6–8 (3f) | f3–9 (7f) | f6–11 (6f) |
| Shingo | 0x20 | f4–6 (3f) | f6–8 (3f) | f3–14 (12f) | f6–8 (3f) |
| Gai | 0x21 | f4–5 (2f) | f4–6 (3f) | f5–6 (2f) | f6–8 (3f) |
| Hayate | 0x22 | f7–10 (4f) | f6–9 (4f) | f7–16 (10f) | f8–11 (4f) |
| Adelheid | 0x23 | f3–4 (2f) | f3–4 (2f) | f6–9 (4f) / f12–15 (4f) | f16–19 (4f) |
| Silber | 0x24 | f3–6 (4f) | f3–6 (4f) | f6–11 (6f) | f7–13 (7f) |
| Jyazu | 0x25 | f4–7 (4f) | f4–10 (7f) | f6–11 (6f) | f7–12 (6f) |
| Shion | 0x26 | f3–5 (3f) | f3–5 (3f) | f4–6 (3f) | f6–8 (3f) |
| Magaki | 0x27 | f4–5 (2f) | f10–11 (2f) / f20–23 (4f) | f4–4 (1f) / f7–8 (2f) | f11–15 (5f) |
| ? | 0x28 | no_dispatch | no_dispatch | no_dispatch | no_dispatch |
| ? | 0x30 | — | — | — | — |
| ? | 0x31 | — | — | — | — |

Las tres últimas filas (`0x28`, `0x30`, `0x31`) no son personajes jugables:
`0083_0028` no despacha estas acciones y `0087/0089` son variantes de sistema
sin las secciones requeridas; se listan para que el censo sea completo.

Resumen por normal (40 personajes con datos):

| Normal | Inicio mín/mediana/máx | Duración mín/mediana/máx |
|---|---|---|
| 88 (A) | 2 / 4 / 7 | 2 / 3 / 7 |
| 91 (B) | 3 / 5 / 11 | 2 / 4 / 7 |
| 94 (C) | 3 / 5 / 9 | 2 / 6 / 12 |
| 97 (D) | 4 / 6 / 11 | 3 / 5 / 10 |

Los mínimos/máximos muestran que la ventana **no es universal**: cada
personaje tiene su propio startup y su propia duración. Por eso el dato de un
piloto no se puede extrapolar al roster; el censo da el valor por personaje.

Algunas filas tienen **dos ventanas** (p. ej. Elisabeth `94`:
f5–7 + f16–18; Kim `91`: f6–8 + f14–15). Son tramos activos separados por un
hueco, no una ventana continua; el script los reporta por separado.

## 7. Límites

- **Un defensor y una semilla.** Todo el empuje medido es Ash/Oswald vs Kim con
  semilla 1. Kim es un personaje alto; el empuje y la altura de contacto pueden
  cambiar con otro defensor.
- **La guardia de pie (`right` solo) no bloquea `91` (5B).** En la corrida
  `lk-block` Kim recibe el golpe (acción 304, 7 de daño, +57) en vez de
  bloquear. Por eso la fila `91` de guardia queda fuera: no es una medida de
  bloqueo. Los normales bajos exigen guardia agachada; esa variante no se
  midió.
- **El empuje de guardia de pesados se mide a través de 47→49→48**, no de una
  sola acción; el máximo se toma sobre toda la reacción. Es correcto para
  «cuánto empuja», pero no separa cuánto aporta cada sub-acción.
- **`world_x` no es cámara.** El escenario no llega a la pared en estas
  corridas, así que el empuje no está recortado por el límite de escenario; aun
  así, un escenario en esquina cambiaría la medida.
- **El censo es estático.** Una caja ofensiva en `Section 10` no prueba
  contacto, daño ni que el runtime use exactamente esos registros; sólo el
  piloto y el spot-check tienen contraste runtime.
- **Sin referencia independiente.** El estático y el runtime proceden del mismo
  corpus y del mismo binario; la coincidencia valida el parser de `Section 10`
  contra el runtime, no una implementación independiente.
- **Ataque único.** No se midieron cadenas, contragolpes, guardia agachada,
  air hit, pared ni interplay con hitstop compartido.

## 8. Evidencia

- Censo: `scripts/census_close_normal_activation.py` (nuevo) y
  `/tmp/opencode/census.json`.
- Corridas Ash: `/tmp/opencode/{lp,lk,hp,hk}-{hit,block,whiff}/events.ndjson`.
- Corridas Oswald: `/tmp/opencode/oscen/{lp,lk,hp,hk}-{hit,whiff}/events.ndjson`.
- Análisis: `/tmp/opencode/analyze2.py` → `/tmp/opencode/{ash,oswald}.json`.
- Datos estáticos: `fs_extracted/0004_0000.UNI` (Ash),
  `fs_extracted/0006_0001.UNI` (Oswald).
- Contexto previo de empuje en esquina: `docs/research/runtime/f4-corner-2026-11-10.md`.
- Semántica de caja activa: `docs/research/runtime/attack-box-active-frames-2026-10-20.md`.
