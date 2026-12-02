#!/usr/bin/env python3
"""Audit the verified structural links in the UNI sprite path.

This intentionally separates the confirmed frame_id -> Section 11 link from
the still unresolved relationship between tile descriptors and SOSB/SOSP
pages.  It also checks decoded Section 11 tile references against Section 22.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from collections import Counter
import math
from pathlib import Path
import struct
import sys


def parse_triplet_table(data: bytes, count: int) -> dict:
    """Check the first count six-byte records without naming their fields."""
    available = len(data) // 6
    records = []
    float_values = []
    for index in range(min(count, available)):
        start = index * 6
        key = int.from_bytes(data[start:start + 2], "little")
        packed = struct.unpack_from("<f", data, start + 2)[0]
        records.append((key, packed))
        if math.isfinite(packed):
            float_values.append(packed)
    return {
        "requested_count": count,
        "available_records": available,
        "mapped_records": len(records),
        "complete_prefix": len(records) >= count,
        "records": records,
        "finite_float_count": len(float_values),
        "float_range": ([min(float_values), max(float_values)]
                        if float_values else None),
    }


def parse_sec12_config(data: bytes, section22_size: int) -> dict | None:
    """Read Sec12's fixed header and compare its tile-count fields."""
    if len(data) < 12:
        return None
    values = list(struct.unpack_from("<6H", data))
    return {
        "size": len(data),
        "u16": values,
        "header_size_valid": len(data) == 32,
        "tile_stride": values[3],
        "tile_width": values[4],
        "tile_height": values[5],
        "section22_floor_tile_count": section22_size // values[3]
        if values[3] else None,
        "tile_count_matches_sec22": bool(values[3]) and
        values[2] == section22_size // values[3],
    }


def summarize_tile_coverage(refs: list[int], tile_count: int) -> dict:
    """Summarize decoded Sec11 references against Sec22 tile capacity."""
    valid = sorted({ref for ref in refs if 0 <= ref < tile_count})
    valid_set = set(valid)
    invalid = sorted({ref for ref in refs if ref < 0 or ref >= tile_count})
    invalid_non_sentinel = sorted(ref for ref in invalid if ref != 0xFFFF)
    runs = []
    for ref in valid:
        if not runs or ref != runs[-1][1] + 1:
            runs.append([ref, ref])
        else:
            runs[-1][1] = ref
    missing = [ref for ref in range(tile_count) if ref not in valid_set]
    missing_sample = (missing if len(missing) <= 64 else
                      missing[:32] + missing[-32:])
    return {
        "decoded_reference_count": len(refs),
        "unique_valid_tile_count": len(valid),
        "tile_capacity": tile_count,
        "unreferenced_tile_count": tile_count - len(valid),
        "valid_min": valid[0] if valid else None,
        "valid_max": valid[-1] if valid else None,
        "invalid_unique_values": invalid,
        "invalid_non_sentinel_values": invalid_non_sentinel,
        "sentinel_ffff_reference_count": sum(ref == 0xFFFF for ref in refs),
        "contiguous_valid_runs": runs,
        "unreferenced_tile_values": missing_sample,
        "unreferenced_tile_values_truncated": len(missing) > len(missing_sample),
    }


def audit_uni(path: Path) -> dict:
    from pal_uni_parser import UNIFile, get_tile_refs, parse_animation_table
    from audit_sec5_sec19 import audit as audit_action_chain

    uni = UNIFile.parse(path.read_bytes())
    result = {"file": path.name, "status": "analyzed"}
    if 10 not in uni.sections or 11 not in uni.sections or 22 not in uni.sections:
        result["status"] = "missing_required_section"
        return result

    descriptors = uni.tile_descriptors
    animations = parse_animation_table(uni.sections[10].data)
    records = [record for anim in animations for record in anim.records]
    frame_ids = [record.frame_id for record in records]
    valid_frame_ids = [value for value in frame_ids if value < len(descriptors)]
    invalid_frame_ids = sorted(Counter(value for value in frame_ids
                                       if value >= len(descriptors)).items())
    invalid_frame_provenance = [
        {"animation": animation.anim_id, "record": position,
         "offset": record.offset, "frame_id": record.frame_id,
         "tile_ref": record.tile_ref, "flags": record.flags,
         "xflags": record.xflags}
        for animation in animations
        for position, record in enumerate(animation.records)
        if record.frame_id >= len(descriptors)
    ]
    action_audit = audit_action_chain(path)
    referenced_anim_ids = set()
    if action_audit.get("status") == "analyzed":
        referenced_anim_ids = {
            anim_id for row in action_audit["dispatch"]
            for anim_id in row["parsed_anim_ids"]
        }
    invalid_animation_ids = sorted({item["animation"]
                                   for item in invalid_frame_provenance})

    tile_count = uni.sections[22].size // 32
    decoded_refs = [ref for descriptor in descriptors
                    for ref in get_tile_refs(descriptor)]
    tile_coverage = summarize_tile_coverage(decoded_refs, tile_count)
    orphan_tiles = []
    if not tile_coverage["unreferenced_tile_values_truncated"]:
        for ref in tile_coverage["unreferenced_tile_values"]:
            tile = uni.sections[22].data[ref * 32:(ref + 1) * 32]
            orphan_tiles.append({
                "tile": ref,
                "sha256": hashlib.sha256(tile).hexdigest(),
                "nonzero_byte_count": sum(byte != 0 for byte in tile),
                "first_bytes": tile[:8].hex(" "),
            })
    invalid_tile_refs = sorted(Counter(ref for ref in decoded_refs
                                       if ref >= tile_count).items())
    used_descriptors = Counter(frame_ids)

    result["summary"] = {
        "section10_records": len(records),
        "section11_descriptors": len(descriptors),
        "frame_id_valid_records": len(valid_frame_ids),
        "frame_id_invalid_records": len(frame_ids) - len(valid_frame_ids),
        "frame_id_invalid_values": invalid_frame_ids,
        "frame_id_invalid_provenance": invalid_frame_provenance,
        "frame_id_invalid_animation_ids": invalid_animation_ids,
        "frame_id_invalid_animations_orphan_from_sec5": bool(
            invalid_animation_ids) and
            set(invalid_animation_ids).isdisjoint(referenced_anim_ids),
        "referenced_descriptor_count": sum(1 for value in used_descriptors
                                            if value < len(descriptors)),
        "unused_descriptor_count": sum(1 for index in range(len(descriptors))
                                        if index not in used_descriptors),
        "section22_tile_capacity": tile_count,
        "decoded_tile_reference_count": len(decoded_refs),
        "decoded_tile_reference_invalid_count": len(
            decoded_refs) - sum(1 for ref in decoded_refs if ref < tile_count),
        "decoded_tile_reference_invalid_values": invalid_tile_refs,
        "tile_coverage": tile_coverage,
        "orphan_tile_details": orphan_tiles,
        "invalid_reference_provenance": [
            {"descriptor": descriptor.index, "position": position,
             "value": ref, "format": descriptor.format_byte1}
            for descriptor in descriptors
            for position, ref in enumerate(get_tile_refs(descriptor))
            if ref >= tile_count or ref < 0
        ],
        "sec12": parse_sec12_config(uni.sections[12].data,
                                     uni.sections[22].size)
        if 12 in uni.sections else None,
    }

    for section_id, name in ((13, "sosb_13"), (15, "sosb_15")):
        container = getattr(uni, name)
        if container is None:
            result["summary"][name] = None
            continue
        result["summary"][name] = {
            "entry_count": container.entry_count,
            "page_idx_histogram": dict(sorted(Counter(
                page.page_idx for page in container.pages).items())),
            "duplicate_page_payloads": len(container.pages) - len({
                page.rel_offset for page in container.pages}),
            "page_offsets_monotonic": [page.rel_offset for page in container.pages]
            == sorted(page.rel_offset for page in container.pages),
        }
    result["summary"]["sec14_prefix"] = parse_triplet_table(
        uni.sections[14].data, uni.sosb_13.entry_count) if 14 in uni.sections and uni.sosb_13 else None
    result["summary"]["sec16_prefix"] = parse_triplet_table(
        uni.sections[16].data, uni.sosb_15.entry_count) if 16 in uni.sections and uni.sosb_15 else None
    return result


def make_report(results: list[dict], focus: str) -> str:
    focused = next((item for item in results if item.get("file") == focus), None)
    lines = [
        "# Referencias estructurales de sprites en UNI", "",
        "Esta auditoría separa tres observaciones: `frame_id` apunta a un",
        "descriptor de Sec11, los descriptores decodifican índices de tiles de",
        "Sec22, y Sec13/Sec15 contienen páginas SOSP. No se infiere un enlace",
        "descriptor→SOSP a partir de coincidencias de bytes.", "",
    ]
    if focused and focused.get("status") == "analyzed":
        summary = focused["summary"]
        lines += [f"## {focus}", "",
                  f"Sec10: {summary['section10_records']} registros; Sec11: "
                  f"{summary['section11_descriptors']} descriptores. `frame_id` "
                  f"válido en {summary['frame_id_valid_records']} registros y "
                  f"fuera de rango en {summary['frame_id_invalid_records']}.  "
                  f"Descriptores usados: {summary['referenced_descriptor_count']}; "
                  f"sin referencia desde Sec10: {summary['unused_descriptor_count']}.", "",
                  f"Sec22 tiene capacidad calculada de {summary['section22_tile_capacity']} "
                  f"tiles de 32 bytes. De {summary['decoded_tile_reference_count']} "
                  f"referencias decodificadas desde Sec11, "
                  f"{summary['decoded_tile_reference_invalid_count']} quedan fuera "
                  "de esa capacidad.", ""]
        invalid = summary["frame_id_invalid_provenance"]
        lines += [f"Excepciones `frame_id` fuera de Sec11: "
                  f"valores `{summary['frame_id_invalid_values']}`; "
                  f"`tile_ref` observados: "
                  f"`{sorted({item['tile_ref'] for item in invalid})}`. "
                  "Se conserva la procedencia por animación/registro en el JSON; "
                  f"Animaciones que los contienen: "
                  f"`{summary['frame_id_invalid_animation_ids']}`; "
                  f"huérfanas de Sec5→Sec4: "
                  f"`{summary['frame_id_invalid_animations_orphan_from_sec5']}`. "
                  "No se fuerza como descriptor de Sec11.", "",
                  "| Contenedor | Páginas | page_idx | Payloads duplicados |",
                  "|---|---:|---|---:|"]
        for key, label in (("sosb_13", "Sec13"), ("sosb_15", "Sec15")):
            item = summary[key]
            if item is None:
                lines.append(f"| {label} | ausente | — | — |")
            else:
                lines.append(f"| {label} | {item['entry_count']} | "
                             f"`{item['page_idx_histogram']}` | "
                             f"{item['duplicate_page_payloads']} |")
        if summary.get("sec12"):
            config = summary["sec12"]
        lines += ["", "Sec12: encabezado de 32 bytes; stride de tile "
                      f"`{config['tile_stride']}`, rejilla declarada "
                      f"`{config['tile_width']}×{config['tile_height']}`, "
                      f"conteo contra Sec22: `{config['tile_count_matches_sec22']}`."]
        coverage = summary["tile_coverage"]
        lines += ["", "Cobertura decodificada de Sec22 desde Sec11: "
                  f"{coverage['unique_valid_tile_count']}/"
                  f"{coverage['tile_capacity']} tiles únicos válidos; "
                  f"{coverage['unreferenced_tile_count']} no aparecen en las "
                  "referencias decodificadas. Rangos contiguos: "
                  f"`{coverage['contiguous_valid_runs']}`.",
                  f"Huecos: `{coverage['unreferenced_tile_values']}`. "
                  f"Referencias `0xFFFF` usadas como valor fuera de rango: "
                  f"{coverage['sentinel_ffff_reference_count']}.",
                  f"Origen de referencias fuera de rango: "
                  f"`{summary['invalid_reference_provenance']}`.",
                  f"Detalles de tiles sin referencia: `{summary['orphan_tile_details']}`."]
        for key, label in (("sec14_prefix", "Sec14 frente a Sec13"),
                           ("sec16_prefix", "Sec16 frente a Sec15")):
            item = summary[key]
            if item is not None:
                lines.append("")
                lines.append(f"{label}: {item['mapped_records']}/"
                             f"{item['requested_count']} registros de 6 bytes "
                             f"disponibles en el prefijo (`complete_prefix="
                             f"{item['complete_prefix']}`).")
        lines += ["", "Los registros de 6 bytes se conservan como `u16 + float32` "
                  "observado; esta forma no asigna todavía nombres a los campos.", "",
                  "Los 21 `frame_id` fuera de rango de Ash quedan como casos "
                  "para revisar contra aliases o registros especiales. El campo "
                  "`tile_ref` del frame no se usa como índice de Sec11: su dominio "
                  "y su consumidor siguen abiertos. SOSB/SOSP queda inventariado, "
                  "pero todavía no hay evidencia suficiente para asignar sus páginas "
                  "a un descriptor concreto.", ""]
    analyzed = [item for item in results if item.get("status") == "analyzed"]
    paired = [item for item in analyzed
              if (item["summary"].get("sec14_prefix") or {}).get("complete_prefix")
              and (item["summary"].get("sec16_prefix") or {}).get("complete_prefix")]
    invalid_files = [item for item in analyzed
                     if item["summary"]["frame_id_invalid_records"]]
    corpus_invalid = Counter()
    corpus_invalid_tile_refs = Counter()
    corpus_invalid_flags = Counter()
    invalid_tile_ref_in_pool = 0
    invalid_record_total = 0
    for item in invalid_files:
        corpus_invalid.update(dict(item["summary"]["frame_id_invalid_values"]))
        for exception in item["summary"]["frame_id_invalid_provenance"]:
            invalid_record_total += 1
            if 0 <= exception["tile_ref"] < item["summary"]["section11_descriptors"]:
                invalid_tile_ref_in_pool += 1
            corpus_invalid_tile_refs[exception["tile_ref"]] += 1
            corpus_invalid_flags[exception["flags"]] += 1
    lines += ["## Corpus", "", f"Analizados: {len(analyzed)} de {len(results)} archivos; "
              f"prefijos Sec14/Sec16 completos frente a sus SOSB: {len(paired)}.",
              f"`frame_id` fuera del pool local: {len(invalid_files)} archivos, "
              f"{sum(corpus_invalid.values())} registros y "
              f"{len(corpus_invalid)} valores distintos; valores más frecuentes: "
              f"`{corpus_invalid.most_common(10)}`.",
              f"En esas excepciones, `tile_ref=0` aparece "
              f"{corpus_invalid_tile_refs[0]} veces y `flags=0xFF` "
              f"{corpus_invalid_flags[0xFF]} veces; la forma es frecuente pero "
              f"no universal. `tile_ref` cae dentro del pool local en "
              f"{invalid_tile_ref_in_pool}/{invalid_record_total} casos, "
              "pero esta coincidencia no demuestra que sea un índice de Sec11.",
              "El próximo paso de Fase 4 es validar un render contra captura y "
              "trazar lecturas de Sec12/13/14/15/16; estos conteos no cierran aún "
              "la semántica del renderer.", ""]
    return "\n".join(lines)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("--focus", default="0004_0000.UNI")
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args(argv)
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    results = [audit_uni(path) for path in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(make_report(results, args.focus), encoding="utf-8")
    print(f"{len(results)} files; {sum(r.get('status') != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
