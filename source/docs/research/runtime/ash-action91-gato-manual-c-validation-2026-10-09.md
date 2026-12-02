# Ash action 91 contra Gato con la cadena C — 2026-10-09

Se amplió la matriz a un tercer defensor con un movimiento distinto del
Ash B/action 94. El escenario reproducible es
[`ash-action91-gato-f3.toml`](../../../recomp/scenarios/ash-action91-gato-f3.toml):
Ash avanza durante los frames 10–53 y pulsa X en 75–82; Gato mantiene izquierda
en 74–101. Con seed 1, el mismo binario y la misma flash inicial, la secuencia
selecciona actionID 91 y conecta. Se registra el impacto en el frame guest
6050: Gato pierde 7 de vida (`112→105`) y el stun baja `112→103`, recuperándose
enseguida a 104. El registro Sec3 observado es el 6; los valores leídos en sus
campos 2, 6 y 15 son 7, 9 y 7. Son valores de esta ruta y este receptor.

La candidata se ejecutó con `KOFXI_C_FUNCS=all`. El selector C, los predicados
de acción, el registrador de contacto y el calculador de daño entraron durante
la corrida. Sus stores observados de vida/stun coinciden con la base, y los
cinco campos visibles de ambos jugadores coinciden en los 180 frames de pelea.
Esto extiende la evidencia integrada a otra acción y un tercer defensor.

La comparación estricta sigue fallando y no se presenta como equivalencia
completa. En la primera lectura del selector (frame 5964), base y C leen la
misma dirección, tamaño y valor desde el mismo PC, pero PR y r0–r7 difieren por
el contexto de llamada C. En el frame 6050, la ventana capturada de hitboxes
difiere en un byte. En el snapshot de RAM del frame 90, Ash difiere en
`actor+0x35E`; Gato difiere en `+0x337`, `+0x379` y `+0x52D`. Los ciclos ya
difieren al entrar en la pelea (−103271 ciclos) y el PC observado al escribir
la acción pendiente pasa de `0x8C075B16` a `0x8C0A42C8`. El resultado apoya la
salida visible y los efectos de contador, no la equivalencia interna o temporal.

Evidencia reproducible local:

- Base: `artifacts/versus/f3-ash-b-gato-base-2026-10-09/`
- C: `artifacts/versus/f3-ash-b-gato-candidate-2026-10-09/`
- Comparación: `artifacts/versus/f3-ash-action91-gato-comparison-2026-10-09.json`
- SHA-256 binario: `4396bcf0296993b1360d91b72d82122e34209e4a90c4664c484355cfd6dab125`
- SHA-256 UNI: `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`

El comparador toma ahora el SHA de UNI desde `uni-probe/metadata.json` cuando
un run no tiene un `analysis.json`; así la identidad de esta comparación queda
atada al UNI realmente instrumentado.
