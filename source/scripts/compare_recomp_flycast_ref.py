#!/usr/bin/env python3
"""Compara el tramo de equipo (orden, KO, relevo y resultado) del recomp con el original.

Lee dos registros:

  * el del recomp, `events.ndjson` de una captura de arcade
    (`recomp/devices/versus.cpp`, eventos `kind=frame`), que desde el 19 de octubre
    publica el bloque `teams[]` con los mismos campos que el original;
  * el de la referencia del ROM en Flycast (`scripts/flycast_ref_log.py`,
    eventos `kind=sample`).

Los dos hablan de la misma máquina pero no comparten base de tiempos (el original
se muestrea a ~60 Hz sobre el reloj del host y el recomp numera vblank de invitado),
así que la comparación es **de dominio**: se empareja la k-ésima aparición
contigua de cada escena y se contrastan los campos que no dependen del instante
(tabla de orden, personajes, `human`, `size`, líder, `gate`, banderas de resultado)
y la secuencia de KO/relevo (el `point` y los cortes de salud dentro del combate).

Uso:
    python scripts/compare_recomp_flycast_ref.py \
        artifacts/arcade-runs/<recomp>/events.ndjson \
        artifacts/flycast-ref/<orig>/events.ndjson

Autocomprobación (traduce el propio registro del recomp al esquema de Flycast y
comprueba que el comparador lo declara idéntico; no usa ni necesita el original):
    python scripts/compare_recomp_flycast_ref.py --self-test \
        artifacts/arcade-runs/<recomp>/events.ndjson

Límite: la corrida de referencia que existe (`flycast-ref/session1`) se jugó a
mano, **no** replay con los mismos inputs, así que la comparación es de dominio y
no frame a frame. Mismo límite que docs/research/runtime/flycast-original-ref-2026-10-18.md.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

KO_HEALTH = 0xFFFF  # la tabla de equipo marca al miembro caído con 0xFFFF


def load_recomp(path: Path) -> list[dict]:
    states = []
    for line in path.open(encoding="utf-8"):
        try:
            entry = json.loads(line)
        except json.JSONDecodeError:
            continue
        if entry.get("kind") != "frame":
            continue
        teams = entry.get("teams") or [None, None]
        scene = entry["scene"] & 0xFFFFFFFF
        states.append({
            "key": entry["frame"],
            "scene": scene, "scene_cur": scene & 0xFFFF, "scene_prev": scene >> 16,
            "scene_counter": entry.get("scene_counter"),
            "clock": entry.get("clock_real"),
            "sel_phase": entry.get("sel_phase"),
            "order_phase": entry.get("order_phase"),
            "result": {"side_bits": entry["result"]["side_bits"], "rank": entry["result"]["rank"]},
            "gate": entry["result"].get("gate"),
            "p1": teams[0] if len(teams) > 0 else None,
            "p2": teams[1] if len(teams) > 1 else None,
        })
    return states


def load_flycast(path: Path) -> list[dict]:
    states = []
    for line in path.open(encoding="utf-8"):
        try:
            entry = json.loads(line)
        except json.JSONDecodeError:
            continue
        if entry.get("kind") != "sample":
            continue
        states.append({
            "key": entry.get("n"),
            "scene": entry["scene"], "scene_cur": entry["scene_cur"], "scene_prev": entry["scene_prev"],
            "scene_counter": entry.get("scene_counter"),
            "clock": entry.get("clock"),
            "sel_phase": entry.get("sel_phase"),
            "order_phase": entry.get("order_phase"),
            "result": entry.get("result"),
            "gate": entry.get("gate"),
            "p1": entry.get("p1"), "p2": entry.get("p2"),
        })
    return states


def scene_chain(states: list[dict]) -> list[tuple[int, int]]:
    """Pares (anterior, actual) en cada cambio del word de escena."""
    out = []
    last = None
    for st in states:
        if st["scene"] != last:
            out.append((st["scene_prev"], st["scene_cur"]))
            last = st["scene"]
    return out


def runs(states: list[dict]) -> list[dict]:
    """Apariciones contiguas de una misma escena, en orden."""
    out = []
    for st in states:
        if out and out[-1]["scene_cur"] == st["scene_cur"]:
            out[-1]["last"] = st
            out[-1]["count"] += 1
        else:
            out.append({"scene_cur": st["scene_cur"], "first": st, "last": st, "count": 1})
    return out


def phase_transitions(states: list[dict], field: str) -> list:
    """Valores observados al cambiar de fase; repeticiones y ausencias se omiten."""
    out = []
    for state in states:
        value = state.get(field)
        if value is not None and (not out or out[-1] != value):
            out.append(value)
    return out


def side_domain(p: dict | None) -> dict | None:
    if not p:
        return None
    return {
        "order": list(p.get("order", [])),
        "chars": [c.get("char_id") for c in p.get("chars", [])],
        "human": p.get("human"),
        "size": p.get("size"),
        "leader": p.get("leader"),
    }


def ko_sequence(states: list[dict], side: int) -> dict:
    """Dentro de las apariciones de combate (0x0303): en qué orden caen los
    miembros (`point` del lado) y qué `point` recorre el relevo."""
    key = f"p{side + 1}"
    points: list[int] = []
    kos: list[dict] = []
    last_health: list[int] | None = None
    for st in states:
        if st["scene_cur"] != 0x0303:
            continue
        p = st.get(key)
        if not p:
            continue
        point = p.get("point")
        if point is not None and (not points or points[-1] != point):
            points.append(point)
        health = [c.get("health") for c in p.get("chars", [])]
        if last_health is not None:
            for slot, value in enumerate(health):
                if slot < len(last_health) and last_health[slot] != KO_HEALTH and value == KO_HEALTH:
                    kos.append({"slot": slot, "key": st["key"]})
        last_health = health
    return {"points": points, "kos": kos}


def fmt(value) -> str:
    return json.dumps(value, ensure_ascii=False)


def compare(recomp: list[dict], flycast: list[dict], out=sys.stdout, *,
            require_phase_observations: bool = True) -> int:
    ok = True
    rc = scene_chain(recomp)
    fc = scene_chain(flycast)
    out.write(f"Escenas: recomp {len(rc)} transiciones, referencia {len(fc)}\n")
    out.write(f"  recomp   : {' '.join(f'{p:#06x}->{c:#06x}' for p, c in rc)}\n")
    out.write(f"  referencia: {' '.join(f'{p:#06x}->{c:#06x}' for p, c in fc)}\n")
    rf, ff = runs(recomp), runs(flycast)
    out.write(f"  tramos contiguos: recomp {len(rf)}, referencia {len(ff)}\n")
    if [cur for _, cur in rc] == [cur for _, cur in fc]:
        out.write("  cadena de escenas: COINCIDE\n")
    else:
        ok = False
        out.write("  cadena de escenas: DIVERGE\n")

    out.write("\nFases de selección/orden:\n")
    for field in ("sel_phase", "order_phase"):
        r_phase = phase_transitions(recomp, field)
        f_phase = phase_transitions(flycast, field)
        if not r_phase and not f_phase:
            out.write(f"  {field}: sin observaciones en ambos\n")
            if require_phase_observations:
                ok = False
        elif r_phase != f_phase:
            ok = False
            out.write(f"  {field}: recomp {fmt(r_phase)} vs referencia {fmt(f_phase)} DIVERGE\n")
        else:
            out.write(f"  {field}: COINCIDE {fmt(r_phase)}\n")

    out.write("\nDominio por tramo (k-ésima aparición):\n")
    for index, (r, f) in enumerate(zip(rf, ff)):
        header = f"  [{index:02d}] {r['scene_cur']:#06x}"
        if r["scene_cur"] != f["scene_cur"]:
            ok = False
            out.write(f"{header}: recomp {r['scene_cur']:#06x} vs referencia {f['scene_cur']:#06x} DIVERGE\n")
            continue
        fields = []
        for side in ("p1", "p2"):
            a, b = side_domain(r["first"].get(side)), side_domain(f["first"].get(side))
            if a != b:
                ok = False
                fields.append(f"{side}: recomp {fmt(a)} vs referencia {fmt(b)}")
        for name in ("gate",):
            a, b = r["first"].get(name), f["first"].get(name)
            if a is not None and b is not None and a != b:
                ok = False
                fields.append(f"{name}: {a} vs {b}")
        ra, rb = r["first"].get("result"), f["first"].get("result")
        if ra and rb and ra != rb:
            ok = False
            fields.append(f"result: {fmt(ra)} vs {fmt(rb)}")
        if fields:
            out.write(f"{header}: {len(fields)} diferencia(s)\n")
            for line in fields:
                out.write(f"        {line}\n")
        else:
            out.write(f"{header}: coincide ({r['count']} vs {f['count']} muestras)\n")
    if len(rf) != len(ff):
        ok = False
        out.write(f"  tramos: recomp {len(rf)} vs referencia {len(ff)} (longitud distinta)\n")

    out.write("\nKO y relevo (dentro de los tramos 0x0303):\n")
    for side in (1, 2):
        r, f = ko_sequence(recomp, side - 1), ko_sequence(flycast, side - 1)
        out.write(f"  P{side} recomp   : point recorre {r['points']}, caídas {[k['slot'] for k in r['kos']]}\n")
        out.write(f"  P{side} referencia: point recorre {f['points']}, caídas {[k['slot'] for k in f['kos']]}\n")
        if r["points"] != f["points"]:
            ok = False
            out.write(f"  P{side}: secuencia de point DIVERGE\n")
        r_kos = [ko["slot"] for ko in r["kos"]]
        f_kos = [ko["slot"] for ko in f["kos"]]
        if r_kos != f_kos:
            ok = False
            out.write(f"  P{side}: secuencia de KO DIVERGE\n")
    out.write("\n" + ("RESULTADO: dominio coincidente\n" if ok else "RESULTADO: hay divergencias\n"))
    return 0 if ok else 1


def synthesize_flycast(states: list[dict], dest: Path) -> None:
    """Escribe el registro del recomp con los nombres de campo de Flycast.

    Es una autocomprobación del comparador, no una referencia: los valores son los
    del propio recomp.
    """
    with dest.open("w", encoding="utf-8") as out:
        out.write(json.dumps({"kind": "header", "version": 1, "mode": "synthetic-round-trip"}) + "\n")
        for st in states:
            sample = {
                "kind": "sample", "n": st["key"],
                "scene": st["scene"], "scene_cur": st["scene_cur"], "scene_prev": st["scene_prev"],
                "scene_counter": st["scene_counter"], "clock": st["clock"],
                "sel_phase": st["sel_phase"], "order_phase": st["order_phase"],
                "result": st["result"], "gate": st["gate"],
                "p1": st["p1"], "p2": st["p2"],
            }
            out.write(json.dumps(sample) + "\n")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("recomp", type=Path, help="events.ndjson de la captura de arcade del recomp")
    parser.add_argument("reference", type=Path, nargs="?", help="events.ndjson de Flycast del original")
    parser.add_argument("--self-test", action="store_true",
                        help="traduce el registro del recomp al esquema de Flycast y lo compara consigo mismo")
    args = parser.parse_args()

    if not args.recomp.is_file():
        print(f"ERROR: falta {args.recomp}", file=sys.stderr)
        return 2
    recomp = load_recomp(args.recomp)
    if not recomp:
        print(f"ERROR: sin eventos kind=frame en {args.recomp}", file=sys.stderr)
        return 2

    if args.self_test:
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            synth = Path(tmp) / "flycast-round-trip.ndjson"
            synthesize_flycast(recomp, synth)
            flycast = load_flycast(synth)
        print("Autocomprobación: recomp traducido al esquema de Flycast")
        code = compare(recomp, flycast, require_phase_observations=False)
        print("(autocomprobación del comparador; no acredita nada del original)" if code == 0
              else "(el comparador no es estable: revisar)", file=sys.stderr)
        return 0 if code == 0 else 1

    if args.reference is None:
        print("ERROR: falta la referencia o --self-test", file=sys.stderr)
        return 2
    if not args.reference.is_file():
        print(f"ERROR: falta {args.reference}", file=sys.stderr)
        return 2
    flycast = load_flycast(args.reference)
    if not flycast:
        print(f"ERROR: sin eventos kind=sample en {args.reference}", file=sys.stderr)
        return 2
    return compare(recomp, flycast)


if __name__ == "__main__":
    raise SystemExit(main())
