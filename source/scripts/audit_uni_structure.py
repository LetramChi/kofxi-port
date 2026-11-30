#!/usr/bin/env python3
"""Offline, falsifiable UNI experiments. Byte coverage is not semantic coverage."""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from pal_uni_parser import parse_animation_table  # noqa: E402


def u16(data, offset=0):
    return struct.unpack_from("<H", data, offset)[0]


def directory(data):
    if len(data) < 8:
        raise ValueError("truncated header")
    count = struct.unpack_from("<I", data)[0]
    table_end = 4 + 4 * count
    if count > 255 or table_end + 4 > len(data):
        raise ValueError("invalid directory count")
    config = None
    entries = []
    seen = set()
    for pos in range(4, table_end, 4):
        raw = struct.unpack_from("<I", data, pos)[0]
        sid, offset = raw >> 24, raw & 0xFFFFFF
        if sid in seen or offset < table_end + 4 or offset > len(data):
            raise ValueError(f"invalid section {sid} at {offset:#x}")
        seen.add(sid)
        if sid == 0:
            config = offset
            continue
        entries.append((sid, offset))
    if struct.unpack_from("<I", data, table_end)[0] != 0xFFFFFFFF:
        raise ValueError("missing directory terminator")
    entries.sort(key=lambda entry: entry[1])
    sections = {sid: (offset, data[offset:entries[i + 1][1]
                                if i + 1 < len(entries) else len(data)])
                for i, (sid, offset) in enumerate(entries)}
    return count, config, sections


def offset_table(data):
    """H1: first u16 is table length, all entries are section-relative u16."""
    if len(data) < 2:
        return {"valid": False}
    first = u16(data)
    if first < 2 or first % 2 or first > len(data):
        return {"valid": False}
    values = list(struct.unpack_from(f"<{first // 2}H", data))
    offsets = [v for v in values if v != 0xFFFF]
    valid = all(first <= v <= len(data) for v in offsets)
    ordered = offsets == sorted(offsets)
    unique = sorted(set(offsets))
    lengths = [b - a for a, b in zip(unique, unique[1:] + [len(data)])]
    return {"valid": valid, "monotonic": ordered, "table_bytes": first,
            "slots": len(values), "sentinels": values.count(0xFFFF),
            "offsets": values, "span_lengths": lengths,
            "nonfinal_spans_divisible_by_6": all(n % 6 == 0 for n in lengths[:-1])}


def script_table(data):
    """H2: count + count offsets relative to table end, as documented Sec4.

    A001 searches are aligned word patterns, NOT a bytecode interpreter.
    """
    if len(data) < 2:
        return {"valid": False}
    count = u16(data)
    base = 2 + count * 2
    if count == 0 or base > len(data):
        return {"valid": False}
    starts = [base + u16(data, 2 + i * 2) for i in range(count)]
    valid = starts == sorted(starts) and all(base <= x < len(data) for x in starts)
    if not valid:
        return {"valid": False, "count": count}
    scripts = []
    for i, start in enumerate(starts):
        end = starts[i + 1] if i + 1 < count else len(data)
        words = [u16(data, p) for p in range(start, end - 1, 2)]
        refs = [{"offset": start + j * 2, "anim_id": words[j + 1]}
                for j, word in enumerate(words[:-1]) if word == 0xA001]
        scripts.append({"entry": i, "offset": start, "size": end - start,
                        "starts_a001": bool(words) and words[0] == 0xA001,
                        "contains_end_a05c": 0xA05C in words,
                        "a001_candidates": refs})
    return {"valid": True, "count": count, "base": base, "scripts": scripts}


def sec10_coverage(data):
    capacity = struct.unpack_from("<I", data)[0] if len(data) >= 4 else None
    if capacity == 0 or capacity > 2048 or 4 + capacity * 4 > len(data):
        return {"error": "invalid animation table capacity", "capacity": capacity,
                "size": len(data)}
    labels = bytearray(len(data))
    overlaps = 0
    def mark(start, length, label):
        nonlocal overlaps
        if start < 0 or start + length > len(data):
            raise ValueError("parser span outside Section 10")
        overlaps += sum(v != 0 for v in labels[start:start + length])
        labels[start:start + length] = bytes([label]) * length
    if len(data) < 0x1004:
        return {"error": "short Section 10"}
    mark(0, 0x1004, 1)
    animations = parse_animation_table(data)
    for anim in animations:
        for r in anim.records:
            # El record declara su longitud completa: parte fija (12 +
            # descriptores + xflags), cajas, extras de descriptor y handlers.
            extras_len = len(r.extra) + len(r.descriptor_extras)
            hb_len = len(r.hitboxes) * 6
            header_len = max(0, r.length - hb_len - extras_len)
            mark(r.offset, header_len, 2)
            mark(r.offset + header_len, hb_len, 3)
            mark(r.offset + header_len + hb_len, extras_len, 4)
        # La cola corta tras el ultimo record (menos de 20 B: no cabe otro
        # record) queda como extra opaco del ultimo record.
        end = anim.offset + anim.size
        covered = anim.records[-1].offset + anim.records[-1].length
        if covered < end:
            mark(covered, end - covered, 4)
    counts = Counter(labels)
    gaps = []
    start = 0
    while start < len(labels):
        if labels[start]:
            start += 1
            continue
        end = start + 1
        while end < len(labels) and not labels[end]:
            end += 1
        raw = data[start:end]
        gaps.append({"offset": start, "size": end - start,
                     "only_00_ff": all(b in (0, 255) for b in raw),
                     "preview": raw[:32].hex()})
        start = end
    return {"size": len(data), "animations": len(animations),
            "records": sum(len(a.records) for a in animations),
            "bytes": dict(zip(("unclaimed", "table", "headers", "hitboxes", "opaque_extras"),
                              (counts[i] for i in range(5)))),
            "overlap_bytes": overlaps, "gap_count": len(gaps),
            "nonpadding_gap_bytes": sum(g["size"] for g in gaps if not g["only_00_ff"]),
            "largest_gaps": sorted(gaps, key=lambda g: (-g["size"], g["offset"]))[:10]}


def audit(path):
    raw = path.read_bytes()
    count, config, sections = directory(raw)
    out = {"file": path.name, "size": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
           "header_count": count, "config_offset": config,
           "prefix_bytes": min((offset for offset, _ in sections.values()), default=len(raw)),
           "sections": {}}
    for sid, (offset, data) in sections.items():
        row = {"offset": offset, "size": len(data),
               "sha256": hashlib.sha256(data).hexdigest()}
        if sid in (1, 2, 3, 17):
            row["direct_u16_table"] = offset_table(data)
        if sid in (4, 6, 8):
            row["script_table"] = script_table(data)
        if sid == 10:
            row["coverage"] = sec10_coverage(data)
        out["sections"][str(sid)] = row
    if "10" in out["sections"]:
        s10 = sections[10][1]
        ids = {a.anim_id for a in parse_animation_table(s10)}
        refs = {}
        for sid in (4, 6, 8):
            table = out["sections"].get(str(sid), {}).get("script_table", {})
            candidates = [r for s in table.get("scripts", []) for r in s["a001_candidates"]]
            refs[sid] = {r["anim_id"] for r in candidates}
            table["candidate_refs"] = len(candidates)
            table["candidate_refs_to_parsed_anims"] = sum(r["anim_id"] in ids for r in candidates)
        out["additional_candidate_anims_sec6_8"] = sorted(((refs[6] | refs[8]) & ids) - refs[4])
    return out


def report(results):
    grouped = defaultdict(list)
    for result in results:
        for sid, sec in result.get("sections", {}).items():
            grouped[int(sid)].append(sec)
    lines = ["# Experimentos offline sobre el corpus UNI", "",
             f"Archivos: {len(results)}; errores explícitos: {sum('error' in r for r in results)}.",
             "Los hashes identifican exactamente el corpus. Cobertura de bytes no equivale a semántica descifrada.", "",
             "## E1 — Inventario y diversidad de secciones", "",
             "| Sección | Archivos | Tamaño mín–máx | Hashes distintos |", "|---|---:|---:|---:|"]
    for sid, rows in sorted(grouped.items()):
        lines.append(f"| {sid} | {len(rows)} | {min(r['size'] for r in rows)}–{max(r['size'] for r in rows)} | {len({r['sha256'] for r in rows})} |")
    lines += ["", "## E2 — Hipótesis de tablas u16 directas", "",
              "Primer u16 = fin de tabla; offsets relativos a la sección; 0xFFFF = vacío.",
              "Esto prueba límites, no el significado de los registros.", "",
              "| Sección | Tablas válidas / presentes | Monótonas |", "|---|---:|---:|"]
    for sid in (1, 2, 3, 17):
        rows = [r["direct_u16_table"] for r in grouped[sid]]
        lines.append(f"| {sid} | {sum(r['valid'] for r in rows)}/{len(rows)} | {sum(r.get('monotonic', False) for r in rows)} |")
    lines += ["", "## E3 — Modelo de scripts Sec4 aplicado a Sec6/Sec8", "",
              "Búsqueda alineada de palabras A001 + animID; puede confundir argumentos con opcodes.",
              "No demuestra ejecución ni alcance desde una acción.", "",
              "| Sección | Tablas válidas / presentes | Candidatos A001 | Destino parseado |", "|---|---:|---:|---:|"]
    for sid in (4, 6, 8):
        rows = [r["script_table"] for r in grouped[sid]]
        lines.append(f"| {sid} | {sum(r['valid'] for r in rows)}/{len(rows)} | {sum(r.get('candidate_refs',0) for r in rows)} | {sum(r.get('candidate_refs_to_parsed_anims',0) for r in rows)} |")
    lines += ["", "## E4 — Cobertura del parser actual en Sec10", "",
              "Headers y cajas son spans reconocidos por la heurística actual. Extras permanecen opacos.",
              "Un hueco no es necesariamente otro registro; puede contener padding o datos secundarios.", "",
              "| Archivo | Registros | Sin atribuir (B) | Huecos con bytes distintos de 00/FF (B) | Anims adicionales candidatas Sec6/8 |", "|---|---:|---:|---:|---|"]
    for result in results:
        cov = result.get("sections", {}).get("10", {}).get("coverage", {})
        if "bytes" in cov:
            lines.append(f"| {result['file']} | {cov['records']} | {cov['bytes']['unclaimed']} | {cov['nonpadding_gap_bytes']} | {result.get('additional_candidate_anims_sec6_8', [])} |")
        elif cov:
            lines.append(f"| {result['file']} | No soportado: capacidad {cov.get('capacity')} | — | — | — |")
    lines += ["", "## Variantes de cabecera y límites", ""]
    for result in results:
        if "error" in result:
            lines.append(f"- {result['file']}: {result['error']}")
        elif result["config_offset"] is None:
            lines.append(f"- {result['file']}: sin entrada de configuración (sección 0); secciones {', '.join(result['sections'])}.")
    lines += ["", "Los offsets de los huecos son relativos a Sec10; sumar el offset de sección del JSON para obtener el offset UNI.",
              "El JSON incluye spans, hashes, scripts y candidatos individuales para refutar cada hipótesis."]
    lines += ["", "## Corpus reproducible", "", "| Archivo | Bytes | SHA-256 |", "|---|---:|---|"]
    for result in results:
        if "sha256" in result:
            lines.append(f"| {result['file']} | {result['size']} | `{result['sha256']}` |")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    paths = sorted(args.source.glob("*.UNI"))
    if not paths:
        parser.error("no .UNI files in source")
    results = []
    for path in paths:
        try:
            results.append(audit(path))
        except (ValueError, struct.error) as exc:
            results.append({"file": path.name, "error": str(exc)})
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(results), encoding="utf-8")
    print(f"{len(results)} files; {sum('error' in r for r in results)} errors; {args.report}")


if __name__ == "__main__":
    main()
