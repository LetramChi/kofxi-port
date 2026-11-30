#!/usr/bin/env python3
"""Ronda 31: Quick Shift (AC/BD mientras se esta atacando) - uso
pad_seq.py para timing ajustado, disparando AC durante la animacion de
un normal (Standing HP=95, animacion mas larga que LP/LK, deberia dar
mas margen para pescar la ventana activa).
"""
import sys, time, struct
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all
from pad_seq import PadSeq

ASH = 0x8c196d3c

client = GdbClient()
client.cont()
pad = PadSeq("P1")


def read_action():
    client.interrupt()
    a = struct.unpack_from("<H", client.read_mem(ASH + 0xEC, 2))[0]
    refill_all(client)
    client.cont()
    return a


# Standing HP, y a mitad de su animacion (segun otras movidas, ronda de
# frames activos suele estar unos cientos de ms adentro) disparar A+C
pad.send("BTN_WEST:1")
pad.sleep(0.06)
pad.send("BTN_WEST:0")
pad.sleep(0.3)
pad.send("BTN_NORTH:1")
pad.send("BTN_WEST:1")
pad.sleep(0.08)
pad.send("BTN_NORTH:0")
pad.send("BTN_WEST:0")

seen = []
for i in range(20):
    seen.append(read_action())
    time.sleep(0.12)
print(f"Quick Shift (AC durante Standing HP): {seen}", flush=True)

pad.send("NEUTRAL")
pad.close()

client.interrupt()
refill_all(client)
client.cont()
client.close()
