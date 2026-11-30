# F7. Portabilidad de escritorio: matriz declarada y primer smoke build (13 octubre 2026)

> **Actualización 2026-11-05:** macOS arm64 deja de estar «sin equipo»:
> configura, compila `kofxi_boot`, pasa `kofxi.devices` y `kofxi.resume`,
> completa 3651 frames headless con 0 destinos sin traducir y 0 accesos sin
> mapear, y además abre ventana con Vulkan/MoltenVK, presenta frames y captura
> un screenshot 640×480. Sigue sin input/audio de dispositivo validados ni
> corpus por frame. Este informe conserva el corte del 13-oct; la evidencia
> nueva está en
> [`f7-macos-headless-2026-11-05.md`](f7-macos-headless-2026-11-05.md) y
> [`f7-macos-window-2026-11-05.md`](f7-macos-window-2026-11-05.md).

El plan pide (seccion F7, `docs/plans/plan-maestro-decomp-port.md:503`) declarar la matriz de
sistemas, arquitecturas y compiladores, construir pronto nucleo y comparadores en cada una, fijar
dependencias y presets sin rutas absolutas, y comparar el estado logico por frame entre
arquitecturas. Esto es lo que hay.

## Matriz declarada

| sistema | arquitectura | compilador | estado |
|---|---|---|---|
| Linux | x86-64 | gcc 15 (`/usr/bin/c++`) | **corpus principal**: 26/26 celdas aceptadas sin interprete |
| Linux | x86-64 | clang (`/usr/bin/clang++`) | **smoke build hecho**: `dream_runtime` y `dream_translator` compilan |
| Linux | aarch64 | — | **sin toolchain en la maquina** (`aarch64-linux-gnu-g++` no existe) |
| Windows | x86-64 | MSVC 14.44 (VS 2022 BuildTools) | **smoke build y tests hechos** (18 oct): `kofxi_boot`, `kofxi_devices_tests` y `kofxi_resume_tests`; `ctest` 2/2 (918 072 aserciones). Sin renderer. Véase [f7-windows-msvc-2026-10-18.md](f7-windows-msvc-2026-10-18.md) |
| macOS | x86-64/arm64 | — | sin equipo |

Las arquitecturas no disponibles se declaran por separado, como pide el plan, y no cuentan como
hechas: el mismo corpus tiene que pasar en cada una antes de aceptarla.

## Dependencias y presets

- `recomp/CMakePresets.json` (nuevo): `linux-x86_64-release` (gcc, el corpus), `linux-x86_64-debug` y
  `linux-x86_64-clang-release` (el segundo compilador de esta matriz).
- Los presets fijan `DREAM_DEV_INTERPRETER=ON` y `DREAM_WERROR=OFF`, que es como se configura el build
  del corpus desde el Makefile (`RECOMP_BUILD_DIR` / `RECOMP_CMAKE_ARGS`).
- **Sin rutas absolutas**: comprobado con `grep` sobre `recomp/CMakeLists.txt` y el `Makefile`; no hay
  `/home/`, `/Users/` ni rutas de unidad de Windows.

## Primer smoke build (segundo compilador)

```sh
cmake --preset linux-x86_64-clang-release -S recomp      # configura en 2,5 s
cmake --build build/recomp-clang --target dream_runtime dream_translator --parallel 8
```

Resultado: ambos objetivos **compilan** con clang en 37 s, sin errores. Es exactamente lo que el plan
pide construir pronto -el nucleo y el traductor- para detectar supuestos de tamano, signo, FPU y orden
de evaluacion antes de comprometer fechas.

## Lo que sigue abierto en F7

1. **Arquitecturas distintas de x86-64**: requieren toolchain (aarch64) o equipo (macOS). Windows
   dejó de estar aquí el 18 de octubre: VS BuildTools trae MSVC, Ninja y el SDK, y el smoke build
   pasa ([f7-windows-msvc-2026-10-18.md](f7-windows-msvc-2026-10-18.md)). Sin eso no hay smoke
   build posible en la máquina actual.
2. **Graficos, audio, entrada y archivos por sistema**: depende del punto anterior; el backend actual
   es el de dream-recomp y no se ha probado en otro sistema.
3. **Comparar el estado logico por frame entre arquitecturas**: hoy solo hay una arquitectura. Lo mas
   cercano y ya disponible es comparar **entre compiladores** en x86-64 (gcc contra clang), que
   ejercita el mismo arnes sobre dos traducciones distintas del mismo codigo; requiere construir
   `kofxi_boot` con clang, que no se ha hecho por presupuesto de disco.
   **Resuelto el 15 de octubre**: `kofxi_boot` compila con clang, un comparador tambien y pasa, y la
   misma corrida de 6000 frames da campos identicos en los dos compiladores, con controles que
   demuestran que el comparador falla cuando debe. Véase
   [`f7-gcc-versus-clang-2026-10-15.md`](f7-gcc-versus-clang-2026-10-15.md).
4. **Presupuestos de rendimiento por hardware**: sin medir en otra arquitectura.

Nota: el build con clang se configura y compila, pero **no se ha ejecutado** ninguna celda con el; el
plan exige corpus completo por sistema, asi que F7 no se cierra con esto.
