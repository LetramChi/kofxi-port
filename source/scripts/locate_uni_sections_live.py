#!/usr/bin/env python3
"""Deriva en vivo las direcciones RAM de Sec1-18 de un personaje cargado,
sin asumir ninguna dirección fija (esas cambian por boot - ver
docs/plans/plan_debugging_runtime.md SS9.9). Ancla en el puntero +0x200
(animDataPtr) del player struct, ya confirmado estable, y usa el propio
.UNI del personaje para saber cuanto mide cada seccion.

Uso como modulo:
    from locate_uni_sections_live import locate_sections
    ranges = locate_sections(client, char_uni_path, player_base)
    # ranges[1] = (lo, hi) direcciones RAM de Sec1, etc. (secciones 1..18)

Uso CLI:
    python3 locate_uni_sections_live.py <uni_path> <player_base_hex>
"""
import sys
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, "/home/tortita/flycast-debugger")
from pal_uni_parser import UNIFile  # noqa: E402

# corrección empírica: cada sección real arranca 16 bytes despues de la
# resta cruda (header de 16B entre secciones que el parser no cuenta
# igual para todas) - ver SS9.9
SECTION_GAP_FIX = 0x10


def locate_sections(client, uni_path, player_base):
    """Devuelve {n: (lo, hi)} para las secciones 1..18 presentes en el
    archivo, con direcciones RAM validas para el boot actual."""
    p = client.read_mem(player_base, 0x300)
    act = struct.unpack_from("<H", p, 0xEC)[0]
    ptr200 = struct.unpack_from("<I", p, 0x200)[0]
    if ptr200 == 0:
        raise RuntimeError(
            "player+0x200 es NULL - probablemente el savestate no esta "
            "en una pelea activa (timer expirado). Recargar el savestate "
            "antes de llamar a esto."
        )

    data = open(uni_path, "rb").read()
    uni = UNIFile.parse(data)
    s19 = uni.sections[19].data
    base19 = struct.unpack_from("<H", s19, 0)[0]
    toff = base19 + 2 + act * 2
    roff = base19 + struct.unpack_from("<H", s19, toff)[0]

    sec19_base_live = ptr200 - 0x10 - roff
    order = sorted(n for n in uni.sections if n not in (21, 22))
    cum_pre19 = sum(len(uni.sections[n].data) for n in order if n < 19)
    sec1_live = sec19_base_live - cum_pre19 + SECTION_GAP_FIX

    ranges = {}
    running = sec1_live
    for n in order:
        if n >= 19:
            break
        fsize = len(uni.sections[n].data)
        ranges[n] = (running, running + fsize)
        running += fsize
    return ranges


def find_descriptor_table_entry(client, sections_live):
    """Busca en toda la RAM (16MB) el valor exacto de Sec1_live como
    puntero de 4 bytes - localiza la entrada de la Character Descriptor
Table (docs/architecture/runtime/uni-ram.md SS10) sin asumir su direccion fija.
    Devuelve la direccion de inicio de la entrada (0x98 bytes), o None."""
    sec1_live = sections_live[1][0]
    needle = struct.pack("<I", sec1_live)
    CHUNK = 0x40000
    addr, end = 0, 0x1000000
    prev_tail = b""
    while addr < end:
        n = min(CHUNK, end - addr)
        chunk = client.read_mem(0x8C000000 + addr, n)
        hay = prev_tail + chunk
        off_base = addr - len(prev_tail)
        i = hay.find(needle)
        if i != -1:
            return 0x8C000000 + off_base + i - 0x20  # +0x20 = offset del campo Sec1 en la entrada
        prev_tail = chunk[-3:]
        addr += n
    return None


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from gdb_client import GdbClient  # noqa: E402

    uni_path = sys.argv[1]
    player_base = int(sys.argv[2], 16)

    client = GdbClient()
    client.cont()
    ranges = locate_sections(client, uni_path, player_base)
    for n, (lo, hi) in ranges.items():
        print(f"Sec{n:2d}: {hex(lo)}-{hex(hi)} ({hi - lo} B)")
    client.cont()
