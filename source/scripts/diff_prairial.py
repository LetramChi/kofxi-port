#!/usr/bin/env python3
import subprocess
import sys
import time

sys.path.insert(0, "/tmp/claude-1000/-home-tortita-Coding-kofxi-aw-modding/71c0b6a6-10e1-43d0-b33d-455f3dfe9c40/scratchpad")
from gdb_client import GdbClient

ASH_BASE = 0x8C196D3C
STRUCT_LEN = 0x584


def pad(player, *args):
    subprocess.run(["python3", "/home/tortita/flycast-debugger/pad.py", player, *args], check=True)


def snapshot(cli, label):
    cli.interrupt()
    data = cli.read_mem(ASH_BASE, STRUCT_LEN)
    print(f"--- snapshot {label} taken ---")
    return data


def main():
    cli = GdbClient()
    snap0 = snapshot(cli, "baseline (idle)")
    cli.cont()

    import os
    move = os.environ.get("MOVE", "prairial")
    if move == "prairial":
        # Prairial = Back + LK. LK = A = BTN_SOUTH. Back for P1 = LEFT.
        pad("P1", "hat", "LEFT")
        time.sleep(0.05)
        pad("P1", "down", "BTN_SOUTH")
        time.sleep(0.08)
        pad("P1", "up", "BTN_SOUTH")
    elif move == "lp":
        pad("P1", "press", "BTN_NORTH")  # standing LP, no movement expected

    time.sleep(0.15)
    snap1 = snapshot(cli, "mid1 (+150ms)")
    cli.cont()

    time.sleep(0.15)
    snap2 = snapshot(cli, "mid2 (+300ms)")
    cli.cont()

    time.sleep(0.15)
    snap3 = snapshot(cli, "mid3 (+450ms)")
    cli.cont()

    pad("P1", "hat", "NEUTRAL")
    time.sleep(0.3)
    snap4 = snapshot(cli, "end/recovery (+750ms)")
    cli.cont()

    cli.close()

    snaps = [("base", snap0), ("mid1", snap1), ("mid2", snap2), ("mid3", snap3), ("end", snap4)]

    # Find bytes that differ across the sequence (any pair)
    changed_offsets = set()
    for i in range(1, len(snaps)):
        a = snaps[i - 1][1]
        b = snaps[i][1]
        for off in range(STRUCT_LEN):
            if a[off] != b[off]:
                changed_offsets.add(off)

    print(f"\n{len(changed_offsets)} bytes changed across the sequence. Grouping into runs:")
    changed = sorted(changed_offsets)
    runs = []
    cur = [changed[0], changed[0]] if changed else None
    for o in changed[1:]:
        if o <= cur[1] + 3:
            cur[1] = o
        else:
            runs.append(tuple(cur))
            cur = [o, o]
    if cur:
        runs.append(tuple(cur))

    for start, end in runs:
        print(f"\n=== offset {start:#05x}-{end:#05x} ===")
        for label, data in snaps:
            chunk = data[start:end + 4]
            print(f"  {label:5s}: {chunk.hex()}")


if __name__ == "__main__":
    main()
