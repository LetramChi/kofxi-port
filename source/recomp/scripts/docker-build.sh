#!/usr/bin/env bash
# Build kofxi_boot headless in the reproducible Debian container.
#
#   recomp/scripts/docker-build.sh
#
# Requires Docker + Docker Compose, the decrypted ROM set in ./decrypted and
# the third_party/dream-recomp submodule initialized. The image is built from
# recomp/docker/Dockerfile; it does not depend on any image from another repo.
# Output: build/recomp-docker/games/kofxi/kofxi_boot (Linux x86-64).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"

if [ ! -f third_party/dream-recomp/CMakeLists.txt ]; then
  echo "falta el submódulo: git submodule update --init --recursive" >&2
  exit 1
fi

COMPOSE=(docker compose -f recomp/docker/compose.yaml)
"${COMPOSE[@]}" build
"${COMPOSE[@]}" run --rm build bash -lc '
  set -euo pipefail
  test -f games/kofxi/extracted/kofxi_payload.bin || python3 scripts/extract_payload.py
  cmake --preset linux-x86_64-docker
  cmake --build --preset linux-x86_64-docker --target kofxi_boot --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-1}"
'
echo "binario: build/recomp-docker/games/kofxi/kofxi_boot"
