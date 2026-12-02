#!/usr/bin/env python3
"""Ronda 22: Sans-Culottes (LDM, A+B+C+D = LP+LK+HP+HK) - activacion,
duracion, y prueba de Ventose/Nivose SIN cargar durante el estado (el
FAQ dice que se pueden hacer sin charge mientras esta activo).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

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


def all4():
    for b in BTN.values():
        subprocess.run(["python3", PAD, "P1", "down", b], check=True)
    time.sleep(0.1)
    for b in BTN.values():
        subprocess.run(["python3", PAD, "P1", "up", b], check=True)


wait_idle()
all4()
seen = []
for i in range(20):
    seen.append(read_action())
    time.sleep(0.15)
print(f"activacion Sans-Culottes: {seen}", flush=True)
go_neutral()

print("--- Ventose SIN cargar (F+LP directo) ---", flush=True)
pad("hat", "RIGHT")
time.sleep(0.1)
pad("press", BTN["LP"])
pad("hat", "NEUTRAL")
seen2 = []
for i in range(10):
    seen2.append(read_action())
    time.sleep(0.15)
print(f"Ventose sin cargar: {seen2}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
