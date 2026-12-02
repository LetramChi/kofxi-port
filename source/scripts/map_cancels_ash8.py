#!/usr/bin/env python3
"""Ronda 26: cancel close-LK -> Messidor, con el bug de GdbClient()
arreglado (cont() explicito antes de mandar inputs - la conexion nueva
pausa el emulador automaticamente, sino todos los inputs se mandaban con
el juego congelado).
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
client.cont()  # el connect() ya pauso el emulador via agentInterrupt - reanudar antes de mandar inputs
pad = PadSeq("P1")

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


def read_both():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    o = struct.unpack_from("<H", client.read_mem(OSW + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a, o


seen = []
for i in range(20):
    seen.append(read_both())
    time.sleep(0.08)
print(f"cancel close-LK -> Messidor (fix aplicado): {seen}", flush=True)

pad.send("NEUTRAL")
pad.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
