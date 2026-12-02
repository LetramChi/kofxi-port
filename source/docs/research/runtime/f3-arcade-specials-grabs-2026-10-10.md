# F3: proyectiles y agarres ya presentes en la Arcade Run (2026-10-10)

> Corrección F4: el caso positivo de dos golpes y continuación de super
> es 206→207→216 contra Benimaru en frames 2606..2699. La secuencia
> 177→290 de la revisión anterior entra en una rama que interrumpe el
> agarre. Véase [la nueva identificación](f4-shen-arcade-command-grab-supercancel-2026-10-10.md).

## Reprocesamiento

No se pidió una nueva grabación. Se reprodujo la captura existente de
`artifacts/arcade-runs/20261010T020041.480546Z/` con el logger que registra
todos los actores y las siete cajas por frame. El replay terminó en 33.446
frames con el mismo input, seed, ROM y flash inicial. Aunque el ejecutable del
replay (`49cd19ff…`) no tiene el hash del grabador (`50205486…`), sus 33.446
filas coinciden en todos los campos previos al logger ampliado (inputs, escena,
PC/PR/SR, ciclos, registros y fighters); también coinciden las 30 snapshots
completas de RAM.

Replay ampliado temporal: `/tmp/f3-arcade-replay-full-actors/`.
Extracción conservada:
[`f3-arcade-specials-grabs-2026-10-10.ndjson`](f3-arcade-specials-grabs-2026-10-10.ndjson).

## Ash

La captura contiene siete entradas a la acción 189, identificada en el frame
data local como el proyectil de Ash. Cinco ocurren frente a Kyo a gran
distancia y no cambian su vida (112). En otra secuencia, Ash entra en acción
189 en el frame 29274 frente a Terry. Terry pierde 9 de vida en el frame 29323
y otros 7 en 29324, pasando por acciones 324 y 322; su vida queda en 85.
Esto es evidencia fuerte de que el proyectil conectó, aunque el logger de
actores no observa el objeto de proyectil ni el resolver de contacto y por eso
no se marca como verificación controlada de la pareja.

Ash vuelve a entrar en acción 189 en el frame 29357 mientras Terry sigue en
acción 322; no hay otra pérdida de vida hasta el frame 29401. Es un candidato
concreto para estudiar por qué un follow-up no conecta tras el primer golpe;
la máscara de cajas por sí sola no demuestra invulnerabilidad.

La acción 192 de Ash aparece tres veces. Ninguna reduce la vida del rival. En
el frame 15467 el rival está a gran distancia; en los frames 24504 y 29517
Ash está cerca de Adel/Terry, pero el command grab no conecta y Ash recibe un
golpe poco después. Son intentos fallidos, no pruebas de la ruta exitosa ni de
un estado inválido.

## Shen: identificación histórica, corregida arriba

La primera revisión se quedó en los intentos 206/207 contra Elisabeth, a gran
distancia; esos tres casos siguen siendo intentos sin contacto. Sin embargo,
no son toda la evidencia de Shen y fue un error concluir que en la run no había
un command grab conectado.

En el frame 22012, Shen (P1, slot 2) entra en acción 177 con su caja de
agarre (slot 4) activa. Adel (P2, slot 0) pasa de acción 187 a 414 y luego
288; Shen pasa a acción 290 desde el frame 22014 y después a acción 122 desde el 22065.
La secuencia de inputs y acciones concuerda con el command grab de dos impactos
seguido de supercancel a 236236A que identificó el jugador. La vida registrada
de Adel permanece en 99 hasta el frame 22074 y baja a 95 en el 22075 durante
la acción 122 de Shen. En el frame 22166 Shen pierde 6 de vida (72→66) durante
la acción 363 mientras Adel permanece en 95. La captura por sí sola no permite
atribuir con certeza la pérdida de Adel a los dos impactos del agarre o al
super; las acciones 177/290/122/363 y la secuencia completa quedan preservadas en el NDJSON para el cotejo con los
datos del juego.

Por tanto, el caso es una evidencia natural fuerte de la ruta exitosa reportada
por el jugador, no una verificación aislada de cada impacto ni todavía un pase
integrado C-vs-SH-4. La ventana nueva 21995–22175 fue añadida a la extracción.

## Uso para F3

La run aporta evidencia natural de la ruta de Shen command grab de dos hits →
supercancel 236236A, además de los specials de Ash. El mejor caso medido con
cambios claros de vida sigue siendo Ash acción 189 contra Terry alrededor de 29274–29324; el follow-up alrededor de 29357 es el
control negativo prioritario. Para cerrar la comparación del caso de Shen y de
Ash aún falta reproducirlos contra SH-4 y C desde la misma escena inicial con
el resolver instrumentado, y separar los impactos del agarre del daño del
super en Shen. No hace falta grabar otra run por ahora.

## Ampliación controlada de F4

Los controles nativos posteriores producen acción 177 y víctima 414 con
izquierda+D, pero aún no reproducen la transición inmediata a 290 ni la
secuencia a 122. Por eso la acción 177 aislada no confirma la clase de
command grab ni los dos impactos recordados. Véase
[f4-shen-directional-grab-isolation-2026-10-10.md](f4-shen-directional-grab-isolation-2026-10-10.md).
