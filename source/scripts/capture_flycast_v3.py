#!/usr/bin/env python3
"""
capture_flycast_v3.py — Capturador de runtime mejorado para KOF XI en Flycast.

Reusa el toolset del repo hermano `kof-combo-hitboxes/tools` (acceso a memoria
ya resuelto) pero lee los campos del player struct con los offsets CORREGIDOS
del modelo de animación verificado:
  - frame_id (animFrameIndex +0x2A4) como u16 (12 bits, &0xFFF) — el toolset lo
    leía como u8 y truncaba los frame_id > 255.
  - actionID (+0x0EC) como u16 (hay acciones > 255).
  - animDataPtr (+0x200) como u32 (puntero SH-4).
  - charBankSelector, spriteOffsetX/Y, animPropertyA/B.
  - Gap B2 (+0x18D, 53 bytes) como hex — candidato al frame timer (objetivo B).

REQUISITO: Flycast corriendo con KOF XI cargado y una pelea/training en curso.

Uso (con Flycast abierto):
    python scripts/capture_flycast_v3.py --player 1 --frames 1200 --name oswald_moveset
    python scripts/capture_flycast_v3.py --player 1 --frames 600          # nombre auto

Salida: memorysnapshots/sessions/capv3_<nombre>_<ts>/capture.ndjson  (+ resumen)
"""
import argparse
import json
import struct
import sys
import time
from collections import Counter
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIBLING_TOOLS = ROOT.parent / "kof-combo-hitboxes" / "tools"
if not SIBLING_TOOLS.is_dir():
    sys.exit(f"No encuentro el toolset hermano en {SIBLING_TOOLS}\n"
             f"Clona/ubica kof-combo-hitboxes junto a este repo.")
sys.path.insert(0, str(SIBLING_TOOLS))

from analysis_utils import (  # noqa: E402
    find_flycast_pid, open_process, close_process, find_ram_base,
    dump_full_ram, TEAM_PTRS, extract_team_fields, resolve_player_offset,
    extract_hitboxes, char_name,
)

OUT_BASE = ROOT / "memorysnapshots" / "sessions"


def attach():
    pid = find_flycast_pid()
    if pid is None:
        sys.exit("ERROR: no se encontró flycast.exe. Abre Flycast con KOF XI.")
    handle = open_process(pid)
    ram_base = find_ram_base(handle)
    if ram_base is None:
        close_process(handle)
        sys.exit("ERROR: no se encontró la RAM del SH-4 (¿el juego está cargado?).")
    return handle, pid, ram_base


def read_fields(data: bytes, po: int) -> dict:
    """Lee los campos del player struct con offsets corregidos."""
    def u8(o):  return data[po + o]
    def u16(o): return struct.unpack_from("<H", data, po + o)[0]
    def s16(o): return struct.unpack_from("<h", data, po + o)[0]
    def u32(o): return struct.unpack_from("<I", data, po + o)[0]
    fid_raw = u16(0x2A4)
    return {
        "actionID":      u16(0x0EC),
        "actionCategory": u8(0x204),
        "frame_id":      fid_raw & 0xFFF,
        "frame_id_flags": fid_raw >> 12,
        "spriteOffsetX": s16(0x2A8),
        "spriteOffsetY": s16(0x2AA),
        "charBank":      u8(0x226),
        "facing":        u8(0x08C),
        "animDataPtr":   u32(0x200),
        "animPropertyA": u8(0x2B2),
        "animPropertyB": u8(0x2B3),
        "hitboxesActive": u8(0x39E),
        "position":      [u16(0x00), u16(0x02)],
        # Gap B2 (+0x18D..+0x1C1, 53 B) — candidato al frame timer (objetivo B)
        "gapB2": data[po + 0x18D: po + 0x18D + 53].hex(),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--player", type=int, default=1, choices=(1, 2))
    ap.add_argument("--frames", type=int, default=1200)
    ap.add_argument("--interval", type=float, default=0.016)
    ap.add_argument("--name", default="capv3")
    args = ap.parse_args()

    handle, pid, ram_base = attach()
    print(f"Conectado a Flycast (PID {pid}). Capturando {args.frames} frames "
          f"de P{args.player} a ~{1/args.interval:.0f}fps.")
    print("Ejecuta los movimientos del personaje (idle, walk, normales, "
          "specials, supers, saltos…). Ctrl+C para terminar antes.\n")

    ts = datetime.now().strftime("%Y%m%d_%H%M%S")
    out_dir = OUT_BASE / f"capv3_{args.name}_{ts}"
    out_dir.mkdir(parents=True, exist_ok=True)
    log = open(out_dir / "capture.ndjson", "w", encoding="utf-8")

    side = args.player - 1
    prev_action = None
    seen_fids, seen_actions = set(), set()
    n = 0
    try:
        for frame_num in range(args.frames):
            data = dump_full_ram(handle, ram_base)
            team = extract_team_fields(data, TEAM_PTRS[side])
            point = team.get("point", 0)
            po = char_id = None
            for i in range(3):
                pe = team["playerExtra"][i]
                if pe.get("teamPosition") == point:
                    po = resolve_player_offset(data, TEAM_PTRS[side], i)
                    char_id = pe.get("charID")
                    break
            if po is None:
                time.sleep(args.interval)
                continue

            f = read_fields(data, po)
            f["frame"] = frame_num
            f["char_id"] = char_id
            f["char"] = char_name(char_id)
            f["hitboxes"] = extract_hitboxes(data, po)
            log.write(json.dumps(f, ensure_ascii=False) + "\n")
            n += 1
            seen_fids.add(f["frame_id"])
            seen_actions.add(f["actionID"])
            if f["actionID"] != prev_action:
                prev_action = f["actionID"]
                print(f"  [{frame_num:5d}] act={f['actionID']:<4} "
                      f"fid={f['frame_id']:<4} off=({f['spriteOffsetX']},{f['spriteOffsetY']}) "
                      f"bank={f['charBank']}")
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print("\nDetenido por el usuario.")
    finally:
        log.close()
        close_process(handle)

    # resumen
    with open(out_dir / "summary.md", "w", encoding="utf-8") as s:
        s.write(f"# Captura v3 — {args.name}\n\n")
        s.write(f"- Frames: {n}\n- frame_id únicos: {len(seen_fids)} "
                f"(rango {min(seen_fids) if seen_fids else '-'}–"
                f"{max(seen_fids) if seen_fids else '-'})\n")
        s.write(f"- Acciones únicas: {len(seen_actions)}\n")
    print(f"\n✓ {n} frames → {out_dir}")
    print(f"  frame_id únicos: {len(seen_fids)} · acciones: {len(seen_actions)}")
    print("\nSiguiente: python scripts/correlate_sprite_offset.py "
          "(apúntalo a este NDJSON para resolver el anclaje).")


if __name__ == "__main__":
    main()
