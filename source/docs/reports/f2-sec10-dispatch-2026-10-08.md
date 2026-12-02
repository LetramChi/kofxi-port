# F2: despacho integrado de los handlers Sec10

La matriz de `kofxi.uni_animation.captured` ejecuta `uni_decode_animation`
contra SH-4 y C con la misma RAM inicial, usando `--lifted-callees --matrix`.
La matriz barre los 16 opcodes representables por el nibble del registro y
conserva la tabla de callbacks real de la captura; no sustituye sus punteros.
Se conserva el decoder real, el cursor, el registro destino y la comparación
de retorno, accesos intercalados y RAM externa. La prueba falla si el despacho
no alcanza los 13 destinos Sec10 y emite
`SEC10_DISPATCH_PASS targets=13 table_slots=16` al lograrlo.

En la ejecución del 2026-10-08, los 4.608 casos sintéticos recorrieron cada
uno de los 16 opcodes con 256 semillas y las fases SH-4/C. Se añadieron 768
casos que vuelven a cruzar los 16 opcodes con 16 semillas en cada una de las
tres posiciones de descriptor; antes solo se variaba el callback del primer
descriptor y los otros dos llamaban al opcode cero. Otros 48 casos
partieron de los ocho offsets Sec10 capturados de la acción piloto, cada uno
en el estado capturado y en cinco modos. Los 13 destinos aparecieron en la
matriz sintética; los offsets reales solo alcanzaron `0x8C084E7C` y
`0x8C084E96` (no-op y tipo 0). La tabla duplica sus tres primeras entradas en
los índices 13–15. El comparador también valida ABI preservada y memoria final.
Los callbacks extendidos de posición/valor y los auxiliares de colisión/cuerpo
siguen registrados como callees conocidos y se informan por separado.

Se agregaron otros 1.024 casos con el dominio completo de coordenadas de 10
bits (0–1023) en ambos ejes: el segundo usa una permutación coprima para cubrir
los 1.024 valores sin probar el producto cartesiano. Con estas variantes
también cambian las palabras de las seis cajas y los operandos de extras
extendidos, conservando las marcas de terminación de sus colas. La corrida
`kofxi.uni_animation.captured` pasa contra SH-4 y C en 75,26 s antes de
ampliar el barrido de cursor descrito abajo. La matriz sintética previa
totalizaba 6.400 casos (4.608 previos + 768 de slots + 1.024 de coordenadas);
los estados capturados con modos y los offsets reales son adicionales.

Las semillas sintéticas recorren las máscaras de descriptores/cajas, signos de
operandos y combinaciones de extras extendidos; los cinco modos de objeto se
cruzan además con los ocho registros capturados. El barrido de cursor ahora
incluye 4.096 casos (16 posiciones finales × 16 semillas × 16 opcodes) con el
stream comenzando entre el último y el decimosexto byte declarado de Sec10.
SH-4 y C deben coincidir al continuar por RAM guest contigua, lo que comprueba
esos alineamientos sin imponer un límite artificial por longitud de sección.
La corrida ampliada pasa contra SH-4/C en 119,65 s. El total sintético pasa a
10.240 casos; no es un barrido de fallos por fin de RAM ni de todas las
posiciones posibles del cursor.

Este resultado comprueba integración y equivalencia del dispatcher para los
16 índices válidos, cada posición de descriptor y el dominio de coordenadas de
10 bits bajo la matriz sintética. No demuestra el producto cartesiano de todos
los campos ni que todos esos valores aparezcan en partidas reales; tampoco
cubre callbacks no pertenecientes a esta tabla ni todas las posiciones y
truncamientos posibles del cursor.

La repetición del 2026-10-09 de `ctest --test-dir build/recomp -R
uni_animation.captured --output-on-failure` pasó 1/1 en 118,45 s.
