#!/usr/bin/env python3
"""Gibt pro Aktion Basisschaden und Hitstun eines Charakters aus den UNI-Daten aus.

Rein statisch: liest nur fs_extracted/<char>.UNI, startet weder Emulator noch Recomp.
Nutzt die vorhandenen Parser-Funktionen base_damage_per_action / hitstun_per_action
aus src/pal_uni_parser.py.

    python scripts/dump_char_damage_table.py oswald
    python scripts/dump_char_damage_table.py oswald --attacks-only --wiki
    python scripts/dump_char_damage_table.py --all --attacks-only

Ausgabe: artifacts/damage_tables/<char>.csv (artifacts/ ist in .gitignore).

Hinweise zur Interpretation (laut scripts/uni_combat_tables.py und
scripts/measure_damage_formula.py):
  * base    = Feld 2 des Parameter-Records der Aktion ("Basisschaden" / Guide "Dmg").
              Der echte Schaden ist trunc(base * (P + R) / 100) mit P = Parameterbyte
              des Empfaengers und R = Zufallsterm -4..+4. Er schwankt also.
  * ch_dmg  = Feld 3 des Records (category 1 der Damage-Funktion). Entspricht
              Guide "C-Dmg" (Counter-Hit Damage) -- statisch bestaetigt gegen
              Ralfs Short-List, inkl. Extremfall 236236E (65/120, instant K.O.
              on CH). Kein Multiplikator auf base, ein eigener Wert.
  * g_dmg   = Feld 8 des Records (category 2). Entspricht Guide "G-Dmg"
              (Guard/Block Damage) -- per Runtime-Trace bestaetigt.
  * hitstun = Feld 6 minus 1. Die Formel wurde nur an Ash und Shen Woo gemessen.
  * Aktionen ohne Angriff haben oft base = 0; --attacks-only blendet sie aus.
"""
from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def load(root: Path):
    sys.path.insert(0, str(root / "src"))
    sys.path.insert(0, str(root / "scripts"))
    from pal_uni_parser import (UNIFile, base_damage_per_action,  # noqa: E402
                                counter_hit_damage_per_action, damage_record_table,
                                guard_damage_per_action, hitstun_per_action)
    from uni_combat_tables import NAME_TO_ID, ROSTER_NAMES, UNI_FILES  # noqa: E402
    try:
        from uni_editor import ACTION_LABELS, COMMON_ACTION_LABELS  # noqa: E402
    except Exception:  # z.B. fehlendes tkinter: Namen sind optional
        ACTION_LABELS, COMMON_ACTION_LABELS = {}, {}
    return (UNIFile, base_damage_per_action, counter_hit_damage_per_action,
            damage_record_table, guard_damage_per_action, hitstun_per_action,
            NAME_TO_ID, ROSTER_NAMES, UNI_FILES, ACTION_LABELS, COMMON_ACTION_LABELS)


def rows_for(root: Path, name: str, attacks_only: bool):
    (UNIFile, base_fn, ch_fn, record_fn, guard_fn, stun_fn, name_to_id, _roster,
     uni_files, action_labels, common_labels) = load(root)
    char_id = name_to_id[name]
    uni = UNIFile.parse((root / "fs_extracted" / uni_files[char_id]).read_bytes())
    records = record_fn(uni)
    damage = base_fn(uni)
    ch_damage = ch_fn(uni)
    guard_damage = guard_fn(uni)
    stun = stun_fn(uni)
    labels = action_labels.get(char_id, {})
    rows = []
    for action, record in enumerate(records):
        base, hitstun = damage[action], stun[action]
        if base is None:
            continue
        if attacks_only and base == 0:
            continue
        label = labels.get(action) or common_labels.get(action, "")
        rows.append({"action_id": action, "name": label, "record": record,
                     "base_damage": base, "ch_damage": ch_damage[action],
                     "guard_damage": guard_damage[action], "hitstun": hitstun})
    return rows


def write_csv(path: Path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(
            fh, fieldnames=["action_id", "name", "record", "base_damage",
                            "ch_damage", "guard_damage", "hitstun"])
        writer.writeheader()
        writer.writerows(rows)


def wiki_table(rows) -> str:
    lines = ['{| class="wikitable"',
             "! Action ID !! Name !! Record !! Dmg !! C-Dmg !! G-Dmg !! Hitstun"]
    for row in rows:
        lines.append("|-")
        lines.append(f"| {row['action_id']} || {row['name']} || {row['record']} "
                     f"|| {row['base_damage']} || {row['ch_damage']} "
                     f"|| {row['guard_damage']} || {row['hitstun']}")
    lines.append("|}")
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("character", nargs="?", help="z.B. oswald (siehe --list)")
    ap.add_argument("--all", action="store_true", help="alle 40 Charaktere")
    ap.add_argument("--list", action="store_true", help="Charakternamen anzeigen")
    ap.add_argument("--attacks-only", action="store_true", help="nur Aktionen mit base > 0")
    ap.add_argument("--wiki", action="store_true", help="zusaetzlich MediaWiki-Tabelle ausgeben")
    ap.add_argument("--out-dir", type=Path, default=None)
    ap.add_argument("--root", type=Path, default=ROOT, help="Repo-Wurzel (Standard: automatisch)")
    args = ap.parse_args()

    roster = load(args.root)[7]
    if args.list:
        print(", ".join(roster))
        return 0
    names = roster if args.all else [args.character]
    if names == [None]:
        ap.error("Charakter angeben oder --all / --list benutzen")
    out_dir = args.out_dir or (args.root / "artifacts" / "damage_tables")

    for name in names:
        if name not in roster:
            ap.error(f"unbekannter Charakter: {name} (siehe --list)")
        rows = rows_for(args.root, name, args.attacks_only)
        path = out_dir / f"{name}.csv"
        write_csv(path, rows)
        print(f"{name}: {len(rows)} Aktionen -> {path}")
        if args.wiki and len(names) == 1:
            print()
            print(wiki_table(rows))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
