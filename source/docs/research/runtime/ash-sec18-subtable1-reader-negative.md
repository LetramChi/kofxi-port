# Sonda runtime de Sec18.1 en Ash

Fecha: 2026-09-21.

Se vigiló el inicio de Sec18.1, en el offset `0x1C` del bloque Sec18. El
localizador runtime encontró la copia en `0x8CDBEA1C` y la comparación con el
archivo fue exacta:

```text
sec18=0x8CDBEA1C entry=0 file=2c 48 a0 f0 00 00 ram=2c 48 a0 f0 00 00
reader_hits=0 pcs=
```

También se vigiló la segunda entrada (`+0x22`) durante una secuencia de salto:

```text
sec18=0x8CDBEA22 entry=0 file=2c 48 a0 f0 00 00 ram=2c 48 a0 f0 00 00
reader_hits=0 pcs=
```

Durante ocho segundos se envió `BTN_NORTH` una vez para la primera prueba y se
ejecutó `HAT:UP` para la segunda. No hubo lecturas CPU sobre `+0x1C` ni `+0x22`.

El resultado solo cubre dos entradas de la subtabla, el estado guardado de Ash
y esas acciones. No descarta otras entradas, lecturas del cursor
`player+0x208/+0x250`, DMA ni acciones especiales.
