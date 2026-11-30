#!/usr/bin/env bash
# Package only the R01 fixtures (no 16 MiB keyframes) for upload.
#
#   bash scripts/kofxi/r01-pack-fixtures.sh
#
# Produces r01-fixtures-2026-11-10.tar.gz in the repo root with:
#   <site>/session.json
#   <site>/uni-probe/call-*.ram / .cpu.bin / .json
#   <site>/uni-probe/return-*.json
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

SRC="artifacts/r01-fixtures-2026-11-10"
OUT="r01-fixtures-2026-11-10.tar.gz"

if [ ! -d "$SRC" ]; then
  echo "Falta $SRC; corre primero scripts/kofxi/r01-mac-capture.sh" >&2
  exit 1
fi
if ! find "$SRC" -type f -path '*/uni-probe/call-*.ram' | grep -q .; then
  echo "No hay call-*.ram en $SRC; la captura no produjo fixtures" >&2
  exit 1
fi

LIST="$(mktemp)"
trap 'rm -f "$LIST"' EXIT
find "$SRC" -type f \( \
    -path '*/uni-probe/call-*' -o \
    -path '*/uni-probe/return-*' -o \
    -name session.json \) -print > "$LIST"

rm -f "$OUT"
tar -czf "$OUT" -T "$LIST"

echo "LISTO: $ROOT/$OUT"
echo "Tamaño: $(du -h "$OUT" | awk '{print $1}')"
echo "Sube ese archivo."
