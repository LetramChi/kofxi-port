#!/usr/bin/env bash
# macOS: doble clic para jugar. Abre una terminal, prepara y compila la primera vez, y arranca.
cd "$(dirname "$0")" || exit 1
./jugar.sh || read -r -p "Hubo un error. Pulsa Enter para cerrar."
