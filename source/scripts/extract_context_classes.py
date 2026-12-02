#!/usr/bin/env python3
"""Asocia la clase de contexto (actor+0x3EC) con la accion observada.

Lee uno o mas ``events.ndjson`` de corridas de versus hechas con
``KOFXI_VERSUS_SAMPLE_OBJECTS=1``. Por cada objeto de cada ``sample`` toma del
``ram_hex`` la clase cacheada en el byte ``0x3EC`` y el byte de estado ``0xF7``,
y agrega la relacion ``(objeto, char_id, actionID, f7) -> {clase: muestras}``.

La clave lleva la direccion del objeto porque los objetos de efecto/proyectil
comparten ``char_id`` y ``actionID`` con el jugador que los crea: agrupar solo
por ``(char_id, actionID, f7)`` mezcla clases legitimas de objetos distintos. La
clase es un campo del descriptor de la accion (no un contador), asi que la
herramienta exige una sola clase por objeto y tupla; cualquier violacion se
reporta como ``inconsistent_tuples`` y no se promedia. Las tuplas compartidas
entre objetos con clases distintas se listan aparte como ``shared_tuples``.

No asigna nombres de gameplay. La particion, las acciones por clase y los
limitantes quedan como datos crudos; el cruce con la tabla de movidas de Ash
(``--ash-frames``) solo anota el ``actionID`` de ``char_id`` 0.
"""
from __future__ import annotations

import argparse
import json
from collections import defaultdict
from pathlib import Path

CLASS_OFFSET = 0x3EC
STATE_OFFSET = 0xF7
RAM_BYTES = 0x600


def tuple_of(obj):
    """Devuelve (objeto, char_id, actionID, f7, clase) del objeto, o None si falta el volcado."""
    ram = obj.get("ram_hex")
    if not ram or len(ram) < RAM_BYTES * 2:
        return None
    class_byte = int(ram[CLASS_OFFSET * 2:CLASS_OFFSET * 2 + 2], 16)
    state_byte = int(ram[STATE_OFFSET * 2:STATE_OFFSET * 2 + 2], 16)
    return obj.get("object"), obj.get("char_id"), obj.get("actionID"), state_byte, class_byte


def extract(paths):
    """Agrega las tuplas de los archivos dados; falla con ValueError si una tupla es ambigua."""
    tuples = defaultdict(lambda: defaultdict(int))
    shared = defaultdict(lambda: defaultdict(set))
    classes = defaultdict(lambda: defaultdict(set))
    samples = 0
    objects = 0
    missing_dump = 0
    for path in paths:
        samples_in_file = 0
        with Path(path).open() as stream:
            for number, line in enumerate(stream, 1):
                line = line.strip()
                if not line:
                    continue
                try:
                    event = json.loads(line)
                except ValueError:
                    raise ValueError(f"{path}:{number}: linea no parseable")
                if event.get("kind") != "sample":
                    continue
                samples += 1
                samples_in_file += 1
                for obj in event.get("objects", []):
                    objects += 1
                    parsed = tuple_of(obj)
                    if parsed is None:
                        missing_dump += 1
                        continue
                    address, char_id, action_id, state_byte, class_byte = parsed
                    tuples[(address, char_id, action_id, state_byte)][class_byte] += 1
                    shared[(char_id, action_id, state_byte)][class_byte].add(address)
                    classes[class_byte]["actions"].add(action_id)
                    classes[class_byte]["chars"].add(char_id)
        if samples_in_file == 0:
            raise ValueError(f"{path}: sin eventos sample; ¿se corrio con KOFXI_VERSUS_SAMPLE_OBJECTS=1?")
    inconsistent = [
        {"object": address, "char_id": key[1], "actionID": key[2], "f7": key[3],
         "classes": {str(c): n for c, n in sorted(counts.items())}}
        for key, counts in tuples.items() for address in [key[0]] if len(counts) > 1
    ]
    shared_tuples = [
        {"char_id": key[0], "actionID": key[1], "f7": key[2],
         "classes": {str(c): sorted(a for a in addresses) for c, addresses in sorted(counts.items())}}
        for key, counts in shared.items()
        if len({c for c, addresses in counts.items() for _ in addresses}) > 1
    ]
    return {
        "samples": samples,
        "objects": objects,
        "missing_dump": missing_dump,
        "tuples": len(tuples),
        "classes": {
            str(class_byte): {
                "actions": sorted(values["actions"]),
                "chars": sorted(c for c in values["chars"] if c is not None),
            }
            for class_byte, values in sorted(classes.items())
        },
        "inconsistent_tuples": inconsistent,
        "shared_tuples": shared_tuples,
        "limits": [
            "La clase se lee del byte 0x3EC de ram_hex; es la cache por actor del clasificador.",
            "La clave incluye la direccion del objeto: efecto/proyectil comparten char_id y actionID.",
            "Una tupla por objeto con dos clases es un error del muestreo o un cambio de formato, no un promedio.",
            "No asigna nombres de gameplay; solo la particion accion -> clase.",
            "El etiquetado de movidas de Ash es informativo y viene de --ash-frames.",
        ],
    }


def annotate(report, ash_frames):
    """Agrega el nombre de movida de Ash (char_id 0) a las acciones de cada clase."""
    rows = {row["action_id"]: row for row in json.loads(Path(ash_frames).read_text())["rows"]}
    for entry in report["classes"].values():
        entry["ash_moves"] = {
            str(action): rows[action].get("name", "?")
            for action in entry["actions"] if action in rows
        }
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("events", nargs="+", type=Path, help="events.ndjson de versus con objetos")
    parser.add_argument("--ash-frames", type=Path,
                        help="ash-frame-data.json para anotar los actionID de char_id 0")
    parser.add_argument("--json", type=Path, help="escribir el informe completo")
    args = parser.parse_args()
    try:
        report = extract(args.events)
    except ValueError as error:
        raise SystemExit(f"Error: {error}")
    if args.ash_frames:
        report = annotate(report, args.ash_frames)
    text = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.json:
        args.json.write_text(text)
    for class_byte, entry in report["classes"].items():
        moves = ", ".join(f"{a}={name}" for a, name in sorted(entry.get("ash_moves", {}).items(),
                                                             key=lambda item: int(item[0])))
        print(f"clase 0x{int(class_byte):02X}: acciones={entry['actions']} chars={entry['chars']}")
        if moves:
            print(f"          ash: {moves}")
    if report["inconsistent_tuples"]:
        print("tuplas por objeto con mas de una clase:")
        for item in report["inconsistent_tuples"]:
            print(f"  obj=0x{item['object']:08X} char={item['char_id']} "
                  f"action={item['actionID']} f7={item['f7']} -> {item['classes']}")
    else:
        print("sin tuplas inconsistentes (clase determinista por objeto y tupla)")
    if report["shared_tuples"]:
        print("tuplas compartidas por objetos con clases distintas:")
        for item in report["shared_tuples"]:
            print(f"  char={item['char_id']} action={item['actionID']} f7={item['f7']} -> {item['classes']}")
    if not args.json:
        return
    print(text, end="")


if __name__ == "__main__":
    main()
