#!/usr/bin/env python3
"""Reduce una captura de uni_probe a un fixture que el arnes de equivalencia puede cargar.

El arnes compara C levantado contra el SH-4 original, pero hasta ahora solo sabia
sembrar ceros. Un objeto de ceros no es un estado que el juego produzca: dos
funciones ya quedaron sin verificar por eso, y una tercera ni siquiera terminaba.
Esto extrae un estado real.

    python3 scripts/export_uni_fixture.py artifacts/uni-decomp/ash-normal/x86-obj

Escribe <captura>/fixture.txt con la base y los bytes del objeto, mas la base de
cada seccion UNI. Los sec*.bin ya estan en el directorio de captura y el arnes los
lee de ahi, asi que el fixture se queda en unos pocos KB en vez de arrastrar 250 KB
de secciones en hexadecimal. El formato es por lineas, no JSON, porque lo consume
C++ y un parser de JSON a mano no compensa.

El fixture contiene datos del juego: vive junto a la captura, bajo artifacts/, que
esta en .gitignore.
"""
import argparse
import hashlib
import json
import pathlib
import sys

SECTIONS = (4, 5, 10, 11, 19)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("capture", type=pathlib.Path, help="directorio de captura")
    ap.add_argument("--object", type=lambda s: int(s, 0), default=None,
                    help="direccion del actor; por defecto el primero que aparezca")
    ap.add_argument("--snapshot", type=int, default=-1,
                    help="indice de instantanea de ese actor (default: la ultima)")
    ap.add_argument("--out", type=pathlib.Path, default=None)
    args = ap.parse_args()

    events = args.capture / "events.ndjson"
    metadata_path = args.capture / "metadata.json"
    if not events.is_file():
        sys.exit(f"error: no existe {events}")
    if not metadata_path.is_file():
        sys.exit(f"error: no existe {metadata_path}; no se puede comprobar el hash UNI")
    try:
        metadata = json.loads(metadata_path.read_text())
    except (OSError, json.JSONDecodeError) as exc:
        sys.exit(f"error: metadata.json invalido: {exc}")

    snapshots, mappings = {}, {}
    with events.open() as f:
        for line in f:
            if '"object"' not in line and '"mapping"' not in line:
                continue
            e = json.loads(line)
            if e.get("kind") == "object":
                snapshots.setdefault(e["object"], []).append(e)
            elif e.get("kind") == "mapping":
                mappings.setdefault(e.get("frame"), {}).setdefault(e["section"], []).append(e)

    if not snapshots:
        sys.exit("error: la captura no tiene eventos 'object'. "
                 "Hace falta un kofxi_boot con el sampler de objeto completo.")
    target = args.object if args.object is not None else sorted(snapshots)[0]
    if target not in snapshots:
        sys.exit(f"error: no hay instantaneas de {target:#x}; "
                 f"hay de {[hex(k) for k in sorted(snapshots)]}")
    try:
        chosen = snapshots[target][args.snapshot]
    except IndexError:
        sys.exit(f"error: snapshot {args.snapshot} fuera de rango para {target:#x} ({len(snapshots[target])} disponibles)")

    frame = chosen.get("frame")
    frame_mappings = mappings.get(frame, {})
    missing = [s for s in SECTIONS if s not in frame_mappings]
    if missing:
        sys.exit(f"error: el frame {frame} no contiene mappings de seccion {missing}")
    object_bytes = chosen.get("bytes", "")
    try:
        length = int(chosen["length"])
        object_base = int(target)
        if length <= 0 or len(object_bytes) != length * 2:
            raise ValueError("longitud/hex no coinciden")
        bytes.fromhex(object_bytes)
        if object_base < 0x8C000000 or object_base + length > 0x8D000000:
            raise ValueError("actor fuera de RAM guest")
    except (KeyError, TypeError, ValueError) as exc:
        sys.exit(f"error: snapshot de actor invalido: {exc}")

    files = {}
    ranges = [(object_base & 0xFFFFFF, (object_base & 0xFFFFFF) + length, "actor")]
    for section in SECTIONS:
        candidates = frame_mappings[section]
        if len(candidates) != 1:
            sys.exit(f"error: {len(candidates)} mappings contradictorios para Sec{section} en frame {frame}")
        mapping = candidates[0]
        path = args.capture / f"sec{section}.bin"
        if not path.is_file():
            sys.exit(f"error: falta {path}")
        raw = path.read_bytes()
        meta_section = metadata.get("sections", {}).get(str(section), {})
        if not meta_section:
            sys.exit(f"error: metadata.json no declara Sec{section}")
        if meta_section.get("length") != len(raw) or meta_section.get("sha256") != hashlib.sha256(raw).hexdigest():
            sys.exit(f"error: Sec{section} no coincide con el hash/longitud registrado")
        base = int(mapping["ram_offset"]) | 0x8C000000
        map_length = int(mapping["length"])
        if mapping.get("match") != "full-bytes" or map_length != len(raw) or not raw:
            sys.exit(f"error: Sec{section} no tiene mapping full-bytes coherente en frame {frame}")
        if base < 0x8C000000 or base + map_length > 0x8D000000:
            sys.exit(f"error: Sec{section} excede el espacio RAM guest")
        lo, hi = base & 0xFFFFFF, (base & 0xFFFFFF) + map_length
        if hi > 0x1000000 or any(lo < end and start < hi for start, end, _ in ranges):
            sys.exit(f"error: rango de Sec{section} fuera de RAM o solapado")
        ranges.append((lo, hi, f"Sec{section}"))
        files[section] = (base, path.name, hashlib.sha256(raw).hexdigest())

    lines = [f"# fixture de {args.capture.resolve()}",
             f"# actor {target:#010x}, frame {frame}",
             f"# source_events_sha256 {hashlib.sha256(events.read_bytes()).hexdigest()}",
             f"# source_metadata_sha256 {hashlib.sha256(metadata_path.read_bytes()).hexdigest()}",
             f"object {target:#x} {length} {object_bytes}"]
    lines += [f"# section_sha256 {s} {files[s][2]}" for s in SECTIONS]
    lines += [f"section {s} {files[s][0]:#x} {files[s][1]}" for s in SECTIONS]
    out = args.out or (args.capture / "fixture.txt")
    out.write_text("\n".join(lines) + "\n")
    print(f"{out}: objeto {target:#010x} frame {chosen['frame']}, "
          f"{len(snapshots[target])} instantaneas disponibles")
    for s in SECTIONS:
        print(f"  Sec{s:<3} base {files[s][0]:#010x}  sha256 {files[s][2]}")


if __name__ == "__main__":
    main()
