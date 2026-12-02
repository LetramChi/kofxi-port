#!/usr/bin/env bash
# Valida contra flycast los caminos de la BIOS que el boot normal no recorre:
# cables 1-3, "ID coincide", test de RAM, ERROR 00 y ERROR 01. Para cada uno
# captura la traza MMIO en flycast (con las inyecciones de tools/flycast) y la
# compara con la del C (trace_boot) en las mismas condiciones.
#
# Uso: scripts/bios/validate_paths.sh <build de decomp/bios> [--update-fixtures]
#   --update-fixtures  copia las capturas nuevas a decomp/bios/tests/fixtures/
#                      (los tests de ctest bios_path_* comparan contra ellas)
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BUILD=${1:?directorio de build de decomp/bios}
UPDATE=${2:-}
ROM="$ROOT/roms/bios0.ic23"
CART="$ROOT/decrypted/ax3201p01.fmem1.dec"
FIX="$ROOT/decomp/bios/tests/fixtures"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
capture() { python3 "$ROOT/scripts/capture_bios_mmio_trace.py" "$@" >/dev/null 2>&1; }
compare() { python3 "$ROOT/scripts/compare_bios_mmio_trace.py" "$@" | head -1; }
fail=0

# nombre | opciones de captura | opciones de trace_boot | opciones del comparador
scenario() {
    local name=$1 cap=$2 tb=$3 cmpopt=$4
    # shellcheck disable=SC2086
    capture $cap --raw "$T/$name.raw" --out "$T/$name.flycast.jsonl"
    # shellcheck disable=SC2086
    "$BUILD/trace_boot" "$ROM" "$CART" "$T/$name.c.jsonl" $tb >/dev/null
    printf '%-9s ' "$name"
    # shellcheck disable=SC2086
    if ! compare $cmpopt "$T/$name.flycast.jsonl" "$T/$name.c.jsonl"; then fail=1; fi
    if [ "$UPDATE" = "--update-fixtures" ]; then
        cp "$T/$name.flycast.jsonl" "$FIX/kofxi_boot_${name}_rle.jsonl"
    fi
}

for c in 1 2 3; do scenario "cable$c" "--cable $c" "--pdtra $c" ""; done

# "ID coincide": segundo arranque sobre el mismo directorio de datos (necesita
# el arreglo de nvmem2 del flycast parcheado).
capture --data-home "$T/idm" --raw "$T/idm1.raw" --out "$T/idm1.jsonl"
scenario idmatch "--data-home $T/idm" "--flash-id-match" ""

scenario ramtest "--env KOFXI_AW_NO_RAMTEST_SKIP=1 --timeout 900" "--coins 0xF,0xF" ""
scenario error00 "--env KOFXI_AW_NO_RAMTEST_SKIP=1 --env KOFXI_FAULT_SDRAM_ADDR=0x0C001000 --stop idle --idle-secs 10 --timeout 300" \
                 "--coins 0xF,0xF --ram-fault 0x0C001000" ""
# ERROR 01 no termina (bucle de parpadeo): se compara el prefijo capturado, con
# las esperas de vsync por número de flancos (su fase depende del tiempo).
scenario error01 "--env KOFXI_FAULT_CART_HEADER_XOR=0 --stop lines --max-lines 12000 --timeout 900" \
                 "--header-xor 0 --event-limit 3000000" "--vsync-edges --prefix"

exit $fail
