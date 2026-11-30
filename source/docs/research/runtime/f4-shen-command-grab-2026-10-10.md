# F4: agarre por comando de Shen, dos impactos

## Estado actual: agarre aceptado en C dentro del control

La combinación corregida de stack, registros y ciclos pasa **300 frames**:
campos de jugadores, metadatos y todos los 0x600 bytes de cada objeto vivo,
además de ambas parejas y sus bytes de contacto. Son 1970 muestras de
objetos, 170 de objetos temporales; el calculador de daño C entra dos veces.
Informe del binario final: `f4-input-final-shen-manual-c-2026-10-10.json`.
No declara equivalencia CPU, RAM global ni todos los receptores/timings.
El supercancel 207→216 sigue pendiente de control separado.
Las divergencias documentadas más abajo son el historial de diagnóstico.

## Reproducción mediante input

Se copió el movimiento de direcciones del replay Arcade, frames 2296..2318.
Shen miraba a la izquierda en ese contexto; se reflejan las direcciones
para el escenario P1 mirando a la derecha. Antes se acerca caminando
70 frames, sin editar posiciones, vida o recursos.

Escenario: `recomp/scenarios/shen-recorded-motion-mirrored-adelheid.toml`.
La versión sin reflejar el input produjo 187→198→224 y un golpe de 18;
se conserva como control, no como evidencia del agarre 206/207.

| Frame de pelea | Estado nativo |
|---|---|
| 120 | Shen entra en 206 |
| 129 | Shen pasa a 207 y Adelheid a 415 |
| 129 | Se acepta el primer contacto de daño |
| 131 | Vida de Adelheid 112→102 |
| 157 | Segundo contacto de daño aceptado |
| 158 | Adelheid pasa a 308 |
| 159 | Vida 102→92, Adelheid en 317 |
| 204 | Shen vuelve a 0 |
| 209 | Adelheid vuelve a 0 |

Dos impactos separados de 10 de vida, sin super. Estos valores pertenecen
al estado inicial y receptor del control; no son daño universal.
Datos con hashes y bytes de contacto:
`f4-shen-command-grab-native-2026-10-10.json`.

## Historial de comparación C y divergencias

La candidata `KOFXI_C_FUNCS=all` conserva acciones, campos de jugador,
vida y ambas parejas/bytes de contacto durante 300 frames. El calculador
de daño C entra dos veces. El cotejo completo **no pasa**: diez bytes
de Adelheid difieren en una sola muestra, frame 129, al entrar en 415.
Offsets: +268/+269, +26C/+26D, +27A/+27B, +27C/+27D, +280 y +285.

Informe: `f4-shen-command-grab-manual-c-2026-10-10.json`. No se omiten
los bytes ni se declara equivalencia por coincidir solo la vida.
El aislamiento `f4-shen-grab-override-isolation-2026-10-10.json` reproduce
la diferencia sin el helper de distancia C; ese helper solo pasa.
Contacto/daño sin los overrides de input también pasa en objetos completos.
El aislamiento adicional muestra que dispatcher solo pasa y predicados solos
reproducen el frame 129; el problema queda en las hojas de input.

## Relación con la ruta 177/290/122

El movimiento completo permite estudiar por separado el agarre 206/207
y sus dos impactos. Los controles direccionales 176/177 tienen otra secuencia.
La rama 177→290 del Arcade aún requiere su propia atribución; no se afirma
que sea el mismo agarre 206/207 ni que pruebe un supercancel.
Después de corregir la diferencia C, falta reproducir el supercancel con
recursos suficientes y separar sus impactos de los del agarre.

La búsqueda completa del replay encontró el caso natural 206/207 contra
Benimaru, seguido de acción 216. Véase
[f4-shen-arcade-command-grab-supercancel-2026-10-10.md](f4-shen-arcade-command-grab-supercancel-2026-10-10.md).

## Aislamiento adicional

Los controles de 300 frames `state94-only` y `predicates-no-state94`
reproducen ambos una muestra divergente sin diferencias de campos de jugador.
Por tanto, no se ha aislado una única hoja como causa. Comparten binario,
escenario y flash inicial con la base; resultados en el informe de aislamiento.

El control nativo `shen-recorded-grab-supercancel-adelheid.toml` termina
360 frames y reproduce 206→207, pero no selecciona 216 con el input copiado.
Falta confirmar recursos y ventana; no demuestra un fallo del supercancel
ni permite aceptar la cadena completa.

## Corrección del gate de state_94

Al cotejar `0x8C077AF4` y su helper `0x8C077B92`, se encontró una
lectura incorrecta en C: después de la segunda resolución `0x8C0A36EA`,
se comprobaba `actor+0x16` en vez de `estado_resuelto+0x16`.
SH-4 conserva ese puntero en el stack local y lo lee en `0x8C077BCC`.
La hoja C ahora usa el resultado de la segunda llamada para ese gate.
No se elimina la segunda llamada ni se presupone que ambos resultados sean
iguales. El control congelado del receptor en frame 150 pasa el verificador
existente: 48 comparaciones de selector, 20 casos de pending y 44 casos de
hojas de input; no acredita por sí solo el frame 129 ni la temporización.

Se iniciaron controles completos de 300 frames con el nuevo binario:
`artifacts/versus/f4-shen-gate-fixed-{native,c}-20261010`.
El cotejo terminó: conserva los mismos diez bytes distintos en frame 129,
sin diferencias de jugadores, metadatos de objetos ni parejas de contacto.
Informe: `f4-shen-gate-fixed-manual-c-2026-10-10.json`. La corrección del
gate es necesaria según el código SH-4, pero no resuelve esta divergencia.
El coste fijo de 78 ciclos de esta hoja también requiere revisar las rutas
de rechazo, pues la evidencia previa solo cubría las ramas ejercitadas.

## Medición de todas las ramas de state_94

El diagnóstico `KOFXI_DIAG_STATE94_CYCLES=1` combina acción 0x4E frente a
415, flags del estado 0..3 y presencia/ausencia de bit 0x80 en actor+276.
Las 16 combinaciones, forzadas sobre el snapshot del receptor en frame 150,
conservan retorno y RAM externa frente al intérprete SH-4 (stack privado
excluido). El actor+16 permanece en cero para distinguirlo del estado.

El coste omitido por C es 51, 57, 60, 72, 73, 78 u 84 ciclos según ruta.
El wrapper ahora conserva los flags de ambos resultados del resolver y
calcula el coste del gate y la continuación por separado. No presupone
que una llamada devuelve los mismos flags que la otra. El coste se sigue
sumando al final de la hoja; no se afirma equivalencia de colocación de
interrupciones dentro de ella. Evidencia con hashes y filas:
`f4-shen-state94-cycle-measurements-2026-10-10.json` y `.ndjson`.

El replay con costes de rama corregidos termina 300 frames: desaparecen los
10 bytes distintos del frame 129. Sigue sin pasar el cotejo completo: hay
una diferencia de un byte en receptor+4CE en frame 122 (SH-4=2, C=3).
Acciones, vida, metadatos y contactos coinciden. No se omite ese byte.
Informe: `f4-shen-state94-cycles-manual-c-2026-10-10.json`.

| Flags resueltos & 3 | Acción distinta de 0x4E | Acción 0x4E, bit 0x80 ausente | Acción 0x4E, bit 0x80 presente |
|---|---:|---:|---:|
| 0 | 51 | 72 | 78 |
| 1 | 57 | 78 | 84 |
| 2 | 51 | 72 | 78 |
| 3 | 73 | 60 | 60 |

Valores: ciclos SH-4 que sustituye el código C, además de los callbacks
que siguen ejecutándose en guest. Los controles fuerzan ambos resultados
resueltos al mismo registro; el wrapper guarda ambos por separado.

Los hallazgos nativos y el estado pendiente de C se añadieron al sidecar
`docs/research/uni-mapped/0008_0002.UNI.mapped.json` y al inventario de
investigación de Shen en `webapp/kofxi_web/services/research.py`.
No se amplió cobertura de bytes UNI ni se declara una fórmula universal.

## Campo restante +4CE y regresión F3

La sonda del campo +4CE registra stores de word en `0x8C077916`
(decremento) y `0x8C07792C` (recarga desde +4D0), dentro de `0x8C077838`.
Ese helper obtiene actor+4A6 como base y actualiza team+3C después del
underflow. Falta atribuir el nombre preciso del recurso de gameplay.
Las 22 escrituras del receptor en frames 115..135 coinciden en PC, frame y
byte viejo/nuevo en ambas rutas, pero la muestra de frame 122 toma 2 en
SH-4 y 3 en C. Es consistente con una diferencia de colocación temporal;
la traza por frame no prueba igualdad de ciclos ni el orden respecto a la
muestra. No se convierte esta igualdad de stores en aceptación de RAM.
La sonda solo registra el byte solapado, aunque los stores sean de 16 bits.
Informe: `f4-shen-counter4ce-writes-2026-10-10.json`.

La regresión del binario corregido pasa los tres pilotos F3: impacto,
bloqueo y fallo lejano, 180 frames cada uno, campos de jugadores y registros
completos de objetos vivos iguales. Evidencia:
`f3-regression-state94-cycles-2026-10-10.json`. Su alcance no incluye
contexto CPU ni RAM global.

## Cierre del byte restante: hoja 0x8C078768

En esta hoja se corrigieron diferencias adicionales respecto a SH-4:

- Prologue de 12 bytes, no 8: todos los callbacks reciben `frame_sp-12`.
- Retorno del primer callback `0x8C078774`, después del delay slot; antes se
  usaba `0x8C078772`.
- El segundo helper se rechaza solo si el byte de retorno es cero, como
  `tst r0,r0` seguido de `bf`. Su implementación actual devuelve 0 o 1.
- Se preparan los registros intermedios del segundo helper y los argumentos
  de `0x8C0B6440`, en lugar de rellenar r0..r3 con valores del dispatcher.
- Los costes se eligen por la última llamada realmente ejecutada: rechazo
  del primer helper 14; rechazo del segundo 22; tercera llamada 37/38 ciclos
  para acciones 38/37, más un ciclo cuando el resolver rechaza la acción.
  Así se conservan también los gates de bits altos del helper original.

La matriz diagnóstica de 20 controles forzados del receptor confirma retornos,
r0..r14, PR/SP y RAM externa, salvo stack privado. Mide costes 14, 22, 38 y 39;
las ramas de aceptación 37/38 se derivan de los bloques SH-4 y no se ejercitan
en ese snapshot. Evidencia: `f4-input078768-cycle-measurements-2026-10-10.json`.
El verificador existente completo también pasa 48 comparaciones de selector,
20 casos de pending y 52 casos de hojas de input sobre el snapshot de frame 150.

## Colocación de ciclos antes de callbacks

Antes de los dos lookups de state_94 se cargan 9 y 13 ciclos; para el gate
state_flags independiente se cargan 9. Se descuentan del coste final para
conservar el total medido. El dispatcher carga 33/40/39 ciclos antes del
primer candidato para tablas de 6/8/21 entradas, y 23 antes de cada siguiente.
Los costes totales 42/49/48 incluían nueve ciclos del epílogo de aceptación;
no se debe cargar el epílogo antes de llamar al primer candidato.

Ambos experimentos de prefijos por sí solos conservaban el byte distinto en
frame 122: `f4-shen-state-prefix-manual-c-2026-10-10.json` y
`f4-shen-dispatch-prefix-manual-c-2026-10-10.json`. El cierre se observó con
la combinación que también corrige 0x8C078768. No se atribuye todo el efecto
a una única modificación ni se afirma equivalencia de todas las interrupciones.

## Actualización: control de supercancel con preparación natural

El supercancel ya se reproduce en un escenario controlado de 2500 frames.
La cadena y los límites del cotejo C se describen en
`f4-shen-warmup-supercancel-2026-10-10.md`. El agarre aislado mantiene su cierre;
la cadena con 216 sigue pendiente por tres bytes del buffer en +2327.
Los wrappers genéricos de input también distinguen retorno rechazado/aceptado:
24/25 ciclos, 30/31 para 077D12 y 33 para la aceptación de 077C4E.
`f4-generic-input-cycle-measurements-2026-10-10.json` registra 36 controles
con helpers sintéticos locales; mide el contrato del wrapper, no la aceptación
del comando original ni equivalencia global del juego.

## Cierre del control de supercancel

Tras incorporar ciclos de contacto y daño, la cadena 206→207→216 contra
Adelheid pasa 2500 frames con jugadores, objetos completos y tres contactos
iguales: `f4-damage-cycles-warmup-manual-c-2026-10-10.json`.
Este resultado reemplaza el estado pendiente de las secciones históricas;
no sustituye la atribución exacta de medidores ni otros receptores/orientaciones.
