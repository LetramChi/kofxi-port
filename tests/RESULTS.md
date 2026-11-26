# KOF XI Fase 8.4 · Resultados

Pruebas en Windows sobre hardware real: laptop con Ryzen 9 6900HX, RTX 3070 Ti Laptop (driver 32.0.16.2114), Radeon 680M integrada (driver 31.0.14084.6002) y pantalla de 165 Hz, enchufada a la corriente. Las corridas automáticas usan 10.000 cuadros del modo demo con monedas y pulsaciones programadas.

## Fidelidad

Cada versión se comparó con una huella de referencia: un hash de la CPU, la RAM, la VRAM y la memoria de sonido cada dos cuadros, 4.821 puntos por corrida. La versión 8.4 dio la misma huella que la referencia sin límite de velocidad y también a 60 fps con audio y vsync. La imagen dibujada fue idéntica píxel a píxel a la versión anterior en los 9.615 cuadros.

## Rendimiento

| Medida (10.000 cuadros sin límite de velocidad) | Antes de las optimizaciones | 8.4 |
|---|---:|---:|
| Tiempo total | 72–112 s | 34–49 s |
| Cuadros pesados de cambio de escena, RTX (suma) | 420 ms | 163 ms |
| Cuadros pesados de cambio de escena, Radeon 680M (suma) | 622 ms | 126 ms |
| Reservas de memoria al driver para texturas | 1.797 | 2 |

Con ritmo normal (audio y vsync), en ambas GPUs: 59,9 fps de promedio, percentil 99 de 18,3 ms y 0 cortes de audio. A 640 × 480 la Radeon 680M integrada corrió tan rápido como la RTX: el límite es la CPU.

Mejoras de esta fase: salto de la espera del juego, DSP de audio predecodificado, memoria de texturas por bloques con anillo de subida compartido, colchón de audio de 60 ms y 15 bloques del juego que corrían en el intérprete y ahora están traducidos.

## Guardado de estado

El módulo de guardado y carga de estado, base del rollback futuro, se probó rebobinando 1, 7, 60 y 300 cuadros: 47 de 47 pruebas dieron un estado idéntico byte a byte tras re-simular. Con seguimiento de escritura de Windows, guardar tarda unos 0,12 ms y cargar unos 0,2 ms. El módulo está inactivo salvo que se use.

## Sesiones de juego

Dos sesiones manuales de 29 y 57 minutos con mando, pantalla completa y overlay terminaron sin cierres. La memoria se mantuvo entre 455 y 480 MB. Salir del SYSTEM MENU de la placa (F3) reinicia el juego dentro de la misma ventana, como en la placa real. Al minimizar y restaurar la ventana se rehace la cadena de pantalla 13 veces en vez de 919.

## Menú

menu.png, system.png, cheats.png y controllers.png muestran el menú de esta versión. Pasaron las pruebas del menú (kofxi_system_menu_tests), incluida la que comprueba que cada fila de CONTROLLERS asigna su control.

SHA-256 del EXE distribuido: **acf40806146194d7cf272ac13a0d802dd803ec0f5e1cc23b7cd518a076766e91**.
