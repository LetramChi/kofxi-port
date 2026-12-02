# Shen Woo LDM: OTG confirmado en runtime (09-nov-2026)

> Respuesta al hilo de [`shen-ldm-otg-2026-11-09.md`](shen-ldm-otg-2026-11-09.md).
> Evidencia extraída de la corrida del usuario;
> datos en [`shen-otg-run-2026-11-09.json`](shen-otg-run-2026-11-09.json).

## Receta

```bash
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/shen-otg-charged-qcf.toml
```

- P1 Shen Woo (punto y líder) vs P2 Malin/Kim, ambos humanos.
- Stock de DM/LDM a 336 y skill bar a 224 desde el frame 10, repuestos cada
  10 s; reloj sostenido en 99.
- Secuencia manual: `236+P` **cargado hasta el final** (el golpe que el usuario
  llama “knockdown grande”) y, durante la recuperación, el LDM raw.
- La corrida llegó a `ready` en el frame 5878 y se cerró en el frame de pelea
  2920 (de 10800), así que `scenario.json` queda `incomplete`: es una sesión
  manual, no una captura de aceptación.

## Resultado: dos golpes OTG

| # | frame de pelea | LDM empieza | frames hasta el golpe | P2 antes | P2 después | vida | y |
|---:|---:|---:|---:|---|---|---|---:|
| 1 | **1941** | 1869 | **72** | **351** (down) | **371** (nuevo knockdown) | 11 → 65535 (**KO**) | 672 |
| 2 | **2797** | 2725 | **72** | **351** (down) | **371** (nuevo knockdown) | 93 → **35** (**−58**) | 672 |

En los dos casos, en los 56 frames anteriores al golpe P2 estaba en la acción
**351** y con `y ≈ 672` (suelo), sin transición a `297` (levantarse). El LDM
(`actionID 220`) estaba activo y su caja aparece 70 frames después de empezar;
el golpe se registra 72 frames después, consistente con la caja de la
animación 176 (registro 16, `t=70`, fondo −28).

## Por qué esto es OTG y no un meaty de levantada

- La acción 351 es el estado de knockdown/down: incluye el pop-up, la caída y
  la estancia en el suelo. En las tres knockdowns **sin LDM** del mismo run
  (frames 444, 713 y 959) la 351 dura **87 frames** y sale a **297**
  (levantarse) sin recibir golpe.
- En los dos casos con LDM, la 351 dura **110 frames** y la salida es **371**
  (nuevo knockdown), no 297. Es decir, el golpe **interrumpe el estado down**
  antes de la levantada; no es un golpe sobre la animación de getup.
- En el frame anterior al golpe (1940 y 2796) P2 sigue en 351 y en el suelo;
  en el frame del golpe cambia a 371 y baja la vida (o se KO). La transición la
  causa el LDM.
- El segundo golpe es el control limpio: P2 (Kim) sobrevive con 35 de vida y
  recibe **−58**, sin el artefacto del KO.

## Diferencia con el knockdown sin carga

Los tres 197 sin carga dejan 351 durante 87 frames; el 197 cargado deja 351
durante al menos 110. La comparación es dentro del mismo personaje (Malin),
así que no es una diferencia de receptor. No se separa todavía si los 110
frames son solo el knockdown cargado o si el superpause del LDM también
congela parte del contador; para el OTG basta con que P2 siga en 351 y en el
suelo en el frame del golpe.

## Qué confirma del modelo

- **Condición A** (caja que llega al suelo): la caja del LDM tiene fondo −28 y
  P2 está en `y ≈ 672`.
- **Condición B** (permiso de golpear caído): confirmada. El LDM conecta con
  P2 en 351, un estado que el 2B y los normales no pueden tocar.
- **OTG = A ∧ B** queda validado para Shen 220. La fila de la síntesis pasa de
  “predicción” a “confirmado”.

## Límites

- Una sola sesión manual; los frames exactos dependen del timing del jugador.
- La corrida está incompleta (ventana cerrada en 2920/10800).
- La acción 351 no está definida en el dispatch del sidecar: es un estado
  interno del motor. La identificación “down” se apoya en la geometría
  (suelo), la duración y la comparación con las knockdowns sin LDM, más la
  observación visual del usuario.
- El campo de vida se satura a `0xFFFF` en el KO; el primer golpe solo puede
  afirmar “al menos 11” de daño. El segundo mide 58 limpio.
- No se ha medido el buff de daño ni el nerf de stun; siguen pendientes.

## Artefactos

- Escenario: [`recomp/scenarios/shen-otg-charged-qcf.toml`](../../../recomp/scenarios/shen-otg-charged-qcf.toml).
- Analizador: [`scripts/analyze_otg_run.py`](../../../scripts/analyze_otg_run.py).
- Evidencia extraída: [`shen-otg-run-2026-11-09.json`](shen-otg-run-2026-11-09.json)
  (ventanas de ±10 frames de los dos golpes, con acción, vida, stun e `y`).
- Corrida original (local, `artifacts/` ignorado por git):
  `artifacts/versus/20261109T231328.606922Z/events.ndjson`.
