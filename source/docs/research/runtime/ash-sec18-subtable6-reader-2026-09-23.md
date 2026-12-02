# Control runtime exploratorio de Sec18.6 — Ash — 2026-09-23

Esta captura ubica correctamente el sexto bloque físico de Sec18, pero no es
una prueba del consumidor `0x8C0E82D0`: ese consumidor llama al resolvedor con
modo 2, mientras que Sec18.6 corresponde al slot de modo 5 en la cadena
estática observada en `0x8C0E44AE`.

Después de corregir la dirección de la subtabla, se ejecutó una sesión nueva
con `kofxi_2.state`. El localizador obtuvo:

```text
Sec18 runtime base: 0x8CDBEA00
Sec18.6 base:       0x8CDC1608   (= base + 0x2C08)
```

Se vigilaron dos registros no nulos del directorio de Sec18.6:

| índice | offset de archivo | dirección runtime | bytes |
|---:|---:|---:|---|
| 17 | `0x2E40` | `0x8CDC1840` | `10 4A 00 FF` |
| 91 | `0x2F10` | `0x8CDC1910` | `95 E6 C2 8A FF` |

La secuencia incluyó idle, `BTN_SOUTH`, `BTN_NORTH`, `BTN_WEST`, movimiento
hacia adelante y salto. No hubo hits de read-watch en ninguno de los dos
registros. En la segunda repetición se añadió un breakpoint de ejecución en
`0x8C0E82D0`; tampoco fue alcanzado, pero esa combinación de breakpoint y
Sec18.6 no era una pareja válida para probar modo 2.

La repetición exploratoria terminó con un `SIGSEGV` de Flycast durante el
teardown, después de imprimir el resultado y sin un hit de Sec18. Se conserva
como evidencia exploratoria de alcance, no como una sesión limpia adicional.

Esto es un control negativo válido para esos registros, ese estado guardado y
esas acciones, únicamente como prueba de alcance físico de Sec18.6. No
demuestra que Sec18.6 sea inactiva ni que el consumidor de modo 2 no se use.
La prueba dirigida correcta debe vigilar el tercer bloque candidato de 128
bytes y el descriptor runtime que lo resuelve.
