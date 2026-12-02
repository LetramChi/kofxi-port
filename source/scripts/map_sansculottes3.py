#!/usr/bin/env python3
"""Ronda 24: Sans-Culottes bien - A,B,C,D EN SECUENCIA (no simultaneo,
que activo un tag/tag-out por error en la ronda 22 y cambio el
personaje activo de P1).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
# A=LP B=LK C=HP D=HK segun el FAQ de sistema
SEQ = ["BTN_NORTH", "BTN_SOUTH", "BTN_WEST", "BTN_EAST"]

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

seen = []
for i in range(20):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Sans-Culottes (A,B,C,D en secuencia): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
