#!/usr/bin/env python3
"""Split the merged function manifest once into generated facts and a hand overlay.

`function_manifest.json` stays the merged view that every consumer reads. This
one-time migration writes:

* `function_inventory.generated.json`: addresses, boundaries, provenance, call
  sites and the tool-derived states. Written by tools.
* `function_status.json`: the hand-kept states and the overlay fields the master
  plan asks for (`tier`, `evidence`, `bridges`, `exclusion`). Sparse: a field is
  present only when it has a value.

Refuses to overwrite an existing split unless `--force`. After writing it merges
both files back and compares the result with the manifest it read, so a lossy
split is never committed.

Usage:
    python3 scripts/kofxi/split_function_manifest.py [--force]
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs/decomp/kofxi"
MANIFEST = DOCS / "function_manifest.json"


def load_renderer():
    spec = importlib.util.spec_from_file_location(
        "render_function_manifest_summary",
        ROOT / "scripts/kofxi/render_function_manifest_summary.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--force", action="store_true",
                        help="overwrite an existing generated/overlay pair")
    args = parser.parse_args()

    render = load_renderer()
    if not args.force and (render.GENERATED.exists() or render.OVERLAY.exists()):
        raise ValueError("split already exists; pass --force to rewrite it from the manifest")

    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    generated = {key: manifest[key] for key in manifest if key != "functions"}
    generated["functions"] = {}
    overlay = {"schema_version": 1,
               "hand_kept": list(render.HAND_FIELDS),
               "note": "Hand-kept state per address. Sparse: a missing field means "
                       "unknown. Read by render_function_manifest_summary.py.",
               "functions": {}}
    for address, row in manifest["functions"].items():
        fact = {}
        for name, value in row.items():
            if name == "states":
                fact["states"] = {tool: value[tool] for tool in render.TOOL_STATES
                                  if tool in value}
            elif name not in render.HAND_FIELDS:
                fact[name] = value
        generated["functions"][address] = fact
        hand = {name: row["states"].get(name) for name in render.HAND_STATES}
        hand.update({name: row.get(name) for name in render.HAND_ROW_FIELDS})
        hand = {name: value for name, value in hand.items() if value is not None}
        if hand:
            overlay["functions"][address] = hand

    merged = render.merge_inventory(generated, overlay)
    render.check_inventory(merged, generated, overlay)
    if merged != manifest:
        raise ValueError("split is lossy: the merge differs from the manifest it read")

    for path, payload in ((render.GENERATED, generated), (render.OVERLAY, overlay)):
        path.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n",
                        encoding="utf-8", newline="\n")
    print(f"generated={len(generated['functions'])} addresses; "
          f"overlay rows={len(overlay['functions'])} "
          f"fields={sum(len(row) for row in overlay['functions'].values())}; "
          f"merge equals the manifest")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
