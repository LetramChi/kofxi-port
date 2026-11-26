# KOF XI Fase 8.5 · Resultados

Pruebas en Windows sobre hardware real. Equipo principal: laptop con Ryzen 9 6900HX, RTX 3070 Ti Laptop (driver 32.0.16.2114), Radeon 680M integrada (driver 31.0.14084.6002) y pantalla de 165 Hz, enchufada a la corriente. Desde la 8.5 también un portátil con Core i5-1135G7 e Intel Iris Xe (driver 27.20.100.9466, pantalla de 59 Hz), probado con batería. Las corridas automáticas usan 10.000 cuadros del modo demo con monedas y pulsaciones programadas.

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

## Fase 8.5: equipos con gráfica integrada y cambio de modo

**Intel Iris Xe (i5-1135G7, con batería).** La huella fue idéntica a la referencia. Sin límite de velocidad corrió a 1,6–2,2 veces el tiempo real; con ritmo normal, 59,78 fps de promedio en una sesión manual de 12 minutos y 0 cortes de audio fuera de los cambios de modo. Dibujar un cuadro cuesta 1,5–4 ms de los 16,7 disponibles.

**Cambio entre ventana y pantalla completa.** La pausa la pone el driver al rehacer la cadena de pantalla, no Windows (4–9 ms). Medido con 10 cambios automáticos:

| | Antes (8.4) | 8.5 |
|---|---:|---:|
| Pausa por cambio, RTX 3070 Ti (peor / promedio) | 48–62 / 29 ms | 47–57 / 28–30 ms |
| Pausa por cambio, Iris Xe (peor / promedio) | 236 / 172 ms | 165–229 / 111–129 ms |
| Cortes de audio en 10 cambios, Iris Xe | 5 | 0 |
| Cortes de audio en 10 cambios, RTX 3070 Ti | 0 | 0 |

En Intel, al entrar a pantalla completa el driver vuelve a pausar 2 o 3 cuadros después de rehacer la cadena; la 8.5 mantiene el audio en pausa limpia hasta que pasan 4 cuadros normales, en vez de dejar que se quede sin muestras.

**Ritmo.** La espera entre cuadros acumulaba el tiempo en pausa en una variable de un bloque que terminaba antes de que corriera el juego; la lambda del vblank la seguía leyendo y escribiendo en un hueco de la pila que después ocupaba el audio. No tenía efectos visibles hasta que cambió ese objeto: en una versión de prueba, el juego dejó de esperar y corrió al ritmo de la pantalla (2,7x a 165 Hz). Corregido en el parche 0097: 60,05 s de reloj por 60 s de juego en ambos equipos, y la guarda del audio intacta en todas las corridas.

**CONTROLLERS.** La página KEYBOARD solo acepta teclas y la del mando solo botones o ejes (antes guardaba lo otro, que el juego nunca leía). Supr deja una fila sin asignar y la fila vacía se conserva al guardar.

## Menú

menu.png, system.png, cheats.png y controllers.png muestran el menú de esta versión. Pasaron las pruebas del menú (kofxi_system_menu_tests): 8 casos, incluidos el orden de CONTROLLERS, desasignar con Supr, cancelar con Esc y conservar una fila vacía en el archivo.

SHA-256 del EXE distribuido: **c97600f8c9bc60858f75fbcafde0c1c0b033c0a904b5e836ddc601362a4a273e**.
