# El arcade, en imagen (22-oct-2026)

> El frente F5 llevaba meses con el flujo del arcade medido **en RAM** (21
> segmentos de escena, cinco combates, transiciones) pero **sin verse nunca**.
> Con el arnés visual (`visual-harness-headless-2026-10-22.md`) ya se ve: el
> arranque, la pantalla de VS, la carga del escenario, el combate, la
> transición de ronda y la pantalla de "NEXT STAGE".
>
> La sesión es una **grabación real** del arcade (`artifacts/arcade-runs/…`),
> reproducida sin ventana.

## 1. La herramienta

El arcade se reproduce desde una sesión grabada (los inputs y los keyframes
de RAM), así que da para mirar cualquier frame del juego real:

```bash
python3 scripts/capture_arcade_frames.py \
    --session artifacts/arcade-runs/20261010T020041.480546Z \
    --frames 700 1200 3000 5900 7000 --out artifacts/visual/arcade
```

Cada frame son **13 segundos** de corrida (los keyframes hacen que no haya que
arrancar el juego entero) más el render ✓. El runner de arcade acepta ya
`--dump-ta` / `--dump-ta-at-frame` ✓ (el volcado de VRAM va a otra ruta, como
en el arnés de versus, para que el volcado del final no machaque el del
instante ✓).

## 2. El flujo, frame a frame

| frame | qué se ve |
|---:|---|
| 100 | **"PLEASE WAIT"** con "CREDITS 0": el arranque |
| 700 | la **pantalla de VS**: los retratos de los dos equipos (3 cada uno), el "timecount 10" y el "COMPLETE!! Please wait." |
| 1200 | la **carga del escenario**: el fondo del stage y el "INSERT COIN(S)" |
| 3000 | el **combate**: Ralf contra Terry en el stage de hielo, con el SCORE, el reloj 86 y las barras de super |
| 5900 | el **fundido a negro** de la transición de ronda |
| 7000 | la pantalla **"NEXT STAGE / Aqueduct"** con el reloj de la ronda |

![VS](../images/arcade-2026-10-22/vs-screen-0700.png)

Frame 700: la pantalla de VS del arcade, con los dos equipos elegidos.

![combate](../images/arcade-2026-10-22/fight-stage01-3000.png)

Frame 3000: el combate (Ralf contra Terry, STAGE 01).

![next stage](../images/arcade-2026-10-22/next-stage-aqueduct-7000.png)

Frame 7000: la transición de ronda, con el nombre del siguiente escenario.

## 3. Qué cierra esto

La nota de F5 (`f5-arcade-flow-2026-10-11.md`) tenía el flujo del arcade
**indexado por escenas en RAM** y sin ninguna imagen. Ahora:

- el **arranque** (attract, "PLEASE WAIT") ✓;
- la **selección de equipo** (la pantalla de VS ✓) ✓;
- la **carga de escenario** ✓;
- el **combate** ✓;
- la **transición de ronda** (el fundido y la pantalla de "NEXT STAGE") ✓.

**Lo que sigue abierto** en este frente (y es lo que la nota ya decía):
el KO (cerrado en el arnés de versus, con imagen ✓), la victoria en modo
arcade (la pantalla de "winner" del versus ✓; la del arcade ✗), el
`continue`, el final y el retorno a menús.

## Nota de método

Todas las capturas son del **recomp**; la sesión grabada es del **recomp**
también (no del original). Lo que se afirma es que el flujo del arcade se
**reproduce y se ve** en el recomp, no que sea idéntico al del original: ése
sigue sin comprobación (no hay ROM ni Flycast aquí).
