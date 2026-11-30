#!/usr/bin/env python3
"""Ronda 10: supers con polling continuo (no un solo read post-input) para
no perderse la animacion si el startup es mas largo que 0.2s.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH_BASE + 0xEC, 2))[0]
    client.cont()
    return a


def read_super():
    client.interrupt()
    v = client.read_mem(0x8C27CBDC, 1)[0]
    client.cont()
    return v


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_idle(timeout=5.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_action() == 0:
            return True
        time.sleep(0.15)
    return False


def qcf_step(step_delay=0.12):
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


def poll_after(name, fn, n=25, delay=0.15):
    wait_idle()
    s0 = read_super()
    fn()
    seen = []
    for i in range(n):
        a = read_action()
        seen.append(a)
        time.sleep(delay)
    s1 = read_super()
    nonzero = [a for a in seen if a != 0]
    print(f"{name:30s} super {s0}->{s1}  actionIDs vistos: {seen}", flush=True)
    go_neutral()
    return seen


poll_after("Thermidor (QCFx2+LP)", lambda: (qcf_step(), qcf_step(), pad("press", BTN["LP"])))
poll_after("Pluviose (QCFx2+LK)", lambda: (qcf_step(), qcf_step(), pad("press", BTN["LK"])))

client.cont()
client.close()
