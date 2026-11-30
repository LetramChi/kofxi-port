# Control runtime de Sec14 de Ash

Se observó la copia RAM de Sec14 de `0004_0000.UNI` en dos sesiones con el
savestate `kofxi_2.state`. En ambas, el registro inicial coincidió byte a byte
con el archivo (`00 00 03 b4 f3 3f`) y la sección comenzó en `0x8CDA3A00`.

| Protocolo | Tiempo | Watchpoint | Lecturas CPU |
|---|---:|---|---:|
| Idle | 6 s | Sec14 entrada 0, 4 bytes | 0 |
| BTN_NORTH | 6 s | Sec14 entrada 0, 4 bytes | 0 |

El control negativo solo dice que no se observó una lectura CPU de esos cuatro
bytes después de cargar el savestate. No demuestra que Sec14 sea inactiva: el
renderer puede haberla consumido durante la carga, copiarla a otra región,
leerla mediante DMA o usar una dirección derivada distinta. La siguiente
prueba debe seguir la rutina de carga/render y repetir el watchpoint en Sec16.
