#!/usr/bin/env python3
"""Compare Section 10 extra payloads across selected character UNI files.

This is descriptive only.  It compares complete ``record.extra`` spans and
never interprets a byte window as a hitbox.  Exact SHA matches indicate shared
payload bytes, not necessarily identical runtime meaning.
"""
from __future__ import annotations

import argparse
import hashlib
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+", type=Path)
    ap.add_argument("--flags", nargs="+", type=lambda s: int(s, 0),
                    default=[0x0034, 0x8000, 0x8011, 0x8034, 0x8064,
                             0xC000, 0xC011, 0x0077])
    ap.add_argument("--top", type=int, default=8)
    args = ap.parse_args()

    by_file: dict[str, dict[int, list[tuple[str, int, int, bytes]]]] = {}
    for path in args.files:
        rows: dict[int, list[tuple[str, int, int, bytes]]] = defaultdict(list)
        uni = UNIFile.parse(path.read_bytes())
        sec10 = uni.sections.get(10)
        if sec10 is None:
            print(f"{path.name}: no Section 10", file=sys.stderr)
            continue
        for anim in parse_animation_table(sec10.data):
            for seq, record in enumerate(anim.records):
                if record.extra and record.xflags in args.flags:
                    rows[record.xflags].append(
                        (hashlib.sha256(record.extra).hexdigest(),
                         anim.anim_id, seq, record.extra))
        by_file[path.name] = rows

    print("# UNI extra family comparison")
    print("Files: " + ", ".join(by_file))
    for flag in args.flags:
        present = [(name, rows.get(flag, [])) for name, rows in by_file.items()
                   if rows.get(flag)]
        if not present:
            continue
        print(f"\n## xflags=0x{flag:04X}")
        all_hashes: dict[str, set[str]] = defaultdict(set)
        for name, rows in present:
            lengths = Counter(len(raw) for _, _, _, raw in rows)
            hashes = Counter(digest for digest, _, _, _ in rows)
            for digest in hashes:
                all_hashes[digest].add(name)
            common = sum(1 for digest in hashes if len(all_hashes[digest]) > 1)
            # ``common`` is intentionally reported after the global pass below;
            # this first line only describes this file.
            print(f"- {name}: records={len(rows)}, unique={len(hashes)}, "
                  f"lengths={dict(sorted(lengths.items()))}")
        shared = [(digest, names) for digest, names in all_hashes.items()
                  if len(names) > 1]
        # Rebuild cross-file membership from all rows (the first pass has all
        # files already loaded, so this is deterministic and inexpensive).
        memberships: dict[str, set[str]] = defaultdict(set)
        examples: dict[str, tuple[int, int, bytes]] = {}
        for name, rows in present:
            for digest, anim, seq, raw in rows:
                memberships[digest].add(name)
                examples.setdefault(digest, (anim, seq, raw))
        shared = sorted(((digest, names) for digest, names in memberships.items()
                         if len(names) > 1),
                        key=lambda item: (-len(item[1]), item[0]))
        print(f"shared_exact_payloads={len(shared)}")
        for digest, names in shared[:args.top]:
            anim, seq, raw = examples[digest]
            print(f"  {len(names)} files {','.join(sorted(names))}: "
                  f"len={len(raw)} sha={digest[:12]} example={anim}/{seq} "
                  f"{raw[:24].hex(' ')}")
        unique = sum(1 for names in memberships.values() if len(names) == 1)
        print(f"file_specific_exact_payloads={unique}")
        specific = sorted(
            ((digest, next(iter(names))) for digest, names in memberships.items()
             if len(names) == 1),
            key=lambda item: (item[1], item[0]))
        for digest, name in specific[:args.top]:
            anim, seq, raw = examples[digest]
            print(f"  specific {name}: len={len(raw)} sha={digest[:12]} "
                  f"example={anim}/{seq} {raw[:24].hex(' ')}")


if __name__ == "__main__":
    main()
