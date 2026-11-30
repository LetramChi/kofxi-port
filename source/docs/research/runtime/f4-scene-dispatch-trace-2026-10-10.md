# F4: sonda temporal de registros de escena

Se añadió `--trace-scene-dispatches` al runner Arcade. Requiere `--uni-probe`
y usa su ventana de frames. La sonda es opcional y no activa el dispatcher C.
Registra stores con PC exacto, frame, ciclos, PR, dirección, ancho, valor,
r4/r5/SP y palabra de escena:

- `scene_dispatch_entry`: store de PR en `0x8C0CD9C4`;
- `scene_dispatch_selector`: store del resultado en `0x8C0CDA06`;
- `task_callback_register`: store tarea+8 en `0x8C079B42`;
- `task_callback_restore`: store tarea+8 en `0x8C079B5A`.

Los dos últimos eventos son genéricos: no pertenecen necesariamente al
dispatcher de escenas. PR ayuda a identificar al caller directo, pero no
reemplaza una pila de llamadas ni prueba ejecución posterior del callback.

## Primera corrida acotada

El boot compiló. Terminó un replay headless sin audio de 1.400 frames de
`20261010T140935.195789Z`, con ventana de sonda 1..1399. Artefactos:
`artifacts/arcade-runs/f4-scene-dispatch-trace-20261010`.

Se registraron **46 escrituras de callbacks y 5 restauraciones**. No hubo
entrada a `0CD9C4` ni store de su selector dentro de esta ventana. Por tanto,
este tramo inicial no demuestra la invocación temporal del dispatcher.
La conclusión se limita a la ventana y al build instrumentado; no demuestra
ausencia en la run completa. La salida completa, hashes y eventos filtrados
se conservan en el JSON acompañante.

## Reproducción

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_boot --parallel 8
python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z --out artifacts/arcade-runs/f4-scene-dispatch-trace-20261010 --max-frames 1400 --keyframe-every 0 --headless --no-audio --allow-binary-mismatch --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 1 --uni-last 1399 --trace-scene-dispatches
```

El directorio de salida debe ser nuevo. Próximo tramo: cubrir el final del
primer stage, alrededor de frame 7385, para comprobar el caller y los registros
durante la transición real. F4 permanece abierto.
