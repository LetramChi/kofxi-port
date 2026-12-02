#!/usr/bin/env python3
"""Audita el timing estático (Sec4/5/10/19) de Ash, Oswald y Shen.

Reutiliza el auditor de Ash sin aplicar su evidencia runtime: aquí solo se
miran cajas de ataque explícitas de Sec10, no daño, stun ni cancelaciones.
"""
import argparse
import json
import statistics
from pathlib import Path

import build_ash_frame_data_matrix as matrix

ROOT = Path(__file__).resolve().parents[1]
CHARACTERS = {
    "Ash": ROOT / "fs_extracted/0004_0000.UNI",
    "Oswald": ROOT / "fs_extracted/0006_0001.UNI",
    "Shen": ROOT / "fs_extracted/0008_0002.UNI",
}
BANDS = {"0-199": (0, 199), "200-499": (200, 499), "500+": (500, 10**9)}


def stats(values):
    values = [value for value in values if isinstance(value, int)]
    return {
        "n": len(values),
        "median": statistics.median(values) if values else None,
        "min": min(values) if values else None,
        "max": max(values) if values else None,
    }


def summarize(rows):
    candidates = [row for row in rows if row["timing"]["status"] == "candidate-static-hitbox"]
    result = {
        "actions": len(rows),
        "timing_candidates": len(candidates),
        "timing_unknown": len(rows) - len(candidates),
        "startup": stats([row["timing"]["startup"] for row in candidates]),
        "active": stats([row["timing"]["active"] for row in candidates]),
        "recovery": stats([row["timing"]["recovery"] for row in candidates]),
        "bands": {},
    }
    for label, (low, high) in BANDS.items():
        selected = [row for row in candidates if low <= row["action_id"] <= high]
        result["bands"][label] = {
            "n": len(selected),
            "startup": stats([row["timing"]["startup"] for row in selected]),
            "active": stats([row["timing"]["active"] for row in selected]),
            "recovery": stats([row["timing"]["recovery"] for row in selected]),
        }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, help="Escribir el resumen JSON")
    args = parser.parse_args()
    matrix._apply_runtime_evidence = lambda row: None
    original_name = matrix._action_name
    current = {"name": "Ash"}
    matrix._action_name = lambda action_id: (original_name(action_id)
                                             if current["name"] == "Ash" else "")
    result = {}
    for name, path in CHARACTERS.items():
        current["name"] = name
        audited = matrix.audit(path)
        result[name] = {
            "file": path.name,
            "status": audited.get("status"),
            "scope": "static timing only; runtime evidence disabled",
            "summary": summarize(audited.get("rows", [])),
        }
    text = json.dumps(result, indent=2, ensure_ascii=False)
    if args.out:
        args.out.write_text(text + "\n")
    else:
        print(text)


if __name__ == "__main__":
    main()
