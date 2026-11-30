#!/usr/bin/env python3
"""Lista instrucciones y stores de los handlers de nibble de los extras.

Cada nibble bajo del `xflags` de un registro de Sec10 despacha a un handler
de la tabla `0x8C12A7E0 + nibble*4`. Este script lee el código traducido del
guest (unidades `kofxi_part_*.cpp`; detecta builds Windows y Linux) y lista, para cada
nibble, los stores y las instrucciones de escala. Las bases son registros
sintácticos: pueden apuntar a stack o a datos y requieren seguir el flujo.

Es un índice textual del traductor, no una prueba independiente de semántica.
"""
from __future__ import annotations

import re
import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

HANDLERS = {
    1: "0x8c083966",
    2: "0x8c0839e8",
    3: "0x8c083a70",
    4: "0x8c083afc",
    5: "0x8c083b9c",
    6: "0x8c083c20",
    7: "0x8c083cf2",
}

INSN = re.compile(r"// (0x8c08[0-9a-f]{4}): (.*)\n(.*)")
WRITE = re.compile(r"m\.write(32|16|8)_at\([^,]+, c\.r\[(\d+)\](?: \+ (\d+)u| \+ c\.r\[(\d+)\])?")


def handler_body(text: str, address: str) -> list[tuple[str, str, str]]:
    name = "fn_" + address.removeprefix("0x")
    definition = re.search(r"static void " + name + r"__resume\([^\n]*\) \{", text)
    if definition is None:
        return []
    end = text.find("\nvoid " + name + "(", definition.end())
    if end < 0:
        raise ValueError(f"No encuentro el final de {name}")
    seg = text[definition.end():end]
    out = []
    for m in INSN.finditer(seg):
        out.append((m.group(1), m.group(2).strip(), m.group(3).strip()))
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated-dir', type=Path)
    args = parser.parse_args()
    candidates = [ROOT / 'build/recomp-win-window/games/kofxi/gen',
                  ROOT / 'build/recomp/games/kofxi/gen']
    generated = args.generated_dir or next((p for p in candidates if p.is_dir()), None)
    files = sorted(generated.glob('kofxi_part_*.cpp')) if generated else []
    if not files:
        parser.error('No hay unidades generadas; usa --generated-dir RUTA')
    # Read only units containing handler definitions, rather than all declarations.
    names = ["static void fn_" + address[2:] + "__resume(" for address in HANDLERS.values()]
    bodies = []
    for path in files:
        text = path.read_text(encoding='utf-8')
        if any(name in text for name in names):
            bodies.append(text)
    text = '\n'.join(bodies)
    print(f"{'nibble':>7} {'handler':>10}  {'stores (base+offset:bits)':>34}  instrucciones de escala")
    for nibble, address in sorted(HANDLERS.items()):
        body = handler_body(text, address)
        if not body:
            raise ValueError(f'Falta el cuerpo generado de {address}')
        dests = []
        scales = []
        for addr, ins, code in body:
            m = WRITE.search(code)
            if m and m.group(2) != '15':
                offset = ('+' + m.group(3)) if m.group(3) else (
                    '+r' + m.group(4) if m.group(4) else '')
                dests.append(f"r{m.group(2)}{offset}:{m.group(1)}")
            if "shll8" in ins:
                scales.append(f"{addr}: shll8 (x256)")
            elif "shll2" in ins:
                scales.append(f"{addr}: shll2 (x4)")
            elif "shll " in ins:
                scales.append(f"{addr}: shll (x2)")
            elif "shar" in ins:
                scales.append(f"{addr}: shar")
        print(f"{nibble:>7} {address:>10}  {', '.join(dict.fromkeys(dests)):34s}  {'; '.join(scales)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
