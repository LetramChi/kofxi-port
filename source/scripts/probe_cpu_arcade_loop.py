#!/usr/bin/env python3
"""Run a saved fight with the retail debug ``Cpu Select`` flag enabled.

No virtual pads are created and no coin/start input is sent.  The only live
mutation is the documented debug-menu bit ``Cpu Select`` in RAM, which makes the
player side CPU-controlled; the opponent is already CPU-controlled in the
fight state.  Scene and resource entrypoints are recorded until the fight or
the next-stage route is reached.
"""
from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
FLAGS = 0x8C35AB38
CPU_SELECT_BIT = 0x00080000
STATE = 0x8C27CB64
COUNT = 0x8C27CB90
WATCH_POINTS = {
    0x8C0950CC: "scene_state_setter",
    0x8C066992: "chara_director_parent",
    0x8C0699BC: "leader_select_setup",
    0x8C0EA218: "player_select_setup",
    0x8C0CD84C: "uni_scene_selector",
    0x8C0CD9C4: "uni_scene_dispatcher",
    0x8C0CA038: "game_play_setup",
    0x8C0CB790: "combat_transition_gate",
    0x8C0CB978: "combat_transition_task",
    0x8C0CBA64: "uni_preloader_task",
    0x8C0EC3DC: "decord_task",
    0x8C024208: "compressed_resource_dispatch",
}

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, required=True,
                    help="slot validado previamente como la pelea objetivo")
    ap.add_argument("--gdb-port", type=int, default=3400)
    ap.add_argument("--settle", type=float, default=8.0)
    ap.add_argument("--duration", type=float, default=180.0)
    ap.add_argument("--output", type=pathlib.Path,
                    default=pathlib.Path("/tmp/cpu-arcade-loop.json"))
    args = ap.parse_args()

    config = (
        "config:Dynarec.Enabled=no,config:Debug.GDBEnabled=yes,"
        "config:Debug.GDBWaitForConnection=no,"
        f"config:Debug.GDBPort={args.gdb_port},"
        "config:Dreamcast.AutoLoadState=yes,"
        f"config:Dreamcast.SavestateSlot={args.slot}"
    )
    log_path = pathlib.Path("/tmp/cpu-arcade-loop-flycast.log")
    log_file = log_path.open("wb")
    fly = subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config,
                            str(ROM)], cwd=DEBUGGER, start_new_session=True,
                           stdout=log_file, stderr=subprocess.STDOUT)
    client = None
    armed: list[int] = []
    result: dict[str, object] = {
        "slot": args.slot,
        "cpu_select_flag_address": hex(FLAGS),
        "cpu_select_bit": hex(CPU_SELECT_BIT),
        "no_pad_or_coin_input": True,
        "hits": [],
    }
    try:
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.interrupt()
        before = int.from_bytes(client.read_mem(FLAGS, 4), "little")
        after = before | CPU_SELECT_BIT
        client.write_mem(FLAGS, after.to_bytes(4, "little"))
        result["flags_before"] = hex(before)
        result["flags_after"] = hex(after)
        for address in WATCH_POINTS:
            client.insert_exec_breakpoint(address)
            armed.append(address)
        client.cont()
        deadline = time.monotonic() + args.duration
        while time.monotonic() < deadline:
            try:
                stop = client.wait_stop(timeout=max(0.2, deadline - time.monotonic()))
            except Exception as exc:
                result["wait_error"] = repr(exc)
                break
            if not stop.startswith("S"):
                result.setdefault("non_stop_replies", []).append(stop)
                break
            regs = client.read_regs()
            pc = regs[16]
            hit: dict[str, object] = {
                "elapsed_s": round(args.duration - max(0.0, deadline - time.monotonic()), 3),
                "pc": hex(pc),
                "name": WATCH_POINTS.get(pc, "unknown"),
                "r0_r7": [hex(v) for v in regs[:8]],
                "scene_state": client.read_mem(STATE, 2).hex(),
                "scene_counter": client.read_mem(COUNT, 4).hex(),
            }
            result["hits"].append(hit)
            for address in armed:
                client.remove_exec_breakpoint(address)
            try:
                client.step(timeout=2.0)
            except Exception as exc:
                hit["step_error"] = repr(exc)
            for address in armed:
                client.insert_exec_breakpoint(address)
            client.cont()
    finally:
        if client is not None:
            for address in armed:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            client.close()
        if fly.poll() is None:
            fly.terminate()
            try:
                fly.wait(timeout=5)
            except subprocess.TimeoutExpired:
                fly.kill()
                fly.wait(timeout=5)
        log_file.close()
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps({"output": str(args.output), "hits": len(result["hits"]),
                      "flags_after": result.get("flags_after")}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
