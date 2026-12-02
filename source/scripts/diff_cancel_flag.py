#!/usr/bin/env python3
"""Ronda 21c: diff completo del struct entre Messidor standalone (F+LP
desde idle) y Messidor cancelado (desde crouching LP) - ambos en
actionID=184 - para encontrar el/los bytes que codifican la diferencia
de propiedad "unless canceled into" que documenta el FAQ.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LP = "BTN_NORTH"

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a


def snapshot():
    client.interrupt()
    d = client.read_mem(ASH, 0x600)
    refill_all(client)
    client.cont()
    return d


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


def wait_for_action(target, timeout=3.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_action() == target:
            return True
        time.sleep(0.05)
    return False


# standalone
wait_idle()
pad("hat", "RIGHT")
time.sleep(0.1)
pad("press", BTN_LP)
pad("hat", "NEUTRAL")
wait_for_action(184)
snap_standalone = snapshot()
go_neutral()

# cancelado desde crouching LP
wait_idle()
pad("hat", "DOWN")
time.sleep(0.15)
pad("press", BTN_LP)
time.sleep(0.2)
pad("hat", "RIGHT")
time.sleep(0.12)
pad("press", BTN_LP)
pad("hat", "NEUTRAL")
wait_for_action(184)
snap_cancel = snapshot()
go_neutral()

print(f"standalone len={len(snap_standalone)} cancel len={len(snap_cancel)}")
diffs = [(off, snap_standalone[off], snap_cancel[off]) for off in range(min(len(snap_standalone), len(snap_cancel))) if snap_standalone[off] != snap_cancel[off]]
print(f"{len(diffs)} bytes distintos:")
for off, sv, cv in diffs:
    print(f"  +{off:#05x}: standalone={sv:#04x} cancelado={cv:#04x}")

client.interrupt()
refill_all(client)
client.cont()
client.close()
