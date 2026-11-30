# Ash B: bloqueo de Oswald con la cadena C — 2026-10-09

La repetición controlada conserva el binario, seed, flash inicial, equipos y
calendario de la base. Ash avanza a la derecha durante los frames 10–53 y
sostiene B durante 75–82; Oswald retrocede durante 74–101. La base confirma
contacto bloqueado: la pareja de cajas se acepta/encola en fight frame 82 y,
en el frame 83, Oswald pierde 10 puntos de guardia antes de recuperar 1. La
muestra estabilizada es guardia 103; vida y stun permanecen en 112. No se infiere
el bloqueo sólo de la dirección mantenida: también coinciden la cola de contacto
y los stores de guardia.

Con los overrides C seleccionados, la misma secuencia retiene acción 94 de Ash,
la pareja de contacto y el efecto: vida/stun de ambos luchadores no cambian y
la guardia de Oswald acaba en 103. Los cinco campos muestreados coinciden en
180 frames. También coinciden los 360 snapshots de RAM de actor (dos actores
por frame, 0x600 bytes cada uno). Los stores de guardia son idénticos en las
dos corridas: 112→102→103→104, con el último punto de regeneración posterior al
contacto.

La traza UNI cubre frames relativos 0–140 y encuentra acción 94, con Sec3
validada contra los bytes del UNI. El comparador estricto conserva estado
`fail`: su primer evento distinto es un observador de lectura en el mismo PC,
con la misma dirección, tamaño y valor, pero distinto caller/argumentos de
registros tras ejecutar C. El C tampoco emite los 17.855 eventos internos del
predicado de distancia SH-4. El delta de ciclos de huésped por frame, C menos
SH-4, va de −83.160 a +116; por tanto, esta evidencia valida el resultado
observable y el RAM de los actores, no equivalencia de traza completa ni de
tiempo.

La ejecución y resúmenes JSON están en `artifacts/uni-decomp/ash-versus/` con
prefijos `f3-ash-b-block-{baseline,manual-c}-2026-10-09`. El resumen de contacto
es [`ash-b-block-contact-manual-c-2026-10-09.json`](ash-b-block-contact-manual-c-2026-10-09.json)
y el resumen de comparación es
[`ash-b-block-manual-c-validation-2026-10-09.json`](ash-b-block-manual-c-validation-2026-10-09.json).
El ejecutable y UNI tienen hashes `2fc54563ab639369e53c453b46acb77ddfb7348d25d718932ee2dc0ad84cdcdb`
y `79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`,
respectivamente.
