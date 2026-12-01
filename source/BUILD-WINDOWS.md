# Compilar KOF XI en Windows x64

Esta guía es para Windows. La versión para macOS está en desarrollo y tendrá su propia guía.

El código está en la carpeta **source/** de este repositorio (también va como **kofxi-port-source.zip** en cada Release). Desde la 9.8 el motor está **consolidado**: **source/engine/** es DreamRecomp con los cambios de KOF XI ya integrados, y se edita y compila directo. Ya no hay serie de parches ni se necesita GNU patch. La historia de los 133 parches antiguos y el diff completo contra el DreamRecomp original están en **source/docs/historial/**.

| Carpeta | Qué hay |
|---|---|
| engine/ | Motor (traductor SH-4, runtime, Vulkan, audio, menús). Ver engine/UPSTREAM.md |
| recomp/ | Proyecto del juego: CMake, dispositivos (red, estado, combo), interfaz de Windows, pruebas |
| recomp/games/kofxi/ | TOML del traductor, puntos de entrada y symbols.tsv |
| third_party/GekkoNet/ | Rollback en red (BSD-2, con asio y zpp_bits) |
| server/kofxi-match/ | Servidor de códigos de partida (Cloudflare Worker) |
| packaging/windows/ | Kit del jugador y preparador de la ROM |

**Nunca se suben datos del juego.** recomp/games/kofxi/extracted/ (el payload sacado de tu ROM) está en .gitignore.

## Requisitos

CMake 3.24 o superior, Ninja, Python 3, un compilador C++20 x64, SDL3 3.2.30 para tu compilador y Vulkan SDK con glslc. El EXE distribuido se construye con LLVM-MinGW UCRT 20250826.

1. Prepara tu propia ROM abriendo una vez el **kofxi_boot.exe** del kit de juego con tu kofxi.zip. El payload queda en **config/extracted**.
2. Copia **config/extracted/kofxi_payload.bin** a **source/recomp/games/kofxi/extracted/kofxi_payload.bin** (crea la carpeta si falta).
3. Abre PowerShell en **source**, ajusta la ruta de SDL3 y ejecuta:

~~~powershell
cmake -S recomp -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF -DBUILD_LTO=OFF "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--stack,16777216 -ldbghelp" "-DSDL3_DIR=D:/SDK/SDL3/cmake"
cmake --build build/windows --target kofxi_boot --parallel 4
~~~

4. Copia **build/windows/games/kofxi/kofxi_boot.exe** a la raíz del kit de juego preparado (junto a config, data y saves), con las DLL del compilador (LLVM-MinGW: SDL3.dll, libc++.dll, libunwind.dll).

**Desde Linux** se usa el toolchain cruzado de LLVM-MinGW, una compilación nativa de **dream-translate** en PATH y glslc nativo. La configuración debe indicar «Vulkan backend enabled» y «SDL3 playback enabled».

## Dónde está cada cosa

| Cambio | Archivos |
|---|---|
| Menú F2 (SYSTEM, CONTROLLERS, NETPLAY, CHEATS, TEST CONTROLLER, QUICK REMAP) | engine/render/src/input_menu.cpp, engine/render/include/dream/render/input_menu.h |
| Bucle del juego, ajustes, remapeo rápido, capa de texto, daño del combo en pantalla, registro de tirones | engine/runtime/boot/boot_main.cpp |
| Presentación Vulkan, filtros SHARP / SHARP+ / SMOOTH | engine/render/src/vk/present.cpp, engine/render/shaders/present.frag |
| Caché de pipelines (carpeta cache/) | engine/render/src/vk/renderer.cpp |
| Caché y memoria de texturas | engine/render/src/vk/texture_cache.cpp |
| Ventana, pantalla completa, controles | engine/render/src/vk/window.cpp, engine/render/src/input.cpp |
| Audio | engine/runtime/src/aica/, engine/audio/src/sdl_sink.cpp |
| Sesión en red (GekkoNet, retraso por jugador, avisos) | recomp/devices/kofxi_net.cpp |
| Sala previa, códigos de partida, NAT/IPv6 | recomp/devices/kofxi_net_lobby.cpp, kofxi_udp.cpp, kofxi_http.cpp (WinHTTP; reemplazable en macOS) |
| Daño del combo (lectura de RAM) | recomp/devices/kofxi_combo.cpp |
| Estado (base del rollback) | recomp/devices/kofxi_state.cpp |
| Preparación desde la ROM (primer arranque, sin Python) | recomp/devices/kofxi_prepare.cpp y recomp/windows_ui/portable_win.cpp |
| Arranque en versus | recomp/devices/versus.cpp |
| Interfaz de Windows, perfil TOML | recomp/windows_ui/ |

Pruebas útiles: **kofxi_system_menu_tests**, **kofxi_portable_profile_tests** (recibe un directorio vacío) y **recomp/tests/net_harness.cpp** (sesión en red con juego simulado).

## Compilación automática (GitHub Actions)

Cada vez que se sube un cambio a **main**, GitHub compila y prueba el código solo (pestaña **Actions** del repositorio; también se puede lanzar a mano con **Run workflow**). Como los datos del juego nunca se suben, no se arma el EXE: se compila todo lo demás.

- **Linux · compilar y probar**: el motor, los dispositivos y el bucle del juego (sin enlazar), más las pruebas automáticas (`ctest`, `make system-menu-test update-test replay-sim-test`).
- **Windows · compilar**: lo mismo con LLVM-MinGW 20250826, SDL3 3.2.30 y Vulkan, igual que el EXE distribuido, incluida la interfaz de Windows. Desde cualquier Linux: `scripts/ci/windows-cross.sh`.

Si algo falla, el cambio queda con una ✗ roja y GitHub avisa por correo a quien lo subió.

## Actualizar DreamRecomp

engine/UPSTREAM.md explica cómo traer cambios del DreamRecomp original con una mezcla de tres vías usando docs/historial/motor-vs-dreamrecomp-original.diff.

## Licencias y créditos

- **DreamRecomp**: GPL-2.0. Por eso el código del EXE es público aquí.
- **GekkoNet**: BSD-2.
- **SHARP+**: idea del shader sharp-bilinear (dominio público, rsn8887); implementación propia.
- **Daño del combo**: las direcciones de memoria vienen de la documentación de **ATG** (KOFXI Mad Gear Edition) y de la investigación de **Tortita**. El código es propio; no se copió código del mod (CC BY-NC-SA).
