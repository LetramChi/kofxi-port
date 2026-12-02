#!/usr/bin/env python3
"""Ronda 23: Standing close LK (cerca de verdad, ~45 unidades) solo,
para ver si difiere del "far" ya mapeado (92), y despues cancelado a
Messidor (F+LP) - el FAQ dice que Messidor pierde el overhead cuando se
cancela y debería dar un combo de 2 hits.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LK = "BTN_SOUTH"
BTN_LP = "BTN_NORTH"

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_both_idle(timeout=6.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a, o = read_both()
        if a == 0 and o == 0:
            return True
        time.sleep(0.15)
    return False


# 1. standing close LK solo
wait_both_idle()
pad("press", BTN_LK)
seen1 = []
for i in range(8):
    seen1.append(read_both())
    time.sleep(0.12)
print(f"Standing close LK solo: {seen1}", flush=True)
go_neutral()

# 2. standing close LK cancelado a Messidor
wait_both_idle()
pad("press", BTN_LK)
mid = read_both()
print(f"   justo tras cr LK: {mid}", flush=True)
pad("hat", "RIGHT")
time.sleep(0.1)
pad("press", BTN_LP)
pad("hat", "NEUTRAL")
seen2 = []
for i in range(14):
    seen2.append(read_both())
    time.sleep(0.15)
print(f"Standing close LK -> cancel Messidor: {seen2}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
