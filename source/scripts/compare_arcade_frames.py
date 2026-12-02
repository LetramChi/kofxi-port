#!/usr/bin/env python3
"""Compare two arcade/versus captures frame by frame, including CPU state.

`scripts/compare_recomp_builds.py` compares only gameplay fields and
deliberately excludes cycles, PC, registers and FPU state. This tool is for
timing investigations: it compares every frame field present in both captures
and reports the first difference per field. Fields present in only one capture
are reported separately, never as a value difference.

It refuses to compare empty, misaligned or truncated streams. The caller decides
whether a difference is a regression; this tool does not normalize or excuse it.
"""
import argparse
import json
from collections import Counter
from itertools import chain
from pathlib import Path


def frames(path):
    with path.open() as stream:
        for number, line in enumerate(stream, 1):
            line = line.strip()
            if not line:
                continue
            try:
                row = json.loads(line)
            except ValueError:
                raise SystemExit(f"{path}:{number}: linea no parseable (captura truncada?)")
            if row.get("kind") == "frame":
                yield row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path, help="directorio con events.ndjson de referencia")
    parser.add_argument("candidate", type=Path, help="directorio con events.ndjson candidato")
    parser.add_argument("--max-frames", type=int, default=0, help="0 = todos los frames")
    parser.add_argument("--out", type=Path, help="escribir el informe JSON en esta ruta")
    args = parser.parse_args()

    reference_iter = frames(args.reference / "events.ndjson")
    candidate_iter = frames(args.candidate / "events.ndjson")
    try:
        first_reference = next(reference_iter)
        first_candidate = next(candidate_iter)
    except StopIteration:
        raise SystemExit("alguna de las capturas no tiene muestras de frame")

    reference_keys = set(first_reference)
    candidate_keys = set(first_candidate)
    common = sorted(key for key in reference_keys & candidate_keys
                    if key not in ("kind", "frame"))

    first = {}
    counts = Counter()
    compared = 0
    reference_rows = chain([first_reference], reference_iter)
    candidate_rows = chain([first_candidate], candidate_iter)
    for expected in reference_rows:
        if args.max_frames and compared >= args.max_frames:
            break
        try:
            actual = next(candidate_rows)
        except StopIteration:
            raise SystemExit(
                f"la captura candidata se agota tras {compared} frames y la referencia sigue")
        compared += 1
        if expected["frame"] != actual["frame"]:
            raise SystemExit(
                f"frames desalineados: {expected['frame']} contra {actual['frame']}")
        for key in common:
            left = expected.get(key)
            right = actual.get(key)
            if left != right:
                counts[key] += 1
                if key not in first:
                    first[key] = {"frame": expected["frame"], "reference": left,
                                  "candidate": right}
    if args.max_frames and compared != args.max_frames:
        raise SystemExit(
            f"solo se compararon {compared} de los {args.max_frames} frames pedidos")
    if not args.max_frames:
        try:
            extra = next(candidate_iter)
        except StopIteration:
            pass
        else:
            raise SystemExit(
                f"la captura candidata contiene frames adicionales desde {extra['frame']}")

    report = {
        "frames_compared": compared,
        "fields_compared": common,
        "fields_only_in_reference": sorted(reference_keys - candidate_keys),
        "fields_only_in_candidate": sorted(candidate_keys - reference_keys),
        "difference_counts": dict(counts),
        "first_difference": first,
        "earliest_difference": min((item["frame"], key) for key, item in first.items())
        if first else None,
    }
    text = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.out:
        args.out.write_text(text)
    print(text, end="")


if __name__ == "__main__":
    main()
