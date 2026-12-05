#!/usr/bin/env bash
# macOS y Linux: equivalente de repetir_sesion.ps1. Repite SIN RED una sesión grabada
# (logs/red/sesion-<fecha>-j1.inputs o -j2.inputs) y calcula su huella. La misma grabación repetida
# en dos equipos debe dar la misma huella. Usa las partidas guardadas de saves_red.
#   ./diagnostics/repetir_sesion.sh logs/red/sesion-AAAAMMDD-HHMMSS-j1.inputs [cuadros]
source "$(dirname "$0")/../unix/common.sh"
[ $# -ge 1 ] || die "Uso: ./diagnostics/repetir_sesion.sh <archivo.inputs> [cuadros]"
inputs="$1"
frames="${2:-0}"
cd "$ROOT"
[ -x "$BINARY" ] || die "Falta kofxi_boot: ejecuta ./compilar.sh"
[ -f "$inputs" ] || die "No existe $inputs (las rutas son relativas a la raíz del kit)."
[ -d saves_red ] || die "Falta la carpeta saves_red (se crea al jugar en red)."
out="logs/red"
mkdir -p "$out"
name="$(basename "${inputs%.inputs}")"
if [ "$frames" -le 0 ]; then
    frames=4000
    log="${inputs%.inputs}.log"
    if [ -f "$log" ]; then
        desync="$(sed -n 's/.*DESINCRONIZACION en el cuadro \([0-9]*\).*/\1/p' "$log" | head -1)"
        [ -z "$desync" ] || frames=$((desync + 600))
    fi
fi
available="$(grep -c -v '^#' "$inputs")"
[ "$frames" -le "$available" ] || frames="$available"
max=$((3300 + frames * 105 / 100 + 120))
printf 'scale=1\nfilter=sharp\ntextures=bilinear\npresent=immediate\nfps=off\nvolume=0\ngpu=auto\n' \
    > "$out/ajustes-repeticion.txt"
hash="$out/huella-$name-$(hostname -s).txt"
rm -f "$hash"
flash=()
[ ! -f saves_red/console.bin ] || flash=(--flash saves_red/console.bin)
say "Repitiendo $frames cuadros de $inputs sin red ..."
KOFXI_NET="solo,prefix,replay=$inputs" KOFXI_SAVE_DIR=saves_red KOFXI_IDLE_HASH="$hash" \
KOFXI_IDLE_HASH_EVERY=1 KOFXI_HASH_NO_DSP_RING=1 \
    "$BINARY" --unthrottled --present-mode immediate --no-audio --settings "$out/ajustes-repeticion.txt" \
    --max-frames "$max" ${flash[@]+"${flash[@]}"} --report "$out/repeticion.log" \
    >"$out/repeticion-out.log" 2>"$out/repeticion-err.log" || warn "kofxi_boot terminó con error."
[ -f "$hash" ] || die "No se generó la huella (ver $out/repeticion-err.log)."
say "Huella de la repetición: $(wc -l < "$hash" | tr -d ' ') líneas, última: $(tail -1 "$hash") | sha $(sha256_of "$hash" | cut -c1-16)"
say "Envía $hash y ${inputs%.inputs}-repeticion.trace"
