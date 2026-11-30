#!/usr/bin/env bash
# ¿flycast conserva la SRAM (saves) de un juego Atomiswave entre arranques?
# Ver docs/decomp/bios/flycast_save_reset.md. Tres escenarios, todos en
# directorios de datos temporales (no toca ~/.local/share/flycast):
#
#   A. dos arranques en frío seguidos en el mismo directorio de datos: el
#      segundo ya tiene <juego>.nvmem2 con el ID del cart guardado por el primero
#   B. control positivo: BIOS cuya flash en 0x18000 ya trae el ID del cart,
#      arrancando con un save desbloqueado
#   C. uso normal: kofxi.zip tal cual, save desbloqueado y dos arranques en frío
#
# Camino de la BIOS medido por la traza MMIO hasta el salto al juego:
# 1072 transiciones = camino NOTICE (borra la SRAM); 712 = ID coincide.
#
# Uso: scripts/bios/test_save_persistence.sh [ruta a kofxi.zip]
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
GAME=${1:-"$HOME/Documents/Flycast CDI/kofxi.zip"}
SAVE="$ROOT/rom_samples/saves/kofxi.zip.nvmem.unlocked.spanish"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
capture() { python3 "$ROOT/scripts/capture_bios_mmio_trace.py" "$@" >/dev/null 2>&1; }
transitions() { echo $(( $(wc -l < "$1") - 1 )); }
sram_diff() {
    python3 -c "import sys;a=open(sys.argv[1],'rb').read();b=open(sys.argv[2],'rb').read();print(sum(x!=y for x,y in zip(a,b)))" "$1" "$2"
}

echo "== A: dos arranques en frío con el mismo directorio de datos"
for run in 1 2; do
    capture --data-home "$T/a" --raw "$T/a$run.raw" --out "$T/a$run.rle"
    echo "   arranque $run: $(transitions "$T/a$run.rle") transiciones;" \
         "ID guardado en nvmem2: $(python3 -c "import sys;print(open(sys.argv[1],'rb').read()[0x8000:0x800C])" "$T/a/flycast/kofxi.zip.nvmem2")"
done

echo "== B: BIOS con el ID del cart ya escrito en 0x18000 + save desbloqueado"
mkdir -p "$T/b/bios" "$T/b/xdg/flycast"
python3 - "$ROOT" "$T/b/bios/bios0.ic23" <<'EOF'
import sys
root, out = sys.argv[1], sys.argv[2]
bios = bytearray(open(f"{root}/roms/bios0.ic23", "rb").read())
header = open(f"{root}/decrypted/ax3201p01.fmem1.dec", "rb").read(0x100)
bios[0x18000:0x18040] = header[0x10:0x50]   # lo mismo que graba el camino NOTICE
open(out, "wb").write(bios)
EOF
(cd "$T/b/bios" && zip -q ../awbios.zip bios0.ic23)
cp "$GAME" "$T/b/kofxi.zip"                       # el zip del juego trae la BIOS:
zip -q -d "$T/b/kofxi.zip" bios0.ic23 bios1.ic23 fpr-24363.ic48   # se quita
cp "$SAVE" "$T/b/xdg/flycast/kofxi.zip.nvmem"
capture --rom "$T/b/kofxi.zip" --bios-zip "$T/b/awbios.zip" --data-home "$T/b/xdg" \
        --raw "$T/b.raw" --out "$T/b.rle"
echo "   $(transitions "$T/b.rle") transiciones; bytes de la SRAM distintos del save:" \
     "$(sram_diff "$T/b/xdg/flycast/kofxi.zip.nvmem" "$SAVE")"
echo "== C: uso normal (kofxi.zip con la BIOS adentro): save desbloqueado + 2 arranques"
capture --data-home "$T/c" --raw "$T/c0.raw" --out "$T/c0.rle"      # deja nvmem2 con el ID
cp "$SAVE" "$T/c/flycast/kofxi.zip.nvmem"
for run in 1 2; do
    capture --data-home "$T/c" --raw "$T/c$run.raw" --out "$T/c$run.rle"
    echo "   arranque $run: $(transitions "$T/c$run.rle") transiciones; bytes de la SRAM" \
         "distintos del save: $(sram_diff "$T/c/flycast/kofxi.zip.nvmem" "$SAVE")"
done
echo "Esperado: B = 712 y 0 (save conservado)."
echo "          A con flycast sin parche = 1072 y 1072 (NOTICE siempre, el save se borra);"
echo "          A con tools/flycast/kofxi-debug.patch (reloadAWBiosFlash) = 1072 y 712."
echo "          C sin parche = 1072 y SRAM reseteada; con parche = 712 y 0, 712 y 0."
