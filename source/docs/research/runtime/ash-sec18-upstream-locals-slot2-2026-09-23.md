# Sec18: ruta upstream y objetos locales — Ash, slot 2 (2026-09-23)

## Objetivo

Comprobar si la ruta estática previa a `0x8C0E24E4` se ejecuta durante las
acciones habituales y observar qué objetos devuelve antes del dispatch común.
La captura usa una sola instancia de Flycast y el GDB local en el puerto 3308.

## Método reproducible

```text
python3 scripts/probe_sec18_runtime.py \
  --slot 2 --entries 0,1,8,15 \
  --watch-category --watch-queue --watch-consumer \
  --watch-object-chain --watch-object-upstream \
  --force-win --transition-input --tag-input \
  --settle 8 --window 0.8 --gdb-port 3308 --quiet \
  --json-output /tmp/sec18_queue_slot2_upstream_locals.json
```

La sonda vigila los puntos upstream:

| Dirección | Interpretación estática | Resultado |
|---|---|---|
| `0x8C0744E0` | entrada del selector/obtenedor de objeto | 13 hits |
| `0x8C074502` | llamada al getter secundario | 13 hits |
| `0x8C074588` | llamada hacia la cadena común | 0 hits |
| `0x8C0E24E4` y dispatchers vecinos | cadena común de Sec18 | 0 hits |

No hubo lecturas de los cuatro registros de modo 2 vigilados, ni entradas en
la cola, categoría o consumidor `0x8C0E82D0`. Sí hubo 39 eventos totales:
26 breakpoints upstream y 13 snapshots de cursor.

## Evidencia runtime

En `0x8C074502`, los valores alternan entre dos candidatos:

* con `r4 = 0`, el getter retorna `0x8C1966FC`;
* con `r4 = 1`, el getter retorna `0x8C19914C`.

Los dos objetos retornados presentan `+0xDC = 0`, `+0x49C = 0`, cursores
`+0x208/+0x250 = 0` y acción cero. En la misma llamada aparece el objeto P1
`0x8C196D3C` como local auxiliar: `+0xDC = 0x100` y `+0x49C = 0x80000`.
El único cambio de acción visible en ese objeto fue `+0xEC = 1` durante
`close-lk`; no fue suficiente para alcanzar la cadena común.

Estos punteros son lecturas de la pila de la función en el breakpoint del
getter. No deben confundirse automáticamente con el resultado final de la
llamada: la sonda los registra para separar el objeto candidato, el resultado
previo y el objeto de jugador que participa en la ruta.

## Gate estático observado en Ghidra

La función de `0x8C0744E0` carga un resultado, consulta sus campos y sólo
continúa hacia el dispatch si se cumplen, en orden, estas condiciones:

1. el descriptor en `resultado + 0xDC` contiene el bit `0x200`;
2. el global `*(uint32_t *)0x8C35AB38` no contiene el bit `0x8000`;
3. el selector calculado desde `(resultado + 0x49C & 0x30) >> 4` cae en el
   rango permitido;
4. el byte asociado al selector pasa el límite de categoría.

Cuando la rama sigue adelante, `0x8C074588` puede llamar a `0x8C0E24E4`, que
es la entrada de la cadena común ya identificada. La captura actual no llegó a
esa dirección: los objetos observados tienen `+0xDC = 0` o `0x100`, no el bit
`0x200` requerido. Por eso la conclusión es un bloqueo de gate de objeto, no
que Sec18.2 esté definitivamente sin uso.

## Captura temprana de productores

La herramienta
[`capture_sec18_descriptor_writes.py`](../../../scripts/capture_sec18_descriptor_writes.py)
armó cinco write-watches antes de liberar `AutoLoadState` en el slot 2:
`+0xDC` de P1/P2, los dos objetos candidatos y `0x8C35AB38`. Durante 25
segundos el resultado fue `events=[]`. Esto descarta stores SH-4 en esos
destinos durante esa restauración concreta; no descarta una copia host del
savestate, DMA ni la inicialización de otro objeto en una escena distinta.

## Conclusión y siguiente experimento

La ruta upstream está viva y depende de dos variantes de objeto seleccionadas
por `r4`; el problema pendiente está entre el getter y la cadena común. El
siguiente experimento debe encontrar una escena/estado que produzca un objeto
con `(+0xDC & 0x200) != 0`, o vigilar directamente los productores de
`0x8C0A3866` y las escrituras de `+0xDC` para localizar quién coloca ese bit.
Debe conservarse el watchpoint en `0x8C074588` y observar también
`0x8C35AB38`, sin volver a ampliar ciegamente la lista de registros del tercer
bloque.

**Confianza:** alta para la activación de la ruta upstream y los campos leídos;
media para atribuir cada local de pila al resultado final del getter; abierta
para la asociación del gate con una acción visible del juego.
