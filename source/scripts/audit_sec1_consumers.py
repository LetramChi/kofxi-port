#!/usr/bin/env python3
"""Audit the known static Sec1 -> Sec3 -> Sec2 consumer route."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import UNIFile  # noqa: E402
from uni_sec2_routes import selected_rows  # noqa: E402


STATIC_FIELD_MAP = [
    {"word": 0, "record_offset": "0x00", "destination": "+0x00/+0x02", "operation": "u16; destino elegido por word[2]&3", "pc": "0x8C07D13A/0x8C07D400"},
    {"word": 1, "record_offset": "0x02", "destination": "+0x04", "operation": "byte bajo", "pc": "0x8C07D176/0x8C07D17C"},
    {"word": 2, "record_offset": "0x04", "destination": "+0x0A,+0x0C,+0x0E,+0x21,+0x22,+0x23,+0x24,+0x25", "operation": "campos de bits, selectores y flags", "pc": "0x8C07D1DA–0x8C07D276"},
    {"word": 3, "record_offset": "0x06", "destination": "+0x0E,+0x1E", "operation": "byte alto y byte bajo combinados", "pc": "0x8C07D286–0x8C07D29E"},
    {"word": 4, "record_offset": "0x08", "destination": "+0x06,+0x08", "operation": "word&0x3F00; (word&0x003F)<<8", "pc": "0x8C07D2AA–0x8C07D2C8"},
    {"word": 5, "record_offset": "0x0A", "destination": "+0x12,+0x20", "operation": "word&0x1FFF; (word>>13)&7", "pc": "0x8C07D2D4–0x8C07D2FC"},
    {"word": 6, "record_offset": "0x0C", "destination": "+0x14,+0x26,+0x27", "operation": "byte bajo desplazado, nibble y byte alto", "pc": "0x8C07D308–0x8C07D334"},
    {"word": 7, "record_offset": "0x0E", "destination": "+0x16,+0x18", "operation": "bytes bajo/alto desplazados", "pc": "0x8C07D33E–0x8C07D358"},
    {"word": 8, "record_offset": "0x10", "destination": "+0x1C,+0x29", "operation": "word&0x0FFF; (word>>12)&0xF", "pc": "0x8C07D36A–0x8C07D38A"},
    {"word": 9, "record_offset": "0x12", "destination": "+0x1F,+0x25", "operation": "byte alto, low 5 bits y flags", "pc": "0x8C07D394–0x8C07D3E2"},
    {"word": 10, "record_offset": "0x14", "destination": "+0x1F,+0x25,out.u16[7]", "operation": "byte alto; low 5 bits y extensión de flag; bit 0x0080 en out.u16[7]", "pc": "0x8C07D418–0x8C07D46E"},
]

WRAPPER_INDEX_EVIDENCE = {
    "wrapper": "0x8C07D494",
    "caller": "0x8C07CE38",
    "argument_source": "stack+75",
    "producer": "0x8C07CD44",
    "forms": [
        {"pc": "0x8C07CD04", "expression": "byte(stack+3) + 2", "range": "2–3"},
        {"pc": "0x8C07CD16", "expression": "byte(stack+3)", "range": "0–1"},
    ],
    "guard": "0x8C07CD7A rejects producer values greater than 1",
    "slot_source": {"pc": "0x8C07CE34–0x8C07CE38", "object_offset": "0xEA", "use": "selector r4 passed to Sec1 getter"},
    "filter_source": {"pc": "0x8C07CE5C–0x8C07CE68", "object_offset": "0xF7", "use": "shift count for 0x80 >> value"},
}


def audit(root: Path) -> dict:
    files = []
    rows = []
    excluded = []
    for path in sorted(root.rglob("*.UNI")):
        try:
            uni = UNIFile.parse(path.read_bytes())
        except (ValueError, struct.error) as exc:
            excluded.append({"file": path.name, "reason": str(exc)})
            continue
        if not {1, 2, 3} <= uni.sections.keys():
            continue
        if len(uni.sections[2].data) != 256:
            excluded.append({"file": path.name, "reason": "Sec2 is not the 256-byte layout"})
            continue
        data1 = uni.sections[1].data
        start = struct.unpack_from("<H", data1, 8)[0]
        selected = selected_rows(data1, uni.sections[2].data, uni.sections[3].data)
        if not selected:
            continue
        name = path.relative_to(root).as_posix()
        files.append(name)
        for route in selected:
            pos = start + 2 + 22 * route["sec1_record"]
            words = struct.unpack_from("<11H", data1, pos)
            rows.append({
                "file": name,
                "sec1_record": route["sec1_record"],
                "sec1_offset": pos,
                "type": route["type"],
                "sec3_record": route["sec3_record"],
                "route_status": route["status"],
                "word0_selector": words[0],
                "word2_flags_and_selector": words[2],
                "word2_low_type": words[2] & 3,
                "word2_high_selector": words[2] >> 8,
                "word5_mask_source": words[5],
                "word5_mask_0x3f00": words[5] & 0x3F00,
                "words": list(words),
            })
    return {
        "files": files,
        "rows": rows,
        "excluded": excluded,
        "summary": {
            "files": len(files),
            "routes": len(rows),
            "status": dict(Counter(row["route_status"] for row in rows)),
            "types": dict(Counter(str(row["type"]) for row in rows)),
            "sec3_records": dict(Counter(str(row["sec3_record"]) for row in rows)),
            "word2_high_selector": dict(Counter(row["word2_high_selector"] for row in rows)),
            "word5_mask_0x3f00": dict(Counter(row["word5_mask_0x3f00"] for row in rows)),
        },
        "evidence": {
            "sec1_record_size": 22,
            "static_consumer": "0x8C07D114",
            "static_field_map": STATIC_FIELD_MAP,
            "wrapper_index_evidence": WRAPPER_INDEX_EVIDENCE,
            "used_words": {
                "word0": "selector hacia Sec3[4] candidate_record",
                "word2_low_bits": "rama type 1/3 del consumidor estático",
                "word2_high_byte": "selector usado por la ruta de clasificación secundaria",
                "word5_bits_0x3f00": "máscara extraída por la ruta de clasificación secundaria",
                "word10": "parámetros de estado y flags; consumido por el decoder aunque su semántica de gameplay siga abierta",
            },
        },
        "limit": "La unión es estática y conserva el alcance del desensamblado; no demuestra que cada fila sea alcanzada durante una pelea ni asigna semántica física a los demás words.",
    }


def markdown(result: dict) -> str:
    s = result["summary"]
    lines = [
        "# Auditoría de consumidores de Sec1",
        "",
        "Cruce reproducible de la ruta estática `Sec1 → Sec3 → Sec2`.",
        "",
        f"Archivos con rutas seleccionadas: **{s['files']}**; registros: **{s['routes']}**.",
        f"Estados: `{s['status']}`. Tipos: `{s['types']}`.",
        "",
        "## Campos observados",
        "",
        "| Campo Sec1 | Uso que queda demostrado |",
        "|---|---|",
        "| `word[0]` | selector que se cruza con el registro candidato de Sec3[4] |",
        "| `word[2] & 3` | rama estática que conserva tipos 1/3 |",
        "| `word[2] >> 8` | selector usado por la clasificación secundaria |",
        "| `word[5] & 0x3F00` | máscara extraída por la clasificación secundaria |",
        "",
        "## Ash",
        "",
    ]
    ash = [row for row in result["rows"] if row["file"] == "0004_0000.UNI"]
    lines += ["| Registro Sec1 | Tipo | Sec3 | word0 | word2 | word5 | máscara |",
              "|---:|---:|---:|---:|---:|---:|---:|"]
    for row in ash:
        lines.append(f"| {row['sec1_record']} | {row['type']} | {row['sec3_record']} | "
                     f"`0x{row['word0_selector']:04X}` | `0x{row['word2_flags_and_selector']:04X}` | "
                     f"`0x{row['word5_mask_source']:04X}` | `0x{row['word5_mask_0x3f00']:04X}` |")
    lines += [
        "",
        "## Consumidor `0x8C07D114`",
        "",
        "La rutina usa stride de 22 bytes y transforma los primeros diez `u16` del registro. El último (`record + 0x14`, `word[10]`) no aparece leído en esta rutina; queda abierto para otros callers.",
        "",
        "| Word | Offset | Destino observado | Operación | PC |",
        "|---:|---:|---|---|---|",
    ]
    for field in STATIC_FIELD_MAP:
        lines.append(f"| {field['word']} | `{field['record_offset']}` | `{field['destination']}` | {field['operation']} | `{field['pc']}` |")
    lines += [
        "",
        "## Índice del wrapper",
        "",
        "El caller `0x8C07CE38` pasa a `0x8C07D494` el byte de `stack+75`, producido por `0x8C07CD44`. Hay dos formas estáticas: `byte(stack+3)+2` en `0x8C07CD04` (índices 2–3) y `byte(stack+3)` en `0x8C07CD16` (índices 0–1); el guard de `0x8C07CD7A` limita el byte fuente a 0–1. Esto mantiene abiertas las cuatro subtablas 0–3 aunque Ash tenga vacías las 1–3.",
        "La misma ruta lee `player+0xEA` en `0x8C07CE34` para el selector de slot y `player+0xF7` en `0x8C07CE5C`; el segundo valor se convierte en `0x80 >> value` y se prueba contra el byte bajo de cada entrada Sec1[0]. Los offsets y operaciones están confirmados; el nombre funcional de ambos campos sigue abierto.",
        "",
        "",
        "Ash aporta cuatro filas a esta ruta: los registros Sec1 19–22 apuntan a Sec3[0–1] y todos quedan dentro del primer bloque de Sec2.",
        "",
        "## Corpus",
        "",
        f"La ruta produce `{s['routes']}` filas en `{s['files']}` archivos. La distribución de Sec3 es `{s['sec3_records']}`.",
        "",
        "## Límite",
        "",
        result["limit"],
        "",
        "La evidencia de callers estática se conserva separada de una captura runtime. Que un word sea leído y transformado no determina todavía si representa una coordenada, máscara, selector o parámetro de gameplay.",
        "",
    ]
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    result = audit(args.root)
    args.json.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(markdown(result), encoding="utf-8")
    print(json.dumps(result["summary"], indent=2))


if __name__ == "__main__":
    main()
