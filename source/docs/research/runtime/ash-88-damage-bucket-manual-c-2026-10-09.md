# Ash 88: factor por bucket de daño en C

`0x8C0A52CA` selecciona un multiplicador de una tabla runtime de tres pares
(float breakpoint, float scale). Primero obtiene un valor signed de 16 bits del
mapa de receptores (`0x8C27CCA0`), lo convierte a float y calcula
`mapped_value / 112.0 * 100.0`. Recorre los pares en orden y devuelve la escala
del primer breakpoint que no sea mayor que ese umbral; si ninguno coincide,
devuelve `1.0`. La tabla observada empieza con los breakpoints 40, 15 y 0, y
escalas 1.0, 0.75 y 0.5. La tabla se lee de RAM en tiempo de ejecución.

`uni_combat_damage_bucket_scale` en C reproduce el lookup, la conversión y las
comparaciones en el mismo orden. El verificador parte de la RAM y registros
capturados al entrar al helper real y compara el resultado FR0 bit a bit y los
bytes RAM modificados frente al intérprete SH-4. Pasa los 16 selectores de
clase/grupo. Esto valida el helper aislado con los valores de entrada
capturados; no prueba todos los valores posibles de la tabla ni todos los
estados de combate.

El verificador también compara 416 casos sintéticos de límite: 16 combinaciones
de fila/grupo, dos tablas runtime distintas y 13 valores signed de entrada que
rodean sus breakpoints. SH-4 y C coinciden bit a bit en FR0 y en RAM externa.
Esto cubre la selección dinámica y los lados de esos umbrales; las tablas
sintéticas no sustituyen la validación de datos de otros personajes o escenas.

La prueba integrada compara la misma pelea reproducible de Ash 88 contra Kim,
con los mismos binario, UNI, flash inicial y escena. El candidato mantiene en C
el selector cercano/lejos, el registro de pareja de contacto, el parámetro
escalado `0x8C0A500C`, la escala por receptor `0x8C0A522C` y este helper. En 119
muestras no hay primera divergencia en estado ni eventos observables; las dos
regiones capturadas de RAM de luchadores y los contadores coinciden (vida
112→109, stun 112→106). El comparador reporta aparte un primer delta de dos
ciclos y un contexto PC distinto más adelante. También registra observadores de
instrucciones que C omite, por lo que el resultado no afirma equivalencia de
ciclos, PCs, RAM global o dispositivos.

La salida estructurada completa está en
[`ash-88-damage-bucket-manual-c-2026-10-09.json`](ash-88-damage-bucket-manual-c-2026-10-09.json).
El calculador superior `0x8C0A5378` ya fue recuperado y probado con el caso
Ash 88; su implementación y límites están descritos en
[`ash-88-damage-compute-static-2026-10-09.md`](ash-88-damage-compute-static-2026-10-09.md).
F3 sigue abierto porque falta generalizar los parámetros y validar otros
receptores/acciones, cubrir variantes de contacto y cerrar la cadena completa
desde input. La prueba integrada de esta página sólo sustenta el golpe Ash 88.
