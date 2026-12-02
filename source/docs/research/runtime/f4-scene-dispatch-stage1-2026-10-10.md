# F4: invocación temporal del dispatcher al cerrar stage 1

Replay completo hasta 7.600 frames de `20261010T140935.195789Z`, headless
sin audio, con sonda opcional activa entre frames 6800..7599.
Artefactos: `artifacts/arcade-runs/f4-scene-dispatch-stage1-20261010`.

## Equivalencia observada con la captura original

Se compararon los 7.600 frames, por número, en `input_p1`, `input_p2`, `pad1`,
`scene`, `scene_counter`, `fighters` y `actors`. **Cero diferencias** en esos
campos. No se afirma equivalencia completa de registros de CPU o RAM durante
el replay. La comparación reproducible y hashes están en el JSON acompañante.

## Cadena real observada

| Frame | Ciclos | Evento | Dato |
|---|---:|---|---|
| 7384 | 24637497206 | Entrada: store PC `0x8C0CD9C4` | r4 tarea `0x8C213C54`, PR `0x8C079C74`, escena `0303` |
| 7384 | 24637497701 | Store selector PC `0x8C0CDA06` | Palabra `1` |
| 7384 | 24637497719 | Registro PC `0x8C079B42` | Escribe callback `0x8C0D1D60` en `0x8C213C5C` = tarea+8; PR `0x8C0CDA68` |
| 7385 | — | Muestra Arcade siguiente | Palabra escena `0308`, raw `0x03030308` |

Los primeros tres eventos son stores con PC exacto, ordenados por ciclos.
El callback es el esperado por la rama 1 del dispatcher recuperado. La entrada
identifica una tarea real, y el store demuestra que su campo +8 se modifica
desde esa rama. No depende de la tarea artificial de las matrices anteriores.

La ventana completa contiene 24 registros genéricos de callbacks, una
restauración, una entrada y un resultado de selector: 27 eventos filtrados.
Solo un registro tiene PR dentro del dispatcher. Los demás no se atribuyen
a él por proximidad temporal.

## Reproducción

```sh
python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z --out artifacts/arcade-runs/f4-scene-dispatch-stage1-20261010 --max-frames 7600 --keyframe-every 0 --headless --no-audio --allow-binary-mismatch --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 6800 --uni-last 7599 --trace-scene-dispatches
python3 scripts/study_recomp_scene_trace.py --source artifacts/arcade-runs/20261010T140935.195789Z --replay artifacts/arcade-runs/f4-scene-dispatch-stage1-20261010 --out docs/research/runtime/f4-scene-dispatch-stage1-2026-10-10.json
```

El directorio de salida debe ser nuevo. Boot usado: el build instrumentado
documentado por `session.json`; no activa el dispatcher C.

## Pendiente

Se prueba invocación del dispatcher y registro de su continuación durante
este tramo real. La sonda todavía no registra entrada al callback `0D1D60`
ni el store del setter de escena que demostraría la ejecución de esa
continuación. La muestra `0308` posterior es consistente con esa ruta,
pero no sustituye la prueba causal. Siguen pendientes ejecución del callback,
ABI/ciclos/IRQ para activar C y demás requisitos del alcance completo de F4.
