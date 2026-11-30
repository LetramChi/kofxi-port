# Windows 8.3 · Atajos de escritorio y memoria de vídeo

El port usa F2 y Select + RB para el menú. El sistema de entradas reconoce el acorde por mando, distingue la ficha al soltar Select y deja Start + Select disponible para el frontend. La propiedad pantalla_completa se lee y guarda en la misma tabla escritorio. Las acciones de teclado y menú pasan por la solicitud de SDL, la sincronización de la ventana y la escritura atómica del TOML.

La caché cuenta las referencias por página de 4 KiB a los rangos que realmente decodifica cada entrada, incluidos el libro de códigos y los índices de una textura VQ. La primera referencia establece la copia de control. Al reciclar o desalojar una entrada se ajustan las referencias. Las páginas compartidas conservan la comprobación exacta de bytes por textura. El contador de rangos VRAM modificados representa las páginas observadas por la caché. Vulkan permite usar el búfer de lectura del cuadro anterior como origen de transferencia en la misma cola para presentar una imagen sin decoración de CPU. Las barreras ordenan la lectura y la siguiente reutilización. Se conserva la lectura de píxeles para capturas y escritura del framebuffer del guest.

## Receta

Con el kit preparado, usa copias aisladas de las dos memorias y el mismo perfil. En el entorno de pruebas se empleó LLVM-MinGW UCRT para Windows y GCC para la compilación Linux. Ambas se compilaron en Release con Vulkan. El ejecutable de Windows se validó bajo Wine en QEMU. La prueba Vulkan de velocidad se realizó con llvmpipe en Linux.

1. Ejecuta los destinos kofxi_system_menu_tests, kofxi_portable_profile_tests, kofxi_texture_cache_tests, kofxi_texture_decode_tests y kofxi_devices_tests. La prueba del perfil recibe una carpeta temporal escribible.
2. Usa la secuencia de diagnostics/hits.native, una RTC fijada a 1, el código recompilado de referencia con KOFXI_C_FUNCS=none y KOFXI_VERSUS_OUT en una carpeta temporal. Para el ensayo con ventana, activa --window --audio --scale 1 --present-mode vsync. Guarda KOFXI_HOST_FRAME_TIMES y toma los 300 intervalos contiguos a partir del evento ready. Conserva la limitación a tiempo real. En Linux se usó SDL_VIDEODRIVER=offscreen y SDL_AUDIODRIVER=dummy.
3. Para las capturas del verificador, añade las tres líneas siguientes a una copia de hits.native y ejecuta el mismo escenario. Cada fichero bin tiene al lado sus datos de VRAM y registros de PVR.
~~~
capture 32 idle
capture 122 hit
capture 240 attack
~~~
4. Compila el destino kofxi_texture_capture_bench. Ejecuta el mismo programa contra las librerías 8.2 y 8.3 con capture-32-idle.bin, capture-122-hit.bin y capture-240-attack.bin como argumentos. Para cada imagen se realizan 40 comprobaciones de calentamiento y 15 lotes de 60 comprobaciones con la VRAM estable. La caché permanece activa cuando se cambia de captura. El ensayo de esta entrega alternó versiones en el orden 8.2, 8.3, 8.3, 8.2 y obtuvo 12 medianas por versión. Las huellas de las capturas son 869a86dab0b778c0, 717adad8255c20ba, 49afe9cb1c39fdee.
5. Compara el EXE de Windows con el de 8.2 desde copias del mismo estado usando --window --audio --unthrottled --rtc-seed 1 --scale 1 --present-mode immediate --max-frames 630 --screenshot-presented --screenshot-at 550. DREAM_RENDER_DIGEST genera las huellas por render. Usa F2 para validar la navegación y F11 y Alt + Enter para alternar sin activar la fila seleccionada.

Las escenas de referencia comparten el runtime de ambas versiones. Se conservan la receta, el verificador, las pruebas y las capturas del menú. Las imágenes de la ROM se generan localmente. P5 sigue pendiente de una medición en un PC Windows con gráfica integrada.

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
