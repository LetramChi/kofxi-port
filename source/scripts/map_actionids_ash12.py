#!/usr/bin/env python3
"""Ronda 12: command grab (Vendemiaire, HCF+HP cerca) y overhead
(Messidor, F+LP) conectando de verdad sobre Oswald - trackea actionID de
AMBOS para ver el resultado del hit, no solo el de Ash. Refill periodico
de vida/timer/super (con la CPU jugando, sin esto se puede perder el
intento a mitad de camino).
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN = {"LP": "BTN_NORTH", "HP": "BTN_WEST", "LK": "BTN_SOUTH", "HK": "BTN_EAST"}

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


def wait_idle(timeout=5.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        a, o = read_both()
        if a == 0:
            return True
        time.sleep(0.15)
    return False


def poll_after(name, fn, n=20, delay=0.15):
    wait_idle()
    fn()
    seen = []
    for i in range(n):
        seen.append(read_both())
        time.sleep(delay)
    print(f"{name:30s} (Ash,Osw) por muestra: {seen}", flush=True)
    go_neutral()
    return seen


def hcf_step(step_delay=0.25):
    # Half-Circle Forward, con Ash mirando a la derecha: back->down->fwd
    pad("hat", "LEFT")
    time.sleep(step_delay)
    pad("hat", "DOWNLEFT")
    time.sleep(step_delay)
    pad("hat", "DOWN")
    time.sleep(step_delay)
    pad("hat", "DOWNRIGHT")
    time.sleep(step_delay)
    pad("hat", "RIGHT")
    time.sleep(step_delay)


poll_after("Vendemiaire (HCF+HP)", lambda: (hcf_step(), pad("press", BTN["HP"])))
poll_after("Messidor (F+LP) cerca", lambda: (pad("hat", "RIGHT"), time.sleep(0.15), pad("press", BTN["LP"])))

client.interrupt()
refill_all(client)
client.cont()
client.close()
