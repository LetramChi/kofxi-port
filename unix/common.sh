# Funciones compartidas por los scripts de macOS y Linux (preparar.sh, compilar.sh, jugar.sh,
# jugar_red.sh). Se carga con "source"; compatible con el bash 3.2 de macOS.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build/unix"
SRC="$ROOT/source"
BINARY="$ROOT/kofxi_boot"
OS="$(uname -s)"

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

# Comprueba lo necesario para compilar. En macOS ofrece instalarlo con Homebrew.
check_dependencies() {
    if [ "$OS" = Darwin ]; then
        xcrun --find clang++ >/dev/null 2>&1 ||
            die "Faltan las herramientas de Xcode. Ejecuta: xcode-select --install"
        command -v brew >/dev/null 2>&1 || die "Falta Homebrew (https://brew.sh)."
        local missing="" f
        for f in cmake ninja sdl3 vulkan-headers vulkan-loader molten-vk shaderc; do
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
        command -v curl-config >/dev/null 2>&1 || [ -f /usr/include/curl/curl.h ] || missing="$missing libcurl-dev"
        command -v clang++ >/dev/null 2>&1 || command -v g++ >/dev/null 2>&1 || missing="$missing compilador-C++20"
        find_python >/dev/null || missing="$missing python>=3.11"
        if [ -n "$missing" ]; then
            say "Faltan:$missing" >&2
            say "Ubuntu/Debian recientes: sudo apt install build-essential clang cmake ninja-build python3 libsdl3-dev libvulkan-dev glslc libcurl4-openssl-dev" >&2
            say "Arch: sudo pacman -S base-devel clang cmake ninja python sdl3 vulkan-headers vulkan-icd-loader shaderc curl" >&2
            say "Fedora: sudo dnf install clang cmake ninja-build python3 SDL3-devel vulkan-loader-devel vulkan-headers glslc libcurl-devel" >&2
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

# Compila solo el preparador de la ROM (kofxi_preparar, sin ventana ni juego): no necesita datos del juego.
build_preparer() {
    check_dependencies
    local python
    python="$(find_python)"
    mkdir -p "$BUILD"
    local -a options
    options=(-DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=OFF -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF
             "-DPython3_EXECUTABLE=$python")
    if [ "$OS" = Darwin ]; then
        options+=("-DCMAKE_PREFIX_PATH=$(brew --prefix)")
    elif command -v clang++ >/dev/null 2>&1; then
        options+=(-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++)
    fi
    say "Compilando el preparador de la ROM..."
    cmake -S "$SRC/recomp" -B "$BUILD/prep" -G Ninja "${options[@]}" > "$BUILD/prep.log" 2>&1 &&
        cmake --build "$BUILD/prep" --target kofxi_preparar >> "$BUILD/prep.log" 2>&1 ||
        { tail -30 "$BUILD/prep.log"; die "No se pudo compilar el preparador (ver $BUILD/prep.log)."; }
    PREPARER="$(find "$BUILD/prep" -type f -name kofxi_preparar -perm -u+x | head -1)"
    [ -n "$PREPARER" ] || die "No aparecio kofxi_preparar en $BUILD/prep."
}

# prepare_data [ROM]: escribe data/*.dec y config/extracted/kofxi_payload.bin desde tu kofxi.zip
# (o la carpeta con los chips), igual que el preparador del juego en Windows.
prepare_data() {
    local rom=""
    if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then
        rom="$1"
        [ -e "$rom" ] || die "No existe: $rom"
        rom="$(cd "$(dirname "$rom")" && pwd)/$(basename "$rom")"
    elif ! data_ready && [ ! -f "$ROOT/roms/kofxi.zip" ] && [ ! -f "$ROOT/kofxi.zip" ] &&
         [ ! -f "$ROOT/roms/ax3201p01.fmem1" ]; then
        rom="$(ask_rom)"
        [ -n "$rom" ] || die "Coloca kofxi.zip en la carpeta roms, o ejecuta: ./preparar.sh /ruta/a/kofxi.zip"
    fi
    build_preparer
    mkdir -p "$ROOT/config" "$ROOT/data"
    if [ -n "$rom" ]; then
        (cd "$ROOT" && "$PREPARER" "$rom") || die "Fallo la preparacion de la ROM."
    else
        (cd "$ROOT" && "$PREPARER") || die "Fallo la preparacion de la ROM."
    fi
    data_ready || die "La preparacion no dejo data/prepared.flag ni config/extracted/kofxi_payload.bin."
}

# Hace falta compilar si falta el ejecutable o si algún archivo de source/ es más nuevo que él.
build_needed() {
    [ ! -x "$BINARY" ] ||
        [ -n "$(find "$SRC/engine" "$SRC/recomp" "$SRC/third_party" -type f -newer "$BINARY" -print -quit 2>/dev/null)" ]
}

build_game() {
    data_ready || die "Primero prepara los datos: ./preparar.sh /ruta/a/kofxi.zip"
    check_dependencies
    local python jobs
    python="$(find_python)"
    mkdir -p "$BUILD" "$SRC/recomp/games/kofxi/extracted"
    cmp -s "$ROOT/config/extracted/kofxi_payload.bin" "$SRC/recomp/games/kofxi/extracted/kofxi_payload.bin" ||
        cp "$ROOT/config/extracted/kofxi_payload.bin" "$SRC/recomp/games/kofxi/extracted/kofxi_payload.bin"

    local -a options
    options=(-DCMAKE_BUILD_TYPE=Release -DDREAM_RENDERER=ON -DDREAM_DEV_INTERPRETER=ON
             -DDREAM_BUILD_TESTS=OFF -DDREAM_WERROR=OFF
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
    cmake -S "$SRC/recomp" -B "$BUILD/cmake" -G Ninja "${options[@]}" > "$BUILD/configure.log" 2>&1 ||
        { tail -30 "$BUILD/configure.log"; die "Falló la configuración (ver $BUILD/configure.log)."; }
    # Sin estas dos líneas CMake construiría un programa sin ventana o sin sonido.
    grep -q 'Vulkan backend enabled' "$BUILD/configure.log" &&
        grep -q 'SDL3 playback enabled' "$BUILD/configure.log" ||
        die "No se encontraron SDL3, Vulkan o glslc (ver $BUILD/configure.log)."
    say "Compilando (la primera vez tarda varios minutos)..."
    cmake --build "$BUILD/cmake" --target kofxi_boot --parallel "$jobs" || die "Falló la compilación."
    cp "$BUILD/cmake/games/kofxi/kofxi_boot" "$BINARY"
    touch "$BINARY"
    say "Listo: $BINARY"
}
