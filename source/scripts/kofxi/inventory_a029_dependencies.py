#!/usr/bin/env python3
"""Audit A029's eight historical dependencies and its remaining semantic bridges.

This inventories emitted calls, not an exhaustive SH-4 call graph or proof of
reachability. In particular, a missing C manifest state means unknown, not no C.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ADDRESSES = (0x8C082616, 0x8C0844FC, 0x8C0824B8, 0x8C08258C,
             0x8C076808, 0x8C0B1804, 0x8C078F80, 0x8C079230)


def body_for(text, address):
    name = f"fn_{address:08x}"
    start = text.index(f"static void {name}__resume(Ctx& c, Memory& m, std::uint32_t resume_pc) {{")
    end = text.index(f"\nvoid {name}(Ctx& c, Memory& m)", start)
    return text[start:end]


def describe(text, address, record):
    body = body_for(text, address)
    return {
        "address": f"0x{address:08x}",
        "manifest_record_present": bool(record),
        "body_size_bytes": record.get("body_size_bytes"),
        "body_size_source": record.get("body_size_source"),
        "manifest_c_written": record.get("states", {}).get("c_written"),
        "emitted_instruction_comments": len(re.findall(r"// 0x[0-9a-f]{8}:", body)),
        "direct_targets": sorted(set(re.findall(
            r"call_guest_direct\(c, m, (0x[0-9a-f]+)u,", body))),
        "indirect_call_sites": len(re.findall(r"\bcall_(?:guest_)?indirect\(", body)),
        "memory_access_forms": sorted(set(re.findall(r"\bm\.((?:read|write)\d+(?:_at|_fast)?)\(", body))),
        "emitted_body_sha256": hashlib.sha256(body.encode("utf-8")).hexdigest(),
    }


def semantic_bridges(text):
    start = text.index('uint32_t uni_script_a029(')
    end = text.index('\n}', start)
    return sorted(set(re.findall(r'uni_sec4_original_call\(calls, (0x[0-9A-Fa-f]+)u',
                                 text[start:end])))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generated-source", type=Path, required=True)
    parser.add_argument("--manifest", type=Path,
                        default=ROOT / "docs/decomp/kofxi/function_manifest.json")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--semantic-source", type=Path, default=ROOT / 'decomp/kofxi/src/uni.c')
    parser.add_argument("--downstream-address", type=lambda value: int(value, 0), action='append', default=[],
                        help='explicit additional emitted dependency body to inventory (repeatable)')
    args = parser.parse_args()
    source = args.generated_source.read_bytes()
    manifest_bytes = args.manifest.read_bytes()
    manifest = json.loads(manifest_bytes)["functions"]
    text = source.decode("utf-8").replace("\r\n", "\n")
    semantic_source = args.semantic_source.read_bytes()
    report = {
        "schema_version": 2,
        "scope": "Eight historical A029 dependencies plus remaining semantic bridges; source inventory only, not runtime acceptance or independent binary analysis.",
        "semantic_source_sha256": hashlib.sha256(semantic_source).hexdigest(),
        "remaining_semantic_bridges": semantic_bridges(semantic_source.decode('utf-8')),
        "generated_source_sha256": hashlib.sha256(source).hexdigest(),
        "manifest_sha256": hashlib.sha256(manifest_bytes).hexdigest(),
        "functions": [describe(text, a, manifest[f"0x{a:08x}"]) for a in ADDRESSES],
        "downstream_functions": [describe(text, a, manifest.get(f"0x{a:08x}", {}))
                                 for a in sorted(set(args.downstream_address))],
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_bytes((json.dumps(report, indent=2) + "\n").encode("utf-8"))
    print(f"Inventoried {len(report['functions'])} historical dependencies, {len(report['remaining_semantic_bridges'])} remaining bridges: {args.out}")


if __name__ == "__main__":
    main()
