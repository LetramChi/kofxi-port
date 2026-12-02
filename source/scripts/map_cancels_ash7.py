#!/usr/bin/env python3
"""Ronda 25: cancel close-LK -> Messidor usando pad_seq.py (una sola
conexion de socket persistente para toda la secuencia, sin el overhead
de arrancar un proceso pad.py nuevo por comando) - para tener timing
realmente ajustado en la ventana de cancel.
"""
import sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all
from pad_seq import PadSeq

ASH = 0x8c196d3c
OSW = 0x8c19978c

client = GdbClient()
pad = PadSeq("P1")


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


# LK (BTN_SOUTH) tap, luego cancel a Messidor (RIGHT + LP/BTN_NORTH)
# con delays cortos y controlados dentro de la MISMA conexion
pad.send("BTN_SOUTH:1")
pad.sleep(0.05)
pad.send("BTN_SOUTH:0")
pad.sleep(0.03)
pad.send("HAT:RIGHT")
pad.sleep(0.02)
pad.send("BTN_NORTH:1")
pad.sleep(0.05)
pad.send("BTN_NORTH:0")
pad.send("HAT:NEUTRAL")

seen = []
for i in range(20):
    seen.append(read_both())
    time.sleep(0.08)
print(f"cancel close-LK -> Messidor (pad_seq, baja latencia): {seen}", flush=True)

pad.send("NEUTRAL")
pad.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
