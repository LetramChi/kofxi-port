# Flycast-GDB en Windows (David) — primera puesta en marcha (2026-11-09)

> Responde al pendiente de `reference/kofxi-aw-modding-notes.md` (wiki project)
> y a `plan_debugging_runtime.md`: "Recomp/DreamRecomp-Skripte brauchen
> gebauten Recomp bzw. tortiitas Flycast-Debugger, bei David nicht
> lauffaehig." Ambos quedan resueltos en esta máquina Windows 11.

## 1. Toolchain

Igual que en [f7-windows-msvc](f7-windows-msvc-2026-10-18.md), pero esta vez
el workload "Desktop development with C++" de VS2022 Community **no estaba
instalado** (sólo el IDE). Se instaló vía el instalador de VS elevado:

```bat
"C:\Program Files (x86)\Microsoft Visual Studio\Installer\setup.exe" modify ^
  --installPath "C:\Program Files\Microsoft Visual Studio\2022\Community" ^
  --add Microsoft.VisualStudio.Workload.NativeDesktop --includeRecommended ^
  --passive --norestart
```

Requiere UAC (admin); con `--passive` sin elevar falla con exit 5007. Tras
eso: MSVC 14.44.35207, CMake y Ninja bajo
`...\Common7\IDE\CommonExtensions\Microsoft\CMake\`, Windows SDK 10.0.26100.0
— ninguno en el PATH, igual que antes.

## 2. flycast-gdb: clonar + parche + build

Siguiendo `tools/flycast/README.md`, pero adaptado a Windows (el README solo
documenta Linux):

```bat
git clone https://github.com/flyinghead/flycast F:\Projects\flycast
cd F:\Projects\flycast
git checkout d5e74ad75
git submodule update --init --recursive
git apply <repo>\tools\flycast\kofxi-debug.patch

cmake -G Ninja -DENABLE_GDB_SERVER=ON -DCMAKE_BUILD_TYPE=Release -DUSE_DX9=OFF ^
  -DCMAKE_C_FLAGS="/utf-8 /DWIN32" -DCMAKE_CXX_FLAGS="/utf-8 /DWIN32" ^
  -S F:\Projects\flycast -B F:\Projects\flycast\build
cmake --build F:\Projects\flycast\build --target flycast -j 12
```

(`cmake`/`ninja` por ruta completa bajo el directorio de VS, o Developer
Command Prompt; igual que en f7-windows-msvc.)

### Tres arreglos de portabilidad necesarios (ninguno del parche de tortiita)

1. **`/utf-8`**: `core/deps/DreamPicoPort-API/ext/libusb-cmake/libusb/libusb/strerror.c`
   tiene literales UTF-8 (francés/ruso); sin esta flag MSVC los lee con el
   codepage ANSI de la máquina (932 en esta, no 1252) y falla con
   `C2001: newline in constant`.
2. **`/DWIN32`**: `core/deps/tinygettext/src/unix_file_system.cpp` incluye
   `<dirent.h>` (POSIX) salvo que el macro de preprocesador **`WIN32`** (no
   `_WIN32`, que MSVC sí define solo) esté definido — CMake no lo define
   automáticamente con el generador Ninja. Sin esto: `C1083: Cannot open
   include file: 'dirent.h'`.
3. **Guard `#ifndef _WIN32`** en `core/hw/sh4/interpr/sh4_interpreter.cpp`
   (añadido por el parche de tortiita, feature `KOFXI_PC_TRACE`): usa
   `signal(SIGUSR1, ...)`, que no existe en la CRT de Windows
   (`C2065: 'SIGUSR1': undeclared identifier`). Se guardó solo esa línea —
   la característica de PC-trace periódico (redump cada ~30s) ya tiene su
   propia variante Windows sin señales en `tools/flycast/WINDOWS_PC_TRACE.md`
   (parche distinto, `pc-trace-minimal.patch`); este guard solo evita que el
   build de GDB se rompa, no reactiva el redump periódico en Windows.
4. **`-DUSE_DX9=OFF`**: el propio bootstrap oficial de flycast
   (`shell/windows/generate_vs_project.bat`) ya pasa este flag — el
   renderer D3D9 necesita el DirectX SDK legado (`d3dx9shader.h`), que no
   viene con el Windows SDK moderno. No se perdió nada: Vulkan y D3D11 siguen
   activos (`HAVE_VULKAN`, `HAVE_D3D11` en las flags de compilación).

Los 3 primeros arreglos son parches locales no versionados en
`tools/flycast/kofxi-debug.patch` (ese archivo sigue siendo el espejo del
checkout Linux de tortiita) — hay que volver a aplicarlos a mano si se
reclona en otra máquina Windows, hasta que alguien los suba como parche
aparte (`windows-portability.patch`) o se reporten upstream.

Resultado: `flycast.exe` (20.8 MB) enlaza limpio. Copiado a
`F:\Projects\flycast-debugger\flycast-gdb.exe` (convención análoga a
`~/flycast-debugger/flycast-gdb` de tortiita en Linux).

## 3. Arranque y crash de primer boot (bug de recursos embebidos, no del parche)

Primer intento de arranque con `kofxi.zip` crasheaba (WER: `flycast-gdb.exe`
+ `ucrtbase.dll`, excepción `0xc0000409`, bucket BEX64 — excepción C++ no
capturada) justo después de imprimir:

```
Error no such file or directory: flash/kofxi.nvmem
```

Causa real (ninguna relación con el parche de GDB): `loadFlash()`
(`core/hw/flashrom/nvmem.cpp`) intenta primero el save real en
`<exeDir>\data\<rom>.nvmem` (vacío/inexistente en el primer boot, falla
limpio, se loguea y es normal), y **si eso falla** cae a
`resource::load("flash/" + nombre, …)` buscando un flash por-defecto
embebido para juegos comerciales conocidos (`dirtypig`, `vf4`, etc. — se ven
generados como `.zip` en el build). KOF XI no es uno de esos juegos. Esa
ruta de fallback debería fallar con gracia (`resource::load` atrapa
`std::system_error`, que es justo lo que lanza `cmrc` para archivo
inexistente), pero en la práctica el proceso termina con una excepción C++
no capturada — no se aisló el punto exacto (haría falta un debugger
adjuntado o una build de depuración), y no se tocó el código de flycast para
no apartarse más del upstream de lo que ya hace el parche de tortiita.

**Workaround (no requiere tocar flycast):** crear a mano el save real en la
ruta que SÍ intenta primero, con el tamaño exacto de Atomiswave
(`flash_size = 128 KB`, `write_protect_size = 0` para el SRAM principal;
BIOS flash `128 KB` con `write_protect_size = 64 KB` → `.nvmem2` de 64 KB):

```
F:\Projects\flycast-debugger\data\kofxi.zip.nvmem   (131072 bytes, ceros)
F:\Projects\flycast-debugger\data\kofxi.zip.nvmem2  (65536 bytes, ceros)
```

(El nombre lleva `.zip` porque `getArcadeFlashPath()` usa
`settings.content.fileName`, que conserva la extensión — a diferencia del
fallback por-recurso, que sí la recorta con `get_file_basename`. Ojo con esa
asimetría si se depura esto más a fondo.)

Con esos dos archivos presentes, `sys_nvmem->Load()`/`sys_rom->Load()`
tienen éxito en el primer intento y el camino de recursos embebidos nunca se
ejecuta — arranque limpio, sin tocar flycast. **Pendiente real:** reportar o
arreglar upstream el manejo de excepciones en `resource::load`/su llamador
para que un juego no listado en los recursos por-defecto no pueda crashear
el proceso en ninguna plataforma (no se confirmó si Linux tiene el mismo
problema; en Linux tortiita nunca lo vio porque su `~/Documents/Flycast
CDI/` ya tenía saves de sesiones anteriores).

## 4. Config necesaria (`emu.cfg`, modo portable — se guarda junto al .exe)

```ini
[config]
Dynarec.Enabled = no
Debug.GDBEnabled = yes
Debug.GDBPort = 3263

[window]
...
```

(`Debug.GDBEnabled`/`Debug.GDBPort` son claves **literales con punto**
dentro de la sección `[config]`, no una sección `[Debug]` — así las declara
`core/cfg/option.cpp`: `Option<bool> GDB("Debug.GDBEnabled")` usa el
3er parámetro `section` por defecto, que es `"config"`.)

## 5. Verificación

```
F:\Projects\flycast-debugger\flycast-gdb.exe F:\Projects\flycast-debugger\content\kofxi.zip
```

→ ventana "Flycast - The King of Fighters XI", puerto 3263 en LISTENING.
`scripts/gdb_client.py` desde `kofxi_aw_modding` conecta, `interrupt()`,
`cont()` y el extra de tortiita `request_frame_stop()` (`QKofxiFrame`,
parada de VBlank) **todos funcionan** contra este build.

## 6. dream-recomp (submódulo) — "probar" a pedido de tortiita

Receta de [f7-windows-msvc](f7-windows-msvc-2026-10-18.md), sin cambios
(el toolchain ya estaba resuelto ahí; aquí solo faltaba instalarlo de
nuevo):

```bat
python recomp\scripts\extract_payload.py
cmake --preset windows-x86_64-msvc-release -S recomp
cmake --build build\recomp-win --target kofxi_boot kofxi_devices_tests kofxi_resume_tests -j 12
ctest --test-dir build\recomp-win -R kofxi --output-on-failure
```

Build limpio (125/125), ambas suites `ctest` en verde
(`kofxi.devices`, `kofxi.resume`, 100%).

**Corrida real (no solo compilar):** 60 s headless,
`--press d@200,start@300 --rtc-seed 1 --no-audio`:

```
kofxi_boot.exe --config kofxi.toml --no-audio --max-seconds 60 --rtc-seed 1 \
  --press d@200,start@300 --report .../report.txt
```

Resultado: `EXIT_CODE=0`, 3554 renders/frame-swaps, maple procesando los
inputs enviados (moneda + start), **`untranslated call targets: 0`**,
**`unmapped memory accesses: 0`** (sin fallback ni accesos fuera de mapa).
El recomp arranca y juega de punta a punta en esta máquina.

## 7. Resumen para quien retome

- `F:\Projects\flycast` = checkout fuente (parche de tortiita aplicado +
  los 3 arreglos de portabilidad de arriba, sin commitear).
- `F:\Projects\flycast-debugger\flycast-gdb.exe` = binario listo, con
  `emu.cfg`/`data/`/`flash/`/`content/` ya preparados.
- `F:\Projects\kofxi_aw_modding\build\recomp-win\` = build de dream-recomp,
  igual que en f7-windows-msvc pero regenerado hoy.
- Falta: aplicar los 3 arreglos de portabilidad como parche versionado si se
  quiere reproducir esto sin reconstruir la receta a mano; investigar la
  excepción no capturada en `resource::load` (o su llamador) si se quiere
  jugar con otro ROM no listado en los recursos embebidos.
