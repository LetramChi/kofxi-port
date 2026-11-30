# Ash: segundo ataque real con la cadena de combate C

Esta prueba repite la escena controlada Ash contra Oswald y cambia sólo el
ataque de `A` a `B`. Ash avanza a la derecha durante los frames 10–53 y sostiene
B durante 75–82. Con seed 1, el mismo binario
`2fc54563ab639369e53c453b46acb77ddfb7348d25d718932ee2dc0ad84cdcdb` y la
misma flash inicial, SH-4 selecciona la acción 94. La caja de ataque se
presenta en fight frame 82 y queda emparejada/encolada contra Oswald. En el
frame 83, la vida baja de 112 a 100 y el stun de 112 a 98. La lectura dinámica
asocia ese ataque al registro Sec3 12; en este estado se leen los valores 12
(campo 2), 14 (campo 6) y 24 (campo 15), además del índice del parámetro 12.
Estos hechos describen esta ruta observada, no el significado universal de
los campos.

Se repitió el mismo escenario con `uni_select_input_action`, el predicado C
`0x8C077D12` (`uni_action_candidate_input_080034`) y el calculador C
`0x8C0A5378` activos. El log confirma la entrada a las tres rutas durante el
ataque. La candidata conserva la acción 94, el contacto, vida 112→100 y stun
112→98. Los campos visibles (`actionID`, posición, vida, stun y guardia)
coinciden en los 180 frames; también coinciden los 360 dumps por frame de los
dos objetos de luchador, comparados a 0x600 bytes cada uno.

La evidencia de contacto de SH-4 está en
[`ash-b-action-contact-2026-10-09.json`](ash-b-action-contact-2026-10-09.json);
la lectura de la candidata está en
[`ash-b-action-contact-manual-c-2026-10-09.json`](ash-b-action-contact-manual-c-2026-10-09.json).
La comparación resumida, incluidos hashes, alcance y limitaciones, está en
[`ash-b-action-manual-c-validation-2026-10-09.json`](ash-b-action-manual-c-validation-2026-10-09.json).
Las corridas completas están bajo `artifacts/uni-decomp/ash-versus/` con los
prefijos `f3-ash-b-attack-{baseline-ram,manual-c}-2026-10-09`.

El delta de ciclos muestreados entre candidata y SH-4 varía de −80.703 a +338
(176 de 180 muestras son distintos), por lo que el resultado no demuestra
equivalencia temporal. El comparador general conserva estado `fail` por
contextos distintos en eventos de lectura y observadores de instrucciones que
el código C evita; su primer desacuerdo es contexto de registros en una lectura
con el mismo PC, dirección, tamaño y valor. La igualdad de los campos visibles
y de RAM de actor se comprobó independientemente frame a frame. Esta segunda
acción amplía la validación real del calculador, pero no generaliza aún la
fórmula a otros personajes, receptores o acciones.
