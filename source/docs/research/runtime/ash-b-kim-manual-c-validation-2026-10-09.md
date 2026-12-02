# Ash B contra Kim: receptor distinto en la cadena C — 2026-10-09

La corrida conserva seed, inputs, personaje atacante, orden/líder, binary y
flash de Ash B contra Oswald; sólo cambia el defensor principal a Kim. SH-4
selecciona acción 94 y acepta/encola la pareja en fight frame 82. En el frame
83, el acumulador de vida de Kim recibe −11 y el de stun −14. Con Oswald, la
misma acción Ash B y el mismo parámetro Sec3 observado producen −12 vida/−14
stun. En ambas lecturas el atacante usa registro Sec3 12 y los campos 2/6/15
valen 12/14/24; los bytes de la tabla no explican por sí solos la diferencia
de un punto en vida. La observación demuestra un efecto dependiente del receptor
en este par de casos, sin generalizar la fórmula ni nombrar el campo.

Con el selector de acción, los candidatos de input y el calculador de daño C
activos, Kim conserva acción de reacción `305`, vida 112→101 y stun 112→98.
Los cinco campos visibles coinciden en 180 frames y los 360 snapshots por frame
de RAM de actor (0x600 bytes cada uno) son idénticos. Los seis stores de
vida/stun coinciden entre SH-4 y C.

El comparador integral permanece en `fail` por el contexto distinto del primer
evento observado de lectura y por la diferencia temporal. Los 180 ciclos
muestreados difieren entre −79.067 y +163 ciclos (C menos SH-4); el estado
observable y RAM de los actores sí coinciden por frame. Esto añade un segundo
receptor para la misma acción y una diferencia de salida que debe explicarse
al completar la fórmula.

Las corridas están bajo `artifacts/uni-decomp/ash-versus/` con prefijos
`f3-ash-b-kim-contact-{baseline,manual-c}-2026-10-09`. Los informes de contacto
están en [`ash-b-kim-contact-2026-10-09.json`](ash-b-kim-contact-2026-10-09.json)
y [`ash-b-kim-contact-manual-c-2026-10-09.json`](ash-b-kim-contact-manual-c-2026-10-09.json); el resumen de comparación está en
[`ash-b-kim-contact-manual-c-validation-2026-10-09.json`](ash-b-kim-contact-manual-c-validation-2026-10-09.json).
