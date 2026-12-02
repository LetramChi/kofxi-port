# F7 · Windows x86-64 con MSVC: build, tests y arreglos de portabilidad (2026-10-18)

Fecha: 2026-10-18. Base: `0932035` + cambios locales (preset, `versus.cpp`, `aw_flash.cpp`,
`recomp/games/kofxi/CMakeLists.txt`, `scripts/run_recomp_versus.py`).
Continúa la matriz de [portabilidad de escritorio](f7-desktop-matrix-2026-10-13.md),
que declaraba Windows como *«sin toolchain»*: la búsqueda era de `x86_64-w64-mingw32-g++`, pero
esta máquina **sí** tiene un compilador nativo. Este documento registra el smoke build, los tres
arreglos de portabilidad que hicieron falta y lo que queda abierto.

No cierra F7: falta el corpus completo por sistema y la comparación de estado lógico por frame.
Sirve para (a) correr el recomp en Windows —lo que pide la validación contra el original— y
(b) estrenar MSVC como compilador de la matriz.

## 1. Toolchain encontrado

| Pieza | Valor |
|---|---|
| Compilador | MSVC 19.44.35229.0 (toolset 14.44.35207) |
| SDK | Windows SDK 10.0.26100.0 |
| Generador | Ninja (incluido en VS BuildTools) |
| CMake | el incluido en VS BuildTools (`Common7/IDE/CommonExtensions/Microsoft/CMake`) |
| `patch` | `C:\Program Files\Git\usr\bin\patch.exe` (lo exige `recomp/CMakeLists.txt`) |
| Python | 3.12.10 |

`cmake`, `ninja` y `ctest` **no están en el PATH**: hay que invocarlos por ruta o usar el
*Developer Command Prompt*. `recomp/CMakePresets.json` gana el preset
`windows-x86_64-msvc-release` (Ninja, `DREAM_RENDERER=OFF`, `DREAM_DEV_INTERPRETER=ON`,
`DREAM_WERROR=OFF`, `binaryDir=build/recomp-win`).

## 2. Receta

Se ejecuta desde un *Developer Command Prompt* de VS (o tras `vcvars64.bat`), con
`patch.exe` de Git en el PATH:

```bat
git submodule update --init --recursive third_party/dream-recomp
python recomp\scripts\extract_payload.py
cmake --preset windows-x86_64-msvc-release -S recomp
cmake --build build\recomp-win --target kofxi_boot kofxi_devices_tests kofxi_resume_tests
ctest --test-dir build\recomp-win -R kofxi --output-on-failure
```

El payload sale de `decrypted/ax3201p01.fmem1.dec` (8 MB, ya presente en esta máquina).
`DREAM_RENDERER=OFF` evita Vulkan SDK y SDL3; el objetivo `kofxi_render_capture` no se
construye en esta configuración.

## 3. Arreglos de portabilidad

Tres fallos reales, todos en código **nuestro** (no del submódulo):

1. **`fopen` con `std::filesystem::path`** (`recomp/devices/versus.cpp`). En Windows
   `path::c_str()` devuelve `const wchar_t*`, así que `std::fopen((out/"x").c_str(), "w")` no
   compila (`error C2664`). Se usa `.string().c_str()`. Tres sitios (528, 529, 623).
2. **Unidad generada demasiado grande** (`recomp/games/kofxi/CMakeLists.txt`). El traductor
   emite `kofxi.cpp` como **una** unidad: 5700 funciones, 426 541 instrucciones. MSVC la rechaza
   con `fatal error C1128: number of sections exceeded object file format limit`. El proyecto ya
   partía esa unidad en 16 ficheros, pero solo si `NOT MSVC`. Se quita esa condición: con la
   partición, MSVC compila las 16 unidades en paralelo. La opción por-fichero `-O3` queda
   restringida a GNU/Clang (el Release de MSVC ya usa `/O2`).
3. **`std::rename` no reemplaza en Windows** (`recomp/devices/aw_flash.cpp`). El volcado del
   flash escribe un temporal y hace `std::rename(tmp, path)`. La CRT de Windows **falla si el
   destino existe** (POSIX lo reemplaza), así que a partir del segundo volcado no se persistía
   nada. Se detectó porque `kofxi.devices` falló en `awflash: persistencia a archivo`
   (`read8(0x124)` daba `0xFF`). Se sustituye por `std::filesystem::rename` (usa
   `MoveFileEx(REPLACE_EXISTING)`), conservando la escritura atómica vía temporal.
4. **Pila del hilo principal** (`recomp/games/kofxi/CMakeLists.txt`). Con el binario ya enlazado,
   toda corrida moría con `0xC00000FD` (**STATUS_STACK_OVERFLOW**) antes del primer frame jugable.
   Windows reserva 1 MB de pila al hilo principal donde Linux da 8 MB. Se añade
   `/STACK:16777216` (16 MB, dirección virtual reservada, no memoria comprometida) solo a
   `kofxi_boot`.

El arreglo 3 no es cosmético: en una corrida real el flash se vuelca cada 4096 programas y al
borrar sector; sin él, **solo el primer volcado** se guardaba. El arreglo 4 es la diferencia
entre «compila» y «corre».

## 4. Resultado

```
[21/21] Linking CXX executable games\kofxi\kofxi_boot.exe        -> BUILD_EXIT=0
ctest -R kofxi:  1/2 kofxi.devices  Passed
                 2/2 kofxi.resume   Passed
                 100% tests passed, 0 tests failed out of 2
```

- `kofxi_boot.exe` (15.5 MB) enlaza y **corre**: el arranque llega al escenario versus (lo usa la
  matriz de ORD-01, que con `/STACK` ya no muere y reproducía el timeout de readiness; aquel
  timeout resultó ser un falso negativo del selector de actor del conductor, cerrado el
  19-oct-2026 en [ord01-cierre-point](ord01-cierre-point-2026-10-19.md)).
- `kofxi_devices_tests.exe`: 53 casos, **918 072 aserciones**, 0 fallos.
- `kofxi_resume_tests.exe`: pasa.
- Avisos, no errores: `C4702` (código inalcanzable) en las unidades generadas, `C4244`/`C4102`/
  `C4100` en `decomp/kofxi/src/uni.c` y `decomp/hal`; `DREAM_WERROR=OFF`.

## 5. Límites

- **Sin renderer** (`DREAM_RENDERER=OFF`): no se construye `kofxi_render_capture` ni la ruta
  Vulkan/SDL3. La parte gráfica de F7 sigue sin cubrir en Windows.
- **No es el corpus completo**: se corren las dos suites `ctest` de `kofxi`, no las celdas
  `kofxi_verify_*` de la máquina Linux. MSVC **no** entra en la comparación gcc/clang de
  [f7-gcc-versus-clang](f7-gcc-versus-clang-2026-10-15.md).
- **No hay comparación de estado por frame** entre Linux y Windows todavía; lo más cercano hecho
  aquí es la matriz de ORD-01
  ([estudio](../research/runtime/estudio-orden-readiness-2026-10-18.md)) contra la referencia del
  original ([ref](flycast-original-ref-2026-10-18.md)).
- `third_party/dream-recomp` se clonó por **HTTPS** (`.git/config` local). `.gitmodules` sigue
  apuntando a la URL SSH; no es un cambio versionado.
