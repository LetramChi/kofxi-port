# F4: dos ramas C del liberador `0x8C0A082E`

El cuerpo `0A082E` está recuperado en C y `0A0906` ahora lo llama directamente.
Las dependencias más profundas `0A0648` y `01CFA8` siguen siendo originales
interpretadas mediante callbacks explícitos. Todas las direcciones abreviadas
tienen prefijo `0x8C`. No se activa código nuevo en el boot.

## Rama kind byte distinto de cero

Trunca el índice a byte. Lee `27D580+índice*4`, luego el largo del registro
apuntado, y pasa ese recurso a `0A0648`. Después vuelve a leer el puntero en
`27D598+índice*4`. Si su largo no es cero, relee tabla y largo, lee tarea+16
y escribe byte 1 en data+9. Finalmente vuelve a leer la tabla para limpiar
el largo y vuelve a leerla para limpiar el byte +4 del registro.

## Rama kind byte cero

Lee el recurso en `27D3F0+índice*4` y llama `01CFA8`. Consulta el largo en
`27D480+índice*8`; si no es cero, lo relee, lee tarea+16 y marca data+9=1.
Limpia largo de la entrada y byte en `27D484+índice*8`.

La marca no equivale a llamar directamente al destructor de tareas. El cuerpo
original escribe data+9 y limpia referencias; no se sustituyó por otra política
de destrucción. Se mantienen lecturas repetidas, efectos y su orden.

## Comparación

Las 44 capturas originales se intentaron otra vez con `--object-cleanup`.
**42 estados válidos pasan**, con **dos llamadas reales a `0A0648` y 45 a
`01CFA8`**. Ambos cuerpos C se comparan compuestos con los callees originales
reales, sin devolver respuestas prefijadas. Coinciden accesos externos ordenados
y los 16 MiB de RAM, salvo la pila privada del fixture `8C00D000..8C00E000`.

Los dos estados de frame 0 siguen rechazados con exit 2 por la precondición
de punteros RAM de la primera tabla. No se cuentan como casos equivalentes.
No hubo fallos entre los estados admitidos. La cantidad de llamadas por rama
está medida, y no implica cobertura exhaustiva de índices, kind bytes o aliasing.

Reproducción individual:

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --object-cleanup artifacts/arcade-runs/20261010T140935.195789Z/keyframe-0000007200.ram
```

El JSON acompañante conserva las salidas de cada captura, hashes, conteos y
exclusiones. El estudio anterior `f4-object-cleanup-keyframes-2026-10-10.md`
conserva la prueba histórica que aún usaba `0A082E` original; este lote avanza
la frontera C un nivel y no cambia sus resultados históricos.

## Pendiente

Recuperar `0A0648` y `01CFA8`, ampliar casos de alias y argumentos, componer
la continuación completa y preservar CPU/ciclos/IRQ antes de una activación.
El alcance general de F4 sigue incompleto.
