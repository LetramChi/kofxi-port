# Ver el juego sin ventana: el arnés visual y la barra de super validada (22-oct-2026)

> Pregunta del usuario: *«¿cómo seguimos con el modo headless? ¿o ya deberíamos
> seguir en ventana todo esto?»*. Respuesta: **no hace falta ventana para
> trabajar**. El recomp ya sabía volcar la lista de display de un render y la
> VRAM de ese instante; faltaba el renderer con Vulkan y el pegamento en el
> arnés. Con eso, **el juego se ve desde la línea de comandos**.
>
> Y de paso: **la barra de super ya se ha visto en pantalla**, no sólo en RAM.

## 1. La receta

Tres piezas, todas ya existentes en el repositorio:

| pieza | dónde | qué hace |
|---|---|---|
| `--dump-ta` + `--dump-vram` | `third_party/dream-recomp/runtime/boot/boot_main.cpp` | vuelca la lista TA de un render y la VRAM de ese mismo instante |
| `kofxi_render_capture` | `recomp/tools/render_capture.cpp` | dibuja esa lista en un PPM con Vulkan, **sin ventana** |
| `--dump-ta` en el arnés | `scripts/run_recomp_versus.py` | pide la captura visual dentro de una corrida de combate |

El renderizador necesita el **SDK de Vulkan** (`glslc`) y **SDL3**. En un
equipo sin GPU vale el **Vulkan por software** (lavapipe, paquete
`mesa-vulkan-drivers`). El build con renderer va aparte del que usan las
corridas de medición, para no tocar el binario de siempre:

```bash
make recomp-render-build          # build/recomp-vk: kofxi_boot + kofxi_render_capture
python3 scripts/capture_vs_frames.py --frames 6165 6175 --jobs 2 --out artifacts/visual
```

`scripts/capture_vs_frames.py` (nuevo) hace el pegamento: por cada frame pide
un arranque del arnés con la captura visual, la renderiza a PNG y **lee del
mismo log el estado del juego** (vida, stun, guardia, barra, acción, reloj) en
ese frame. El resumen queda en `summary.json`.

**Coste**: un arranque del arnés por frame (~100 s con 8 núcleos; se lanzan en
paralelo). El volcado del TA es de un solo uso, así que no hay forma de sacar
varios frames de una sola corrida.

## 2. El fallo que costó media hora (metodología)

**[M]** El primer render salía con los **sprites partidos en pedazos**. No era
el juego: era la captura.

`--dump-vram` hace **dos** cosas: el volcado del instante de la captura (junto
a la captura, `<captura>.vram`) **y** un volcado final al terminar la corrida.
Si ambos van a la misma ruta, **el final machaca el del instante**: el VRAM del
final ya tiene otras texturas en las mismas direcciones (celdas de animación
nuevas) y el TA apunta a direcciones cuyo contenido ya no es el que se dibujó
⇒ sprites made pedazos.

El arreglo: darle al volcado final **otra ruta**
(`--dump-vram <captura>.end.vram`). Con eso el render sale limpio.

Aviso para el futuro: cuando dos caminos escriben en la misma ruta, el que
se ejecuta al final gana. Aquí el culpable fue el volcado de "fin de run", que
en un arnés de combate cae en un momento del juego totalmente distinto al de
la captura.

## 3. La barra de super, vista en pantalla

**[M]** El bloque de equipo, en el offset **0x38**, es la barra que se dibuja
en el HUD. Contrastado en el mismo instante en RAM y en píxeles:

| frame | RAM (`kTeam+0x38`) | HUD |
|---|---:|---|
| 6165 | P1 = **0** | la barra de P1 (abajo izquierda) **vacía**: se ve el suelo a través |
| 6175 | P1 = **14** | la barra de P1 tiene un **segmento azul** en el extremo derecho |

El golpe ocurre en el frame 6170 (P2: vida 112 → 98, daño 14). La comparación
píxel a píxel de la región de la barra (x 0..215, y 425..470) da **90 píxeles
distintos**, todos en una sola caja: **x 181..198, y 454..458**. En el frame
6165 esos píxeles son el fondo del escenario (115, 66, 24); en el 6175 son
**azul puro (0, 0, 255)**.

![barra antes y después](../images/visual-2026-10-22/gauge-6165-vs-6175.png)

Arriba: frame 6165, `meter = 0`, barra vacía. Abajo: frame 6175,
`meter = 14`, segmento azul en el extremo derecho de la barra.

Imágenes completas: [`ralf-oswald-6165-meter0.png`](../images/visual-2026-10-22/ralf-oswald-6165-meter0.png)
(antes) y [`ralf-oswald-6175-meter14.png`](../images/visual-2026-10-22/ralf-oswald-6175-meter14.png)
(después). Son Ralf y Oswald en el stage del dojo, reloj 98, con el HUD
completo (vidas, reloj, retratos, barra de super, "CREDITS 1").

**⇒ Queda confirmado en la pantalla, no sólo en la RAM**: lo que mide
`kTeam + 0x38` es exactamente lo que el juego dibuja como barra de super. La
nota de la barra (`super-meter-2026-10-22.md`) decía "la barra no se ha visto
en pantalla"; a partir de aquí sí.

**Caveat [L]**: el gauge se rellena de derecha a izquierda en KOF XI (el
segmento nuevo aparece en el extremo derecho y crece hacia la izquierda), y la
barra se dibuja en el **extremo derecho** del hueco. Con `meter = 14` sale un
segmento de 18 px; la escala exacta (px por punto de barra) no está medida.

## 4. El ciclo de partida, en imagen

**[M]** Con el mismo arnés se puede ver el **KO, el cambio de miembro, el
cierre de ronda y la pantalla de victoria**. El escenario
`recomp/scenarios/f4-teams-tag-ko.toml` fuerza la salud de P2 a 0 en el frame
60 de pelea y P1 golpea en el 75; el muestreo da:

| frame de invitado | qué pasa |
|---:|---|
| 6090 | la salud de P2 baja a 0 (forzada) |
| 6114 | la acción de P2 pasa a **322** (la del caído) |
| 6174 | acción 300 (el KO sigue su curso) |
| 6177..6203 | P2 parpadea (objeto retirado y devuelto: `char_id` 255 ↔ 1) |
| **6204** | **`point` de P2: 0 → 1**, `char_id` 1 → 6: **entra el siguiente miembro** (Terry) |

Y en pantalla:

![KO](../images/visual-2026-10-22/ko-down-6180.png)

Frame 6180: el **"DOWN!!"** del KO, Oswald en el suelo, la vida de P2 vacía.

![cambio de miembro](../images/visual-2026-10-22/ko-next-member-6206.png)

Frame 6206: el "DOWN!!" desvaneciéndose, el retrato de P2 ya es el de Terry
(el siguiente miembro) y Oswald en el suelo. El nuevo miembro **entra desde
fuera de pantalla** (x = 2229) y camina hacia dentro: es la entrada de
equipo de KOF XI.

### El cierre de ronda y la victoria

Con `recomp/scenarios/f5-team-ko-round-end.toml` (nuevo) se agotan los tres
miembros del equipo contrario: salud forzada a 0 + golpe de P1 en tres
momentos (60/75, 250/258, 430/438).

| frame | qué pasa |
|---:|---|
| 6114 / 6298 / 6477 | los tres KOs (acción 322) |
| 6204 / 6388 | entran Terry (`char_id` 6) y Ryo (`char_id` 9): `point` 0→1→2 |
| **6984** | **la escena cambia a `50529032`** (transición de ronda) y los dos luchadores desaparecen (`char_id` 255) |
| 6990 | fundido a negro (sólo queda "CREDITS 1") |
| 7130 | entra la **pantalla de victoria** |
| 7210 | "**winner** beat by **01**" con el equipo ganador (ash, oswald, shen) |

![fundido](../images/visual-2026-10-22/round-end-black-7050.png)

Frame 7050: el fundido a negro de la transición de ronda.

![victoria](../images/visual-2026-10-22/winner-7210.png)

Frame 7210: la pantalla de victoria con "winner beat by 01".

**⇒ El bucle "golpe → KO → entra el siguiente del equipo → ronda cerrada →
victoria" no sólo está en la RAM: se ve, frame a frame.** Es la parte del
frente F5 que el arnés cierra sin ventana.

![victoria del versus](../images/visual-2026-10-22/vs-winner-7210.png)

El cierre de ronda en el **versus** (el mismo guion `f5-team-ko-round-end.toml`):
fundido a negro en el frame 6990 y la pantalla de victoria ("winner beat by
01") en el 7210 ✓.

**Y un cruce útil**: la escena de transición `50529032` es **la misma** que
la nota de arcade (`f5-arcade-flow-2026-10-11.md`) vio en el frame 11311 de
una ronda cerrada **por tiempo**. El camino del KO y el del final por tiempo
llegan a la misma transición ✓.

## 5. Qué cambia para el plan

- **Headless sigue siendo el instrumento de medida**: rápido, reproducible y
  scriptable. Ahora además es **el instrumento de ver**.
- **La ventana** sigue haciendo falta para dos cosas que no se pueden medir:
  *jugar* (el mando, el tacto) y **juzgar la fidelidad** ("se parece al
  original" es una valoración visual; para eso hay que tener el original al
  lado, en Flycast).
- **Lo que sí es nuevo**: cualquier sospecha visual ("¿esto se ve bien?",
  "¿el HUD está completo?", "¿la animación es la correcta?") se puede
  comprobar **sin ventana**, y con el estado de RAM del mismo instante al lado.
  Eso convierte el arnés de "caja negra" en "caja negra con imagen".

## 6. Lo que queda pendiente

- **[P] La escala del gauge**: cuántos píxeles por punto de barra, para poder
  *leer* la barra de la imagen y compararla con la RAM (útil para validar
  casos que el arnés no cubre, como el MAX mode).
- **[P] El framecap del original**: sin Flycast ni la ROM no hay con qué
  comparar. Con la ROM, el diff visual frame a frame contra el recomp es el
  jeito de cerrar el "6/4/5" (ver `damage-fidelity-vs-original-2026-10-21.md`).
- **[P] Lo que queda del ciclo**: `continue`, final y retorno a menús (la
  victoria ya se ve). El arnés llega hasta el final de ronda; del final de
  combate en modo arcade (con créditos y continue) no hay recorrido todavía.

## Nota de método

Todas las capturas son del **recomp**; el original (Dreamcast) no está
disponible en este entorno. Lo que se afirma aquí es **lo que se ve en la
imagen del recomp** y **lo que hay en su RAM en el mismo frame**, no cómo es
en el original.
