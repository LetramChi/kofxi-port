# Sonda runtime de Sec16 en Ash

Fecha: 2026-09-21.

Se inició Ash desde el estado guardado habitual y se armó un watchpoint de
lectura CPU sobre las entradas 0 y 1 de Sec16, después de comprobar que cada
copia en RAM coincidía byte a byte con el archivo:

```text
sec16=0x8CDBDF40 entry=0 file=00 00 04 c8 f0 3f ram=00 00 04 c8 f0 3f
reader_hits=0 pcs=
```

Para la entrada 1, la misma comprobación fue:

```text
sec16=0x8CDBDF40 entry=1 file=01 00 04 c8 e1 3f ram=01 00 04 c8 e1 3f
reader_hits=0 pcs=
```

Durante ocho segundos se envió `BTN_NORTH` una vez en cada ejecución. No hubo
lecturas CPU de `Sec16 + 0` ni de `Sec16 + 6` en esa ruta.

Esto es un control negativo para dos entradas durante esa acción y ese estado
guardado. No descarta lecturas de otras entradas, uso por DMA/render ni otras
acciones. La tabla sigue estructuralmente abierta.
