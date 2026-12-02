#!/usr/bin/env python3
"""Capture writes that populate the runtime table selected by the Sec3 path.

Ghidra shows ``0x8C0BCEE8`` selecting pointers from the directory at
``0x8C35B21C`` using the byte remap at ``0x8C35B058`` and a stride of
``0x98``. This probe watches selected directory entries and records the PC,
registers, written pointer and selector bytes that map to that class.

It is evidence for or against the initialization link; it does not call the
runtime table a Sec3 copy automatically.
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

SELECTOR_TABLE = 0x8C35B058
PARAMETER_DIRECTORY = 0x8C35B21C
ROW_STRIDE = 0x98


def parse_int(value: str) -> int:
    return int(value, 0)


def unique_classes(selector_bytes: bytes) -> list[int]:
    result = []
    for value in selector_bytes:
        if value != 0xFF and value not in result:
            result.append(value)
    return result


def selector_indices(selector_bytes: bytes, class_value: int) -> list[int]:
    return [index for index, value in enumerate(selector_bytes)
            if value == class_value]


def read_u32(client: GdbClient, address: int) -> int:
    return struct.unpack_from("<I", client.read_mem(address, 4))[0]


def snapshot_values(client: GdbClient,
                    watches: list[tuple[int, int]]) -> dict[str, int]:
    return {str(class_value): read_u32(client, address)
            for class_value, address in watches}


def capture(args: argparse.Namespace) -> int:
    client = GdbClient()
    rows = []
    watches = []
    previous_snapshot = {}
    client.interrupt()
    try:
        selector_bytes = client.read_mem(args.selector_table, 0x100)
        classes = (list(args.classes) if args.classes else
                   unique_classes(selector_bytes)[:args.max_classes])
        if not classes:
            raise RuntimeError("la tabla de remapeo no contiene clases válidas")
        for class_value in classes:
            address = args.directory + class_value * args.stride
            client.insert_write_watch(address, 4)
            watches.append((class_value, address))
        print("watchpoints:", ", ".join(
            f"class={class_value} @0x{address:08X}"
            for class_value, address in watches), flush=True)
        previous_snapshot = snapshot_values(client, watches)
        client.cont()
        while len(rows) < args.count:
            try:
                reply = client.wait_stop(timeout=args.timeout)
            except TimeoutError:
                print(f"timeout after {args.timeout:g}s; captured={len(rows)}",
                      file=sys.stderr)
                break
            if not reply.startswith("S"):
                print(f"unexpected stop: {reply!r}", file=sys.stderr)
                break
            pc = client.read_pc()
            regs = client.read_regs()
            snapshot = snapshot_values(client, watches)
            changed = [int(key) for key, value in snapshot.items()
                       if previous_snapshot.get(key) != value]
            previous_snapshot = snapshot
            nonzero = [class_value for class_value in changed
                       if snapshot[str(class_value)] != 0]
            event = {
                "ordinal": len(rows),
                "pc_after_write": pc,
                "registers_r0_r7": regs[:8],
                "changed_classes": changed,
                "nonzero_classes": nonzero,
                "directory_values": snapshot,
                "selector_indices": {
                    str(class_value): selector_indices(selector_bytes, class_value)
                    for class_value in changed
                },
            }
            if not args.nonzero_only or nonzero:
                event["ordinal"] = len(rows)
                rows.append(event)
                print(json.dumps(event, sort_keys=True), flush=True)
            else:
                print(json.dumps({"ignored_zero_event": event}, sort_keys=True),
                      flush=True)
            # The patched SH-4 watchpoint reports the instruction that caused
            # the stop. Remove watches while stepping over it, otherwise the
            # same write is reported forever.
            for _, address in watches:
                client.remove_write_watch(address, 4)
            client.step(timeout=args.timeout)
            for _, address in watches:
                client.insert_write_watch(address, 4)
            client.cont()
            if args.interval:
                time.sleep(args.interval)
    finally:
        client.interrupt()
        for _, address in watches:
            try:
                client.remove_write_watch(address, 4)
            except Exception as exc:
                print(f"warning removing watch 0x{address:08X}: {exc}",
                      file=sys.stderr)
        try:
            client.cont()
        finally:
            client.close()
        if args.jsonl:
            args.jsonl.write_text("".join(
                json.dumps(row, sort_keys=True) + "\n" for row in rows),
                encoding="utf-8")
    return len(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--count", type=int, default=32)
    parser.add_argument("--timeout", type=float, default=15.0)
    parser.add_argument("--interval", type=float, default=0.0)
    parser.add_argument("--jsonl", type=Path)
    parser.add_argument("--classes", type=parse_int, nargs="*",
                        help="clases concretas; por defecto usa el remapeo RAM")
    parser.add_argument("--max-classes", type=int, default=4)
    parser.add_argument("--nonzero-only", action="store_true",
                        help="no guardar eventos que sólo limpian a cero")
    parser.add_argument("--selector-table", type=parse_int, default=SELECTOR_TABLE)
    parser.add_argument("--directory", type=parse_int, default=PARAMETER_DIRECTORY)
    parser.add_argument("--stride", type=parse_int, default=ROW_STRIDE)
    args = parser.parse_args()
    print(f"captured={capture(args)}")


if __name__ == "__main__":
    main()
