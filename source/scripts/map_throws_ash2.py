#!/usr/bin/env python3
"""Ronda 19b: Brumaire retry, mas cerca (35 unidades) y boton sostenido
un poco mas (150ms en vez de press de 80ms).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"HP": "BTN_WEST", "HK": "BTN_EAST"}

client = GdbClient()


def pad(*args):
    subprocess.run(["python3", PAD, "P1"] + list(args), check=True)


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


def go_neutral():
    pad("neutral")
    pad("hat", "NEUTRAL")
    time.sleep(0.4)


def wait_both_idle(timeout=6.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a, o = read_both()
        if a == 0 and o == 0:
            return True
        time.sleep(0.15)
    return False


def poll(name, fn, n=14, delay=0.15):
    wait_both_idle()
    fn()
    seen = []
    for i in range(n):
        seen.append(read_both())
        time.sleep(delay)
    print(f"{name:25s}: {seen}", flush=True)
    go_neutral()
    return seen


def brumaire(btn):
    pad("hat", "RIGHT")
    time.sleep(0.1)
    pad("down", btn)
    time.sleep(0.15)
    pad("up", btn)
    pad("hat", "NEUTRAL")


poll("Brumaire fwd+HK", lambda: brumaire(BTN["HK"]))

client.interrupt()
refill_all(client)
client.cont()
client.close()
