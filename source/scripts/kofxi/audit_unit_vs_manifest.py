#!/usr/bin/env python3
"""Cross-check the generated recomp unit against the function manifest.

The unit's `functions.json` is the dispatch table `kofxi_boot` actually uses;
`function_manifest.json` is the inventory. This read-only audit reports:

* unit bodies absent from the manifest (unit-only),
* manifest addresses absent as unit entries,
* manifest body sizes that differ from the emitted range,
* unit-only bodies grouped by origin and 64 KiB window,
* manifest addresses that fall inside an emitted body (interior, not a start),
* one class per unit-only body and per size mismatch, from interval containment
  and the `rts`+delay-slot ending of the emitted range in the decrypted image.

Classifying is static evidence, not proof of reachability: a body that ends with
`rts`+delay can still be a fragment reached only by a computed branch, and a
body without `rts` can be a tail call. The classes only say what the bytes and
the two tables show.

Usage:
    python3 scripts/kofxi/audit_unit_vs_manifest.py \
      --out docs/research/runtime/unit-vs-manifest-2026-11-10.json
"""
from __future__ import annotations

import argparse
import bisect
import json
from collections import Counter, defaultdict
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]

RTS_OPCODE = b"\x0b\x00"  # SH-4 `rts` in little-endian 16-bit units.
DEFAULT_IMAGE = ROOT / "decrypted/ax3201p01.fmem1.dec"
DEFAULT_IMAGE_BASE = 0x8C00FF00
UNIT_ONLY_CLASSES = ("interior_fragment", "over_merge", "function_boundary", "data_or_pool")


class Image:
    """Bytes of the decrypted image, addressed the way the manifest is."""

    def __init__(self, path: pathlib.Path, base: int):
        self.bytes = path.read_bytes()
        self.base = base
        self.path = path

    def return_kind(self, address: int, size: int | None) -> str:
        """How the range ends: `rts`+delay slot, bare `rts`, no return, or unreadable.

        A bare `rts` at the last two bytes means the range stops before the delay
        slot. Tail calls make "no return" legal, so it is evidence, never a verdict.
        """
        if size is None or size < 4:
            return "unreadable"
        offset = address - self.base
        if offset < 0 or offset + size > len(self.bytes):
            return "unreadable"
        if self.bytes[offset + size - 4:offset + size - 2] == RTS_OPCODE:
            return "rts_delay"
        if self.bytes[offset + size - 2:offset + size] == RTS_OPCODE:
            return "rts_only"
        return "none"


class Intervals:
    """Sorted interval index answering "which body contains this address"."""

    def __init__(self, pairs):
        ordered = sorted(pairs)
        self.starts = [start for start, _ in ordered]
        self.ends = [end for _, end in ordered]
        self.prefix_argmax = []
        best = -1
        for index, end in enumerate(self.ends):
            if best < 0 or end > self.ends[best]:
                best = index
            self.prefix_argmax.append(best)

    def container(self, address: int) -> int | None:
        """Start of the widest body that begins before `address` and covers it."""
        index = bisect.bisect_left(self.starts, address)
        if index == 0:
            return None
        widest = self.prefix_argmax[index - 1]
        return self.starts[widest] if self.ends[widest] > address else None

    def starts_inside(self, address: int, end: int) -> int:
        """Number of bodies that start strictly after `address` and before `end`."""
        first = bisect.bisect_right(self.starts, address)
        last = bisect.bisect_left(self.starts, end)
        return max(0, last - first)


RETURNS = ("rts_delay", "rts_only")


def classify_unit_only(*, container: int | None, inner_starts: int,
                       inner_manifest_starts: int, unit_return: str) -> str:
    """One label per unit-only body; containment outranks the return at its end."""
    if container is not None:
        return "interior_fragment"
    if inner_starts or inner_manifest_starts:
        return "over_merge"
    if unit_return in RETURNS:
        return "function_boundary"
    return "data_or_pool"


def classify_size_mismatch(*, manifest_return: str, unit_return: str) -> str:
    """Say which declared end carries return evidence; `delta` = unit minus manifest size."""
    if manifest_return == "unreadable" or unit_return == "unreadable":
        return "bytes_unavailable"
    manifest_proven = manifest_return in RETURNS
    unit_proven = unit_return in RETURNS
    if manifest_proven and unit_proven:
        return "both_ends_are_returns"
    if manifest_proven:
        return "manifest_end_is_return"
    if unit_proven:
        return "unit_end_is_return"
    return "no_return_evidence"


def is_unit_over_merge(*, delta: int, manifest_return: str) -> bool:
    """The unit range runs past a proven manifest return: it swallowed the next body."""
    return delta > 0 and manifest_return in RETURNS


def is_manifest_overshoot(*, delta: int, manifest_return: str, unit_return: str) -> bool:
    """The manifest declares past a proven unit return: its size is too large."""
    return delta < 0 and manifest_return not in RETURNS and unit_return in RETURNS


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--unit-functions", type=pathlib.Path,
                        default=ROOT / "build/recomp-docker/games/kofxi/gen/kofxi.functions.json")
    parser.add_argument("--manifest", type=pathlib.Path,
                        default=ROOT / "docs/decomp/kofxi/function_manifest.json")
    parser.add_argument("--rom", type=pathlib.Path, default=DEFAULT_IMAGE,
                        help="decrypted image the addresses refer to")
    parser.add_argument("--image-base", type=lambda value: int(value, 0),
                        default=None,
                        help="address of the image's first byte; defaults to the "
                             "manifest's image_base")
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()

    if not args.rom.is_file():
        raise ValueError(f"decrypted image missing: {args.rom} (see `make verify-rom`); "
                         "the rts+delay ending cannot be classified without it")

    document = json.loads(args.manifest.read_text(encoding="utf-8"))
    image_base = args.image_base
    if image_base is None:
        if not document.get("image_base"):
            raise ValueError("manifest has no image_base; pass --image-base")
        image_base = int(document["image_base"], 16)
    image = Image(args.rom, image_base)

    unit = json.loads(args.unit_functions.read_text(encoding="utf-8"))["functions"]
    by_entry = {int(row["entry"], 16): row for row in unit}
    if len(by_entry) != len(unit):
        raise ValueError("duplicate unit entries")
    named = [entry for entry, row in by_entry.items() if not row["name"].startswith("fn_")]

    raw = document["functions"]
    manifest = {int(key, 16): value for key, value in raw.items()}
    if len(manifest) != len(raw):
        raise ValueError("duplicate manifest keys after normalization")
    uppercase = [key for key in raw if key != key.lower()]

    present = sorted(set(manifest) & set(by_entry))
    absent_from_unit = sorted(set(manifest) - set(by_entry))
    unit_only = sorted(set(by_entry) - set(manifest))

    starts = sorted(by_entry)

    def container(address: int):
        index = bisect.bisect_right(starts, address) - 1
        if index < 0:
            return None
        entry = starts[index]
        row = by_entry[entry]
        if int(row["entry"], 16) <= address < int(row["end"], 16):
            return entry
        return None

    size_mismatches = []
    for entry in present:
        expected = manifest[entry].get("body_size_bytes")
        emitted = int(by_entry[entry]["end"], 16) - int(by_entry[entry]["entry"], 16)
        if expected is not None and expected != emitted:
            manifest_return = image.return_kind(entry, expected)
            unit_return = image.return_kind(entry, emitted)
            delta = emitted - expected
            size_mismatches.append({
                "address": f"0x{entry:08x}",
                "manifest": expected,
                "unit": emitted,
                "delta": delta,
                "class": classify_size_mismatch(manifest_return=manifest_return,
                                                unit_return=unit_return),
                "manifest_end": manifest_return,
                "unit_end": unit_return,
                "manifest_overshoot": is_manifest_overshoot(delta=delta,
                    manifest_return=manifest_return, unit_return=unit_return),
                "unit_over_merge": is_unit_over_merge(delta=delta,
                    manifest_return=manifest_return),
            })
    size_mismatches.sort(key=lambda row: -abs(row["delta"]))

    unit_intervals = Intervals((entry, int(row["end"], 16)) for entry, row in by_entry.items())
    manifest_intervals = Intervals(
        (entry, entry + row["body_size_bytes"]) for entry, row in manifest.items()
        if row.get("body_size_bytes"))
    unit_only_classes = {}
    unit_only_manifest_container = {}
    for entry in unit_only:
        end = int(by_entry[entry]["end"], 16)
        unit_only_classes[entry] = classify_unit_only(
            container=unit_intervals.container(entry),
            inner_starts=unit_intervals.starts_inside(entry, end),
            inner_manifest_starts=manifest_intervals.starts_inside(entry, end),
            unit_return=image.return_kind(entry, end - entry))
        unit_only_manifest_container[entry] = manifest_intervals.container(entry)
    class_counts = Counter(unit_only_classes.values())
    class_bytes = Counter()
    for entry, label in unit_only_classes.items():
        class_bytes[label] += int(by_entry[entry]["end"], 16) - entry
    inside_manifest = sum(1 for value in unit_only_manifest_container.values() if value is not None)
    class_inside_manifest = Counter(unit_only_classes[entry] for entry, value
                                    in unit_only_manifest_container.items() if value is not None)
    mismatch_direction_class = Counter()
    for row in size_mismatches:
        mismatch_direction_class[("unit_longer" if row["delta"] > 0 else "unit_shorter",
                                  row["class"])] += 1
    manifest_end_by_source = defaultdict(Counter)
    exact_matches = 0
    for entry in present:
        size = manifest[entry].get("body_size_bytes")
        if not size:
            continue
        if size == int(by_entry[entry]["end"], 16) - entry:
            exact_matches += 1
        manifest_end_by_source[manifest[entry].get("body_size_source") or "unknown"][
            image.return_kind(entry, size)] += 1

    def window_counts(shift: int) -> list[dict]:
        manifest_counts = Counter(entry >> shift for entry in manifest)
        unit_counts = Counter(entry >> shift for entry in by_entry)
        manifest_bytes = defaultdict(int)
        unit_bytes = defaultdict(int)
        for entry, row in manifest.items():
            manifest_bytes[entry >> shift] += row.get("body_size_bytes") or 0
        for entry, row in by_entry.items():
            unit_bytes[entry >> shift] += int(row["end"], 16) - int(row["entry"], 16)
        windows = []
        for key in sorted(set(manifest_counts) | set(unit_counts)):
            windows.append({
                "window": f"0x{key << shift:08x}",
                "manifest": manifest_counts[key],
                "unit": unit_counts[key],
                "unit_only": unit_counts[key] - manifest_counts[key],
                "manifest_bytes": manifest_bytes[key],
                "unit_bytes": unit_bytes[key],
            })
        return windows

    report = {
        "scope": ("Static cross-check of the generated unit dispatch table against "
                  "function_manifest.json; no execution and no claim that every unit "
                  "body is a recoverable function."),
        "unit_functions": str(args.unit_functions),
        "manifest": str(args.manifest),
        "counts": {
            "unit": len(by_entry),
            "unit_named": len(named),
            "manifest": len(manifest),
            "present": len(present),
            "absent_from_unit": len(absent_from_unit),
            "unit_only": len(unit_only),
            "size_mismatches": len(size_mismatches),
            "manifest_uppercase_keys": len(uppercase),
        },
        "unit_only_by_origin": dict(Counter(by_entry[entry]["origin"] for entry in unit_only)),
        "manifest_absent_from_unit": [
            {"address": f"0x{entry:08x}",
             "manifest_size": manifest[entry].get("body_size_bytes"),
             "inside_unit": f"0x{container(entry):08x}" if container(entry) else None}
            for entry in absent_from_unit
        ],
        "size_mismatches": size_mismatches,
        "unit_only_windows_64k": window_counts(16),
        "unit_only_windows_4k": [row for row in window_counts(12) if row["unit_only"] > 0],
        "unit_only_addresses": [f"0x{entry:08x}" for entry in unit_only],
        "classification": {
            "image": str(args.rom),
            "image_base": f"0x{image_base:08x}",
            "method": ("interior_fragment: start lies inside another emitted body; "
                       "over_merge: range contains another unit start or manifest start; "
                       "function_boundary: no containment and the range ends in rts, "
                       "with or without its delay slot; data_or_pool: none of the above. "
                       "A tail call also ends without rts, so data_or_pool is a candidate, "
                       "not a verdict. Size mismatches name the end that carries return "
                       "evidence; `delta` is unit minus manifest size."),
            "unit_only": {
                "counts": {label: class_counts.get(label, 0) for label in UNIT_ONLY_CLASSES},
                "bytes": {label: class_bytes.get(label, 0) for label in UNIT_ONLY_CLASSES},
                "inside_manifest_body": inside_manifest,
                "inside_manifest_body_by_class": dict(class_inside_manifest),
                "by_origin_and_class": {
                    f"{origin}/{label}": count
                    for (origin, label), count in sorted(Counter(
                        (by_entry[entry]["origin"], label)
                        for entry, label in unit_only_classes.items()).items())},
                "examples": {label: [f"0x{entry:08x}" for entry in unit_only
                                     if unit_only_classes[entry] == label][:5]
                             for label in UNIT_ONLY_CLASSES},
            },
            "size_mismatches": {
                "counts": dict(Counter(row["class"] for row in size_mismatches)),
                "exact_matches": exact_matches,
                "manifest_end_by_source": {
                    source: dict(sorted(counts.items()))
                    for source, counts in sorted(manifest_end_by_source.items())},
                "by_direction_and_class": {
                    f"{direction}/{label}": count
                    for (direction, label), count in sorted(mismatch_direction_class.items())},
                "unit_over_merge": sum(row["unit_over_merge"] for row in size_mismatches),
                "manifest_overshoot": sum(row["manifest_overshoot"] for row in size_mismatches),
                "large": [row for row in size_mismatches
                          if row["unit_over_merge"] or row["manifest_overshoot"]][:20],
            },
        },
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"unit={len(by_entry)} manifest={len(manifest)} unit_only={len(unit_only)} "
          f"absent={len(absent_from_unit)} size_mismatch={len(size_mismatches)}")
    print("unit-only classes: " + ", ".join(
        f"{label}={class_counts.get(label, 0)}" for label in UNIT_ONLY_CLASSES))
    print("size-mismatch classes: " + ", ".join(
        f"{label}={count}" for label, count in
        sorted(Counter(row["class"] for row in size_mismatches).items())))
    for row in size_mismatches[:10]:
        print(f"  size {row['address']} manifest={row['manifest']} unit={row['unit']} "
              f"delta={row['delta']:+d} class={row['class']}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
