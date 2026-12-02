#!/usr/bin/env python3
"""Resume un registro de referencia de Flycast (scripts/flycast_ref_log.py).

Lee `events.ndjson` y muestra:
  * la cadena de escenas (word anterior -> actual) con tiempos y fases;
  * cuanto duro cada escena;
  * el estado puntual en cada transicion (resultado, orden y personajes).

Uso:
    python scripts/analyze_flycast_ref.py artifacts/flycast-ref/run1/events.ndjson
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path

CHAR_NAMES = {
    0x00: "Ash", 0x01: "Oswald", 0x02: "Shen Woo", 0x03: "Elisabeth", 0x04: "Duo Lon",
    0x05: "Benimaru", 0x06: "Terry", 0x07: "Kim", 0x08: "Duck King", 0x09: "Ryo",
    0x0A: "Yuri", 0x0B: "King", 0x0C: "B. Jenet", 0x0D: "Gato", 0x0E: "Tizoc", 0x0F: "Ralf",
    0x10: "Clark", 0x11: "Whip", 0x12: "Athena", 0x13: "Kensou", 0x14: "Momoko", 0x15: "Vanessa",
    0x16: "Mary", 0x17: "Ramon", 0x18: "Malin", 0x19: "Kasumi", 0x1A: "Eiji", 0x1B: "K'",
    0x1C: "Kula", 0x1D: "Maxima", 0x1E: "Kyo", 0x1F: "Iori", 0x20: "Shingo", 0x21: "Gai",
    0x22: "Hayate", 0x23: "Adelheid", 0x24: "Silber", 0x25: "Jyazu", 0x26: "Shion", 0x27: "Magaki",
}
SCREEN_NAMES = {
    0x0201: "atractivo (logo/copyright)", 0x0300: "atractivo INSERT COIN", 0x0301: "seleccion de personaje",
    0x0302: "preparacion (ORDER/LEADER/VS)", 0x0303: "combate", 0x0304: "CONTINUE?",
    0x0305: "?", 0x0306: "GAME OVER", 0x0307: "interludio historia", 0x0308: "winner/puntaje",
    0x0309: "?", 0x030A: "nuevo retador", 0x030B: "?", 0x030C: "NAME ENTRY", 0x0005: "transicion negra (2f)",
}


def name_char(cid: int) -> str:
    return CHAR_NAMES.get(cid, f"0x{cid:02X}" if cid != 255 else "-")


def team_str(p: dict) -> str:
    order = p.get("order", [255, 255, 255])
    chars = p.get("chars", [])
    picked = []
    for slot in order:
        if slot < 3:
            picked.append(name_char(chars[slot]["char_id"]))
    leader = p.get("leader", 255)
    lead_name = name_char(chars[leader]["char_id"]) if leader < 3 else "?"
    return f"orden={order} ({','.join(picked) or '-'}) lider={lead_name} point={p.get('point')}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("events", type=Path, help="events.ndjson de una corrida de referencia")
    parser.add_argument("--state", action="store_true", help="estado completo en cada transicion")
    args = parser.parse_args()

    samples = []
    transitions = []
    for line in args.events.open(encoding="utf-8"):
        try:
            entry = json.loads(line)
        except json.JSONDecodeError:
            continue
        if entry.get("kind") == "sample":
            samples.append(entry)
        elif entry.get("kind") == "scene":
            transitions.append(entry)
    if not samples:
        print("Sin muestras en el registro.", file=sys.stderr)
        return 2

    print(f"Muestras: {len(samples)}  ({samples[0]['t']:.2f}s .. {samples[-1]['t']:.2f}s)")
    print("\nCadena de escenas (word anterior -> actual):")
    by_n = {s["n"]: s for s in samples}
    for tr in transitions:
        cur = tr["cur"]
        screen = SCREEN_NAMES.get(cur, "?")
        print(f"  t={tr['t']:7.2f}s n={tr['n']:6d}  {tr['prev']:#06x} -> {cur:#06x}"
              f"  {screen:<28} sel={tr['sel_phase']} order={tr['order_phase']}")
        if args.state:
            st = by_n.get(tr["n"])
            if st:
                print(f"        result={st['result']} clock={st['clock']}")
                print(f"        P1 {team_str(st['p1'])}")
                print(f"        P2 {team_str(st['p2'])}")

    # Duracion por escena (aprox, por numero de muestras).
    counts = Counter(s["scene_cur"] for s in samples)
    print("\nMuestras por pantalla:")
    for cur, count in counts.most_common():
        print(f"  {cur:#06x} {SCREEN_NAMES.get(cur, '?'):<28} {count:6d}")

    firsts = {}
    lasts = {}
    for s in samples:
        firsts.setdefault(s["scene_cur"], s["t"])
        lasts[s["scene_cur"]] = s["t"]
    print("\nVentanas de pantalla (aprox):")
    for cur in counts:
        print(f"  {cur:#06x} {SCREEN_NAMES.get(cur, '?'):<28} "
              f"{firsts[cur]:7.2f}s .. {lasts[cur]:7.2f}s")

    final = samples[-1]
    print(f"\nUltima muestra: escena={final['scene_cur']:#06x} "
          f"sel={final['sel_phase']} order={final['order_phase']}")
    print(f"  P1 {team_str(final['p1'])}")
    print(f"  P2 {team_str(final['p2'])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
