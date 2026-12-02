# Ash B contra Oswald en el aire: validación de la cadena C — 2026-10-09

El escenario repite la misma configuración de Ash B contra Oswald, pero P2
salta desde el fight frame 70. A la hora del contacto Oswald está en el aire:
su Y pasa de 672 a 554 y su acción `11` cambia a `362` al entrar en hitstun.
La pareja de cajas se acepta y se encola en el frame 82: Ash está en acción
94 y Oswald en 11, slot de caja 3. En el frame 83 Oswald pierde 12 de vida y
14 de stun. La acción de Ash no altera ni la distancia ni el valor del parámetro
Sec3 observado respecto al golpe conectado contra el defensor en suelo; este
resultado sólo describe esta acción, personaje y receptor.

Con los mismos inputs y el mismo binario, la cadena C vuelve a conservar acción
94, la pareja de contacto, el cambio a la acción de reacción 362 y los stores
112→100 de vida y 112→98 de stun. Coinciden los campos visibles en los 180
frames y los 360 snapshots por frame de los dos actores (0x600 bytes cada
uno). Los seis stores observados de vida/stun son iguales en SH-4 y C.

El análisis UNI compara 141 frames de la ventana instrumentada y encuentra 50
mapeos sin discrepancia de bytes. El comparador completo conserva estado
`fail`: la primera diferencia de observador sigue siendo una lectura con igual
PC, dirección, tamaño y valor, pero distinto contexto de llamada/registros, y
C omite los eventos internos del predicado de distancia. El delta de ciclos
C menos SH-4 en 180 frames va de −92.457 a +334, por lo que no hay equivalencia
de timing ni de traza de instrucciones. El resultado amplía la cobertura de
contacto aéreo y C integrado, pero no cierra F3 ni prueba una fórmula universal.

Las corridas completas están bajo `artifacts/uni-decomp/ash-versus/` con
prefijos `f3-ash-b-air-contact-{baseline,manual-c}-samples-2026-10-09`. El
resumen de contacto base es
[`ash-b-air-contact-2026-10-09.json`](ash-b-air-contact-2026-10-09.json), el
análisis C es
[`ash-b-air-contact-manual-c-2026-10-09.json`](ash-b-air-contact-manual-c-2026-10-09.json)
y la comparación reproducible es
[`ash-b-air-contact-manual-c-validation-2026-10-09.json`](ash-b-air-contact-manual-c-validation-2026-10-09.json).
Ambas corridas usan binary SHA-256
`2fc54563ab639369e53c453b46acb77ddfb7348d25d718932ee2dc0ad84cdcdb`, UNI
SHA-256 `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`
y la misma flash inicial.
