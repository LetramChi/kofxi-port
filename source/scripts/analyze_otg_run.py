#!/usr/bin/env python3
"""Resume una corrida versus para revisar un OTG.

Lee el `events.ndjson` que escribe `scripts/run_recomp_versus.py`. El driver
emite dos formas según el modo:

- `sample` (versus): `players[]` con `actionID`, `health`, `stun`, `y`, `meter`;
- `frame` (arcade): `fighters[]` con `action`, `health`, `stun`, `y`.

El script normaliza ambas y muestra cada bajada de vida de P2 con la acción de
P1 y P2 en ese frame, más una ventana de contexto. Si P1 ejecutó el LDM
(`actionID 220`) y P2 perdió vida mientras seguía en su acción de caída/suelo,
el golpe conectó en estado down. El script no decide por sí solo qué acción es
"caída": imprime las acciones para contrastarlas con la observación en ventana.

Uso:
    python3 scripts/analyze_otg_run.py artifacts/versus/<marca>/events.ndjson
    python3 scripts/analyze_otg_run.py ... --window 8
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path


def normalize(event):
    """Devuelve (frame, {1: p1, 2: p2}) o None."""
    kind = event.get("kind")
    if kind == "sample":
        players = event.get("players") or []
        row = {}
        for p in players:
            row[p.get("player")] = {
                "action": p.get("actionID"),
                "health": p.get("health"),
                "stun": p.get("stun"),
                "y": p.get("y"),
                "meter": p.get("meter"),
            }
        return event.get("fight_frame"), row
    if kind == "frame":
        fighters = event.get("fighters") or []
        row = {}
        for f in fighters:
            row[f.get("player")] = {
                "action": f.get("action"),
                "health": f.get("health"),
                "stun": f.get("stun"),
                "y": f.get("y"),
                "meter": None,
            }
        return event.get("frame"), row
    return None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("events", type=Path)
    ap.add_argument("--window", type=int, default=6)
    ap.add_argument("--ldm-action", type=int, default=220)
    args = ap.parse_args()

    rows = []
    ready = None
    errors = []
    for line in args.events.open():
        try:
            event = json.loads(line)
        except json.JSONDecodeError:
            continue
        if event.get("kind") == "ready":
            ready = event.get("frame")
        elif event.get("kind") == "error":
            errors.append(event.get("message"))
        else:
            item = normalize(event)
            if item is not None:
                rows.append(item)

    if errors:
        print("errores:", "; ".join(str(e) for e in errors))
    if not rows:
        print("no hay muestras ni eventos de frame")
        return 1
    print(f"muestras: {len(rows)}  listo en: {ready}")

    def at(index):
        frame, row = rows[index]
        p1 = row.get(1, {})
        p2 = row.get(2, {})
        return (frame, p1.get("action"), p2.get("action"), p2.get("health"),
                p2.get("stun"), p2.get("y"))

    hits = []
    previous = None
    for index, (_frame, row) in enumerate(rows):
        health = row.get(2, {}).get("health")
        if health is None:
            continue
        if previous is not None:
            if previous >= 0xFF00 and health < 0xFF00:
                # Transición de ronda: el punto KO deja 0xFFFF y entra el
                # siguiente personaje con vida llena. No es un golpe.
                pass
            elif health < previous:
                hits.append((index, previous - health, False))
            elif health >= 0xFF00 and previous < 0xFF00:
                # KO: el campo de vida se satura a 0xFFFF cuando el punto cae.
                hits.append((index, previous, True))
        previous = health

    if not hits:
        print("P2 no perdió vida en la corrida")
        return 0

    for index, delta, ko in hits:
        frame, a1, a2, health, stun, y = at(index)
        amount = f"KO (al menos {delta})" if ko else f"-{delta}"
        print(f"\nframe {frame}  P2 {amount}  "
              f"P1 action={a1}  P2 action={a2}  P2 hp={health} stun={stun} y={y}")
        ldm = any(at(i)[1] == args.ldm_action
                  for i in range(max(0, index - args.window), index + 1))
        print(f"  LDM ({args.ldm_action}) en la ventana previa: {'sí' if ldm else 'no'}")
        for i in range(max(0, index - args.window), min(len(rows), index + args.window + 1)):
            frame, a1, a2, health, stun, y = at(i)
            mark = " <=" if i == index else ""
            print(f"  f{frame:6}  P1 a={str(a1):>4}  P2 a={str(a2):>4} "
                  f"hp={health} stun={stun} y={y}{mark}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
