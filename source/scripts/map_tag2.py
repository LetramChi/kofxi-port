#!/usr/bin/env python3
"""Ronda 30b: Tag Out con B+D (LK+HK) - la otra mitad del par AC/BD."""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LK = "BTN_SOUTH"
BTN_HK = "BTN_EAST"

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


wait_t0 = time.time()
while time.time() - wait_t0 < 6.0 and read_action() != 0:
    time.sleep(0.15)

pad("down", BTN_LK)
pad("down", BTN_HK)
time.sleep(0.08)
pad("up", BTN_LK)
pad("up", BTN_HK)
seen = []
for i in range(16):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Tag Out (B+D): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
