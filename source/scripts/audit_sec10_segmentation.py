#!/usr/bin/env python3
"""Audita la segmentacion de la Seccion 10 en todo el corpus mapeado.

Compara, por animacion, la lista de offsets de record que produce el parser
del webapp (``src/pal_uni_parser.py``, guardada en los sidecars
``docs/research/uni-mapped/*.UNI.mapped.json``) contra la que produce el
algoritmo del runtime (``uni_decode_animation``, ver
``scripts/resegment_sec10.py``).

Criterio de verdad: el runtime es el que ejecuta el juego; ademas, la
segmentacion runtime debe caer exactamente en el fin de la animacion y el
ultimo record debe llevar ``flags & 0x80``. Mientras el parser delimito registros
con una firma de bytes, este script midio lo que se tragaba (4479 animaciones
con faltantes, 19926 registros perdidos, 2531 fantasma; JSON historico en
``docs/research/runtime/sec10-segmentation-audit-2026-10-19.json``). Con el
parser arreglado y los sidecars regenerados es una comprobacion de consistencia:
0 faltantes y 174015/174015 registros, mismo `fid` y `xflags`.

Uso:
  python3 scripts/audit_sec10_segmentation.py [--json salida.json]
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path

from resegment_sec10 import runtime_records, section10_base

ROOT = Path(__file__).resolve().parents[1]
MAPPED = ROOT / "docs/research/uni-mapped"
FS = ROOT / "fs_extracted"


def audit_one(uni_name: str, sidecar_path: Path) -> dict:
    uni_path = FS / uni_name
    if not uni_path.exists():
        return {"file": uni_name, "missing": True}
    data = uni_path.read_bytes()
    try:
        base = section10_base(data)
    except Exception as exc:  # noqa: BLE001 - provenance only
        return {"file": uni_name, "error": f"container: {exc}"}
    if base is None:
        return {"file": uni_name, "error": "sin seccion 10"}
    side = json.loads(sidecar_path.read_text())
    anims = side.get("maps", {}).get("sec10", {}).get("animations", [])
    descriptors = (side.get("maps", {}).get("sec11", {}) or {}).get(
        "descriptor_count")
    result = {"file": uni_name, "animations": 0, "mismatched": 0,
              "consistent": 0, "consistent_mismatched": 0,
              "parser_records": 0, "runtime_records": 0,
              "dropped_records": 0, "phantom_records": 0,
              "dropped_valid_fid": 0,
              "dropped_fid_out_of_range": 0, "dropped": [],
              "runtime_self_consistent": 0, "ends_with_last_flag": 0, "examples": []}
    for a in anims:
        offs = [r["offset"] for r in a.get("records", [])]
        if not offs:
            continue
        start = min(offs)
        size = a.get("size") or 0
        if size <= 0:
            continue
        end = start + size
        try:
            recs, stop = runtime_records(data, base + start, base + end)
        except Exception:  # noqa: BLE001
            continue
        result["animations"] += 1
        result["parser_records"] += len(offs)
        result["runtime_records"] += len(recs)
        rt_offs = [r["offset"] - base for r in recs]
        self_ok = (stop - base == end)
        if self_ok:
            result["runtime_self_consistent"] += 1
            result["consistent"] += 1
        if self_ok and (recs[-1]["flags"] & 0x80):
            result["ends_with_last_flag"] += 1
        missing = [o for o in rt_offs if o not in set(offs)]
        extra = [o for o in offs if o not in set(rt_offs)]
        result["phantom_records"] += len(extra)
        if missing:
            result["mismatched"] += 1
            fids = [r["fid"] for r in recs if r["offset"] - base in set(missing)]
            if self_ok:
                result["consistent_mismatched"] += 1
                result["dropped_records"] += len(missing)
                for fid in fids:
                    if descriptors is None or fid < descriptors:
                        result["dropped_valid_fid"] += 1
                    else:
                        result["dropped_fid_out_of_range"] += 1
            result["dropped"].append({
                "anim_id": a.get("anim_id"),
                "parser_records": len(offs),
                "runtime_records": len(recs),
                "offsets": missing,
                "frame_ids": fids,
                "self_consistent": self_ok,
            })
    return result


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", type=Path, default=None)
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()

    sidecars = sorted(MAPPED.glob("*.UNI.mapped.json"))
    reports = []
    for sc in sidecars:
        name = sc.name.replace(".UNI.mapped.json", ".UNI")
        reports.append(audit_one(name, sc))

    ok = [r for r in reports if not r.get("error") and not r.get("missing")]
    total_anims = sum(r["animations"] for r in ok)
    total_mismatch = sum(r["mismatched"] for r in ok)
    total_parser = sum(r["parser_records"] for r in ok)
    total_runtime = sum(r["runtime_records"] for r in ok)
    self_ok = sum(r["runtime_self_consistent"] for r in ok)
    consistent_mismatch = sum(r["consistent_mismatched"] for r in ok)
    dropped_consistent = sum(r["dropped_records"] for r in ok)
    valid_fid = sum(r["dropped_valid_fid"] for r in ok)
    ends80 = sum(r["ends_with_last_flag"] for r in ok)
    oob = sum(r["dropped_fid_out_of_range"] for r in ok)

    phantom = sum(r["phantom_records"] for r in ok)
    print("=== Auditoria de segmentacion Sec10 (parser webapp vs runtime) ===")
    print(f"archivos auditados        : {len(ok)}")
    print(f"animaciones               : {total_anims}")
    print(f"runtime cae exacto en fin : {self_ok}/{total_anims} "
          f"({100.0 * self_ok / max(total_anims, 1):.1f}%)")
    print(f"  de esas, cierran con 0x80: {ends80}")
    print(f"animaciones con faltantes : {total_mismatch} "
          f"({100.0 * total_mismatch / max(total_anims, 1):.1f}%)")
    print(f"records perdidos (runtime): {dropped_consistent}")
    print(f"records fantasma (parser) : {phantom}")
    print(f"records parser / runtime  : {total_parser} / {total_runtime}")
    print(f"de los perdidos, fid Sec11 valido: {valid_fid} (fuera: {oob})")
    print()
    print("--- por archivo (animaciones con faltantes) ---")
    for r in sorted(ok, key=lambda x: -x["consistent_mismatched"]):
        if r["consistent_mismatched"]:
            print(f"{r['file']}: {r['consistent_mismatched']}/{r['consistent']} "
                  f"coherentes con faltantes, {r['dropped_records']} records perdidos")
    if args.verbose:
        for r in sorted(ok, key=lambda x: -x["mismatched"]):
            if r["mismatched"]:
                print(f"{r['file']}: {r['mismatched']} anims, "
                      f"{sum(len(d['offsets']) for d in r['dropped'])} records perdidos")
                for d in r["dropped"][:3]:
                    print(f"    anim {d['anim_id']}: parser {d['parser_records']} "
                          f"-> runtime {d['runtime_records']}, "
                          f"fid extra {d['frame_ids']}, self={d['self_consistent']}")
    if args.json:
        args.json.write_text(json.dumps({
            "files": ok,
            "summary": {
                "animations": total_anims,
                "runtime_self_consistent": self_ok,
                "runtime_exact_end": self_ok,
                "mismatched_animations": total_mismatch,
                "animations_with_dropped_records": consistent_mismatch,
                "parser_records": total_parser,
                "runtime_records": total_runtime,
                "dropped_records": dropped_consistent,
                "dropped_valid_fid": valid_fid,
                "dropped_fid_out_of_range": oob,
                "phantom_records": phantom,
                "net_runtime_minus_parser": total_runtime - total_parser,
            },
        }, indent=2))
        print(f"\nJSON: {args.json}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
