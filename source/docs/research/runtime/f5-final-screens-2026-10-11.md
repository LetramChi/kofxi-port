# Pantallas de escena al salir del combate: qué se mide y qué no (12 octubre 2026)

Documento sobre dos valores de escena que aparecen al cerrarse un combate de versus, escrito después
de que una versión anterior de `f5-arcade-flow-2026-10-11.md` los etiquetara mal. Convención: se
citan direcciones y documentos que ya existen en el repositorio; lo no observado va marcado
`[INFERENCE]` o directamente como no establecido.

## 1. El empaquetado del valor de escena

El campo `scene` es un long de 4 bytes en `0x27CB64` que empaqueta **dos words adyacentes**:

```text
scene (long en 0x27CB64) = (word[0x27CB66] << 16) | word[0x27CB64]
scene_word_27cb64        = scene & 0xFFFF
adjacent_word_27cb66     = scene >> 16
```

Es la forma en que el índice de las capturas de arcade lo registra (`scene_word_27cb64` y
`adjacent_word_27cb66`). La rutina que mueve el par es `0x8C0950CC` (`uni_8c0950cc`,
`decomp/kofxi/src/uni.c:277-283`): lee `0x27CB64` y escribe el nuevo valor.

Valores relevantes:

| long | word baja (`0x27CB64`) | word alta (`0x27CB66`) |
|---|---|---|
| `50463491` | `0x0303` (771) | `0x0302` (770) |
| `50529030` | `0x0306` (774) | `0x0303` (771) |
| `50724869` | `0x0005` (5) | `0x0306` (774) |
| `328193` | `0x0201` (513) | `0x0005` (5) |
| `33620736` | `0x0300` (768) | `0x0201` (513) |
| `50332417` | `0x0301` (769) | `0x0300` (768) |

(Los tres primeros valores de la tabla se corrigieron tras comprobar la aritmetica con un calculo
explicito: `50463491 = 0x03020303`, `33620736 = 0x02010300` y `50332417 = 0x03000301`. Estaban mal
transcritos a mano.)

## 2. Lo que se mide

De `recomp/scenarios/f4-ai-match-timeout.toml` (sin input, `artifacts/versus/match-test/`) y
`recomp/scenarios/f4-ai-match-return.toml` (con input del jugador 1 desde el frame 730,
`artifacts/versus/match-return/`):

| frame | escena | con input | lectura acotada |
|---|---|---|---|
| 0..432 | `50463491` | igual | combate |
| 433 | `50529030` | igual | tras el flag de fin de ronda por tiempo (frame 137) |
| 721 / 724 | `50724869` / `328193` | igual | el juego sale del combate y **se queda** 1676 muestras sin input |
| 917 | - | `33620736` | **cambia** al pulsar |
| 1218 | - | `50332417` | vuelve a cambiar |

Es decir: el combate se cierra con un final de ronda por tiempo, el juego sale a una pantalla donde
sin input no pasa nada, y **con input la escena cambia** a valores que el índice de arcade también
registra (`33620736` en su segmento de logos/attract, `50332417` en el de menús), luego son escenas
del juego y no un estado propio de versus.

## 3. Lo que **no** está establecido

- **Qué pantalla es `328193`.** El repositorio descarta explícitamente que `0x0201` baste para
  identificar Player Select: `docs/research/runtime/arcade-entry-2026-09-23.md:44-51` dice que «La
  evidencia **sí descarta** que `0x0201` sea suficiente para identificar Player Select, porque
  `0x0201` ya fue observado durante la pelea demo Benimaru–Terry», y deja la etiqueta visual
  pendiente de una captura. Una versión anterior de este trabajo afirmó lo contrario y estaba
  equivocada.
- **Qué escenas son las de victoria, derrota, continue, final o retorno a menús.** El índice de las
  capturas de arcade **no contiene** ningún valor que corresponda a esas pantallas: las dos capturas
  terminan por tiempo y `positive_to_zero_health = 0` en la primera. Por tanto `50724869` y `328193`
  **no** son esas pantallas, y no se puede asignar ninguna etiqueta de resultado con este material.
- **`33620736`.** Este mismo proyecto lo etiqueta como logos/attract en
  `f5-arcade-flow-2026-10-11.md` sección 1, que es coherente con que el juego vuelva al arranque de
  la presentación y no a un menú interactivo; llamarlo «menú» no está sostenido.

> **Actualización 2026-10-18.** La captura visual pendiente ya existe
> ([f1-pantallas-render-headless-2026-10-18.md](f1-pantallas-render-headless-2026-10-18.md)):
> `0x0201` es la pantalla de **arranque/copyright** (`© SNK PLAYMORE`), y
> `328193` = `(0x0005 << 16) | 0x0201`, el **retorno al arranque tras el final**,
> no una pantalla de resultado ni Player Select.
>
> **Actualización 2026-10-19**
> ([obs01-pantallas-pendientes-2026-10-19.md](obs01-pantallas-pendientes-2026-10-19.md)):
> `0x0201` es la cabecera de **atractivo** (logo *KOF XI* + `© SNK PLAYMORE` +
> `CREDITS`), y desde la propia ruta de timeout de vs (`f4-ai-match-return.toml`)
> se captura la cadena con input: `0x0201` (pelea 724) → `0x0300`
> `INSERT COIN(S)` (917, con `start`) → `0x0301` selección (1218, con `A`). Es
> decir, el combate cerrado por tiempo **vuelve al arranque del juego**, no a un
> menú interactivo; el comentario del escenario que decía «Player Select» estaba
> mal y se corrigió. `0x0005` es una **transición negra de dos frames** (1
> polígono, sin textura), no una pantalla.

Lo que las corridas acreditan son **cambios de escena y que el input los produce**. Nada más.

## 4. Los experimentos que lo cerrarían

Ordenados por coste, sin recompilar ninguno (el binario y el escenario ya existen):

1. **E1 — probar si `328193` es interactiva.** `f4-ai-match-return.toml` ya lo hace: pulsa
   confirmaciones desde el frame 730 y la escena cambia. Falta prolongar la corrida y observar si la
   cadena de escenas recorre una selección de personaje/escenario (`0x0300`/`0x0301`/`0x0302`) o si
   es un bucle de presentación. Observable: `scene` por frame.
2. **E2 — ver quién escribe el word que precede a `50724869`.** Con la sonda de escena ya existente
   (`--trace-scene-dispatches`, `docs/research/runtime/f4-scene-dispatch-trace-2026-10-10.md`) sobre
   la corrida de versus, ventana 700..760: comprobar entrada al dispatcher `0x8C0CD9C4`, registro
   del callback `0x8C0D1D60` y el store del setter `0x8C0950CC` con `r4` = el word pedido. Es el
   camino causal, y distingue «pantalla nueva» de «cambio interno de estado».
3. **E3 — separar los destinos del router de resultado.** Repetir `f4-ai-match-timeout.toml`
   forzando a cero la salud del punto activo del jugador 1 en el frame 60 (`[[health]]`, ya usado en
   `f4-teams-tag-ko.toml`) para que el router devuelva una rama distinta y comparar los longs de
   escena resultantes.
"""

## 5. E3 ejecutado: el resultado no depende del contador de salud (12 octubre 2026)

Se corrio el escenario del final por tiempo forzando a cero la salud del punto activo del **jugador
1** (`recomp/scenarios/f4-ai-match-timeout-p1-zero.toml`, corrida en `artifacts/versus/match-p1zero/`)
para forzar, si el router de resultado comparase salud, la rama de derrota. Las cadenas de escena
salen **identicas**:

| corrida | escenas por frame |
|---|---|
| P1 a cero | 50463491 -> 50529030 (433) -> 50724869 (721) -> **328193** (724) |
| P1 normal (`artifacts/versus/match-test/`) | identica |

**Resultado negativo, y explica el limite**: en versus el contador de salud no decide el resultado.
Encaja con lo medido antes -ni el reloj ni la salud disparan el fin de ronda- y con que el conductor
de versus **no tiene concepto de victoria/derrota**: marca los dos lados como humanos y el combate
termina volviendo a la seleccion. Es decir, la pregunta de resultado **no se puede responder en
versus** y necesita la via de arcade (los mismos guiones que la progresion de
`f5-arcade-flow-2026-10-11.md`), que es lo que queda declarado como limite.

## 6. Actualización 2026-10-18: versus sí alcanza la pantalla de resultado

La conclusión de §5 («la pregunta de resultado no se puede responder en versus») valía para
**un solo KO forzado o un timeout**, no para una cadena completa de equipo. Con los tres slots
de un lado en salud 1 y el otro lado golpeando, versus recorre:

| corrida | cadena | evidencia |
|---|---|---|
| victoria (P2 pierde los 3) | `0x0303 → 0x0308` (991) `→ 0x0302` (1533) | `artifacts/versus/ko-chain-counters/` |
| derrota (P1 pierde los 3) | `0x0303 → 0x0308` (923) `→ 0x0302` (1465) | `artifacts/versus/defeat-chain-counters/` |

En versus ambos desenlaces usan `0x0302`; no aparecen `0x030A` ni `0x030C`. El relevo se ve en
`objects[]`, no en `players[].point` (campo obsoleto). Detalle en
`docs/research/f4-ai-match-remaining-2026-10-11.md` §2.5-2.6.

Esto **no** etiqueta `328193` ni la ruta de timeout de §2: esa corrida sigue yendo a
`50724869 → 328193`, que continúa sin nombre. Lo que cambia es que la pantalla de resultado
`0x0302` ya es alcanzable y reproducible en versus con la cadena de tres KOs.

## 7. Regresión de la cadena de derrota con el binario del 18 de octubre

Se reconstruyó la variante `r4c` desde la captura original
(`scripts/make_arcade_replay_variant.py --pin 1:14700:4`) y se replayó a 26 000 frames con el
`kofxi_boot` actual (que ya lleva los campos nuevos de instrumentación). La cadena coincide con la
medida el 15 de octubre:

| frame | escena/bandera |
|---:|---|
| 24 068 | `timeover = 1` |
| 25 101 | `0x0308` (`50529032`) |
| 25 370 | `side_bits = 1` |
| 25 371 | `0x030C` (`50856716`) |
| 25 665 | `0x0304` (`51118852`) |

Evidencia: `artifacts/arcade-runs/r4c-current/`. No cambia ninguna conclusión de §0; confirma que la
instrumentación añadida no alteró la cadena.

## 8. Repetición en los combates 1 y 2 (18 de octubre de 2026)

Se reconstruyeron variantes con P1 inerte (`--inert 1:1100` y `--inert 1:6900`) y se replayaron con
el binario actual. En ambos casos el equipo de P1 se agota por KO, no por tiempo (`timeover = 0`;
reloj 32 y 15 al transicionar):

| combate | transición | cadena observada |
|---:|---:|---|
| 1 | 8503 | `0x0308` → `0x0304` (9049) → `0x0306` (10372) → `0x0005` (10660); **sin `0x030C`**, `side_bits=0` |
| 2 | 16044 | `0x0308` → `side_bits=1` (16589) → `0x030C` (16590) → `0x0304` (17977) |

El combate 2 reproduce la cadena del combate 3; el combate 1 **no**. La rama `0x030C` no es una regla
uniforme del modo: depende del combate/estado, como ya advertía §0. Evidencia:
`artifacts/arcade-runs/defeat-c1-long/` y `defeat-c2-long/`.

Control adicional: repetir el combate 1 con `--inert 1:1500` (en vez de 1100) da **exactamente**
la misma cadena y los mismos frames (8503/9049/10372/10660, `side_bits=0`, reloj 32). No es el
momento de inertizar; la diferencia es del combate 1. Evidencia:
`artifacts/arcade-runs/defeat-c1b-run/`.

Comparación de colas: el combate 2, después de `0x0304` (17977), sigue `0x0306` (19300) →
`0x0005` (19588) → `0x0003` (19590) → … exactamente la misma cola que el combate 1. Por tanto la
**única** diferencia es el prefijo `0x030C`, que aparece cuando `side_bits=1` y se omite cuando
`side_bits=0`. La cadena base es `0x0308 → [0x030C] → 0x0304 → 0x0306 → 0x0005 → …`.
Evidencia: `artifacts/arcade-runs/defeat-c2-longer/`.

Inspección estática del flag: `fn_8c0ced80` limpia el bit 0 (`and 0xFFFD`) y pone el bit 1
(`or #2`) bajo una condición; `fn_8c0ead2c` limpia los bits con `and 0xFFFC`. No apareció un setter
directo del bit 0 en el generado. La diferencia del combate 1 está, por tanto, en la condición de
retirada que alimenta ese flag, no en la cola de escenas; queda abierta.

El bit 0 lo pone `fn_8c0cecec` si `fn_8c0eb008(arg) <= 9`; si devuelve 10, lo omite.
`fn_8c0eb008` busca en una tabla de 10 entradas en `0x8C189140` (campo `+12`) el primer umbral
mayor que `arg` y devuelve el índice, o 10 si no hay ninguno. Umbrales leídos de los keyframes:
`1.000.000, 900.000, …, 100.000`. El argumento sale de `word[0x27CBE8 + lado*504]`. En los
keyframes: c1 `0 / 379.200`, c2 `567.100 / 162.100`. Ambos caen dentro de la tabla, así que esos
valores **no explican por sí solos** por qué c1 omite el bit; falta identificar qué lado/valor
consume exactamente `fn_8c0cecec`. Evidencia: keyframes de `defeat-c1-long/` y
`defeat-c2-longer/`.

En los keyframes de transición, las máscaras difieren:

| corrida | `0x27CB5D` | `0x27CB5E` | `0x27CA8A` |
|---|---:|---:|---:|
| c1 (8503) | 1 | 0 | 0 |
| c2 (16590) | 0 | 1 | 1 |

Es decir, en c2 el lado ya está en la máscara de retirados (`5E`) cuando corre el router; en c1
todavía está en `5D`. La hipótesis más simple es un **orden/race** entre la retirada y el router: si
el retiro se refleja antes, se pone `side_bits` y se recorre `0x030C`; si no, se omite. No está
probado; haría falta un keyframe por frame alrededor de 8503.

Intento de confirmar el orden con `KOFXI_UNI_WATCH_WORDS=8c27cb5c,8c27ca8a` (c1, 8600 frames):
solo se observaron escrituras en los frames 96/101 (inicialización); **ninguna** alrededor de 8503
ni en `0x8C27CA8A`. Las actualizaciones de retirada no pasan por ese hook observable, así que la
hipótesis de orden/race sigue sin confirmar. Evidencia: `artifacts/arcade-runs/mask-watch/`.

Los keyframes intermedios confirman el orden:

| corrida | frame | `5D` | `5E` | `8A` |
|---|---:|---:|---:|---:|
| c1 | 8503 (transición) | 1 | 0 | 0 |
| c1 | 9049 | 0 | 1 | 0 |
| c2 | 16044 | 1 | 0 | 0 |
| c2 | 16590 (transición) | 0 | 1 | 1 |

En c1 el router transiciona **antes** de que la retirada se refleje; en c2 la retirada ya está hecha
cuando transiciona. Eso confirma el **race/orden**: si el router corre antes, `side_bits` queda 0 y
`0x030C` se omite; si corre después, se pone y se incluye. No es una regla distinta del combate 1.
