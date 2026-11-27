#!/usr/bin/env bash
# macOS y Linux: equivalente de jugar_red.ps1. Sirve contra Windows, macOS o Linux con el mismo kit.
#   Anfitrión (jugador 1):  ./jugar_red.sh --anfitrion
#   Invitado  (jugador 2):  ./jugar_red.sh --invitado 100.64.0.10
# Opcional: --retraso 2 (cuadros de retraso de entrada, 0-10), --ventana 6 (rollback máximo, 1-12,
# lo decide el anfitrión), --puerto 7000. Para jugar lejos: --retraso 3 --ventana 8 (ver README).
source "$(dirname "$0")/unix/common.sh"

host=0 guest="" port=7000 delay=2 window=6
usage="Uso: ./jugar_red.sh --anfitrion | --invitado <IP> [--retraso N] [--ventana N] [--puerto N]"
while [ $# -gt 0 ]; do
    case "$1" in
        --anfitrion) host=1 ;;
        --invitado|--retraso|--ventana|--puerto)
            [ $# -ge 2 ] || die "$usage"
            case "$1" in
                --invitado) guest="$2" ;;
                --retraso) delay="$2" ;;
                --ventana) window="$2" ;;
                --puerto) port="$2" ;;
            esac
            shift ;;
        *) die "$usage" ;;
    esac
    shift
done
{ [ "$host" = 1 ] && [ -z "$guest" ]; } || { [ "$host" = 0 ] && [ -n "$guest" ]; } || die "$usage"
for n in "$port" "$delay" "$window"; do
    case "$n" in ''|*[!0-9]*) die "$usage" ;; esac
done

data_ready || prepare_data
if build_needed; then build_game; fi
windows_exe_matches ||
    die "kofxi_boot.exe falta o no es el del kit de este port (SHA-256 $WINDOWS_EXE_SHA256)."

cd "$ROOT"
out="logs/red"
mkdir -p "$out"
if [ "$host" = 1 ]; then
    if command -v ip >/dev/null 2>&1; then
        ips="$(ip -4 -o addr show | awk '{sub(/\/.*/, "", $4); print $4}')"
    else
        ips="$(ifconfig | awk '$1 == "inet" {print $2}')"
    fi
    ips="$(printf '%s\n' "$ips" | grep -v -E '^(127\.|169\.254\.)' | tr '\n' ' ')"
    say ""
    say "ANFITRION. IP de este equipo: $ips"
    say "En el otro equipo con Windows:  powershell -ExecutionPolicy Bypass -File .\\jugar_red.ps1 -Invitado <IP> -Retraso $delay"
    say ""
    export KOFXI_NET="host,port=$port,delay=$delay,window=$window"
else
    export KOFXI_NET="join=$guest:$port,port=$port,delay=$delay"
fi
unset KOFXI_NET_SIM
stamp="$(date +%Y%m%d-%H%M%S)"
err="$out/sesion-$stamp-err.log"
set +e
"$BINARY" --report "$out/sesion-$stamp.log" 2>&1 >"$out/sesion-$stamp-out.log" |
    tee "$err" | awk '/^kofxi (sala|red:)/ { print "  " $0; fflush() }'
code=${PIPESTATUS[0]}
set -e
if grep -q 'DESINCRONIZACION en' "$err"; then
    say "ATENCION: hubo desincronizacion:"
    grep 'DESINCRONIZACION en' "$err"
fi
say "Sesion terminada (codigo $code). Registro: $err"
exit "$code"
