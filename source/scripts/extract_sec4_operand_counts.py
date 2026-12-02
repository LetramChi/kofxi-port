#!/usr/bin/env python3
"""Tabla de operandos por opcode del Sec4 (para parsear los scripts).

El interprete del Sec4 avanza el cursor con

```c
result = handler(cursor, actor, context);
cursor += (result & 0x0Fu) * 2u;      // decomp/kofxi/src/uni.c
```

El nibble bajo del retorno es el numero de palabras de operando que come el
handler; el nibble alto lleva los flags de control (0x10 = salir, 0x20 =
ramificar).  La fuente mas fiable para ese numero es el **codigo C ya
transcrito** (``uni_script_*``): su ``return N`` es el mismo valor que devuelve
el guest.  Para los handlers que no estan transcritos se usa el
desensamblado del ejecutable (el ``mov #N,r0`` antes del ``rts``).

    python3 scripts/extract_sec4_operand_counts.py
"""
from __future__ import annotations

import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))

HANDLERS = ROOT / "data/sec4_handlers.bin"
SOURCE = ROOT / "decomp/kofxi/src/uni.c"
OUT = ROOT / "data/sec4_operand_counts.json"


def counts_from_c() -> dict[str, int | None]:
    """opcode -> operandos, segun los retornos de los handlers transcritos."""
    text = SOURCE.read_text()
    # El switch de uni_sec4_dispatch: case 0x8C09xxxx: return uni_script_xxx(...)
    cases = dict(re.findall(
        r"case (0x8C[0-9A-Fa-f]{6})u:\s*return uni_script_a([0-9a-f]{3})\(", text))
    counts: dict[str, int | None] = {}
    for handler, name in cases.items():
        body = re.search(r"uint32_t uni_script_a" + name + r"\([^)]*\)\n\{(.*?)\n\}",
                         text, re.S)
        if not body:
            continue
        returns = [int(value) for value in re.findall(r"return\s+(\d+)u;", body.group(1))]
        if not returns:
            continue
        # El retorno mas alto puede traer los flags (0x10/0x20) y el numero de
        # operandos.  Si hay varios retornos conCounts distintos, el handler
        # depende de los datos: se marca como variable.
        operands = {value & 0x0F for value in returns}
        flags = {value & 0xF0 for value in returns}
        if len(operands) > 1:
            counts[handler] = None      # variable: depende del operando
        else:
            counts[handler] = operands.pop()
    return counts


def counts_from_disassembly(known: dict[str, int | None]) -> dict[str, int]:
    """opcode -> operandos, desensamblando los handlers no transcritos."""
    try:
        from sh4_disasm import disasm
    except ImportError:
        return {}
    table = HANDLERS.read_bytes()
    out: dict[str, int] = {}
    for index in range(len(table) // 4):
        address = struct.unpack_from("<I", table, index * 4)[0]
        if (address >> 24) != 0x8C or address < 0x8C010000:
            continue
        key = f"0x{index:03X}"
        if key in known:
            continue
        try:
            insns = disasm(address, 0x80, show=False)
        except Exception:
            continue
        value = None
        for position, insn in enumerate(insns):
            if insn.mnemonic != "rts":
                continue
            # El retorno se carga en r0: el ultimo "mov #N,r0" antes del rts.
            for back in range(position - 1, max(-1, position - 12), -1):
                prev = insns[back]
                if prev.mnemonic == "mov" and prev.op_str.startswith("#"):
                    try:
                        value = int(prev.op_str.split("#")[1].split(",")[0], 0)
                    except ValueError:
                        value = None
                    break
            break
        if value is None or value > 0xF:
            continue
        out[key] = value
    return out


def main() -> int:
    from_c = counts_from_c()
    # El opcode se saca de la tabla de handlers en runtime: el indice es el
    # opcode real (opcode & 0xFFF).
    table = HANDLERS.read_bytes()
    by_handler: dict[str, list[str]] = {}
    for index in range(len(table) // 4):
        address = struct.unpack_from("<I", table, index * 4)[0]
        by_handler.setdefault(f"0x{address:08X}", []).append(f"0x{index:03X}")
    counts: dict[str, int] = {}
    variable: list[str] = []
    for handler, value in from_c.items():
        for key in by_handler.get(handler, []):
            if value is None:
                variable.append(key)
            else:
                counts[key] = value
    counts.update(counts_from_disassembly({k: counts.get(k) for k in counts}))
    OUT.write_text(json.dumps({
        "source": "decomp/kofxi/src/uni.c (handlers transcritos) + desensamblado del ejecutable",
        "counts": counts,
        "variable": sorted(set(variable)),
    }, indent=1, sort_keys=True) + "\n")
    print(f"opcodes con conteo: {len(counts)}  variables: {len(set(variable))}")
    for key in ("0x001", "0x010", "0x015", "0x01A", "0x01C", "0x024", "0x028", "0x05C"):
        print(f"  {key} -> {counts.get(key)}")
    print(f"-> {OUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
