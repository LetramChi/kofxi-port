# Shen: localizar el agarre y supercancel reales de Arcade

## Corrección de la identificación anterior

La revisión previa usó 177→290→122 alrededor de frame 22012. El replay
instrumentado localizó otra secuencia que sí contiene el agarre por comando
y sus dos pérdidas de vida: **206→207→216 contra Benimaru**, frames
2606..2699. Los otros personajes del equipo CPU aparecen como actores
inactivos en la tabla; no se debe identificar el rival usando solo table 3.

La nueva reproducción conserva todos los campos originales de los primeros
22030 frames (incluidos inputs, CPU, ciclos y fighters), con ROM y flash
inicial iguales. La evidencia de esa fidelidad está en
`f4-shen-177-transition-probe-2026-10-10.json`. No acredita los frames
posteriores al límite del replay.

| Frame Arcade | Observación |
|---|---|
| 2606 | Shen entra en 206; Benimaru tiene 15 de vida |
| 2615 | Shen pasa a 207, Benimaru a 415 |
| 2617 | Primer golpe: Benimaru 15→10 |
| 2645 | Segundo golpe: 10→6, acción receptora 317 |
| 2660 | Botón A tras dos movimientos de cuarto de círculo |
| 2662 | Shen pasa de 207 a 216 |
| 2699 | Benimaru entra en 359 y su word de vida es 0xFFFF |
| 2773 | Benimaru en 299 |

`0xFFFF` no significa 65535 HP restantes. Es un dato crudo después del
efecto ofensivo y transición de derrota; no se infiere daño exacto del
super a partir de él sin recuperar la semántica del word. Los dos golpes
anteriores sí se separan de la acción 216. Datos y hashes:
`f4-shen-arcade-command-grab-supercancel-2026-10-10.json`.

## Qué era 177→290

La sonda registra en frame 22013 un store de pending action 290 a Shen
en PC `0x8C080C5A`, dentro de `0x8C080A6C`. La rama, tras aceptar el
matcher `0x8C07DD9C`, asigna 288 al defensor y 290 al atacante, actualiza
ambos con `0x8C0AAF3C` y confirma al atacante con `0x8C06E3A8`.
El frame siguiente muestra 290/288, separación física y ninguna pérdida
de vida. Esto identifica la rama de interrupción/ruptura del agarre;
no es evidencia del segundo impacto de 206/207. La atribución concreta
a una entrada de escape de CPU requiere inspeccionar el matcher y su tabla.

## Uso para F4

El control reflejado de 206→207 ya pasa 300 frames con jugadores, contactos
y objetos completos equivalentes en C. Las diferencias iniciales se corrigieron
mediante gates, contratos de callbacks y costes de ciclos; evidencia:
`f4-live-context-final-shen-manual-c-2026-10-10.json`.

El escenario con preparación natural reproduce 206→207→216 contra Adelheid.
La comparación de 2500 frames ya conserva jugadores, objetos completos y
los tres contactos tras recuperar los ciclos de contacto y daño. El control
pasa `f4-damage-cycles-warmup-manual-c-2026-10-10.json`; quedan por atribuir
los gates y costes exactos de recursos y ampliar receptores/orientaciones.
Detalles y rastreos:
`f4-shen-warmup-supercancel-2026-10-10.md`.
