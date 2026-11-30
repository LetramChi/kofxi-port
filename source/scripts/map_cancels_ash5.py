#!/usr/bin/env python3
"""Ronda 23c: cancel close-LK -> Messidor SIN pausar el emulador entre
los dos inputs (nada de interrupt()/read_action() entremedio - eso podia
estar perdiendo la ventana de cancel al pausar/reanudar justo en medio).
Solo se lee el resultado al final.
"""
import subprocess, sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all

ASH = 0x8c196d3c
OSW = 0x8c19978c
PAD = "/home/tortita/flycast-debugger/pad.py"
BTN_LK = "BTN_SOUTH"
BTN_LP = "BTN_NORTH"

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


# todo sin pausar el emulador entremedio
pad("press", BTN_LK)
time.sleep(0.05)
pad("hat", "RIGHT")
pad("press", BTN_LP)
pad("hat", "NEUTRAL")

seen = []
for i in range(16):
    seen.append(read_both())
    time.sleep(0.13)
print(f"cancel close-LK -> Messidor (sin pausas entremedio): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
