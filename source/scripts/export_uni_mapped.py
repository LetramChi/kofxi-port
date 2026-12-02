#!/usr/bin/env python3
"""Export a lossless, confidence-aware map of UNI sections and references.

The original UNI bytes remain untouched.  The sidecar JSON maps section
offsets, script entries, action dispatch, animation references, auxiliary
routes, and the still-opaque payloads.  Every semantic label is accompanied
by a confidence/evidence field so the viewer can show what is known without
turning candidates into facts.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile, get_tile_refs, parse_animation_table  # noqa: E402
from uni_editor import CHAR_NAMES  # noqa: E402
from audit_sec4_action_links import parse_sec4, parse_sec5  # noqa: E402
from audit_sec4_opcodes import census as census_sec4, parse_sec4_entries  # noqa: E402
from map_uni_auxiliary_routes import (  # noqa: E402
    parse_auxiliary_index_table,
    parse_script_table,
    map_file as map_auxiliary_routes,
)
from audit_sec17 import parse_sec17  # noqa: E402
from audit_sec18 import parse_sec18  # noqa: E402
from audit_sprite_references import parse_sec12_config, parse_triplet_table  # noqa: E402
from build_ash_frame_data_matrix import audit as audit_combat_frame_data  # noqa: E402
from describe_runtime_extra_handlers import payload_layout, total_length  # noqa: E402
from uni_sec2_routes import selected_rows as select_sec2_action_routes  # noqa: E402


def u16(data: bytes, off: int) -> int:
    return struct.unpack_from("<H", data, off)[0]


def u32(data: bytes, off: int) -> int:
    return struct.unpack_from("<I", data, off)[0]


def map_sec2_action_domain(uni: UNIFile) -> dict:
    """Cross the filtered Sec1→Sec3→Sec2 routes with the Sec5 dispatch.

    The numeric Sec2 word is an offline candidate action index only.  The
    map deliberately records bounds and preserves missing/unsupported cases;
    it does not claim that a route executed during a fight.
    """
    required = {1, 2, 3, 5}
    if not required <= uni.sections.keys():
        return {"status": "missing_sections", "required": sorted(required)}
    sec2 = uni.sections[2].data
    if len(sec2) != 256:
        return {
            "status": "unsupported_sec2_size",
            "size": len(sec2),
            "reason": "The 320-byte variant is retained separately; no 256-byte block assumptions applied.",
        }
    dispatch = parse_sec5(uni.sections[5].data)
    routes = select_sec2_action_routes(
        uni.sections[1].data, sec2, uni.sections[3].data
    )
    rows = []
    for route in routes:
        ref = route.get("reference")
        value = ref.get("sec2_word1_s16") if ref else None
        item = dict(route)
        if value is None:
            item["dispatch"] = {"status": "unresolved_route"}
        elif value < 0 or value >= len(dispatch):
            item["dispatch"] = {
                "status": "outside_dispatch",
                "candidate_action_id": value,
                "dispatch_count": len(dispatch),
            }
        else:
            target = dispatch[value]
            item["dispatch"] = {
                "status": "within_dispatch",
                "candidate_action_id": value,
                "sec4_entry": target["sec4_entry"],
                "type": target["type"],
                "slot": target["slot"],
            }
        rows.append(item)
    statuses = Counter(row["dispatch"]["status"] for row in rows)
    return {
        "status": "analyzed",
        "route_filter": "Sec1 subtable 4 types 1/3 → Sec3 subtable 4 → Sec2 block 1",
        "dispatch_source": "Sec5 primary action dispatch",
        "rows": rows,
        "summary": {
            "routes": len(rows),
            "dispatch_count": len(dispatch),
            "dispatch_status": dict(sorted(statuses.items())),
        },
        "confidence": "static-numeric-candidate; runtime reachability and gameplay meaning unresolved",
    }


def source_identity(path: Path) -> dict:
    """Expose the local roster index without guessing names for variants."""
    stem = path.stem
    parts = stem.split("_", 1)
    try:
        file_index = int(parts[0], 16)
    except (ValueError, IndexError):
        file_index = None
    try:
        roster_index = int(parts[1], 16) if len(parts) == 2 else None
    except ValueError:
        roster_index = None
    return {
        "file_index": file_index,
        "roster_index": roster_index,
        "name": CHAR_NAMES.get(roster_index),
        "name_status": "catalogued-roster-name" if roster_index in CHAR_NAMES else "unmapped-local-index",
        "source_filename": path.name,
    }


def receiver_character_catalog() -> list[dict]:
    """Enumerate the roster IDs used by the +0xEA receiver selector.

    The catalog is a name/index map, not a claim that every row was observed
    in a live fight.  Runtime-observed rows are kept separately below.
    """
    return [
        {
            "char_id": f"0x{char_id:02X}",
            "character": CHAR_NAMES.get(char_id),
            "uni_file": f"{4 + 2 * char_id:04d}_{char_id:04X}.UNI",
            "status": "catalogued" if char_id in CHAR_NAMES else "reserved-or-unmapped",
        }
        for char_id in range(0x30)
    ]


def receiver_damage_observations() -> dict:
    """Return only damage values backed by a controlled receiver capture."""
    return {
        "status": "partial-runtime-matrix",
        "rows": [
            {
                "receiver_char_id": "0x01",
                "receiver": "Oswald",
                "action_id": 91,
                "wiki_reference": 7,
                "observed_damage": 6,
                "status_value": "confirmed-runtime",
                "evidence": "Controlled hit in docs/research/runtime/ash-close-lk-oswald-2026-09-21.json",
            },
            {
                "receiver_char_id": "0x05",
                "receiver": "Benimaru Nikaido",
                "action_id": 91,
                "wiki_reference": 7,
                "observed_damage": 4,
                "status_value": "confirmed-runtime",
                "evidence": "Single-Flycast controlled hit in docs/research/runtime/ash-close-lk-slot3-2026-09-21.json",
            },
            {
                "receiver_char_id": "0x0D",
                "receiver": "Gato",
                "action_id": 91,
                "wiki_reference": 7,
                "observed_damage": 5,
                "status_value": "confirmed-runtime",
                "evidence": "Single-Flycast controlled hit in docs/research/runtime/ash-close-lk-slot4-2026-09-21.json",
            },
            {
                "receiver_char_id": "0x01",
                "receiver": "Oswald",
                "action_id": 184,
                "wiki_reference": 10,
                "observed_damage": 9,
                "status_value": "confirmed-runtime",
                "evidence": "Controlled hit in docs/plans/plan_debugging_runtime.md §10.7",
            },
            {
                "receiver_char_id": "0x0D",
                "receiver": "Gato",
                "action_id": 184,
                "wiki_reference": 10,
                "observed_delta": 15,
                "status_value": "observed-delta-only",
                "reaction_action_id": 305,
                "evidence": "Single-Flycast controlled hit in docs/research/runtime/ash-messidor-slot4-2026-09-21.json; health 112→97.",
                "notes": "Raw health delta retained until hit/effect components are isolated; not promoted as canonical hit_damage.",
            },
        ],
        "unknown_receiver_ids": [f"0x{char_id:02X}" for char_id in range(0x30) if char_id not in {0x01, 0x05, 0x0D}],
        "interpretation": "The same actionID 91 produced 6, 4 and 5 against Oswald, Benimaru and Gato. The receiver-specific transform is confirmed; the wiki value 7 is a base/reference value before the runtime receiver map. ActionID 184 has 9 confirmed against Oswald and one raw 15-point health delta against Gato, so 10→9 is not a universal rule and the Gato value remains observed-delta-only until effects are separated.",
    }


def runtime_damage_table_evidence() -> dict:
    """Attach the latest raw runtime table dump when it is present locally."""
    path = ROOT / "docs/research/runtime/ash-damage-tables-2026-09-21.json"
    if not path.exists():
        return {"status": "not-captured", "source": str(path.relative_to(ROOT))}
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return {"status": "capture-unreadable", "source": str(path.relative_to(ROOT)), "error": str(exc)}
    def compact_capture(capture: dict, source: str) -> dict:
        selector_rows = []
        for row in capture.get("selector_catalog", []):
            if row.get("table_class") in (None, 0xFF):
                continue
            record = (row.get("records") or [{}])[0]
            raw = record.get("fields_u8", [])
            fields = {}
            if len(raw) >= 18:
                fields = {
                    "0": raw[1], "1": raw[0], "2": raw[3], "3": raw[2],
                    "4": raw[5], "5": raw[4], "6": raw[7], "7": raw[6],
                    "8": raw[9], "9": raw[8],
                    "10": raw[11] - 256 if raw[11] >= 128 else raw[11],
                    "11": raw[10] - 256 if raw[10] >= 128 else raw[10],
                    "12": raw[13] - 256 if raw[13] >= 128 else raw[13],
                    "13": raw[12] - 256 if raw[12] >= 128 else raw[12],
                    "14": raw[14] | (raw[15] << 8),
                    "15": raw[16] | (raw[17] << 8),
                }
            selector_rows.append({
                "char_id": row.get("selector"),
                "table_class": row.get("table_class"),
                "table_base": row.get("table_base"),
                "directory_entry_offset": row.get("directory_entry_offset"),
                "record0_address": record.get("address"),
                "record0_raw_hex": record.get("raw_hex"),
                "record0_fields": fields,
            })
        return {
            "source": source,
            "slot": capture.get("slot"),
            "objects": {
                side: {key: value.get(key) for key in ("descriptor_dc", "selector_ea", "effect_pointer_f8", "health_target_4ec") if key in value}
                for side, value in capture.get("objects", {}).items()
            },
            "selector_rows": selector_rows,
        }

    primary = compact_capture(payload, str(path.relative_to(ROOT)))
    captures = [primary]
    for extra in sorted(path.parent.glob("ash-damage-tables-slot*-2026-09-21.json")):
        try:
            extra_payload = json.loads(extra.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            continue
        captures.append(compact_capture(extra_payload, str(extra.relative_to(ROOT))))
    return {
        "status": "captured-raw-runtime-tables",
        **primary,
        "captures": captures,
        "selection_formula": "table_base = 0x8C35B21C + 0x98 * classifier[charID]; record = table_base + u16(table_base + record_index*2)",
        "field_map": "field 0..13 are byte lanes and fields 14..15 are little-endian u16 values, as decoded by 0x8C0BCFEE",
        "confidence": payload.get("confidence"),
        "interpretation": "The dump preserves runtime bytes and selectors; unresolved records are not promoted to damage values.",
    }


def section_directory(uni: UNIFile) -> list[dict]:
    out = []
    for sid, sec in sorted(uni.sections.items()):
        out.append({
            "id": sid,
            "file_offset": sec.offset,
            "size": sec.size,
            "sha256": hashlib.sha256(sec.data).hexdigest(),
            "mapping_status": "structured" if sid in {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22} else "raw_container",
        })
    return out


def offset_table(data: bytes, *, terminator: int = 0xFFFF) -> dict:
    values = []
    pos = 0
    while pos + 2 <= len(data):
        value = u16(data, pos)
        if value == terminator:
            return {"status": "parsed", "table_end": pos, "offsets": values}
        values.append({"index": len(values), "offset": value, "table_offset": pos})
        pos += 2
    return {"status": "unterminated", "table_end": pos, "offsets": values}


def map_sec1(data: bytes) -> dict:
    if len(data) < 10:
        return {"status": "short", "size": len(data)}
    offsets = [u16(data, i * 2) for i in range(5)]
    count = u16(data, offsets[4]) if offsets[4] + 2 <= len(data) else 0
    records = []
    start = offsets[4] + 2
    for i in range(count):
        pos = start + i * 22
        if pos + 22 > len(data):
            break
        records.append({
            "index": i,
            "offset": pos,
            "words": list(struct.unpack_from("<11H", data, pos)),
            "confidence": "layout-confirmed",
            "semantic_status": "partially-consumed",
        })
    decoder = {
        "function": "0x8C07D114",
        "status": "consumer-confirmed-bitfield-map",
        "record_stride": 22,
        "source_words": 11,
        "outputs": [
            {"source": "word[0]", "destination": "out.u16[0]", "transform": "identity"},
            {"source": "word[1]", "destination": "out.u16[2]", "transform": "low_byte"},
            {"source": "word[2]", "destination": "out.u16[5]", "transform": "high_byte"},
            {"source": "word[2]", "destination": "out.byte+0x24", "transform": "(word >> 4) & 0x0F"},
            {"source": "word[2]", "destination": "out.u16[6]", "transform": "(word >> 2) & 0x03"},
            {"source": "word[2]", "destination": "out.byte+0x21", "transform": "word & 0x03"},
            {"source": "word[3]", "destination": "out.u16[7]", "transform": "OR flag bits from word[3]"},
            {"source": "word[3]", "destination": "out.byte+0x23", "transform": "low five bits plus 0x80/0x40 flag extensions"},
            {"source": "word[4]", "destination": "out.byte+0x1E", "transform": "high_byte"},
            {"source": "word[4]", "destination": "out.u16[7]", "transform": "OR low_byte"},
            {"source": "word[5]", "destination": "out.u16[4]", "transform": "masked field; also copied into out.u16[3] high six bits"},
            {"source": "word[6]", "destination": "out.u16[9]", "transform": "masked field"},
            {"source": "word[6]", "destination": "out.byte+0x20", "transform": "high three bits"},
            {"source": "word[7]", "destination": "out.u16[10]", "transform": "low_byte << 1"},
            {"source": "word[7]", "destination": "out.byte+0x26", "transform": "high_byte >> 4 & 0x03"},
            {"source": "word[7]", "destination": "out.byte+0x27", "transform": "high_byte"},
            {"source": "word[8]", "destination": "out.u16[11]", "transform": "low_byte << 1"},
            {"source": "word[8]", "destination": "out.u16[12]", "transform": "high_byte << 1"},
            {"source": "word[9]", "destination": "out.byte+0x29", "transform": "high_byte >> 4"},
            {"source": "word[9]", "destination": "out.u16[14]", "transform": "masked field"},
            {"source": "word[10]", "destination": "out.byte+0x1F", "transform": "high_byte"},
            {"source": "word[10]", "destination": "out.u16[7]", "transform": "OR 0x0200 when bit 0x0080 is set"},
            {"source": "word[10]", "destination": "out.byte+0x25", "transform": "low five bits plus extension when bit 0x10 is set"},
            {"source": "word[0]", "destination": "out.u16[1]", "transform": "identity for selector 0/2; selector 1 resolves through Sec1 table 1"},
        ],
        "selector_outputs": {
            "0": "out.u16[4]",
            "1": "out.u16[5]",
            "2": "out.u16[0]",
            "other": "zero",
        },
        "validator_dispatch": {
            "function": "0x8C07DD38",
            "count_address": "0x8C07DD90",
            "count": 9,
            "table_pointer_address": "0x8C07DD94",
            "table": "0x8C12A440",
            "targets": ["0x8C07DD9C", "0x8C07DEA8", "0x8C07DF88", "0x8C07E3A6", "0x8C07E8FC", "0x8C07E94C", "0x8C07EB0A", "0x8C07EBE2", "0x8C07ECB6"],
            "validator_contracts": [
                {"address": "0x8C07DD9C", "uses": ["record+0x1C flags", "record+0x28", "record+0x0C selector", "record+0x06/+0x08/+0x0E"], "role": "selects a runtime parameter mask and tests the decoded record"},
                {"address": "0x8C07DEA8", "uses": ["record+0x24", "record+0x12", "record+0x0E bit 0x0002"], "role": "checks a runtime parameter/index match; bypasses when both candidate fields are zero"},
                {"address": "0x8C07DF88", "uses": ["record+0x04", "record+0x0A", "record+0x0E"], "role": "checks an index/range path, with an alternate branch above threshold 0x22"},
                {"address": "0x8C07E3A6", "uses": ["record+0x04", "record+0x0E"], "role": "side-effect helper using the decoded fields; return semantics unresolved"},
                {"address": "0x8C07E8FC", "uses": ["record word 0", "record+0x1A"], "role": "resolves and writes record output word 13, then requires a nonzero result"},
                {"address": "0x8C07E94C", "uses": ["record+0x11", "record+0x15", "record+0x23", "record+0x0E"], "role": "compares decoded position-like fields against two runtime coordinates and a flag-derived offset"},
                {"address": "0x8C07EB0A", "uses": ["record+0x1E", "record+0x1F", "record+0x0E bit 0x0080"], "role": "tests required/forbidden runtime mask bits"},
                {"address": "0x8C07EBE2", "uses": ["record+0x0E bits 0x40/0x20/0x10/0x08/0x04"], "role": "tests runtime state flags selected by the decoded record"},
                {"address": "0x8C07ECB6", "uses": ["record+0x26"], "role": "accepts, rejects, or bypasses according to a runtime mode bit"},
            ],
            "contract": "calls each validator with (object, decoded_record); first zero rejects the record, all nine passing returns 1",
            "confidence": "static-table-and-loop-confirmed; individual validator semantics remain partial",
        },
        "confidence": "bit destinations confirmed by decompiler; gameplay names intentionally unresolved",
    }
    return {"status": "parsed", "subtable_offsets": offsets,
            "record_count": count, "records": records, "decoder": decoder,
            "evidence": "Sec1 offsets and 11-word record stride pass corpus audits; bitfield destinations are confirmed by 0x8C07D114, while gameplay names remain consumer-dependent."}


def map_sec2(data: bytes) -> dict:
    boundaries = [8, 104, 200, 216]
    if len(data) < boundaries[-1]:
        return {"status": "short", "size": len(data)}
    spans = []
    for i, start in enumerate(boundaries):
        end = boundaries[i + 1] if i + 1 < len(boundaries) else len(data)
        spans.append({"index": i, "offset": start, "size": end - start,
                      "raw_hex": data[start:end].hex(),
                      "semantic_status": "consumer-linked" if i == 1 else "unresolved"})
    return {"status": "parsed", "boundaries": boundaries, "spans": spans,
            "runtime_decoder": {
                "function": "0x8C0BC7F0",
                "formula": "descriptor_base(selector) + u16(descriptor_base + row_index*2)",
                "selector_table": "runtime descriptor byte remap",
                "row_index": "byte argument",
                "confidence": "consumer-confirmed-address-resolution",
            },
            "evidence": "Four boundaries are stable across the 256-byte corpus variant; the 320-byte tail is preserved. Runtime getter 0x8C0BC7F0 confirms the descriptor-plus-u16-offset addressing rule."}


def map_sec3(data: bytes) -> dict:
    table = offset_table(data)
    sequences = []
    offsets = [row["offset"] for row in table.get("offsets", [])]
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < len(offsets) else len(data)
        if start < len(data) and start <= end:
            row = {"index": i, "offset": start, "size": end - start,
                   "frame_indices": list(data[start:end])}
            if i == 0 and (end-start) % 18 == 0:
                row["combat_parameter_records"] = []
                for record in range((end-start)//18):
                    base = start+record*18
                    fields = []
                    for field in range(16):
                        width = 1 if field<14 else 2
                        offset = base+(field^1) if field<14 else base+(14 if field==14 else 16)
                        signed = field>=10
                        fields.append({"field_index": field, "offset": offset, "width": width,
                                       "signed": signed,
                                       "value": int.from_bytes(data[offset:offset+width], "little", signed=signed)})
                    row["combat_parameter_records"].append({"index": record, "offset": base,
                        "size": 18, "raw_hex": data[base:base+18].hex(), "fields": fields})
                row["combat_parameter_confidence"] = "layout verified against SH-4 0x8C0BCFEE; gameplay meanings require consumers"
            if i == 4 and (end - start) % 6 == 0:
                row["records_u16_plus_u32"] = [
                    {"index": j, "offset": start + j * 6,
                     "u16": u16(data, start + j * 6),
                     "u32_hex": data[start + j * 6 + 2:start + j * 6 + 6].hex()}
                    for j in range((end - start) // 6)
                ]
            sequences.append(row)
    table["sequences"] = sequences
    table["payload_contracts"] = {
        "0": {
            "consumer": "0x8C0BCFEE",
            "layout": "records with stride 0x12",
            "field_selector": "param_3 selects byte offsets [1,0,3,2,5,4,7,6,9,8,11,10,13,12] or u16 at +0x0E/+0x10",
            "confidence": "C dispatcher verified in 13064 SH-4 comparisons; runtime readers confirmed",
            "signed_fields": [10, 11, 12, 13, 14, 15],
        },
        "1": {
            "consumer": "0x8C0BCF8C",
            "layout": "u16 directory followed by selected byte lane",
            "operation": "mode-1 record base + 2*index; return high or low byte according to flags",
            "confidence": "Ghidra-decompiled consumer; runtime reachability not observed",
        },
        "2": {
            "consumer": "0x8C0A5A80",
            "layout": "three u16 words",
            "operation": "reads words +0x02/+0x04 and applies sign/scale selection",
            "confidence": "Ghidra-decompiled consumer; runtime reader confirmed",
        },
        "3": {"consumer": "0x8C0BD30E", "layout": "6-byte records", "mode": 0,
              "confidence": "runtime reader confirmed"},
        "4": {"consumer": "0x8C0BD30E", "layout": "6-byte records", "mode": 1,
              "confidence": "runtime reader confirmed"},
        "5": {
            "consumer": "0x8C07FF10",
            "layout": "four u16 words",
            "operation": "selector-dependent threshold comparison",
            "confidence": "Ghidra-decompiled consumer; runtime reader confirmed",
        },
        "6": {
            "consumer": "0x8C0CF05C",
            "layout": "signed-byte parameter table",
            "operation": "selector lane with local/character fallback",
            "confidence": "Ghidra-decompiled consumer; runtime reader confirmed",
        },
        "7": {"consumer": "0x8C0BD39E", "layout": "u16 count + counted u16 words",
              "confidence": "Ghidra-decompiled consumer; runtime reachability not observed"},
        "8": {"consumer": "0x8C0BD39E", "layout": "u16 count + counted u16 words",
              "confidence": "Ghidra-decompiled consumer; runtime reachability not observed"},
        "9": {"consumer": "0x8C0BD39E", "layout": "u16 count + counted u16 words",
              "confidence": "Ghidra-decompiled consumer; runtime reachability not observed"},
        "10": {"consumer": "0x8C0BD39E", "layout": "u16 count + counted u16 words",
               "confidence": "Ghidra-decompiled consumer; runtime reachability not observed"},
        "11": {"consumer": "0x8C0BD284", "layout": "first signed u16",
               "confidence": "Ghidra-decompiled consumer; runtime reachability not observed"},
        "12": {"consumer": "0x8C0BD718", "layout": "first signed u16",
               "confidence": "Ghidra-decompiled consumer; sentinel path possible"},
    }
    table["consumer_map"] = {
        "getter": "0x8C0BCA26",
        "historical_route": {
            "selector": "0x8C0BCEE8",
            "record_getter": "0x8C0BCF20",
            "six_byte_record_helper": "0x8C0BD30E",
            "classification": "runtime-helper; dynamic-sec3-subtable0-6-edges-confirmed",
            "status": "retained-for-traceability",
        },
        "direct_sec3_getter": {
            "address": "0x8C0BCA26",
            "descriptor_offset": "0x24",
            "descriptor_table": "0x8C35B1FC",
            "selector_table": "0x8C35B058",
            "row_stride": "0x98",
            "formula": "*(descriptor_table + remap[selector] * 0x98 + 0x24)",
            "runtime_reader": "0x8C0BCA44",
            "runtime_descriptor_entry": "0x8C35B308",
            "runtime_field_address": "0x8C35B32C",
            "capture": "docs/research/runtime/ash-descriptor-sec3-slot2-2026-09-23.json",
            "confidence": "direct-field-read-confirmed; subtable/action association remains open",
        },
        "parameter_table_resolution": {
            "selector_function": "0x8C0BCEE8",
            "classifier_table": "0x8C35B058",
            "directory": "0x8C35B21C",
            "row_stride": "0x98",
            "interpretation": "runtime classified parameter directory; not a generic direct Sec3 getter",
        },
        "runtime_evidence": {
            "date": "2026-09-23",
            "status": "direct-getter-and-partial-edges-confirmed",
            "file": "0004_0000.UNI",
            "character": "Ash",
            "edges": [
                {"sec3_subtable": 0, "sec3_runtime_address": "0x8CD2F8DA", "reader_pcs": ["0x8C0BD0C8", "0x8C0BD0D8", "0x8C0BD0EE"], "caller": "0x8C0BCFEE", "call_mode": 0, "hits": 7, "motion": "movement/buttons", "operation": "stride-0x12 record field dispatcher"},
                {"sec3_subtable": 2, "sec3_runtime_address": "0x8CD2FD72", "reader_pc": "0x8C0A5AD8", "caller": "0x8C0A5A80", "call_mode": 2, "hits": 14, "motion": "jump/buttons", "operation": "reads record words +2/+4 after indirect resolver"},
                {"sec3_subtable": 3, "sec3_runtime_address": "0x8CD2FD78", "reader_pc": "0x8C0835A0", "caller": "0x8C08358E", "call_mode": 0, "hits": 36},
                {"sec3_subtable": 4, "sec3_runtime_address": "0x8CD2FDA8", "reader_pc": "0x8C07D436", "caller": "0x8C07D42C", "call_mode": 1, "hits": 4},
                {"sec3_subtable": 5, "sec3_runtime_address": "0x8CD2FE08", "reader_pc": "0x8C07FFA6", "caller": "0x8C07FF10", "call_mode": None, "hits": 20, "motion": "button"},
                {"sec3_subtable": 6, "sec3_runtime_address": "0x8CD2FE10", "reader_pc": "0x8C0CF09E", "caller": "0x8C0CF05C", "call_mode": None, "hits": 20, "motion": "button"},
            ],
            "negative_controls": [
                {"sec3_subtable": 1, "motion": "button", "hits": 0},
                {"sec3_subtable": 7, "motion": "button", "hits": 0},
                {"sec3_subtable": 8, "motion": "jump", "hits": 0},
                {"sec3_subtable": 9, "motion": "button", "hits": 0},
                {"sec3_subtable": 10, "motion": "button", "hits": 0},
            ],
            "probe_runs": [
                {"slot": 2, "positive": [0, 2, 3, 4, 5, 6], "negative": [1, 7, 8, 9, 10, 11], "capture": "docs/research/runtime/ash-sec3-reads-slot2-sec3-0-2026-09-23.json plus slot2 base probe and docs/research/runtime/ash-sec3-reads-slot2-sec3-1-2026-09-23.json"},
                {"slot": 3, "positive": [], "negative": [1, 7, 8, 9, 10, 11], "capture": "docs/research/runtime/ash-sec3-reads-slot3-2026-09-23.json"},
            ],
            "helper_call": "0x8C0BD30E",
            "descriptor_getter": {
                "address": "0x8C0BCA26",
                "reader_pc": "0x8C0BCA44",
                "descriptor_entry": "0x8C35B308",
                "field_address": "0x8C35B32C",
                "hits": 27,
                "actions": ["neutral", "forward", "back", "down", "jump", "close-lk", "close-lp", "special", "heavy-special"],
                "capture": "docs/research/runtime/ash-descriptor-sec3-slot2-2026-09-23.json",
            },
            "interpretation": "The direct Sec3 getter 0x8C0BCA26 is confirmed at descriptor+0x24. Ash has positive runtime reads for Sec3[0], [2], [3], [4], [5] and [6]. Negative entries are scene/action controls only; they do not establish global absence.",
        },
        "confirmed_indices": {
            "0": "record base + 18*r6; field byte dispatch",
            "1": "u16 indexed by 2*r6; selected byte lane",
            "2": "three-u16 parameter record; consumer reads words +2/+4 with sign/scale selection",
            "3": "base + 6*r6",
            "4": "base + 6*r6",
            "5": "four-u16 threshold record; selector-dependent comparison",
            "6": "signed-byte parameter with selector/character fallback",
            "7": "u16 pointer followed by word walk",
            "8": "u16 pointer followed by word walk",
            "9": "u16 pointer followed by word walk",
            "10": "u16 pointer followed by word walk",
            "11": "first u16",
            "12": "bounded header/word reader; sentinel path possible",
        },
        "runtime_semantics": {
            "5": {
                "function": "0x8C07FF10",
                "label": "combat_check_sec3_threshold",
                "operation": "select one of four u16 words by flags and compare doubled threshold against a runtime value",
                "runtime_pc": "0x8C07FFA6",
                "confidence": "Ghidra-decompiled-consumer-plus-runtime-read",
            },
            "6": {
                "function": "0x8C0CF05C",
                "label": "combat_read_sec3_byte_parameter",
                "operation": "read signed byte by selector; selectors >14 are masked with 0x0F; local/charID fallback",
                "runtime_pc": "0x8C0CF09E",
                "confidence": "Ghidra-decompiled-consumer-plus-runtime-read",
            },
            "11": {
                "function": "0x8C0BD284",
                "label": "combat_read_sec3_u16_header",
                "operation": "read first signed u16 of Sec3[11] record; return zero for missing record",
                "caller": "uni_initialize_roster_objects",
                "runtime_pc": None,
                "confidence": "Ghidra-decompiled-consumer; runtime-isolated-read-pending",
                "runtime_probe": {
                    "address": "0x8CD2FE42",
                    "early_read_hits": 0,
                    "post_restore_read_hits": 0,
                    "state": "kofxi_2.state",
                    "result": "negative-for-this-copy-and-state",
                    "caveat": "initializer may use another copy, pre-load address, or DMA path",
                },
            },
        },
        "indices_without_direct_callsite": [2, 5, 6],
        "index_4_layout": "16 records × 6 bytes when size is 96; first u16 plus four raw bytes",
            "confidence": "section-structure-and-direct-sec3-getter-confirmed; payload-semantics-open",
    }
    table["evidence"] = "Offset table and sequence spans are structurally confirmed; individual bytes are not all semantic frame IDs."
    return table


def map_script(data: bytes) -> dict:
    parsed = parse_script_table(data)
    if not parsed.get("valid"):
        return parsed
    triplet_histogram: dict[str, int] = {}
    for script in parsed["scripts"]:
        start = script["offset"]
        end = start + script["size"]
        words = list(struct.unpack_from(f"<{(end - start) // 2}H", data, start)) if end - start >= 2 else []
        script["words"] = words
        script["commands"] = [
            {
                "word_index": i,
                "file_offset": start + i * 2,
                "words": words[i:i + 3],
                "dispatch_word": words[i + 2],
                "confidence": "interpreter-triplet-confirmed",
            }
            for i in range(0, len(words) - 2, 3)
        ]
        for command in script["commands"]:
            key = f"0x{command['dispatch_word']:04X}"
            triplet_histogram[key] = triplet_histogram.get(key, 0) + 1
        script["semantic_status"] = "opcode_candidates"
    parsed["interpreter_triplet_histogram"] = dict(sorted(triplet_histogram.items()))
    parsed["interpreter_triplet_status"] = "confirmed-for-selected-script-table"
    descriptor_payload_values = {
        "0x8C1119B8": 78,
        "0x8C1119BC": 114,
        "0x8C1119C0": 118,
        "0x8C1119C4": 116,
        "0x8C1119C8": 112,
        "0x8C1119CC": 115,
        "0x8C1119D0": 113,
        "0x8C1119D4": 117,
        "0x8C1119D8": 119,
        "0x8C1119DC": 65,
        "0x8C1119E0": 66,
        "0x8C1119E4": 67,
        "0x8C1119E8": 68,
        "0x8C1119EC": 69,
        "0x8C1119F0": 83,
    }
    dispatch_domain = [
        {"value": "0x0000", "descriptor_cell": "0x8C0BABEC", "descriptor": "0x8C1119B8"},
        {"value": "0x0001", "descriptor_cell": "0x8C0BABF8", "descriptor": "0x8C1119BC"},
        {"value": "0x0002", "descriptor_cell": "0x8C0BABFC", "descriptor": "0x8C1119C0"},
        {"value": "0x0004", "descriptor_cell": "0x8C0BAC00", "descriptor": "0x8C1119C4"},
        {"value": "0x0008", "descriptor_cell": "0x8C0BACAC", "descriptor": "0x8C1119C8"},
        {"value": "0x0010", "descriptor_cell": "0x8C0BACB8", "descriptor": "0x8C1119CC"},
        {"value": "0x0020", "descriptor_cell": "0x8C0BACBC", "descriptor": "0x8C1119D0"},
        {"value": "0x0040", "descriptor_cell": "0x8C0BACC0", "descriptor": "0x8C1119D4"},
        {"value": "0x0080", "descriptor_cell": "0x8C0BAD6C", "descriptor": "0x8C1119D8"},
        {"value": "0x0015", "descriptor_cell": "0x8C0BAE38", "descriptor": "0x8C1119CC"},
        {"value": "0x0029", "descriptor_cell": "0x8C0BAE3C", "descriptor": "0x8C1119D0"},
        {"value": "0x0031", "descriptor_cell": "0x8C0BAD78", "descriptor": "0x8C1119BC"},
        {"value": "0x0046", "descriptor_cell": "0x8C0BAE40", "descriptor": "0x8C1119D4"},
        {"value": "0x0054", "descriptor_cell": "0x8C0BAD80", "descriptor": "0x8C1119D8"},
        {"value": "0x008A", "descriptor_cell": "0x8C0BAEEC", "descriptor": "0x8C1119D8"},
        {"value": "0x00A8", "descriptor_cell": "0x8C0BAE2C", "descriptor": "0x8C1119C8"},
        {"value": "0x00C2", "descriptor_cell": "0x8C0BAD7C", "descriptor": "0x8C1119C0"},
        {"value": "0x0100", "descriptor_cell": "0x8C0BAEF8", "descriptor": "0x8C1119DC"},
        {"value": "0x0200", "descriptor_cell": "0x8C0BAEFC", "descriptor": "0x8C1119E0"},
        {"value": "0x0400", "descriptor_cell": "0x8C0BAF00", "descriptor": "0x8C1119E4"},
        {"value": "0x0800", "descriptor_cell": "0x8C0BAFA0", "descriptor": "0x8C1119E8"},
        {"value": "0x1000", "descriptor_cell": "0x8C0BAFAC", "descriptor": "0x8C1119EC"},
        {"value": "0x2000", "descriptor_cell": "0x8C0BAFB0", "descriptor": "0x8C1119F0"},
    ]
    case_shapes = {
        "0x0000": ("0x8C0BAB44", 16), "0x0001": ("0x8C0BAB6E", 16),
        "0x0002": ("0x8C0BAB98", 16), "0x0004": ("0x8C0BABC2", 16),
        "0x0008": ("0x8C0BAC04", 16), "0x0010": ("0x8C0BAC2E", 16),
        "0x0020": ("0x8C0BAC58", 16), "0x0040": ("0x8C0BAC82", 16),
        "0x0080": ("0x8C0BACC4", 16), "0x0015": ("0x8C0BADAE", 16),
        "0x0029": ("0x8C0BADD8", 16), "0x0031": ("0x8C0BACEE", 16),
        "0x0046": ("0x8C0BAE02", 16), "0x0054": ("0x8C0BAD42", 16),
        "0x008A": ("0x8C0BAE44", 16), "0x00A8": ("0x8C0BAD84", 16),
        "0x00C2": ("0x8C0BAD18", 16), "0x0100": ("0x8C0BAE6E", 12),
        "0x0200": ("0x8C0BAE98", 12), "0x0400": ("0x8C0BAEC2", 12),
        "0x0800": ("0x8C0BAF04", 12), "0x1000": ("0x8C0BAF2E", 12),
        "0x2000": ("0x8C0BAF58", 12),
    }
    for item in dispatch_domain:
        item["payload_value"] = descriptor_payload_values[item["descriptor"]]
        item["case_address"] = case_shapes[item["value"]][0]
        item["consumer"] = "0x8C0C88E4"
        item["consumer_stream_length"] = case_shapes[item["value"]][1]
    parsed["interpreter"] = {
        "function": "0x8C0BA950",
        "entry_resolver": "0x8C096016",
        "sec1_event_builder": {
            "function": "0x8C0BB05C",
            "role": "Sec1 event/script builder for both player states",
            "context_source": "FUN_8C0BB24C(player, 0, record_word0) & 0xF0",
            "context_classifier": {
                "function": "0x8C0B6388",
                "name": "uni_descriptor_context_classify",
                "base_selector": {
                    "function": "0x8C0BCA26",
                    "name": "uni_descriptor_select_base",
                    "selector_table": "byte[0x8C35B058 + selector]",
                    "row_directory": "u32(0x8C35B1FC + class * 0x98)",
                    "stride": "0x98",
                    "confidence": "Ghidra-disassembly-confirmed; runtime/file provenance remains open",
                },
                "lookup": "base -> u16(base + 2*subindex) -> row + u16(row); 0xFFFF row offset falls back to the first offset",
                "read": "byte at resolved_record + 0x50 + record_word0 (Sec1 decoded word[0])",
                "nibble_to_class_table": {
                    "address": "0x8C111630",
                    "values": ["0x00", "0x10", "0x20", "0x30", "0x40", "0x50", "0x60", "0x10", "0x10", "0x00", "0x10", "0x10", "0x00", "0x00", "0x00", "0x00"],
                    "confidence": "Ghidra literal read confirmed",
                },
                "return": "lookup-table result indexed by (byte & 0xF0) >> 4",
                "confirmed_callers": [
                    {"function": "0x8C0B7EC8", "name": "uni_context_distance_gate", "use": "class-dependent distance eligibility thresholds"},
                    {"function": "0x8C07D8EC", "name": "uni_context_flag_gate", "use": "class 0x00-0x70 mapped to runtime enable bits"},
                    {"function": "0x8C0B374C", "name": "uni_context_class20_filter", "use": "accepts only class 0x20 after guards"},
                    {"function": "0x8C0B4482", "name": "uni_context_non70_filter", "use": "rejects classes carrying 0x70 under guards"},
                ],
                "semantic_status": "context/script-mode selector confirmed; gameplay meaning unresolved",
                "confidence": "Ghidra-decompiler-confirmed-control-flow",
            },
            "mode_by_context": {
                "0x00": 0, "0x10": 0, "0x20": 0, "0x30": 0,
                "0x40": 0, "0x50": 1, "0x60": 2,
                "other": 0,
            },
            "script_entry_index": "sec1_record_word1 - 0x23",
            "cursor_update": "event_cursor += returned_command_count",
            "post_interpreter": "state/event descriptors are emitted through runtime queues",
            "combat_semantics": "no direct health, stun, guard, or damage write observed",
            "confidence": "Ghidra-decompiler-confirmed-control-flow",
        },
        "runtime_scheduler": {
            "function": "0x8C0B9234",
            "name": "uni_runtime_update_dispatch",
            "order": [
                "0x8C0B94DC",
                "0x8C0B9C2C",
                "0x8C0BA748",
                "0x8C0BB05C",
            ],
            "role": "per-frame dispatcher containing the Sec1 event/script builder",
            "confidence": "Ghidra-function-recovered-and-decompiled",
        },
        "command_stride_words": 3,
        "command_fields": {
            "word0": "command header/class bits",
            "word1": "command argument A",
            "word2": "dispatch selector / command argument B",
        },
        "dispatch": "word2 selects a handler; handler-specific payloads are consumed through 0x8C0C88E4",
        "recognized_dispatch_domain": dispatch_domain,
        "descriptor_payload_values": descriptor_payload_values,
        "descriptor_payload_status": "Ghidra memory read confirms 15 four-byte little-endian data cells; values are raw payloads and gameplay semantics remain unresolved",
        "dispatch_domain_status": "complete-switch-cases-recovered-by-Ghidra; descriptor cells are data pointers, not handler code",
        "case_shape_status": "Ghidra-disassembled; low selector family uses a 16-byte stream record and high selector family uses a 12-byte stream record",
        "descriptor_consumer_analysis": {
            "function": "0x8C0C88E4",
            "role": "byte-stream/text-event consumer; not a health, stun or damage routine",
            "length_source": "decoded descriptor/stream length",
            "record_stride": 16,
            "newline_byte": "0x0A",
            "per_byte_consumer": "0x8C0C8F68",
            "behavior": "iterates bytes, increments a 16-byte output position, and forwards each non-newline byte to the renderer/event helper",
            "combat_semantics": "none observed in this consumer; dispatch payloads must not be promoted to combat values",
            "confidence": "Ghidra-decompiler-confirmed-control-flow",
        },
        "selection": "0x8C0BC8E8 chooses Sec4/Sec6/Sec8 from descriptor flags",
        "confidence": "three-word read and dispatch are consumer-confirmed; individual command names remain unresolved",
    }
    parsed["dispatch_evidence"] = "uni_script_interpret_entry resolves the selected table entry, reads three u16 words per command, dispatches on word2, and returns a handler result. The sidecar preserves the command triplets without assigning gameplay names."
    return parsed


def map_sec4(data: bytes) -> dict:
    """Map Sec4 as an A0xx command stream while preserving raw words.

    The command boundaries are structural: an A0xx word starts a command and
    consumes the words up to the next A0xx word. This records the observed
    layout without assigning gameplay names to the commands.
    """
    entries = parse_sec4_entries(data)
    if not entries:
        return {"status": "invalid"}
    # Sec4's header is a count plus a u16 offset table; reuse the validated
    # parser's exact entry starts because offset_table also sees the header.
    count = u16(data, 0)
    base = 2 + count * 2
    starts = [base + u16(data, 2 + i * 2) for i in range(count)]
    mapped = []
    for entry_index, words in enumerate(entries):
        start = starts[entry_index]
        commands = []
        opcode_positions = [i for i, word in enumerate(words)
                            if (word >> 8) == 0xA0]
        for command_index, pos in enumerate(opcode_positions):
            next_pos = (opcode_positions[command_index + 1]
                        if command_index + 1 < len(opcode_positions)
                        else len(words))
            opcode = words[pos]
            operand_end = next_pos
            if opcode == 0xA05C:
                operand_end = pos + 1
            commands.append({
                "index": command_index,
                "opcode": opcode,
                "opcode_hex": f"0x{opcode:04X}",
                "file_offset": start + pos * 2,
                "operand_words": words[pos + 1:operand_end],
                "operand_offsets": [start + i * 2 for i in range(pos + 1, operand_end)],
                "observed_operand_count": operand_end - pos - 1,
                "confidence": "layout-confirmed",
                "semantic_status": "consumer-verified" if opcode in (0xA001, 0xA028)
                    else "terminator" if opcode == 0xA05C else "opcode-unresolved",
                **({"consumer_semantics": {
                    "handler": "0x8C097E5A", "name": "request_animation",
                    "gate": "object+0x438 & 2",
                    "operand_words_consumed": 1, "return_value": 1,
                    "effects": ["operand[0] -> object+0x274 (u16)",
                                "object+0x270 (u32) |= 8"],
                    "evidence": "docs/decomp/kofxi/uni.md",
                    "execution_status": "static-command-presence; runtime execution requires a trace",
                }} if opcode == 0xA001 else {"consumer_semantics": {
                    "handler": "0x8C099166", "name": "save_or_restart_script_cursor",
                    "operand_words_consumed": 0, "return_value": 0x10,
                    "effects": ["operand cursor -> object+0x3FC",
                                "if object+0x438 & 0x04: saved cursor -> +0x3F8, flags &= ~0x04, flags |= 0x02, clear u16 +0x404",
                                "otherwise: object+0x438 &= ~0x02"],
                    "evidence": "docs/research/animation/ash-versus-uni-2026-10-01.md",
                    "execution_status": "static-command-presence; runtime execution requires a trace",
                }} if opcode == 0xA028 else {}),
            })
        mapped.append({"entry": entry_index, "offset": start,
                       "size": len(words) * 2, "words": words,
                       "commands": commands,
                       "confidence": "entry-and-command-boundaries-confirmed"})
    return {"status": "parsed", "entries": mapped,
            "opcode_census": census_sec4(entries),
            "interpreter_dispatch_domain": {
                "recognized_values": [
                    "0x0000", "0x0001", "0x0002", "0x0004", "0x0008",
                    "0x0010", "0x0020", "0x0040", "0x0080", "0x0015",
                    "0x0029", "0x0031", "0x0046", "0x0054", "0x008A",
                    "0x00A8", "0x00C2", "0x0100", "0x0200", "0x0400",
                    "0x0800", "0x1000", "0x2000",
                ],
                "dispatcher": "0x8C0BA950",
                "descriptor_consumer": "0x8C0C88E4",
                "descriptor_payload_values": {
                    "0x8C1119B8": 78, "0x8C1119BC": 114,
                    "0x8C1119C0": 118, "0x8C1119C4": 116,
                    "0x8C1119C8": 112, "0x8C1119CC": 115,
                    "0x8C1119D0": 113, "0x8C1119D4": 117,
                    "0x8C1119D8": 119, "0x8C1119DC": 65,
                    "0x8C1119E0": 66, "0x8C1119E4": 67,
                    "0x8C1119E8": 68, "0x8C1119EC": 69,
                    "0x8C1119F0": 83,
                },
                "case_shapes": [
                    {"value": "0x0000", "case_address": "0x8C0BAB44", "consumer_stream_length": 16},
                    {"value": "0x0001", "case_address": "0x8C0BAB6E", "consumer_stream_length": 16},
                    {"value": "0x0002", "case_address": "0x8C0BAB98", "consumer_stream_length": 16},
                    {"value": "0x0004", "case_address": "0x8C0BABC2", "consumer_stream_length": 16},
                    {"value": "0x0008", "case_address": "0x8C0BAC04", "consumer_stream_length": 16},
                    {"value": "0x0010", "case_address": "0x8C0BAC2E", "consumer_stream_length": 16},
                    {"value": "0x0020", "case_address": "0x8C0BAC58", "consumer_stream_length": 16},
                    {"value": "0x0040", "case_address": "0x8C0BAC82", "consumer_stream_length": 16},
                    {"value": "0x0080", "case_address": "0x8C0BACC4", "consumer_stream_length": 16},
                    {"value": "0x0015", "case_address": "0x8C0BADAE", "consumer_stream_length": 16},
                    {"value": "0x0029", "case_address": "0x8C0BADD8", "consumer_stream_length": 16},
                    {"value": "0x0031", "case_address": "0x8C0BACEE", "consumer_stream_length": 16},
                    {"value": "0x0046", "case_address": "0x8C0BAE02", "consumer_stream_length": 16},
                    {"value": "0x0054", "case_address": "0x8C0BAD42", "consumer_stream_length": 16},
                    {"value": "0x008A", "case_address": "0x8C0BAE44", "consumer_stream_length": 16},
                    {"value": "0x00A8", "case_address": "0x8C0BAD84", "consumer_stream_length": 16},
                    {"value": "0x00C2", "case_address": "0x8C0BAD18", "consumer_stream_length": 16},
                    {"value": "0x0100", "case_address": "0x8C0BAE6E", "consumer_stream_length": 12},
                    {"value": "0x0200", "case_address": "0x8C0BAE98", "consumer_stream_length": 12},
                    {"value": "0x0400", "case_address": "0x8C0BAEC2", "consumer_stream_length": 12},
                    {"value": "0x0800", "case_address": "0x8C0BAF04", "consumer_stream_length": 12},
                    {"value": "0x1000", "case_address": "0x8C0BAF2E", "consumer_stream_length": 12},
                    {"value": "0x2000", "case_address": "0x8C0BAF58", "consumer_stream_length": 12},
                ],
                "case_shape_status": "Ghidra-disassembled; all cases call 0x8C0C88E4, with 16-byte low-family and 12-byte high-family stream records",
                "status": "complete-switch-cases-recovered-by-Ghidra; cells are data descriptors",
            },
            "evidence": "Sec4 entry offsets and A0xx command boundaries are structurally confirmed; command gameplay semantics remain unresolved unless a consumer or runtime trace promotes them."}


def map_sec5_sec19(uni: UNIFile) -> dict:
    if 4 not in uni.sections or 5 not in uni.sections:
        return {"status": "missing"}
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    animations = ({animation.anim_id: animation for animation in
                   parse_animation_table(uni.sections[10].data)}
                  if 10 in uni.sections else {})
    descriptors = {descriptor.index: descriptor for descriptor in uni.tile_descriptors}
    rows = []
    for item in dispatch:
        entry = item["sec4_entry"]
        words = scripts[entry] if entry < len(scripts) else []
        anim_ids = [words[i + 1] for i, word in enumerate(words[:-1]) if word == 0xA001]
        animation_links = []
        for anim_id in anim_ids:
            animation = animations.get(anim_id)
            if animation is None:
                animation_links.append({"anim_id": anim_id, "status": "missing-sec10"})
                continue
            frame_ids = [record.frame_id for record in animation.records]
            descriptor_ids = sorted(set(frame_id for frame_id in frame_ids
                                        if frame_id in descriptors))
            animation_links.append({
                "anim_id": anim_id,
                "status": "linked-sec10",
                "sec10_offset": animation.offset,
                "sec10_size": animation.size,
                "record_offsets": [record.offset for record in animation.records],
                "frame_ids": frame_ids,
                "descriptor_ids": descriptor_ids,
                "descriptor_count": len(descriptor_ids),
                "descriptor_status": (
                    "all-resolved" if len(descriptor_ids) == len(set(frame_ids))
                    else "partial-or-alias"
                ),
            })
        rows.append({**item, "sec4_entry_valid": entry < len(scripts),
                     "anim_ids": anim_ids,
                     "animation_links": animation_links,
                     "confidence": "static-link"})
    return {"status": "parsed", "actions": rows,
            "evidence": "Sec5 actionID→Sec4 links are static; execution still requires runtime capture."}


def map_sec10(data: bytes) -> dict:
    animations = parse_animation_table(data)
    rows = []
    for animation in animations:
        records = []
        for index, record in enumerate(animation.records):
            layout = payload_layout(record.xflags, record.extra)
            minimum_consumed = total_length(record.xflags)
            handler_units = [
                {"unit": unit, "offset": offset, "size": size, "hex": raw}
                for unit, offset, size, raw in layout
                if unit != "tail"
            ]
            tail_units = [
                {"offset": offset, "size": size, "hex": raw}
                for unit, offset, size, raw in layout
                if unit == "tail"
            ]
            mapping_status = (
                "handler-truncated" if len(record.extra) < minimum_consumed
                else "handler-segmented-with-tail" if tail_units
                else "handler-segmented"
            )
            records.append({
                "index": index,
                "offset": record.offset,
                "length": record.length,
                "duration": record.duration,
                "flags": record.flags,
                "state": record.state,
                "flags2": record.flags2,
                "hitbox_flags": record.hitbox_active,
                "hitbox_mask": record.hitbox_mask,
                "hitbox_active": record.hitbox_active,
                "flags3": record.flags3,
                "tile_ref": record.tile_ref,
                "unknown14": record.unknown14,
                "frame_id": record.frame_id,
                "fid_flags": record.fid_flags,
                "descriptor_index": record.descriptor_index,
                "descriptor_extras_hex": record.descriptor_extras.hex(),
                "xflags": record.xflags,
                "hitboxes": [box.to_dict() for box in record.hitboxes],
                "extra_hex": record.extra.hex(),
                "extra_minimum_handler_length": minimum_consumed,
                "extra_handler_units": handler_units,
                "extra_unclassified_tail": tail_units,
                "extra_mapping_status": mapping_status,
            })
        rows.append({"anim_id": animation.anim_id, "offset": animation.offset,
                     "size": animation.size, "records": records,
                     "confidence": "frame-layout-confirmed"})
    all_records = [record for animation in rows for record in animation["records"]]
    mapping_counts = Counter(record["extra_mapping_status"] for record in all_records)
    return {"status": "parsed", "animations": rows,
            "extra_mapping_summary": {
                "records": len(all_records),
                "by_status": dict(sorted(mapping_counts.items())),
                "handler_model": "describe_runtime_extra_handlers.HANDLERS + HIGH_UNITS",
                "confidence": "handler-widths-runtime-recovered; field semantics remain per-handler",
            },
            "evidence": "Sec10 record layout and hitbox fields are runtime-correlated; record boundaries follow the runtime decoder (uni_decode_animation) rather than a byte signature, so record.length is the record's span in the section; recovered handler widths segment xflags payloads, while remaining tails and combat parameters stay external or unresolved."}


def map_sprite_path(uni: UNIFile) -> dict:
    """Map the graphic sections without promoting unresolved fields to names."""
    result = {"status": "parsed", "sections": {}, "confidence": "layout-confirmed"}
    descriptors = uni.tile_descriptors
    if 11 in uni.sections:
        sec11 = uni.sections[11]
        descriptor_offsets = []
        if len(sec11.data) >= 4:
            descriptor_count = u32(sec11.data, 0)
            raw_offsets = [u32(sec11.data, 4 + i * 4)
                           for i in range(descriptor_count)
                           if 4 + (i + 1) * 4 <= len(sec11.data)]
            for i, rel_offset in enumerate(raw_offsets):
                next_offset = (raw_offsets[i + 1]
                               if i + 1 < len(raw_offsets) else len(sec11.data))
                descriptor_offsets.append({
                    "index": i,
                    "file_offset": sec11.offset + rel_offset,
                    "relative_offset": rel_offset,
                    "size": max(0, next_offset - rel_offset),
                })
        result["sections"]["sec11"] = {
            "status": "parsed",
            "descriptor_count": len(descriptors),
            "descriptors": [
                {
                    "index": td.index,
                    "file_offset": (descriptor_offsets[td.index]["file_offset"]
                                     if td.index < len(descriptor_offsets) else None),
                    "size": (descriptor_offsets[td.index]["size"]
                             if td.index < len(descriptor_offsets) else None),
                    "format_byte0": td.format_byte0,
                    "format_byte1": td.format_byte1,
                    "width_units": td.width_units,
                    "height_units": td.height_units,
                    "flags": td.flags,
                    "header_hex": td.header.hex(),
                    "tile_refs": get_tile_refs(td),
                    "confidence": "layout-and-reference-decoder-confirmed",
                }
                for td in descriptors
            ],
            "evidence": "Section 10 frame_id values index this descriptor pool; descriptor masks/ref formats decode references toward Section 22.",
        }
    if 12 in uni.sections:
        config = parse_sec12_config(uni.sections[12].data,
                                    uni.sections[22].size if 22 in uni.sections else 0)
        result["sections"]["sec12"] = {
            "status": "parsed" if config else "unresolved",
            "config": config,
            "evidence": "Fixed header and tile-grid fields are parsed; renderer field semantics remain partially unresolved.",
        }
    for sid, container in ((13, uni.sosb_13), (15, uni.sosb_15)):
        key = f"sec{sid}"
        result["sections"][key] = {
            "status": "parsed" if container else "absent",
            "container": None if container is None else {
                "version": container.version,
                "payload_size": container.payload_size,
                "entry_count": container.entry_count,
                "pages": [
                    {
                        "index": page.index,
                        "page_idx": page.page_idx,
                        "data_size": page.data_size,
                        "extra_offset": page.extra_offset,
                        "rel_offset": page.rel_offset,
                        "header_hex": page.header.hex(),
                    }
                    for page in container.pages
                ],
            },
            "evidence": "SOSB directory and 64-byte SOSP page headers are parsed; page-to-descriptor ownership is not inferred.",
        }
    for sid, count in ((14, len(uni.sosb_13.pages) if uni.sosb_13 else 0),
                       (16, len(uni.sosb_15.pages) if uni.sosb_15 else 0)):
        result["sections"][f"sec{sid}"] = {
            "status": "parsed" if sid in uni.sections else "absent",
            "records": parse_triplet_table(uni.sections[sid].data, count)
            if sid in uni.sections else None,
            "evidence": "Six-byte prefix is retained as u16 plus float32 observation; field semantics and consumer remain unresolved.",
        }
    if 22 in uni.sections:
        tile_count = uni.sections[22].size // 32
        result["sections"]["sec22"] = {
            "status": "parsed",
            "tile_count": tile_count,
            "tile_stride": 32,
            "file_offset": uni.sections[22].offset,
            "last_complete_tile_end": uni.sections[22].offset + tile_count * 32,
            "trailing_bytes": uni.sections[22].size % 32,
            "evidence": "Raw 4bpp tile payload is indexed by decoded Section 11 references; tile pixel semantics are confirmed by the renderer, while unused/extra tiles remain preserved as raw data.",
        }
    return result


def runtime_probe_evidence() -> dict:
    """Summarize the existing frame capture without inventing action links."""
    source = ROOT / "rom_samples" / "kof_xi_hitboxes_20260330_204609.ndjson"
    if not source.exists():
        return {"status": "not-present"}
    frames = []
    with source.open(encoding="utf-8") as handle:
        for line in handle:
            try:
                frames.append(json.loads(line))
            except json.JSONDecodeError:
                continue
    if not frames:
        return {"status": "empty", "source": str(source.relative_to(ROOT))}

    summary = {
        "status": "observed-runtime-evidence",
        "source": str(source.relative_to(ROOT)),
        "frame_count": len(frames),
        "frame_range": [frames[0].get("frame"), frames[-1].get("frame")],
        "players": [],
        "same_frame_attack_box_overlaps": 0,
        "observed_active_character_pairs": sorted({
            (players[0].get("char_id"), players[1].get("char_id"))
            for row in frames
            for players in [row.get("players", [])[:2]]
            if len(players) == 2 and players[0] and players[1]
        }),
        "observed_team_character_ids": sorted({
            member.get("char_id")
            for row in frames
            for player in row.get("players", [])
            for member in player.get("team", [])
            if member.get("char_id") is not None
        }),
        "action_id_status": "absent-from-source",
        "mapping_status": "frame-linked-only",
        "evidence": "Health, stun, guard and attack/vulnerability boxes are captured, but no actionID or UNI selector is present; values cannot be promoted to per-action damage/stun fields.",
    }
    for side in (0, 1):
        previous = None
        health_deltas = []
        stat_change_count = 0
        attack_frames = 0
        stun_timer_frames = 0
        for row in frames:
            player = row.get("players", [])[side]
            team = [(item.get("health"), item.get("stun"), item.get("guard"))
                    for item in player.get("team", [])]
            if previous is not None and team != previous:
                stat_change_count += 1
                for slot, (before, after) in enumerate(zip(previous, team)):
                    if before[0] != after[0] or before[1] != after[1] or before[2] != after[2]:
                        health_deltas.append({
                            "frame": row.get("frame"), "slot": slot,
                            "health_before": before[0], "health_after": after[0],
                            "stun_before": before[1], "stun_after": after[1],
                            "guard_before": before[2], "guard_after": after[2],
                        })
            previous = team
            if any(box.get("box_type") == "attack" for box in player.get("hitboxes", [])):
                attack_frames += 1
            if player.get("stun_timer", 0):
                stun_timer_frames += 1
        summary["players"].append({
            "player": side + 1,
            "team_stat_change_frames": stat_change_count,
            "attack_box_frames": attack_frames,
            "stun_timer_frames": stun_timer_frames,
            "first_stat_changes": health_deltas[:32],
        })

    for row in frames:
        players = row.get("players", [])
        if len(players) != 2:
            continue
        for attacker, defender in ((players[0], players[1]), (players[1], players[0])):
            for attack in attacker.get("hitboxes", []):
                if attack.get("box_type") != "attack":
                    continue
                for target in defender.get("hitboxes", []):
                    if target.get("box_type") not in {"vulnerable", "collision"}:
                        continue
                    if (abs(attack["world_cx"] - target["world_cx"]) <= attack["half_w"] + target["half_w"]
                            and abs(attack["world_cy"] - target["world_cy"]) <= attack["half_h"] + target["half_h"]):
                        summary["same_frame_attack_box_overlaps"] += 1
    return summary


def map_file(path: Path) -> dict:
    raw = path.read_bytes()
    uni = UNIFile.parse(raw)
    result = {
        "format": "KOF XI Atomiswave UNI mapped sidecar",
        "source": path.name,
        "character": source_identity(path),
        "source_sha256": hashlib.sha256(raw).hexdigest(),
        "header": {"num_entries": uni.num_entries, "config_offset": uni.config_offset},
        "sections": section_directory(uni),
        "coverage": {
            "observed_section_ids": sorted(uni.sections),
            "unobserved_standard_section_ids": [sid for sid in range(1, 23) if sid not in uni.sections],
            "section_21_status": "absent-in-source" if 21 not in uni.sections else "present",
        },
        "mapping_policy": {
            "confirmed": "consumer or reproducible runtime evidence",
            "candidate": "static structure or controlled correlation without runtime consumer",
            "unknown": "raw bytes retained, no semantic name assigned",
        },
        "ghidra_evidence": {
            "program": "/ax3201p01.fmem1.dec",
            "image_base": "0x8C00FF00",
            "sec3_getter_indirect_consumers": [
                {"index": 2, "caller": "0x8C0A5A80", "role": "resolves a three-word parameter record and applies sign/scale selection"},
                {"index": 5, "caller": "0x8C07FF10", "role": "selects one of four threshold words from a parameter record"},
                {"index": 6, "caller": "0x8C0CF05C", "role": "reads a byte table by selector with a local fallback"},
            ],
            "sec18_runtime_consumer": {
                "status": "confirmed-static-runtime-table-route",
                "consumer": "0x8C0E82D0",
                "handler_table": "0x8C131D38",
                "handler_category": 10,
                "category_selector": "0x8C0E4DF4",
                "loop": "0x8C0E27AC",
                "common_caller": "0x8C0E24E4",
                "table_getter": "0x8C0BCD48",
                "table_descriptor_getter": "0x8C0BCBC8",
                "getter_call": {
                    "descriptor_field": "+0xDC",
                    "selector_field": "+0xEA",
                    "state_field": "+0xF7",
                    "table_selector": 2,
                    "descriptor_group": "(object+0xDC & 0x0C)>>2",
                },
                "runtime_lookup_formula": {
                    "selector_byte_table_literal": "0x8C0BCC28 -> 0x8C35B058",
                    "row_pointer_table_literal": "0x8C0BCC2C -> 0x8C35B234",
                    "row_stride_literal": "0x8C0BCC26 = 0x98 bytes",
                    "row_pointer": "u32(0x8C35B234 + byte[0x8C35B058 + descriptor_index] * 0x98)",
                    "character_offset": "u16(row_pointer + 2*charID); if 0xFFFF, use u16(row_pointer)",
                    "selected_base": "row_pointer + character_offset",
                    "record_pointer": "selected_base + u16(selected_base + 2*table_selector)",
                    "table_selector_used_by_82D0": 2,
                    "sentinel": "0xFFFF",
                    "confidence": "static-addressing-formula; pointer contents are runtime data",
                },
                "dispatch_tables": {
                    "primary": {
                        "address": "0x8C131D38",
                        "caller": "0x8C0E4660",
                        "index": "inclusive category 0..19 from 0x8C0E4DF4",
                        "entries": [
                            "0x8C0E737A", "0x8C0E7410", "0x8C0E7690", "0x8C0E7898", "0x8C0E79FC",
                            "0x8C0E7D7E", "0x8C0E7F2A", "0x8C0E7F64", "0x8C0E84DE", "0x8C0E806C",
                            "0x8C0E82D0", "0x8C0E84DE", "0x8C0E84DE", "0x8C0E84DE", "0x8C0E84DE",
                            "0x8C0E84DE", "0x8C0E84DE", "0x8C0E84DE", "0x8C0E84DE", "0x8C0E84DE",
                        ],
                    },
                    "secondary": {
                        "address": "0x8C131D88",
                        "caller": "0x8C0E46C4",
                        "index": "inclusive category 0..19 from 0x8C0E4DF4",
                        "entries": [
                            "0x8C0E8670", "0x8C0E880A", "0x8C0E8670", "0x8C0E886C", "0x8C0E8962",
                            "0x8C0E8962", "0x8C0E8B8C", "0x8C0E880A", "0x8C0E8E60", "0x8C0E8962",
                            "0x8C0E8962", "0x8C0E8F38", "0x8C0E8F38", "0x8C0E8F38", "0x8C0E8F38",
                            "0x8C0E8F38", "0x8C0E8EE0", "0x8C0E8F38", "0x8C0E8F38", "0x8C0E8F94",
                        ],
                    },
                },
                "record": {
                    "stride": 8,
                    "index": "param_1",
                    "low_byte_accumulation": "up to 4 low bytes, sum until runtime limit",
                    "high_byte_dispatch": [
                        {"range": "<2", "handler": "0x8C0E7690", "argument": "high*5+10"},
                        {"range": "2..7", "handler": "0x8C0E79FC", "argument": "high-2"},
                        {"range": "8..9", "handler": "0x8C0E79FC", "argument": "high+1"},
                        {"range": "10..19", "handler": "0x8C0E7D7E", "argument": "high-9"},
                        {"range": ">=20", "handler": "0x8C0E806C", "argument": "high-20"},
                    ],
                },
                "mode_consumers": {
                    "0": ["0x8C0E532C", "0x8C0E54BC", "0x8C0E5658", "0x8C0E5798"],
                    "1": ["0x8C0E806C"],
                    "2": ["0x8C0E82D0"],
                    "3": ["0x8C0E44AE"],
                    "4": ["0x8C0E44AE"],
                    "5": ["0x8C0E44AE"],
                },
                "mode_consumer_confidence": "static-decompiler-confirmed; runtime selector/object association remains open",
                "confidence": "static-decompiler-confirmed; exact Sec18 subsection/action association remains runtime-open",
                "runtime_probe": {
                    "date": "2026-09-23",
                    "state": "kofxi_3.state",
                    "mode": 2,
                    "file_block_candidate": 3,
                    "watched_records": {
                        "0": "0x8CE52D0C",
                        "1": "0x8CE52D14",
                        "8": "0x8CE52D4C",
                        "15": "0x8CE52D84",
                    },
                    "actions": ["idle", "BTN_SOUTH", "BTN_NORTH", "BTN_WEST", "HAT_RIGHT", "HAT_UP"],
                    "category_10_consumer_seen": False,
                    "consumer_seen": False,
                    "queue_breakpoint": "0x8C0E84EA",
                    "queue_breakpoint_seen": False,
                    "queue_cursor_observed": False,
                    "entry_points": ["0x8C0E7F2A", "0x8C0E7F64"],
                    "entry_points_seen": False,
                    "read_watch_result": "no-CPU-read-observed",
                    "all_16_mode2_candidates_watched": True,
                    "all_16_mode2_candidates_result": "no-CPU-read-observed",
                    "resolver_probe": {
                        "state": "kofxi.state",
                        "protocol": "resolver-only; early GDB breakpoint before savestate execution; transition-input coin/start/confirm",
                        "resolver_address": "0x8C0BCD48",
                        "calls_observed": 0,
                        "scope": "state 0; no active player section required",
                    },
                    "target_note": "mode 2 candidate; third structural block, not Sec18.6",
                    "additional_states": {
                        "kofxi_3.state": "active-fight control; no queue/category/consumer/read-watch hits",
                        "kofxi_2.state": "corrected mode-2 block3; no queue/category/consumer/read-watch hits; teardown SIGSEGV only",
                        "kofxi_0.state": "not a valid active-fight scene (player+0x200 NULL)",
                        "kofxi_1.state": "not a valid active-fight scene (player+0x200 NULL)",
                        "kofxi_4.state": "no hits before Flycast teardown SIGSEGV",
                    },
                    "classification": "bounded-negative; category-selection-open",
                },
                "evidence_doc": "docs/research/animation/sec2-dispatch-object.md",
            },
            "functions": [
                {"address": "0x8C07D114", "name": "uni_sec1_decode_record", "role": "decodes one Sec1 11-word record"},
                {"address": "0x8C07CD44", "name": "uni_sec1_apply_selected_state", "role": "selects and applies Sec1 state records"},
                {"address": "0x8C0BC748", "name": "uni_sec17_get_row_base", "role": "resolves a Sec17 row base"},
                {"address": "0x8C0BC7F0", "name": "uni_sec2_get_record_base", "role": "resolves a Sec2 offset-table entry"},
                {"address": "0x8C0BC8E8", "name": "uni_select_script_table", "role": "selects Sec4, Sec6, or Sec8 from descriptor flags"},
                {"address": "0x8C0BC664", "name": "uni_get_active_script_table", "role": "returns the active script-table pointer used by the interpreter"},
                {"address": "0x8C081424", "name": "uni_sec1_select_output", "role": "selects fields from decoded Sec1 output"},
                {"address": "0x8C07DD38", "name": "uni_sec1_validate_record", "role": "iterates nine validators over the decoded Sec1 temporary record"},
                {"address": "0x8C07DD9C", "name": "uni_sec1_validator_DD9C", "role": "runtime parameter and flag validator"},
                {"address": "0x8C07DEA8", "name": "uni_sec1_validator_DEA8", "role": "runtime parameter/index validator"},
                {"address": "0x8C07DF88", "name": "uni_sec1_validator_DF88", "role": "index/range validator"},
                {"address": "0x8C07E3A6", "name": "uni_sec1_validator_E3A6", "role": "decoded-field side-effect helper"},
                {"address": "0x8C07E8FC", "name": "uni_sec1_validator_E8FC", "role": "derived output word validator"},
                {"address": "0x8C07E94C", "name": "uni_sec1_validator_E94C", "role": "position/runtime coordinate validator"},
                {"address": "0x8C07EB0A", "name": "uni_sec1_validator_EB0A", "role": "runtime mask validator"},
                {"address": "0x8C07EBE2", "name": "uni_sec1_validator_EBE2", "role": "runtime state flag validator"},
                {"address": "0x8C07ECB6", "name": "uni_sec1_validator_ECB6", "role": "runtime mode validator"},
                {"address": "0x8C096016", "name": "uni_script_entry_address", "role": "resolves one entry from the selected script table"},
                {"address": "0x8C0BA950", "name": "uni_script_interpret_entry", "role": "reads three-word script commands and dispatches handlers"},
                {"address": "0x8C0BB05C", "name": "uni_sec1_event_builder", "role": "decodes Sec1 for both players and builds state/event descriptors"},
                {"address": "0x8C0B6388", "name": "uni_descriptor_context_classify", "role": "resolves a two-level descriptor row, reads record+0x50, and classifies the Sec1 script context"},
                {"address": "0x8C0BCA26", "name": "uni_descriptor_select_base", "role": "selects the runtime descriptor base from selector table 0x8C35B058 with 0x98-byte rows"},
                {"address": "0x8C0B7EC8", "name": "uni_context_distance_gate", "role": "applies class-dependent distance eligibility thresholds"},
                {"address": "0x8C07D8EC", "name": "uni_context_flag_gate", "role": "maps context classes to runtime enable bits"},
                {"address": "0x8C0B374C", "name": "uni_context_class20_filter", "role": "filters for context class 0x20"},
                {"address": "0x8C0B4482", "name": "uni_context_non70_filter", "role": "filters context classes carrying 0x70"},
                {"address": "0x8C0B9234", "name": "uni_runtime_update_dispatch", "role": "per-frame dispatcher that invokes the Sec1 event builder"},
                {"address": "0x8C07E470", "name": "uni_check_transition_window", "role": "gates a transition using the runtime action-state ring"},
                {"address": "0x8C07E536", "name": "uni_match_transition_script", "role": "matches three-word transition commands and alternate routes"},
                {"address": "0x8C07E806", "name": "uni_select_transition_route", "role": "selects per-mask transition route tables"},
                {"address": "0x8C07CC08", "name": "uni_transition_read_and_mark_state", "role": "reads and marks a 2-bit transition state entry"},
                {"address": "0x8C07CC50", "name": "uni_transition_mark_consumed", "role": "marks a transition entry as consumed"},
                {"address": "0x8C0C88E4", "name": "FUN_8C0C88E4", "role": "common consumer called with script-handler descriptor data; no direct health, stun, or damage write observed"},
                {"address": "0x8C082D78", "name": "uni_sec10_decode_runtime_hitboxes", "role": "decodes the runtime Sec10 stream and materializes 10-byte hitbox records"},
                {"address": "0x8C0B28DC", "name": "combat_hitbox_pair_dispatch", "role": "pairs runtime hitbox records and routes accepted pairs to the collision callback"},
                {"address": "0x8C0B299C", "name": "combat_hitbox_type_dispatch", "role": "dispatches a runtime hitbox by its type"},
                {"address": "0x8C0B2AF8", "name": "combat_hitbox_relation_dispatch", "role": "dispatches the relation between two runtime hitbox types"},
                {"address": "0x8C0B4768", "name": "combat_collision_result_callback", "role": "collision callback that queues collision metadata and updates collision state; no direct health/stun write observed"},
                {"address": "0x8C0B4C86", "name": "combat_queue_collision_event", "role": "queues accepted collision metadata into runtime event/state buffers"},
                {"address": "0x8C0B4DC0", "name": "combat_test_box_overlap", "role": "performs geometric overlap tests on two runtime box records"},
                {"address": "0x8C0B5096", "name": "combat_update_collision_center", "role": "updates the center and extent fields of collision state"},
                {"address": "0x8C0B51B8", "name": "combat_update_collision_state", "role": "updates a collision-state byte through a function pointer"},
                {"address": "0x8C0A55A4", "name": "combat_apply_hit_effect", "role": "applies hit, secondary and stun effects to runtime actor state"},
                {"address": "0x8C0AD8AE", "name": "combat_resolve_hit_event", "role": "resolves collision result and selects normal-hit, guard or alternate effect mode"},
                {"address": "0x8C0A5378", "name": "combat_compute_damage_effect", "role": "computes final negative health effect"},
                {"address": "0x8C0A500C", "name": "combat_scale_damage_parameter", "role": "selects parameter fields 2, 3, or 8 and applies flag-controlled scaling"},
                {"address": "0x8C0A54E8", "name": "combat_compute_secondary_effect", "role": "computes a secondary effect from parameter field 5"},
                {"address": "0x8C0A5464", "name": "combat_compute_stun_effect", "role": "computes stun/secondary effect from parameter field 2"},
                {"address": "0x8C06EAE4", "name": "uni_sec17_apply_combat_state", "role": "consumes Sec17 signed-byte/flag lanes through external parameter tables and updates effect/state accumulators; no direct UNI-byte or health write observed"},
                {"address": "0x8C0A77F8", "name": "combat_damage_magnitude_bucket", "role": "maps negative effect magnitude to a bucket"},
                {"address": "0x8C0A784E", "name": "combat_map_receiver_damage", "role": "maps bucket through runtime-parameter-dependent byte tables"},
                {"address": "0x8C0CCAA0", "name": "uni_initialize_roster_objects", "role": "constructs runtime object/roster slots and descriptor sources"},
                {"address": "0x8C0CAD06", "name": "uni_object_descriptor_init_call", "role": "indirect call site that passes the constructed descriptor into object initialization"},
                {"address": "0x8C0D05CE", "name": "object_descriptor_asset_count", "role": "uses descriptor bits 0x30/0x0C to select two-entry asset groups"},
                {"address": "0x8C0D063C", "name": "object_descriptor_asset_slot", "role": "resolves an occupied asset slot using descriptor bits 0x30/0x0C"},
                {"address": "0x8C0D0714", "name": "object_descriptor_roster_pair_builder", "role": "reads the +0xEA selector and builds two roster/asset objects"},
                {"address": "0x8C0BCF8C", "name": "combat_get_parameter_byte", "role": "reads a byte lane from a runtime parameter record"},
                {"address": "0x8C0A377A", "name": "combat_select_parameter_descriptor", "role": "selects a descriptor from runtime registry 0x8C27CC0C using bits 0x30/0x0C"},
                {"address": "0x8C0A3806", "name": "combat_get_descriptor_payload", "role": "returns descriptor+0x10 payload"},
                {"address": "0x8C0BCEE8", "name": "combat_select_parameter_table", "role": "selects the runtime parameter table"},
                {"address": "0x8C0BCF20", "name": "combat_get_parameter_record", "role": "resolves a parameter record through a u16 offset directory"},
                {"address": "0x8C0BCFEE", "name": "combat_get_parameter_field", "role": "reads one field from an 18-byte parameter record"},
                {"address": "0x8C07961E", "name": "runtime_object_initialize_from_descriptor", "role": "stores the selected descriptor payload and initializes the runtime object selector fields"},
                {"address": "0x8C0DC6B4", "name": "runtime_object_reset_and_dispatch_state", "role": "resets object state fields and dispatches active object-state bits"},
                {"address": "0x8C0DCAA8", "name": "runtime_object_dispatch_state_bits", "role": "clears active state bits and calls the per-bit object-state handlers"},
                {"address": "0x8C0CCAA0", "name": "uni_initialize_roster_objects", "role": "builds roster/object state and indirectly invokes the selected-object initializer"},
                {"address": "0x8C0E24E4", "name": "uni_sec18_consumer_24E4", "role": "common auxiliary-table state loop"},
                {"address": "0x8C0E27AC", "name": "uni_sec18_consumer_27AC", "role": "iterates up to 11 auxiliary entries"},
                {"address": "0x8C0E82D0", "name": "uni_sec18_consumer_82D0", "role": "8-byte record cursor and high-byte class dispatch"},
                {"address": "0x8C0E84EA", "name": "uni_sec18_process_event_queue", "role": "walks the object event-byte queue and filters category dispatch"},
                {"address": "0x8C0E604C", "name": "uni_sec18_category_range_contains", "role": "shared threshold-range predicate for categories 0..19"},
                {"address": "0x8C0E46C4", "name": "uni_sec18_dispatch_category_post", "role": "secondary category post-dispatch table"},
                {"address": "0x8C0E8962", "name": "uni_sec18_consumer_8962", "role": "secondary-table handler for category 4"},
                {"address": "0x8C0E72CE", "name": "uni_sec18_secondary_mode_from_byte", "role": "maps a secondary cursor byte to a mode"},
                {"address": "0x8C0E71B0", "name": "uni_sec18_secondary_consumer_helper", "role": "secondary handler state update and dispatch helper"},
                {"address": "0x8C0E7F2A", "name": "uni_sec18_category6_entry", "role": "category 6 queue entry in mode 1"},
                {"address": "0x8C0E7F64", "name": "uni_sec18_category7_entry", "role": "category 7 queue entry in normal mode"},
                {"address": "0x8C0E44AE", "name": "uni_sec18_modes345_state_resolver", "role": "consumes Sec18 modes 4, 3, and 5 in a chained state resolution"},
                {"address": "0x8C0E532C", "name": "uni_sec18_mode0_distance_bucket", "role": "mode 0 distance bucket"},
                {"address": "0x8C0E54BC", "name": "uni_sec18_mode0_pair_range_check", "role": "mode 0 pair range check"},
                {"address": "0x8C0E5658", "name": "uni_sec18_mode0_window_check", "role": "mode 0 window check"},
                {"address": "0x8C0E5798", "name": "uni_sec18_mode0_window_check_alt", "role": "mode 0 alternate window check"},
                {"address": "0x8C0E806C", "name": "uni_sec18_mode1_payload_consumer", "role": "mode 1 payload consumer"},
                {"address": "0x8C0BCD48", "name": "runtime_get_descriptor_table_record", "role": "runtime descriptor table getter"},
                {"address": "0x8C0BCBC8", "name": "runtime_get_descriptor_table_base", "role": "runtime descriptor table row base"},
            ],
            "runtime_object_state": {
                "status": "consumer-confirmed-external-runtime-object",
                "object_fields": {
                    "+0xDC": {"type": "u32", "role": "descriptor/receiver-map selector", "writer": "0x8C07961E", "confidence": "confirmed-static"},
                    "+0xEA": {"type": "u16", "role": "active character selector used by parameter lookup", "writer": "0x8C07961E", "confidence": "confirmed-static-runtime"},
                    "+0xEC": {"type": "u16", "role": "runtime action identifier", "writer": "0x8C07961E reset; gameplay writers unresolved", "confidence": "offset-confirmed-semantic-runtime-linked"},
                    "+0xF7": {"type": "u8", "role": "object state byte consumed by Sec1[0] selection and state handlers", "initializer": "0x8C07961E writes zero", "other_writers": "0x8C0DCC7A–0x8C0DDEC6", "confidence": "consumer-confirmed-field; gameplay name unresolved"},
                    "+0xF8": {"type": "u32", "role": "active object-state bitmask dispatched through 0x8C131BA8", "set_dispatcher": "0x8C0DC65A", "clear_dispatcher": "0x8C0DCAA8", "confidence": "consumer-confirmed-bitmask"},
                    "+0x498": {"type": "u32", "role": "state normalization/handler scratch field", "consumer": "0x8C0DC6B4 family", "confidence": "access-confirmed-semantic-unresolved"},
                    "+0x49C": {"type": "u32", "role": "state normalization/handler scratch field", "consumer": "0x8C0DC6B4", "confidence": "access-confirmed-semantic-unresolved"},
                    "+0x4EC": {"type": "u16", "role": "health/effect target written by combat application route", "consumer": "0x8C0A55A4", "confidence": "runtime-confirmed"},
                },
                "descriptor_source": {
                    "table_base": "0x8C27CC0C",
                    "descriptor_stride": "0x1F8",
                    "payload_offset": "0x10",
                    "selection": "bits 0x30 and 0x0C of +0xDC select the descriptor row/column",
                    "initializer": "0x8C07961E",
                    "confidence": "confirmed-static-runtime-registry",
                },
                "uni_boundary": "The UNI supplies action/script/animation inputs; these object fields and descriptor tables are executable runtime state external to the UNI bytes.",
            },
            "script_handler_descriptors": {
                "status": "data-descriptors-not-damage-functions",
                "common_consumer": "0x8C0C88E4",
                "entries": [
                    {"dispatch_value": "0x00", "pointer_cell": "0x8C0BABEC", "descriptor": "0x8C1119B8"},
                    {"dispatch_value": "0x01", "pointer_cell": "0x8C0BABF8", "descriptor": "0x8C1119BC"},
                    {"dispatch_value": "0x02", "pointer_cell": "0x8C0BABFC", "descriptor": "0x8C1119C0"},
                    {"dispatch_value": "0x04", "pointer_cell": "0x8C0BAC00", "descriptor": "0x8C1119C4"},
                    {"dispatch_value": "0x10", "pointer_cell": "0x8C0BACB8", "descriptor": "0x8C1119CC"},
                    {"dispatch_value": "0x20", "pointer_cell": "0x8C0BACBC", "descriptor": "0x8C1119D0"},
                    {"dispatch_value": "0x40", "pointer_cell": "0x8C0BACC0", "descriptor": "0x8C1119D4"}
                ],
                "interpretation": "The interpreter passes descriptor pointers to a shared consumer. Raw Sec4 A0xx words must not be equated with these low dispatch values without proving the selected runtime table and transformation."
            },
                "transition_consumer": {
                "status": "confirmed-generic-consumer",
                "matcher": "0x8C07E536",
                "gate": "0x8C07E470",
                "route_selector": "0x8C07E806",
                "route_selector_formula": "route = route_table[mask_class][side_index]; mask_class is 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, or fallback",
                "route_table_pointer_cells": [
                    {"mask": "0x01", "pointer_cell": "0x8C07E870", "table": "0x8C12A700"},
                    {"mask": "0x02", "pointer_cell": "0x8C07E874", "table": "0x8C12A718"},
                    {"mask": "0x04", "pointer_cell": "0x8C07E878", "table": "0x8C12A730"},
                    {"mask": "0x08", "pointer_cell": "0x8C07E8E4", "table": "0x8C12A738"},
                    {"mask": "0x10", "pointer_cell": "0x8C07E8E8", "table": "0x8C12A708"},
                    {"mask": "0x20", "pointer_cell": "0x8C07E8EC", "table": "0x8C12A710"},
                    {"mask": "0x40", "pointer_cell": "0x8C07E8F0", "table": "0x8C12A720"},
                    {"mask": "0x80", "pointer_cell": "0x8C07E8F4", "table": "0x8C12A728"},
                    {"mask": "fallback", "pointer_cell": "0x8C07E8F8", "table": "0x8C12A700"},
                ],
                "route_table_index": "side_index is multiplied by 4 to select a u32 pointer from the selected table",
                "entry_directory": "transition_table[entry] = transition_table + (u16(transition_table + 2 + entry*2) >> 1) words",
                "command_layout": {
                    "stride_words": 3,
                    "word0": "target/state selector passed to the transition-result resolver",
                    "word1": "low field 0x001F; timing field 0x0FE0; alternate-route bit 0x4000",
                    "word2": "input/state mask tested after FUN_8C07F4DC normalization",
                },
                "state_ring": {
                    "read_and_mark": "0x8C07CC08",
                    "consume_mark": "0x8C07CC50",
                    "two_bit_read": "state_words[index >> 4] >> (2 * (index & 0x0F)) & 0x03",
                    "visited_bit": "state_words[index >> 4] |= 1 << (2 * (index & 0x0F))",
                    "consumed_bit": "consumed_words[index >> 4] |= 2 << (2 * (index & 0x0F))",
                    "base_pointers": {"state": "PTR_DAT_8C07CC4C", "consumed": "PTR_DAT_8C07CC94"},
                },
                "word1_masks": {"low_bits": "0x001F", "timing_mask": "0x0FE0", "alternate_route_bit": "0x4000"},
                    "word2_word3": "matched as state/input masks after FUN_8C07F4DC normalization",
                    "matcher_semantics": {
                        "function": "0x8C07E536",
                        "direct_callers": ["0x8C07E470"],
                        "alternate_route_callers": ["0x8C07E746", "0x8C07E784", "0x8C07E7B4"],
                        "runtime_ring_record": {
                            "base": "PTR_LAB_8C07E58C + side_index * stride",
                            "current_frame": "+0x1A",
                            "phase_duration": "+0x1C",
                            "state_mask": "+0x1E",
                        },
                        "window_formula": "low5(word1) is decremented by consumed phase durations; current ring index = (((current_frame - matched_frames - start_frame) + 0x40) normalized) & 0x3F",
                        "timing_field": "(word1 & 0x0FE0) >> 5; matcher accepts when the matched phase consumes this remaining window",
                        "boundaries": {"max_relative_frames": 64, "command_count_source": "first u16 at transition entry"},
                        "confidence": "Ghidra-decompiler-confirmed-control-flow",
                    },
                    "dispatch_split": {
                        "dispatcher": "0x8C07E3EC",
                        "direct_caller": "0x8C07E3A6",
                        "state_mask_range": "param_2 0x00..0x22",
                        "transition_script_range": "param_2 >= 0x23; script_entry_index = param_2 - 0x23",
                        "state_mask_consumer": "0x8C07E01E",
                        "state_mask_accessor_modes": {"normal": 1, "alternate": 2},
                        "transition_table_consumers": ["0x8C07E470", "0x8C07F724", "0x8C080E40"],
                        "confidence": "Ghidra-decompiler-confirmed-dispatch-boundary",
                    },
                    "transition_record_matcher": {
                        "function": "0x8C07F724",
                        "record_stride_bytes": 24,
                        "record_count": "caller-supplied",
                        "fields_observed": {
                            "+0x00": "candidate result/action value",
                            "+0x02/+0x04": "state/input masks tested against normalized state",
                            "+0x08": "byte argument passed to the matched transition handler",
                            "+0x0A": "minimum threshold compared with runtime lane 0",
                            "+0x0C": "decrement/duration value used after the lane-0 match",
                            "+0x0E": "minimum threshold compared with runtime lane 1",
                            "+0x10": "decrement/duration value used after the lane-1 match",
                            "+0x12": "condition selector byte",
                            "+0x14": "condition flags and route/state gates",
                        },
                        "effects_after_match": "updates transition/effect state and returns a packed result; no direct health write observed",
                        "confidence": "Ghidra-decompiler-confirmed-layout-and-consumers; gameplay field names unresolved",
                    },
                    "matcher_caller_families": {
                        "status": "static-callers-classified-by-table-shape",
                        "generic_dispatcher": "0x8C07F724",
                        "families": [
                            {
                                "functions": ["0x8C07FFD8"],
                                "record_counts": [3],
                                "selection": "single fixed table; gated by state bits",
                                "effect": "optional transition/result probe",
                            },
                            {
                                "functions": ["0x8C080120"],
                                "record_counts": "runtime pointer table selected by local_a/local_9; local_9 has five state-mask classes",
                                "selection": "object flags choose route class; object +0x1C chooses dynamic selector vs fixed selector",
                                "effect": "main transition route; non-default result invokes a post-transition handler",
                            },
                            {
                                "functions": ["0x8C0803D8", "0x8C080488", "0x8C080534", "0x8C0805E0"],
                                "record_counts": [5, 10],
                                "selection": "normalized selector bit 0 chooses a runtime pointer table; bit 1 chooses fixed 5-record or 10-record fallback",
                                "effect": "parallel transition families sharing the same matcher contract",
                            },
                            {
                                "functions": ["0x8C080764"],
                                "record_counts": [5, 10],
                                "selection": "same 1/2-bit selector split, through indirect matcher pointers",
                                "effect": "parallel transition family; indirect calls preserve the common record contract",
                            },
                            {
                                "functions": ["0x8C080842"],
                                "record_counts": [7, 8],
                                "selection": "state flags and signed substate bytes choose one of two 8-record tables or a 7-record fallback",
                                "effect": "special state transition path with explicit result overrides 0x3D, 0x3E, and 0x46",
                            },
                            {
                                "functions": ["0x8C080CD0", "0x8C080D10", "0x8C080D84", "0x8C080DD0", "0x8C080E08"],
                                "record_counts": [1, 2, 4, 5],
                                "selection": "fixed small tables selected by state flags; the last two pass matcher mode 1",
                                "effect": "auxiliary transition/effect routes; actionID association remains runtime-dependent",
                            },
                        ],
                        "confidence": "Ghidra-decompiler-confirmed-caller-shapes; actionID-to-family mapping unresolved",
                    },
                    "transition_family_dispatcher": {
                        "function": "0x8C080034",
                        "priority_order": [
                            {"object_offset": "+0x490", "mask": "0x2000", "callee": "0x8C080120"},
                            {"object_offset": "+0x48C", "mask": "0x0020", "callee": "0x8C08026C"},
                            {"object_offset": "+0x48C", "mask": "0x1000", "callee": "0x8C0803D8"},
                            {"object_offset": "+0x48C", "mask": "0x0010", "callee": "0x8C080488"},
                            {"object_offset": "+0x48C", "mask": "0x0008", "callee": "0x8C080534"},
                            {"object_offset": "+0x48C", "mask": "0x0004", "callee": "0x8C0805E0"},
                            {"object_offset": "+0x48C", "mask": "0x0038", "callee": "0x8C080688"},
                            {"object_offset": "fallback", "mask": "none", "callee": "0x8C080764"},
                        ],
                        "interpretation": "A single object-state dispatcher chooses the transition family before the common matcher; overlapping masks are resolved in listed priority order.",
                        "confidence": "Ghidra-decompiler-confirmed-offsets-masks-and-priority",
                    },
                    "transition_handler_registry": {
                        "table_base": "0x8C12B3C0",
                        "registered_handler": "0x8C077D12",
                        "handler_role": "guarded wrapper that invokes the family dispatcher 0x8C080034 through a function-pointer cell",
                        "observed_table_offsets": ["+0x4C", "+0xD4", "+0xEC"],
                        "table_values": {
                            "+0x4C": "0x8C077D12",
                            "+0xD4": "0x8C077D12",
                            "+0xEC": "0x8C077D12",
                        },
                        "related_helper_entries": {
                            "0x8C07794C": {
                                "observed_table_roles": "repeated helper pointer in the same registry",
                                "gate": "object +0x494 tested against 0x08000000",
                                "state_access": "u16 lookup/update at object-relative +0xF2",
                                "sentinel": "0xFFFF",
                            },
                            "0x8C07799C": {
                                "observed_table_roles": "repeated helper pointer in the same registry",
                                "gate": "object +0x494 tested against 0x08000000",
                                "state_access": "u16 lookup/update at object-relative +0xF4",
                                "sentinel": "0xFFFF",
                            },
                        },
                        "wrapper_gates": {
                            "first": "reject when object +0x49C has mask 0x0800",
                            "second": "reject when object +0x494 has bit 0x0001",
                            "success": "invoke handler with object pointer and reject the sentinel result",
                        },
                        "interpretation": "The same transition dispatcher is registered in three handler-table slots; the table is a runtime handler registry, not yet an actionID-indexed list.",
                        "confidence": "Ghidra-data-reference-and-wrapper-confirmed; slot-to-action mapping unresolved",
                    },
                    "per_action_status": "not_promoted",
                "reason": "The route families, pointer cells, directory arithmetic, and command layout are confirmed statically; a complete actionID-to-transition-entry map still requires the runtime-selected table and input/state trace.",
            },
            "combat_consumer": {
                "status": "confirmed-static-collision-route",
                "sec10_decoder": "0x8C082D78",
                "runtime_hitbox_record": {
                    "decoder": "0x8C082D78",
                    "stride": 10,
                    "slots": 6,
                    "fields": {
                        "offset_0": "signed source byte << 1",
                        "offset_2": "signed source byte << 1",
                        "offset_4": "source u16 high byte & 0x7F",
                        "offset_5": "source u16 bits 15 and 6, packed",
                        "offset_6": "source u16 low six bits",
                        "offset_7": "next source u16 high byte",
                        "offset_8": "next source u16 low byte",
                        "offset_9": "0xFF sentinel",
                    },
                    "confidence": "consumer-confirmed-layout; field gameplay names unresolved",
                },
                "pair_dispatch": "0x8C0B28DC",
                "type_dispatch": "0x8C0B299C",
                "relation_dispatch": "0x8C0B2AF8",
                "collision_callback": "0x8C0B4768",
                "collision_helpers": ["0x8C0B4C86", "0x8C0B4DC0", "0x8C0B5096", "0x8C0B51B8"],
                "interpretation": "Sec10 runtime records feed type/relation dispatch and a collision callback that queues collision metadata and state. This proves the animation-to-collision consumer path, but the inspected functions do not directly write the player health/stun fields; per-action damage and stun remain runtime-confirmed only where captured.",
            },
            "runtime_negative_controls": {
                "sec18_subtable1": {
                    "ram_copy": "0x8CDBEA1C",
                    "observed_fields": ["+0x1C", "+0x22"],
                    "protocols": ["BTN_NORTH", "jump sequence"],
                    "result": "no-CPU-read-observed",
                    "scope": "two entries/two protocols; does not prove global inactivity",
                    "evidence_doc": "docs/research/runtime/ash-sec18-subtable1-reader-negative.md",
                },
                "sec18_subtable6_entry0": {
                    "ram_copy": "0x8CDC1608",
                    "previously_recorded_address": "0x8CDBEA1C",
                    "observed_fields": ["entry 0, first 4 bytes"],
                    "protocol": "not yet validly captured; previous probe used the Sec18.1 address",
                    "result": "invalidated-address-was-sec18-subtable1",
                    "scope": "no Sec18.6 negative conclusion; entry 0 and positive reads remain open",
                    "evidence_doc": "docs/research/runtime/ash-sec18-subtable6-reader-negative.md",
                },
                "sec18_subtable6_exploratory_mistarget": {
                    "ram_copy": "0x8CDC1608",
                    "records": {
                        "17": {"file_offset": "0x2E40", "runtime_address": "0x8CDC1840", "bytes": "104a00ff"},
                        "91": {"file_offset": "0x2F10", "runtime_address": "0x8CDC1910", "bytes": "95e6c28aff"},
                    },
                    "protocols": ["idle", "BTN_SOUTH", "BTN_NORTH", "BTN_WEST", "HAT_RIGHT", "HAT_UP"],
                    "read_watch_result": "no-CPU-read-observed",
                    "consumer_breakpoint": "0x8C0E82D0",
                    "consumer_result": "not-reached",
                    "scope": "Ash/kofxi_2.state; selected records and actions only; invalid as a mode-2 consumer probe",
                    "classification": "valid Sec18.6 address control; wrong target for mode 2",
                    "evidence_doc": "docs/research/runtime/ash-sec18-subtable6-reader-2026-09-23.md",
                },
                "sec18_mode2_candidate_block3_probe": {
                    "ram_copy": "0x8CE52180",
                    "mode": 2,
                    "file_block": 3,
                    "records": {
                        "0": {"file_offset": "0xB8C", "runtime_address": "0x8CE52D0C", "bytes": "401a401b400e400d"},
                        "1": {"file_offset": "0xB94", "runtime_address": "0x8CE52D14", "bytes": "401240024014401c"},
                        "8": {"file_offset": "0xBCC", "runtime_address": "0x8CE52D4C", "bytes": "4000400040004000"},
                        "15": {"file_offset": "0xC04", "runtime_address": "0x8CE52D84", "bytes": "4000400040004000"},
                    },
                    "protocols": ["idle", "BTN_SOUTH", "BTN_NORTH", "BTN_WEST", "HAT_RIGHT", "HAT_UP"],
                    "read_watch_result": "no-CPU-read-observed",
                    "entry_points": ["0x8C0E7F2A", "0x8C0E7F64"],
                    "entry_points_result": "not-reached",
                    "consumer_breakpoint": "0x8C0E82D0",
                    "consumer_result": "not-reached",
                    "scope": "Ash/kofxi_3.state; candidate mapping only",
                    "evidence_doc": "docs/research/animation/uni-sec18-ghidra-2026-09-23.md",
                },
                "sec16_entries_0_1": {
                    "ram_copy": "0x8CDBDF40",
                    "protocol": "BTN_NORTH for 8 seconds",
                    "result": "no-CPU-read-observed",
                    "scope": "entries 0 and 1 only; DMA/other routes remain open",
                    "evidence_doc": "docs/research/runtime/ash-sec16-reader-negative.md",
                },
                "sec20": {
                    "ram_copy": "0x8CDC2340",
                    "pointer_refs": ["0x8C35B36C"],
                    "pointer_table": {
                        "address": "0x8C35B34C",
                        "slot": 8,
                        "slot_map": {
                            "0": "Sec3", "1": "Sec14", "2": "Sec16",
                            "3": "Sec13", "4": "Sec15", "5": "Sec17",
                            "6": "Sec18", "7": "Sec19", "8": "Sec20",
                        },
                    },
                    "ram_dump": {
                        "size": 128,
                        "byte_match": True,
                        "header": "0x0..0xF",
                        "payload": "0x10..0x7F",
                    },
                    "watched_entries": {
                        "0": {"runtime_address": "0x8CDC2350", "file_offset": "0x10", "bytes": "0d001c001e00"},
                        "14": {"runtime_address": "0x8CDC236C", "file_offset": "0x2C", "bytes": "ccffbfffccff"},
                    },
                    "protocol": ["BTN_NORTH for 8 seconds", "jump for 8 seconds"],
                    "result": "no-CPU-read-observed",
                    "pointer_watch": {
                        "address": "0x8C35B36C",
                        "protocol": "post-savestate BTN_NORTH for 8 seconds",
                        "result": "no-CPU-read-observed",
                    },
                    "early_pointer_watch": {
                        "address": "0x8C35B36C",
                        "protocol": "read+write watchpoints before boot; savestate load included",
                        "result": "no-CPU-read-or-write-observed",
                    },
                    "scope": "entries 0 and 14 in Ash/kofxi_2.state; DMA, derived copies, other entries/scenes remain open",
                    "evidence_doc": "docs/research/runtime/ash-sec20-reader-negative.md",
                    "ghidra_doc": "docs/research/animation/uni-sec20-ghidra-2026-09-23.md",
                },
                "confidence": "controlled-negative-runtime-evidence",
            },
            "combat_damage_route": {
                "status": "confirmed-static-health-application-route",
                "apply_effect": {"address": "0x8C0A55A4", "role": "applies hit, guard and stun effects to the selected runtime actor"},
                "damage_compute": {"address": "0x8C0A5378", "role": "computes the negative health effect and clamps the final amount to at least one", "formula": "base = combat_scale_parameter(parameter_selector, parameter_flags, record_index, category); if base == 0 return 0 without RNG; random_term = FTRC(libc_rand() * 0.0002746582) - 4; parameter_byte = selected lane of table-1 word 0 using selector bit 0x0100; result = -max(1, signed16(FTRC(base * ((parameter_byte + random_term) / 100.0 * receiver_scale * damage_bucket_scale))); fourth_arg bit 0x00100000 forces -1", "formula_status": "implemented-in-C; 18 captured-state SH-4 differential cases and integrated Ash 88 hit", "evidence_doc": "docs/research/runtime/ash-88-damage-compute-static-2026-10-09.md", "confidence": "isolated return and external RAM equality across captured caller variants; integrated player state and fighter RAM equal for 120 samples"},
                "receiver_scale": {"address": "0x8C0A522C", "role": "returns an FR0 multiplier from receiver class and a runtime parameter byte", "formula": "class <= 2 or parameter byte == 0: 1.0; otherwise (75 - 5*(class >> 1))/100.0", "evidence_doc": "docs/research/runtime/ash-88-receiver-scale-manual-c-2026-10-09.md", "confidence": "64 captured-state SH-4 differential cases and integrated Ash 88 hit"},
                "damage_bucket_scale": {"address": "0x8C0A52CA", "role": "returns the multiplier selected from three runtime breakpoint/scale pairs using receiver class and group", "formula": "threshold = mapped_signed_value * 100 / 112; return the first scale whose breakpoint is not greater than threshold, else 1.0", "evidence_doc": "docs/research/runtime/ash-88-damage-bucket-manual-c-2026-10-09.md", "confidence": "16 captured-state SH-4 differential selectors and integrated Ash 88 hit"},
                "secondary_effect_compute": {"address": "0x8C0A54E8", "role": "computes a separate negative effect from parameter field 5 and can suppress it with flag 0x10"},
                "stun_effect_compute": {"address": "0x8C0A5464", "role": "computes a separate negative stun/secondary effect from parameter field 2"},
                "base_parameter_scaling": {"address": "0x8C0A500C", "role": "selects a parameter field and applies flag-controlled scaling factors"},
                "base_parameter_scaling_detail": {
                    "selector": {
                        "category_0": "field 2",
                        "category_1": "field 3",
                        "category_2_or_3": "field 8",
                        "other": "alternate reader of field 2",
                    },
                    "flag_bits_with_static_factors": {
                        "0x00000001": {"source": "DAT_8C0A511C", "float_le": 1.25},
                        "0x00000004": {"source": "DAT_8C0A511C+4", "float_le": 1.125},
                        "0x00000800": {"source": "DAT_8C0A511C+4", "float_le": 1.125},
                        "0x04000000": {"source": "DAT_8C0A5124", "float_le": 1.5},
                    },
                    "confidence": "consumer-confirmed-field-selection; runtime factor values and caller-side category names unresolved",
                },
                "damage_parameter_reader": {
                    "function": "0x8C0A500C",
                    "category_to_field": {"0": "field 0x02", "1": "field 0x03", "2": "field 0x08", "3": "field 0x08", "other": "alternate field 0x02 reader"},
                    "flag_scalers": {"bit 0x00000001": 1.25, "bit 0x00000004": 1.125, "bit 0x00000800": 1.125, "bit 0x04000000": 1.5},
                    "composition": "selected signed field is multiplied once for every active scaler bit; result is returned as signed u16-derived short",
                    "confidence": "Ghidra-consumer-confirmed",
                },
                "stun_parameter_reader": {
                    "function": "0x8C0A5148",
                    "delegates_to": "0x8C0BCFEE",
                    "field_selector": "0x09",
                    "record_offset": "0x08",
                    "signed": False,
                    "used_by": "0x8C0A5464",
                    "confidence": "Ghidra-consumer-confirmed",
                },
                "parameter_byte_reader": {
                    "function": "0x8C0BCF8C",
                    "record_table_selector": 1,
                    "word_index": "param_3 * 2",
                    "lane_selector_mask": "0x0100",
                    "lane_formula": "(flags & 0x0100) ? u16_word >> 8 : u16_word & 0xFF",
                    "confidence": "Ghidra-consumer-confirmed",
                },
                "damage_bucket": {"address": "0x8C0A77F8", "role": "maps the negative pre-damage result into four magnitude buckets"},
                "receiver_parameter_map": {"address": "0x8C0A784E", "role": "maps the bucket through two byte tables selected by bits 0x0C and 0x30 of a runtime parameter"},
                "record_getter": {"address": "0x8C0BCF8C", "role": "reads a byte lane from a runtime 16-bit parameter record; lane selection depends on a flag bit"},
                "event_dispatch": {"address": "0x8C0AD8AE", "role": "calls the effect application with mode 0 for a normal hit, mode 1 for the guarded/secondary path, and mode 2 for the alternate path"},
                "mode_resolution": {
                    "function": "0x8C0AD8AE",
                    "mode_0": {"label": "normal-hit", "calls": "combat_apply_hit_effect(event, 0)", "receiver_map": True},
                    "mode_1": {"label": "guarded-or-secondary", "calls": "combat_apply_hit_effect(event, 1)", "receiver_map": False, "damage_field": "parameter field 0x0B", "stun_field": "parameter field 0x02"},
                    "mode_2": {"label": "alternate-effect", "calls": "combat_apply_hit_effect(event, 2)", "receiver_map": False, "damage_field": "parameter field 0x0B", "stun": "combat_compute_stun_effect is not called"},
                    "confidence": "Ghidra decompiler-confirmed-call-sites",
                },
                "stun_compute": {
                    "address": "0x8C0A5464",
                    "role": "computes the negative mode-1 stun effect",
                    "parameter_field": "0x02",
                    "factor_source": "combat_get_stun_parameter(param_5, param_6, 0)",
                    "clamp": "nonzero result is clamped to at least one, then negated",
                    "output_accumulator": "object+0x4C4 via combat_apply_hit_effect",
                    "confidence": "static-consumer-confirmed; numeric per-action value still requires controlled block/hit timing capture",
                },
                "parameter_state_event_consumer": {
                    "function": "0x8C06EAE4",
                    "name": "uni_sec17_apply_combat_state",
                    "callers": ["0x8C095AA0", "0x8C0B08A0", "0x8C096AB0", "0x8C0D0C98"],
                    "accessor": "0x8C0BD116",
                    "accessor_modes": {"first_call": 1, "second_call": 0},
                    "object_argument_offsets": {
                        "descriptor_flags": "0xDC",
                        "selector": "0xEA",
                        "row_subindex": "0xF7",
                        "byte_offset": "0xEC",
                        "byte_offset_name": "actionID",
                    },
                    "fields_consumed": {
                        "field_0x0A": "added to the accumulator returned by the descriptor payload getter",
                        "field_0x0C": "added to the second runtime accumulator",
                        "field_0x0E": "multiplied by 100 and passed to the effect accumulator with descriptor bits 0x0C >> 2",
                    },
                    "parameter_record_origin": "Sec17/runtime external row selected by mode, selector, index and byte offset",
                    "combat_semantics": "effect/state parameters are confirmed; damage, stun and cancel names remain unresolved at this consumer",
                    "confidence": "Ghidra-decompiler-and-xref-confirmed",
                },
                "effect_modes": {
                    "0": {
                        "label_status": "normal-hit-branch",
                        "secondary_parameter_field": 5,
                        "stun_parameter_field": 2,
                        "receiver_map_applied": True,
                        "health_update": "selected actor health/effect target minus mapped damage",
                        "parameter_fields": {"damage_scale": "field 0x0B", "secondary_scale": "field 0x05", "secondary_accumulator_factor": "field 0x0F", "post_damage_increment": "field 0x0D + 1"},
                    },
                    "1": {
                        "label_status": "guarded-branch",
                        "damage_selector": 2,
                        "stun_selector": 2,
                        "stun_computer": "0x8C0A5464",
                        "receiver_map_applied": False,
                        "parameter_fields": {"damage_scale": "field 0x0B", "stun_scale": "field 0x02"},
                        "status": "static-guarded-route; exact block/chip naming remains runtime-dependent",
                    },
                    "2": {
                        "label_status": "alternate-branch",
                        "damage_selector": 3,
                        "stun_selector": 0,
                        "stun_computer": "not-called",
                        "receiver_map_applied": False,
                        "parameter_fields": {"damage_scale": "field 0x0B"},
                        "status": "static-alternate-route",
                    },
                },
                "receiver_input_fields": {
                    "receiver_object_parameter": {"offset": "0xDC", "role": "bitfield selecting the receiver descriptor/table row and final damage map"},
                    "receiver_selector": {"offset": "0xEA", "role": "runtime active receiver charID; selects the character parameter record/lane"},
                    "receiver_effect_pointer": {"offset": "0xF8", "role": "runtime parameter/effect pointer passed into computation"},
                    "attacker_parameter_lane": {"offset": "0x36F", "role": "byte lane used with the selected parameter record"},
                },
                "apply_hit_effect_offsets": {
                    "collision_event_index_table": {"offset": "0x518", "role": "event index -> selected target record pointer"},
                    "receiver_descriptor": {"offset": "0xDC", "role": "bucket/table selector passed to combat_map_receiver_damage"},
                    "receiver_selector": {"offset": "0xEA", "role": "charID/classifier input for parameter record lookup"},
                    "receiver_effect_pointer": {"offset": "0xF8", "role": "parameter payload pointer passed to damage computation"},
                    "attacker_parameter_lane": {"offset": "0x36F", "role": "byte lane used by normal-hit damage computation"},
                    "health_output": {"offset": "0x4EC", "role": "subtract mapped final damage"},
                    "damage_accumulator": {"offset": "0x4A8", "role": "accumulate signed normal-hit effect"},
                    "secondary_accumulator": {"offset": "0x4BC", "role": "accumulate secondary effect"},
                    "stun_accumulator": {"offset": "0x4C4", "role": "accumulate stun effect"},
                    "confidence": "decompiler-confirmed-offsets-at-0x8C0A55A4",
                },
                "parameter_descriptor_registry": {
                    "base": "0x8C27CC0C",
                    "stride": "0x1F8",
                    "row_selector": "(object+0xDC & 0x30) >> 4",
                    "column_selector": "(object+0xDC & 0x0C) >> 2",
                    "payload_offset": "descriptor+0x10",
                    "confidence": "confirmed-static-runtime-registry",
                },
                "receiver_descriptor_source": {
                    "registry_base": "0x8C27CC0C",
                    "descriptor_stride": "0x1F8",
                    "selection_formula": "0x8C27CC0C + 0x1F8 * ((descriptor_value & 0x0C) >> 2) + 4 * ((descriptor_value & 0x30) >> 4)",
                    "roster_initializer": {
                        "function": "0x8C0CCAA0",
                        "indirect_call_site": "0x8C0CAD06",
                        "callee_role": "selected-object initializer",
                    },
                    "object_initializer": {
                        "function": "0x8C07961E",
                        "argument_1_to_object_field": "+0xDC",
                        "argument_2_to_object_field": "+0xEA",
                        "reset_fields": ["+0xEC", "+0xF0", "+0xF2", "+0xF4", "+0xFF", "+0xF6", "+0xF7"],
                    },
                    "runtime_observed_links": [
                        {"side": "P1", "active_slot": 0, "char_id": "0x00", "character": "Ash", "descriptor_dc": "0x0100", "selector_ea": "0x0000", "source": "kofxi_2.state live GDB read"},
                        {"side": "P2", "active_slot": 0, "char_id": "0x01", "character": "Oswald", "descriptor_dc": "0x0105", "selector_ea": "0x0001", "source": "kofxi_2.state live GDB read"},
                        {"side": "P1/P2", "active_slot": 0, "char_id": "0x0D", "character": "Gato", "descriptor_dc": "0x0100/0x0105", "selector_ea": "0x000D", "source": "kofxi_4.state live GDB read"},
                        {"side": "P1", "active_slot": 0, "char_id": "0x18", "character": "Malin", "descriptor_dc": "0x0100", "selector_ea": "0x0018", "source": "kofxi_3.state live GDB read"},
                        {"side": "P2", "active_slot": 0, "char_id": "0x05", "character": "Benimaru Nikaido", "descriptor_dc": "0x0105", "selector_ea": "0x0005", "source": "kofxi_3.state live GDB read"},
                    ],
                    "selector_character_samples": {"0x00": {"character": "Ash", "uni_file": "0004_0000.UNI"}, "0x01": {"character": "Oswald", "uni_file": "0006_0001.UNI"}, "0x05": {"character": "Benimaru Nikaido", "uni_file": "0014_0005.UNI"}, "0x0D": {"character": "Gato", "uni_file": "0030_000D.UNI"}, "0x18": {"character": "Malin", "uni_file": "0052_0018.UNI"}},
                    "receiver_character_catalog": receiver_character_catalog(),
                    "receiver_damage_observations": receiver_damage_observations(),
                    "runtime_probe": "scripts/probe_roster_runtime.py",
                    "character_name_status": "partially-resolved-five-live-charID-links-full-roster-pending",
                    "confidence": "confirmed-static-slot-to-object-link-plus-five-runtime-roster-links",
                },
                "roster_descriptor_source": {
                    "table_base": "0x8C27CCA0",
                    "group_stride": "0x1F8",
                    "entry_stride": "0x20",
                    "layout": "6 groups × 3 entries; initializer reads byte +0x01 of each entry",
                    "initializer": "0x8C0CCAA0",
                    "runtime_population": "table entries are consumed during object setup; character identity is not encoded by the static bytes alone",
                    "confidence": "confirmed-static-source-runtime-values-unresolved",
                },
                "descriptor_construction": {
                    "site": "0x8C0CABD6-0x8C0CAD06",
                    "formula": "base_mode | ((index & 3) << 2) | ((group & 3) << 4) | (index & 3)",
                    "base_modes": {"normal": "0x0100", "alternate": "0x0200"},
                    "index_source": "runtime stack value +0x38 at construction site",
                    "group_source": "runtime stack value +0x34 at construction site",
                    "initializer_call": "0x8C0CAD06 -> 0x8C07961E",
                    "object_field": "+0xDC",
                    "descriptor_consumers": ["0x8C0D05CE", "0x8C0D063C"],
                    "roster_pair_builder": {
                        "function": "0x8C0D0714",
                        "selector_field": "+0xEA",
                        "table_base": "0x8C12F320",
                        "entry_stride": 4,
                        "entries_per_selector": 2,
                        "sentinel": "0xFF",
                        "status": "static-pair-selection-runtime-character-values-unresolved",
                    },
                    "domain": {
                        "index_values": [0, 1, 2, 3],
                        "group_values": [0, 1, 2, 3],
                        "normal_values": [256, 261, 266, 271, 272, 277, 282, 287, 288, 293, 298, 303, 304, 309, 314, 319],
                        "alternate_values": [512, 517, 522, 527, 528, 533, 538, 543, 544, 549, 554, 559, 560, 565, 570, 575],
                    },
                    "confidence": "confirmed-static-construction-runtime-index-names-unresolved",
                },
                "parameter_record_registry": {
                    "classifier_table": "0x8C35B058",
                    "table_base": "0x8C35B21C",
                    "table_stride": "0x98",
                    "record_stride": "0x12",
                    "record_selector": "classifier[object+0xEA] selects a 0x98-byte table; u16 directory entry selects the 0x12-byte record",
                    "classifier_formula": "table = 0x8C35B21C + 0x98 * classifier[charID]",
                    "record_formula": "record = table + u16(table + record_index*2)",
                    "field_reader": "0x8C0BCFEE / 0x8C0BCF8C",
                    "field_selector_map": {
                        "0": {"record_offset": "0x01", "signed": False},
                        "1": {"record_offset": "0x00", "signed": False},
                        "2": {"record_offset": "0x03", "signed": False},
                        "3": {"record_offset": "0x02", "signed": False},
                        "4": {"record_offset": "0x05", "signed": False},
                        "5": {"record_offset": "0x04", "signed": False},
                        "6": {"record_offset": "0x07", "signed": False},
                        "7": {"record_offset": "0x06", "signed": False},
                        "8": {"record_offset": "0x09", "signed": False},
                        "9": {"record_offset": "0x08", "signed": False},
                        "10": {"record_offset": "0x0B", "signed": True},
                        "11": {"record_offset": "0x0A", "signed": True},
                        "12": {"record_offset": "0x0D", "signed": True},
                        "13": {"record_offset": "0x0C", "signed": True},
                        "14": {"record_offset": "0x0E", "width": 2, "signed": False},
                        "15": {"record_offset": "0x10", "width": 2, "signed": False},
                    },
                    "byte_lane_reader": "record selected by selector 1; param+flag selects low or high byte of u16 lane",
                    "confidence": "confirmed-static-runtime-registry",
                },
                "formula": {
                    "normal_hit": "raw_effect = compute_damage(attacker_parameters, receiver_parameters, flags); magnitude_bucket = bucket(raw_effect); final_damage = receiver_map(receiver_object+0xDC, magnitude_bucket); object+0x4EC -= final_damage",
                    "receiver_map_selectors": ["(receiver_object+0xDC & 0x0C) >> 2", "(receiver_object+0xDC & 0x30) >> 4"],
                    "record_fields": "parameter records are selected by the receiver charID at +0xEA and read through the 18-byte record accessor",
                    "status": "static-formula-confirmed-runtime-values-unresolved",
                },
                "effect_output_fields": {
                    "mapped_health_target": "object+0x4EC",
                    "damage_accumulator": "object+0x4A8",
                    "secondary_accumulator": "object+0x4BC",
                    "stun_accumulator": "object+0x4C4",
                    "confidence": "static-offsets-from-effect-accumulator",
                },
                "supporting_functions": ["0x8C0A5148", "0x8C0A5190", "0x8C0A522C", "0x8C0A52CA", "0x8C0A5E94"],
                "static_tables": {
                    "bucket_ranges": {"0": "no damage/zero result", "1": "-1..-10", "2": "-11..-30", "3": "<=-31"},
                    "map_literals": {
                        "address": "0x8C11151C",
                        "bytes": "00 02 08 10 20 00 03 0C 18 20 00 00 FF 01 FE 00",
                        "first_copy": {"offset": "0x00", "length": 10, "purpose": "bucket threshold/offset table"},
                        "second_copy": {"offset": "0x0A", "length": 6, "purpose": "bucket clamp table"},
                        "consumer": "0x8C0A784E",
                    },
                    "receiver_dispatch": {
                        "state_table_base": "0x8C27CBAB",
                        "state_stride": "0x1F8",
                        "state_index": "(receiver_object+0xDC & 0x0C) >> 2",
                        "table_selector": "state_table_base + state_stride * state_index",
                        "table_side_selector": "(receiver_object+0xDC & 0x30) >> 4",
                        "bucket_offset": "map_literals[0..9] selected by state byte (<4, 4..8, >=9)",
                        "clamp": "mapped_index = max(raw_selector + bucket_offset, map_literals[min_for_bucket])",
                        "output": "selected_side_table[mapped_index]",
                        "confidence": "confirmed-static-dispatch-runtime-state-values-unresolved",
                    },
                },
                "interpretation": "The collision resolver passes the selected opposing actor into the effect path. In the normal-hit branch, the receiver parameter at object+0xDC and selector at object+0xEA feed the parameter getter and the receiver-dependent byte-table mapping. The final damage is therefore not read directly from a single UNI word. Controlled actionID 91 captures produce 6, 4 and 5 against Oswald, Benimaru and Gato; actionID 184 produces 9 against Oswald and a raw 15-point health delta against Gato in one trial. The 7→6 and 10→9 values are receiver-specific observations, not universal UNI constants; the Gato delta remains unpromoted until hit/effect components are separated.",
                "confidence": "confirmed-route-and-three-receiver-runtime-samples",
            },
            "runtime_globals": [
                {"address": "0x8C27CB54", "role": "P1 team-state base", "extra_offset": "0x150", "extra_stride": "0x20", "fields": {"char_id": "0x00", "health": "0x04", "visible_health": "0x06", "stun_counter": "0x08", "guard_counter": "0x0A", "team_position": "0x0C"}, "confidence": "runtime-confirmed"},
                {"address": "0x8C27CD4C", "role": "P2 team-state base", "extra_offset": "0x150", "extra_stride": "0x20", "fields": {"char_id": "0x00", "health": "0x04", "visible_health": "0x06", "stun_counter": "0x08", "guard_counter": "0x0A", "team_position": "0x0C"}, "confidence": "runtime-confirmed"},
            ],
            "confidence": "confirmed-static-consumer-evidence",
        },
        "maps": {},
    }
    if uni.config_offset is not None:
        first_section = min((section.offset for section in uni.sections.values()), default=len(raw))
        config = raw[uni.config_offset:first_section] if uni.config_offset <= first_section else b""
        result["config"] = {
            "status": "bounded-by-directory",
            "file_offset": uni.config_offset,
            "size": len(config),
            "sha256": hashlib.sha256(config).hexdigest(),
            "hex": config.hex(),
            "confidence": "directory-bounded-raw",
        }
    for sid, mapper in ((1, map_sec1), (2, map_sec2), (3, map_sec3), (6, map_script), (8, map_script)):
        if sid in uni.sections:
            result["maps"][f"sec{sid}"] = mapper(uni.sections[sid].data)
    for sid in (7, 9):
        if sid in uni.sections:
            result["maps"][f"sec{sid}"] = parse_auxiliary_index_table(uni.sections[sid].data)
    if 4 in uni.sections:
        result["maps"]["sec4"] = map_sec4(uni.sections[4].data)
    if 7 in uni.sections or 9 in uni.sections:
        result["maps"]["auxiliary_routes"] = map_auxiliary_routes(path)
    result["maps"]["action_dispatch"] = map_sec5_sec19(uni)
    result["maps"]["sec2_action_domain"] = map_sec2_action_domain(uni)
    if 10 in uni.sections:
        result["maps"]["sec10"] = map_sec10(uni.sections[10].data)
    if any(sid in uni.sections for sid in (11, 12, 13, 14, 15, 16, 22)):
        sprite_map = map_sprite_path(uni)
        result["maps"]["sprite_path"] = sprite_map
        for sid in (11, 12, 13, 14, 15, 16, 22):
            section_map = sprite_map["sections"].get(f"sec{sid}")
            if section_map is not None:
                result["maps"][f"sec{sid}"] = section_map
    if 21 not in uni.sections:
        result["maps"]["sec21"] = {
            "status": "absent-in-source",
            "evidence": "Section ID 21 is not present in the UNI directory; no bytes were assigned to it.",
        }
    if path.name == "0004_0000.UNI" and {4, 5, 10, 19} <= uni.sections.keys():
        combat = audit_combat_frame_data(path)
        combat["evidence"] = {
            "static": "Sec5→Sec4→Sec10→Sec19 links and explicit attack-box timing candidates",
            "runtime": "ActionID 91 is measured against three receivers (Oswald=6, Benimaru=4, Gato=5); actionID 184 is confirmed against Oswald=9 and has one observed raw health delta of 15 against Gato. One cancel edge (91→184) is promoted. A guarded-contact candidate records 91→39 against Oswald with no health/stun/guard delta. Unmeasured damage, stun and cancel fields remain unknown.",
        }
        combat["guard_contact_candidate"] = {
            "status": "candidate-guarded-contact",
            "capture": "docs/research/runtime/ash-close-lk-block-highres-2026-09-23.json",
            "secondary_capture": "docs/research/runtime/ash-close-lk-block-delay180-2026-09-23.json",
            "previous_capture": "docs/research/runtime/ash-close-lk-block-trial-2026-09-21.json",
            "attacker_action_id": 91,
            "receiver": "Oswald",
            "receiver_action_id": 39,
            "observed_deltas": {"health": 0, "visible_health": 0, "stun": 0, "guard": 0},
            "capture_parameters": {"distance": 48, "block_direction": "right", "block_delay_seconds": 0.18, "samples": 220, "interval_seconds": 0.005},
            "static_receiver_chain": {
                "source_uni": "0006_0001.UNI",
                "sec5_action_id": 39,
                "sec4_entry": 26,
                "sec4_a001_operand": 24,
                "anim_id": 24,
                "anim_records": 3,
                "hitbox_summary": "guard/vulnerable boxes only; no attack box in the three records",
                "confidence": "static-cross-file-confirmed",
            },
            "interpretation": "The runtime reaction and static animation chain are compatible with a guarded contact. The capture does not yet expose the mode-1 parameter result, so block_damage and blockstun remain unknown.",
        }
        combat["runtime_probe"] = runtime_probe_evidence()
        combat["runtime_damage_tables"] = runtime_damage_table_evidence()
        trial_path = ROOT / "docs/research/animation/ash-88-controlled-trials-2026-10-01.json"
        if trial_path.exists():
            trial_report = json.loads(trial_path.read_text())
            if (trial_report.get("status") == "observed-controlled-triad" and
                    trial_report.get("shared_conditions") and
                    all(trial["uni_sha256"] == result["source_sha256"] for trial in trial_report["trials"])):
                combat["controlled_runtime_trials"] = trial_report
                combat["controlled_runtime_trials"]["evidence_doc"] = str(trial_path.relative_to(ROOT))
                for row in combat["rows"]:
                    if row["action_id"] == trial_report["action_id"]:
                        row["controlled_runtime_observations"] = {
                            "status": "observed-controlled-triad", "scope": "Ash versus Kim; captured conditions only",
                            "trials": [{"outcome":trial["outcome"], "counters":trial["counters"],
                                        "observed_action_frames":trial["observed_action_frames"],
                                        "versus_events_sha256":trial["versus_events_sha256"]}
                                       for trial in trial_report["trials"]],
                            "limitations":trial_report["limitations"],
                            "evidence_doc":str(trial_path.relative_to(ROOT)),
                        }
                    if row["action_id"] in (88,89):
                        row["normal_attack_selection"] = {
                            "variant":"near" if row["action_id"]==88 else "far",
                            "consumer":"0x8C07FF10", "matcher":"0x8C07F724",
                            "button_mask":0x100,
                            "predicate":"horizontal_distance < 2*external_parameter_5[0]"
                                if row["action_id"]==88 else "horizontal_distance >= 2*external_parameter_5[0]",
                            "confidence":"consumer-verified-and-runtime-correlated",
                            "evidence_doc":"docs/decomp/kofxi/uni.md",
                        }
        result["maps"]["combat_frame_data"] = combat
    if 17 in uni.sections:
        sec17 = parse_sec17(uni.sections[17].data)
        sec17["runtime_decoder"] = {
            "function": "0x8C0BC748",
            "formula": "external_base[remap[selector]]",
            "row_base_consumer": "0x8C0BD2D0",
            "confidence": "consumer-confirmed-row-selection",
        }
        sec17["runtime_access_model"] = {
            "status": "consumer-confirmed-byte-access-external-table",
            "row_resolver": {
                "function": "0x8C0BD2BA",
                "formula": "row_base = external_base[remap[selector]]; row = row_base + u16(row_base + 2*row_index)",
                "selector_width": "u8",
                "row_index_width": "u8",
            },
            "consumer": {
                "function": "0x8C0BD116",
                "callers": ["0x8C06EAE4"],
                "mode_parameter": "char mode 0 or 1",
                "caller_argument_contract": {
                    "function": "0x8C06EAE4",
                    "descriptor_flags": "object+0xDC",
                    "selector": "object+0xEA",
                    "row_subindex": "object+0xF7",
                    "byte_offset": "object+0xEC (actionID)",
                    "modes": [1, 0],
                    "confidence": "Ghidra literal-pool and call-site confirmed",
                },
                "index_parameters": {
                    "param_2": "row selector passed to 0x8C0BD2BA",
                    "param_3": "u16 index within the selected row table",
                    "param_4": "byte offset within the selected row payload",
                },
            },
            "mode_paths": {
                "0": {
                    "flagged_path": "resolve subtable 0; use u16 row index then signed byte at row + param_4, with row[0] fallback when selected pointer equals sentinel",
                    "unflagged_path": "resolve subtable 1; signed byte at row + param_4",
                },
                "1": {
                    "flagged_path": "resolve subtable 2; use u16 row index then signed byte at row + param_4, with row[0] fallback when selected pointer equals sentinel",
                    "unflagged_path": "resolve subtable 3; signed byte at row + param_4",
                },
            },
            "uni_boundary": "The local Sec17 bytes provide directory/row geometry; the selected payload bases are populated in executable runtime memory.",
            "confidence": "consumer-confirmed-address-and-byte-selection; gameplay meaning unresolved",
        }
        result["maps"]["sec17"] = sec17
    if 18 in uni.sections:
        sec18 = parse_sec18(uni.sections[18].data) or {"status": "unresolved"}
        if sec18.get("status") != "unresolved" and "subtable_offsets" in sec18:
            section_offset = uni.sections[18].offset
            sec18["subtables"] = [
                {
                    "index": index,
                    "relative_offset": offset,
                    "file_offset": section_offset + offset,
                    "size": sec18["subtable_sizes"][index],
                    "confidence": "directory-bounded",
                }
                for index, offset in enumerate(sec18["subtable_offsets"])
            ]
            if sec18.get("sub6_offsets_valid"):
                sec6_start = sec18["subtable_offsets"][5]
                sec18["sub6_records"] = [
                    {
                        "index": index,
                        "relative_offset": sec6_start + offset,
                        "file_offset": section_offset + sec6_start + offset,
                        "size": (sec18["sub6_record_length_histogram"] and None),
                    }
                    for index, offset in enumerate(
                        # The parser exposes only the histogram; preserve the
                        # directory itself by reading its u16 offsets here.
                        [u16(uni.sections[18].data, sec6_start + 2 + index * 2)
                         for index in range(sec18["sub6_count"])]
                    )
                ]
                for index, record in enumerate(sec18["sub6_records"]):
                    next_offset = (sec18["sub6_records"][index + 1]["relative_offset"] - sec6_start
                                   if index + 1 < len(sec18["sub6_records"])
                                   else len(uni.sections[18].data) - sec6_start)
                    record["size"] = max(0, next_offset - (record["relative_offset"] - sec6_start))
        result["maps"]["sec18"] = sec18
    if 19 in uni.sections:
        data = uni.sections[19].data
        categories = []
        sec19_base = u16(data, 0) if len(data) >= 2 else None
        if len(data) >= 2:
            base = sec19_base
            action_count = len(parse_sec5(uni.sections[5].data)) if 5 in uni.sections else 0
            for action_id in range(action_count):
                pos = base + 2 + action_id * 2
                if pos + 2 > len(data):
                    categories.append([])
                    continue
                target = base + u16(data, pos)
                values = []
                while target < len(data) and len(values) < 64 and data[target] != 0xFF:
                    values.append(data[target])
                    target += 1
                categories.append({"action_id": action_id, "offset": pos,
                                   "target": base + u16(data, pos), "values": values})
        result["maps"]["sec19"] = {
            "status": "indexed",
            "size": len(data),
            "base": sec19_base,
            "action_categories": categories,
            "runtime_decoder": {
                "formula": "record = sec19_base + u16(sec19_base + 0x02 + actionID * 2)",
                "anim_data_pointer": "animDataPtr = sec19_base + 0x10 + u16(sec19_base + 0x12 + actionID * 2)",
                "record_terminator": "0xFF",
                "record_values": "raw bytes from the action record; category/phase meaning remains unresolved",
                "validation": {
                    "Ash": "22/22 known action entries",
                    "Oswald": "23/23 known action entries",
                },
                "confidence": "runtime-confirmed-formula; category and phase semantics unresolved",
            },
            "evidence": "Per-action category offsets and byte lists are parsed; the actionID resolver and animation-data pointer are runtime-confirmed, while category names and gameplay phases remain external/runtime evidence.",
        }
    if 20 in uni.sections:
        data = uni.sections[20].data
        result["maps"]["sec20"] = {
            "status": "u16-inventory",
            "header": {"relative_offset": 0, "file_offset": uni.sections[20].offset,
                        "size": min(0x10, len(data)), "hex": data[:0x10].hex()},
            "words": [
                {"index": index, "relative_offset": offset,
                 "file_offset": uni.sections[20].offset + offset,
                 "value_u16": u16(data, offset),
                 "value_s16": (u16(data, offset) - 0x10000
                               if u16(data, offset) & 0x8000 else u16(data, offset)),
                 "padding": u16(data, offset) == 0xFFFF}
                for index, offset in enumerate(range(0x10, len(data) - 1, 2))
            ],
            "evidence": "bounds and u16 layout confirmed; semantic consumer unresolved.",
        }
    return result


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--focus", help="map only one filename")
    ap.add_argument("--runtime-evidence",type=Path,action="append",default=[],
                    help="Attach native analysis.json captures (repeat to preserve multiple runs)")
    ap.add_argument("--contact-evidence",type=Path,action="append",default=[],
                    help="Attach verified collision/parameter reports (repeat per capture)")
    args = ap.parse_args()
    runtimes = []
    for evidence_path in args.runtime_evidence:
        runtime=json.loads(evidence_path.read_text())
        if args.focus != runtime.get("source"):
            ap.error("runtime evidence requires --focus matching its source filename")
        if runtime.get("capture_returncode") != 0 or runtime.get("byte_mismatches") != [] or runtime.get("counts",{}).get("truncated",0):
            ap.error("runtime evidence must be complete and have zero byte mismatches")
        if not any(row["trace_sha256"] == runtime["trace_sha256"] for row in runtimes):
            runtimes.append(runtime)
    contacts=[]
    for evidence_path in args.contact_evidence:
        contact=json.loads(evidence_path.read_text())
        capture=Path(contact["capture"])
        analysis=json.loads((capture/"uni-probe"/"analysis.json").read_text())
        metadata=json.loads((capture/"uni-probe"/"metadata.json").read_text())
        if (contact["trace_sha256"] != analysis["trace_sha256"] or
                contact["uni_sha256"] != analysis["source_sha256"] or
                args.focus != Path(metadata["uni"]).name):
            ap.error("contact report hashes/source do not match capture or --focus")
        if not any(row["trace_sha256"] == contact["trace_sha256"] for row in contacts):
            contacts.append(contact)
    args.out.mkdir(parents=True, exist_ok=True)
    paths = sorted(args.source.glob("*.UNI"))
    if args.focus:
        paths = [path for path in paths if path.name == args.focus]
    mapped = []
    for path in paths:
        dest = args.out / f"{path.name}.mapped.json"
        sidecar = map_file(path)
        if runtimes:
            traces = []
            for runtime in runtimes:
                if runtime["source_sha256"] != sidecar["source_sha256"]:
                    raise ValueError("runtime evidence UNI hash does not match source")
                traces.append({
                    "trace_sha256":runtime["trace_sha256"],"window":runtime["window"],
                    "counts":runtime["counts"],"byte_mismatches":0,
                    "observations":[{
                        "trace_sha256":runtime["trace_sha256"],
                        "object":row["object"],"action_id":row["actionID"],"target":row["target"],
                        "read_count":row["reads"],"object_argument_linked_reads":row["object_argument_linked_reads"],
                        "first_event":{key:row["first_event"].get(key) for key in
                            ("seq","frame","read_pc","pc_context","file_offset","section","section_offset","size","value")},
                        "confidence":"observed-read-and-active-action; object-argument-link-only-when-count-positive"
                    } for row in runtime["action_correlations"]],
                    "limitations":runtime["limitations"],
                })
            counts = Counter()
            for trace in traces:
                counts.update(trace["counts"])
            sidecar["runtime_evidence"]={"native_uni_reads":{
                "trace_sha256":traces[0]["trace_sha256"] if len(traces)==1 else None,
                "window":traces[0]["window"] if len(traces)==1 else None,
                "counts":dict(counts), "byte_mismatches":0,
                "traces":[{key:value for key,value in trace.items() if key != "observations"} for trace in traces],
                "observations":[row for trace in traces for row in trace["observations"]],
                "limitations":list(dict.fromkeys(item for trace in traces for item in trace["limitations"])),
                "report":"docs/research/animation/ash-versus-uni-2026-10-01.md"
                    if path.name == "0004_0000.UNI" else "docs/research/animation/uni-native-first-chain-2026-09-30.md",
            }}
        if contacts:
            if any(row["uni_sha256"] != sidecar["source_sha256"] for row in contacts):
                raise ValueError("contact evidence UNI hash does not match sidecar")
            sidecar.setdefault("runtime_evidence",{})["combat_contact"]=[{
                "action_ids":row["action_ids"],"binary_sha256":row["binary_sha256"],
                "trace_sha256":row["trace_sha256"],"sec3_mapping":row["sec3_mapping"],
                "parameter_sources":row["parameter_sources"],
                "accepted_pairs":[{"fight_frame":event["fight_frame"],"boxes":event["boxes"]}
                    for event in row["queued_results"]],
                "effect_accumulations":[{"fight_frame":event["fight_frame"],
                    "field":event["field"],"delta":(event["value"]&0xFFFF)-0x10000
                        if event["value"]&0x8000 else event["value"]&0xFFFF,
                    "pc":event["pc"],"formula_context":event["formula_context"]}
                    for event in row["accumulator_writes"] if event.get("formula_context")],
                "counter_changes":[{key:event.get(key) for key in
                    ("fight_frame","pc","field","old_value","new_value","delta","side","slot")}
                    for event in row["counter_changes"]],
                "limitations":["Parameter reads and counter changes apply to this capture.",
                    "Field names, units and values for other actions or recipients remain unconfirmed."]
            } for row in contacts]
        dest.write_text(json.dumps(sidecar, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        mapped.append({
            "source": sidecar["source"],
            "character": sidecar["character"],
            "source_sha256": sidecar["source_sha256"],
            "file_size": path.stat().st_size,
            "section_ids": [section["id"] for section in sidecar["sections"]],
            "section_21_status": sidecar["coverage"]["section_21_status"],
            "sidecar": dest.name,
        })
    if not args.focus:
        named = sum(item["character"]["name"] is not None for item in mapped)
        index = {
            "format": "KOF XI UNI mapped corpus index",
            "source_directory": str(args.source),
            "sidecar_count": len(mapped),
            "catalogued_name_count": named,
            "unmapped_index_count": len(mapped) - named,
            "files": mapped,
            "confidence": "filename roster index is catalogued when present; unknown indices remain unnamed",
        }
        (args.out / "corpus-index.json").write_text(
            json.dumps(index, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
        )
    print(f"mapped={len(paths)} out={args.out}")


if __name__ == "__main__":
    main()
