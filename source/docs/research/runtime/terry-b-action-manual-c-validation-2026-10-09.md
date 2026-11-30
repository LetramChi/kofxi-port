# Terry: input B y efecto de la acción 94 con la cadena C

Se mantuvo la escena y calendario del caso Ash B contra Oswald, cambiando el
personaje líder de Ash a Terry. Con seed 1, el mismo binario en base y
candidata, y la misma flash inicial, Terry avanza a la derecha durante los
frames 10–53 y sostiene B durante 75–82. SH-4 selecciona la acción 94, presenta
la caja en fight frame 83 y encola la pareja de contacto contra Oswald. En
fight frame 84, la vida cambia de 112 a 99 y el stun de 112 a 98. El registro
Sec3 observado es 12, igual que en Ash B; el valor asociado al campo 2 es 13
para Terry y 12 para Ash, mientras el campo 6 da 14 en ambos. Esto muestra una
diferencia de entrada entre personajes para la misma acción, sin asignar
significado universal a esos campos.

La candidata activa `uni_select_input_action`, el predicado C
`0x8C077D12` (`uni_action_candidate_input_080034`) y el calculador
`0x8C0A5378`. El log registra 659 entradas al predicado y una al calculador.
Terry conserva acción 94 y el efecto observado. Los campos visibles
(`actionID`, posición, vida, stun y guardia) coinciden en los 180 frames; los
360 dumps de RAM de actor (dos actores × 180 frames × 0x600 bytes) también
coinciden.

La traza SH-4 está en
[`terry-b-action-contact-2026-10-09.json`](terry-b-action-contact-2026-10-09.json);
la de la candidata, en
[`terry-b-action-contact-manual-c-2026-10-09.json`](terry-b-action-contact-manual-c-2026-10-09.json).
El resumen de comparación, hashes y límites está en
[`terry-b-action-manual-c-validation-2026-10-09.json`](terry-b-action-manual-c-validation-2026-10-09.json).
Las corridas completas están bajo `artifacts/uni-decomp/ash-versus/` con los
prefijos `f3-terry-b-{baseline-ram,manual-c}-2026-10-09`.

El delta de ciclos (candidata menos SH-4) va de −80.427 a +21, con las 180
muestras distintas. El caso demuestra igualdad de estado visible y RAM de actor
para esta ruta, no equivalencia temporal, todos los estados de contacto ni una
fórmula general para otros receptores y ataques.
