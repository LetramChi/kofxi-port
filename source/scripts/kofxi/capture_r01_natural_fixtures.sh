#!/usr/bin/env bash
# Capture the four natural-entry RAM+Ctx fixtures for the R01 resource callsites.
#
# Run this in the repo that holds the recording build (the binary that made
# artifacts/arcade-runs/r01-manual-20261109-02, SHA-256 26b3ca...).
# It does not work with a different build: the replay is state-dependent.
#
#   bash scripts/kofxi/capture_r01_natural_fixtures.sh
#
# Optional environment:
#   BINARY=/path/to/kofxi_boot   binary to replay (default: repo build)
#   ALLOW_MISMATCH=1             pass --allow-binary-mismatch (candidate build)
#   OUT=artifacts/r01-fixtures-2026-11-10
#   MAX_FRAMES=12000             shorter diagnostic (default 24000)
#   SITE=a23fe                   run only one callsite (quick binary test)
#   REPLAY=artifacts/arcade-runs/r01-manual-20261109-02
#   UNI=rom_samples/personajes/0004_0000.UNI
#
# Output: $OUT/<site>/uni-probe/
#   call-<target>-<caller>-0.ram     16 MiB guest RAM at the callee entry
#   call-<target>-<caller>-0.cpu.bin dream::sh4::Ctx at the callee entry
#   call-<target>-<caller>-0.json    registers/metadata
#   return-<target>-<caller>-0.json  guard values captured on return
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

REPLAY="${REPLAY:-artifacts/arcade-runs/r01-manual-20261109-02}"
OUT="${OUT:-artifacts/r01-fixtures-2026-11-10}"
UNI="${UNI:-rom_samples/personajes/0004_0000.UNI}"
MAX_FRAMES="${MAX_FRAMES:-24000}"
UNI_LAST="${UNI_LAST:-$((MAX_FRAMES - 1))}"
SITE="${SITE:-}"
BINARY="${BINARY:-}"
ALLOW_MISMATCH="${ALLOW_MISMATCH:-0}"

# site target caller
SITES=(
  "a23fe 8c0c6338 0x8c0a23fe"
  "a24c8 8c0c6338 0x8c0a24c8"
  "a24f8 8c0c6338 0x8c0a24f8"
  "a24ee 8c0a377a 0x8c0a24ee"
)

fail=0
for row in "${SITES[@]}"; do
  read -r site target caller <<<"$row"
  if [ -n "$SITE" ] && [ "$site" != "$SITE" ]; then
    continue
  fi
  echo "== $site: $caller -> $target"
  ARGS=(python3 scripts/run_recomp_arcade.py --replay "$REPLAY" --out "$OUT/$site")
  if [ -n "$BINARY" ]; then
    ARGS+=(--binary "$BINARY")
  fi
  if [ "$ALLOW_MISMATCH" = "1" ]; then
    ARGS+=(--allow-binary-mismatch)
  fi
  ARGS+=(--headless --no-audio --keyframe-every 0 --max-frames "$MAX_FRAMES"
         --uni-probe "$UNI" --uni-calls-only --uni-first 0 --uni-last "$UNI_LAST")
  rm -rf "$OUT/$site"
  KOFXI_UNI_TRACE_CALLS="$target" \
  KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT=1 \
  KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER="$caller" \
  KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT=1 \
  KOFXI_UNI_TRACE_CALL_RETURN_CALLER="$caller" \
  KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY=1 \
  KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR=0x8C00EE00 \
  "${ARGS[@]}"
  if find "$OUT/$site/uni-probe" -maxdepth 1 -name 'call-*.ram' | grep -q .; then
    echo "   OK: snapshot de entrada capturado"
  else
    echo "   SIN SNAPSHOT: este binario no alcanzo el callsite"
    fail=1
  fi
done

if [ "$fail" -ne 0 ]; then
  echo
  echo "Algun sitio no produjo snapshot. Prueba otro binario o una grabacion nueva." >&2
  exit 1
fi

echo
echo "Fixtures listos en $OUT/<site>/uni-probe/"
echo "Copia esos call-*.ram/.cpu.bin/.json y return-*.json junto con session.json."
