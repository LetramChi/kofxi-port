#!/usr/bin/env python3
"""Ronda 30: Tag Out (AC = LP+HP simultaneo, en el suelo/idle). Trackea
actionID de Ash y, despues, escanea playerTablePtr para ver quien quedo
activo.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LP = "BTN_NORTH"
BTN_HP = "BTN_WEST"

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


def wait_idle(timeout=6.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_action() == 0:
            return True
        time.sleep(0.15)
    return False


wait_idle()
pad("down", BTN_LP)
pad("down", BTN_HP)
time.sleep(0.08)
pad("up", BTN_LP)
pad("up", BTN_HP)
seen = []
for i in range(16):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Tag Out (A+C): {seen}", flush=True)
go_neutral()

# escanear playerTablePtr para ver quien quedo activo
client.interrupt()
d = client.read_mem(0x8C217FD0, 12 * 4)
ptrs = struct.unpack("<12I", d)
for i, p in enumerate(ptrs):
    if p == 0:
        continue
    facing = client.read_mem(p + 0x8C, 1)[0]
    action = struct.unpack_from("<H", client.read_mem(p + 0xEC, 2))[0]
    print(f"slot{i} base={p:#x} facing={facing:#x} action={action}", flush=True)
refill_all(client)
client.cont()
client.close()
