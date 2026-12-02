# Comparación offline de variantes UNI

`scripts/diff_uni_animations.py` compara dos animIDs de sección 10 del mismo
UNI o de archivos diferentes. No requiere emulador, Ghidra, PAL ni servidor.
Usa el modelo actual de `docs/architecture/formats/uni-animations.md`, no el
modelo antiguo de secuencias de sección 3.

```sh
python3 scripts/diff_uni_animations.py rom_samples/personajes/0004_0000.UNI 4 12
python3 scripts/diff_uni_animations.py rom_samples/personajes/0004_0000.UNI 4 12 --format json --output /tmp/ash-4-12.json
python3 scripts/diff_uni_animations.py rom_samples/personajes/0004_0000.UNI 0 0 --other-uni rom_samples/personajes/0006_0001.UNI
```

Los números son **animID, no actionID**; se admiten decimal y `0x…`.
Salida Markdown por defecto, JSON para procesamiento. `--output` guarda el
informe (reemplaza el archivo indicado); sin él se imprime por stdout.

Se alinean registros por `frame_id`, manteniendo repeticiones; dentro de un
bloque sustituido se emparejan por orden. Cada cambio muestra índices de
registro y ticks acumulados, duración, sprite, offsets de dibujo, flags,
definiciones de cajas por slot y bytes extra. JSON incluye los spans crudos
completos, offsets y campos de los registros añadidos/eliminados.

La comparación conserva también los bytes +3/+6 desconocidos y la cola
completa hasta el siguiente registro o fin de animación. Esto evita perder
cambios en una cola corta que `record.extra` del parser no recoge.

## Ejemplo comprobado

En el UNI de Ash se parsean 580 animaciones (504 con el parser viejo; ver
`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`). Las animaciones **4 y 12**
tienen la misma lista de `frame_id`, pero suman **20 y 12 ticks**,
respectivamente.
El [informe generado](ash-anim-4-vs-12.md) muestra las diferencias concretas.
Esto no asigna nombres de movimientos ni demuestra cómo las invoca el juego.

## Límites

- La alineación es descriptiva; sprites repetidos pueden admitir más de un
  emparejamiento. No equivale a una alineación de estados del motor.
- Los ticks son sumas de duración almacenada. No son startup/recovery ni
  duración real de la acción: no se ejecutan scripts, loops ni transiciones.
- Se comparan cajas definidas, sin resolver herencia desde otras animaciones.
- Los límites de registro ya **no** dependen de una firma heurística: el parser
  camina cada registro como el `uni_decode_animation` del runtime. El informe no
  valida la estructura completa del UNI ni atribuye semántica a extras
  desconocidos.
  **Actualizado 2026-10-19:** la frontera heurística perdía registros reales y ya
  está sustituida; ver
  [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](sec10-segmentacion-parser-vs-runtime-2026-10-19.md).
- Una entrada vacía, alias omitido o sin registros parseables da error
  explícito; no se presenta como una animación idéntica vacía.

Pruebas sintéticas (sin ROM):

```sh
python3 -m unittest discover -s scripts -p test_diff_uni_animations.py -v
```
