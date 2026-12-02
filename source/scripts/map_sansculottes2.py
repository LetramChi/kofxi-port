#!/usr/bin/env python3
"""Ronda 22b: Nivose SIN cargar (o con carga minima) durante
Sans-Culottes - input mas limpio que Ventose porque no compite con
ningun command-normal (Messidor sí compite con Ventose por F+LP).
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


print(f"estado actual: {read_action()} (esperado 87=Sans-Culottes idle)", flush=True)

# Nivose LK con carga casi nula (0.1s) - deberia fallar SIN el buff,
# aqui probamos si el buff lo deja pasar igual
pad("hat", "DOWN")
time.sleep(0.1)
pad("down", BTN_LK)
pad("hat", "UP")
time.sleep(0.1)
pad("up", BTN_LK)
pad("hat", "NEUTRAL")
seen = []
for i in range(14):
    seen.append(read_action())
    time.sleep(0.15)
print(f"Nivose LK (carga 0.1s, durante Sans-Culottes): {seen}", flush=True)
go_neutral()

client.interrupt()
refill_all(client)
client.cont()
client.close()
