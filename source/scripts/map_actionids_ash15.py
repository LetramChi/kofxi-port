#!/usr/bin/env python3
"""Ronda 15: supers (Thermidor QCFx2+P, Pluviose QCFx2+K) con recursos
infinitos (refill en cada muestra) para no perder el intento a mitad de
camino por la CPU. Motion mas lenta (0.28s/punto).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "LK": "BTN_SOUTH"}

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


def qcf_step(step_delay=0.28):
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


def try_super(name, btn, n=30, delay=0.15):
    wait_idle()
    qcf_step()
    qcf_step()
    pad("press", btn)
    seen = []
    for i in range(n):
        seen.append(read_action())
        time.sleep(delay)
    print(f"{name:25s}: {seen}", flush=True)
    go_neutral()
    return seen


try_super("Thermidor (QCFx2+LP)", BTN["LP"])
try_super("Pluviose (QCFx2+LK)", BTN["LK"])

client.interrupt()
refill_all(client)
client.cont()
client.close()
