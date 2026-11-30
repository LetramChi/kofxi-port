# Contrato e integración opt-in del nibble 5 de UNI

## Estado actual — aceptación integrada del 23-oct

La composición posterior con el nibble 1 también pasa: 5228 entradas/retornos
del reset y 13 de este handler, con 3651 frames, 19 binarios y 3360 huellas
conservados. [Prueba conjunta](uni-nibble1-5-composition-2026-10-23.json).

El recomp con `KOFXI_C_FUNCS=uni_extra_scaled_channel16` completa el replay
Duck/Gato con **13 entradas y 13 retornos** del cuerpo C. Frente al control
traducido del mismo binario conserva los 23 campos de 3651 frames y 19 archivos
binarios: ocho pares RAM/CPU (incluido frame 3650), WAV, flash final e inicial AMD.
Las huellas de los 3360 renders coinciden con la referencia previa. Ambos procesos
terminan normalmente. [Resultado y hashes](uni-nibble5-integrated-replay-2026-10-23.json).

El reemplazo queda aceptado **solo como opt-in en ese corpus**, sin habilitarse
por defecto ni con `all`. El inventario registra la evidencia mediante
`function_runtime_evidence.json`, validando hash del informe, dirección,
resultado y cobertura positiva. Los totales de direcciones/C/comparadas no cambian.
Una dirección tiene ahora integración/aceptación explícitas; las demás siguen
sin determinar, no se consideran fallidas ni aceptadas por inferencia.

Quedan por ampliar otras ramas, aliases/solapamientos con dispositivos reales,
fallos de acceso y evidencia independiente de CPU. Este cierre parcial del
handler no cierra el intérprete Sec4, las demás secciones UNI ni fullspeed.

## Historial del contrato y sus pruebas

La función C `uni_extra_scaled_channel16` conserva el resultado semántico
verificado de `0x8C083B9C`; sus 393552 casos comparan accesos externos, retorno y
RAM. Eso no basta para activar un reemplazo completo del cuerpo SH-4.

Se revisó el cuerpo traducido actual en `kofxi_part_07.cpp`, desde la entrada
`0x8C083B9C` hasta el delay slot de retorno en `0x8C083C18`. Es evidencia del
contrato del runtime actual, no una segunda implementación independiente de
la CPU ni un nuevo tamaño medido por Ghidra para el inventario.

## Efectos que el adaptador debe conservar

- Reserva 16 bytes de stack, guarda stream en `SP+12`, destination en `SP+8`,
  byte bajo del modo en `SP+7` y operando con signo en `SP+0`; restaura SP al salir.
- Lee el operando incluso si el modo no escribe un canal. El stack puede
  observarse en snapshots y no debe desaparecer de una comparación completa.
- Devuelve `r0=2`; además modifica registros temporales y T. En modo 2 escribe
  `r1=destination`; en modo 1 y otros conserva el r1 de entrada. No basta con
  comparar únicamente r0 o aplicar la convención de un compilador C host.
- El traductor actual acumula 39 ciclos para modo bajo 1, 41 para 2 y 21 para
  otros. Son cuentas de este modelo, aún pendientes de comparación independiente.
- Comprueba IRQ al entrar. El adaptador debe mantener ancla de PC, punto de
  entrega y comportamiento ante retorno no local; no puede saltarse esa consulta.
- Las escrituras requieren contexto de instrucción y orden de accesos cuando
  hay observadores, watch/journal o direcciones que no sean RAM ordinaria.

## Puertas antes de habilitarlo

### Avance del contrato de registros y stack — 23-oct

Se añadió `uni_extra_scaled_channel16_regs` como variante del mismo cuerpo
original, sin sumar otra función original al inventario. Conserva el stack,
temporales, T y las recargas de memoria. No llama al helper semántico: sus
variables locales no conservarían las recargas cuando destination pisa operandos
guardados en el stack. Todavía no se registra como override del juego.

Pasan 864 casos contra instrucciones originales: tres semillas de contexto,
aliases P1/P2, ocho modos, tres colocaciones de destination y seis del operando,
incluidas posiciones del stack. Se comparan campos enteros/banco/FPU/especiales,
cuentas de ciclos del runtime, los 16 MiB completos y accesos de datos ordenados.
El intérprete conserva PC en el RTS `8c083c16`; la API C devuelve el destino PR
en su campo PC. Ambos se comprueban separadamente; no se afirma igualdad literal
entre esas representaciones. Pasa además un callback de entrada que verifica
PC, SP y ciclos previos al prologue y cambia el modo consumido por el cuerpo.

Se conservan también los 397992 casos del helper semántico. Los casos nuevos
usan RAM ordinaria; no prueban punteros que se corrompan hasta dirigir accesos
a MMIO. Siguen pendientes IRQ real, tags PC de accesos, MMIO y activación opt-in
con cobertura del handler en replay. No se cierra equivalencia independiente
de CPU: el intérprete comparte helpers del runtime.

[Resultado, alcance y hashes](uni-nibble5-register-contract-2026-10-23.json).
Log local: `artifacts/audit-20261022/nibble5-register-verification-03.txt`.

### Puente de memoria — avance posterior del 23-oct

El cuerpo con registros admite ahora `UniExtraMemory`: callbacks opcionales
de lectura y escritura con PC original, dirección y ancho. Sin puente conserva
el HAL de RAM anterior; con puente puede delegar a los accesores `Memory::*_at`
sin colapsar un dispositivo a RAM ni perder el tag de instrucción. Se etiquetan
los 29 accesos estáticos del cuerpo.

Pasan 160 casos contra instrucciones originales, combinando stream RAM/MMIO,
destination RAM/MMIO, ocho modos y cinco operandos de frontera. Se conservan
los accesos ordenados **incluido su PC**, el estado del dispositivo de prueba,
los campos Ctx/ciclos y los 16 MiB completos. Se comprueba también que los tags
de memoria se restauran después de cada acceso. El PC de referencia se obtiene
del contexto del intérprete al efectuar el acceso; no se da por válido solo
porque la etiqueta se haya extraído del código emitido.

Se mantienen los 397992 casos semánticos, los 864 de registros/stack y el callback
de entrada. Esto verifica un dispositivo sintético, no todos los dispositivos
ni todas sus interacciones con el CPU. Faltan el adaptador al Ctx vivo, entrega
real de IRQ/retorno y aceptación integrada con contador positivo del handler.

[Evidencia y hashes](uni-nibble5-memory-bridge-2026-10-23.json).
Resultado local: `artifacts/audit-20261022/nibble5-memory-bridge.txt`.

### Adaptador vivo e IRQ — avance posterior del 23-oct

`recomp/devices/uni_extra_abi.h` conecta el cuerpo C al Ctx y a Memory. Publica
registros y ciclos antes de cada acceso y recoge los cambios de observadores
y dispositivos al regresar. El único polling del handler se entrega sobre el
Ctx vivo antes del prologue C. Los ciclos locales son deltas; no se trunca el
reloj guest de 64 bits.

Pasan 288 combinaciones de modo, prioridad TMU, máscara, BL, pending y deadline.
Hay 12 IRQ/RTE reales por cada ruta (original/adaptada), con vector RTE de prueba.
Se conservan contextos de polling, registros, RAM completa, INTEVT y pending.
El PC ordinario al retornar se trata con la convención explícita anterior.
Cuatro casos adicionales cambian PR desde un observador de lectura: el adaptador
propaga el retorno no local correcto y conserva contexto/RAM frente al original.
Los 160 casos RAM/MMIO también pasan por el adaptador completo, además del puente
C crudo, conservando tags y estado de dispositivo.

Esto verifica el modelo IRQ de este runtime, no una CPU independiente. La opción
`KOFXI_C_FUNCS=uni_extra_scaled_channel16` registra solo este reemplazo, con
contadores de entradas y retornos al terminar. No se añade al arranque por
defecto ni a `all`. La aceptación del replay requiere además cobertura positiva.

[Pruebas del adaptador y hashes](uni-nibble5-live-adapter-2026-10-23.json).

### Puertas históricas y aceptación pendiente

Actualización 23-oct: el verificador suma 4440 casos de solapamiento alineado
entre stream y destination, incluyendo aliases virtuales distintos de la misma
RAM. Pasan **397992 casos** en total con accesos ordenados, r0 y 4096 bytes
externos iguales. Cubre offsets pares 0..0x48, fronteras de signo y modos con
byte alto. No cubre solapamiento con el stack ni excepciones de alineación.
Resultado: `artifacts/audit-20261022/nibble5-overlap-verification.txt`.
[Hashes y alcance](uni-nibble5-overlap-2026-10-23.json).

1. Comparar C más adaptador contra instrucciones originales: todos los
   registros (incluidos banco/FPU/especiales), ciclos, PC/PR y RAM completa,
   incluyendo el stack de llamada.
2. Variar registros iniciales, SP, aliases, solapamiento de argumentos y modos.
   La prueba semántica actual no cubre aliasing entre stream, destination y stack.
3. Verificar polling de IRQ, retorno y observadores; separar explícitamente
   contratos restringidos a RAM de una afirmación general sobre MMIO.
4. Activación opt-in con contador de entradas y replay integrado que realmente
   invoque este handler; comparar la primera divergencia y las anclas disponibles.

En el corte inicial, el manifiesto conservaba `integrated_runtime` y `accepted_scenario` sin determinar.
Se corrigió el generador para que las entradas C fuera del export Ghidra también
registren su header real; se regeneraron inventario y resumen sin aumentar
los conteos de funciones, comparación ni integración.

También se corrigió `scripts/describe_extra_nibbles.py`: detecta builds Windows,
exige cuerpos presentes y extrae la definición exacta del handler. Antes podía
buscar una declaración/referencia y tomar una ventana arbitraria de texto, o
producir una tabla vacía al no existir el build Linux. La salida actual enumera
stores e instrucciones, incluidos registros base diferentes de r2; es un índice
textual y no adjudica automáticamente significado a campos ni a aliases de stack.
