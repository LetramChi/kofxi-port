#!/usr/bin/env bash
# One-command R01 capture for the Mac: finds a build that reproduces the
# 2026-11-09 manual recording, then captures the four RAM+Ctx fixtures.
#
#   cd ~/Documents/kof11/kofxi_aw_modding
#   git pull
#   bash scripts/kofxi/r01-mac-capture.sh
#
# It tests one callsite with each build first (12k frames), picks the first
# build that produces a call snapshot, and then runs the full capture.
# The fixtures are written to artifacts/r01-fixtures-2026-11-10/.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

RECORDING="artifacts/arcade-runs/r01-manual-20261109-02"
UNI="rom_samples/personajes/0004_0000.UNI"
FULL_OUT="artifacts/r01-fixtures-2026-11-10"
CAPTURE="scripts/kofxi/capture_r01_natural_fixtures.sh"

if [ ! -f "$RECORDING/inputs.csv" ]; then
  echo "Falta $RECORDING/inputs.csv" >&2
  echo "La grabación del 9-nov debe estar en $RECORDING" >&2
  exit 1
fi
if [ ! -f "$UNI" ]; then
  echo "Falta $UNI" >&2
  exit 1
fi
if [ ! -f "$CAPTURE" ]; then
  echo "Falta $CAPTURE; haz git pull primero" >&2
  exit 1
fi

CANDIDATES="build/recomp-macos/games/kofxi/kofxi_boot
build/recomp/games/kofxi/kofxi_boot
build/recomp-vk/games/kofxi/kofxi_boot
build/recomp-debug/games/kofxi/kofxi_boot
build/recomp-clang/games/kofxi/kofxi_boot"

winner=""
for b in $CANDIDATES; do
  if [ ! -f "$b" ]; then
    continue
  fi
  name=$(echo "$b" | tr '/' '_')
  out="/tmp/r01-test-$name"
  echo
  echo "== Probando $b"
  if BINARY="$b" ALLOW_MISMATCH=1 SITE=a23fe MAX_FRAMES=12000 OUT="$out" \
       bash "$CAPTURE"; then
    winner="$b"
    echo "   -> OK"
    break
  else
    echo "   -> no alcanzó el callsite"
  fi
done

if [ -z "$winner" ]; then
  echo
  echo "Ninguno de los binarios del Mac reproduce la grabación del 9-nov."
  echo "Siguiente paso: grabar una sesión nueva con el binario actual."
  echo
  echo "  python3 scripts/run_recomp_arcade.py --record \\"
  echo "    --out artifacts/arcade-runs/r01-manual-2026-11-10 \\"
  echo "    --seed 1 --max-frames 24000 --audio"
  echo
  echo "Luego sube inputs.csv, session.json y los dos flash-initial.bin."
  exit 1
fi

echo
echo "Binario elegido: $winner"
echo "Corriendo la captura completa de los cuatro callsites..."
BINARY="$winner" ALLOW_MISMATCH=1 OUT="$FULL_OUT" bash "$CAPTURE"

echo
echo "LISTO. Sube esta carpeta:"
echo "  $ROOT/$FULL_OUT"
echo "O comprímela con:"
echo "  tar -czf r01-fixtures-2026-11-10.tar.gz $FULL_OUT"
