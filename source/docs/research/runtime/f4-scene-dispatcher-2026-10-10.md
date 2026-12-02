# F4: dispatcher de continuaciones `0x8C0CD9C4`

Fuente: `build/recomp/games/kofxi/gen/kofxi_part_12.cpp`, función completa
`0x8C0CD9C4..0x8C0CDB6E`. Extracción reproducible:

```sh
python3 scripts/study_recomp_scene_dispatcher.py --out docs/research/runtime/f4-scene-dispatcher-2026-10-10.json
```

El JSON conserva SHA-256 de la fuente y orden de llamadas por rama. La ejecución
extrajo nueve registros, incluidos el caso por defecto. Es evidencia estática;
no demuestra que los callbacks se ejecutaran durante las capturas.

## Orden y selección

Siempre llama primero `095814`, después `0A39C8` y conserva los dos bits bajos
del resultado en pila. Lee la palabra de escena `27CB64`. Para `0102` llama
`079B50` con el argumento original y luego `095568`, y retorna sin consultar
`0CD84C`. Para otras escenas consulta ese selector y registra mediante
`079B32(callback, argumento original)`:

| Selector | Callback | Operaciones adicionales |
|---|---|---|
| 0 | `0CA038` | Ninguna |
| 1 | `0D1D60` | Ninguna |
| 2 | `0D1E14` | Antes: consulta `0A3AF0`, llama `0CEC3C` y `0CEC4A` |
| 3 | `0D3754` | Después: `095568`, `095600` |
| 4 | `0D73F8` | Después: `095568`, `095668` |
| 5 | `0D1D60` | Ninguna |
| 6 | `0E9B0C` | Después: escribe byte `13` en `27CA9C` |
| 7 | `0EAD2C` | Después: `095568` |
| Otro | `0D1D60` | Ninguna |

Todas las direcciones de esta tabla tienen prefijo `0x8C`. La recuperación
actual de `0CD84C` devuelve `1, 2, 4, 6, 7`; las ramas restantes existen en el
dispatcher, pero esto no prueba su alcance en ejecución real ni permite borrarlas.

## Rama 2: mutación previa al registro

Si el bit 0 de `0A3AF0` está activo, pasa `0` a `0CEC3C` y `1` a `0CEC4A`.
Si no lo está, pasa respectivamente `1` y `0`. `0CEC3C` escribe solamente el
argumento truncado a byte en una posición de su pila privada y retorna.

El prefijo de `0CEC4A` usa el argumento truncado a byte como índice:

- escribe cero en `27CBAE + índice * 504`;
- borra su bit en el byte `27CB5D`;
- pone su bit en el byte `27CB5E`.

Esas escrituras preceden al registro de `0D1E14`. El resto de `0CEC4A` todavía
requiere recuperación y verificación; no se presenta este prefijo como la función
completa. Los índices que pasa este dispatcher son exclusivamente cero o uno.

## Pendiente

Actualización posterior: los cuerpos C del dispatcher y las dependencias están
recuperados en `uni.c`. La composición y sus límites se registran por separado
en `f4-scene-dispatcher-c-2026-10-10.md`; el texto siguiente conserva el alcance
de este primer estudio estático.

Recuperar y verificar las dependencias con efectos reales, comprobar la composición
del dispatcher y atribuir sus registros a una ejecución temporal del replay.
Los nombres ganador, fin de round o avance de stage siguen sin certificarse para
estos callbacks. Este hallazgo no cierra F4 ni activa código nuevo en el juego.
