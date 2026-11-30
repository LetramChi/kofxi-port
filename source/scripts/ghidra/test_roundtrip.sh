#!/usr/bin/env bash
# Prueba el ciclo export -> import en proyecto nuevo -> export. Debe dar idéntico.
# Uso: scripts/ghidra/test_roundtrip.sh <bios|kofxi> [proyecto.gpr] [--seed]
#   --seed: parte de un proyecto nuevo con anotaciones sintéticas de cada clase
#           (tipos, firmas, locals, labels, datos, comentarios) en vez del real.
set -euo pipefail
TARGET=${1:?target}
PROJ=${2:-$HOME/kofxi_atomis.gpr}
SEED=${3:-}
PY=${PYGHIDRA_PY:-$HOME/.config/ghidra/ghidra_12.1.2_PUBLIC/venv/bin/python}
HERE=$(cd "$(dirname "$0")" && pwd)
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

if [ "$SEED" = "--seed" ]; then
  "$PY" "$HERE/export_annotations.py" "$TARGET" --project "$PROJ" --out "$T/base"
  "$PY" "$HERE/import_annotations.py" "$TARGET" --json "$T/base/ghidra_symbols.json" --project "$T/seed/seed.gpr" --create
  "$PY" "$HERE/_seed_test_annotations.py" "$TARGET" "$T/seed/seed.gpr"
  PROJ="$T/seed/seed.gpr"
  SNAP=--no-snapshot
fi

"$PY" "$HERE/export_annotations.py" "$TARGET" --project "$PROJ" ${SNAP:-} --out "$T/A"
"$PY" "$HERE/import_annotations.py" "$TARGET" --json "$T/A/ghidra_symbols.json" --project "$T/proj/rt.gpr" --create
"$PY" "$HERE/export_annotations.py" "$TARGET" --project "$T/proj/rt.gpr" --no-snapshot --out "$T/B"
[ -n "${KEEP:-}" ] && cp -r "$T/A" "$KEEP"
diff -r "$T/A" "$T/B" && echo "OK: roundtrip $TARGET idéntico"
