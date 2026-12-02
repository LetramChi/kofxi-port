#!/usr/bin/env python3
"""Inventory direct SH-4 accesses whose literal offset is player+0xF7.

The linear disassembly contains literal pools mixed with code.  This audit only
keeps a literal load of 0x00F7 followed immediately by an indexed byte load or
store using r0 as the displacement.  It is evidence of an access pattern, not
an automatic claim that every base register is a player pointer.
"""
import argparse
import json
import re
import struct
from pathlib import Path


LOAD = re.compile(r"^([0-9A-F]+):\s+mov\.w\s+0x([0-9a-f]+),r0$")
READ = re.compile(r"mov\.b\s+@\(r0,r(\d+)\),r(\d+)")
WRITE = re.compile(r"mov\.b\s+r(\d+),@\(r0,r(\d+)\)")
STATE_FAMILY = {
    0x8C0DCC8A, 0x8C0DCCEA, 0x8C0DCD7E, 0x8C0DCDAE,
    0x8C0DCE6C, 0x8C0DCEE0, 0x8C0DDC38, 0x8C0DDCF4,
    0x8C0DDEA4, 0x8C0DDED4,
}
DISPATCHER = {
    "pc": "0x8C0DCAA8",
    "table": "0x8C131BA8",
    "object_register": "r4",
    "selector_register": "r5",
    "mask_offset": "0xF8",
    "use": "limpia object+0xF8 y despacha los bits activos a handlers",
}
SET_DISPATCHER = {
    "pc": "0x8C0DC65A",
    "table": "0x8C131AA8",
    "object_register": "r4",
    "selector_register": "r5",
    "mask_offset": "0xF8",
    "use": "añade bits en object+0xF8 y despacha handlers",
}
CALLER_EVIDENCE = {
    "direct_wrapper": {
        "pc": "0x8C075952",
        "target": "0x8C0DC6B4",
        "argument": "r4 se conserva sin transformación",
    },
    "initialization_chain": {
        "entry": "0x8C0AAD2C",
        "calls": ["0x8C076808", "0x8C0DC6B4", "0x8C0B1804", "0x8C078F80"],
        "argument": "r4 se recarga desde la pila antes de cada llamada",
    },
    "normalizer": {
        "pc": "0x8C0DC6B4",
        "writes": ["+0xFC", "+0x498", "+0x49C"],
        "prepares": "tres subregistros con stride 0x30 y luego recorre bits de +0xF8",
        "dispatch": "0x8C0DCAA8",
    },
}
REGISTRY_LINK = {
    "initializer": "0x8C07961E",
    "source": "0x8C0CAD06",
    "source_role": "selected-slot payload from 0x8C27CC0C",
    "descriptor_offset": "0xDC",
    "initialized_offsets": ["0xEA", "0xEC", "0xF0", "0xF2", "0xF4", "0xFF", "0xF6", "0xF7"],
    "descriptor_registry": "0x8C27CC0C + 0x1F8*g + 4*s",
    "limit": "static link to the character descriptor payload; runtime object identity remains to be captured",
}


def audit(lines, image, ram_base=0x8C010000, image_offset=0x100):
    def word_at(addr):
        off = image_offset + (addr - ram_base)
        if off < 0 or off + 2 > len(image):
            return None
        return struct.unpack_from("<H", image, off)[0]

    reads, writes = [], []
    for index, raw in enumerate(lines):
        line = raw.strip()
        match = LOAD.match(line)
        if not match:
            continue
        pc = int(match.group(1), 16)
        pool = int(match.group(2), 16)
        if word_at(pool) != 0x00F7 or index + 1 >= len(lines):
            continue
        next_line = lines[index + 1].strip()
        if read_match := READ.search(next_line):
            reads.append({"pc": f"0x{pc:08X}", "pool": f"0x{pool:08X}",
                          "base_register": f"r{read_match.group(1)}",
                          "value_register": f"r{read_match.group(2)}"})
        elif write_match := WRITE.search(next_line):
            writes.append({"pc": f"0x{pc:08X}", "pool": f"0x{pool:08X}",
                           "base_register": f"r{write_match.group(2)}",
                           "value_register": f"r{write_match.group(1)}"})
    state_family = [item for item in writes if int(item["pc"], 16) in STATE_FAMILY]
    init = [item for item in writes if item["pc"] == "0x8C07966A"]
    other = [item for item in writes if item not in state_family and item not in init]
    return {"literal_value": "0x00F7", "reads": reads, "writes": writes,
            "player_init_writes": init, "state_family_writes": state_family,
            "unclassified_writes": other, "dispatcher": DISPATCHER,
            "set_dispatcher": SET_DISPATCHER, "caller_evidence": CALLER_EVIDENCE,
            "registry_link": REGISTRY_LINK}


def render(result):
    lines = ["# Accesos estáticos al offset `player+0xF7`", "",
             "El auditor busca un `mov.w` cuyo pool contiene `0x00F7` y un acceso",
             "byte indexado inmediato con `r0` como desplazamiento. El registro base",
             "se conserva, pero no se identifica automáticamente como player.", "",
             f"Lecturas directas: **{len(result['reads'])}**; escrituras directas: **{len(result['writes'])}**.", ""]
    for title, key in (("Lecturas", "reads"), ("Escrituras", "writes")):
        lines += [f"## {title}", "", "| PC | Pool | Registro base | Registro de valor |",
                  "|---|---|---|---|"]
        for item in result[key]:
            lines.append(f"| `{item['pc']}` | `{item['pool']}` | `{item['base_register']}` | `{item['value_register']}` |")
        lines.append("")
    lines += ["## Interpretación", "",
              "La escritura en `0x8C07966C` pertenece a la rutina que comienza en `0x8C07961E`.",
              "En esa rutina el mismo objeto recibe también valores en offsets contiguos",
              "`+0xF6` y `+0xEA`, y `+0xF7` queda en cero; esto es evidencia fuerte de",
              "inicialización del campo del jugador.", "",
              f"Hay además **{len(result['state_family_writes'])}** escritores en la familia",
              "`0x8C0DCC7A–0x8C0DDEC6`: todos reciben un puntero de objeto y actualizan",
              "también un campo común en `+0x498`; alternan `+0xF7` entre cero y uno.",
              "Es una familia candidata a actualización de estado del jugador, pero sus",
              "callers aún deben cruzarse con player structs. Los otros escritores siguen",
              "sin clasificación.", "",
              "El dispatcher `0x8C0DCAA8` recibe el objeto en `r4`, limpia bits en",
              "`object+0xF8` y usa la tabla `0x8C131BA8` para llamar handlers por bit",
              "activo, entre ellos varios de esta familia. Esto conecta `+0xF7` con un",
              "grupo de estado contiguo, pero no sustituye el cruce runtime del objeto.",
              "Su pareja `0x8C0DC65A` activa bits en el mismo `object+0xF8` y usa la",
              "tabla `0x8C131AA8`; el binario conserva así un dispatcher de alta y otro",
              "de baja para el mismo grupo de estado.", "",
              "## Callers del objeto", "",
              "El wrapper `0x8C075952` llama directamente a `0x8C0DC6B4` y conserva",
              "`r4` sin transformación. Además, `0x8C0AAD2C` encadena sobre el mismo",
              "puntero `0x8C076808`, `0x8C0DC6B4`, `0x8C0B1804` y `0x8C078F80`,",
              "recargando `r4` antes de cada llamada.", "",
              "La rutina `0x8C0DC6B4` limpia `+0xFC`, normaliza `+0x498/+0x49C`,",
              "prepara tres subregistros y termina despachando bits de `+0xF8`.",
              "Esto confirma un objeto de estado con ciclo de inicialización y",
              "despacho; todavía no identifica de forma exclusiva al personaje Ash",
              "ni sustituye la captura runtime del puntero.", "",
              "## Enlace con la tabla de descriptores", "",
              "`0x8C0CAD06` pasa el payload del slot seleccionado a `0x8C07961E`.",
              "Esa rutina escribe el descriptor en `+0xDC` y, en el mismo payload,",
              "inicializa `+0xEA`, `+0xEC`, `+0xF0`, `+0xF2`, `+0xF4`, `+0xFF`,",
              "`+0xF6` y `+0xF7`. La tabla fuente es `0x8C27CC0C + 0x1F8*g + 4*s`.",
              "Esto vincula estáticamente `+0xF7` con el Character Descriptor",
              "payload del slot; la identidad del objeto durante una pelea aún debe",
              "confirmarse con una captura runtime.", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("image", type=Path)
    parser.add_argument("disassembly", type=Path)
    parser.add_argument("--json", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    result = audit(args.disassembly.read_text().splitlines(), args.image.read_bytes())
    args.json.write_text(json.dumps(result, indent=2) + "\n")
    args.report.write_text(render(result))
    print(f"lecturas={len(result['reads'])} escrituras={len(result['writes'])}")


if __name__ == "__main__":
    main()
