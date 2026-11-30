# F4: contrato de actualización de proyectil, 0x8C06EAE4

El cuerpo todavía no está recuperado. Los pools y dependencias quedan en
`f4-projectile-action-update-contract-2026-10-10.json`.

Comparte consultas de actores, tabla de acción y reset con06EDDC. Añade
lookup de metadata0BD116 (5 argumentos) y parámetros0BCFEE. El parámetro
10 incrementa la palabra actor padre+4DA; el12 incrementa rival+4DA.
Los incrementos son signedword y se almacenan con estrechamiento word.

Las flags de metadata modifican49C,4EA y490. El bit20 de4A0 permite copiar
3EC del actor padre y luego se limpia. El parámetro14 se multiplica por100
y se pasa al contador por lado0A5E94. Finalmente079176 prepara otra parte
del script para la acción seleccionada. No se sustituye esta secuencia por
el update de efectos06EDDC.

Se recuperó0A5E94: si el byte27CB5D&3 es3, no escribe; en otro caso suma
increment al dword27CBE8+side*1F8, con aritmética módulo32. Pasaron15360
controles (todos los bytes de control,4 lados,5 incrementos,3 valores
iniciales), comparando orden de accesos y4096bytes del fixture global.
Evidencia:`f4-side-increment-2026-10-10.json`.

Pendientes: cuerpo06EAE4 y consultas0BD116/0BCFEE/079176, integración y
ABI/ciclos/IRQ/runtime. F4 permanece abierto.

## Parámetros0BCFEE recuperados

Cada registro mide18bytes. Los campos0..9 leen bytes unsigned en offset
field XOR1;10..13 leen bytes signed en ese mismo orden;14/15 leen palabras
signed en offsets14/16. Selector se estrecha a signedword, índice de
registro a unsignedword y campo a unsignedbyte. Base nula o campo>=16
retornan cero, pero incluso un campo inválido consulta primero la base.

Pasaron32768 controles con cuatro selectores, cuatro índices, todos los
bytes de campo, cuatro patrones consecutivos y base nula/presente. Coinciden
r0, accesos ordenados, argumentos de consulta y ausencia de escrituras.
La consulta base0BCF20 sigue sintética; no se da por verificado su cuerpo.
Evidencia:`f4-parameter-lookup-2026-10-10.json`.
Pendientes0BCF20/0BCEE8, metadata0BD116, preparación079176 y updatecompleto.

## Base de parámetros real

Se recuperaron0BCEE8/0BCF20 y se conectaron a0BCFEE. BCEE8 usa selector
word para leer el mapa35B058 y el puntero35B21C+row*98. Sin embargoCF20
estrecha selector a byte antes de esa llamada, y entry a byte para leer
la palabra de offset. Base nula o offsetFFFF retornan cero; otros offsets
se suman como unsignedword al base.

Pasaron524288 casos CF20 (256 selectoresbyte,256 entriesbyte,4 offsets,
base nula/presente) y32768 del lookup completo, ahora sin callees sintéticos.
Se verifican r0, lecturas ordenadas y ausencia de escrituras. BCEE8 fuera
del dominio byte utilizado por CF20 no tiene aún una matriz independiente.
Evidencia:`f4-parameter-base-integration-2026-10-10.json`.

Pendientes metadata0BD116, preparación079176, cuerpo06EAE4 e integración
ABI/ciclos/IRQ/runtime; F4 no se declara terminado.

### Consulta de banco de metadatos: BC748 / BD2BA

Se recuperó la consulta real del banco en C. BD2BA reduce selector y entrada a bytes, consulta el mapa `8C35B058` y el puntero `8C35B230 + fila * 0x98`, y suma el offset unsigned de 16 bits. **FFFF no es un sentinel en esta ruta**: produce `base + 65535`. La base nula retorna cero sin leer offsets.

El verificador `kofxi_verify_uni_metadata_base` pasó **524.288 casos** contra el intérprete SH-4, comparando r0 y lecturas externas en orden, sin callees sintéticos ni escrituras externas. Evidencia: `f4-metadata-base-2026-10-10.json`. BC748 se cubrió mediante el selector reducido del caller; faltan su dominio word independiente, ABI, stack privado, ciclos e IRQ. BD116, preparación 079176 y actualización completa 06EAE4 siguen pendientes; este resultado no cierra F4.

### BD116: metadatos de acción recuperados

La implementación C de `0x8C0BD116` llama a BD2BA/BC748 reales. Reduce modo a byte: 0 selecciona entradas 0/1 y 1 selecciona 2/3; los otros modos retornan cero. La máscara `8300` gana sobre `600C00`. La primera ruta usa offsets por variante, con fallback al word cero cuando encuentra FFFF; la segunda indexa la acción directamente. Acción se reduce a word y el resultado byte se extiende con signo.

`kofxi_verify_uni_action_metadata` pasó **262.144 casos** sin callees sintéticos, comprobando r0, lecturas externas ordenadas y ausencia de escrituras externas. Evidencia: `f4-action-metadata-2026-10-10.json`. Algunos seeds de acciones 0/1 se solapan con words de variantes; la comparación conserva esos alias, sin reclamar un producto cartesiano de valores independientes. No prueba ABI, stack privado, ciclos ni IRQ. Quedan preparación 079176, integración completa de 06EAE4 y los demás requisitos generales de F4.

### Preparación de script 079176 y consulta BCC3A

Se recuperaron ambos cuerpos en C. BCC3A usa bancos `8C35B238/23C`: la segunda coincidencia reemplaza la primera; la máscara especial fuerza cero. Sin coincidencias conserva el base del frame privado. 079176 borra puntero `+200` y opcode `+204`; si la consulta retorna nulo repite esas escrituras. Acción fuera del count conserva ceros. Una acción válida lee el offset word, guarda y relee el puntero, y copia su primer byte al opcode. Siempre OR 80 en `+498`.

Verificación: **32.768 casos** de lookup con frame exacto y **40.960 casos** de preparación con todos los bytes del actor y accesos externos ordenados, sin callees sintéticos. Evidencia `f4-script-preparation-2026-10-10.json`. El frame se proporciona explícitamente, y algunos seeds de count/entrada se solapan para acción FFFF. No prueba ABI/ciclos/IRQ ni integración en runtime. Próximo trabajo: cuerpo completo 06EAE4, integración A003 y requisitos generales de F4 todavía abiertos.

### Actualización completa 06EAE4 e integración en creación

Se recuperó 06EAE4 en C con los helpers reales: resolver padre/rival, tabla de acción, reset, metadatos, parámetros, recursos y preparación de script. Se preservaron lecturas repetidas, sumas word con wrap, máscara 49C `FFFFF3FF`, bits derivados del metadata byte, copia condicional de 3EC y consumo de 4A0 bit20. A003 usa este cuerpo cuando recibe un frame de lookup; el modo sin frame conserva el puente original.

**1.024 casos** del update y **2.048 casos** de creación (1.024 A002 + 1.024 A003) pasaron sin callees sintéticos, comparando accesos externos ordenados y RAM externa. Evidencia `f4-projectile-update-creation-chain-2026-10-10.json`. En creación se usaron bancos opcionales ausentes, y el update independiente usó bancos presentes. Acciones/variantes/tag del update varían juntos; no es un producto independiente completo. No prueba ABI, ciclos ni IRQ; no activa estos cuerpos en el boot normal. Los callers Sec4 siguen entregando los helpers por puente. F4 continúa abierto.

### Matriz independiente de flags y acciones del update

El verificador de 06EAE4 ahora prueba **4.096 casos**: dos bancos descriptor, todos los 256 flag bytes, copia del estado del padre off/on y acciones independientes 0/1/2/FFFF. Las acciones 2 y FFFF ejercitan el límite y valores fuera de rango del count seed 2. Pasó con helpers reales, accesos externos ordenados y toda la RAM externa comparada. Evidencia: `f4-projectile-update-action-grid-2026-10-10.json`. Variantes/tag todavía dependen de flags; los seeds de metadata/stream pueden solaparse con índices altos y se compara la memoria real resultante. No extiende la prueba a ABI, ciclos o IRQ.
