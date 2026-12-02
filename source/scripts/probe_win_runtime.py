#!/usr/bin/env python3
"""Captura recursos al cargar un estado de combate y al forzar una victoria.

El probe usa únicamente los campos de vida ya documentados por las sondas de
combate. La modificación es sólo en la instancia efímera de Flycast; no toca
ROM, estados guardados ni archivos del repositorio.
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import socket
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
ENTRY = 0x8C0EC3DC
SEC3_BREAKPOINTS = {
    0x8C0B6388: "uni_descriptor_context_classify",
    0x8C0B6440: "uni_descriptor_context_resolve",
    0x8C0BCA26: "uni_descriptor_select_sec3_base",
}
P1_TEAM = 0x8C27CB54
P2_TEAM = 0x8C27CD4C
P2_PLAYER = 0x8C19978C

sys.path.insert(0, str(ROOT / "scripts"))
from gdb_client import GdbClient  # noqa: E402


def wait_gdb(port: int, timeout: float) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), timeout=0.3):
                return
        except OSError:
            time.sleep(0.2)
    raise TimeoutError(f"GDB no abrió el puerto {port}")


def u16(data: bytes, off: int) -> int:
    return int.from_bytes(data[off:off + 2], "little")


def active_health(client: GdbClient, team: int) -> tuple[int, int]:
    raw = client.read_mem(team, 0x1b0)
    point = raw[3]
    return point, team + 0x150 + point * 0x20


def capture_hit(client: GdbClient, dump_dir: pathlib.Path, hit: int) -> dict[str, object]:
    regs = client.read_regs()
    task = regs[4]
    param = int.from_bytes(client.read_mem(task + 0x10, 4), "little")
    row: dict[str, object] = {"pc": hex(regs[16]), "task": hex(task),
                              "param": hex(param)}
    if not param:
        return row
    raw = client.read_mem(param, 0x10)
    size = int.from_bytes(raw[4:8], "little")
    source = int.from_bytes(raw[8:12], "little")
    output = int.from_bytes(raw[12:16], "little")
    row.update({"size": size, "source": hex(source), "output": hex(output),
                "input_prefix": client.read_mem(max(0, source - 4), 0x24).hex()})
    client.remove_exec_breakpoint(ENTRY)
    client.cont()
    time.sleep(0.03)
    client.interrupt()
    try:
        dump = client.read_mem(output, size)
        path = dump_dir / f"hit_{hit:03d}_{size}.bin"
        path.write_bytes(dump)
        row["output_prefix"] = dump[:0x40].hex()
        row["output_dump"] = str(path)
    finally:
        client.insert_exec_breakpoint(ENTRY)
    return row


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--settle", type=float, default=7.0)
    ap.add_argument("--duration", type=float, default=20.0)
    ap.add_argument("--gdb-port", type=int,
                    default=int(os.environ.get("KOFXI_GDB_PORT", "3263")))
    ap.add_argument("--force-win", action="store_true")
    ap.add_argument("--output", type=pathlib.Path, default=pathlib.Path("/tmp/win_runtime.json"))
    ap.add_argument("--dump-dir", type=pathlib.Path, default=pathlib.Path("/tmp/win_runtime_dumps"))
    args = ap.parse_args()
    children: list[subprocess.Popen[bytes]] = []
    client = None
    result: dict[str, object] = {
        "slot": args.slot, "force_win": args.force_win, "hits": [],
        "sec3_events": [],
        "breakpoints": {hex(ENTRY): "decord_task", **{
            hex(address): name for address, name in SEC3_BREAKPOINTS.items()}},
    }
    try:
        for side in ("P1", "P2"):
            children.append(subprocess.Popen([sys.executable, str(PAD), side],
                                             cwd=DEBUGGER, start_new_session=True,
                                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
            time.sleep(0.2)
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  f"config:Debug.GDBPort={args.gdb_port},"
                  "config:Dreamcast.AutoLoadState=yes,"
                  f"config:Dreamcast.SavestateSlot={args.slot}")
        children.append(subprocess.Popen([str(DEBUGGER / "flycast-gdb"), "-config", config, str(ROM)],
                                         cwd=DEBUGGER, start_new_session=True,
                                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
        wait_gdb(args.gdb_port, 15.0)
        time.sleep(args.settle)
        client = GdbClient(port=args.gdb_port)
        client.interrupt()
        p1_point, p1_health = active_health(client, P1_TEAM)
        p2_point, p2_health = active_health(client, P2_TEAM)
        result["p1_point"] = p1_point
        result["p2_point"] = p2_point
        result["p1_health"] = u16(client.read_mem(p1_health, 2), 0)
        result["p2_health"] = u16(client.read_mem(p2_health, 2), 0)
        if args.force_win:
            # Health, visible health, stun and guard are the same fields used
            # by capture_combat_probe/refill; zeroing both health mirrors
            # requests the normal KO path rather than jumping to a menu state.
            client.write_mem(p2_health, b"\0\0")
            client.write_mem(p2_health + 2, b"\0\0")
            result["p2_health_after_write"] = u16(client.read_mem(p2_health, 2), 0)
            result["p2_visible_health_after_write"] = u16(
                client.read_mem(p2_health + 2, 2), 0)
            result["p2_action_after_write"] = u16(
                client.read_mem(P2_PLAYER + 0x0EC, 2), 0)
        args.dump_dir.mkdir(parents=True, exist_ok=True)
        client.insert_exec_breakpoint(ENTRY)
        for address in SEC3_BREAKPOINTS:
            client.insert_exec_breakpoint(address)
        deadline = time.monotonic() + args.duration
        hit = 0
        while time.monotonic() < deadline:
            client.cont()
            try:
                stop = client.wait_stop(timeout=max(0.5, deadline - time.monotonic()))
            except socket.timeout:
                break
            if stop != "S05":
                break
            pc = client.read_regs()[16]
            if pc in SEC3_BREAKPOINTS:
                regs = client.read_regs()
                result["sec3_events"].append({
                    "pc": hex(pc), "name": SEC3_BREAKPOINTS[pc],
                    "r4": hex(regs[4]), "r5": hex(regs[5]),
                    "r6": hex(regs[6]), "r7": hex(regs[7]),
                    "action": "force-win",
                })
                client.step()
                client.cont()
                continue
            row = capture_hit(client, args.dump_dir, hit)
            row["hit"] = hit
            result["hits"].append(row)
            hit += 1
    finally:
        if client is not None:
            try:
                client.remove_exec_breakpoint(ENTRY)
            except Exception:
                pass
            for address in SEC3_BREAKPOINTS:
                try:
                    client.remove_exec_breakpoint(address)
                except Exception:
                    pass
            client.close()
        for child in reversed(children):
            if child.poll() is None:
                child.terminate()
        for child in reversed(children):
            try:
                child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=3)
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))
    print(f"saved={args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
