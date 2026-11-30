# Auditoría de Sec1[0]

Sec1[0] como lista `u16` delimitada por `0xFFFF`, según el filtro estático del caller de D114.

Archivos: **40**; entradas antes del centinela: **1022**.
Entradas cuyo byte alto cae dentro del conteo de Sec1[4]: **1020**; fuera: **2**.

## Forma observada

El caller recorre `Sec1[0]` en pasos de 2 bytes hasta `0xFFFF`, aplica `(entry & (0x80 >> filtro))` y usa `entry >> 8` como índice para la ruta hacia Sec1[4]. Este informe mide esa relación sin asignar nombre al filtro.

Distribución del byte bajo: `{128: 19, 192: 8, 64: 34, 0: 922, 160: 11, 96: 27, 224: 1}`.

## Ash

Ash tiene `28` entradas, `count4=30` y terminador en el índice `28`.

Valores antes del terminador:

`0x1D80, 0x0CC0, 0x0B40, 0x1B80, 0x0940, 0x1C80, 0x0A40, 0x0800, 0x0D80, 0x0E80, 0x0440, 0x0540, 0x0F80, 0x1080, 0x0640, 0x0740, 0x1300, 0x1500, 0x1400, 0x1600, 0x1880, 0x1780, 0x0140, 0x0040, 0x1980, 0x0240, 0x1A80, 0x0340`

## Excepciones

- `0036_0010.UNI` índice `21`: valor `0x1B00`, byte alto `27`, `count4=27`.
- `0036_0010.UNI` índice `22`: valor `0x1D00`, byte alto `29`, `count4=27`.

## Límite

Sec1[0] se interpreta aquí como la lista que el caller estático recorre y filtra; el significado del low_byte y la alcanzabilidad de cada entrada siguen abiertos.
