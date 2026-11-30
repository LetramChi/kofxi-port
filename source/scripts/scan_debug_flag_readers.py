#!/usr/bin/env python3
"""Barrido estatico: que bit de g_dbgmenu_flags comprueba cada lector.

Lee fmem1 descifrada (0x8C00FF00 = offset 0), busca las cargas literales de las tres words de
estado del menu de debug (0x8C35AB38/3C/40) y, tras cada una, sigue unas decenas de instrucciones
con un seguimiento simple de constantes (mov #imm, literales pc-relativos, shll*, extu, mov rm,rn)
para ver contra que mascara se prueba la word (`tst #imm,r0`, `tst rm,rn`, `and`). Es heuristico
(recorrido lineal, no sigue saltos): una mascara encontrada es candidata, no prueba.

  python3 scripts/scan_debug_flag_readers.py [--dec decrypted/ax3201p01.fmem1.dec] [--json out.json]
"""
import argparse
import json
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = 0x8C00FF00
IMG = 0x480000
WORDS = {0x8C35AB38: 0, 0x8C35AB3C: 1, 0x8C35AB40: 2}


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--dec', type=Path, default=ROOT / 'decrypted/ax3201p01.fmem1.dec')
    ap.add_argument('--doc', type=Path, default=ROOT / 'docs/research/kofxi_debug_menu.md')
    ap.add_argument('--json', type=Path)
    args = ap.parse_args()
    f = args.dec.read_bytes()[:IMG]
    u16 = lambda a: struct.unpack_from('<H', f, a - BASE)[0]
    u32 = lambda a: struct.unpack_from('<I', f, a - BASE)[0]
    inimg = lambda a, n=4: BASE <= a <= BASE + IMG - n

    def func_start(a):
        s = a
        while s > BASE and a - s < 0x1400 and u16(s) != 0x4F22:
            s -= 2
        return s if u16(s) == 0x4F22 else None

    names = {}
    for line in args.doc.read_text(encoding='utf-8').splitlines():
        m = re.match(r'\|\s*(\d+)\s*\|\s*`([^`]+)`\s*\|\s*(\d)\s*\|\s*`0x([0-9A-Fa-f]+)`', line)
        if m:
            names[(int(m.group(3)), int(m.group(4), 16))] = (int(m.group(1)), m.group(2).strip())

    sites = []
    for a in range(BASE, BASE + IMG - 4, 2):
        w = u16(a)
        if w >> 12 == 0xD:
            t = ((a + 4) & ~3) + (w & 0xFF) * 4
            if inimg(t) and u32(t) in WORDS:
                sites.append((a, (w >> 8) & 15, WORDS[u32(t)]))

    hits = defaultdict(set)      # (grupo, mascara) -> {(funcion, pc)}
    unresolved = []
    for a, rn, grp in sites:
        ptr = {rn: grp}          # registros que apuntan a una word
        val = {}                 # registros con la word cargada
        const = {}
        val_shift = {}
        found = []
        for k in range(1, 48):
            p = a + 2 * k
            if not inimg(p, 2):
                break
            w = u16(p)
            hi, n, m, d = w >> 12, (w >> 8) & 15, (w >> 4) & 15, w & 15
            if w == 0x000B:
                break
            if hi == 0xD or hi == 0x9:
                t = ((p + 4) & ~3) + (w & 0xFF) * 4 if hi == 0xD else p + 4 + (w & 0xFF) * 2
                if inimg(t):
                    v = u32(t) if hi == 0xD else struct.unpack_from('<h', f, t - BASE)[0] & 0xFFFFFFFF
                    if hi == 0xD and v in WORDS:
                        ptr[n] = WORDS[v]
                    else:
                        const[n] = v
                    val.pop(n, None)
                continue
            if hi == 0xE:
                const[n] = (w & 0xFF) - 256 & 0xFFFFFFFF if w & 0x80 else w & 0xFF
                ptr.pop(n, None); val.pop(n, None)
            elif hi == 0x6 and d == 2 and m in ptr:                  # mov.l @rm,rn
                val[n] = ptr[m]; const.pop(n, None)
            elif hi == 0x6 and d in (0, 1) and m in ptr:             # mov.b/mov.w @rm,rn (byte bajo)
                val[n] = ptr[m]; const.pop(n, None)
            elif w >> 8 in (0x84, 0x85) and m in ptr:                # mov.b/mov.w @(disp,rm),r0
                shift = 8 * (d if w >> 8 == 0x84 else 2 * d)
                val[0] = ptr[m]; const.pop(0, None)
                byteshift = shift                                    # la mascara se desplaza
                val_shift[0] = shift
            elif hi == 0x6 and d == 3:                               # mov rm,rn
                for tab in (ptr, val, const):
                    if m in tab: tab[n] = tab[m]
                    else: tab.pop(n, None)
            elif hi == 0x5 and m in ptr:                             # mov.l @(d*4,rm),rn
                g2 = ptr[m] + d
                if 0 <= g2 <= 2:
                    val[n] = g2; const.pop(n, None)
            elif hi == 0x4 and (w & 0xFF) in (0x00, 0x08, 0x18, 0x28) and n in const:
                const[n] = (const[n] << {0x00: 1, 0x08: 2, 0x18: 8, 0x28: 16}[w & 0xFF]) & 0xFFFFFFFF
            elif hi == 0x2 and d == 8:                               # tst rm,rn
                for x, y in ((n, m), (m, n)):
                    if x in val and y in const and const[y]:
                        found.append((val[x], const[y], p))
            elif w >> 8 == 0xC8 and 0 in val:                        # tst #imm,r0
                found.append((val[0], (w & 0xFF) << val_shift.get(0, 0), p))
            elif w >> 8 == 0xC9 and 0 in val:                        # and #imm,r0
                found.append((val[0], (w & 0xFF) << val_shift.get(0, 0), p))
            elif hi == 0x2 and d == 9:                               # and rm,rn
                for x, y in ((n, m), (m, n)):
                    if x in val and y in const and const[y]:
                        found.append((val[x], const[y], p))
        found = [x for x in found if x[0] == grp or True]
        if not found:
            unresolved.append((a, grp))
        for g2, mask, p in found:
            hits[(g2, mask)].add((func_start(a), a))

    report = {'sites': len(sites), 'bits': {}, 'unresolved': [(hex(a), g) for a, g in unresolved]}
    for (g, mask), ss in sorted(hits.items()):
        nm = names.get((g, mask), (None, '?'))
        report['bits'][f'g{g}:{mask:#x}'] = {
            'opcion': nm[1], 'indice': nm[0],
            'lectores': sorted({hex(fs) if fs else '?' for fs, _ in ss}),
            'sitios': sorted(hex(a) for _, a in ss)}
    print(f"sitios (cargas literales de las 3 words): {len(sites)}; bits resueltos: {len(report['bits'])}; sitios sin mascara: {len(unresolved)}")
    for key, v in report['bits'].items():
        print(f"{key:>16}  {v['opcion']:<14} lectores {', '.join(v['lectores'])}")
    if args.json:
        args.json.write_text(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
