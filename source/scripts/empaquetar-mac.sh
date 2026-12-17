#!/usr/bin/env bash
# macOS (Apple Silicon): arma dist/KOFXI_<version>_macOS_arm64.zip, listo para jugar sin Homebrew ni Xcode.
# Se ejecuta en un Mac con los datos ya preparados (./preparar.sh). El zip no lleva la ROM ni sus datos,
# pero kofxi_boot si lleva el codigo del juego traducido, igual que cualquier compilacion.
source "$(dirname "$0")/../../unix/common.sh"
[ "$OS" = Darwin ] && [ "$(uname -m)" = arm64 ] || die "Solo para Mac con Apple Silicon."

# Se compila una copia limpia del commit actual en una ruta neutra: el binario no lleva rutas de esta
# maquina ni cambios sin commit.
REPO="$ROOT"
data_ready || die "Primero prepara los datos: ./preparar.sh /ruta/a/kofxi.zip"
WORK=/private/tmp/kofxi-paquete
rm -rf "$WORK"
mkdir -p "$WORK/data" "$WORK/config/extracted"
git -C "$REPO" archive HEAD | tar -x -C "$WORK"
cp "$REPO/data/prepared.flag" "$WORK/data/"
cp "$REPO/config/extracted/kofxi_payload.bin" "$WORK/config/extracted/"
source "$WORK/unix/common.sh"  # ROOT, SRC y BUILD pasan a ser los de la copia
export CFLAGS="-ffile-prefix-map=$WORK=." CXXFLAGS="-ffile-prefix-map=$WORK=."
export LDFLAGS="-Wl,-headerpad_max_install_names"  # sitio para cambiar las rutas de las librerias
build_game
build_preparer

VERSION="$(sed -n 's/^set(KOFXI_VERSION "\([^"]*\)".*/\1/p' "$SRC/recomp/CMakeLists.txt")"
COMPAT="$(grep -rh 'define KOFXI_COMPAT_ID' "$BUILD/cmake" | head -1 | cut -d'"' -f2)"
NAME="KOFXI_${VERSION}_macOS_arm64"
OUT="$REPO/dist"
KIT="$OUT/$NAME"
rm -rf "$KIT" "$OUT/$NAME.zip"
mkdir -p "$KIT/lib" "$KIT/config" "$KIT/overlays" "$KIT/licenses" "$KIT/roms"

cp "$BINARY" "$PREPARER" "$KIT/"
SDL="$(brew --prefix sdl3)"
LOADER="$(brew --prefix vulkan-loader)"
MVK="$(brew --prefix molten-vk)"
cp "$SDL/lib/libSDL3.0.dylib" "$LOADER/lib/libvulkan.1.dylib" "$MVK/lib/libMoltenVK.dylib" "$KIT/lib/"
chmod u+w "$KIT/lib/"*.dylib
# El cargador de Vulkan busca aqui, junto al ejecutable, que driver usar: asi kofxi_boot tambien arranca
# si se abre sin el lanzador.
mkdir -p "$KIT/vulkan/icd.d"
printf '%s\n' '{ "file_format_version": "1.0.0", "ICD": { "library_path": "../../lib/libMoltenVK.dylib",' \
    '  "api_version": "1.4.0", "is_portability_driver": true } }' > "$KIT/vulkan/icd.d/MoltenVK_icd.json"

# Las librerias se buscan junto al juego, no en Homebrew.
for lib in libSDL3.0.dylib libvulkan.1.dylib libMoltenVK.dylib; do
    install_name_tool -id "@loader_path/$lib" "$KIT/lib/$lib" 2>/dev/null
done
for bin in kofxi_boot kofxi_preparar; do
    otool -L "$KIT/$bin" | awk '/\/(opt\/homebrew|usr\/local)\//{print $1}' | while read -r dep; do
        install_name_tool -change "$dep" "@executable_path/lib/$(basename "$dep")" "$KIT/$bin" 2>/dev/null
    done
    otool -l "$KIT/$bin" | awk '/LC_RPATH/{r=1} r && $1=="path"{print $2; r=0}' | while read -r rpath; do
        install_name_tool -delete_rpath "$rpath" "$KIT/$bin" 2>/dev/null
    done
done
# Cambiar un binario invalida su firma: se vuelve a firmar (firma local, sin cuenta de Apple).
codesign --force --sign - "$KIT/lib/"*.dylib "$KIT/kofxi_boot" "$KIT/kofxi_preparar"

# De la copia limpia: la configuracion local (nombre, controles) no se cuela.
cp "$ROOT/config/kofxi.toml" "$KIT/config/"
cp "$ROOT/overlays/kofxi.png" "$KIT/overlays/"
cp "$ROOT/licenses/"*.txt "$ROOT/README.md" "$KIT/licenses/"
mv "$KIT/licenses/README.md" "$KIT/"
mkdir -p "$KIT/docs" && cp "$ROOT/docs/MANUAL.md" "$KIT/docs/"  # el README enlaza a docs/MANUAL.md
rm "$KIT/licenses/LLVM-MinGW.txt"  # solo aplica al kit de Windows
cp "$LOADER/LICENSE.txt" "$KIT/licenses/Vulkan-Loader.txt"
cp "$MVK/LICENSE" "$KIT/licenses/MoltenVK.txt"

cat > "$KIT/KOF_XI.command" <<'LANZADOR'
#!/bin/bash
# Doble clic para jugar. La primera vez prepara los datos desde tu kofxi.zip.
cd "$(dirname "$0")" || exit 1
xattr -dr com.apple.quarantine . 2>/dev/null
export SDL_VULKAN_LIBRARY="$PWD/lib/libvulkan.1.dylib"
export VK_DRIVER_FILES="$PWD/vulkan/icd.d/MoltenVK_icd.json"
export VK_ICD_FILENAMES="$VK_DRIVER_FILES"
fail() { echo "$1"; [ -t 0 ] && read -r -p "Press Enter to close."; exit 1; }
if [ ! -f data/prepared.flag ]; then
    rom=""
    if [ ! -f roms/kofxi.zip ] && [ ! -f kofxi.zip ]; then
        rom="$(osascript -e 'POSIX path of (choose file with prompt "Select your kofxi.zip (Atomiswave set)")' 2>/dev/null)"
        [ -n "$rom" ] || fail "Copy your kofxi.zip into the roms folder and open KOF_XI.command again."
    fi
    ./kofxi_preparar ${rom:+"$rom"} || fail "Could not prepare the game from that ROM."
fi
./kofxi_boot "$@" || fail "The game closed with an error. Use F1 > System > Copy Report next time, or send logs/startup.log and logs/crash.txt."
LANZADOR
chmod +x "$KIT/KOF_XI.command"

cat > "$KIT/README_MAC.txt" <<README
KOF XI $VERSION for Mac (Apple Silicon, macOS $(otool -l "$KIT/kofxi_boot" | awk '$1=="minos"{print $2; exit}') or later)
Netplay compatibility version: $COMPAT

1. Unzip the folder, for example into Documents.
2. Copy your kofxi.zip into the roms folder (or choose it when asked).
3. Double-click KOF_XI.command.

The first time, macOS blocks it because it is not signed with an Apple account:
System Settings > Privacy & Security > "Open Anyway", then open KOF_XI.command again.
The launcher then allows the rest of the folder. If macOS still blocks other files (for
example the libraries in lib), open Terminal, type
    xattr -dr com.apple.quarantine
followed by a space, drag the game folder into the window and press Enter. Only do this with a
zip downloaded from the project's releases.

UPDATE GAME does not work on a Mac: to update, download the new zip and copy your folders
roms, data, config, saves and replays into it.

If the game closes by itself, send logs/startup.log and logs/crash.txt (or use F1 > System >
Copy Report). The full manual is docs/MANUAL.md.
README

(cd "$OUT" && ditto -c -k --norsrc --keepParent "$NAME" "$NAME.zip")
# Archivo aparte: el actualizador de Windows toma el primer hash de SHA256.txt.
(cd "$OUT" && shasum -a 256 "$NAME.zip" > SHA256_macOS.txt)
rm -rf "$WORK"
say "Listo: $OUT/$NAME.zip  (compatibilidad $COMPAT)"
