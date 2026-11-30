#!/usr/bin/env python3
"""Ronda 28: Ventose HP (carga B->F+HP, 2.5s+) - completa el bloque de
especiales que ya tiene LP=188 confirmado.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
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
pad("hat", "LEFT")
time.sleep(3.0)
pad("hat", "RIGHT")
time.sleep(0.03)
pad("press", BTN_HP)
pad("hat", "NEUTRAL")
seen = []
for i in range(24):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Ventose HP (charge 3.0s): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
