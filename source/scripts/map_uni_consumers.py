#!/usr/bin/env python3
"""Extract the statically provable UNI descriptor consumers from SH4 disassembly.

This is deliberately offline: it only needs the generated disassembly text and
does not require Ghidra, Flycast, or a live RAM session.
"""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


GETTERS = {
    "0x8c0bca26": {"section": "Sec3", "descriptor_offset": 0x24,
                    "role": "direct descriptor-field getter; class remap + 0x98 stride"},
    "0x8c0bc7f0": {"section": "Sec2", "descriptor_offset": 0x20,
                    "role": "two-level u16 offset getter"},
    "0x8c0bc748": {"section": "Sec17", "descriptor_offset": 0x38,
                    "role": "two-level u16 offset getter"},
    "0x8c0bce5c": {"section": "Sec1", "descriptor_offset": 0x00,
                    "role": "two-level u16 offset getter"},
}

# This function used to be mislabelled as the Sec3 getter in the first static
# map.  Ghidra shows that it indexes the runtime parameter directory selected
# through 0x8C35B058; it never loads descriptor+0x24.  Keep it in a separate
# inventory so callers remain visible without promoting the wrong semantics.
RUNTIME_SELECTORS = {
    "0x8c0bcee8": {
        "role": "runtime parameter-table selector",
        "selector_table": "0x8c35b058",
        "stride": 0x98,
        "not_a_direct_sec3_getter": True,
    },
}

DISPATCHER = {
    "address": "0x8c0bc8e8",
    "role": "script-section selector",
    "fields": {
        "Sec4": {"descriptor_offset": 0x08, "literal": "0x8c35b200"},
        "Sec6": {"descriptor_offset": 0x10, "literal": "0x8c35b208"},
        "Sec8": {"descriptor_offset": 0x18, "literal": "0x8c35b210"},
    },
}


def _address(line: str) -> int | None:
    m = re.match(r"^([0-9A-Fa-f]{8}):", line)
    return int(m.group(1), 16) if m else None


def direct_callers(lines: list[str], target: str) -> list[str]:
    needle = f"bsr {target.lower()}"
    return [f"0x{_address(line):08x}" for line in lines
            if _address(line) is not None and needle in line.lower()]


def build_report(disasm: Path) -> dict:
    lines = disasm.read_text(encoding="utf-8").splitlines()
    getters = []
    for address, info in GETTERS.items():
        getters.append({"address": address, **info,
                        "direct_callers": direct_callers(lines, address)})
    return {
        "source": str(disasm),
        "descriptor_stride": 0x98,
        "descriptor_offsets": {
            "Sec1": 0x00, "Sec2": 0x20, "Sec3": 0x24,
            "Sec4": 0x08, "Sec6": 0x10, "Sec8": 0x18,
            "Sec17": 0x38,
        },
        "getters": getters,
        "runtime_selectors": [
            {"address": address, **info,
             "direct_callers": direct_callers(lines, address)}
            for address, info in RUNTIME_SELECTORS.items()
        ],
        "dispatcher": {**DISPATCHER,
                       "direct_callers": direct_callers(
                           lines, DISPATCHER["address"])},
        "notes": [
            "Sec2 getter stores the selector, remaps it through a byte table, multiplies by 0x98, then loads descriptor +0x20.",
            "The Sec4/Sec6/Sec8 dispatcher has literal descriptor fields at +0x08/+0x10/+0x18; selection is flag-driven.",
            "0x8C0BCEE8 is listed separately as a runtime parameter-table selector; it is not proof of a direct Sec3 getter.",
            "A direct caller list is conservative: indirect jsr calls are not attributed.",
        ],
    }


def markdown(report: dict) -> str:
    out = ["# Mapa estático de consumidores UNI", "",
           "Fuente: `disasm/ax3201p01_full.txt` (sin sesión Ghidra/Flycast).", "",
           "## Descriptor de personaje", "",
           "Stride confirmado por los getters: `0x98` bytes.", "",
           "| Sección | Offset | Getter/dispatcher | Callers directos |",
           "|---|---:|---|---|"]
    for g in report["getters"]:
        callers = ", ".join(g["direct_callers"]) or "(ninguno directo)"
        out.append(f"| {g['section']} | `+0x{g['descriptor_offset']:02X}` | `{g['address']}` ({g['role']}) | {callers} |")
    out += ["", "## Selectores de tablas externas", "",
            "Estas funciones no se cuentan como getters directos de Sec3.", "",
            "| Dirección | Rol | Tabla/stride | Callers directos |", "|---|---|---|---|"]
    for selector in report["runtime_selectors"]:
        callers = ", ".join(selector["direct_callers"]) or "(ninguno directo)"
        out.append(
            f"| `{selector['address']}` | {selector['role']} | "
            f"`{selector['selector_table']}`, `0x{selector['stride']:X}` | {callers} |"
        )
    d = report["dispatcher"]
    callers = ", ".join(d["direct_callers"]) or "(ninguno directo)"
    out += ["", "## Dispatcher de scripts Sec4/Sec6/Sec8", "",
            f"`{d['address']}` selecciona el campo según flags; callers directos: {callers}.", "",
            "| Campo | Offset | Literal observado |", "|---|---:|---|"]
    for sec, field in d["fields"].items():
        out.append(f"| {sec} | `+0x{field['descriptor_offset']:02X}` | `{field['literal']}` |")
    out += ["", "## Alcance", "",
            "Esto prueba quién resuelve los punteros de sección y cómo se seleccionan. No prueba todavía el significado de cada registro interno de Sec2/Sec6/Sec8 ni todos los callers indirectos (`jsr @rN`)."]
    return "\n".join(out) + "\n"


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("disasm", type=Path)
    ap.add_argument("--json", type=Path)
    ap.add_argument("--report", type=Path)
    args = ap.parse_args()
    report = build_report(args.disasm)
    if args.json:
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if args.report:
        args.report.write_text(markdown(report), encoding="utf-8")
    if not args.json and not args.report:
        print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
