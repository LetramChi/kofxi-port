# Compilar KOF XI 9.7 en Windows x64

Esta guía es para Windows. La versión para macOS está en desarrollo y tendrá su propia guía.

Descarga **kofxi-port-source.zip** de la versión en la página de Releases del repositorio y extráelo. La carpeta **kofxi-port** contiene el proyecto del juego, el código de DreamRecomp y libchdr, la serie de parches hasta 0118, el código de los cambios de Windows, GekkoNet (rollback en red, en third_party/GekkoNet con asio y zpp_bits) y el servidor de partidas por internet (server/kofxi-match). El directorio recomp/games/kofxi conserva el TOML completo del traductor, los 4.314 puntos de entrada adicionales y symbols.tsv. El TOML distribuido para jugar conserva únicamente las opciones y los datos de arranque.

## Requisitos

CMake 3.24 o superior, Ninja, Git, GNU patch, Python 3, un compilador C++20 x64, SDL3 3.2.30 para tu compilador y Vulkan SDK con glslc. El EXE distribuido se construyó con LLVM-MinGW UCRT 20250826. Para compilar en Visual Studio, usa la consola x64 de desarrollo y el SDK de SDL3 para MSVC.

1. Prepara tu propia ROM con **Prepare_KOF_XI.cmd** en el kit de juego. Si recibiste solo el ZIP de fuentes, ejecuta el mismo preparador desde **packaging/windows** y selecciona tu ROM. El payload se generará en **packaging/windows/config/extracted**.
2. Copia **config/extracted/kofxi_payload.bin** del kit a **recomp/games/kofxi/extracted/kofxi_payload.bin** del proyecto. Crea el directorio «extracted» si hace falta.
3. Abre PowerShell en la carpeta **kofxi-port**, ajusta la ruta de SDL3 y ejecuta estos comandos.

~~~powershell
cmake -S recomp -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF "-DSDL3_DIR=D:/SDK/SDL3/cmake"
cmake --build build/windows --target kofxi_boot --parallel 4
~~~

4. Copia **build/windows/games/kofxi/kofxi_boot.exe** a la **raíz del kit de juego preparado**, al mismo nivel que las carpetas config, data y saves. Coloca allí también las DLL de tu compilador. El kit LLVM-MinGW usa SDL3.dll, libc++.dll y libunwind.dll. Abre kofxi_boot.exe desde esa raíz para probar el cambio.

**LLVM-MinGW.** Selecciona Clang y Clang++ x86_64 del toolchain, SDL3 para MinGW y agrega la opción de CMake **-DCMAKE_EXE_LINKER_FLAGS="-Wl,--stack,16777216 -ldbghelp"**. Para compilar desde Linux, usa el toolchain cruzado de Windows, pon en PATH una compilación nativa de **dream-translate** y proporciona glslc nativo y las bibliotecas del destino. La configuración debe indicar «Vulkan backend enabled» y «SDL3 playback enabled».

## Archivos que conviene editar

| Cambio | Archivos |
|---|---|
| Modo de pantalla y atajos de Windows | recomp/patches/0081-desktop-menu-and-display-mode.patch y recomp/windows_ui/ |
| Presentación del cuadro en Vulkan | recomp/patches/0083-present-rendered-pixels-from-gpu-buffer.patch |
| Caché de texturas Vulkan | recomp/patches/0082-track-cached-texture-pages.patch y recomp/tests/test_texture_cache.cpp |
| Menú unificado | recomp/patches/0080-unified-player-menu.patch y recomp/tests/test_system_menu.cpp |
| Arranque directo y consola | recomp/windows_ui/portable_win.cpp y CMakeLists.txt |
| Menú F2 (RESUME, SYSTEM, CONTROLLERS, CHEATS, RESET y EXIT con confirmación, GPU y OVERLAY) | recomp/patches/0088-menu-reset-exit-home.patch, recomp/tests/test_system_menu.cpp y recomp/tests/test_controllers_order.cpp |
| Ajuste OVERLAY y su persistencia | recomp/patches/0093-overlay-setting.patch |
| Elección de GPU (KOFXI_GPU y System → GPU) | recomp/patches/0090-gpu-select.patch |
| Memoria de texturas por bloques y anillo de subida | recomp/patches/0091-texture-memory-pool.patch (KOFXI_TEXTURE_POOL=0 vuelve al método anterior) |
| Audio: colchón de 60 ms y registro de cortes | recomp/patches/0089-audio-starve-count.patch y recomp/patches/0092-audio-cushion.patch (KOFXI_AUDIO_MS cambia el colchón) |
| Ventana minimizada y avisos "subóptimo" del swapchain | recomp/patches/0094-swapchain-suboptimal.patch |
| Cambio ventana / pantalla completa (sin esperar a Windows, reutiliza la swapchain, línea "cambio de modo" en el log) | recomp/patches/0095-mode-change-and-capture.patch (KOFXI_SYNC_WINDOW=1 y KOFXI_OLD_SWAPCHAIN=0 vuelven al método anterior para comparar) |
| Audio en pausa limpia durante el cambio de modo, hasta que el ritmo se normaliza | recomp/patches/0095-mode-change-and-capture.patch y recomp/patches/0096-mode-change-audio-settle-and-sink-guard.patch |
| CONTROLLERS: la página KEYBOARD solo acepta teclas, la del mando solo botones y ejes; Supr desasigna | recomp/patches/0095-mode-change-and-capture.patch y recomp/tests/test_controllers_order.cpp |
| Ritmo de 60 fps (tiempo en pausa dentro de la lambda del vblank) | recomp/patches/0097-pacing-paused-for-lifetime.patch |
| Diagnóstico de escrituras sobre memoria del host (guarda del Sink y punto de parada de hardware) | recomp/devices/kofxi_watch.cpp y recomp/patches/0096-mode-change-audio-settle-and-sink-guard.patch (KOFXI_WATCH_SINK=1 solo el hilo del juego, 2 todos los hilos) |
| Salto de espera del juego (idle skip) | recomp/devices/kofxi_idle.cpp y recomp/scripts/apply_idle_hooks.py |
| Guardado y carga de estado (base del rollback) | recomp/devices/kofxi_state.cpp y recomp/patches/0087-mem-write-watch.patch |
| DSP de audio predecodificado | recomp/patches/0085-aica-dsp-predecode.patch |
| Lectura y escritura del TOML | recomp/windows_ui/portable_profile.cpp y recomp/patches/0079-portable-toml-and-launch.patch |
| PNG y presentación | recomp/windows_ui/player_display.cpp y recomp/patches/0077-windows-display-and-arcade-input.patch |
| Juego en red: sesión GekkoNet, eventos guardar/cargar/avanzar en el punto de cuadro, comprobación de sincronía cada 120 cuadros, registro, entradas y rastro en logs/red | recomp/devices/kofxi_net.cpp y kofxi_net.h (KOFXI_NET, ver el comentario al inicio del archivo) |
| Sala previa a la sesión: saludo, huella del ejecutable y de los datos, envío de las partidas guardadas del anfitrión a saves_red | recomp/devices/kofxi_net_lobby.cpp y kofxi_net_lobby.h |
| Arranque automático hasta la selección de personajes en versus | recomp/devices/versus.cpp (kofxi_autojoin_step) |
| Página NETPLAY del menú F2, indicador en pantalla, F2 sin pausa en red | recomp/patches/0102-netplay-menu-hud.patch y recomp/tests/test_system_menu.cpp |
| Espera del anfitrión, ritmo según el adelanto de cuadros, avance rápido del arranque | recomp/patches/0101-netplay-host-wait-and-pacing.patch |
| Relanzar con la línea de órdenes original, flash de consola de la sesión en red, menús dibujados en memoria normal | recomp/patches/0103-netplay-relaunch-flash-and-menu-overlay.patch y recomp/windows_ui/portable_win.cpp |
| Avisos grandes de conexión inestable, recuperada y perdida; seguir offline tras la sesión; TEST y SERVICE de la placa desactivados en red | recomp/patches/0104-netplay-link-banner-and-leave.patch y recomp/devices/kofxi_net.cpp (update_link) |
| Lista de partidas en la red local, IPs recientes, Ctrl+V y retraso AUTO según el ping | recomp/patches/0105-netplay-lan-list-recent-paste-auto-delay.patch y recomp/devices/kofxi_net_lobby.cpp (kofxi_net_discover, kofxi_net_suggest_delay) |
| Página TEST CONTROLLER de NETPLAY | recomp/patches/0106-netplay-controller-test.patch |
| Estado de arranque portable (saves/netplay.state): punteros del host anulados, huella que ignora el relleno, clave del formato, el EXE, los datos y la flash de la BIOS | recomp/devices/kofxi_state.cpp (kofxi_state_save_portable, kofxi_state_agree_hash) y recomp/devices/kofxi_net_lobby.cpp (kofxi_state_file_read/write) |
| Ritmo correcto tras cargar el estado de arranque (el reloj del juego salta hacia adelante) | recomp/patches/0107-pace-rebase-after-state-load.patch |
| Arranque en red: 2 créditos (monedas, créditos y bandera del gestor de monedas en 0x8C38C542/544/546), START simultáneo y moneda de respaldo | recomp/devices/kofxi_net.cpp (prefix_step) y recomp/devices/versus.cpp (kofxi_autojoin_step) |
| Indicadores en pantalla a la mitad de tamaño; F10 oculta también la línea de red | recomp/patches/0108-netplay-hud-smaller-f10.patch |
| Relanzar sin heredar el puerto UDP (CreateProcessW sin herencia de handles) | recomp/devices/kofxi_restart.cpp |
| Nombre del jugador (fila NAME, hasta 24 caracteres, en la sala con protocolo 5), TEST CONTROLLER durante la espera y la partida, remapeo rápido manteniendo START | recomp/patches/0109-netplay-names-pad-test-remap.patch y recomp/devices/kofxi_net_lobby.cpp (clean_name, put_name/get_name) |
| Nombres y marcador bajo CHALLENGER en la pelea y en la fila de CREDIT(S) en las demás pantallas; FPS y red abajo a la derecha; aviso de salida que no se corta; glifo «\|» en la fuente | recomp/patches/0110-netplay-names-top-info-bottom-right.patch (incluye render/src/overlay.cpp, agregado a los archivos parcheados en recomp/CMakeLists.txt) |
| «\|» tomado del texto que escribe Windows (SDL_EVENT_TEXT_INPUT), sin depender de la distribución del teclado | recomp/patches/0111-typed-pipe-from-text-input.patch |
| Página NETPLAY › OVERLAY (nombres F7, marcador, FPS + red F10, detalle simple/completo), audio mudo durante el arranque rápido y diagnóstico de los primeros 8 s | recomp/patches/0112-netplay-overlay-options.patch |
| Orden de cuadro de baja latencia (presentar apenas termina el cuadro, esperar el ritmo antes de leer los controles), opción SYSTEM › INPUT LAG (LOW/CLASSIC, clave low_latency) y medición control→pantalla cada 30 s | recomp/patches/0113-low-latency-frame-order.patch |
| Ajuste fino del ritmo del audio (hasta -2 % / +0,5 % con SDL_SetAudioStreamFrequencyRatio, KOFXI_AUDIO_DRC=0 lo apaga), cola de menos de 64 muestras tomada como vacía, audio mudo en red hasta alinear la sesión | recomp/patches/0114-audio-drc-net-align-mute.patch |
| Prueba de lag interno (KOFXI_LAGTEST=1, sin red): por cada golpe de P1 simula 12 cuadros con y sin la pulsación desde el cuadro anterior y anota en startup.log en qué cuadro el juego lee el mando y en cuál cambia la imagen | recomp/devices/kofxi_idle.cpp (LagTest), recomp/devices/aw_pad.cpp (g_kofxi_lag_watch) y recomp/patches/0115-lagtest-render-hook.patch |
| Run-ahead sin red (SYSTEM › RUN-AHEAD, OFF/1/2, clave run_ahead): guardar, simular N cuadros sin sonido, dibujar y presentar solo el último, volver; seguro automático por trabajo por cuadro | recomp/devices/kofxi_idle.cpp (RunAhead) y recomp/patches/0116-run-ahead-menu-and-present.patch |
| Dibujo sin esperar a la GPU: el render ya no espera su cerca; se espera al empezar el siguiente o cuando la CPU lee los píxeles (contador, nombres, menús) | recomp/patches/0117-offscreen-async-readback.patch y 0116 (source_px en present_draw) |
| Juego por internet con código de partida: el anfitrión se registra en el servidor en un hilo aparte (código de 6 caracteres, consulta cada 1,5 s), el invitado lo pide con «join=code:XXXXXX», los dos envían a la vez a todas las direcciones del otro (red local, IPv4 vista por STUN, IPv6) y sigue la primera que responde; protocolo de sala 6 | recomp/devices/kofxi_net_lobby.cpp (host_register, own_endpoints_form, reply_endpoints, local_ipv6) |
| Peticiones HTTPS al servidor con WinHTTP (única pieza de red propia de Windows; en otros sistemas solo http:// para pruebas) | recomp/devices/kofxi_http.cpp y recomp/CMakeLists.txt (enlaza winhttp) |
| Adaptador UDP de GekkoNet con IPv4 e IPv6 en el mismo puerto (texto «IP:PUERTO» o «[IPv6]:PUERTO») y aviso cada 0,5 s al rival durante el arranque para que los routers no cierren el camino | recomp/devices/kofxi_udp.cpp y recomp/devices/kofxi_net.cpp (keepalive_tick) |
| Fila HOST IP / CODE (acepta letras), código detectado al conectar, clave net_server en [jugador], línea INTERNET CODE en el menú del anfitrión y «INTERNET» en lugar de una IP pública en pantalla | recomp/patches/0118-internet-match-code.patch |
| Servidor de encuentro (Cloudflare Workers + Durable Objects, plan gratuito): crea salas con código, intercambia direcciones y las borra solas; se publica con publicar.cmd | server/kofxi-match |
| Bloque 0x8c064746 de la tabla de saltos de 0x8c064470 (antes corría en el intérprete de respaldo) | recomp/games/kofxi/kofxi.toml ([functions] extra) |
| Alineación por rondas al inicio de la sesión (el PC adelantado espera lo medido, se vuelve a medir tras 30 cuadros, hasta 4 rondas) y retraso AUTO 1 con ping bajo 20 ms | recomp/devices/kofxi_net.cpp (bloque align_ en el evento de avance, kofxi_net_audio_muted) y recomp/devices/kofxi_net_lobby.cpp (kofxi_net_suggest_delay) |
| Equipos de cada pelea, victorias versus confirmadas 20 cuadros después del KO, marcador final, escena de pelea y lados para el indicador | recomp/devices/kofxi_net.cpp (bloque de escena en el evento de avance) y recomp/devices/versus.cpp (kofxi_team_ids, kofxi_char_name) |
| Re-simulación del rollback: DSP continuo y mezcla silenciosa | recomp/patches/0098-rollback-resim-host-skip.patch, recomp/patches/0099-dsp-skip-and-nonlocal-count.patch y recomp/devices/kofxi_state.cpp |
| Camino rápido del ARM7 de sonido | recomp/patches/0100-arm7-fast-path-and-quiet-mix.patch |

La lista **extra** de recomp/games/kofxi/kofxi.toml incluye desde la 8.4 los 15 bloques 0x8c064470–0x8c0645e4, que antes corrían en el intérprete de respaldo durante el juego.

CMake crea su copia parcheada de DreamRecomp en el directorio de compilación. Si cambias un parche, vuelve a configurar antes de construir. Para comprobar la navegación y la persistencia del perfil, compila también los destinos **kofxi_system_menu_tests** y **kofxi_portable_profile_tests**. La segunda prueba recibe la ruta de un directorio vacío de prueba. **recomp/tests/net_harness.cpp** prueba la sesión en red con un juego simulado: dos procesos en la misma máquina o la repetición de unas entradas grabadas (con KOFXI_NET_NO_CHECKSUM=1).

El destino opcional **kofxi_texture_capture_bench** mide el seguimiento de VRAM en capturas locales del combate. Recibe uno o varios archivos capture.bin con sus dos archivos contiguos .vram y .vram.regs. La receta y las condiciones de la medición están en **docs/research/runtime/kofxi-windows-display-vram-2026-11-20.md**.

## Versiones de partida

| Componente | Revisión |
|---|---|
| Proyecto KOF XI | afd247e8052dc2f5d90be78bd1a51f885fdc31f4 |
| DreamRecomp | 51a148c7bf9191fa8593e707c4996cf887076b33 |
| libchdr | 8e7b8bd32bc676b7e5c6b42fe7d2daca986c4a0d |
| GekkoNet | 2c7c5b490fdaaccb636e9e13c6f1411e89e3cc2e |

El kit incluye el código de compilación y sus dependencias de proyecto. La ROM, el payload de uso local, la BIOS y las partidas personales se preparan en cada instalación. En los ZIP históricos, la Fase 6 aporta DreamRecomp, libchdr y el parche 0076, y la Fase 7 añade el parche de controles y overlay sobre el proyecto base.
