# Sonda runtime de Sec12 en Ash

Fecha: 2026-09-21.

Sec12 de Ash mide 32 bytes y su copia live fue localizada en
`0x8CD6CC00`. La comparación inicial fue exacta:

```text
sec12=0x8CD6CC00 entry=0 file=01 00 e0 ab e5 9d ram=01 00 e0 ab e5 9d
reader_hits=0 pcs=
```

Durante ocho segundos se envió `BTN_NORTH` una vez. El watchpoint sobre los
primeros cuatro bytes del bloque no registró lecturas CPU.

Este resultado solo cubre el encabezado de Sec12, el estado guardado de Ash y
esa acción. No descarta una lectura de otros bytes, uso por DMA/render u otras
acciones. Sec12 queda como configuración estructural con consumidor CPU aún
no confirmado.
