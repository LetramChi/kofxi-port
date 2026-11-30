#!/usr/bin/env python3
"""Ronda 21: Messidor CANCELADO desde un normal (crouching LP), vs
standalone (184 ya confirmado) - el FAQ dice "unless canceled into",
sugiriendo que pierde la propiedad overhead cuando se cancela. Se prueba
si tambien cambia el actionID.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH"}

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


def cancel_messidor():
    # crouching LP (90 confirmado), inmediatamente cancelado a Messidor (F+LP)
    pad("hat", "DOWN")
    time.sleep(0.15)
    pad("press", BTN["LP"])
    mid = read_action()
    print(f"   justo tras crouching LP: actionID={mid} (esperado 90)", flush=True)
    # cancelar YA a Messidor, sin esperar recovery
    pad("hat", "RIGHT")
    time.sleep(0.05)
    pad("press", BTN["LP"])
    pad("hat", "NEUTRAL")


wait_idle()
cancel_messidor()
seen = []
for i in range(16):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Messidor cancelado desde cr.LP: {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
