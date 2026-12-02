#!/usr/bin/env python3
"""Dump the live receiver-damage tables and selected parameter records.

This is an inventory probe. It does not alter team slots, health, or gameplay;
it only loads a savestate and reads the globals used by the static damage route.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys
import time

sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient

DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
OBJECTS = {"P1": 0x8C196D3C, "P2": 0x8C19978C}
TEAMS = {"P1": 0x8C27CB54, "P2": 0x8C27CD4C}


def u16(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 2], "little")


def u32(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 4], "little")


def hex_dump(client: GdbClient, address: int, length: int) -> dict:
    data = client.read_mem(address, length)
    return {"address": f"0x{address:08X}", "length": length, "hex": data.hex()}


def selected_records(client: GdbClient, selector: int) -> dict:
    """Follow classifier -> 0x98-byte table -> u16 record directory."""
    classifier = client.read_mem(0x8C35B058, 0x100)
    table_class = classifier[selector] if selector < len(classifier) else None
    table_base = 0x8C35B21C + 0x98 * table_class if table_class is not None and table_class != 0xFF else None
    directory = client.read_mem(table_base, 0x98) if table_base is not None else b""
    entry_offset = u16(directory, 0) if len(directory) >= 2 else None
    result = {
        "selector": selector,
        "classifier_address": "0x8C35B058",
        "table_class": table_class,
        "table_base": f"0x{table_base:08X}" if table_base is not None else None,
        "directory_base": f"0x{table_base:08X}" if table_base is not None else None,
        "directory_entry_offset": entry_offset,
        "record_stride": 0x12,
        "records": [],
    }
    if entry_offset is None:
        return result
    base = table_base + entry_offset
    for index in range(4):
        address = base + index * 0x12
        raw = client.read_mem(address, 0x12)
        result["records"].append({
            "index": index,
            "address": f"0x{address:08X}",
            "raw_hex": raw.hex(),
            "fields_u8": list(raw),
            "fields_signed": [value - 256 if value >= 128 else value for value in raw],
        })
    return result


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    args = ap.parse_args()
    children = []
    client = None
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen([sys.executable, str(PAD), side], cwd=DEBUGGER, start_new_session=True))
        config = (
            "config:Debug.GDBEnabled=yes,"
            "config:Debug.GDBWaitForConnection=no,"
            "config:Dreamcast.AutoLoadState=yes,"
            f"config:Dreamcast.SavestateSlot={args.slot}"
        )
        children.append(subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)], cwd=DEBUGGER, start_new_session=True))
        time.sleep(args.settle)
        client = GdbClient()
        client.interrupt()
        objects = {}
        for side, address in OBJECTS.items():
            raw = client.read_mem(address, 0x500)
            objects[side] = {
                "base": f"0x{address:08X}",
                "descriptor_dc": u32(raw, 0xDC),
                "selector_ea": u16(raw, 0xEA),
                "effect_pointer_f8": u32(raw, 0xF8),
                "health_target_4ec": u16(raw, 0x4EC),
                "selected_records": selected_records(client, u16(raw, 0xEA)),
            }
        result = {
            "slot": args.slot,
            "objects": objects,
            "static_globals": {
                "receiver_map_literals": hex_dump(client, 0x8C11151C, 0x20),
                "descriptor_registry": hex_dump(client, 0x8C27CC0C, 0x200),
                "receiver_state_map": hex_dump(client, 0x8C27CBAB, 0x200),
                "parameter_classifier": hex_dump(client, 0x8C35B058, 0x100),
                "parameter_directory_and_records": hex_dump(client, 0x8C35B21C, 0x400),
            },
            "selector_catalog": [selected_records(client, selector) for selector in range(0x30)],
            "confidence": "runtime-memory-dump; field names remain those proven by static consumers",
        }
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(args.out)
        return 0
    finally:
        if client is not None:
            client.close()
        for child in reversed(children):
            if child.poll() is None:
                child.terminate()
        for child in reversed(children):
            try:
                child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=3)


if __name__ == "__main__":
    raise SystemExit(main())
