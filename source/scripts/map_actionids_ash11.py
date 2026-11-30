#!/usr/bin/env python3
"""Ronda 11: Thermidor con motion mas lenta (0.3s por punto) - la falla
de la ronda 10 sugiere que el motion QCFx2 rapido no se registra
consistente con el emulador corriendo en interprete.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient

ASH_BASE = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH"}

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


def qcf_step(step_delay=0.3):
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


wait_idle()
s0 = read_super()
qcf_step()
qcf_step()
pad("press", BTN["LP"])
seen = []
for i in range(30):
    a = read_action()
    seen.append(a)
    time.sleep(0.15)
s1 = read_super()
print(f"Thermidor slow motion: super {s0}->{s1}  actionIDs: {seen}", flush=True)
go_neutral()

client.cont()
client.close()
