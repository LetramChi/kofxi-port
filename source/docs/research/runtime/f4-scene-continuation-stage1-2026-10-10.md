# F4: ejecución de continuación y setter al cerrar stage 1

Replay completo de 7.400 frames de `20261010T140935.195789Z`, sin ventana
ni audio. Sonda entre 7300..7399. Artefactos:
`artifacts/arcade-runs/f4-scene-continuation-stage1-20261010`.

Se compararon los 7.400 frames con la captura original en inputs de ambos
players, pad1, escena raw, contador, fighters y actors: **cero diferencias**.
No es una comparación completa de CPU, RAM global o dispositivos.

## Cadena causal observada

1. Frame 7384: entra `0x8C0CD9C4` con r4=`0x8C213C54` y PR=`0x8C079C74`.
2. El store exacto `0x8C0CDA06` escribe selector 1.
3. El store `0x8C079B42`, con PR=`0x8C0CDA68`, registra callback
   `0x8C0D1D60` en `0x8C213C5C`, campo +8 de la misma tarea.
4. Frame 7385: entra `0x8C0D1D60` con r4=`0x8C213C54` y PR=`0x8C079C74`.
5. Con PR=`0x8C0D1D6E`, el setter ejecuta en orden sus stores exactos:
   `0950DA` escribe palabra `0303` en `27CB66`;
   `0950E0` escribe palabra `0308` en `27CB64`;
   `0950E6` escribe byte cero en `27CAA4`.

Todas las direcciones abreviadas tienen prefijo `0x8C`. La continuación entra
a ciclos 24640832394 y los stores del setter se observan con contador
24640832401. Los tres stores comparten contador porque el código traducido
acumula ciclos por bloque; el orden lo prueba el orden de eventos y sus PCs,
no una supuesta diferencia de ciclos por instrucción.

Esta evidencia prueba entrada al callback registrado y la llamada directa
que cambia escena `0303` a `0308` para esta tarea en este replay. La atribución
ya no depende solo de una muestra de escena posterior. No prueba el resto
del cuerpo del callback ni generaliza a otras ramas del dispatcher.

## Reproducción y artefactos

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_boot --parallel 8
python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/20261010T140935.195789Z --out artifacts/arcade-runs/f4-scene-continuation-stage1-20261010 --max-frames 7400 --keyframe-every 0 --headless --no-audio --allow-binary-mismatch --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 7300 --uni-last 7399 --trace-scene-dispatches
python3 scripts/study_recomp_scene_trace.py --source artifacts/arcade-runs/20261010T140935.195789Z --replay artifacts/arcade-runs/f4-scene-continuation-stage1-20261010 --out docs/research/runtime/f4-scene-continuation-stage1-2026-10-10.json
```

La salida debe usar un directorio nuevo. El JSON conserva los once eventos
filtrados, hashes, comparación de campos y una cadena de continuación/setter
validada por tarea, PCs, PR, direcciones, valores y orden. El matcher está
acotado al callback `0D1D60`; no certifica otras continuaciones.

## Pendiente de F4

La ruta temporal de esta transición tiene evidencia. Siguen abiertos la
recuperación/composición del resto del callback, equivalencia CPU/IRQ para
activar código C y los demás lotes de gameplay del plan. La implementación
C del dispatcher permanece sin activar en el boot.
