# `boot_cart_check` — 0x00000538

Confianza: alta. Fuente primaria revisada: `00000538_boot_cart_check.asm` y
los literales 0x054C–0x070C de `roms/bios0.ic23`.

La unidad no tiene prólogo ni retorno. Compara cuatro lecturas de 32 bits del
header en SDRAM P2, 0xAC010000–0xAC01000C, con cuatro palabras little-endian de
la ROM desde 0x0A00 (`SYSTEM_X_APP`). Cada lectura y comparación corresponde a
`mov.l @r1+`, `mov.l @r4+`, `cmp/eq`; si todas igualan, `bra 0x07A4` se modela
como la llamada noreturn a `boot_backup_check`.

Si una palabra es distinta, hace exactamente estas llamadas antes de renderizar:
`gfx_draw_string(0xC4D, 0xA5041200, 8)`,
`gfx_draw_string(0xC55, 0xA504B060, 0x22)` y
`gfx_wait_vsync_n(0xB4)`. Son los dos `jsr @r11`, el `jsr` a 0x097C, y sus
literales. Las cadenas son `ERROR 01` y `ROM CARTRIDGE INCLUDES FATAL ERROR`.

El renderizador 0x057A–0x0652 se conserva literalmente como secuencias de
`hal_mmio_write32`. El fill inicial escribe 0x10821082 en 0x25800 palabras
desde 0xA5096000. El primer patrón escribe 21 filas: cada una contiene 0x1E0
palabras con stride 0x500, empieza en 0xA5096000, avanza 0x40 por fila y usa
0xFFFF salvo la última fila, que usa 0xFFFF0000; antes de decrementar la fila
2 resta cuatro del siguiente origen. El segundo patrón ejecuta 16 grupos de
tres bandas de 0x140 dwords contiguos: las bandas usan 0x528A528A salvo la
banda cuyo contador es dos, que usa 0xAD55AD55; cada banda avanza 0x500, cada
grupo avanza 0xA000 y el grupo dos resta 0xA00.

El tercer patrón llena 0xA2 filas de 0x60 dwords con 0xFFFFFFFF desde
0xA50C86C0, avanzando 0x500 por fila. El cuarto fill escribe 0x10821082 en
0x25800 palabras desde 0xA5192000. El patrón final tiene cuatro bloques: cada
bloque consume 16 palabras ROM de 16 bits desde 0x714, y cada palabra llena
0x40 filas de 0x10 dwords con stride 0x500. Conserva la extensión de signo de
`mov.w`, máscara 0xFFFF y `shll16/or`; el destino inicial es 0xA51B5080, se
desplaza 0x40 por palabra y 0x14000 por bloque. Todos los incrementos usan
`uint32_t`, por lo que el wrap es el del SH-4.

El final 0x0654–0x0672 es un bucle infinito: por cada una de dos iteraciones
lee dos dwords de ROM desde 0x794, las escribe con ancho de 32 bits a
PVR_FB_R_SOF1 (0xA05F8050) y +4, y llama a `gfx_wait_vsync_n(0x258)`. El
`bra 0x0654` reinicia siempre el origen y el contador.

No hay hipótesis pendientes.
