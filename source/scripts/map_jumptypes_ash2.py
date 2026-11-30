#!/usr/bin/env python3
"""Ronda 17b: Fast hop y High Jump (continuacion de map_jumptypes_ash1.py,
que se quedo sin tiempo).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
PAD = "/home/tortita/flycast-debugger/pad.py"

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


def poll(name, fn, n=20, delay=0.12):
    wait_idle()
    fn()
    seen = []
    for i in range(n):
        seen.append(read_action())
        time.sleep(delay)
    print(f"{name:20s}: {seen}", flush=True)
    go_neutral()
    return seen


def fast_hop():
    pad("hat", "DOWNRIGHT")
    time.sleep(0.08)
    pad("hat", "DOWNLEFT")
    time.sleep(0.08)
    pad("hat", "UPRIGHT")
    time.sleep(0.06)
    pad("hat", "NEUTRAL")


def high_jump():
    pad("hat", "DOWNLEFT")
    time.sleep(0.08)
    pad("hat", "DOWNRIGHT")
    time.sleep(0.08)
    pad("hat", "UP")
    time.sleep(0.4)
    pad("hat", "NEUTRAL")


poll("Fast hop", fast_hop)
poll("High Jump", high_jump)

client.interrupt()
refill_all(client)
client.cont()
client.close()
