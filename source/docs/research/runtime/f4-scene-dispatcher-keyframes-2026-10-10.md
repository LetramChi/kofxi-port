# F4: selector y dispatcher sobre capturas Arcade reales

Se comprobaron los 44 keyframes originales: 30 de
`20261010T020041.480546Z` y 14 de `20261010T140935.195789Z`.
Cada RAM se verificó por SHA-256 contra el inventario previo. Los rangos
de código de las 21 funciones de la cadena coinciden con el payload original
en todas las capturas. No se reemplazó el código de esas capturas para la prueba.

## Resultado

Pasaron **88 casos**, selector y dispatcher por cada captura, con callees
reales del intérprete. Se compararon accesos externos ordenados (ancho,
dirección, valor) y los 16 MiB de RAM, excluyendo únicamente el intervalo
de pila privada del fixture `0x8C00D000..0x8C00E000`. El retorno se comparó
para el selector; el dispatcher tiene contrato semántico void.

| Resultado del selector | Capturas | Callback registrado por el dispatcher |
|---|---:|---|
| 1 | 34 | `0x8C0D1D60` |
| 2 | 8 | `0x8C0D1E14` |
| 4 | 2 | `0x8C0D73F8` |

La composición C reproduce esos registros y los efectos en RAM de cada
captura. La prueba invoca aisladamente el dispatcher con una tarea artificial
en `0x8CFF0000` cuyo campo +12 se inicializa a `0x8C0D1D60`. Esto no identifica
la tarea real del juego ni prueba que ese dispatcher se ejecutó en esos frames.
Los callbacks se registran, pero no se ejecutan en este experimento.

## Reproducción

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
python3 scripts/verify_recomp_scene_keyframes.py --out docs/research/runtime/f4-scene-dispatcher-keyframes-2026-10-10.json
```

El JSON conserva rutas, hashes de capturas, rangos originales de código,
hashes del binario y fuentes, distribución y salida completa. El runner falla
si cambian las capturas, el código original o el verificador no completa la matriz.

## Límite para F4

Este resultado amplía la equivalencia semántica a estados reales de tus runs.
Sigue pendiente atribuir la invocación y la ejecución de continuaciones en una
traza temporal, conservar ABI/ciclos/IRQ para activación y verificar el resto
de los requisitos de F4. No certifica ganador, fin de round o avance de stage
por el nombre o dirección de un callback. No activa código en el boot.
