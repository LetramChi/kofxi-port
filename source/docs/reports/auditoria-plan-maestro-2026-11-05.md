# Auditoría editorial del plan maestro — 5 noviembre 2026

## Alcance

Revisión del [plan maestro](../plans/plan-maestro-decomp-port.md) como documento
rector: estructura, cifras repetidas, contradicciones y cumplimiento de su propia
regla de mantenimiento. **No** se ejecutó runtime, no se aceptó ningún lote
R01–R05 y no se cambiaron prioridades. El inventario se reconcilió en un lote
posterior del mismo día, documentado en
[el informe de reconciliación](reconciliacion-inventario-0c6338-2026-11-05.md).

## Hallazgos y correcciones

1. **Cronología R01 fuera de lugar.** Unas 792 líneas (70 % del plan) eran
   actualizaciones cronológicas de R01/A029. Eso contradice §6: «No añadir
   sucesivos “actualización posterior” sobre instrucciones contradictorias:
   reemplazar el estado vigente y remitir la evolución a informes o al
   historial». Se trasladaron íntegras a
   [la cronología R01](../archive/r01-cronologia-2026-11-05.md) y el plan
   conserva un estado compacto con tabla de dependencias, cinco puentes
   abiertos, bloqueo actual y trabajo que sí puede avanzar.
2. **Bloqueo invisible.** El plan decía «siguiente lote principal R01» sin
   hacer visible que su implementación está bloqueada por los cuatro callsites
   `0A23FE/0A24C8/0A24EE/0A24F8`. Se añadió una lectura rápida en §2 y se marcó
   R01 como «en curso, bloqueado» en la tabla de §3, sin cambiar el orden.
3. **Cifra de aceptaciones.** El texto hablaba de «veinte aceptaciones del corte
   25-oct», mientras la tabla y el índice actual cuentan 22. Ahora se declaran
   ambos valores y se mantiene la advertencia de que no son un censo exhaustivo.
4. **Tamaños desconocidos.** Decía «faltan tamaños» de tres direcciones, pero el
   resumen declara cuatro desconocidos. Se añadió `0x8C0C3B34` a
   `0x8C0CD9C4`, `0x8C0556F0` y `0x8C075A2C`. Los cuatro quedaron resueltos en
   la reconciliación posterior.
5. **Navegación.** Se enlazó la cronología desde la jerarquía documental, el
   estado vigente y el historial; se registró el traslado en el
   [archivo](../archive/README.md).
6. **Reconciliación de inventario.** Al resolver `0x8C0C3B34` se encontraron 25
   entradas del dispatcher `0C6338` ausentes del manifiesto, un destino directo
   adicional y 11 entradas de `0C0D67xx`; en total 37 altas y 14 tamaños corregidos
   o resueltos. El manifiesto pasa a 3791 direcciones, 3791 tamaños
   conocidos y 0 desconocidos. Detalle, método y límites en
   [el informe de reconciliación](reconciliacion-inventario-0c6338-2026-11-05.md).

## Verificación

- El cuerpo trasladado conserva las 792 líneas de la sección original. La única
  diferencia mecánica es el salto de línea final que separaba la sección de
  «Condiciones del bloque»; no se perdió texto.
- Todas las rutas de los documentos tocados resuelven: plan, cronología,
  archivo, informe macOS, reconciliación, índice de evidencia, especificación de
  DreamRecomp y README de `recomp/`.
- `git diff --check` no reporta espacios incorrectos.
- `wc -l` del plan: 1132 → 442 líneas en la consolidación (448 tras añadir la
  evidencia de input físico el mismo día); la cronología conserva 801 líneas
  (cabecera + cuerpo).
- Manifiesto regenerado: 3791 direcciones, 3791 tamaños conocidos, 0
  desconocidos; 40 rangos del bloque `0C6338` sin solapes y con `rts`+delay, y 11
  funciones en `0C0D67xx` sin solapes. Llamadas: 10281 sitios en 3791 cuerpos, 0
  directas sin destino; alcanzabilidad calculada: 3207 potencialmente vivas y 584
  candidatas no alcanzadas.
- El [índice de evidencia](indice-evidencia-2026-11-05.md) y el mapa de lectura
  de §1 se añadieron en este mismo corte.

## Reconciliación incorporada

`0x8C0C43C0` resultó ser una función independiente de 18 bytes
(`rts` en `0x8C0C43CE` + delay slot), destino de tabla del dispatcher. Al
revisar el bloque completo se encontraron **25 entradas ausentes** y **14
tamaños corregidos o resueltos** (incluido `0x8C0C3B34` = 940); además se
añadió `0x8C086FE0` como destino directo y 11 funciones en `0C0D67xx`, hasta **37
altas**. Los cuatro tamaños
desconocidos quedaron resueltos:

| Dirección | Tamaño final |
|---|---:|
| `0x8C0CD9C4` | 426 (`0x1AA`) |
| `0x8C075A2C` | 296 (`0x128`) |
| `0x8C0556F0` | 112 (`0x70`) |
| `0x8C0C3B34` | 940 (`0x3AC`) |

La evidencia, las 37 altas y los límites están en
[el informe de reconciliación](reconciliacion-inventario-0c6338-2026-11-05.md).

## Límites

- Llamadas y alcanzabilidad se recalcularon con el inventario de llamadas y
  las entradas nuevas; no son una reproducción exacta del cierre Ghidra.
- La auditoría cubre el bloque `0C6338` y un destino directo; otras regiones
  pueden tener omisiones similares y no se revisaron.
- No se añadió C, comparación ni aceptación para las entradas nuevas.
- La cronología archivada es evidencia histórica, no autoridad vigente; las
  prioridades siguen en el plan maestro.
- Este cambio no altera estados por función, no retira puentes y no cierra R01,
  F7 ni ninguna fase.

## Cierre del corte editorial

- **Hecho:** cronología R01 archivada, estado compacto, lectura rápida, índice
  de evidencia y mapa de lectura.
- **Hecho:** reconciliación del bloque `0C6338`, un destino directo y `0C0D67xx`
  (37 altas, 14 tamaños, 0 desconocidos); llamadas y alcanzabilidad actualizadas.
- **Pendiente:** revisar otras regiones con el mismo método y cerrar la unión
  global. Nada de esto cierra R01–R05 ni F7.
