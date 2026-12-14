#!/usr/bin/env bash
# Compila para Windows desde Linux con el mismo LLVM-MinGW del EXE distribuido, SIN datos del juego:
# todo menos el codigo traducido (motor, red, menu, interfaz de Windows y el bucle del juego sin enlazar).
# Lo usa GitHub Actions (.github/workflows/compilar.yml); tambien sirve en cualquier Linux x64.
#   scripts/ci/windows-cross.sh [carpeta de herramientas]   (por defecto ~/kofxi-tc)
set -euo pipefail
cd "$(dirname "$0")/../.."
TC="${1:-$HOME/kofxi-tc}"
LLVM_MINGW=llvm-mingw-20250826-ucrt-ubuntu-22.04-x86_64
SDL3_VERSION=3.2.30
VULKAN_HEADERS=1.3.275
mkdir -p "$TC"

fetch() {  # url destino
  [ -e "$2" ] || curl -fsSL --retry 3 -o "$2" "$1"
}
if [ ! -d "$TC/$LLVM_MINGW" ]; then
  fetch "https://github.com/mstorsjo/llvm-mingw/releases/download/20250826/$LLVM_MINGW.tar.xz" "$TC/llvm-mingw.tar.xz"
  tar -xf "$TC/llvm-mingw.tar.xz" -C "$TC"
fi
if [ ! -d "$TC/SDL3-$SDL3_VERSION" ]; then
  fetch "https://github.com/libsdl-org/SDL/releases/download/release-$SDL3_VERSION/SDL3-devel-$SDL3_VERSION-mingw.tar.gz" "$TC/sdl3.tar.gz"
  tar -xf "$TC/sdl3.tar.gz" -C "$TC"
fi
if [ ! -f "$TC/vk/lib/libvulkan-1.dll.a" ]; then
  fetch "https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v$VULKAN_HEADERS.tar.gz" "$TC/vulkan-headers.tar.gz"
  tar -xf "$TC/vulkan-headers.tar.gz" -C "$TC"
  mkdir -p "$TC/vk/lib"
  rm -rf "$TC/vk/include"
  cp -r "$TC/Vulkan-Headers-$VULKAN_HEADERS/include" "$TC/vk/include"
  python3 scripts/ci/vulkan_def.py "$TC/vk/include" "$TC/vk/lib/vulkan-1.def"
  "$TC/$LLVM_MINGW/bin/llvm-dlltool" -m i386:x86-64 -d "$TC/vk/lib/vulkan-1.def" -l "$TC/vk/lib/libvulkan-1.dll.a"
fi

cat > "$TC/toolchain.cmake" <<TOOLCHAIN
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER $TC/$LLVM_MINGW/bin/x86_64-w64-mingw32-clang)
set(CMAKE_CXX_COMPILER $TC/$LLVM_MINGW/bin/x86_64-w64-mingw32-clang++)
set(CMAKE_RC_COMPILER $TC/$LLVM_MINGW/bin/x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH $TC/$LLVM_MINGW/x86_64-w64-mingw32 $TC/SDL3-$SDL3_VERSION/x86_64-w64-mingw32 $TC/vk)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
TOOLCHAIN

cmake -S recomp -B build/windows-ci -G Ninja -DCMAKE_TOOLCHAIN_FILE="$TC/toolchain.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF -DBUILD_LTO=OFF \
  -DSDL3_DIR="$TC/SDL3-$SDL3_VERSION/x86_64-w64-mingw32/lib/cmake/SDL3" \
  -DVulkan_INCLUDE_DIR="$TC/vk/include" -DVulkan_LIBRARY="$TC/vk/lib/libvulkan-1.dll.a"
grep -q "Vulkan backend enabled" build/windows-ci/CMakeFiles/CMakeConfigureLog.yaml 2>/dev/null || true
cmake --build build/windows-ci --parallel "$(nproc)" --target \
  kofxi_boot_check kofxi_devices dream_render_vk kofxi_system_menu_tests kofxi_portable_profile_tests \
  kofxi_devices_tests kofxi_state_hash_tests kofxi_determinism_probe
# Sonda de bit-exactitud (0.9.14): se corre en un Windows de verdad (job windows-sonda), con sus DLL al lado.
mkdir -p build/windows-ci/sonda
cp build/windows-ci/kofxi_determinism_probe.exe build/windows-ci/sonda/
cp "$TC/$LLVM_MINGW/x86_64-w64-mingw32/bin/libc++.dll" "$TC/$LLVM_MINGW/x86_64-w64-mingw32/bin/libunwind.dll" build/windows-ci/sonda/
echo "compilacion para Windows: ok"
