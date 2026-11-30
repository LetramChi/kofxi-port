# Judgement de KOF XI: el score del indicador (09-nov-2026)

> Cierra el pendiente de [`judgement-timer-2026-11-08.md`](judgement-timer-2026-11-08.md):
> el reloj ya estaba resuelto; faltaba la dirección del **indicador de
> judgement**. Evidencia: [`judgement-score-2026-11-09.json`](judgement-score-2026-11-09.json).
> Escenario: [`recomp/scenarios/judgement-two-sided.toml`](../../../recomp/scenarios/judgement-two-sided.toml).

## Respuesta corta

- **Score:** `s16` en **`0x8C27D392`** (la mitad alta del fixed-point
  `0x8C27D390`; la baja se queda en 0).
- **Rango:** **−90 … +90**, clampeado por el motor.
- **Signo:** `0` = amarillo/neutral; **positivo = P1 (rojo)**; **negativo =
  P2 (azul)**. El valor 0 es exacto, no un umbral: el timeout comprueba
  `score == 0` para el empate.
- **Reset:** a 0 al inicio de ronda (`fn_8c0ca158`, `0x8C0CA5AE`).
- **KO:** si `0x8C27CB5D & 3` es 1/2, el HUD fija **−90/+90** directamente
  (`0x8C0A7BE0` / `0x8C0A7BF2`): por eso un KO mueve el indicador de golpe.
- **Timeout:** `fn_8c0cc254` (`0x8C0CC484`) lee el score; si es 0 y los lados
  coinciden, devuelve empate (2). Si no, decide por el signo. Encaja con el FAQ:
  amarillo en timeout = ambos pierden.

## Receta

El escenario `judgement-two-sided.toml` reproduce los golpes de P1 de la
corrida manual (196, 231, 275) y añade a P2 caminando y atacando después
(golpe a P1 en 357). Usa `[[captures]]` en 190/200/240/300/320/360; cada
captura escribe RAM completa (16 MiB), VRAM y el stream de render.

```bash
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/judgement-two-sided.toml \
  --out /tmp/judgement-two-sided
```

El score se lee directamente de `capture-<frame>-*.ram` en el offset
`0x27D392` (la RAM del recomp empieza en `0x8C000000`).

## Medición

| Captura | Frame | Score | P1 vida | P2 vida | Acción P1 | Acción P2 |
|---|---:|---:|---:|---:|---:|---:|
| antes de P1 | 190 | **0** | 112 | 112 | 88 | 0 |
| golpe 1 de P1 | 200 | **3** | 112 | 107 | 88 | 304 |
| golpe 2 de P1 | 240 | **15** | 112 | 90 | 95 | 305 |
| antes de P2 | 300 | **18** | 112 | 82 | 0 | 1 |
| sin golpe | 320 | **18** | 112 | 82 | 569 | 176 |
| golpe de P2 | 360 | **6** | 97 | 82 | 322 | 176 |

Golpes registrados en los samples:

| Frame | Atacante | Daño | Cambio de score |
|---:|---|---:|---:|
| 196 | P1 | 5 | **+3** |
| 231 | P1 | 17 | **+12** |
| 275 | P1 | 8 | **+3** |
| 357 | P2 | 15 | **−12** |

Es un score persistente: sube con P1, se queda quieto en 320 (20 frames sin
golpes) y **baja** con el golpe de P2. Los incrementos no son el daño bruto
(5→3, 17→12, 8→3, 15→12): el golpe lleva su propio peso de judgement.

## Reglas y pesos

- Cada golpe aporta un **peso entero**; el timer/HUD lo **suma** si es de P1 y
  lo **resta** si es de P2, y luego **clampea a −90/+90**.
- El peso **no es el daño bruto**: los cuatro golpes medidos fueron 5→**3**,
  17→**12**, 8→**3** y 15→**12**. El de 8 de daño solo aportó 3, así que manda
  el **tipo de golpe** (parámetro de judgement del ataque), no el número de
  daño.
- El score se **resetea a 0** al empezar la ronda, y un **KO** lo manda a ±90
  de golpe.
- **Leader:** no hay un multiplicador de leader en la ruta del score
  (`fn_8c0a7964` solo aplica el peso del golpe). El líder importa porque es
  quien **desbloquea el LDM/E**, no porque el mismo golpe pese más. Queda
  pendiente la prueba líder vs no-líder para descartarlo del todo.
- **Counter hit:** el FAQ dice que pesa más. La ruta del score no tiene un flag
  de counter; el aumento tiene que venir del **peso del golpe** que entrega el
  hit handler. Falta medirlo con una captura de un counter controlado.
- **Escala:** no se ha visto una reducción por combo en estos cuatro golpes;
  el peso parece **por ataque**. El LDM sí lleva un peso grande, y el KO va
  aparte (fija ±90).

## Oswald: JOKER medido headless

El input del FAQ (`charge b,f,b,f+E`) se puede scriptear. En la corrida
headless activó **222 → 223 → 224** (no 220/221):

- **222** (anim 197): dash/pin. Golpea en `t=28`, pero **no hace daño ni mueve
  el score** (P2 sigue a 112 y el score a 0).
- **223** (anim 198): carry/transición al pincho.
- **224** (anims 199/200): `A003(29,0,2,0,0,0)` crea el **chorro de cartas**.

Resultado medido (score en `0x8C27D392`):

| Frame | Score | P2 vida | Qué pasa |
|---:|---:|---:|---|
| 477 | **3** | 107 | primera carta |
| 481 | **6** | 107 | |
| 486 | **9** | 102 | |
| 490 | **12** | 102 | |
| 494 | **15** | 98 | |
| 498 | **18** | 98 | |
| 502–672 | **18** | 94→64 | siguen las cartas: el score **no se mueve** |
| 679 | **18** | 56 | golpe grande final: tampoco mueve |
| 742–899 | **18** | 56 | fin del LDM; el score se queda en 18 |

Es decir:

- el pin inicial **no** aporta judgement;
- las **primeras 6 cartas** suben el score de 0 a **+18** (+3 por carta);
- el resto de las cartas (y el golpe grande final) **solo mantienen** ese 18
  mientras siguen bajando la vida y haciendo el **shake continuo**;
- el LDM se queda en **+18**, no llega ni de lejos al clamp ±90.

Eso confirma tu recuerdo y explica por qué JOKER “mueve poco”: su contribución
de judgement está **limitada a +18** en esta medición, y el resto es impacto
visual/shake, no gauge. No se ha aislado todavía si el límite es un tope por
LDM o si las cartas posteriores llevan peso 0; el comportamiento medido es
que a partir de la sexta carta el score queda plano.

La pista estructural encaja: las cartas son golpes multi-hit de proyectil, y
los registros de ataque de la Sec3 que usan (`vp=122`) caen fuera de la tabla
normal de 64 parámetros. El golpe final válido (`vp=59/38`) tampoco mueve el
score en esta corrida.

## Evidencia en el código

| Dirección / función | Qué hace |
|---|---|
| `0x8C27D392` (s16) | score del judgement |
| `0x8C0A79E6` … `0x8C0A7A24` (`fn_8c0a7964`) | lee el peso en `[objeto+0x4EC]`, lo suma/resta y **clampea a −90/+90** |
| `0x8C0A38CA` | devuelve el actor del slot de la tabla `0x8C27CC0C`; el peso se lee en `[actor+0x4EC]` |
| `0x8C0A7C26` | copia el score a `[objeto HUD + 16]` |
| `0x8C010D26` / `0x8C011AF0` | funciones de dibujo del HUD que leen el score |
| `0x8C0CA5AE` (`fn_8c0ca158`) | `score = 0` al empezar la ronda |
| `0x8C0A7BE0` / `0x8C0A7BF2` | KO: fija −90/+90 según `0x8C27CB5D & 3` |
| `0x8C0CC484` (`fn_8c0cc254`) | timeout: `score == 0` → empate; si no, decide el signo |

## Límites

- Una sesión, un par de personajes. P2 solo bajó el score de 18 a 6; no llegó
  a negativo. El lado azul se apoya en el código (clamp y timeout), no en una
  captura visual de este run.
- El peso de cada golpe es específico del ataque; no se ha medido todavía el
  peso de un counter hit ni el de un LDM completo con capturas. El FAQ dice
  que son grandes; el código del KO ya muestra el salto a ±90 y JOKER se
  midió: +18 en total (6 cartas de +3) y luego plano.
- El campo `actor+0x4EC` se resetea cada frame; la captura de 4-9 frames
  después del golpe ya lo ve a 0. No se ha capturado el frame exacto del peso.
- Leader vs no-líder no se ha medido; la ruta del score no muestra un
  multiplicador, pero falta el control.
- Las capturas son de RAM completa (6 × 16 MiB); son diagnóstico, no
  aceptación. El escenario y el JSON sí son pequeños y versionables.
- No se ha medido el color/ángulo exacto del anillo por píxel; la lectura del
  score es la fuente, y el HUD lo copia a su objeto.

## Próximo paso

Para validar el lado azul sin otra pelea larga: forzar el score con
`KOFXI_RAM_POKE=8C27D392:FFA6@600+` (−90) y `...:005A@600+` (+90), y mirar el
anillo. Es una intervención de host, no una partida limpia. También falta medir
el peso de un LDM y de un counter para completar la tabla del FAQ.
