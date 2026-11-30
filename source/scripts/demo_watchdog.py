#!/usr/bin/env python3
"""Watchdog de attract/demo: detecta cuando KOF XI cae en la pantalla de
attract/game-over (todos los slots de playerTablePtr en facing=0, actionID=0,
posX=0 - ver docs/plans/plan_debugging_runtime.md SS10.5) y dispara un soft-reset
por GDB (monitor soft-reset -> emu.requestReset()) para volver a un estado
conocido sin matar el proceso de flycast-gdb ni la conexion GDB.

Requiere el binario reconstruido con el parche de soft-reset
(2026-08-26, core/debug/gdb_server.cpp en /home/tortita/Coding/flycast) y
copiado a /home/tortita/flycast-debugger/flycast-gdb.

Uso:
    python3 scripts/demo_watchdog.py                  # corre indefinidamente
    python3 scripts/demo_watchdog.py --dry-run         # solo loguea, no resetea
    python3 scripts/demo_watchdog.py --once            # una sola lectura y sale
"""
from __future__ import annotations

import argparse
import struct
import sys
import time

sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/scripts")
from gdb_client import GdbClient  # noqa: E402

PLAYER_TABLE_PTR = 0x8C217FD0
NUM_SLOTS = 12


def log(msg: str) -> None:
    print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)


def read_slots(client: GdbClient) -> list[dict]:
    raw = client.read_mem(PLAYER_TABLE_PTR, NUM_SLOTS * 4)
    ptrs = struct.unpack(f"<{NUM_SLOTS}I", raw)
    slots = []
    for i, base in enumerate(ptrs):
        if base == 0:
            continue
        chunk = client.read_mem(base, 0x300)
        facing = chunk[0x8C]
        action_id = struct.unpack_from("<H", chunk, 0xEC)[0]
        pos_x = struct.unpack_from("<H", chunk, 0x000)[0]
        slots.append(dict(slot=i, base=base, facing=facing,
                           action_id=action_id, pos_x=pos_x))
    return slots


def is_demo_state(slots: list[dict]) -> bool:
    """Firma de attract/game-over (SS10.5): todos los slots poblados quedan
    en facing=0, actionID=0, posX=0 a la vez. Una lista vacia (arranque/BIOS,
    todavia sin punteros poblados) no cuenta como demo - evita resetear
    durante el boot."""
    if not slots:
        return False
    return all(s["facing"] == 0 and s["action_id"] == 0 and s["pos_x"] == 0
               for s in slots)


def poll_once(dry_run: bool) -> bool:
    """Una lectura + (si corresponde) un soft-reset. Devuelve True si detecto
    estado de demo (independientemente de si reseteo o no)."""
    client = GdbClient()
    try:
        client.interrupt()
        slots = read_slots(client)
        client.cont()
        detected = is_demo_state(slots)
        if detected:
            log(f"attract/demo detectado ({len(slots)} slots poblados, todos "
                f"facing=0 act=0 x=0)")
            if not dry_run:
                reply = client.monitor("soft-reset")
                log(f"monitor soft-reset -> {reply!r}")
        return detected
    finally:
        client.close()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--poll-interval", type=float, default=5.0,
                     help="segundos entre lecturas (default: 5)")
    ap.add_argument("--confirm-count", type=int, default=3,
                     help="lecturas consecutivas en demo antes de resetear, "
                          "para no disparar por un frame de transicion "
                          "(default: 3)")
    ap.add_argument("--cooldown", type=float, default=60.0,
                     help="segundos de pausa tras un soft-reset antes de "
                          "volver a evaluar, para no entrar en loop mientras "
                          "el juego re-arranca (default: 60)")
    ap.add_argument("--max-resets", type=int, default=0,
                     help="limite de soft-resets antes de salir solo (0 = "
                          "sin limite)")
    ap.add_argument("--dry-run", action="store_true",
                     help="solo loguea la deteccion, no manda soft-reset")
    ap.add_argument("--once", action="store_true",
                     help="una sola lectura (ignora confirm-count/cooldown) "
                          "y sale - util para probar la deteccion")
    args = ap.parse_args()

    if args.once:
        detected = poll_once(args.dry_run)
        return 0 if not detected else 1

    log(f"watchdog arrancando (poll={args.poll_interval}s "
        f"confirm={args.confirm_count} cooldown={args.cooldown}s "
        f"dry_run={args.dry_run})")

    consecutive = 0
    resets_done = 0
    try:
        while True:
            client = GdbClient()
            try:
                client.interrupt()
                slots = read_slots(client)
                client.cont()
            finally:
                client.close()

            if is_demo_state(slots):
                consecutive += 1
                log(f"lectura en demo ({consecutive}/{args.confirm_count}, "
                    f"{len(slots)} slots poblados)")
            else:
                if consecutive:
                    log("actividad real detectada, contador reiniciado")
                consecutive = 0

            if consecutive >= args.confirm_count:
                consecutive = 0
                if args.dry_run:
                    log("(dry-run) hubiera disparado soft-reset aca")
                else:
                    client = GdbClient()
                    try:
                        reply = client.monitor("soft-reset")
                        log(f"monitor soft-reset -> {reply!r}")
                    finally:
                        client.close()
                    resets_done += 1
                    if args.max_resets and resets_done >= args.max_resets:
                        log(f"limite de {args.max_resets} soft-resets "
                            f"alcanzado, saliendo")
                        return 0
                log(f"esperando {args.cooldown}s de cooldown para que el "
                    f"juego re-arranque")
                time.sleep(args.cooldown)
                continue

            time.sleep(args.poll_interval)
    except KeyboardInterrupt:
        log("interrumpido por el usuario")
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
