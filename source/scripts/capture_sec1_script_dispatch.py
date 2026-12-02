#!/usr/bin/env python3
"""Capture the Sec1 -> script interpreter boundary in Flycast.

The breakpoint is placed at ``uni_script_interpret_entry`` (0x8C0BA950),
which is called by ``uni_sec1_event_builder`` after it has selected a context
mode.  On SH-4 the four arguments are in r4..r7:

    r4 = runtime player/object slot
    r5 = script-table cursor/index base
    r6 = selected script entry index (Sec1 record word[1] - 0x23)
    r7 = event context mode (0, 1, or 2)

This does not assign gameplay names to the command.  It records the runtime
boundary needed to correlate a mode and entry with the current action.

Requires the patched Flycast GDB server on 127.0.0.1:3263 and an active fight.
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


INTERPRETER = 0x8C0BA950
DEFAULT_PLAYER = 0x8C196D3C


def parse_int(value: str) -> int:
    return int(value, 0)


def read_u16(client: GdbClient, address: int) -> int:
    return struct.unpack_from("<H", client.read_mem(address, 2))[0]


def capture(args: argparse.Namespace) -> int:
    client = GdbClient()
    out = None
    if args.jsonl:
        out = open(args.jsonl, "w", encoding="utf-8")

    client.interrupt()
    client.insert_exec_breakpoint(INTERPRETER)
    client.cont()
    rows = []
    try:
        for ordinal in range(args.count):
            reply = client.wait_stop(timeout=args.timeout)
            if not reply.startswith("S"):
                print(f"[{ordinal}] unexpected stop: {reply!r}", file=sys.stderr)
                break
            regs = client.read_regs()
            row = {
                "ordinal": ordinal,
                "pc": client.read_pc(),
                "r4_player_slot": regs[4],
                "r5_cursor": regs[5],
                "r6_entry_index": regs[6] & 0xFFFF,
                "r7_mode": regs[7] & 0xFFFF,
                "registers_r0_r7": regs[:8],
            }
            if args.player_base is not None:
                base = args.player_base
                row["player_base"] = base
                row["actionID"] = read_u16(client, base + args.action_offset)
                row["charID"] = client.read_mem(base + args.char_offset, 1)[0]
                row["actionCategory"] = client.read_mem(base + args.category_offset, 1)[0]
            rows.append(row)
            print(
                f"[{ordinal:03d}] action={row.get('actionID', '-')!s:>3} "
                f"char={row.get('charID', '-')!s:>3} "
                f"entry={row['r6_entry_index']:>4} mode={row['r7_mode']:>2} "
                f"slot=0x{row['r4_player_slot']:08X} cursor=0x{row['r5_cursor']:08X}"
            )
            # The logical execution breakpoint stops before the instruction;
            # step once before resuming so the same PC is not hit forever.
            client.step(timeout=args.timeout)
            client.cont()
            if args.interval:
                time.sleep(args.interval)
    finally:
        client.interrupt()
        try:
            client.remove_exec_breakpoint(INTERPRETER)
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
    parser.add_argument("--player-base", type=parse_int, default=DEFAULT_PLAYER)
    parser.add_argument("--action-offset", type=parse_int, default=0xEC)
    parser.add_argument("--char-offset", type=parse_int, default=0xEA)
    parser.add_argument("--category-offset", type=parse_int, default=0x204)
    args = parser.parse_args()
    count = capture(args)
    print(f"captured={count}")


if __name__ == "__main__":
    main()
