#!/usr/bin/env python3
"""Captura X/Y/actionID a alta frecuencia durante los 4 tipos de salto,
para un personaje dado. Usa pad_seq.py para inputs de baja latencia.
Escribe TSV incrementalmente (flush por tipo de salto).

BUG encontrado y evitado (2026-08-22): llamar refill_all() DENTRO del
loop de lectura (o justo antes de disparar el input del salto, con su
propio interrupt()/cont()) dejaba al personaje "congelado" en un mismo
frame durante toda la captura - Y se quedaba constante en vez de seguir
la parabola. La causa exacta no se investigo a fondo (sospecha: alguna
interaccion entre el cont() de refill_all_now() y el primer input del
pad enviado casi al mismo tiempo), pero el fix simple es: NO tocar
refill_all() para nada durante la ventana de captura de un salto (dura
unos pocos segundos reales, no hace falta para no perder vida/timer).
Solo se llama una vez al principio y al final del script completo.
"""
import sys, time, struct, csv
sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
sys.path.insert(0, "/home/tortita/flycast-debugger")
from gdb_client import GdbClient
from refill import refill_all
from pad_seq import PadSeq

CHAR_BASE = int(sys.argv[1], 16)
PLAYER = sys.argv[2] if len(sys.argv) > 2 else "P1"
OUT_TSV = sys.argv[3] if len(sys.argv) > 3 else "/tmp/jump_physics.tsv"
LABEL = sys.argv[4] if len(sys.argv) > 4 else "char"

client = GdbClient()
client.cont()
pad = PadSeq(PLAYER)
f = open(OUT_TSV, "a")
w = csv.writer(f, delimiter="\t")


def read_state():
    client.interrupt()
    x, y = struct.unpack_from("<HH", client.read_mem(CHAR_BASE, 4))
    action = struct.unpack_from("<H", client.read_mem(CHAR_BASE + 0xEC, 2))[0]
    client.cont()
    return time.time(), x, y, action


def wait_idle(timeout=8.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if read_state()[3] == 0:
            return True
        time.sleep(0.1)
    return False


def capture(name, fn, n=80, delay=0.08):
    wait_idle()
    t_start = time.time()
    fn()
    n_written = 0
    for i in range(n):
        t, x, y, action = read_state()
        w.writerow([LABEL, name, f"{t - t_start:.4f}", x, y, action])
        n_written += 1
        time.sleep(delay)
    f.flush()
    pad.send("NEUTRAL")
    time.sleep(0.3)
    print(f"  {name}: {n_written} filas escritas", flush=True)


def hop():
    pad.send("HAT:UP")
    time.sleep(0.16)
    pad.send("HAT:NEUTRAL")


def normal_jump():
    pad.send("HAT:UP")
    time.sleep(0.5)
    pad.send("HAT:NEUTRAL")


def fast_hop():
    pad.send("HAT:DOWNRIGHT")
    time.sleep(0.08)
    pad.send("HAT:DOWNLEFT")
    time.sleep(0.08)
    pad.send("HAT:UPRIGHT")
    time.sleep(0.06)
    pad.send("HAT:NEUTRAL")


def high_jump():
    pad.send("HAT:DOWNLEFT")
    time.sleep(0.08)
    pad.send("HAT:DOWNRIGHT")
    time.sleep(0.08)
    pad.send("HAT:UP")
    time.sleep(0.4)
    pad.send("HAT:NEUTRAL")


capture("Hop", hop)
capture("NormalJump", normal_jump)
capture("FastHop", fast_hop)
capture("HighJump", high_jump)

f.close()
pad.close()
client.interrupt()
refill_all(client)
client.cont()
client.close()
