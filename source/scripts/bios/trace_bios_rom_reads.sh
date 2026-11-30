#!/usr/bin/env bash
# ¿Quién lee el Bloque X, los datos sin identificar (0xA6CC-0xFFFF) o la flash
# alta de la BIOS? Arranca KOF XI en el flycast parcheado con
# KOFXI_BIOS_ROM_READ_TRACE (lecturas de datos de CPU a la BIOS desde 0x9E1C,
# desde cualquier pc; ver tools/flycast/README.md) y resume por región y pc.
#
# Control positivo incorporado: el barrido de lectura del bootrom (pc 0x66)
# recorre 0x80-0xA674 y tiene que aparecer leyendo el Bloque X.
# Directorio de datos temporal: no toca los saves.
#
# Uso: scripts/bios/trace_bios_rom_reads.sh [segundos=120] [ruta a kofxi.zip]
set -euo pipefail
SECS=${1:-120}
GAME=${2:-"$HOME/Documents/Flycast CDI/kofxi.zip"}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/xdg"
XDG_DATA_HOME="$T/xdg" KOFXI_BIOS_ROM_READ_TRACE="$T/reads.jsonl" \
    timeout -s TERM "$SECS" "$HOME/flycast-debugger/flycast-gdb" \
    -config config:Dynarec.Enabled=no,config:Debug.GDBEnabled=no,config:Dreamcast.AutoLoadState=no \
    "$GAME" >/dev/null 2>&1 || true
python3 - "$T/reads.jsonl" <<'EOF'
import collections, json, sys
by = collections.defaultdict(lambda: [1 << 32, 0, 0])
for line in open(sys.argv[1]):
    r = json.loads(line)
    a = int(r["addr"], 16) & 0x1FFFFFFF
    pc = int(r["pc"], 16)
    if a < 0xA6CC:   region = "Bloque X 0x9E1C-0xA6CB"
    elif a < 0x10000: region = "sin identificar 0xA6CC-0xFFFF"
    elif a < 0x18000: region = "flash GAME 0x10000"
    elif a < 0x1A000: region = "flash RESERVED 0x18000"
    elif a < 0x1C000: region = "flash FACTORY 0x1A000"
    else:            region = "flash USER 0x1C000"
    e = by[(region, f"0x{pc:08X}")]
    e[0] = min(e[0], a); e[1] = max(e[1], a); e[2] += 1
print(f"{'región':32} {'pc':12} {'desde':>8} {'hasta':>8} {'dirs':>6}")
for (region, pc), (lo, hi, n) in sorted(by.items()):
    print(f"{region:32} {pc:12} {lo:#8x} {hi:#8x} {n:6}")
if not any(k[0].startswith("sin identificar") for k in by):
    print("-> nadie leyó 0xA6CC-0xFFFF")
EOF
