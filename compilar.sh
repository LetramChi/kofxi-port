#!/usr/bin/env bash
# macOS y Linux: compila kofxi_boot a partir de sources/ y lo deja en la raíz del kit.
#   ./compilar.sh             compila lo que haya cambiado
#   ./compilar.sh --limpio    borra build/unix y compila desde cero
source "$(dirname "$0")/unix/common.sh"
case "${1:-}" in
    "") ;;
    --limpio) rm -rf "$BUILD" ;;
    *) die "Uso: ./compilar.sh [--limpio]" ;;
esac
build_game
