#!/usr/bin/env python3
"""Ronda 8: Nivose LK, con hat UP seguido del boton casi instantaneo (sin
sleep entremedio, un solo subprocess.run detras del otro) y carga de 4s.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LK": "BTN_SOUTH"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH_BASE + 0xEC, 2))[0]
    client.cont()
    return a


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=5.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a = read_action()
        if a == 0:
            return True
        time.sleep(0.15)
    return False


wait_idle()
pad("hat", "DOWN")
time.sleep(4.0)
pad("hat", "UP")
pad("down", BTN["LK"])
time.sleep(0.1)
pad("up", BTN["LK"])
time.sleep(0.15)
a = read_action()
print(f"Nivose LK v4 (UP+LK sin sleep, 4s charge) actionID={a}", flush=True)
go_neutral()

client.cont()
client.close()
