# KOF XI Fase 8.3 · Resultados

## Menú y configuración

El EXE de Windows x64 se probó con Wine, SDL3, Vulkan por software y un teclado simulado. F2 abrió la portada. Pulsar F1 mientras se jugaba dejó el juego activo y pulsarlo en la portada conservó todos sus píxeles. En System → Display Mode se pasó de una ventana de 960 × 720 a pantalla completa de 1280 × 720. Las flechas, Enter, F11 y Alt + Enter cambiaron el mismo valor del TOML. El segundo arranque recuperó la pantalla completa. Cada cambio de modo conservó el resto del TOML byte por byte. Las capturas menu.png, system.png y display-fullscreen.png son de esta versión. controllers.png y cheats.png documentan las mismas secciones de la Fase 8.2.

La prueba de entradas cubrió ambos órdenes de Select + RB y Start + Select, la pulsación sostenida y Select solo como ficha. Se usó la lógica del mando con entradas simuladas. La combinación de salida pertenece a la configuración del frontend.

## Rendimiento

Se repitió el escenario de dos jugadores de diagnostics/hits.native mediante un ejecutable Linux compilado con las fuentes de esta entrega. SDL usó una superficie sin monitor y un dispositivo de audio simulado. Mesa llvmpipe hizo el renderizado Vulkan por software, en escala 1x y con el ritmo normal del juego. La cadencia se calculó con los tiempos de los 300 intervalos de VBlank desde el cuadro 6055 hasta el 6355.

| Versión | Cuadros de juego por segundo | Mediana por cuadro | Percentil 95 | Percentil 99 | Máximo | Cuadros sobre 20 ms |
|---|---:|---:|---:|---:|---:|---:|
| 8.2 | 59,95 | 16,67 ms | 18,23 ms | 23,54 ms | 25,74 ms | 5 de 300 |
| 8.3 | 59,95 | 16,68 ms | 17,23 ms | 18,31 ms | 26,60 ms | 1 de 300 |

En la sesión completa de la Fase 8.3 se dibujaron 6.032 cuadros y el dispositivo de audio simulado registró cero muestras descartadas. Las ejecuciones se hicieron en un entorno compartido. Estas cifras describen la cadencia del juego en la prueba. Queda por medir la cadencia de presentación en una gráfica integrada física con Windows.

En tres capturas del combate repetidas con el mismo motor Vulkan, la mediana del tiempo para comprobar las páginas de texturas pasó de 0,144 ms a 0,079 ms. Se conservaron las huellas de los píxeles de las tres imágenes. Esta cifra corresponde a una operación dentro de cada render. Además, en cuadros de combate dibujados por Vulkan con el menú cerrado y el contador oculto, el presentador puede reutilizar el búfer ya disponible. A 640 × 480 RGBA, esto evita una copia de CPU de 1.228.800 bytes por cuadro. Las capturas, el menú, el contador y los marcos siguen disponibles.

## Regresión

El EXE de Windows produjo las mismas 589 huellas de render que la Fase 8.2 en 630 cuadros de arranque con ventana y audio. La captura de la imagen presentada en el cuadro 550 fue idéntica byte por byte. En la comparación del contador visible u oculto, los cambios se limitaron a la esquina del contador. El escenario de combate produjo el mismo registro de eventos que la versión anterior. La vida de P2 pasó de 112 a 53.

Pasaron las pruebas de dispositivos, del menú, de persistencia del TOML, de los dos atajos y de texturas. En la máquina virtual de Windows, la primera ejecución en frío de la prueba Vulkan sintética excedió el plazo de un segundo de la espera de la GPU virtual. La repetición con la caché de shaders caliente pasó incluidas las 2.060 claves de textura del ensayo. El arranque con ventana y la comparación de huellas se probaron por separado.

SHA-256 del EXE distribuido: **d1b2029af076f5b1ea44a3d9f0493b35c8cec30374eb2de910a1a9893c3fe56a**.
