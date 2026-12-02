#!/usr/bin/env python3
"""Create a read-only inventory of KOF XI audio-related extracted resources.

The inventory records file sizes, SHA-256 hashes, short prefixes, and only
structural facts justified by the resource bytes. It does not extract or modify
any input file.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path


EXTENSIONS = {".osb", ".snb", ".dmb", ".adx", ".mlt"}


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def osb_facts(data: bytes) -> dict:
    if len(data) < 16 or data[:4] != b"SOSB":
        return {"signature": data[:4].decode("ascii", "replace")}
    version, data_size, count = struct.unpack_from("<III", data, 4)
    table_end = 16 + count * 4
    valid_headers = 0
    for index in range(count):
        if 16 + index * 4 + 4 > len(data):
            break
        rel = struct.unpack_from("<I", data, 16 + index * 4)[0]
        if rel + 64 <= len(data) and data[rel:rel + 4] == b"SOSP":
            valid_headers += 1
    return {
        "signature": "SOSB",
        "version": version,
        "declared_data_size": data_size,
        "program_count": count,
        "offset_table_end": table_end,
        "valid_SOSP_headers_at_offsets": valid_headers,
    }


def snb_facts(data: bytes) -> dict:
    rows = len(data) // 6
    trailing = len(data) % 6
    return {
        "record_stride_bytes": 6 if trailing == 0 else None,
        "complete_record_count": rows,
        "trailing_bytes": trailing,
        "last_record_all_zero": bool(rows) and data[-6:] == bytes(6),
    }


def resource_stem(path: Path) -> str:
    """Normalize numeric extraction IDs and known OSB/SNB name suffixes."""
    stem = path.stem.lower()
    if len(stem) > 5 and stem[:4].isdigit() and stem[4] == "_":
        stem = stem[5:]
    for suffix in ("_se", "_v"):
        if stem.endswith(suffix):
            stem = stem[:-len(suffix)]
    return stem


def mlt_facts(data: bytes) -> dict:
    if len(data) < 16 or data[:4] != b"SMLT":
        return {"signature": data[:4].decode("ascii", "replace")}
    version, count, container_id = struct.unpack_from("<III", data, 4)
    entries = []
    for index in range(count):
        offset = 0x20 + index * 32
        if offset + 16 > len(data):
            break
        magic = data[offset:offset + 4].decode("ascii", "replace")
        bank_id, rom_offset, bank_size = struct.unpack_from("<III", data, offset + 4)
        entries.append({"signature": magic, "id": bank_id,
                        "rom_offset": rom_offset, "size": bank_size})
    return {"signature": "SMLT", "version": version,
            "bank_count": count, "container_id": container_id,
            "entries": entries}


def record_facts(path: Path, root: Path) -> dict:
    data = path.read_bytes()
    ext = path.suffix.lower()
    item = {
        "path": path.relative_to(root).as_posix(),
        "extension": ext,
        "size_bytes": len(data),
        "sha256": sha256_file(path),
        "prefix_hex_24": data[:24].hex(" "),
    }
    if ext == ".osb":
        item["structure"] = osb_facts(data)
    elif ext == ".snb":
        facts = snb_facts(data)
        candidates = [candidate for candidate in root.iterdir()
                      if candidate.is_file() and candidate.suffix.lower() == ".osb"
                      and resource_stem(candidate) == resource_stem(path)]
        if len(candidates) == 1:
            candidate = candidates[0]
            osb_data = candidate.read_bytes()
            osb = osb_facts(osb_data)
            data_rows = facts["complete_record_count"] - int(
                facts["last_record_all_zero"])
            facts.update({
                "paired_osb": candidate.name,
                "paired_osb_program_count": osb.get("program_count"),
                "nonterminal_record_count": data_rows,
                "nonterminal_records_equal_program_count":
                    data_rows == osb.get("program_count"),
            })
        item["structure"] = facts
    elif ext == ".mlt":
        item["structure"] = mlt_facts(data)
    elif ext == ".dmb":
        item["structure"] = {
            "first_u16_le": struct.unpack_from("<H", data)[0]
            if len(data) >= 2 else None,
            "semantic_interpretation": "unassigned",
        }
    elif ext == ".adx":
        item["structure"] = {
            "prefix_signature": data[:4].decode("ascii", "replace"),
        }
    return item


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="root of extracted filesystem")
    parser.add_argument("--output", type=Path, required=True,
                        help="JSON output path; must be outside the input root")
    args = parser.parse_args()
    root = args.root.resolve()
    output = args.output.resolve()
    if not root.is_dir():
        raise SystemExit(f"input root is not a directory: {root}")
    if output == root or root in output.parents:
        raise SystemExit("output must be outside the extracted resource root")

    files = sorted((path for path in root.rglob("*")
                    if path.is_file() and path.suffix.lower() in EXTENSIONS),
                   key=lambda path: path.relative_to(root).as_posix().lower())
    records = [record_facts(path, root) for path in files]
    by_extension: dict[str, dict] = {}
    for ext in sorted(EXTENSIONS):
        subset = [item for item in records if item["extension"] == ext]
        by_extension[ext] = {
            "file_count": len(subset),
            "total_size_bytes": sum(item["size_bytes"] for item in subset),
            "zero_byte_count": sum(item["size_bytes"] == 0 for item in subset),
            "size_histogram": dict(sorted(Counter(
                item["size_bytes"] for item in subset).items())),
        }

    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps({
        "format": "kofxi-audio-resource-inventory-v1",
        "root": root.name,
        "method": "SHA-256 streamed in 1 MiB blocks; source files read only",
        "extension_summary": by_extension,
        "files": records,
    }, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"{len(records)} files inventoried -> {output}")


if __name__ == "__main__":
    main()
