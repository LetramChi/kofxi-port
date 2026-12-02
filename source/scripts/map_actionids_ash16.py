#!/usr/bin/env python3
"""Ronda 16: Pluviose solo (Thermidor ya confirmado en ronda 15: 193,
con una fase de cola en 194 tambien vista). Espera mas paciente a que
Ash vuelva a idle antes de arrancar.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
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


def wait_idle(timeout=8.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a = read_action()
        if a == 0:
            return True
        time.sleep(0.15)
    print(f"  (WARN: no llego a idle, quedo en {a})", flush=True)
    return False


def qcf_step(step_delay=0.28):
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


go_neutral()
wait_idle()
qcf_step()
qcf_step()
pad("press", BTN_LK)
seen = []
for i in range(30):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Pluviose (QCFx2+LK): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
