# F4: solicitud de liberación `0x8C01CFA8` recuperada en C

La limpieza ahora compone C `0A0906 → 0A082E → 01CFA8` para la rama kind=0.
La otra rama conserva `0A0648` original. `01CFA8` conserva dependencias explícitas
a `031EB0` (dispatcher de solicitudes) y `0336A8` (manejador de error).
No se activa la candidata en el boot.

## Cuerpo recuperado

- Lee el largo global `13E044`. Si es cero, estado `0D000001`.
- Si está habilitado pero resource es cero, estado `07000103`.
- Si ambos son válidos, escribe largo 18 en `1329E8`, copia el byte del recurso
  a `1329EC` y escribe en `1329ED` cero si resource+104 contiene largo 1;
  en cualquier otro caso escribe uno. Llama `031EB0(1329E8)` y toma su retorno
  como estado.
- Cuando el estado es distinto de cero llama `0336A8(01CFA8, estado)`.
  Devuelve el estado conservado, incluso si el manejador devuelve otro valor.

Todas las direcciones tienen prefijo `0x8C`. El orden de guardias es relevante:
el global deshabilitado tiene prioridad sobre el recurso nulo. No se accede
al recurso en esas rutas.

## Composición comprobada

Se repitieron las 44 capturas originales: **42 estados válidos pasan**, dos
frame0 sin los punteros inicializados del caller se rechazan por precondición,
y cero fallos entre estados admitidos. Los callees pendientes ejecutan su
código original real, sin respuestas sintéticas.

Se compara RAM completa salvo pila privada del fixture y orden/ancho/valor
de accesos externos. El filtro de observación del modo cleanup se amplió a
direcciones `>=0x8C130000` para incluir los globals `1329E8/EC/ED` y `13E044`.
No se presenta como una traza de cada acceso de todo el espacio de memoria.
La RAM completa fuera de pila sí se compara.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --object-cleanup artifacts/arcade-runs/20261010T140935.195789Z/keyframe-0000007200.ram
```

El JSON conserva todas las salidas y hashes. La matriz recorre los paths del
inventario `f4-scene-selector-keyframes-2026-10-10.json`. El contador kind0
del verificador agrupa llamadas a dependencias profundas de esta rama; desde
este lote no representa exclusivamente invocaciones a `01CFA8` ni se interpreta
como cantidad de liberaciones.

## Límites

Se verifica esta composición en estados capturados; el caller ignora el estado
devuelto por `01CFA8`, de modo que esta matriz no certifica su retorno aislado
ni todas las combinaciones de guardias/error/modo. Quedan esos casos dirigidos,
recuperación de las tres dependencias originales, composición del callback
completo y CPU/ciclos/IRQ. El objetivo general de F4 sigue abierto.
