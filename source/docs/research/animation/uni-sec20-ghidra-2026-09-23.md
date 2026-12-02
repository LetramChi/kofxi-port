# Sec20: revisión estática en Ghidra

## Resultado

La imagen `/ax3201p01.fmem1.dec` no contiene una función nombrada ni una
referencia literal que permita identificar Sec20 por su número. La familia de
getters cercana a `0x8C0BC...` usa tablas de índices y bases indirectas, por lo
que buscar el entero `20` no es suficiente.

Se documentaron estos patrones sin asignarles todavía una sección concreta:

- `0x8C0BCDA8(param_1,param_2)`: selecciona una base mediante
  `0x8C0BCCF0(param_1)` (o `0x8C0BCD38()` para un selector especial), lee un
  `u16` de la tabla de offsets y devuelve `base + offset`.
- `0x8C0BCE14(param_1)`: usa `0x8C0BCD1C()` como base global, aplica el mismo
  directorio `u16` y devuelve un registro variable.
- `0x8C0BCE94(param_1,param_2)`: obtiene una base mediante
  `0x8C0BCE5C(param_1)` y resuelve un segundo índice `u16`.

Estos accesors prueban que existen tablas auxiliares con directorios de
offsets, pero sus tablas de selección se rellenan indirectamente y los xrefs
observados no bastan para decir que una de ellas sea Sec20. No se les asigna
un nombre de sección por correlación de forma.

## Cruce con runtime

La copia de Ash encontrada en `0x8CDC2340` es completa y coincide byte a byte
con el bloque del archivo. El control runtime corregido observa los offsets de
payload `0x10 + entry*2`; no se observó lectura CPU de las entradas 0 ni 14 en
la escena de pelea probada. Por eso la hipótesis actual es:

El barrido de RAM encontró un puntero a esa copia en `0x8C35B36C`, la entrada 8
de `uni_aux_section_pointer_table` (`0x8C35B34C`). El mapeo runtime observado
es `0→Sec3`, `1→Sec14`, `2→Sec16`, `3→Sec13`, `4→Sec15`, `5→Sec17`,
`6→Sec18`, `7→Sec19`, `8→Sec20`. La tabla es runtime-populada y ya quedó
etiquetada en Ghidra; el consumidor del payload aún no tiene xref directo.
Un watchpoint post-savestate sobre el slot 8 tampoco produjo lecturas, así que
la siguiente captura debe armarse antes de ejecutar la carga del estado.
La captura temprana ya se hizo: tampoco observó lecturas ni escrituras CPU
durante boot/carga. El siguiente nivel de instrumentación debe cubrir la
restauración del savestate, DMA o una ruta de memoria que no genere el evento
de watchpoint del SH-4.

1. Sec20 se carga como datos auxiliares válidos.
2. Su consumidor, si existe en gameplay, no pasa por la ruta de lectura CPU
   cubierta por estos movimientos, o usa DMA/copia derivada.
3. Para cerrarla hace falta capturar una escena que cambie el descriptor que
   alimenta los getters anteriores, o vigilar el origen de la copia durante
   DMA/carga.

Nivel de confianza: alto para la geometría y la copia RAM; bajo para la
semántica y el enlace de los getters con Sec20.
