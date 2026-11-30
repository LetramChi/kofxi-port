#!/usr/bin/env python3
"""Barrido determinista de los 63 flags del menú de debug de KOF XI.

Ver `docs/research/kofxi_debug_menu.md`. Prueba cada flag de a uno y mide por
programa si produce algún overlay visible, sin tener que mirar 63 capturas.

Por qué determinista, y qué salió mal en el primer intento: la pelea sigue
viva, así que a mitad del barrido la ronda terminó, el juego salió de la
pantalla de pelea y las métricas de los índices 30-62 quedaron medidas sobre
otro fondo — inservibles. La solución es **fijar timer, vida y super en cada
iteración** con las direcciones de `refill.py` (originalmente de
`kofxi_training_lua/kofxi.cht`, ya verificadas contra el juego real): así la
ronda nunca termina y nunca se sale de la pantalla de pelea.

Además opcionalmente fuerza un ataque con el pad virtual antes de capturar,
porque las hitboxes sólo existen durante frames activos de ataque: un visor
de cajas no se puede descartar mirando sólo poses de idle.

Requisitos (ver docs/plans/plan_debugging_runtime.md §8.11):
  1. `virtual_pad_daemon.py P1` y `P2` levantados ANTES de Flycast.
  2. flycast-gdb corriendo con GDB en 3263 y un savestate de pelea cargado.

Usa UNA sola conexión GDB persistente: el servidor sólo soporta una conexión
attached a la vez, y reconectar por acceso ya rompió el emulador una vez.
"""

import argparse
import glob
import os
import struct
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "scripts"))

FLYCAST_DIR = Path("/home/tortita/flycast-debugger")
IMAGE = REPO / "decrypted" / "ax3201p01.fmem1.dec"

# --- menú de debug (docs/research/kofxi_debug_menu.md) ---
IMAGE_BASE = 0x8C00FF00
ENTRIES = 0x8C126DF8
NAMES = 0x8C10FF50
COUNT_ADDR = 0x8C10FF4C
FLAGS = 0x8C35AB38

# Flags que reinician la partida: se saltan para no perder el estado.
SKIP = {"Soft Reset", "Vs Reset"}

# --- "timer infinito" y vida/super, de refill.py / kofxi.cht ---
SDRAM = 0x8C000000
TIMER_ADDRS = [0x131E2C, 0x27CB78, 0x27CB7E]
TIMER_VAL = 99
LIFE_SUPER = [
    (0x27CCA8, 112), (0x27CCAA, 112), (0x27CCC8, 112), (0x27CCCA, 112),
    (0x27CCE8, 112), (0x27CCEA, 112), (0x27CBDC, 224), (0x27CBE0, 224),
    (0x27CEA0, 112), (0x27CEA2, 112), (0x27CEC0, 112), (0x27CEC2, 112),
    (0x27CEE0, 112), (0x27CEE2, 112), (0x27CDD4, 224), (0x27CDD8, 224),
]

# Región de la ventana de Flycast que es el juego (el resto es marco/HUD de KDE)
CROP = (97, 170, 1370, 1140)


def read_menu_table():
    """(indice, grupo, bit, nombre) de cada entrada, leído de la imagen."""
    img = IMAGE.read_bytes()

    def rd32(a):
        return struct.unpack_from("<I", img, a - IMAGE_BASE)[0]

    def rdstr(a):
        o = a - IMAGE_BASE
        return img[o:img.index(b"\0", o)].decode("ascii", "replace").rstrip(": ").strip()

    out = []
    for i in range(rd32(COUNT_ADDR)):
        e = ENTRIES + i * 0x10
        out.append((i, rd32(e), rd32(e + 4), rdstr(NAMES + i * 0x10)))
    return out


def pin_state(client):
    """Fija timer, vida y super. Hay que llamarlo seguido: el juego los baja."""
    for a in TIMER_ADDRS:
        client.write_mem(SDRAM + a, bytes([TIMER_VAL]))
    for a, v in LIFE_SUPER:
        client.write_mem(SDRAM + a, bytes([v]))


def set_flags(client, words):
    client.write_mem(FLAGS, struct.pack("<3I", *words))


def focus():
    env = dict(os.environ, DISPLAY=":0", WAYLAND_DISPLAY="wayland-0",
               XDG_RUNTIME_DIR="/run/user/1000",
               DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/1000/bus")
    subprocess.run([sys.executable, "focus_flycast.py"], cwd=FLYCAST_DIR,
                   env=env, capture_output=True, timeout=60)


def shot(path):
    env = dict(os.environ, DISPLAY=":0", WAYLAND_DISPLAY="wayland-0",
               XDG_RUNTIME_DIR="/run/user/1000",
               DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/1000/bus")
    if os.path.exists(path):
        os.unlink(path)
    subprocess.run(["spectacle", "-a", "-b", "-n", "-o", path], env=env,
                   capture_output=True, timeout=60)
    for _ in range(25):
        if os.path.exists(path) and os.path.getsize(path) > 0:
            return True
        time.sleep(0.3)
    return False


def attack(button="BTN_WEST", hold=0.8):
    """Fuerza un ataque con P1. El hold largo es necesario: el juego corre en
    modo intérprete con el debugger conectado y un tap corto no lo registra
    (docs/plans/plan_debugging_runtime.md §8.11)."""
    for args in (["P1", "down", button], None, ["P1", "up", button]):
        if args is None:
            time.sleep(hold)
            continue
        subprocess.run([sys.executable, "pad.py"] + args, cwd=FLYCAST_DIR,
                       capture_output=True, timeout=30)


def measure(paths):
    """Máximo por métrica sobre varias capturas."""
    import numpy as np
    from PIL import Image
    m = dict(gris=0, mag=0, rojo=0, verde=0, cyan=0, amar=0)
    for p in paths:
        if not (os.path.exists(p) and os.path.getsize(p)):
            continue
        a = np.asarray(Image.open(p).crop(CROP).convert("RGB")).astype(int)
        r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
        m["gris"] = max(m["gris"], int(((abs(r - g) < 12) & (abs(g - b) < 12) &
                                        (r > 110) & (r < 190)).sum()))
        m["mag"] = max(m["mag"], int(((r > 190) & (g < 110) & (b > 190)).sum()))
        m["rojo"] = max(m["rojo"], int(((r > 200) & (g < 70) & (b < 70)).sum()))
        m["verde"] = max(m["verde"], int(((r < 80) & (g > 190) & (b < 80)).sum()))
        m["cyan"] = max(m["cyan"], int(((r < 110) & (g > 190) & (b > 190)).sum()))
        m["amar"] = max(m["amar"], int(((r > 200) & (g > 200) & (b < 90)).sum()))
    return m


def probe(client, tmp, words, shots, do_attack):
    """Fija el estado, pone los flags, captura y mide."""
    client.interrupt()
    pin_state(client)
    set_flags(client, words)
    client.cont()
    time.sleep(0.6)
    if do_attack:
        attack()
    paths = []
    for i in range(shots):
        p = f"{tmp}/sw_{i}.png"
        shot(p)
        paths.append(p)
        time.sleep(0.4)
        # re-fijar entre capturas: el timer baja rápido en modo intérprete
        client.interrupt()
        pin_state(client)
        client.cont()
    return measure(paths)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--shots", type=int, default=3)
    ap.add_argument("--attack", action="store_true",
                    help="fuerza un ataque con P1 antes de capturar")
    ap.add_argument("--only", help="subcadena del nombre del flag a probar")
    ap.add_argument("--tmp", default=os.environ.get("CLAUDE_JOB_DIR", "/tmp") + "/tmp")
    args = ap.parse_args()

    from gdb_client import GdbClient

    os.makedirs(args.tmp, exist_ok=True)
    table = read_menu_table()
    if args.only:
        table = [t for t in table if args.only.lower() in t[3].lower()]

    focus()
    client = GdbClient()
    try:
        base = probe(client, args.tmp, (0, 0, 0), args.shots, args.attack)
        print(f"{'CONTROL (sin flags)':28s} " +
              " ".join(f"{k}={v}" for k, v in base.items()))
        print()
        hits = []
        for i, grp, bit, name in table:
            if name in SKIP:
                print(f"{i:02d} {name:24s} SALTADO (reinicia la partida)")
                continue
            words = [0, 0, 0]
            words[grp] = bit
            m = probe(client, args.tmp, words, args.shots, args.attack)
            # significativo = se aparta del control de forma clara
            delta = {k: m[k] - base[k] for k in m}
            flag = ""
            if any(delta[k] > 400 for k in ("mag", "cyan", "amar")) or \
               delta["gris"] > 8000 or delta["rojo"] > 3000 or delta["verde"] > 3000:
                flag = "  <== CAMBIA ALGO"
                hits.append((i, name, delta))
            print(f"{i:02d} {name:24s} " +
                  " ".join(f"{k}={m[k]:+7d}({delta[k]:+d})" for k in
                           ("gris", "mag", "rojo", "verde", "cyan", "amar")) + flag)
        print()
        # control de validez: si el final no se parece al inicio, el barrido
        # se contaminó igual que el primer intento y hay que descartarlo.
        end = probe(client, args.tmp, (0, 0, 0), args.shots, args.attack)
        print(f"{'CONTROL final':28s} " +
              " ".join(f"{k}={v}" for k, v in end.items()))
        drift = abs(end["verde"] - base["verde"])
        print()
        if drift > 2000:
            print(f"AVISO: el control se movió {drift} en 'verde' (el HUD de la")
            print("pelea). El barrido salió de la pantalla de pelea y NO es")
            print("comparable. Revisar que el pin de timer/vida esté funcionando.")
        else:
            print(f"OK: control estable (deriva de 'verde' = {drift}).")
        print(f"\nflags que cambian algo: {len(hits)}")
        for i, name, d in hits:
            print(f"  {i:02d} {name:24s} " +
                  " ".join(f"{k}{d[k]:+d}" for k in d if d[k]))
    finally:
        try:
            client.cont()
        except Exception:
            pass
        client.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
