#!/usr/bin/env python3
"""Ronda 21b: retry del cancel de Messidor desde crouching LP, con un
pequeno delay (0.15s) antes de cancelar en vez de intentarlo instantaneo
(la ronda 21 probablemente cancelo demasiado pronto, antes de la ventana
de cancel real de crouching LP).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LP = "BTN_NORTH"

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
pad("hat", "DOWN")
time.sleep(0.15)
pad("press", BTN_LP)
seen_pre = []
for i in range(4):
    seen_pre.append(read_action())
    time.sleep(0.1)
print(f"tras crouching LP: {seen_pre}", flush=True)
pad("hat", "RIGHT")
time.sleep(0.12)
pad("press", BTN_LP)
pad("hat", "NEUTRAL")
seen = []
for i in range(16):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Messidor cancelado desde cr.LP (retry): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
