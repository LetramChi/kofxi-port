# F3: throw C de Ash contra Oswald, cadena integrada en C (2026-10-09)

## Escenario

Se usó la misma escena en dos corridas de 180 frames: Ash/Oswald/Shen contra
Oswald/Terry/Ryo, semilla 1 y flash inicial generada por el runner. P1 avanzó
44 frames; después ingresó abajo, abajo+adelante, adelante y adelante+B. Ash
entró en `actionID 176`, identificada como «throw C (hit)» en
`docs/research/runtime/ash-frame-data.md`. El defensor entró en acción 400 en
el frame 64 y recibió una transición posterior a acción 322.

En el frame 103, la vida de Oswald bajó de 112 a 96 (−16). La vida, stun y
guardia de Ash no cambiaron; el stun y la guardia registrados de Oswald también
permanecieron en 112. Esta corrida confirma el resultado de este throw contra
este receptor; no establece todavía una regla universal de throws.

## Comparación SH-4/C

Las corridas usan el mismo ejecutable (`49cd19ff…`), escenario, seed y flash
inicial. La candidata activa las 16 funciones C documentadas en su
`scenario.json`, incluidas selección de acción y helpers de contacto/daño.

- SH-4: `artifacts/versus/f3-ash-command-grab-corrected-baseline-2026-10-09/`
- C: `artifacts/versus/f3-ash-command-grab-corrected-candidate-2026-10-09/`

Los 180 eventos por frame coinciden exactamente. Los 0x600 bytes de RAM de
Ash y Oswald coinciden en 180/180 muestras. Ambas corridas muestran `actionID`
176 de Ash desde el frame 64, la misma reacción del defensor y la misma pérdida
de 16 puntos de vida en el frame 103.

## Alcance

Esto añade un caso de throw conectado a la cobertura de contacto integrado en
C, junto con los casos de Ash B contra defensor aéreo y guardia agachada. No
captura aún las escrituras del resolver de parejas de cajas para este throw ni
los ciclos/contexto CPU por frame; tampoco cubre el command grab de Ash,
proyectiles o excepciones. El item amplio de variantes de contacto F3 sigue
abierto.
