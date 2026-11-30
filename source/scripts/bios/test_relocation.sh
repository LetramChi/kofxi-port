#!/usr/bin/env bash
# Prueba que bootrom.s es relocalizable: inserta 16 bytes al final del bootrom
# (todos los datos de la ROM se corren +0x10), arranca esa BIOS en flycast y
# compara la traza MMIO con la del boot original. Si algún puntero a datos
# hubiera quedado como número fijo, la traza diverge.
#
# Para no mover los sectores de flash (0x10000, 0x18000, 0x1C000 son
# direcciones físicas), se quitan los últimos 16 bytes de rom_unknown_a6cc,
# que el boot normal no lee.
#
# No toca ~/Documents/Flycast CDI ni los saves: arma un awbios.zip propio y
# capture_bios_mmio_trace.py lo pone en un directorio de datos temporal de
# flycast (ver --bios-zip ahí).
#
# Uso: scripts/bios/test_relocation.sh [ruta a kofxi.zip]
#      NEGATIVE=1 scripts/bios/test_relocation.sh   # control negativo: deja
#        fijo (0x00000A10) el puntero a la tabla 1 de registros; la traza
#        TIENE que divergir (prueba que flycast usa la BIOS construida).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
GAME=${1:-"$HOME/Documents/Flycast CDI/kofxi.zip"}
ORIG_BIOSZIP="$(dirname "$GAME")/awbios.zip"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

ASM="$ROOT/decomp/bios/asm"
mkdir -p "$T/asm"
cp "$ASM/bootrom.ld" "$ASM/Makefile" "$T/asm/"
python3 - "$ASM/bootrom.s" "$T/asm/bootrom.s" "${NEGATIVE:-0}" <<'EOF'
import re, sys
src = open(sys.argv[1]).read()
if sys.argv[3] == "1":
    ref = ".long g_reg_tbl1_count_and_ptrs"
    assert src.count(ref) == 1
    src = src.replace(ref, ".long 0x00000A10")
# 16 bytes nuevos justo antes de los datos (fin del bootrom)
marker = "\t.global rom_sysx_table\n"
assert src.count(marker) == 1
src = src.replace(marker, "\t.skip 16, 0x09\t/* relocation test */\n" + marker)
# compensar al final de rom_unknown_a6cc para no mover la flash
m = re.search(r'(rom_unknown_a6cc:.*\n\t\.incbin "baserom\.bin", 0x([0-9A-F]+), 0x([0-9A-F]+))', src)
start, length = int(m.group(2), 16), int(m.group(3), 16)
src = src.replace(m.group(1), m.group(1).rsplit(",", 1)[0] + f", 0x{length - 16:X}")
open(sys.argv[2], "w").write(src)
EOF
make -s -C "$T/asm" BASEROM="$ROOT/roms/bios0.ic23"
if make -s -C "$T/asm" BASEROM="$ROOT/roms/bios0.ic23" check >/dev/null 2>&1; then
    echo "ERROR: la variante desplazada salió idéntica a la original"; exit 1
fi

mkdir -p "$T/game"
# kofxi.zip trae la BIOS original adentro y flycast la busca por CRC primero en
# el zip del juego: se usa una copia del juego sin los archivos de BIOS.
cp "$GAME" "$T/game/kofxi.zip"
zip -q -d "$T/game/kofxi.zip" bios0.ic23 bios1.ic23 fpr-24363.ic48
(cd "$T" && unzip -q "$ORIG_BIOSZIP" -d bios && cp asm/build/bios0.ic23 bios/bios0.ic23 \
    && cd bios && zip -q "$T/game/awbios.zip" bios0.ic23 bios1.ic23 fpr-24363.ic48)

set +e
python3 "$ROOT/scripts/capture_bios_mmio_trace.py" --rom "$T/game/kofxi.zip" --bios-zip "$T/game/awbios.zip" \
    --raw "$T/raw.jsonl" --out "$T/rle.jsonl"
capture=$?
if [ $capture -ne 0 ]; then
    [ "${NEGATIVE:-0}" = "1" ] || { echo "FALLO: la captura no terminó"; exit 1; }
    # control negativo: el boot roto puede tumbar flycast; se compara lo capturado
    echo "(la BIOS rota no llegó al salto al juego; se compara la traza parcial)"
    python3 "$ROOT/scripts/normalize_bios_mmio_trace.py" "$T/raw.jsonl" "$T/rle.jsonl" >/dev/null
fi
python3 "$ROOT/scripts/compare_bios_mmio_trace.py" \
    "$ROOT/decomp/bios/tests/fixtures/kofxi_boot_mmio_rle.jsonl" "$T/rle.jsonl"
status=$?
set -e
if [ "${NEGATIVE:-0}" = "1" ]; then
    if [ $status -eq 0 ]; then echo "FALLO: el control negativo no divergió"; exit 1; fi
    echo "OK: el control negativo diverge (flycast usa la BIOS construida)"; exit 0
fi
exit $status
