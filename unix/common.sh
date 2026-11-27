# Funciones compartidas por los scripts de macOS y Linux (preparar.sh, compilar.sh, jugar.sh,
# jugar_red.sh). Se carga con "source"; compatible con el bash 3.2 de macOS.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build/unix"
SOURCE_ZIP="$ROOT/sources/kofxi-port-source.zip"
PORT_PATCH="$ROOT/unix/port.patch"
BINARY="$ROOT/kofxi_boot"
OS="$(uname -s)"
# kofxi_boot.exe del kit para el que se hizo este port. En red, este build presenta la huella de ese
# archivo: solo vale si las fuentes de sources/ son las que generaron ese ejecutable.
WINDOWS_EXE_SHA256="d377e3b736ae944445cde7bd777b0c1a33bdaa338be5ec874a3fa3e2ca9037d8"

say() { printf '%s\n' "$*"; }
warn() { printf 'AVISO: %s\n' "$*" >&2; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

sha256_of() {
    if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$@"; else sha256sum "$@"; fi
}

find_python() {
    local p
    for p in python3 python3.15 python3.14 python3.13 python3.12 python3.11 \
             /opt/homebrew/bin/python3 /usr/local/bin/python3; do
        if command -v "$p" >/dev/null 2>&1 &&
           "$p" -c 'import sys; sys.exit(sys.version_info < (3, 11))' 2>/dev/null; then
            command -v "$p"
            return 0
        fi
    done
    return 1
}

find_gnu_patch() {
    local p
    for p in gpatch patch; do
        if command -v "$p" >/dev/null 2>&1 && "$p" --version 2>/dev/null | grep -q 'GNU patch'; then
            command -v "$p"
            return 0
        fi
    done
    return 1
}

# Comprueba lo necesario para compilar. En macOS ofrece instalarlo con Homebrew.
check_dependencies() {
    if [ "$OS" = Darwin ]; then
        xcrun --find clang++ >/dev/null 2>&1 ||
            die "Faltan las herramientas de Xcode. Ejecuta: xcode-select --install"
        command -v brew >/dev/null 2>&1 || die "Falta Homebrew (https://brew.sh)."
        local missing="" f
        for f in cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk shaderc gpatch; do
            brew list --versions "$f" >/dev/null 2>&1 || missing="$missing $f"
        done
        find_python >/dev/null || missing="$missing python"
        if [ -n "$missing" ]; then
            say "Faltan paquetes de Homebrew:$missing"
            [ -t 0 ] || die "Instálalos con: brew install$missing"
            local answer
            read -r -p "¿Instalarlos ahora? [s/N] " answer
            case "$answer" in
                s|S|si|sí|y|Y) brew install $missing ;;
                *) die "Instálalos con: brew install$missing" ;;
            esac
        fi
    else
        local missing="" t
        for t in cmake ninja glslc; do
            command -v "$t" >/dev/null 2>&1 || missing="$missing $t"
        done
        command -v clang++ >/dev/null 2>&1 || command -v g++ >/dev/null 2>&1 || missing="$missing compilador-C++20"
        find_gnu_patch >/dev/null || missing="$missing GNU-patch"
        find_python >/dev/null || missing="$missing python>=3.11"
        if [ -n "$missing" ]; then
            say "Faltan:$missing" >&2
            say "Ubuntu/Debian recientes: sudo apt install build-essential clang cmake ninja-build patch python3 libsdl3-dev libvulkan-dev glslc" >&2
            say "Arch: sudo pacman -S base-devel clang cmake ninja python sdl3 vulkan-headers vulkan-icd-loader shaderc" >&2
            say "Fedora: sudo dnf install clang cmake ninja-build patch python3 SDL3-devel vulkan-loader-devel vulkan-headers glslc" >&2
            exit 1
        fi
    fi
}

data_ready() {
    [ -f "$ROOT/data/prepared.flag" ] && [ -f "$ROOT/config/extracted/kofxi_payload.bin" ]
}

# Ventana para elegir la ROM, como la del preparador en Windows. Vacío si no hay o se cancela.
ask_rom() {
    if [ "$OS" = Darwin ]; then
        osascript -e 'POSIX path of (choose file with prompt "Selecciona kofxi.zip o el chip ax3201p01.fmem1")' 2>/dev/null || true
    elif command -v zenity >/dev/null 2>&1; then
        zenity --file-selection --title="Selecciona kofxi.zip o el chip ax3201p01.fmem1" 2>/dev/null || true
    fi
}

# prepare_data [ROM] [opciones de tools/prepare.py...]
prepare_data() {
    local python rom=""
    python="$(find_python)" || die "Hace falta Python 3.11 o posterior."
    if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then
        rom="$1"
        shift
        [ -e "$rom" ] || die "No existe: $rom"
    elif [ $# -eq 0 ] && ! data_ready && [ ! -f "$ROOT/roms/kofxi.zip" ] && [ ! -f "$ROOT/kofxi.zip" ] &&
         [ ! -f "$ROOT/roms/ax3201p01.fmem1" ]; then
        rom="$(ask_rom)"
        [ -n "$rom" ] || die "Coloca kofxi.zip en la carpeta roms, o ejecuta: ./preparar.sh /ruta/a/kofxi.zip"
    fi
    if [ -n "$rom" ]; then
        "$python" "$ROOT/tools/prepare.py" --roms "$rom" "$@"
    else
        "$python" "$ROOT/tools/prepare.py" "$@"
    fi
}

# Cambia cuando cambian las fuentes o el parche del port.
build_stamp() { sha256_of "$SOURCE_ZIP" "$PORT_PATCH" | awk '{print $1}'; }

build_needed() {
    [ ! -x "$BINARY" ] || [ ! -f "$BUILD/stamp" ] || [ "$(cat "$BUILD/stamp")" != "$(build_stamp)" ]
}

build_game() {
    data_ready || die "Primero prepara los datos: ./preparar.sh /ruta/a/kofxi.zip"
    check_dependencies
    local python patch_exe stamp src jobs
    python="$(find_python)"
    patch_exe="$(find_gnu_patch)" || die "Hace falta GNU patch."
    stamp="$(build_stamp)"
    src="$BUILD/src/kofxi-port"
    if [ ! -f "$BUILD/src/.stamp" ] || [ "$(cat "$BUILD/src/.stamp")" != "$stamp" ]; then
        say "Extrayendo las fuentes..."
        rm -rf "$BUILD/src" "$BUILD/cmake"
        mkdir -p "$BUILD/src"
        "$python" -I -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' \
            "$SOURCE_ZIP" "$BUILD/src"
        "$patch_exe" -d "$src" -p1 -s -i "$PORT_PATCH" || die "No se pudo aplicar unix/port.patch."
        printf '%s' "$stamp" > "$BUILD/src/.stamp"
    fi
    mkdir -p "$src/recomp/games/kofxi/extracted"
    cmp -s "$ROOT/config/extracted/kofxi_payload.bin" "$src/recomp/games/kofxi/extracted/kofxi_payload.bin" ||
        cp "$ROOT/config/extracted/kofxi_payload.bin" "$src/recomp/games/kofxi/extracted/kofxi_payload.bin"

    local -a options
    options=(-DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON
             -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF "-DPATCH_EXE=$patch_exe"
             "-DPython3_EXECUTABLE=$python")
    if [ "$OS" = Darwin ]; then
        options+=("-DCMAKE_PREFIX_PATH=$(brew --prefix)")
        jobs="$(sysctl -n hw.ncpu)"
    else
        if command -v clang++ >/dev/null 2>&1; then
            options+=(-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++)
        fi
        jobs="$(nproc)"
    fi
    say "Configurando..."
    cmake -S "$src/recomp" -B "$BUILD/cmake" -G Ninja "${options[@]}" > "$BUILD/configure.log" 2>&1 ||
        { tail -30 "$BUILD/configure.log"; die "Falló la configuración (ver $BUILD/configure.log)."; }
    # Sin estas dos líneas CMake construiría un programa sin ventana o sin sonido.
    grep -q 'Vulkan backend enabled' "$BUILD/configure.log" &&
        grep -q 'SDL3 playback enabled' "$BUILD/configure.log" ||
        die "No se encontraron SDL3, Vulkan o glslc (ver $BUILD/configure.log)."
    say "Compilando (la primera vez tarda varios minutos)..."
    cmake --build "$BUILD/cmake" --target kofxi_boot --parallel "$jobs" || die "Falló la compilación."
    cp "$BUILD/cmake/games/kofxi/kofxi_boot" "$BINARY"
    printf '%s' "$stamp" > "$BUILD/stamp"
    say "Listo: $BINARY"
}

# true si kofxi_boot.exe es el del kit para el que se hizo el port.
windows_exe_matches() {
    [ -f "$ROOT/kofxi_boot.exe" ] &&
        [ "$(sha256_of "$ROOT/kofxi_boot.exe" | awk '{print $1}')" = "$WINDOWS_EXE_SHA256" ]
}
