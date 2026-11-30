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
    posA = snapshot(cli, "idle @ posA (before walking)")
    cli.cont()

    # walk right (forward for P1) for ~1.2s of real time
    pad("P1", "hat", "RIGHT")
    time.sleep(1.2)
    pad("P1", "hat", "NEUTRAL")
    time.sleep(0.4)  # let it settle to idle

    posB = snapshot(cli, "idle @ posB (after walking right)")
    cli.cont()
    cli.close()

    changed = [o for o in range(STRUCT_LEN) if posA[o] != posB[o]]
    print(f"\n{len(changed)} bytes differ between the two idle positions:")
    runs = []
    if changed:
        cur = [changed[0], changed[0]]
        for o in changed[1:]:
            if o <= cur[1] + 3:
                cur[1] = o
            else:
                runs.append(tuple(cur))
                cur = [o, o]
        runs.append(tuple(cur))
    for start, end in runs:
        print(f"  +{start:#05x}-{end:#05x}  posA={posA[start:end+4].hex()}  posB={posB[start:end+4].hex()}")


if __name__ == "__main__":
    main()
