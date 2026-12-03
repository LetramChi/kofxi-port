#!/usr/bin/env bash
# macOS y Linux: llegar y jugar. La primera vez prepara los datos desde tu ROM y compila.
#   ./jugar.sh [/ruta/a/kofxi.zip] [opciones de kofxi_boot...]
source "$(dirname "$0")/unix/common.sh"
if ! data_ready; then
    if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then
        prepare_data "$1"
        shift
    else
        prepare_data
    fi
elif [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then
    shift  # los datos ya están preparados: la ruta de la ROM no hace falta
fi
if build_needed; then build_game; fi
cd "$ROOT"
exec "$BINARY" "$@"
