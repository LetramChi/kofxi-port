# R03 — primera evidencia runtime del despacho de extras UNI (10-nov-2026)

**Alcance:** ejecutar en headless el despacho de la tabla de extras
`0x8C12A7E0` desde una ruta natural de Ash y, con una intervención dirigida
sobre el u16 del stream, alcanzar los slots 8, A y E. **Resultado:** el
backdash natural de Ash (`actionID 35`, anim `[39,40,41]`) alcanza el registro
`anim40/seq0` con `xflags=0x8064` y despacha por **slot 6 y slot 4**, no por
slot 8. El slot 8 solo se alcanza forzando el u16 a `0x0080`; entonces se
observan `read_pc=0x8C083402`, `address=0x8C12A800`, `value=0x8C083D80` y
`guest_call 0x8C083D80` desde `0x8C08340A`. A y E se alcanzan igual con
`0x000A` y `0x000E`.

## Identidad

| Dato | Valor |
|---|---|
| Commit | `ba69be677f36141f782893e92cfa412a24fc0c80` |
| Submódulo dream-recomp | `51a148c7bf9191fa8593e707c4996cf887076b33` |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `b29a6175da81d6220943110a040d8eb9c3fd0ee8718cc7064a6cb698bf7d6fc3` |
| ROM descifrada | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| UNI de Ash | `fs_extracted/0004_0000.UNI`, SHA-256 `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9` |
| Sec10 de Ash | SHA-256 `58718dc4e74125aabc3ac046fbff86aae66501ca7aba599ac559162308e97a76`, 110208 B |
| Ejecución | headless, `--no-audio`, sin ventana |

## Corrección del selector: `0x8064` no es el slot 8

El parser extrae los dos índices de los bits 4-7 y 0-3 del u16, no del byte
alto:

- `0x8C08338A`: `and #240,r0` (`0x00F0`), `shad` → índice alto = `(x & 0xF0) >> 4`;
- `0x8C08339E`: `and #15,r0` → índice bajo = `x & 0x0F`.

Por tanto `0x8064` selecciona **6** y **4**. El slot 8 exigiría bits 4-7 = 8
(`0x0080`, `0x4080`, `0x8080`, `0xC080`). El censo de los 43 sidecars
(174015 registros Sec10) no contiene ningún registro con nibble alto o bajo
mayor que 7:

| Nibble | Valores usados (43 UNI) |
|---|---|
| alto (bits 4-7) | `{0:78691, 1:9341, 2:3747, 3:3702, 4:235, 5:2541, 6:3198, 7:72560}` |
| bajo (bits 0-3) | `{0:82641, 1:11047, 2:889, 3:1066, 4:5516, 5:2330, 6:46, 7:70480}` |

Los 8-F no son alcanzables desde ningún registro de los UNI originales. El
"slot 8 (282 registros de Ash)" del informe anterior es el **bucket por byte
alto `0x80xx`**; esos 282 registros de Ash se reparten en pares
`(0,0):114, (0,1):2, (1,1):56, (2,2):2, (3,3):10, (3,4):20, (6,0):4, (6,1):3, (6,4):61, (6,6):1, (7,7):9`,
ninguno con índice 8. `0x8064` aparece 61 veces en Ash y siempre despacha 6/4.

El registro citado en el encargo como "offset 0x5750" no es el registro de
animación: `0x5750` (22352) es un `tile_ref` de Sec11 (descriptor 479). El
registro real es `anim40/seq0` en offset **Sec10-relativo `0x1E5E` (7774)**;
su u16 `xflags` está en **`0x1E70` (7792)** y el payload de 12 B empieza en
`0x1E7E` (7806). La dirección `0x8C12A828` que la nota previa esperaba para A
tampoco es una entrada de la tabla: el slot A es `0x8C12A808`.

## Receta

### 1. Backdash natural (control)

```sh
KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe \
KOFXI_UNI_RELATIVE=1 \
KOFXI_UNI_READ_RANGE=8c12a7e0:8c12a820 \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/r03-slot8-ash-backdash-natural-2026-11-10.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out artifacts/r03-slot8-2026-11-10/natural-read
```

El escenario hace dos pulsos de `left` de 2 frames en los frames de pelea 84 y
87 (`jump-dash-neutral.toml` usa el mismo patrón). La pelea arranca en el frame
absoluto 5969; el backdash entra en el frame de pelea 90 (absoluto 6059) y
termina en el 109/110.

Para capturar también las llamadas a handlers se repitió la misma corrida con
`KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe-natural-calls` y
`KOFXI_UNI_TRACE_CALLS=8c083a70,8c083afc,8c083c20,8c083d80,8c083ea4,8c084c86,8c095110`
(salida `natural-calls`). Las lecturas del rango fueron idénticas a
`natural-read`.

### 2. Base runtime de Sec10

```sh
KOFXI_UNI_PROBE_DIR=artifacts/r03-slot8-2026-11-10/probe-sec10 \
KOFXI_UNI_RELATIVE=1 KOFXI_UNI_OBJECT_BYTES=16 KOFXI_UNI_OBJECT_EVERY=1 \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/r03-slot8-sec10-mapping-2026-11-10.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out artifacts/r03-slot8-2026-11-10/mapping
```

Salida: `mapping section=10 ram_offset=13841952` (`0xD33620`), es decir
**Sec10 = `0x8CD33620`**. El u16 del stream queda en
`0x8CD33620 + 0x1E70 = 0x8CD35490`; `state+0x10` está en `0x8C197394` y el
objeto de P1 en `0x8C19711C`.

### 3. Forzado del u16 del stream (slots 8/A/E)

Se usa la ruta existente `KOFXI_RAM_POKE` sobre la **copia del registro en
RAM**, no sobre `state+0x10`. El valor se sostiene desde el frame absoluto
6000, antes del primer parseo de `anim40` en el frame 6062:

```sh
KOFXI_RAM_POKE=8cd35490:0x80:16@6000+   # slot 8
KOFXI_RAM_POKE=8cd35490:0x0A:16@6000+   # slot A
KOFXI_RAM_POKE=8cd35490:0x0E:16@6000+   # slot E
KOFXI_UNI_TRACE_CALLS=8c083d80,8c083ea4,8c084c86,8c095110
```

Cada corrida usa su propio `KOFXI_UNI_PROBE_DIR` (`probe-slot8`, `probe-A`,
`probe-E`), el mismo escenario natural y el mismo rango
`8c12a7e0:8c12a820`. La captura de frame 93 confirma en RAM
`xflags=0x0080/0x000A/0x000E` y `state+0x10` con el mismo valor. El log de
arranque imprime `kofxi ram poke: 8CD35490 <- 128 (16 bits) at frame 6000`.

## Resultados

Frame absoluto 6062 = frame de pelea 93. En las tres corridas forzadas el
objeto es Ash (`r5=0x8C19711C`, `r7=0x8C19711C`; en el natural el `r5` de la
lectura alta es `0x8C1973D0 = 0x8C19711C + 0x2B4`).

| Corrida | xflags | `read_pc` | `address` | `value` (tabla) | `guest_call` target / caller / `r6` |
|---|---|---:|---:|---:|---|
| natural | `0x8064` | `0x8C083402` | `0x8C12A7F8` (slot 6) | `0x8C083C20` | `0x8C083C20` / `0x8C08340A` / 1 |
| natural | `0x8064` | `0x8C08341E` | `0x8C12A7F0` (slot 4) | `0x8C083AFC` | `0x8C083AFC` / `0x8C083426` / 2 |
| slot 8 | `0x0080` | `0x8C083402` | **`0x8C12A800`** | **`0x8C083D80`** | **`0x8C083D80` / `0x8C08340A` / 1** |
| A | `0x000A` | `0x8C08341E` | `0x8C12A808` | `0x8C083EA4` | `0x8C083EA4` / `0x8C083426` / 2 |
| E | `0x000E` | `0x8C08341E` | `0x8C12A818` | `0x8C084C86` | `0x8C084C86` / `0x8C083426` / 2 |
| E (helper) | `0x000E` | — | — | — | `0x8C095110` / `0x8C084CA6` / 2 |

Conteos de lecturas del rango (natural): `0x8C12A7E0:158`, `0x8C12A7E4:338`,
`0x8C12A7EC:2`, `0x8C12A7F0:1`, `0x8C12A7F8:1`. En las corridas forzadas se
sustituye el par 6/4 por el par forzado y desaparece la lectura del otro slot;
no hay lecturas de slot 8 en la corrida natural.

La corrida natural con `KOFXI_UNI_TRACE_CALLS` registró 12 entradas
`guest_call`; en el frame 6062 las dos de Ash son `0x8C083C20` desde
`0x8C08340A` (`r6=1`, `r4=0x8CD3549E`) y `0x8C083AFC` desde `0x8C083426`
(`r6=2`, `r4=0x8CD354A2`). Ninguna entrada es `0x8C083D80`.

La llamada al helper de E recibe `r4=0xFFFFF600`: es el s16 de
`0x8CD3549E` (`00 F6`, `0xF600`), el inicio del payload original de 12 B.
Confirma que el cuerpo de E se ejecutó, no solo el despacho.

## Efecto observable

- **Natural:** `actionID 35` en los frames de pelea 90-109 y vuelta a idle en
  el 110. Las capturas muestran `anim_ptr=0x8CDC3456`, `frame_word 106 → 107 →
  108` y el cursor avanzando (frames 89/93/99). Es el control natural del
  registro `0x8064`.
- **Forzado 8/A/E:** `actionID 35` permanece hasta al menos el frame de pelea
  130 y el estado de animación diverge (`anim_ptr=0x8CDC345A`,
  `frame_word=0` en la captura 99 del forzado 8). La causa es que el poke
  cambia el u16 que decide el despacho, pero los bytes y la frontera del
  registro original de 12 B no cambian; el parser consume el payload con otra
  anchura y el estado de animación diverge. Es una prueba de
  despacho/ejecución, **no** de semántica ni de efecto de juego.
- Un forzado previo de la petición `+0xF4` (`resource_controls`, Ash acción 35)
  dejó `actionID=35` pero con `anim_ptr=0x8CDC3456` y `frame_word=106`
  congelados: no llegó a `anim40`. El backdash natural sí lo alcanza. Por eso
  el control válido es el input de doble atrás, no el forzado de la petición.

## Límites

- Las corridas 8/A/E son intervenciones dirigidas con `KOFXI_RAM_POKE`; no
  son juego natural. Los tres slots no aparecen en ningún `xflags` de los 43
  UNI, así que su alcance runtime es forzado por construcción.
- El poke solo demuestra despacho y entrada al handler. No atribuye
  significado a los bytes del payload, no mide el consumidor posterior y no
  prueba renderizado, física ni efecto de juego.
- La frontera y los bytes del payload del registro no se reescriben: solo
  cambia el u16 de despacho, así que el parser consume el payload con otra
  anchura y los handlers forzados leen bytes del registro original o de su
  cola (E recibe `0xFFFFF600` del s16 en `0x8CD3549E`). No usar esos valores
  como contrato.
- Una sola semilla, equipo y duración (160 frames). No cubre variantes,
  jefes, corrupción ni los slots 9/B/F.
- El observador `KOFXI_UNI_READ_RANGE` comparte el contador `p->reads` con las
  coincidencias de sección; con las secciones reales se agotó a 200000 antes
  del frame 6062 y dejó de emitir lecturas del rango. Las corridas válidas usan
  un `KOFXI_UNI_PROBE_DIR` mínimo con firmas de 16 B que no coinciden en RAM.
- No se usó Mac, Flycast, Dojo ni referencia externa; todo es recomp headless
  sobre la ROM original.
- El binario es el build headless compartido (`b29a6175…`), no una compilación
  aislada de este informe. El árbol de trabajo contiene cambios de otros
  slices (R01/R02) que no se tocaron aquí; la identidad del binario y de la ROM
  es la que fija la tabla de arriba.

## Evidencia

- JSON: [`r03-slot8-runtime-2026-11-10.json`](r03-slot8-runtime-2026-11-10.json).
- Artefactos: `artifacts/r03-slot8-2026-11-10/` (`natural-read`,
  `mapping`, `forced-slot8`, `forced-A`, `forced-E`, `natural-calls`,
  `forced-action-run.json`, `natural-backdash-run.json`,
  `forced-xflags-runs.json`). El directorio `artifacts/` está ignorado por git.
- Escenarios: `recomp/scenarios/r03-slot8-ash-backdash-natural-2026-11-10.toml`,
  `recomp/scenarios/r03-slot8-sec10-mapping-2026-11-10.toml` y
  `recomp/scenarios/r03-slot8-ash-backdash-2026-11-10.toml` (forzado previo de
  `+0xF4`, usado solo como control negativo).
- Código generado: `build/recomp-docker/games/kofxi/gen/kofxi.cpp:604168-604203`
  (lecturas de tabla), `:603108-603116` (store `state+0x10`),
  `:607443` (handler A), `:611955` (handler E).
- Sidecar: `docs/research/uni-mapped/0004_0000.UNI.mapped.json`
  (`anim40/seq0`, `offset 7774`, `xflags 0x8064`, `extra_hex` de 12 B).
