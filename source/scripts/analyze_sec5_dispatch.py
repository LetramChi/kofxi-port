#!/usr/bin/env python3
"""Analiza la tabla de despacho de Sección 5 (actionID -> Sección 4) de
todo el roster, buscando dos patrones encontrados 2026-08-23
(`docs/architecture/formats/uni-animations.md` §3.5.1/§3.5.2,
`docs/plans/plan_debugging_runtime.md` §12.13):

1. Registros con `tipo=0` ("no despachar por input directo") pero con
   `entry` real (no cero) - el ETL del webapp los salta
   (`webapp/kofxi_web/etl/extractors.py`, `if typ == 0: continue`), pero
   pueden tener animación propia y completa (ej. Germinal fase de
   conexión de Ash, actionID 209) o compartir animación con un
   actionID "hermano" visible (ej. Brumaire HK de Ash, actionID 177,
   comparte animación con Brumaire HP/176).
2. El patrón mucho más grande y sin resolver: qué fracción de las
   animaciones de Sección 10 de cada personaje no son alcanzables desde
   NINGÚN actionID de Sección 5 (ni visible ni oculto) - ronda el
   65-70% en todo el roster, incluye las cajas de ataque más grandes de
   cada personaje en varios casos (ej. Shen Woo animID 711/586).

Uso:
    python3 scripts/analyze_sec5_dispatch.py            # resumen de los 40
    python3 scripts/analyze_sec5_dispatch.py 0x02        # detalle de un personaje (Shen Woo)

Requiere el venv del webapp por `CHAR_NAMES`/parsers de `extractors.py`:
    webapp/.venv/bin/python scripts/analyze_sec5_dispatch.py
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "webapp"))
from pal_uni_parser import UNIFile  # noqa: E402
from kofxi_web.etl.extractors import (  # noqa: E402
    discover_characters, parse_sec5_dispatch, parse_sec4_animids,
    parse_animation_table, CHAR_NAMES,
)

FS_EXTRACTED = ROOT / "fs_extracted"


def analyze_character(idx, uni_path):
    with open(uni_path, "rb") as f:
        data = f.read()
    uni = UNIFile.parse(data)
    dispatch = parse_sec5_dispatch(uni.sections[5].data)
    entry_anims = parse_sec4_animids(uni.sections[4].data)
    anims = parse_animation_table(uni.sections[10].data)

    reachable = set()
    hidden = []  # (actionID, entry, animIDs propios, comparte_con_hermano)
    for act, (entry, t, slot) in enumerate(dispatch):
        a = entry_anims[entry] if entry < len(entry_anims) else []
        if t != 0:
            reachable.update(a)
        elif entry != 0:
            reachable.update(a)
            twin = entry_anims[entry - 1] if 0 <= entry - 1 < len(entry_anims) else []
            hidden.append((act, entry, a, bool(set(a) & set(twin))))

    all_ids = set(a.anim_id for a in anims)
    orphaned = sorted(all_ids - reachable)
    return {
        "dispatch": dispatch, "entry_anims": entry_anims,
        "total_anims": len(all_ids), "reachable": len(reachable & all_ids),
        "orphaned": orphaned, "hidden": hidden,
    }


def main():
    chars = discover_characters(str(FS_EXTRACTED))
    if len(sys.argv) > 1:
        want = int(sys.argv[1], 16)
        idx, pal_path, uni_path = next(c for c in chars if c[0] == want)
        r = analyze_character(idx, uni_path)
        name = CHAR_NAMES.get(idx, f"0x{idx:02X}")
        print(f"{name} (0x{idx:02X})")
        print(f"  animaciones: {r['total_anims']} totales, "
              f"{r['reachable']} alcanzables, "
              f"{len(r['orphaned'])} huérfanas "
              f"({100*len(r['orphaned'])/r['total_anims']:.0f}%)")
        print(f"  registros tipo=0 con entry real: {len(r['hidden'])}")
        for act, entry, a, shares in r["hidden"]:
            tag = "comparte con hermano" if shares else "ANIMACIÓN PROPIA"
            print(f"    actionID={act:4d} entry={entry:4d} anims={a} ({tag})")
        print(f"  primeras 30 animaciones huérfanas: {r['orphaned'][:30]}")
        return

    print(f"{len(chars)} personajes")
    for idx, pal_path, uni_path in chars:
        r = analyze_character(idx, uni_path)
        name = CHAR_NAMES.get(idx, f"0x{idx:02X}")
        pct = 100 * len(r["orphaned"]) / r["total_anims"]
        own = sum(1 for *_, shares in r["hidden"] if not shares)
        print(f"0x{idx:02X} {name:25s}: anims={r['total_anims']:4d} "
              f"huérfanas={len(r['orphaned']):4d} ({pct:.0f}%)  "
              f"tipo0_con_entry={len(r['hidden']):2d} (propias={own})")


if __name__ == "__main__":
    main()
