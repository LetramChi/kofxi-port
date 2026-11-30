#!/usr/bin/env python3
"""Watch a live read from the UNI sprite auxiliary tables."""
from __future__ import annotations

import argparse
import socket
import struct
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402
from locate_uni_sections_live import locate_sections  # noqa: E402
from pad_seq import PadSeq  # noqa: E402
from refill import refill_all  # noqa: E402
from pal_uni_parser import UNIFile  # noqa: E402


BASE = 0x8C196D3C
AUX_POINTER_TABLE = 0x8C35B34C
AUX_SLOT_SECTIONS = {
    0: 3, 1: 14, 2: 16, 3: 13, 4: 15,
    5: 17, 6: 18, 7: 19, 8: 20,
}


def find_ram_copies(client: GdbClient, needle: bytes) -> list[int]:
    """Find exact copies of a short section prefix in the 16 MB SH-4 RAM."""
    matches = []
    chunk_size = 0x40000
    for offset in range(0, 0x1000000, chunk_size):
        chunk = client.read_mem(0x8C000000 + offset,
                                min(chunk_size, 0x1000000 - offset))
        start = 0
        while True:
            found = chunk.find(needle, start)
            if found < 0:
                break
            matches.append(0x8C000000 + offset + found)
            start = found + 1
    return matches


def find_ram_pointer_refs(client: GdbClient, target: int) -> list[int]:
    """Find little-endian RAM words that point at target."""
    needle = struct.pack("<I", target)
    matches = []
    chunk_size = 0x40000
    previous = b""
    for offset in range(0, 0x1000000, chunk_size):
        chunk = client.read_mem(0x8C000000 + offset,
                                min(chunk_size, 0x1000000 - offset))
        haystack = previous + chunk
        start = 0
        while True:
            found = haystack.find(needle, start)
            if found < 0:
                break
            address = 0x8C000000 + offset - len(previous) + found
            if address % 4 == 0:
                matches.append(address)
            start = found + 1
        previous = chunk[-3:]
    return matches


def section_entry_offset(section_id: int, entry: int) -> int:
    """Return the file-relative offset of an auxiliary-section entry."""
    stride = 32 if section_id == 12 else (2 if section_id == 20 else 6)
    return (0x10 if section_id == 20 else 0) + entry * stride


def section3_subtable_offsets(data: bytes) -> list[int]:
    """Read Sec3's initial u16 directory up to its 0xFFFF terminator."""
    offsets = []
    for offset in range(0, len(data) - 1, 2):
        value = struct.unpack_from("<H", data, offset)[0]
        if value == 0xFFFF:
            break
        offsets.append(value)
    if not offsets or any(value >= len(data) for value in offsets):
        raise ValueError("directorio Sec3 inválido")
    if any(left >= right for left, right in zip(offsets, offsets[1:])):
        raise ValueError("directorio Sec3 no monótono")
    return offsets


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--uni", type=Path, required=True)
    ap.add_argument("--section", type=int, choices=(3, 12, 13, 14, 15, 16, 17, 18, 20), required=True)
    ap.add_argument("--offset", type=lambda value: int(value, 0), default=None,
                    help="offset byte dentro de Sec18; solo con --section 18")
    ap.add_argument("--entry", type=int, default=0)
    ap.add_argument("--motion", choices=("idle", "button", "jump"), default="idle")
    ap.add_argument("--seconds", type=float, default=8.0)
    ap.add_argument("--hits", type=int, default=20)
    ap.add_argument("--dump", action="store_true",
                    help="imprime el bloque RAM alrededor de Sec20 y sus coincidencias")
    ap.add_argument("--watch-pointer", action="store_true",
                    help="vigila la lectura del slot 8 de la tabla Sec20")
    ap.add_argument("--early-pointer", action="store_true",
                    help="arma lectura/escritura del slot 8 antes de ejecutar el boot")
    ap.add_argument("--early-read-address", type=lambda value: int(value, 0), default=None,
                    help="arma un watchpoint de lectura en esta dirección antes del boot")
    ap.add_argument("--early-read-size", type=int, default=4,
                    help="tamaño del watchpoint usado por --early-read-address")
    args = ap.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    section = uni.sections[args.section]
    if args.section == 18:
        if args.offset is None or args.offset < 0 or args.offset + 4 > len(section.data):
            raise ValueError("offset fuera de Sec18")
        entry_offset = args.offset
    elif args.section == 3:
        offsets = section3_subtable_offsets(section.data)
        if not 0 <= args.entry < len(offsets):
            raise ValueError("subtabla Sec3 fuera del directorio")
        entry_offset = offsets[args.entry]
    elif args.section in (13, 15):
        container = uni.sosb_13 if args.section == 13 else uni.sosb_15
        if container is None or not 0 <= args.entry < len(container.pages):
            raise ValueError("página SOSP fuera del contenedor")
        entry_offset = container.pages[args.entry].rel_offset
    else:
        stride = 32 if args.section == 12 else (2 if args.section == 20 else 6)
        # Sec20 has a 16-byte in-section header; its u16 payload starts at
        # +0x10.  Other auxiliary sections are indexed from byte zero.
        entry_offset = section_entry_offset(args.section, args.entry)
        if entry_offset + 4 > len(section.data):
            raise ValueError("entry fuera del tamaño de la sección")
    client = GdbClient()
    pad = PadSeq("P1")
    watch_addr = None
    pointer_watch_addr = None
    early_watch_addr = None
    early_write_watch_addr = None
    early_read_watch_addr = None
    try:
        client.interrupt()
        if args.early_pointer or args.early_read_address is not None:
            if args.early_pointer:
                early_watch_addr = AUX_POINTER_TABLE + 8 * 4
                early_write_watch_addr = early_watch_addr
                client.insert_read_watch(early_watch_addr, 4)
                client.insert_write_watch(early_write_watch_addr, 4)
            if args.early_read_address is not None:
                if args.early_read_size not in (1, 2, 4):
                    raise ValueError("--early-read-size debe ser 1, 2 o 4")
                early_read_watch_addr = args.early_read_address
                client.insert_read_watch(early_read_watch_addr, args.early_read_size)
            client.cont()
            early_hits = []
            early_deadline = time.monotonic() + 12.0
            while time.monotonic() < early_deadline:
                try:
                    reply = client.wait_stop(
                        timeout=max(0.05, early_deadline - time.monotonic()))
                except (socket.timeout, TimeoutError):
                    break
                if not reply.startswith("S"):
                    break
                regs = client.read_regs()
                early_hits.append({"pc": regs[16], "reply": reply})
                client.step()
                client.cont()
            client.interrupt()
            if early_watch_addr is not None:
                client.remove_read_watch(early_watch_addr, 4)
            if early_write_watch_addr is not None:
                client.remove_write_watch(early_write_watch_addr, 4)
            early_watch_addr = None
            early_write_watch_addr = None
            if early_read_watch_addr is not None:
                client.remove_read_watch(early_read_watch_addr, args.early_read_size)
                print("early_read_hits=" + ",".join(
                    f"0x{item['pc']:08X}" for item in early_hits), flush=True)
                early_read_watch_addr = None
            if args.early_pointer:
                print("early_pointer_hits=" + ",".join(
                    f"0x{item['pc']:08X}" for item in early_hits), flush=True)
        refill_all(client)
        if args.section == 20:
            prefix = section.data[:16]
            copies = find_ram_copies(client, prefix)
            print("sec20_prefix_copies=" + ",".join(
                f"0x{address:08X}" for address in copies), flush=True)
            if not copies:
                print("sec20 no encontrada en el espacio RAM escaneado", flush=True)
                return
            live_base = copies[0] + entry_offset
            sec20_base = copies[0]
        else:
            sections = locate_sections(client, args.uni, BASE)
            live_base = sections[args.section][0] + entry_offset
        file_bytes = section.data[entry_offset:entry_offset + 6]
        ram_bytes = client.read_mem(live_base, 6)
        if args.section == 20 and args.dump:
            dump_len = min(len(section.data), 0x120)
            ram_dump = client.read_mem(sec20_base, dump_len)
            print(f"sec20_ram_dump_len={dump_len} data={ram_dump.hex()}", flush=True)
            matches = []
            for offset in range(0, len(section.data) - 5, 2):
                needle = section.data[offset:offset + 6]
                if ram_dump.find(needle) >= 0:
                    matches.append(f"0x{offset:X}")
            print("sec20_file_6byte_matches=" + ",".join(matches), flush=True)
            refs = find_ram_pointer_refs(client, sec20_base)
            print("sec20_pointer_refs=" + ",".join(
                f"0x{address:08X}" for address in refs[:128]), flush=True)
            for address in refs[:8]:
                context = client.read_mem(address - 0x20, 0x60)
                print(f"sec20_pointer_context=0x{address:08X}"
                      f" base=0x{address - 0x20:08X} data={context.hex()}",
                      flush=True)
            print("aux_pointer_table=0x%08X" % AUX_POINTER_TABLE, flush=True)
            for index in range(9):
                slot_addr = AUX_POINTER_TABLE + index * 4
                raw = client.read_mem(slot_addr, 4)
                pointer = struct.unpack_from("<I", raw)[0]
                matches = []
                if pointer:
                    live_prefix = client.read_mem(pointer, 16)
                    for section_id, candidate in sorted(uni.sections.items()):
                        if candidate.data[:16] == live_prefix:
                            matches.append(str(section_id))
                print(f"aux_slot={index} address=0x{slot_addr:08X}"
                      f" pointer=0x{pointer:08X} prefix_sections={','.join(matches)}",
                      flush=True)
        print(f"sec{args.section}=0x{live_base:08X} entry={args.entry} "
              f"file={file_bytes.hex(' ')} ram={ram_bytes.hex(' ')}", flush=True)
        if file_bytes != ram_bytes:
            raise RuntimeError("registro en RAM no coincide con el UNI")
        watch_addr = live_base
        client.insert_read_watch(watch_addr, 4)
        if args.section == 20 and args.watch_pointer:
            pointer_watch_addr = AUX_POINTER_TABLE + 8 * 4
            client.insert_read_watch(pointer_watch_addr, 4)

        def drive() -> None:
            time.sleep(0.35)
            if args.motion == "button":
                pad.send("BTN_NORTH:1")
                time.sleep(0.18)
                pad.send("BTN_NORTH:0")
            elif args.motion == "jump":
                pad.send("HAT:UP")
                time.sleep(0.55)
                pad.send("HAT:NEUTRAL")

        threading.Thread(target=drive, daemon=True).start()
        client.cont()
        deadline = time.monotonic() + args.seconds
        hits = 0
        pcs = []
        while hits < args.hits and time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.05, deadline - time.monotonic()))
            except (socket.timeout, TimeoutError):
                break
            if not reply.startswith("S"):
                print(f"stop inesperado: {reply!r}")
                break
            regs = client.read_regs()
            hits += 1
            pcs.append(regs[16])
            print(f"hit={hits:02d} pc=0x{regs[16]:08X} "
                  f"r0=0x{regs[0]:08X} r4=0x{regs[4]:08X} "
                  f"r5=0x{regs[5]:08X}", flush=True)
            client.step()
            client.cont()
        client.interrupt()
        print("reader_hits=", hits, "pcs=", ", ".join(
            f"0x{pc:08X}" for pc in sorted(set(pcs))), sep="", flush=True)
    finally:
        if watch_addr is not None:
            try:
                client.remove_read_watch(watch_addr, 4)
            except Exception as exc:
                print(f"warning quitando watchpoint: {exc}")
        if pointer_watch_addr is not None:
            try:
                client.remove_read_watch(pointer_watch_addr, 4)
            except Exception as exc:
                print(f"warning quitando pointer watchpoint: {exc}")
        if early_watch_addr is not None:
            try:
                client.remove_read_watch(early_watch_addr, 4)
            except Exception as exc:
                print(f"warning quitando early read watchpoint: {exc}")
        if early_write_watch_addr is not None:
            try:
                client.remove_write_watch(early_write_watch_addr, 4)
            except Exception as exc:
                print(f"warning quitando early write watchpoint: {exc}")
        if early_read_watch_addr is not None:
            try:
                client.remove_read_watch(early_read_watch_addr, args.early_read_size)
            except Exception as exc:
                print(f"warning quitando early read watchpoint: {exc}")
        try:
            client.cont()
        except Exception:
            pass
        pad.close()
        client.close()


if __name__ == "__main__":
    main()
