#!/usr/bin/env python3
"""Ronda 24b: Sans-Culottes activado bien (A,B,C,D secuencia), e
inmediatamente Nivose SIN cargar mientras el buff (195) esta activo.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
SEQ = ["BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"]
BTN_LK = "BTN_SOUTH"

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
for b in SEQ:
    pad("press", b)
    time.sleep(0.05)

# esperar a ver 195 (el estado con el buff activo)
for i in range(8):
    a = read_action()
    if a == 195:
        print(f"  detectado 195 en el poll {i}", flush=True)
        break
    time.sleep(0.15)

# Nivose sin cargar (solo U+LK, sin D antes)
pad("hat", "UP")
time.sleep(0.05)
pad("press", BTN_LK)
pad("hat", "NEUTRAL")

seen = []
for i in range(16):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Nivose sin cargar durante Sans-Culottes: {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
