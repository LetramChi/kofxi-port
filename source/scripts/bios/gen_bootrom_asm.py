#!/usr/bin/env python3
"""Genera decomp/bios/asm/bootrom.s a partir de bios0.ic23 (bootstrap único).

El .s resultante es la fuente editable del bootrom (0x0000–0x09FF): las
instrucciones se escriben con etiquetas simbólicas (saltos, literal pools,
`mova`) y los literales que apuntan a funciones o datos conocidos se escriben
como símbolos, para que el código pueda modificarse y reensamblarse sin romper
direcciones. El resto de la ROM (tablas, strings, fuente, imágenes, Bloque X,
datos sin identificar y flash de backup) queda como `.incbin` de la ROM
original: no se versiona.

Clasificación código/datos: descenso recursivo desde las funciones del boot en
docs/decomp/bios/ghidra_symbols.json siguiendo bra/bt/bf/jmp/jsr con destinos
estáticos; lo alcanzado es código, los operandos PC-relativos son datos.

Uso: python3 scripts/bios/gen_bootrom_asm.py [--rom roms/bios0.ic23]
Después de generarlo, el .s es la fuente: NO regenerar encima de cambios hechos
a mano (el script se niega si el archivo existe, salvo --force).
"""

from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path

import capstone

ROOT = Path(__file__).resolve().parents[2]
CODE_END = 0xA00          # fin del bootrom, incluido el literal pool de gfx_draw_string
OUT = ROOT / "decomp" / "bios" / "asm" / "bootrom.s"
SYMBOLS = ROOT / "docs" / "decomp" / "bios" / "ghidra_symbols.json"

# Segmentos de la ROM después del bootrom, en orden (inicio, nombre, comentario).
# Se emiten como .incbin de la ROM original con una etiqueta por segmento.
SEGMENTS = [
    (0x0A00, "rom_sysx_table", "\"SYSTEM_X_APP\" + tablas de registros (boot_regtable_init)"),
    (0x0BE0, "rom_strings", "copyright y mensajes (ERROR 00/01, NOTICE)"),
    (0x0C98, "rom_font16", "fuente 16x16 1bpp, glifo (c-0x20)*0x20"),
    (0x1498, "rom_logo_img1", "logo 60x72 16bpp"),
    (0x5818, "rom_logo_img2", "logo 88x48 16bpp"),
    (0x9A18, "rom_logo_img3", "logo 16x16 16bpp y datos hasta el Bloque X"),
    (0x9E1C, "rom_block_x", "Bloque X: código C + syscalls. Nunca se ejecuta (docs/decomp/bios/rom_regions.md)"),
    (0xA6CC, "rom_unknown_a6cc", "~22 KB sin identificar; nadie los lee (docs/decomp/bios/rom_regions.md)"),
    (0x10000, "rom_flash_game", "flash GAME, 32 KB (la BIOS lo borra en NOTICE)"),
    (0x18000, "rom_flash_reserved", "flash RESERVED, 8 KB: ID del último cart"),
    (0x1A000, "rom_flash_factory", "flash FACTORY, 8 KB, protegido: registro de fábrica de la placa"),
    (0x1C000, "rom_flash_user", "flash USER, 16 KB (la BIOS lo borra en NOTICE)"),
    (0x20000, None, None),
]

# Strings sin label en Ghidra que usa el bootrom (gfx_draw_string recibe su offset).
EXTRA_DATA_LABELS = {
    0x0C4D: ("g_str_error01", "\"ERROR 01\""),
    0x0C55: ("g_str_cart_fatal_error", "\"ROM CARTRIDGE INCLUDES FATAL ERROR\""),
    0x0C77: ("g_str_notice", "\"NOTICE\""),
    0x0C7D: ("g_str_backup_cleared", "\"ALL BACKUP DATA WAS CLEARED\""),
}

# Tablas DENTRO del bootrom a las que el código apunta con un literal absoluto
# (no PC-relativo): se etiquetan y el literal se escribe como símbolo, para
# que sigan funcionando si el código cambia de tamaño. Lista explícita a
# propósito: hay constantes con valores parecidos (0x100, 0x140, 0x808...).
INTERNAL_DATA = {
    0x0150: "g_boot_bsc_values",
    0x017C: "tbl_ram_stub_code",
    0x0714: "tbl_error01_color_bars",
    0x0794: "tbl_error01_blink_sof",
    0x0844: "tbl_flash_erase_params",
}

md = capstone.Cs(capstone.CS_ARCH_SH, capstone.CS_MODE_SH4 | capstone.CS_MODE_LITTLE_ENDIAN)
md.detail = False


def u16(d: bytes, o: int) -> int:
    return struct.unpack_from("<H", d, o)[0]


def u32(d: bytes, o: int) -> int:
    return struct.unpack_from("<I", d, o)[0]


def sext(v: int, bits: int) -> int:
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def analyse(rom: bytes, entries: list[int]):
    """Descenso recursivo. Devuelve (code_addrs, pool_long, pool_word, branch_targets, mova_targets)."""
    code: set[int] = set()
    pool_long: dict[int, int] = {}   # dirección del literal -> dirección de la instrucción que lo lee
    pool_word: dict[int, int] = {}
    targets: set[int] = set()
    mova: set[int] = set()
    calls: dict[int, int] = {}       # dirección del literal -> 1 si se usa como destino de jsr/jmp
    work = list(entries)
    while work:
        pc = work.pop()
        last_pool_by_reg: dict[int, int] = {}
        while 0 <= pc < CODE_END and pc not in code:
            code.add(pc)
            op = u16(rom, pc)
            hi = op >> 12
            stop = False
            if hi == 0xD:                                   # mov.l @(disp,PC),Rn
                a = (pc & ~3) + 4 + (op & 0xFF) * 4
                pool_long[a] = pc
                last_pool_by_reg[(op >> 8) & 0xF] = a
            elif hi == 0x9:                                 # mov.w @(disp,PC),Rn
                pool_word[pc + 4 + (op & 0xFF) * 2] = pc
            elif op >> 8 == 0xC7:                           # mova @(disp,PC),R0
                mova.add((pc & ~3) + 4 + (op & 0xFF) * 4)
            elif hi == 0xA or hi == 0xB:                    # bra / bsr
                t = pc + 4 + sext(op & 0xFFF, 12) * 2
                targets.add(t)
                work.append(t)
                if hi == 0xA:
                    stop = True
            elif op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):       # bt bf bt/s bf/s
                t = pc + 4 + sext(op & 0xFF, 8) * 2
                targets.add(t)
                work.append(t)
            elif op & 0xF0FF in (0x400B, 0x402B):           # jsr / jmp @Rn
                a = last_pool_by_reg.get((op >> 8) & 0xF)
                if a is not None:
                    calls[a] = 1
                    t = u32(rom, a) & 0x1FFFFFFF
                    if t < CODE_END:
                        work.append(t)
                if op & 0xF0FF == 0x402B:
                    stop = True
            elif op in (0x000B, 0x002B):                    # rts / rte
                stop = True
            if stop:
                code.add(pc + 2)                            # delay slot
                break
            pc += 2
    return code, pool_long, pool_word, targets, mova, calls


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", type=Path, default=ROOT / "roms" / "bios0.ic23")
    ap.add_argument("--force", action="store_true")
    args = ap.parse_args()
    if OUT.exists() and not args.force:
        raise SystemExit(f"{OUT} ya existe (es la fuente); usa --force solo si sabes lo que haces")

    rom = args.rom.read_bytes()
    syms = json.loads(SYMBOLS.read_text())
    names: dict[int, str] = {}
    entries: list[int] = []
    for f in syms["functions"]:
        a = int(f["addr"], 16)
        if a < CODE_END and f["name"]:
            names[a] = f["name"]
            entries.append(a)
    data_labels: dict[int, tuple[str, str]] = {}
    for lb in syms["labels"]:
        a = int(lb["addr"], 16)
        if not lb["primary"]:
            continue
        if a < CODE_END:
            names.setdefault(a, lb["name"])
        elif a < 0x20000:
            data_labels[a] = (lb["name"], "")
    data_labels.update(EXTRA_DATA_LABELS)
    for a, n in INTERNAL_DATA.items():
        names[a] = n

    code, pool_long, pool_word, targets, mova, calls = analyse(rom, sorted(entries))

    def label(a: int) -> str:
        return names.get(a) or f".L_{a:04X}"

    for a in targets | mova | set(pool_long) | set(pool_word):
        if a < CODE_END:
            names.setdefault(a, f".L_{a:04X}")
    # Segmentos de datos: los fijos de SEGMENTS partidos en cada label de datos.
    segs = {s: (n, c) for s, n, c in SEGMENTS if n}
    for a, (n, c) in data_labels.items():
        segs.setdefault(a, (n, c))
    seg_list = sorted(segs.items()) + [(0x20000, (None, None))]
    seg_label = {a: n for a, (n, _) in segs.items()}

    # Literales que se escriben como símbolo: destinos de jsr/jmp dentro del
    # bootrom y valores que caen justo en el inicio de un segmento de datos.
    def literal(a: int) -> str:
        v = u32(rom, a)
        low = v & 0x1FFFFFFF
        region = v & 0xE0000000
        if a in calls and low < CODE_END and low in names:
            sym = names[low]
        elif v in INTERNAL_DATA:
            sym = INTERNAL_DATA[v]
        elif low in seg_label and v == low:
            sym = seg_label[low]
        else:
            return f"0x{v:08X}"
        return sym if region == 0 else f"0x{region:08X} + {sym}"

    lines = [
        "/* bootrom.s — bootrom de la BIOS Atomiswave (bios0.ic23), 0x0000-0x09FF.",
        " *",
        " * Generado una vez por scripts/bios/gen_bootrom_asm.py y desde entonces es",
        " * la FUENTE: se edita a mano. El build (decomp/bios/asm/Makefile) lo ensambla",
        " * con binutils sh-linux-gnu y arma la ROM completa; `make check` compara el",
        " * SHA1 con la ROM original. Nombres y semántica: docs/decomp/bios/*.md.",
        " */",
        "",
        "\t.section .text",
        "\t.little",
        "",
    ]
    pc = 0
    while pc < CODE_END:
        if pc in names:
            n = names[pc]
            if not n.startswith(".L_"):
                lines.append("")
                lines.append(f"\t.global {n}")
            lines.append(f"{n}:")
        if pc in code:
            op = u16(rom, pc)
            insn = next(md.disasm(rom[pc:pc + 2], pc), None)
            text = f"{insn.mnemonic} {insn.op_str}".strip() if insn else None
            hi = op >> 12
            if text is None:
                text = f".word 0x{op:04X}"
            elif hi == 0xD:
                a = (pc & ~3) + 4 + (op & 0xFF) * 4
                text = f"mov.l {label(a)},r{(op >> 8) & 0xF}"
            elif hi == 0x9:
                a = pc + 4 + (op & 0xFF) * 2
                text = f"mov.w {label(a)},r{(op >> 8) & 0xF}"
            elif op >> 8 == 0xC7:
                a = (pc & ~3) + 4 + (op & 0xFF) * 4
                text = f"mova {label(a)},r0"
            elif hi in (0xA, 0xB) or op >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                t = int(re.search(r"0x[0-9a-f]+|\d+", insn.op_str).group(0), 0)
                text = f"{insn.mnemonic} {label(t)}"
            lines.append(f"\t{text:<28}/* {pc:04X}: {op:04X} */")
            pc += 2
        elif pc in pool_long and pc % 4 == 0:
            lines.append(f"\t.long {literal(pc):<22}/* {pc:04X} */")
            pc += 4
        elif pc in pool_word:
            lines.append(f"\t.word 0x{u16(rom, pc):04X}{'':<16}/* {pc:04X} */")
            pc += 2
        else:
            # datos no referenciados como literal (tablas, relleno): palabras crudas
            lines.append(f"\t.word 0x{u16(rom, pc):04X}{'':<16}/* {pc:04X} */")
            pc += 2

    lines += ["", "/* ---- datos de la ROM original (no versionados) ---- */"]
    for (start, (name, comment)), (nxt, _) in zip(seg_list, seg_list[1:]):
        note = f": {comment}" if comment else ""
        lines += ["", f"\t.global {name}", f"{name}:\t/* 0x{start:05X}{note} */",
                  f"\t.incbin \"baserom.bin\", 0x{start:X}, 0x{nxt - start:X}"]
    lines.append("")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("\n".join(lines))
    ncode = len([a for a in code if a < CODE_END])
    print(f"{OUT}: {ncode} instrucciones, {len(pool_long)} literales .long, "
          f"{len(pool_word)} .word, {len(targets)} destinos de salto")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
