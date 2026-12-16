#!/usr/bin/env bash
# Linux x86-64 / Steam Deck: arma dist/KOFXI_<version>_Linux_x86_64.AppImage, listo para jugar.
#   source/scripts/empaquetar-appimage.sh [ruta/a/kofxi_payload.bin]
# Como el zip de Mac, el AppImage no lleva la ROM ni sus datos, pero kofxi_boot si lleva el codigo del juego
# traducido, igual que cualquier compilacion. Hace falta el kofxi_payload.bin de una preparacion (por defecto
# el de config/extracted). Se compila en una copia limpia del commit actual.
#
# Requisitos (Ubuntu 24.04): clang cmake ninja-build glslc python3 libvulkan-dev libcurl4-openssl-dev patchelf
# y, para SDL3, los -dev de wayland, xkbcommon, pulse, pipewire, asound, x11 (xext xrandr xcursor xi xss
# xfixes xtst), udev, dbus, ibus, decor, drm, gbm, usb. SDL3 se baja y compila aqui (release fijo).
# glibc: el AppImage pide la del sistema donde se compila (Ubuntu 24.04: 2.39, SteamOS 3.6 o posterior).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
PAYLOAD="${1:-$REPO/config/extracted/kofxi_payload.bin}"
[ -f "$PAYLOAD" ] || { echo "ERROR: falta $PAYLOAD (prepara los datos primero)" >&2; exit 1; }
[ "$(uname -m)" = x86_64 ] || { echo "ERROR: solo en Linux x86-64" >&2; exit 1; }
SDL3_VERSION=3.2.30
TOOLS="${KOFXI_APPIMAGE_TOOLS:-$HOME/.cache/kofxi-appimage}"
WORK=/tmp/kofxi-appimage
mkdir -p "$TOOLS"

# SDL3 propio: X11, Wayland, PipeWire, PulseAudio y ALSA se cargan al arrancar, segun lo que tenga el sistema.
if [ ! -f "$TOOLS/sdl3-$SDL3_VERSION/lib/libSDL3.so.0" ]; then
    curl -fsSL -o "$TOOLS/sdl3.tar.gz" \
        "https://github.com/libsdl-org/SDL/releases/download/release-$SDL3_VERSION/SDL3-$SDL3_VERSION.tar.gz"
    tar -xf "$TOOLS/sdl3.tar.gz" -C "$TOOLS"
    cmake -S "$TOOLS/SDL3-$SDL3_VERSION" -B "$TOOLS/sdl3-build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_COMPILER=clang -DCMAKE_INSTALL_PREFIX="$TOOLS/sdl3-$SDL3_VERSION" \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF > "$TOOLS/sdl3.log"
    ninja -C "$TOOLS/sdl3-build" install >> "$TOOLS/sdl3.log"
fi
SDL="$TOOLS/sdl3-$SDL3_VERSION"
if [ ! -x "$TOOLS/appimagetool" ]; then
    curl -fsSL -o "$TOOLS/appimagetool" \
        https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
    chmod +x "$TOOLS/appimagetool"
fi

rm -rf "$WORK"
mkdir -p "$WORK/src"
git -C "$REPO" archive HEAD | tar -x -C "$WORK/src"
mkdir -p "$WORK/src/source/recomp/games/kofxi/extracted"
cp "$PAYLOAD" "$WORK/src/source/recomp/games/kofxi/extracted/kofxi_payload.bin"
# libstdc++ y libgcc van dentro del ejecutable: los drivers de Vulkan del sistema usan la suya.
cmake -S "$WORK/src/source/recomp" -B "$WORK/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_PREFIX_PATH="$SDL" \
    "-DCMAKE_C_FLAGS=-ffile-prefix-map=$WORK/src=." "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$WORK/src=." \
    "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc" > "$WORK/configure.log"
grep -q 'Vulkan backend enabled' "$WORK/configure.log" && grep -q 'SDL3 playback enabled' "$WORK/configure.log" ||
    { echo "ERROR: sin Vulkan, SDL3 o glslc (ver $WORK/configure.log)" >&2; exit 1; }
ninja -C "$WORK/build" kofxi_boot kofxi_preparar

VERSION="$(sed -n 's/^set(KOFXI_VERSION "\([^"]*\)".*/\1/p' "$WORK/src/source/recomp/CMakeLists.txt")"
COMPAT="$(grep -rh 'define KOFXI_COMPAT_ID' "$WORK/build" --include=*.h | head -1 | cut -d'"' -f2)"
APP="$WORK/AppDir"
mkdir -p "$APP/usr/bin" "$APP/usr/lib" "$APP/usr/share/kofxi/config" "$APP/usr/share/kofxi/overlays" \
    "$APP/usr/share/kofxi/licenses"
cp "$WORK/build/games/kofxi/kofxi_boot" "$(find "$WORK/build" -type f -name kofxi_preparar -perm -u+x | head -1)" \
    "$APP/usr/bin/"
cp -L "$SDL/lib/libSDL3.so.0" "$APP/usr/lib/"
for bin in "$APP/usr/bin/kofxi_boot" "$APP/usr/bin/kofxi_preparar"; do
    patchelf --set-rpath '$ORIGIN/../lib' "$bin"
    # libcurl: Ubuntu versiona sus simbolos (CURL_OPENSSL_4) y otras distribuciones (SteamOS/Arch) no; sin la
    # version se usa la libcurl.so.4 de cualquier sistema.
    for sym in $(objdump -T "$bin" | awk '/CURL_OPENSSL/{print $NF}' | sort -u); do
        patchelf --clear-symbol-version "$sym" "$bin"
    done
done
strip "$APP/usr/bin/kofxi_preparar"
cp "$WORK/src/config/kofxi.toml" "$APP/usr/share/kofxi/config/"
cp "$WORK/src/overlays/kofxi.png" "$APP/usr/share/kofxi/overlays/"
cp "$WORK/src/licenses/"*.txt "$APP/usr/share/kofxi/licenses/"
rm "$APP/usr/share/kofxi/licenses/LLVM-MinGW.txt"
cp "$WORK/src/README.md" "$APP/usr/share/kofxi/"
mkdir -p "$APP/usr/share/kofxi/docs"
cp "$WORK/src/docs/MANUAL.md" "$APP/usr/share/kofxi/docs/"  # el README enlaza a docs/MANUAL.md
python3 - "$WORK/src/source/recomp/windows_ui/kofxi.ico" "$APP/kofxi.png" <<'ICONO'
import sys
from PIL import Image
im = Image.open(sys.argv[1]); im.size = max(im.info["sizes"]); im.load()
im.convert("RGBA").resize((256, 256)).save(sys.argv[2])
ICONO
cat > "$APP/kofxi.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=KOF XI
Comment=The King of Fighters XI (Atomiswave) PC port $VERSION
Exec=kofxi
Icon=kofxi
Categories=Game;
Terminal=false
DESKTOP
cat > "$APP/AppRun" <<'APPRUN'
#!/bin/bash
# KOF XI: la carpeta del juego es la del AppImage (roms, data, config, saves, replays, logs), como en Windows.
HERE="$(dirname "$(readlink -f "$0")")"
BASE="$(dirname "${APPIMAGE:-$HERE}")"
if ! mkdir -p "$BASE/config" 2>/dev/null || [ ! -w "$BASE" ]; then BASE="${XDG_DATA_HOME:-$HOME/.local/share}/kofxi"; fi
mkdir -p "$BASE/roms" "$BASE/config" "$BASE/overlays" "$BASE/logs" || exit 1
cd "$BASE" || exit 1
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export KOFXI_ROOT="$BASE"  # sin esto el juego usaria la carpeta del ejecutable, dentro del AppImage
LOG="$BASE/logs/appimage.log"
message() {
    printf '%s\n' "$1" | tee -a "$LOG" >&2
    if command -v kdialog >/dev/null 2>&1; then kdialog --title "KOF XI" --"${2:-sorry}" "$1" 2>/dev/null
    elif command -v zenity >/dev/null 2>&1; then zenity --"${3:-error}" --title="KOF XI" --text="$1" 2>/dev/null; fi
}
pick_rom() {
    if command -v kdialog >/dev/null 2>&1; then
        kdialog --title "Select kofxi.zip (Atomiswave set)" --getopenfilename "$HOME" "*.zip *.fmem1" 2>/dev/null
    elif command -v zenity >/dev/null 2>&1; then
        zenity --file-selection --title="Select kofxi.zip (Atomiswave set)" 2>/dev/null
    fi
}
# Lo que trae el AppImage y no esta en la carpeta (la primera vez, o si se borro).
[ -f config/kofxi.toml ] || cp "$HERE/usr/share/kofxi/config/kofxi.toml" config/
[ -f overlays/kofxi.png ] || cp "$HERE/usr/share/kofxi/overlays/kofxi.png" overlays/
[ -d licenses ] || cp -r "$HERE/usr/share/kofxi/licenses" .
cp "$HERE/usr/share/kofxi/README.md" . 2>/dev/null
mkdir -p docs && cp "$HERE/usr/share/kofxi/docs/MANUAL.md" docs/ 2>/dev/null
case "${1:-}" in
    --preparar|--prepare) shift; rm -f data/prepared.flag ;;
esac
if [ ! -f data/prepared.flag ] || [ ! -f config/extracted/kofxi_payload.bin ]; then
    rom=""
    if [ ! -f roms/kofxi.zip ] && [ ! -f kofxi.zip ] && [ ! -f roms/ax3201p01.fmem1 ]; then
        rom="$(pick_rom)"
        [ -n "$rom" ] || { message "Copy your kofxi.zip into $BASE/roms and open KOF XI again."; exit 1; }
    fi
    "$HERE/usr/bin/kofxi_preparar" ${rom:+"$rom"} >> "$LOG" 2>&1 ||
        { message "Could not prepare the game from that ROM (see $LOG)."; exit 1; }
fi
exec "$HERE/usr/bin/kofxi_boot" "$@"
APPRUN
chmod +x "$APP/AppRun"

mkdir -p "$REPO/dist"
OUT="$REPO/dist/KOFXI_${VERSION}_Linux_x86_64.AppImage"
rm -f "$OUT"
ARCH=x86_64 "$TOOLS/appimagetool" --appimage-extract-and-run --no-appstream "$APP" "$OUT"
(cd "$REPO/dist" && sha256sum "$(basename "$OUT")" > SHA256_Linux.txt)
echo "Listo: $OUT  (compatibilidad $COMPAT)"
