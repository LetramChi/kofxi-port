#!/usr/bin/env python3
"""Redescubre el player_base de un personaje en RAM (Atomiswave, SH-4)
via byte-exact match de las secciones del .UNI, siguiendo el metodo de
docs/plans/plan_debugging_runtime.md SS8.8. Reusable, no dependia de scripts
previos que se habian perdido.

NOTA (2026-08-22): en la sesion que reescribio este script, las Secciones
10 y 19 NO aparecieron crudas en un dump completo de RAM (probablemente el
runtime las transforma/relocaliza al cargar: tablas de offsets -> punteros
absolutos), asi que el escaneo por Seccion 19 de mas abajo fallo. Preferir
`playerTablePtr @ 0x8C217FD0` (array fijo de 12 punteros SH-4, ver
docs/plans/plan_debugging_runtime.md SS8.12 y kofxi_training_lua/docs/PLAN.md) —
no depende de un dump de RAM ni de que ninguna seccion sobreviva intacta.
Este script queda como fallback si esa direccion fija alguna vez deja de
servir (parche/version distinta del juego).
"""
import sys, struct, time
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

RAM_BASE = 0x8C000000
RAM_SIZE = 16 * 1024 * 1024
CHUNK = 0x40000  # 256KB


def dump_ram(client):
    t0 = time.time()
    buf = bytearray()
    addr = RAM_BASE
    end = RAM_BASE + RAM_SIZE
    while addr < end:
        n = min(CHUNK, end - addr)
        buf += client.read_mem(addr, n)
        addr += n
    print(f"RAM dump: {len(buf)} bytes en {time.time()-t0:.1f}s", file=sys.stderr)
    return bytes(buf)


def find_player_base(ram: bytes, uni_path: str, needle_section=19, search_sections=(4, 5, 10, 18, 19)):
    data = open(uni_path, "rb").read()
    uni = UNIFile.parse(data)
    # localizar cada seccion candidata en RAM por coincidencia exacta de bytes
    found = {}
    for sid in search_sections:
        sec = uni.sections.get(sid) if isinstance(uni.sections, dict) else None
        if sec is None:
            try:
                sec = uni.sections[sid]
            except Exception:
                continue
        needle = sec.data[:256]  # primeros 256B alcanzan para un match unico
        idx = ram.find(needle)
        if idx == -1:
            print(f"  seccion {sid}: NO encontrada en RAM", file=sys.stderr)
            continue
        idx2 = ram.find(needle, idx + 1)
        addr = RAM_BASE + idx
        print(f"  seccion {sid}: RAM offset {idx:#x} -> addr {addr:#x}"
              f"{' (AMBIGUA, hay mas de una copia)' if idx2 != -1 else ''}", file=sys.stderr)
        found[sid] = addr
    if needle_section not in found:
        raise RuntimeError(f"seccion {needle_section} no localizada, no se puede continuar")
    sec19_addr = found[needle_section]
    sec19_size = len(uni.sections[needle_section].data)
    sec19_end = sec19_addr + sec19_size
    # escanear RAM por punteros de 4 bytes alineados que caigan dentro de Sec19
    candidates = []
    for off in range(0, len(ram) - 4, 4):
        val = struct.unpack_from("<I", ram, off)[0]
        if sec19_addr <= val < sec19_end:
            candidates.append((RAM_BASE + off, val))
    print(f"  {len(candidates)} punteros en RAM que caen dentro de Seccion {needle_section}", file=sys.stderr)
    return found, candidates


if __name__ == "__main__":
    uni_path = sys.argv[1] if len(sys.argv) > 1 else "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
    c = GdbClient()
    c.interrupt()
    ram = dump_ram(c)
    c.cont()
    c.close()
    found, candidates = find_player_base(ram, uni_path)
    for ptr_addr, val in candidates:
        base = ptr_addr - 0x200
        print(f"animDataPtr @ {ptr_addr:#x} = {val:#x}  -> player_base candidato = {base:#x}")
