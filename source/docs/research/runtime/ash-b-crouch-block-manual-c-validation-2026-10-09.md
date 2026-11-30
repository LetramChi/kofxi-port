# Ash B contra guardia agachada de Oswald: validación de la cadena C — 2026-10-09

El escenario usa la misma secuencia de Ash B contra Oswald, con P2 manteniendo
abajo y atrás desde el fight frame 74. Oswald pasa a la acción agachada `51` y
la pareja de cajas se acepta/encola en el frame 82: Ash está en acción 94 y el
defensor en 51, slot 3. El frame siguiente muestra guardia agachada `53`; la
guardia baja 112→102 y recupera un punto (102→103), mientras vida y stun siguen
en 112. La regeneración posterior lleva guardia a 104.

Con los mismos inputs, binary, UNI y flash, los overrides C conservan la acción
del atacante, la pareja de contacto y el resultado defensivo. Los cinco campos
visibles coinciden en los 180 frames; también coinciden los 360 snapshots RAM
de actor (dos actores por frame, 0x600 bytes cada uno). Los tres stores de
guardia se corresponden exactamente.

El comparador integral permanece en `fail`: su primera diferencia es el evento
del observador de lectura con igual PC/dirección/tamaño/valor, pero distinto
contexto de llamada y registros después de omitir instrucciones SH-4. Los
eventos internos de distancia tampoco se producen desde C. El delta de ciclos
C menos SH-4 va de −83.165 a +85 en los 180 frames. Por ello se valida el
resultado observable y RAM de actor, pero no equivalencia estricta de la traza
ni timing.

Las corridas están en `artifacts/uni-decomp/ash-versus/` con prefijos
`f3-ash-b-crouch-block-{baseline,manual-c}-2026-10-09`. La evidencia de
contacto base y C está en
[`ash-b-crouch-block-contact-2026-10-09.json`](ash-b-crouch-block-contact-2026-10-09.json)
y [`ash-b-crouch-block-contact-manual-c-2026-10-09.json`](ash-b-crouch-block-contact-manual-c-2026-10-09.json); el resumen de comparación
es [`ash-b-crouch-block-manual-c-validation-2026-10-09.json`](ash-b-crouch-block-manual-c-validation-2026-10-09.json).
