#!/usr/bin/env bash
# macOS y Linux: equivalente de Prepare_KOF_XI.cmd.
#   ./preparar.sh [/ruta/a/kofxi.zip] [--guardados DIR] [--bios ARCHIVO]
source "$(dirname "$0")/unix/common.sh"
prepare_data "$@"
say "Preparación completada. Ejecuta ./jugar.sh"
say "Conserva las carpetas data, config y saves para jugar."
