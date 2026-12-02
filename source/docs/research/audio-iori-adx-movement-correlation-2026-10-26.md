# Correlación de ADX cortos de Iori con acciones/animaciones

Fecha: 2026-10-26. Investigación exploratoria acotada; no modifica recursos
originales, inventario de funciones ni el status/prioridad de R01.

## Pregunta y conclusión

¿Puede asociarse alguno de los clips `ADX0000–ADX000D` con un movimiento o una
animación concreta de Iori?

**Aún no.** El usuario identificó auditivamente el primer bloque
`ADX0000–ADX000D` como voces de Iori. El UNI permite cruzar acciones con
animaciones, pero la inspección no encontró una referencia directa a esos ADX ni
un puente demostrado desde una acción hasta una solicitud/reproducción de uno de
esos clips. No se asigna ningún número de ADX a un movimiento.

Los números `0000–000D` son pequeños y pueden coincidir casualmente con índices
de acción, animación u otros campos. Revisar bloques de ADX con numeración más
alta puede servir para priorizar una exploración menos ambigua, pero **el número
de archivo por sí solo no prueba pertenencia a un personaje ni asociación con un
movimiento**. Haría falta una referencia estática validada o una observación de
audio sincronizada con la acción.

## Evidencia observada

- El recurso de Iori es `fs_extracted/0066_001F.UNI` (`charID 0x1F`); su sidecar
  es `docs/research/uni-mapped/0066_001F.UNI.mapped.json`.
- El sidecar enlaza estáticamente `actionID → Sec4 → A001 → animID`. Algunos
  enlaces iniciales son: acciones `0/1/2 → animaciones 0/1/2`; `8/9/10 → 3`;
  `11/20 → 4,5`; `12/21 → 7,8`; `13/22 → 9,10`; `14/17 → 12,13`; y
  `23/24/25 → 6`. Son enlaces de tablas, no prueba de ejecución ni nombres de
  movimientos.
- La evidencia de intérprete identifica `A001` como solicitud de animación
  (`request_animation`, handler `0x8C097E5A`). Por tanto, sus operandos `0–0D`
  no deben interpretarse como IDs ADX por coincidencia numérica.
- La inspección de la UNI y su sidecar no encontró referencias directas `ADX`
  ni una llamada/ID de voz que enlace esas animaciones con los clips.
- La documentación del runtime registra que una ruta de solicitudes entrega
  registros de 32 bytes a AICA en `0x00812200`, pero no demuestra su consumo ni
  decodifica una solicitud como uno de estos clips. No sincroniza ese envío con
  una acción de Iori.
- El inventario de ADX identifica `0090_ADX0000.ADX`–`0103_ADX000D.ADX` como el
  bloque examinado. La identificación auditiva del bloque como Iori procede del
  usuario; el inventario y la numeración no establecen por sí mismos su
  semántica.

## Receta y fuentes

1. Consultar el sidecar del UNI de Iori y recorrer `maps.action_dispatch.actions`
   para obtener `action_id`, `sec4_entry` y `anim_ids`; revisar las entradas
   enlazadas de `maps.sec4`.
2. Contrastar la semántica limitada de A001 con
   `docs/research/animation/uni-ghidra-mapping-2026-09-21.md` y la evidencia
   previa de audio en `docs/research/audio-osb-snb-dmb-2026-10-26.md`.
3. Contrastar los clips candidatos en
   `artifacts/audio-research/fs-extracted-audio-inventory.json` y la ruta de
   envío AICA en
   `docs/research/runtime/f4-sound-destination-2026-10-11.json`.

El cruce reproducible de acciones/entradas UNI también está resumido en
`docs/research/animation/uni-sec4-action-links.md`. El resultado de esa receta es
un mapa estático de animación y un límite explícito de correlación; no es una
prueba runtime ni una asignación de voz.

## Límites y siguiente evidencia útil

- No se conocen aún nombres de movimiento confirmados para los `actionID`
  listados en este estudio.
- La ruta AICA observada es infraestructura de audio general; no identifica
  archivo, programa o voz reproducidos.
- La correlación pendiente requiere registrar en el mismo instante una acción o
  animación de Iori y una solicitud/selector de banco-programa o evento AICA que
  pueda resolverse al clip. Conviene incluir un control negativo antes de
  atribuirlo.
- La grabación natural de dos jugadores y las capturas pendientes indicadas en
  `docs/research/runtime/a029-resource-natural-capture-guide-2026-10-26.md`
  siguen siendo una línea de trabajo aparte; este informe no las sustituye ni
  modifica.
- Esta exploración no cambia el orden del plan maestro: R01 y sus dependencias
  siguen siendo el trabajo principal. La búsqueda de bloques ADX con números
  más altos queda como posible exploración posterior, no como tarea prioritaria
  ni como conclusión.
