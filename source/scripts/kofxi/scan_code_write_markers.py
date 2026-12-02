#!/usr/bin/env python3
"""Busca en KOF XI los marcadores de escritura de código ejecutable.

Cierra la pregunta de "¿hay código automodificable?" (P3 del tablero
`docs/decomp/README.md`). Escanea los **bytes crudos** de la imagen buscando
las codificaciones fijas de las instrucciones que delatan escritura de código.

Por qué bytes crudos y no `search_instructions` de Ghidra: Ghidra solo busca
entre instrucciones **ya definidas**, y hay código sin mapear (~701 candidatas
en `call_targets.json`, más bloques sin límites de función). Este escaneo ve
todo el rango, definido o no. El precio son falsos positivos: los pools de
literales contienen words que casualmente codifican estas instrucciones, así
que cada hit hay que confirmarlo desensamblando su contexto.

Marcadores y por qué importan, en SH-4:

  ocbp  @Rn  0x0nA3   purga (write-back + invalidate) de un bloque de
                      operand cache. Escribir bytes que luego se ejecutan
                      obliga a bajarlos a memoria, porque el fetch de
                      instrucciones no pasa por la operand cache.
  ocbwb @Rn  0x0nB3   solo write-back. Mismo motivo, o coherencia para DMA.
  ocbi  @Rn  0x0n93   solo invalidate. Suele ser "releer datos que escribió
                      un DMA", no escritura de código.
  icbi  @Rn  0x0nE3   invalidate de un bloque de INSTRUCTION cache. Sería la
                      señal más directa.

Resultado del barrido (2026-09-20): **no hay un tercer caso** de escritura de
código más allá de los dos documentados. En particular `icbi` no aparece como
instrucción en ninguna parte: la visibilidad de código recién escrito siempre
se resuelve con el bit global `CCR.ICI`. Ver
`docs/plans/plan_port_multiplataforma.md` § 7.
"""

import argparse
import struct
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
DEFAULT_IMAGE = REPO / "decrypted" / "ax3201p01.fmem1.dec"

IMAGE_BASE = 0x8C00FF00
CODE_BEG = 0x8C010000
CODE_END = 0x8C108B68  # los datos del linker empiezan acá

MARKERS = {
    0x00A3: "ocbp",
    0x00B3: "ocbwb",
    0x0093: "ocbi",
    0x00E3: "icbi",
}

# Regiones cuyo uso de estos marcadores ya está explicado y verificado.
EXPLAINED = [
    (0x8C039780, 0x8C039960,
     "FUN_8c039780: instala trampolines de excepción en VBR+offset"),
    (0x8C035DC2, 0x8C036000,
     "FUN_8c035dc2: CacheBlockInvalidate por rango"),
    (0x8C04EB9A, 0x8C04F060,
     "FUN_8c04eb9a / FUN_8c04edf6: cart_io y purge por rango"),
    (0x8C04F046, 0x8C04F2A0,
     "FUN_8c04f046: CacheBlockWriteBack por rango"),
    (0x8C0406F2, 0x8C0406FC,
     "hoja ocbwb @r4 + rts, zona de texturas/VRAM: coherencia de datos"),
    (0x8C03C6E4, 0x8C03C6F6,
     "FUN_8c03c6a4: ocbi + pref, streaming de datos GBR-relativo"),
]

# Hits confirmados a mano como literales de pool, no instrucciones. Cada uno
# se verificó desensamblando su contexto (un `bra` que los salta, o una
# región de datos definida).
KNOWN_FALSE_POSITIVES = {
    0x8C044244: "pool de una escalera mov.w @(d,PC),r4 + bra",
    0x8C0B8082: "pool después de un bra, entre un epílogo y el siguiente bloque",
    0x8C0AB830: "pool que salta el bra de 0x8C0AB824",
    0x8C0F15AA: "región de datos definida (Ghidra no ve instrucciones ahí)",
    0x8C0F15AE: "misma región de datos que 0x8C0F15AA",
    0x8C055338: "pool que salta el bra de 0x8C05532E",
}


def owner(addr):
    for begin, end, name in EXPLAINED:
        if begin <= addr < end:
            return name
    return None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--image", type=Path, default=DEFAULT_IMAGE)
    ap.add_argument("--all", action="store_true",
                    help="lista también los hits ya explicados")
    args = ap.parse_args()

    if not args.image.exists():
        print(f"falta la imagen descifrada: {args.image}")
        print("  (no está en git; ver docs/decomp/REPRODUCIR.md)")
        return 1

    image = args.image.read_bytes()
    counts = {name: 0 for name in MARKERS.values()}
    unexplained = []

    for addr in range(CODE_BEG, CODE_END, 2):
        halfword = struct.unpack_from("<H", image, addr - IMAGE_BASE)[0]
        key = halfword & 0xF0FF
        if key not in MARKERS:
            continue
        name = MARKERS[key]
        counts[name] += 1
        reg = (halfword >> 8) & 0xF
        who = owner(addr)
        if addr in KNOWN_FALSE_POSITIVES:
            if args.all:
                print(f"  {name:6s} @r{reg:<2d} 0x{addr:08X}  "
                      f"FALSO POSITIVO: {KNOWN_FALSE_POSITIVES[addr]}")
        elif who:
            if args.all:
                print(f"  {name:6s} @r{reg:<2d} 0x{addr:08X}  {who}")
        else:
            unexplained.append((name, reg, addr))

    print("hits crudos por marcador (incluye falsos positivos de pools):")
    for name, n in counts.items():
        print(f"  {name:6s}: {n}")
    print()

    if not unexplained:
        print("Sin hits fuera de lo ya explicado.")
        print("No hay evidencia de un tercer caso de escritura de código.")
        return 0

    print("HITS SIN EXPLICAR — confirmar desensamblando el contexto:")
    for name, reg, addr in unexplained:
        print(f"  {name:6s} @r{reg:<2d} 0x{addr:08X}")
    print()
    print("Si resulta ser un literal de pool, agregarlo a")
    print("KNOWN_FALSE_POSITIVES con la evidencia; si es instrucción real,")
    print("a EXPLAINED con su función y propósito.")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
