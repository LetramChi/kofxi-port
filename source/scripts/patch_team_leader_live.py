#!/usr/bin/env python3
"""Patch team.leader while a match is running.

Modes:
  none   write 0xff (invalid/no leader candidate)
  follow copy team.point (+3) into team.leader (+1), effectively making the
         currently active character the leader after every polling interval.
"""
import argparse
import struct
import time
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from gdb_client import GdbClient

P1_TEAM = 0x8C27CBA4
P2_TEAM = 0x8C27CD9C

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=("none", "follow"))
    ap.add_argument("--seconds", type=float, default=20.0)
    ap.add_argument("--interval", type=float, default=0.25)
    args = ap.parse_args()
    c = GdbClient()
    deadline = time.monotonic() + args.seconds
    try:
        while time.monotonic() < deadline:
            c.interrupt()
            vals = []
            for base in (P1_TEAM, P2_TEAM):
                point = c.read_mem(base + 3, 1)[0]
                leader = point if args.mode == "follow" else 0xFF
                c.write_mem(base + 1, bytes([leader]))
                vals.append((point, leader))
            print("P1 point/leader=%02x/%02x P2 point/leader=%02x/%02x" %
                  (vals[0][0], vals[0][1], vals[1][0], vals[1][1]), flush=True)
            c.cont()
            time.sleep(args.interval)
    finally:
        try:
            c.close()
        except Exception:
            pass

if __name__ == "__main__":
    main()
