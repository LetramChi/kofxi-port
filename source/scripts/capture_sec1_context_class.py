#!/usr/bin/env python3
"""Capture the Sec1 descriptor context classifier in Flycast.

The classifier is called through a pointer at 0x8C0BB24C and is now named
``uni_descriptor_context_classify`` in Ghidra.  It resolves a descriptor row,
reads a byte at ``record + 0x50 + r6`` and returns a context class (the caller
masks it with 0xF0). This probe stops at both the entry and the single ``rts`` so it
can pair SH-4 arguments with the returned class.

On SH-4, the entry registers are recorded as r4..r7.  Ghidra currently uses
r4..r6 for the descriptor selector, subindex and Sec1 ``word[0]``; r7 is retained
because several computed callers pass a fourth value even though the current
decompilation does not consume it.  No gameplay name is inferred here.

By default it discovers the player objects through the fixed 12-entry table at
0x8C217FD0.  ``--player-base`` remains available as an explicit override.

Requires the patched Flycast GDB server on 127.0.0.1:3263 and a running scene.
Set `KOFXI_GDB_HOST`/`KOFXI_GDB_PORT` to use another endpoint.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


CLASSIFIER = 0x8C0B6388
CLASSIFIER_RTS = 0x8C0B6434
PLAYER_TABLE_PTR = 0x8C217FD0
PLAYER_SLOTS = 12


def parse_int(value: str) -> int:
    return int(value, 0)


def read_u16(client: GdbClient, address: int) -> int:
    return struct.unpack_from("<H", client.read_mem(address, 2))[0]


def read_u32(client: GdbClient, address: int) -> int:
    return struct.unpack_from("<I", client.read_mem(address, 4))[0]


def descriptor_resolution(client: GdbClient, selector: int, subindex: int,
                          record_word0: int) -> dict:
    """Reconstruct the two-level descriptor lookup used by the classifier.

    The first directory is a byte selector table followed by a 0x98-byte
    row directory.  The second level is a u16 offset table in that row.  The
    The caller supplies Sec1 decoded ``word[0]`` in r6; the classifier then
    reads the byte at ``record + 0x50 + r6``. Keep every
    intermediate address in the capture so a runtime dump can be compared
    directly with a concrete loaded UNI block.
    """
    selector_byte = selector & 0xFF
    class_byte = client.read_mem(0x8C35B058 + selector_byte, 1)[0]
    descriptor_base = read_u32(client, 0x8C35B1FC + class_byte * 0x98)
    subindex_byte = subindex & 0xFF
    subtable_offset = read_u16(client, descriptor_base + subindex_byte * 2)
    subtable_base = descriptor_base + subtable_offset
    record_offset = read_u16(client, subtable_base)
    record_base = subtable_base + record_offset
    record_byte_address = record_base + 0x50 + (record_word0 & 0xFFFF)
    record_byte = client.read_mem(record_byte_address, 1)[0]
    return {
        "selector_byte": selector_byte,
        "descriptor_class": class_byte,
        "descriptor_base": descriptor_base,
        "subindex": subindex_byte,
        "subtable_offset": subtable_offset,
        "subtable_base": subtable_base,
        "record_word0": record_word0 & 0xFFFF,
        "record_offset": record_offset,
        "record_base": record_base,
        "record_byte_address": record_byte_address,
        "record_byte": record_byte,
    }


def action_fields(client: GdbClient, args: argparse.Namespace) -> dict:
    if args.player_base is not None:
        bases = [(None, args.player_base)]
    else:
        raw = client.read_mem(args.player_table, PLAYER_SLOTS * 4)
        bases = [(slot, base) for slot, base in enumerate(
            struct.unpack(f"<{PLAYER_SLOTS}I", raw)) if base]
    players = []
    for slot, base in bases:
        try:
            chunk = client.read_mem(base, 0x210)
        except (OSError, RuntimeError):
            continue
        facing = chunk[0x8C]
        anim_data_ptr = struct.unpack_from("<I", chunk, 0x200)[0]
        players.append({
            "slot": slot,
            "base": base,
            "facing": facing,
            "actionID": struct.unpack_from("<H", chunk, args.action_offset)[0],
            "charID": chunk[args.char_offset],
            "actionCategory": chunk[args.category_offset],
            "animDataPtr": anim_data_ptr,
            "active_candidate": facing in (0, 2) and (anim_data_ptr >> 24) == 0x8C,
        })
    if args.player_base is not None:
        return {"player_base": args.player_base, "players": players}
    return {"player_table": args.player_table, "players": players}


def capture(args: argparse.Namespace) -> int:
    client = GdbClient()
    out = open(args.jsonl, "w", encoding="utf-8") if args.jsonl else None
    rows = []
    pending = None
    client.interrupt()
    client.insert_exec_breakpoint(CLASSIFIER)
    client.insert_exec_breakpoint(CLASSIFIER_RTS)
    client.cont()
    try:
        while len(rows) < args.count:
            try:
                reply = client.wait_stop(timeout=args.timeout)
            except TimeoutError:
                print(
                    f"timeout waiting for classifier stop after {args.timeout:g}s; "
                    f"captured={len(rows)}",
                    file=sys.stderr,
                )
                break
            if not reply.startswith("S"):
                print(f"unexpected stop: {reply!r}", file=sys.stderr)
                break
            pc = client.read_pc()
            regs = client.read_regs()
            if pc == CLASSIFIER:
                pending = {
                    "ordinal": len(rows),
                    "entry_pc": pc,
                    "r4_descriptor": regs[4],
                    "r5_subindex": regs[5] & 0xFF,
                    "r6_record_word0": regs[6] & 0xFFFF,
                    "r7_extra_arg": regs[7],
                    "entry_registers_r0_r7": regs[:8],
                }
                try:
                    pending["descriptor_resolution"] = descriptor_resolution(
                        client,
                        pending["r4_descriptor"],
                        pending["r5_subindex"],
                        pending["r6_record_word0"],
                    )
                except (OSError, RuntimeError, struct.error, IndexError) as exc:
                    pending["descriptor_resolution_error"] = str(exc)
                pending.update(action_fields(client, args))
                print(
                    f"[entry {len(rows):03d}] action={pending.get('actionID', '-')!s:>3} "
                    f"desc=0x{pending['r4_descriptor']:08X} "
                    f"sub={pending['r5_subindex']:>3} word0=0x{pending['r6_record_word0']:04X}"
                )
                client.step(timeout=args.timeout)
                client.cont()
                continue
            if pc == CLASSIFIER_RTS:
                if pending is None:
                    print("return without matching entry", file=sys.stderr)
                    client.step(timeout=args.timeout)
                    client.cont()
                    continue
                pending["return_pc"] = pc
                pending["return_r0"] = regs[0]
                pending["context_class"] = regs[0] & 0xFF
                pending["context_class_nibble"] = regs[0] & 0xF0
                pending["return_registers_r0_r7"] = regs[:8]
                rows.append(pending)
                print(
                    f"[return {len(rows)-1:03d}] class=0x{pending['context_class']:02X} "
                    f"nibble=0x{pending['context_class_nibble']:02X}"
                )
                pending = None
                # Step over rts while its logical breakpoint remains installed.
                client.step(timeout=args.timeout)
                client.cont()
                if args.interval:
                    time.sleep(args.interval)
                continue
            print(f"unexpected PC=0x{pc:08X}", file=sys.stderr)
            client.step(timeout=args.timeout)
            client.cont()
    finally:
        client.interrupt()
        for address in (CLASSIFIER, CLASSIFIER_RTS):
            try:
                client.remove_exec_breakpoint(address)
            except Exception as exc:  # best-effort cleanup after emulator teardown
                print(f"warning removing 0x{address:08X}: {exc}", file=sys.stderr)
        try:
            client.cont()
        finally:
            client.close()
        if out:
            for row in rows:
                out.write(json.dumps(row, sort_keys=True) + "\n")
            out.close()
    return len(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--count", type=int, default=80)
    parser.add_argument("--timeout", type=float, default=15.0)
    parser.add_argument("--interval", type=float, default=0.0)
    parser.add_argument("--jsonl", type=Path)
    parser.add_argument("--player-base", type=parse_int,
                        help=f"player base override (default: discover via 0x{PLAYER_TABLE_PTR:08X})")
    parser.add_argument("--player-table", type=parse_int, default=PLAYER_TABLE_PTR)
    parser.add_argument("--action-offset", type=parse_int, default=0xEC)
    parser.add_argument("--char-offset", type=parse_int, default=0xEA)
    parser.add_argument("--category-offset", type=parse_int, default=0x204)
    args = parser.parse_args()
    count = capture(args)
    print(f"captured={count}")


if __name__ == "__main__":
    main()
