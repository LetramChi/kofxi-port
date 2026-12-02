# Windows: controles de menús y medición inicial de rendimiento

## Corrección del lanzador

Los accesos anteriores ejecutaban `run_recomp_versus.py`, un escenario con
selección automática. El código de la ventana solo entrega el teclado al
conductor cuando `kofxi_versus_interactive()` es verdadero; esta función exige
`driver->ready`. Por eso el usuario no podía intervenir en los menús durante
el arranque. No era evidencia de fallo del teclado SDL.

`JUGAR-KOFXI.cmd` usa ahora `scripts/run_recomp_freeplay_windows.py`: no crea
un conductor versus, deja el teclado activo desde el arranque y permite
seleccionar personajes manualmente. Los accesos JUGAR-GATO y JUGAR-DUCK-KING
también llevan al juego libre. `iniciar-investigacion.cmd` conserva el escenario
automatizado para las mediciones.

Controles iniciales: 5 moneda, Enter Start, flechas, Z/X/A/S/C para LP/HP/LK/HK/E.
F1 permite editar controles. Se utiliza `artifacts/windows-player-bindings.txt`
para no depender del archivo global, que tenía E en D en este equipo.
Los saves y logs son locales por sesión, en `artifacts/freeplay-windows/`.
El lanzador limpia instrumentación heredada y usa `KOFXI_C_FUNCS=none`.

## Medición del arranque, no de una pelea

600 frames, seed 1, misma flash inicial, baseline traducida, sin audio de host,
sin conductor versus. Un proceso por vez. Los tiempos siguientes son los del
reporte interno (la preparación del proceso añade aproximadamente 8 segundos).

| Build / presentación | Tiempo guest | Tiempo host de ejecución |
|---|---:|---:|
| Windows 18-oct, sin renderer | 10,018 s | 12,17 s |
| Windows actual, sin ventana | 10,018 s | 12,99 s |
| Windows actual, ventana VSync | 10,018 s | 18,26 s |
| Windows actual, ventana immediate | 10,018 s | 18,11 s |

El renderer detecta NVIDIA GeForce RTX 2070 with Max-Q Design, 640x480.
VSync: render 2,15 ms y present 5,64 ms por llamada; immediate: 2,08 ms y
5,58 ms. Cambiar el modo de presentación no aporta una mejora apreciable en
este tramo; el launcher mantiene el valor predeterminado. No se deshabilitó el
mixer AICA ni se alteraron ciclos del guest para ganar velocidad.

Artefactos: `artifacts/versus/windows-performance-20261022/`, con reportes,
stdout/stderr y comparaciones de tiempos. La build de 18-oct no tiene renderer:
esta comparación no mide una regresión del renderer entre commits.

El usuario aclaró que la referencia rápida era Asahi Linux, al menos una semana
antes. Eso cambia sistema, arquitectura y compilador; no establece por sí solo
una regresión reciente de Windows. La lentitud actual está reproducida y sigue
pendiente de optimización. La ventana añade costo, pero también hay un límite
de CPU sin ventana. Este arranque no acredita rendimiento de combate ni una
comparación controlada con aquella máquina.

## Corrección de la grabación del juego libre

La sesión del usuario `20261022T223809.721442Z` terminó normalmente al cerrar
la ventana (4342 frames, 72,442 s guest). El usuario observó Duck Dance y
consumo de barra. Esto queda como observación del usuario: el lanzador inicial
no activó la captura arcade y no hay `inputs.csv`, `events.ndjson` ni RAM para
atribuir retrospectivamente un action ID al movimiento. El reporte general
no recupera esa información.

Se corrigió el lanzador: `KOFXI_ARCADE_CAPTURE_DIR` activa la grabación manual
desde el arranque, con `ready=true` y sin selección automática. Registra
botones, acciones, equipos y keyframes por cambio de escena; se deshabilitan
solo los keyframes periódicos. También guarda el hash de binario, flash inicial
y la presencia de ambos archivos al cerrar.

Comprobación acotada de 60 frames con ventana, sin audio de host:
`20261022T224252.239195Z`, exit 0, produjo `inputs.csv`, `events.ndjson` con
cabecera `arcade-recording` y keyframes de RAM/CPU. No valida un movimiento
del usuario ni sustituye la sesión faltante. Las próximas sesiones iniciadas
con JUGAR-KOFXI.cmd ya llevan esta grabación; una ventana abierta anteriormente
debe cerrarse y relanzarse para adquirir la nueva configuración.
