#!/usr/bin/env python3
import struct
import sys

sys.path.insert(0, "/tmp/claude-1000/-home-tortita-Coding-kofxi-aw-modding/71c0b6a6-10e1-43d0-b33d-455f3dfe9c40/scratchpad")
from gdb_client import GdbClient

ASH_BASE = 0x8C196D3C
OSWALD_BASE = 0x8C19978C
STRUCT_LEN = 0x584


def snapshot(cli, base, label):
    cli.interrupt()
    data = cli.read_mem(base, STRUCT_LEN)
    print(f"--- {label} taken ---")
    return data


def write_pos(cli, base, value):
    cli.interrupt()
    payload = struct.pack("<H", value)
    for off in (0x0, 0xA, 0xE, 0x12, 0x3C):
        cli.write_mem(base + off, payload)


def main():
    cli = GdbClient()
    ash_x = struct.unpack_from("<H", cli.read_mem(ASH_BASE, 2))[0]
    osw_x = struct.unpack_from("<H", cli.read_mem(OSWALD_BASE, 2))[0]
    print(f"Ash X = {ash_x}, Oswald X = {osw_x}")

    baseline = snapshot(cli, ASH_BASE, "Ash baseline (facing right, presumably)")
    cli.cont()

    # teleport Ash well past Oswald's X so he ends up on Oswald's right (forces facing left)
    target = osw_x + 500
    print(f"Teleporting Ash to X={target}")
    write_pos(cli, ASH_BASE, target)
    cli.cont()

    import time
    time.sleep(0.2)

    flipped = snapshot(cli, ASH_BASE, "Ash after teleport (should be facing left)")
    cli.cont()
    cli.close()

    changed = [o for o in range(STRUCT_LEN) if baseline[o] != flipped[o]]
    print(f"\n{len(changed)} bytes differ:")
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
        print(f"  +{start:#05x}-{end:#05x}  before={baseline[start:end+4].hex()}  after={flipped[start:end+4].hex()}")


if __name__ == "__main__":
    main()
