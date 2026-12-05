#!/usr/bin/env bash
# GitHub Actions (Windows, Git Bash): arma dist/kit con las fuentes y todas las herramientas.
# No usa ni incluye datos del juego.
set -euo pipefail
cd "$(dirname "$0")/../../.."
KIT="$PWD/dist/kit"; DL="$PWD/dist/dl"; T="$KIT/tools"
rm -rf dist; mkdir -p "$T/ninja" "$T/glslc" "$T/vk/lib" "$DL" "$KIT/roms"
get() { curl -fsSL --retry 3 -o "$DL/$2" "$1"; }
LLVM=llvm-mingw-20250826-ucrt-x86_64
get "https://github.com/mstorsjo/llvm-mingw/releases/download/20250826/$LLVM.zip" llvm.zip
get "https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-windows-x86_64.zip" cmake.zip
get "https://github.com/ninja-build/ninja/releases/download/v1.12.1/ninja-win.zip" ninja.zip
get "https://www.nuget.org/api/v2/package/python/3.12.8" python.zip
get "https://github.com/libsdl-org/SDL/releases/download/release-3.2.30/SDL3-devel-3.2.30-mingw.tar.gz" sdl.tar.gz
get "https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.3.275.tar.gz" vk.tar.gz
for z in llvm cmake ninja python; do 7z x -y -o"$DL/$z" "$DL/$z.zip" >/dev/null; done
tar -xzf "$DL/sdl.tar.gz" -C "$DL"; tar -xzf "$DL/vk.tar.gz" -C "$DL"
mv "$DL/llvm/$LLVM" "$T/llvm-mingw"
rm -rf "$T/llvm-mingw/"{aarch64,armv7,i686,arm64ec}-w64-mingw32 "$T/llvm-mingw/python"
mv "$DL/cmake/"cmake-* "$T/cmake"
cp "$DL/ninja/ninja.exe" "$T/ninja/"
mv "$DL/python/tools" "$T/python"
mv "$DL/SDL3-3.2.30" "$T/SDL3"
cp -r "$DL/Vulkan-Headers-1.3.275/include" "$T/vk/include"
python source/scripts/ci/vulkan_def.py "$T/vk/include" "$T/vk/lib/vulkan-1.def"
"$T/llvm-mingw/bin/llvm-dlltool.exe" -m i386:x86-64 -d "$T/vk/lib/vulkan-1.def" -l "$T/vk/lib/libvulkan-1.dll.a"
cp "$VULKAN_SDK/Bin/glslc.exe" "$T/glslc/"

# Solo archivos versionados: el payload de una ROM nunca puede colarse.
git ls-files -z source ':!source/docs' ':!source/server' | xargs -0 -I{} cp --parents {} "$KIT/"
mkdir -p "$KIT/config" "$KIT/overlays" "$KIT/diagnostics"
cp config/kofxi.toml "$KIT/config/"
cp overlays/kofxi.png "$KIT/overlays/"
cp -r licenses README.md "$KIT/"
P=source/packaging
cp $P/compilar/{Preparar.cmd,Preparar.ps1,LEEME.txt} $P/windows/{jugar_red.ps1,Verificar_Repeticiones.cmd,Registrar_Cuadros.cmd} "$KIT/"
cp $P/windows/diagnostics/repetir_sesion.ps1 "$KIT/diagnostics/"
cp "$T/SDL3/x86_64-w64-mingw32/bin/SDL3.dll" "$T/llvm-mingw/x86_64-w64-mingw32/bin/"{libc++,libunwind}.dll "$KIT/"

# El preparador de la ROM va ya compilado.
export PATH="$T/llvm-mingw/bin:$PATH"
cmake -S source/recomp -B dist/prep -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=x86_64-w64-mingw32-clang -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++ \
  -DDREAM_RENDERER=OFF -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF
cmake --build dist/prep --target kofxi_preparar
cp "$(find dist/prep -name kofxi_preparar.exe | head -1)" "$KIT/"
VERSION=$(sed -n 's/^set(KOFXI_VERSION "\([^"]*\)".*/\1/p' source/recomp/CMakeLists.txt)
python source/recomp/cmake_compat_id.py source dist/compat.h "$VERSION"
sed -n 's/.*KOFXI_COMPAT_ID "\(.*\)"/\1/p' dist/compat.h > "$KIT/VERSION.txt"
