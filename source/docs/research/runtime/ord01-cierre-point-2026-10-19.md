# ORD-01 cerrado: el campo de miembro activo es team+0x53, no team+3 (2026-10-19)

Base: `dd1eeb2` + cambios locales (`recomp/devices/versus.cpp`,
`recomp/devices/versus_resource_control.h`, `scripts/flycast_ref_log.py`).
Cierra la parte de recomp de ORD-01 ([estudio](estudio-orden-readiness-2026-10-18.md))
y la matriz que quedaba pendiente. La referencia del original
([flycast](flycast-original-ref-2026-10-18.md)) ya había fijado que CAB y CBA son
órdenes válidos; aquí se responde la otra mitad: **por qué el recomp no declaraba
`ready`**.

## 1. Resultado

Matriz ORD-01 ejecutada con `KOFXI_VERSUS_READINESS_TRACE=1`, `KOFXI_C_FUNCS=none`,
`--seed 1 --frames 30 --boot-timeout 12000` (receta del estudio). P1
`ash,oswald,shen-woo`, P2 `oswald,terry,ryo`, líder 1 en ambos lados.

| Run | Binario | ABC | ACB | CAB | CBA |
|---|---|---|---|---|---|
| `ord01-20261019T020135Z-*` | previo al arreglo | ready 5957 | ready 5957 | **timeout** | **timeout** |
| `ord01-20261019T021740Z-*` | con el arreglo | ready 5957 | ready 5957 | ready 5957 | ready 5957 |

Con el arreglo, las cuatro corridas completan 30 frames de pelea y llegan a
`complete` en 5987, mismas cifras que ABC/ACB antes del arreglo. Instrumento:
`scripts/analyze_versus_readiness.py` (0 `errors`, 0 condiciones incumplidas).

## 2. Primera condición divergente antes del arreglo

En la corrida previa, CAB y CBA llegaban a `order_verified=true`, `human=1`,
`point=0`, `expected_char=2` y `selected_char=0` con `selected_action=87`
constante. Es decir: el orden se verificaba bien; lo que no coincidía era **qué
actor consideraba activo el conductor**. En ABC/ACB `expected_char=0` y el
selector devolvía el slot 0, así que el defecto quedaba oculto.

## 3. El byte que el juego usa de verdad

Dos comprobaciones sobre el binario ya descifrado
(`decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…5cc9657`; mapeo
`RAM = offset_archivo + 0x8C00FF00` para el payload):

1. **`team+3` no es un campo del juego.** En todo el segmento de código no existe
   ningún literal `0x8C27CB54` … `0x8C27CB5B` (0 referencias): el programa no lee
   ni escribe `team+0x00..+0x07`. El byte que `versus.cpp` llamaba `point`
   (`kTeam+3`) se quedaba en 0 en ambos lados.
2. **El miembro activo está en `team+0x53`** (= `0x8C27CBA4 + 3`, la base de
   contadores + 3). Aparece en 12 literales del programa, y en particular:
   - `fn_8c074824` lo lee para **colocar** a los luchadores del versus
     (`0x8C07485A`, `0x8C074A52`; stride `0x1F8`).
   - La preparación de la escena lo **escribe** desde el orden confirmado
     (`0x8C075778`: `mov.b r2,@(r0,r1)` con `r0=0x8C27CBA7`).

## 4. Evidencia independiente en el volcado de fallo

Los volcados `failure.ram` de CAB y CBA (16 MB, ignorados por Git) muestran que el
juego **sí había preparado el combate** y con quién:

| Dato | CAB P1 | CBA P1 |
|---|---|---|
| tabla de orden `team+0x78` | `[2,0,1]` | `[2,1,0]` |
| `team+3` (lo que leía el conductor) | 0 | 0 |
| `team+0x53` (miembro activo real) | **2** | **2** |
| actor de slot 2 | char 2 (Shen-woo), acción 0, x=608 | char 2, acción 0, x=608 |
| actor de slot 0 | char 0 (Ash), acción 87, x=128 | char 0, acción 87, x=128 |

`x=608` es la posición de inicio de combate (la misma del point en ABC); `x=128`
es el lateral de banca (`action 87`). Aplicando el byte real sobre el mismo
volcado, el selector devuelve char 2 / acción 0 / x=608 y ambas condiciones de
`ready` (personaje = `order[0]`, acción 0) se cumplen. El «timeout» era un falso
negativo del selector del conductor: la hipótesis **H3 (selector de actor)**, no
H2 (juego atascado).

## 5. Arreglo

- `recomp/devices/versus.cpp`: nuevo `kPoint = 0x53`; `active_object`, la muestra
  (`point`, salud/stun/guard por miembro), el `frame` de arcade y la traza de
  readiness leen `team+kPoint`. Comentario con la atribución de las direcciones.
- `recomp/devices/versus_resource_control.h`: el override de salud del point usa
  `team+0x53`.
- `scripts/flycast_ref_log.py`: `point` se toma de `team+0x53`; `leader` se deriva
  del bit `0x80` de las flags del miembro (el byte crudo `team+0x01` se conserva
  como `leader_byte`).

## 6. Controles

- `ctest -R kofxi`: `kofxi.devices` y `kofxi.resume` pasan (2/2).
- Regresión de orden por defecto: `f4-teams-tag-ko-chain.toml` (2400 frames) con
  el arreglo reproduce **idénticas** las 1200 primeras muestras frente al
  artefacto `artifacts/versus/ko-chain` (mismo `point`/`char_id`/`health`/`actionID`
  mientras el point es el slot 0). La primera diferencia es una **mejora
  esperada**: en el relevo (frame 194) el conductor antiguo devolvía al luchador
  que se retiraba (`point` clavado en 0); el nuevo sigue al entrante
  (`point=1`, Terry, acción 87→0), que es el byte que el motor escribe.
- Los artefactos de la matriz quedan en `artifacts/versus/ord01-*` (ignorados).

## 7. Correcciones a evidencia previa

- Donde el repo decía que el `point` se lee de `team+3` y que «se queda en 0
  durante la retirada» (`docs/research/f4-roster-class-tests-2026-10-11.md`,
  `docs/research/runtime/f4-teams-rules-2026-10-11.md`), el campo correcto es
  `team+0x53`; el «se queda en 0» era el byte equivocado. `team+0x01` (llamado
  `leader`) tampoco es un campo del juego: el líder es el bit `0x80` de las flags
  del miembro.
- `docs/architecture/runtime/runtime-globals.md` §7 deja de tener pendiente el
  offset de `team.point`.

## 8. Límites

- El arreglo se valida con la cadena de escena y el volcado del recomp; no es una
  comparación frame a frame contra el original (sigue abierta en EQ-01/F4). Que el
  recomp prepare el combate y declare `ready` no acredita equivalencia de CPU/RAM.
- La corrida previa que fallaba usaba el binario anterior al arreglo; no se
  reejecutó el original para CAB/CBA en esta sesión.
- `team+0x53` se identificó por dónde lo lee/escribe el programa traducido y por
  los volcados; no se aisló todavía el nombre de gameplay de cada miembro 0/1/2
  más allá de «índice del miembro activo».
