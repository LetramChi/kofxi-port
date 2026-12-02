# Control runtime de Sec20 de Ash

La búsqueda exacta del prefijo de Sec20 encontró una copia completa en RAM en
`0x8CDC2340`. El bloque volcado fue de 128 bytes y coincidió byte a byte con
la sección del archivo; el prefijo es `10 00 46 00 ff ff`.

Un barrido de punteros little-endian encontró una referencia a esa copia en
`0x8C35B36C`, la entrada 8 de la tabla runtime `0x8C35B34C`. El mapeo completo
observado en el estado activo es `0→Sec3`, `1→Sec14`, `2→Sec16`, `3→Sec13`,
`4→Sec15`, `5→Sec17`, `6→Sec18`, `7→Sec19`, `8→Sec20`. Esto cierra la
asociación de Sec20 con el descriptor de secciones; no identifica todavía el
consumidor de su payload.

La primera versión de la sonda vigilaba por error el header: para Sec20 usaba
`entry*2` desde el byte cero. La corrección añade el header interno de `0x10`
al offset de cada palabra. La sonda ahora reporta, por ejemplo, la entrada 0
en `0x8CDC2350` (`0d 00 1c 00 1e 00`) y la entrada 14 en `0x8CDC236C`
(`cc ff bf ff cc ff`), ambas con coincidencia exacta con el archivo.

Durante ocho segundos con `BTN_NORTH`, un watchpoint de lectura sobre la
entrada 0 real no produjo hits (`reader_hits=0`). Durante ocho segundos de
salto, la entrada 14 real tampoco produjo hits (`reader_hits=0`).

Un watchpoint adicional sobre el propio slot 8 (`0x8C35B36C`) tampoco produjo
hits después de cargar el savestate. Esto sugiere que la tabla se consulta en
la fase de carga/inicialización, antes de armar la sonda, o que la ruta de
pelea conserva el puntero sin volver a leerlo.

Se repitió con GDB temprano: los watchpoints de lectura y escritura sobre el
slot 8 se instalaron antes de continuar el boot y se mantuvieron durante la
carga del estado. El resultado fue `early_pointer_hits=` vacío. La evidencia
favorece restauración directa del savestate, DMA o una ruta no instrumentada
por estos watchpoints; no debe interpretarse como que el slot no existe.

Esto demuestra que Sec20 está cargada en RAM, pero no se observó una lectura
CPU de esas entradas en la ruta de pelea probada. No descarta consumo por DMA,
una copia derivada, lectores de otras entradas o una escena distinta; tampoco
asigna semántica de gameplay a sus valores. El volcado descarta la hipótesis
previa de que sólo estuviera presente el header.
