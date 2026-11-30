# F4: limpieza de objetos de la continuación

Se recuperó el cuerpo de `0x8C0A0906` en C, manteniendo una dependencia
explícita a `0x8C0A082E` mediante `UniSec4Calls`. No es una implementación
completamente C de la liberación de recursos y no se activa en el boot.

## Orden y efectos

Primero recorre seis punteros en `0x8C27D598+i*4`. Lee la palabra larga
del registro apuntado. Si es cero, continúa. Si es distinta de cero llama
`0A082E(1,i)`, vuelve a leer el puntero de tabla y limpia el largo del registro;
vuelve a leer el puntero y limpia su byte +4. No conserva un puntero anterior
a la llamada, que puede modificar las tablas.

Después recorre 32 entradas de ocho bytes en `0x8C27D480`. Si el largo de
entrada no es cero llama `0A082E(0,i)` y luego limpia largo y byte +4. Las
entradas vacías no se escriben.

La precondición de esta recuperación con HAL de RAM es que los seis punteros
de la primera tabla nombren registros de RAM válidos. El original no añade
guardias de puntero nulo: no se inventó una guardia en el cuerpo C.

## Comprobación con capturas

Se intentaron los 44 keyframes originales. **42 pasan**, con **47 llamadas
a `0A082E` ejecutadas por el intérprete real** durante las candidatas C.
Se compararon accesos externos ordenados y los 16 MiB de RAM salvo pila privada
del fixture (`0x8C00D000..0x8C00E000`). No se reemplazaron los resultados de
la dependencia por respuestas sintéticas.

Los dos keyframes de frame 0 tienen los punteros sin inicializar. Una primera
ejecución detectó diferencias: leer dirección cero por HAL de RAM no representa
el espacio de direcciones del original. La versión actual del verificador
rechaza esos estados con exit 2 y mensaje `UNSUPPORTED`, antes de ejecutarlos.
No se cuentan como casos equivalentes ni se afirma soporte de esa precondición.
Los 42 estados válidos se repitieron con la comprobación explícita: cero fallos.

Ejemplo reproducible con estado activo y dos llamadas reales:

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --object-cleanup artifacts/arcade-runs/20261010T140935.195789Z/keyframe-0000007200.ram
```

El JSON conserva cada captura, hash, exit code y salida, hashes del binario y
fuentes, y los totales. La matriz se obtiene invocando el mismo comando por cada
`path` del inventario `f4-scene-selector-keyframes-2026-10-10.json`.

## Pendiente

Recuperar las dos ramas de `0A082E` y sus liberadores reales, ampliar casos de
alias/modificación de tablas y componer el callback completo. CPU, ciclos,
IRQ y ejecución temporal de la candidata no están certificados. Esta evidencia
es de una implementación C parcial con dependencia original; F4 sigue abierto.
