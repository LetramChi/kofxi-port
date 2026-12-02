# Candidato de la accion 66 (tag out) en el selector 0x8C0A4410 — 11 octubre 2026

## 0. Respuesta corta

El tag `x+y` pide la accion 66 escribiendola en la palabra pendiente **`actor+0xF2`**: el unico store
del literal 66 a un campo de luchador en toda la imagen traducida esta en **`0x8C0AFC04`, dentro de
`0x8C0AF75A`** (`build/recomp/games/kofxi/gen/kofxi_part_10.cpp:23216` inicio de funcion, `:24522-24538`
el store; `mov #66,r3` + `mov.w @(242,r1)` + copia a `+0x50C`). El unico candidato documentado que
devuelve el halfword pendiente de `+F2` es **`0x8C07794C`**, que en la tabla de 21 entradas ocupa el
**indice 19 = slot `0x8C12B428`** (tabla base `0x8C12B3DC`). Su gemelo de indice 20
(slot `0x8C12B42C`) es `0x8C07799C`, consumidor de `+F4`.

Con la evidencia del repo, el candidato es:

```
tabla 0x8C12B3DC (21 entradas), indice 19 -> 0x8C12B428 -> 0x8C07794C (consume y devuelve actor+0xF2)
```

**Aviso honesto**: lo que **no** queda fijado con material estatico es *cual de las tres tablas*
esta activa en el frame de la pulsacion. Las tres se eligen por flags del actor
(`actor+0x494` bit 0 -> 6 entradas; si no `actor+0x48C` & 0x00020000 -> 8; si no 21), y ninguna de
las corridas del tag que hay en `artifacts/` se hizo con traza de selector
(`artifacts/versus/f4-teams-tag-order-abc-20261011T225022Z-base/scenario.json` tiene
`"action_selector_trace": ""` y `"versus_selector_flags": ""`). Lo unico medido en el repo es que
en una matriz de inputs 322/360 llamadas eligieron la tabla de 21, 38 la de 6 y **ninguna** la de 8
(`docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md`, seccion "Traza del
selector en cada llamada real"). Por tanto: indice 19 de la tabla de 21 si el actor esta en el
estado por defecto (bit 0 de `+0x494` limpio y bit 0x20000 de `+0x48C` limpio); si no, el experimento
de la seccion 5 lo resuelve en una corrida.

## 1. Las tres tablas (direccion, entradas, y de donde salen)

Elegidas por `uni_8c0a4410` (`decomp/kofxi/src/uni.c:921-947`; declaracion `decomp/kofxi/include/uni.h:160-166`);
los literales estan confirmados en el generado (`build/recomp/games/kofxi/gen/kofxi_part_09.cpp:46886`
(`0x8c12b450`), `:46918` (`0x8c12b430`), `:46935` (`0x8c12b3dc`)). El bucle escribe el byte del
indice en `0x8C3599C0` (store `0x8c0a4460`, `kofxi_part_09.cpp:~46893`), lee `tabla[i*4]` y llama
`tabla[i](actor)`; `-1` (16 bits con signo) continua, cualquier otro valor se devuelve, agotar
devuelve `0xFFFFFFFF`.

| tabla | base | entradas | rango | condicion | slot del candidato 66 |
|---|---|---|---|---|---|
| 21 | `0x8C12B3DC` | 21 | `0x8C12B3DC..0x8C12B42F` | rama por defecto | indice 19 = `0x8C12B428` -> `0x8C07794C` |
| 8 | `0x8C12B430` | 8 | `0x8C12B430..0x8C12B44F` | `actor+0x48C` & `0x00020000` | desconocido (indice 0..7) |
| 6 | `0x8C12B450` | 6 | `0x8C12B450..0x8C12B467` | `actor+0x494` bit 0 | desconocido (indice 0..5) |

Las tres son **contiguas**: 21*4 = 0x54 y `0x8C12B3DC+0x54 = 0x8C12B430`; 8*4 = 0x20 y
`0x8C12B430+0x20 = 0x8C12B450`. Desde `0x8C12B3DC` hasta `0x8C12B468` hay un unico array de 35
punteros a codigo huesped. La region sigue: los selectores hermanos del mismo bloque de despacho
(`decomp/kofxi/src/dispatch_table.c:387-391`) usan tablas a 0x10 una de otra a partir de
`0x8C12B468`: `0x8C0A44B4` -> `0x8C12B468`, `0x8C0A4518` -> `0x8C12B478`, `0x8C0A4580` -> `0x8C12B488`,
`0x8C0A45E4` -> `0x8C12B4A0`/`0x8C12B4B8`, `0x8C0A466C` -> `0x8C12B4C8`, `0x8C0A46D0` -> `0x8C12B4D8`,
`0x8C0A4734` -> `0x8C12B4E8`, y `0x8C12B4F8` se indexa en `0x8C0A4B16`/`0x8C0A4D6C`
(`kofxi_part_09.cpp:47075,47212,47349,47512,47529,47669,47806,47943,49265,49921`); `0x8C0A4390` usa
`0x8C12B3C8` y `0x8C12B3A8` (`:46711,:46728`). Es decir, `0x8C0A4410` no es el unico selector: es el
unico cuyo bloque de 35 punteros esta transcito y volcado en documentos.

## 2. Mapa indice -> funcion huesped que SI se puede afirmar

Fuentes: `docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md` (los indices 19, 20,
12, 13, 14, 8, 9, 10, 7 y el 3/1/2 de A44 estan escritos ahi) y
`recomp/tools/verify_uni_action_selector.cpp:1338-1357` (pares direccion/hoja).

| tabla | indice | slot | funcion | papel |
|---|---|---|---|---|
| 21 | 2 | `0x8C12B3E4` | `0x8C077A44` | gate `+0x49C & 0x08000100`; helper `0x8C080D84` |
| 21 | 7 | `0x8C12B3F8` | `0x8C077AF4` | gate `+0x49C`; llama `0x8C07A920` (helper de estado 0x94) |
| 21 | 8 | `0x8C12B3FC` | `0x8C077BFC` | gate `+0x49C`; helper `0x8C080CD0` |
| 21 | 9 | `0x8C12B400` | `0x8C077C4E` | gate `+0x49C`; helper `0x8C080842`; escribe `+0xF6=2`, `+0x57D=0` |
| 21 | 10 | `0x8C12B404` | `0x8C077CB6` | gate `+0x49C`; helper `0x8C07FFD8` |
| 21 | 12 | `0x8C12B40C` | `0x8C077D12` | gate `+0x49C` y `+0x494` bit 0 limpios; helper `0x8C080034` |
| 21 | 13 | `0x8C12B410` | `0x8C077D82` | gate `+0x49C`; helper `0x8C080DD0` |
| 21 | 14 | `0x8C12B414` | `0x8C078768` | tres puertas; `0x8C0A4B16` + `0x8C0B6440` con accion 37/38 |
| 21 | **19** | **`0x8C12B428`** | **`0x8C07794C`** | **consume/devuelve `actor+0xF2`** (salvo si `+0x494 & 0x08000000`, o si vale 0xFFFF) |
| 21 | 20 | `0x8C12B42C` | `0x8C07799C` | consume `actor+0xF4` |
| 8 | 1 | `0x8C12B434` | `0x8C077A44` | idem |
| 8 | 5 | `0x8C12B444` | `0x8C077AF4` | idem |
| 6 | 2 | `0x8C12B458` | `0x8C0779EC` | gate `+0x49C`; helper `0x8C080A6C` |
| 6 | 3 | `0x8C12B45C` | `0x8C077A44` | idem |

Desconocidos (no hay volcado de la tabla en el repo): 21-> 0,1,3,4,5,6,11,15,16,17,18; 8-> 0,2,3,4,6,7;
6-> 0,1,4,5. `0x8C077B92` no es entrada de tabla (correccion explicita del mismo documento; es helper
anidado de `0x8C077AF4`).

**Nota de metodo**: las tablas viven en la ROM de datos
(`recomp/games/kofxi/extracted/kofxi_payload.bin`, offset de `0x8C12B3DC` = `0x11B3DC`), y en esta
sesion no hay volcado hexadecimal utilizable (el fichero es binario, los selectores de `read` son por
linea y `grep` no hace coincidencia por bytes). Por eso el mapa de arriba procede de documentos y del
verificador, no de leer los punteros.

## 3. Productor: quien pide la accion 66

`fn_8c0af75a`, funcion huesped `0x8C0AF75A..0x8C0AFDA2`
(`build/recomp/games/kofxi/gen/kofxi_part_10.cpp:23216`, `docs/decomp/kofxi/headless_functions.tsv:2466`,
1306 bytes, 453 slots, llamada de forma indirecta: `call_site_inventory.tsv:9604` la llama desde
`0x8C0AF674` dentro de `0x8C0AF3EC`).

Bloque del store (leido del generado, `kofxi_part_10.cpp:24522-24538`):

```
0x8c0afbf6:  +0xF6 = 4                      ; (offset 246)
0x8c0afc00:  r3 = 66
0x8c0afc04:  write16( actor+0xF2, 66 )      ; offset 242  <-- peticion de la accion 66
0x8c0afc0a:  r3 = read16( actor+0xF2 )
0x8c0afc10:  write16( actor+0x50C, r3 )     ; offset 1292, copia espejo
```

y las guardas inmediatas que lo preceden (`:24500-24535`):

```
byte = *( 0x8C27CBCC + ((*(actor+0xDC) & 12) >> 2) * 504 )    ; byte de orden del equipo del lado
slot =  (*(actor+0xDC) & 48) >> 4                              ; ranura del objeto
if (byte == slot) goto 0x8C0AFCAE                              ; nada que hacer: ya es el miembro esperado
... 0x8C0AFB92: if (*(actor+0xF2) != 0 && *(actor+0xF2) != 5) return   ; solo si el hueco esta libre
```

Es decir: es una rama de la maquina de estados del equipo que, cuando el objeto no coincide con el
miembro que marca la tabla de equipo, **pide la accion 66 por `+0xF2`** y la copia a `+0x50C`.

## 4. Evidencia a favor / en contra

**A favor**

1. `0x8C0AFC04` es el unico store del literal 66 a un campo de luchador en las 16 partes del generado.
   Se recorrieron los 16 ficheros `kofxi_part_*.cpp` buscando `static_cast<std::uint32_t>(66)`; el
   resto de coincidencias son offsets de pila (`mov #66,r0` + `@(r0,r15)`), mascaras de graficos
   (`0x8C027182`, `0x8C04226E`, `0x8C04343A`) y parametros de llamada (`0x8C0CB1B4`, `0x8C107D42`,
   `0x8C1083F4`). El unico otro store de 66 a memoria con otro proposito es `0x8C0DCFE6`, que escribe
   en `*(r4+256+r5*8)` (una tabla de registros de otro subsistema, 0x8C0DCFCA..0x8C0DD006).
2. `0x8C07794C` consume `+F2` (lo reemplaza por `0xFFFF` y devuelve el valor viejo con signo) salvo
   si `actor+0x494 & 0x08000000`; esta verificado en C y en SH-4
   (`docs/research/runtime/ash-input-action-selector-manual-c-2026-10-09.md:73-78`;
   `recomp/tools/verify_uni_action_selector.cpp:1339-1340`;
   `recomp/devices/uni_manual.cpp:424-446`, override `uni_action_candidate_consume_pending_f2`).
   Dentro de la tabla de 21 solo los indices 19 y 20 consumen palabras pendientes (+F2 y +F4):
   ningun otro candidato documentado devuelve 66 sin preguntar a otro subsistema.
3. La rama del store es de equipo (lee el byte de orden `0x8C27CBCC + lado*504`, que es
   `team+0x78` de `docs/research/runtime/f4-teams-bodies-2026-10-11.md:26-28`), lo que encaja con
   "accion 66 = tag out" sin ser prueba de ello.
4. Coherencia de arquitectura: los candidatos de las tres tablas son decodificadores de input que
   devuelven ids de accion inmediatos (61/62/70 en `0x8C080910/93A/9C0`, `kofxi_part_07.cpp:23503-23793`)
   o consumen peticiones de otros subsistemas; 66 no aparece como inmediato en ninguna funcion de
   input, asi que tiene que llegar por dato (`+F2`) o por tabla.

**En contra / abierto**

1. **No hay traza del tag en disco**: los escenarios del tag (`artifacts/versus/f4-teams-tag-order-abc-*`,
   `f4-teams-tag-order-acb-*`, `versus-nointerp/f4-teams-tag-*`) se corrieron con
   `action_selector_trace = ""` y `versus_selector_flags = ""`, luego **no** hay observacion de
   `candidate_table_size` en el frame de la pulsacion.
2. Nada en el repo volca las tablas de 6 y 8 entradas; si en el frame de la pulsacion el actor
   tuviera `+0x494` bit 0 puesto, la tabla seria la de 6 y el consumidor de `+F2` estaria en un indice
   desconocido de esa tabla (o no estar alli, y el 66 pendiente quedaria esperando: prediccion
   falsable del experimento).
3. El indice 19 solo se ha visto en tablas de 21 entradas (capturas de Ash); el candidato 19 no se ha
   ejercitado nunca devolviendo 66 en una ruta de juego, solo consumiendo `0xF2/0xFFFF` y `0` en los
   snapshots de contacto.
4. No se ha descartado que el `66` llegue tambien por la via del script UNI (`sec4_entry 48`) a
   traves de `0x8C06E3A8` sin pasar por `+F2`; no hay evidencia de esa via, pero tampoco un negativo.
5. La cadena completa de guardas de `0x8C0AF75A` hasta el store (que boton/estado la abre) no esta
   trazada: se ha leido el bloque del store y sus guardas inmediatas, no el grafo entero de la
   funcion (1,3 KB, 13 call sites indirectos).

## 5. Experimento decisivo (barato, con el utillaje que ya existe)

Metodo obligatorio de comparacion (`f4-timing-tag-route-2026-10-11.md`, "metodo verificado"): linea
base pura `KOFXI_C_FUNCS=none` y comprobacion en stderr de `kofxi C override: translated baseline
selected` con **cero** lineas `C override selected`.

**Paso 1 — que tabla (sin tocar codigo).** `candidate_table_size` ya se publica por frame y por
jugador cuando se pide (`recomp/devices/versus.cpp:286-296`;
`docs/research/runtime/f4-roster-class-tests-2026-10-11.md:45`, salida O3):

```sh
KOFXI_C_FUNCS=none KOFXI_VERSUS_SELECTOR_FLAGS=1 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-teams-tag-isolated.toml \
  --out artifacts/versus/tag-a66-tablesize
```

Leer `events.ndjson`: para el objeto del P1, la serie de `actionID` (66 debe aparecer despues del
frame 20) y `candidate_table_size` en esos frames. Regla: **21** confirma la tabla de 21 (=> indice 19);
**6** refuta el indice 19 y abre el volcado de la tabla de 6; **8** seria la primera activacion natural
del gate `+0x48C & 0x20000`.

**Paso 2 — indice ganador y actor (sin tocar codigo).** El gancho de instantanea se dispara sobre el
PC del store del codigo traducido (`recomp/devices/uni_probe.cpp:107-116`, `:218-227`), asi que con los
cuerpos C apagados el store del indice (`0x8c0a4460`) se captura con la foto de registros completa
(formato `entry-*.json`: `context.r[]`, `context.pc`, `frame`):

```sh
KOFXI_C_FUNCS=none KOFXI_UNI_PROBE_DIR=artifacts/versus/tag-a66-probe \
KOFXI_UNI_RELATIVE=1 KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8c0a4460 \
KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=200 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-teams-tag-isolated.toml \
  --out artifacts/versus/tag-a66-index
```

En la instantanea: `r[1]` = indice que se escribe en `0x8C3599C0`, y el actor es
`u32` en `context.r[15] + 16` (el store es `mov.b r1,@r3` con `r3 = 0x8C3599C0`). Se espera
`r[1] == 19` en el frame de la pulsacion (+1/+2); si sale otro indice, ese es el candidato real y el
66 habra llegado por otra palabra pendiente.

**Paso 3 — confirmar el productor en la ruta del tag (sin tocar codigo).** Mismo gancho sobre el store
de 66:

```sh
KOFXI_C_FUNCS=none KOFXI_UNI_PROBE_DIR=artifacts/versus/tag-a66-producer \
KOFXI_UNI_RELATIVE=1 KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8c0afc04 \
KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=50 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-teams-tag-isolated.toml \
  --out artifacts/versus/tag-a66-write
```

La instantanea debe dar `r[1]` = actor, `r[3]` = 66 y `r[0]` = 242, en el frame justo antes del frame
en que aparece el indice 19. Si **no** aparece ninguna captura de `0x8C0AFC04` en el escenario del tag,
la hipotesis "el 66 se pide por `+F2`" cae en esa ruta (y el candidato de la seccion 0 deja de serlo).

**Control cruzado (opcional, 1 corrida)**: repetir el paso 2 con
`recomp/scenarios/f4-input-priority-isolated-ab.toml` (`a+b`, que tambien produce 66): mismo indice
esperado, lo que probaria que las dos combinaciones designadas convergen en el mismo candidato.

**Si el paso 1 da tabla de 6 (o de 8)**: no hay volcado de esa tabla en el repo. El volcado mas barato
es un parche de 3 lineas en `decomp/kofxi/src/uni.c:938` (imprimir `target` en cada iteracion) con el
body `uni_8c0a4410` activo y una corrida del mismo escenario; alternativamente volcar los 35 punteros
desde `0x8C12B3DC` con cualquier herramienta que lea bytes del `kofxi_payload.bin`.

## 6. Limites

- Un personaje y un guion (Ash de P1, `x+y` en el frame 20). La tabla elegida depende de dos bits de
  estado del actor y puede diferir en aire, hitstun o durante otra accion.
- El documento no afirma que 0x8C07794C devuelva 66 en una captura viva; afirma que es el unico
  candidato que puede devolver el 66 que `0x8C0AF75A` escribe en `+0xF2`, y que las otras dos tablas
  no tienen consumidor de `+F2` identificado.
- No cierra el cuerpo C de la accion 66 (script `sec4_entry 48`), que sigue pendiente como dice
  `docs/research/runtime/f4-teams-bodies-2026-10-11.md:60-63`.

## 5. Intento de confirmacion dinamica del indice (12 octubre 2026): no cierra, y por que

Se intento confirmar con una corrida que el indice 19 es el que pide la accion 66, usando la traza
del selector (`KOFXI_UNI_ACTION_SELECTOR_TRACE`). Tres cosas medidas, y el resultado **no confirma ni
refuta** la identificacion estatica:

1. **La traza estaba mirando la instruccion equivocada.** Su condicion era
   `store_pc == 0x8C0A4414 && size == 4`, y en el codigo generado `0x8C0A4414` es
   `mov.l r4,@(16,r15)` - el *store del argumento en la pila*, en el prologo de `0x8C0A4410` -, no el
   indice. El indice se escribe en **`0x8C0A43C0`** (`mov.b r1,@r3` con `r3 = 0x8C3599C0`), justo
   antes del `shll2` que indexa la tabla, y eso si esta en el generado
   (`build/recomp/games/kofxi/gen/kofxi.cpp`). Con la direccion antigua la traza disparaba 369 veces
   -una por invocacion del selector, desde su prologo-, lo que ademas explica por que el recuento de
   `322/360` de `ash-input-action-selector-manual-c-2026-10-09.md` mide invocaciones y no iteraciones.
2. **Con la direccion corregida y `size == 1` la traza no dispara** en la corrida de prueba
   (`artifacts/versus/sel4/`, `KOFXI_C_FUNCS=none`, sonda armada con `--uni-probe`, 200 frames, el
   guion de tag que pulsa `x+y` en el frame 20). Entradas del selector: **0**.
3. **La tabla activa si queda confirmada**: en la corrida con el selector en C
   (`artifacts/versus/selector-index2/uni-probe/events.ndjson`) las 369 entradas traen
   `candidate_table_size = 21` **en las 369**, que es lo que la estatica ya decia.

Las dos explicaciones posibles del punto 2, sin decidir cual: que el store del indice **no llegue a
ejecutarse** en la ruta del guion (p. ej. el selector salga antes de escribir), o que el gancho no
vea los stores de un byte (`write8_at`) igual que ve los de cuatro. Cerrarlo pide o registrar el
`addr` de todos los stores de la funcion para ver si `0x8C3599C0` aparece, o registrar el valor que
el selector *devuelve* en vez del que escribe.

**Estado del candidato**: la identificacion sigue apoyada en la evidencia estatica (el unico store
del literal 66 a un campo de luchador, y el unico consumidor de la palabra pendiente `actor+0xF2`),
que es fuerte, pero **no** tiene confirmacion dinamica todavia. El indice 19 no se da por confirmado.

## 6. La cadena, medida: la elige el candidato 8, no el 19 (12 octubre 2026)

Con la traza del selector corregida (el store del indice esta en `0x8C0A4460`, no en `0x8C0A4414`
ni en `0x8C0A43C0`; y el actor hay que leerlo de `sp+16`, porque `r4` no se recarga hasta
`0x8C0A446A`, justo antes del `jsr` que llama al candidato), la corrida del guion de tag
(`artifacts/versus/sel5/`, `recomp/scenarios/f4-teams-tag-order-abc.toml`, pulsacion de `x+y` en el
frame 20 de pelea) da 7734 entradas y el cuadro siguiente:

| frame de pelea | accion del P1 | candidatos recorridos | ultimo indice escrito |
|---|---|---|---|
| 16..21 | 0 | 21 | 20 (recorre la tabla entera: nadie acepta) |
| **22** | 0 | **9** | **8** |
| **23** | **66** | - | - |

Es decir: **en la pulsacion del tag el recorrido se detiene en el indice 8**, y la accion **66**
aparece en el frame siguiente al detenerse (dos despues de la pulsacion, que es el «pulsa+3» ya
documentado). El C recuperado lo confirma: `0x8C077BFC` esta etiquetado como «candidate 8 in the
21-entry table; shares the +49C gate» (`decomp/kofxi/src/uni.c:3756`).

**Correccion de la seccion 0.** Aquella respuesta corta decia que el tag lo pide el indice 19
(`0x8C07794C`). **Es falso como eleccion**: el 19 es el candidato que *consume* la palabra pendiente
`actor+0xF2` (unico consumidor, y el unico store del literal 66 va ahi), pero **no** el que decide.
La cadena medida es: pulsar `x+y` -> el selector recorre la tabla y **se detiene en el candidato 8**
(`0x8C077BFC`) -> la accion **66** entra en el frame siguiente.

Lo que sigue sin medir es **que devuelve exactamente** el candidato 8 y como ese valor llega a la
accion 66; la traza ya da el punto de partida y un registro del valor devuelto lo cerraria.

## 7. La cadena completa, con el selector leido

El selector recuperado (`uni_8c0a4410`, `decomp/kofxi/src/uni.c:921`) explica el resto:

```c
uint32_t index = 0u;
while (index < count) {
    hal_mem_write8(0x8C3599C0u, (uint8_t)index);          // el indice que la traza registra
    const uint32_t target = hal_mem_read32(table + index * 4u);
    const uint32_t status = uni_sec4_original_call(calls, target, 1u, actor, 0u, 0u);
    if ((int16_t)status != (int16_t)-1)                    // -1 es «sigue»
        return (uint32_t)(int32_t)(int16_t)status;         // cualquier otra cosa es la accion
    index += 1u;
}
return 0xFFFFFFFFu;
```

Dos consecuencias:

1. **El valor que devuelve el candidato ES el indice de accion** (signo-extendido a 16 bits), y el
   bucle se corta en el **primero que devuelve algo distinto de -1**: exactamente lo medido (frame
   22: el recorrido para tras 9 candidatos, indices 0..8; frame 23: la accion del P1 es 66).
2. **Medido, no deducido**: el candidato 8 **devuelve 66**. Registrando el retorno de cada
   candidato (`0x8C0A4470`, `mov.w r0,@(14,r15)`, con el indice en `sp+8` y el actor en `sp+16`;
   `artifacts/versus/sel6/uni-probe/events.ndjson`) la corrida del guion de tag da 7735 resultados y
   el cuadro es inequivoco:

   | frame de pelea | recorrido | status de los candidatos |
   |---|---|---|
   | 16..21 | indices 0..20 | todos `65535` = `-1`, el «sigue» |
   | **22** | indices 0..7 y **8** | todos `-1` salvo el **8, que devuelve 66** |
   | 23 en adelante | indices 0..20 | todos `-1` (la accion ya es 66) |

   Los otros valores que aparecen en la corrida (`67`, `89`, `95`, `0`) son las demas pulsaciones
   del guion (`b` en el 75, `a` en el 100 y `b` en el 160, y el arranque), lo que confirma que el
   registro capta la eleccion de cada pulsacion y no solo la del tag.

Cadena: pulsar `x+y` -> el selector recorre la tabla de 21 -> el candidato 8 (via `0x8C080CD0`)
devuelve 66 -> el bucle devuelve ese 66 -> el llamante lo usa como accion.

## 8. El lado del consumidor, leido en el driver (12 octubre 2026)

Faltaba quien convierte el retorno del selector en el campo de accion. Esta en el driver
`uni_8c075a2c` (`0x8C075A2C`, `decomp/kofxi/src/uni.c:958`), que es codigo C recuperado y por tanto
legible sin instrumentar:

```c
const uint32_t selected = uni_sec4_original_call(calls, 0x8C0A4410u, 1u, context, 0u, 0u);
if ((int16_t)selected != -1) {
    const uint32_t flags = uni_sec4_original_call(calls, 0x8C0A42C8u, 1u,
        hal_mem_read32(context + 220u), 0u, 0u);
    if ((flags & 0x2020u) != 0u) {
        hal_mem_write16(context + 244u, (uint16_t)(int16_t)selected);   // +0xF4
    } else {
        hal_mem_write16(context + 240u, (uint16_t)(int16_t)selected);   // +0xF0, pendiente
        (void)uni_sec4_original_call(calls, 0x8C06E3A8u, 1u, context, 0u, 0u);   // update transcrito
    }
}
```

Es decir: **el retorno del selector se escribe en `context+240` (`+0xF0`) o `context+244` (`+0xF4`)
segun los flags de estado `& 0x2020`**, y por el camino de `+0xF0` ademas se llama al update
`0x8C06E3A8` (transcrito y verificado). El llamante real es este: `0x8C075952`, el otro candidato
que aparecia cerca, es solo un envoltorio que llama a `0x8C0DC6B4`.

**Cadena completa, cerrada por los dos lados:**

| paso | evidencia |
|---|---|
| pulsar `x+y` | guion `f4-teams-tag-order-abc.toml`, accion 66 en el frame 23 |
| el selector recorre la tabla de 21 | traza: 7734 entradas, todas con tabla 21 |
| se detiene en el indice 8 | traza: 9 candidatos en el frame 22 |
| **el candidato 8 devuelve 66** | **medido** con el retorno de cada candidato (`0x8C0A4470`) |
| el driver lo guarda en `+0xF0`/`+0xF4` | leido en el C de `uni_8c075a2c` (lineas 977-987) |
| la accion es 66 | medido en la muestra |

Lo unico que no esta registrado en traza es el store concreto del driver, pero es codigo C
recuperado: su entrada (el retorno del selector) esta medida y el camino es determinista. Queda como
verificacion opcional registrar ese store, no como incognita.
