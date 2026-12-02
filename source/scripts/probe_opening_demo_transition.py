#!/usr/bin/env python3
"""Captura la transición opening demo -> ficha -> selección de jugadores.

Este probe NO arranca Flycast. Se conecta a una instancia ya iniciada y exige
``--visual-ready`` para dejar explícito que el operador verificó en pantalla el
warning regional y que el juego ya pasó el loader. Así no se leen registros ni
se arman watchpoints durante BIOS/MPR.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import socket
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
sys.path.insert(0, "/home/tortita/flycast-debugger")

from gdb_client import GdbClient  # noqa: E402
from pad_seq import PadSeq  # noqa: E402


WATCH_POINTS = {
    0x8C0950CC: "scene_state_setter",
    0x8C066992: "chara_director_parent",
    0x8C0669EE: "chara_director_setup",
    0x8C0699BC: "leader_select_setup",
    0x8C0EA218: "player_select_setup",
    0x8C0EA364: "player_select_next",
    0x8C0CD84C: "uni_scene_selector",
    0x8C0CD9C4: "uni_scene_dispatcher",
    0x8C079B32: "scene_task_register",
    0x8C0CA038: "game_play_setup",
    0x8C07A118: "descriptor_register",
    0x8C07A156: "descriptor_register_alt",
}
STATE_ADDR = 0x8C27CB64
COUNT_ADDR = 0x8C27CB90


def send_button(pad: PadSeq, name: str) -> None:
    pad.send(f"{name}:1")
    time.sleep(0.06)
    pad.send(f"{name}:0")


def sequence(
    pad: PadSeq,
    input_delay: float = 1.0,
    start_only: bool = False,
    with_coin: bool = False,
) -> None:
    """Secuencia lenta desde la pantalla PRESS START ya visible."""
    time.sleep(input_delay)
    if with_coin:
        send_button(pad, "BTN_SELECT")
        time.sleep(0.5)
    # ForceFreePlay=yes: BTN_SELECT sería un crédito y no forma parte de esta
    # ruta. START entra directamente al modo arcade en la configuración local.
    send_button(pad, "BTN_START")
    if start_only:
        return
    time.sleep(3.0)
    send_button(pad, "BTN_START")
    time.sleep(2.0)
    send_button(pad, "BTN_NORTH")
    time.sleep(1.0)
    send_button(pad, "BTN_START")
    time.sleep(2.0)
    pad.send("HAT:RIGHT")
    time.sleep(0.25)
    pad.send("HAT:NEUTRAL")
    time.sleep(0.5)
    send_button(pad, "BTN_NORTH")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--visual-ready", action="store_true", required=True,
                    help="confirma que el warning regional ya fue superado en pantalla")
    ap.add_argument("--gdb-port", type=int, default=3400)
    ap.add_argument("--duration", type=float, default=22.0)
    ap.add_argument("--input-delay", type=float, default=1.0,
                    help="segundos desde el armado hasta la primera entrada")
    ap.add_argument("--start-only", action="store_true",
                    help="envía únicamente START, sin navegación posterior")
    ap.add_argument("--with-coin", action="store_true",
                    help="prueba de control: envía BTN_SELECT antes de START")
    ap.add_argument("--json-output", type=pathlib.Path,
                    default=pathlib.Path("/tmp/uni-opening-demo-transition.json"))
    ap.add_argument("--no-state-watches", action="store_true",
                    help="no arma los watches de 0x8C27CB64/0x8C27CB90")
    ap.add_argument("--cpu-only", action="store_true",
                    help="no envía inputs; deja que el attract/demo avance con la CPU")
    ap.add_argument("--soft-reset", action="store_true",
                    help="solicita reset suave después de armar los watches")
    args = ap.parse_args()

    result = {
        "visual_ready": True,
        "gdb_port": args.gdb_port,
        "breakpoints_armed_after_visual_gate": [hex(a) for a in WATCH_POINTS],
        "state_watches": not args.no_state_watches,
        "cpu_only": args.cpu_only,
        "soft_reset": args.soft_reset,
        "input_delay": args.input_delay,
        "start_only": args.start_only,
        "with_coin": args.with_coin,
        "hits": [],
    }
    client = GdbClient(port=args.gdb_port)
    pad = None
    armed_watches = []
    try:
        # La instancia ya está en ejecución; detenerla aquí sólo ocurre
        # después de la confirmación visual del operador.
        client.interrupt()
        for address in WATCH_POINTS:
            client.insert_exec_breakpoint(address)
        if not args.no_state_watches:
            client.insert_write_watch(STATE_ADDR, 2)
            client.insert_write_watch(COUNT_ADDR, 4)
            armed_watches = [STATE_ADDR, COUNT_ADDR]
        if args.soft_reset:
            result["soft_reset_reply"] = client.monitor("soft-reset")
        if not args.cpu_only:
            pad = PadSeq("P1")
        client.cont()
        # La secuencia corre en paralelo con la captura; el primer segundo
        # deja estabilizar la pantalla PRESS START.
        import threading
        if not args.cpu_only:
            driver = threading.Thread(
                target=sequence,
                args=(pad, args.input_delay, args.start_only, args.with_coin),
                daemon=True,
            )
            driver.start()
        deadline = time.monotonic() + args.duration
        while time.monotonic() < deadline:
            try:
                reply = client.wait_stop(timeout=max(0.1, deadline - time.monotonic()))
            except (TimeoutError, socket.timeout):
                break
            if not reply.startswith("S"):
                break
            regs = client.read_regs()
            pc = regs[16]
            hit = {
                "elapsed_s": round(args.duration - max(0.0, deadline - time.monotonic()), 3),
                "pc": hex(pc),
                "name": WATCH_POINTS.get(pc, "transition_write_watch"),
                "r0_r7": [hex(value) for value in regs[:8]],
            }
            try:
                hit["scene_state"] = client.read_mem(STATE_ADDR, 2).hex()
                hit["scene_counter"] = client.read_mem(COUNT_ADDR, 4).hex()
                hit["scene_flags"] = client.read_mem(0x8C27CB94, 4).hex()
            except Exception as exc:
                hit["context_read_error"] = repr(exc)
            result["hits"].append(hit)
            for address in WATCH_POINTS:
                client.remove_exec_breakpoint(address)
            for address in armed_watches:
                client.remove_write_watch(address, 2 if address == STATE_ADDR else 4)
            client.step()
            for address in WATCH_POINTS:
                client.insert_exec_breakpoint(address)
            for address in armed_watches:
                client.insert_write_watch(address, 2 if address == STATE_ADDR else 4)
            client.cont()
    finally:
        if pad is not None:
            pad.close()
        for address in WATCH_POINTS:
            try:
                client.remove_exec_breakpoint(address)
            except Exception:
                pass
        for address in armed_watches:
            try:
                client.remove_write_watch(address, 2 if address == STATE_ADDR else 4)
            except Exception:
                pass
        client.close()
    args.json_output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({"hits": len(result["hits"]), "output": str(args.json_output)}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
