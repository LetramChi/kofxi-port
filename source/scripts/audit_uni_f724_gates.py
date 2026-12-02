#!/usr/bin/env python3
"""Lista las lecturas del word `+20` del paso en el recorrido `uni_8c07f724`, sin omitir ninguna.

Existe porque la tabla de roles de ese word (en
`docs/research/runtime/f4-input-command-classes-2026-10-11.md` §8.10) sale de leer el codigo a mano, y
una sucesion de extractores que se saltaban casos ya perdio hechos una vez. Esto no decide nada: saca
**todas** las lecturas de `entry+20` con la mascara que las prueba (o `SIN RESOLVER` si el literal no
se localiza), el helper que llaman y si el camino rechaza el paso. La tabla se coteja contra el
documento a mano y, si el script y el documento discrepan, gana el cotejo: aqui esta lo que hay.
"""
import argparse
import re
import sys
from pathlib import Path

SOURCE = Path('decomp/kofxi/src/uni.c')


def literal_value(code_line):
    match = re.search(r'=\s*(?:static_cast<std::uint32_t>\()?(\d+)\)?;', code_line)
    if match:
        return int(match.group(1))
    match = re.search(r'=\s*0x([0-9a-fA-F]+)u?;', code_line)
    if match:
        return int(match.group(1), 16)
    return None


def function_body(lines, name):
    start = next((i for i, line in enumerate(lines) if line.startswith(f'uint32_t {name}')), None)
    if start is None:
        raise SystemExit(f'no encuentro {name} en {SOURCE}')
    end = next((i for i, line in enumerate(lines[start + 1:], start + 1)
                if re.match(r'^(uint32_t|int32_t|void) uni_', line)), len(lines))
    return start, end


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--function', default='uni_8c07f724')
    parser.add_argument('--source', type=Path, default=SOURCE)
    args = parser.parse_args()
    lines = args.source.read_text().splitlines()
    start, end = function_body(lines, args.function)

    reads = []
    for i in range(start, end):
        match = re.match(r'\s*// (0x[0-9a-f]+): (mov\.l @\(20,(r\d+)\),(r\d+)|'
                         r'mov\.l @\(r0,r\d+\)|read32\(regs->r\[\d+\] \+ 20u\))', lines[i])
        if match and '20' in lines[i]:
            addr = match.group(1)
            reads.append((i, addr, lines[i].strip()))

    print(f'{args.function}: {len(reads)} lecturas del word +20 entre '
          f'{lines[start].split(":")[0].strip()} y {len(lines)} lineas')
    for index, addr, comment in reads:
        mask, mask_at, test = None, None, None
        for j in range(index + 1, min(index + 8, end)):
            t = re.match(r'\s*// 0x[0-9a-f]+: tst (r\d+|#\d+),(r\d+)', lines[j])
            if t:
                test = t.group(0).split(': ')[1]
                if t.group(1).startswith('#'):
                    mask, mask_at = int(t.group(1)[1:]), lines[j].strip()
                else:
                    for k in range(index, max(start, index - 14), -1):
                        load = re.match(r'\s*// 0x[0-9a-f]+: mov\.[wl] 0x[0-9a-f]+,(r\d+)', lines[k])
                        if load and load.group(1) == t.group(1):
                            mask, mask_at = literal_value(lines[k + 1]), lines[k].strip()
                            break
                break
        callee, selector = None, None
        for j in range(index, min(index + 30, end)):
            call = re.search(r'invoke_regs\(calls->context, (0x[0-9a-f]+)u', lines[j])
            if call:
                callee = call.group(1)
                break
            sel = re.match(r'\s*// 0x[0-9a-f]+: mov #(\d+),r5', lines[j])
            if sel and selector is None:
                selector = sel.group(1)
        rejects = any(re.search(r'add #24,r\d+', lines[j]) for j in range(index, min(index + 16, end)))
        bit = (mask.bit_length() - 1) if mask else None
        mask_text = f'0x{mask:05X} (bit {bit})' if mask else 'SIN RESOLVER'
        print(f'  {addr}: mascara {mask_text:20} test {str(test):14} helper {callee or "—"} '
              f'r5={selector or "—"} avanza24={rejects}')
        if mask is None:
            print(f'      (literal no localizado; linea del test: {comment[:70]})')


if __name__ == '__main__':
    sys.exit(main())
