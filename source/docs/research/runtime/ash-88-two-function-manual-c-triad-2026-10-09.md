# Triada Ash 88 con selector y registrador de contacto en C

Se repitió whiff/hit/block con el mismo binario `ed2ca7d1…`, UNI, semilla,
flash inicial, equipos e input en cada par. El candidato activa juntos
`uni_normal_attack_is_far` (`0x8C07FF10`) y `uni_record_contact_pair`
(`0x8C0B4C86`). Cada comparación es entre dos partidas completas de 120
frames de pelea y conserva el análisis UNI sin diferencias de bytes.

| Caso | Overrides C que entraron | Eventos de cola en baseline/C | Contadores observados | Comparación |
|---|---|---:|---|---|
| Whiff | selector | 0 / 0 | ninguno | PASS |
| Hit | selector y registrador | 1 / 0* | vida −3; stun −6 y recuperación +1 | PASS |
| Block | selector y registrador | 1 / 0* | guardia −4 y recuperación +1 | PASS |

Los tres reportes muestran 119 muestras con estado igual, eventos observables
iguales y bloques de RAM de ambos luchadores iguales. Hit y block incluyen en
la base un evento de instrumentación asociado al store `0x8C0B4D10`; el cuerpo
C no ejecuta ese PC, así que el comparador lo omite y compara el resultado en
RAM. `*` El conteo candidato es cero por ese motivo, no porque falte la cola;
los bytes resultantes forman parte de los bloques iguales.

En whiff el selector se ejecuta como C, pero no hay entrada al registrador de
pareja, ni evento de cola, ni store de vida/stun/guardia. Así se comprueba que
el override no crea un contacto cuando la geometría no lo acepta.

Informes reproducibles:

- [`ash-88-whiff-two-function-manual-c-2026-10-09.json`](ash-88-whiff-two-function-manual-c-2026-10-09.json)
- [`ash-88-two-function-manual-c-2026-10-09.json`](ash-88-two-function-manual-c-2026-10-09.json)
- [`ash-88-block-two-function-manual-c-2026-10-09.json`](ash-88-block-two-function-manual-c-2026-10-09.json)

Esta es una equivalencia integrada parcial: input, compromiso de acción,
geometría/callback y fórmulas de efecto todavía pasan por código traducido.
Por ello la cadena piloto completa de F3 permanece abierta.
