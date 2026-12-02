#!/usr/bin/env python3
"""Cold boot Flycast and capture the first CPU writer that installs PVPL.

Watches the known temporary source address 0x8CF82760.  On each stop it steps
the watched store once, then checks for the PVPL signature.  This is a focused
probe; it does not load or modify a savestate.
"""
from __future__ import annotations

import argparse
from collections import Counter
import pathlib
import socket
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEBUGGER = pathlib.Path("/home/tortita/flycast-debugger")
ROM = pathlib.Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
WATCH = 0x8CF82760
COPY_FUNCTION = 0x8C040EC0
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
    raise TimeoutError(f"GDB no abrió :{port} en {timeout:g}s")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--duration", type=float, default=240.0)
    ap.add_argument("--log", type=pathlib.Path)
    ap.add_argument("--probe-copy", action="store_true",
                    help="break at 0x8C040EC0 and inspect its source argument")
    ap.add_argument("--slot", type=int,
                    help="load this slot from the XDG Flycast data directory")
    ap.add_argument("--xdg-data-home", type=pathlib.Path,
                    help="isolated XDG_DATA_HOME containing the selected slot")
    ap.add_argument("--gdb-port", type=int, default=3263)
    ap.add_argument("--verbose", action="store_true",
                    help="print every copy-helper source sample")
    args = ap.parse_args()
    log_path = args.log or pathlib.Path(
        f"/tmp/kofxi_pvp_writer_{time.strftime('%Y%m%d_%H%M%S')}.log")
    settings = ["config:Debug.GDBEnabled=yes",
                "config:Debug.GDBWaitForConnection=yes",
                f"config:Debug.GDBPort={args.gdb_port}",
                f"config:Dreamcast.AutoLoadState={'yes' if args.slot is not None else 'no'}"]
    if args.slot is not None:
        settings.append(f"config:Dreamcast.SavestateSlot={args.slot}")
    cmd = [str(DEBUGGER / "flycast-gdb"), "-config", ",".join(settings), str(ROM)]
    child_env = None
    if args.xdg_data_home is not None:
        import os
        child_env = os.environ.copy()
        child_env["XDG_DATA_HOME"] = str(args.xdg_data_home)
    fly = None
    client = None
    armed = False
    hit_count = 0
    found = False
    source_counts: Counter[tuple[int, int]] = Counter()

    def log(message: str) -> None:
        line = f"[{time.strftime('%H:%M:%S')}] {message}"
        print(line, flush=True)
        with log_path.open("a", encoding="utf-8") as stream:
            stream.write(line + "\n")

    try:
        fly = subprocess.Popen(cmd, cwd=DEBUGGER, env=child_env,
                               stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, start_new_session=True)
        wait_gdb(args.gdb_port, 30)
        client = GdbClient(port=args.gdb_port)
        client.interrupt()
        log(f"arranque frío conectado; PC inicial={client.read_pc():#010x}")
        if args.probe_copy:
            client.insert_breakpoint(COPY_FUNCTION)
            log(f"breakpoint de copia armado en {COPY_FUNCTION:#010x}")
        else:
            client.insert_write_watch(WATCH, 4)
            armed = True
        client.cont()
        end = time.monotonic() + args.duration
        while time.monotonic() < end:
            try:
                reply = client.wait_stop(timeout=min(15, end - time.monotonic()))
            except TimeoutError:
                log(f"sigue corriendo; hits={hit_count}")
                continue
            if not reply.startswith("S"):
                log(f"stop inesperado {reply!r}; PC={client.read_pc():#010x}")
                break
            pc = client.read_pc()
            regs = client.read_regs()
            hit_count += 1
            if args.probe_copy:
                client.remove_breakpoint(COPY_FUNCTION)
            else:
                client.remove_write_watch(WATCH, 4)
                armed = False
            step_reply = client.step(timeout=5)
            source = regs[5] if args.probe_copy else WATCH
            try:
                data = client.read_mem(source, 48)
            except Exception:
                data = b""
            size = regs[6]
            source_counts[(source, size)] += 1
            label = "copy_entry" if args.probe_copy else "writer_pc"
            if args.verbose or data[:4] == b"PVPL" or hit_count <= 8:
                log(f"hit={hit_count} {label}={pc:#010x} source={source:#010x} "
                    f"size={size:#x} step={step_reply} "
                    f"r0-r7={[hex(r) for r in regs[:8]]} data={data.hex()}")
            if data[:4] == b"PVPL":
                sp = regs[15]
                log(f"PVPL writer found; SP={sp:#010x}; stack="
                    f"{client.read_mem(sp, 64).hex()}")
                found = True
                break
            if args.probe_copy:
                client.insert_breakpoint(COPY_FUNCTION)
            else:
                client.insert_write_watch(WATCH, 4)
                armed = True
            client.cont()
        top_sources = ", ".join(
            f"{addr:#010x}/size={size:#x}:{count}"
            for (addr, size), count in source_counts.most_common(12))
        log(f"finished; found={found}; hits={hit_count}; "
            f"unique_source_size={len(source_counts)}; top={top_sources}; "
            f"log={log_path}")
    finally:
        if client is not None:
            try:
                client.interrupt()
                if armed:
                    client.remove_write_watch(WATCH, 4)
                if args.probe_copy:
                    client.remove_breakpoint(COPY_FUNCTION)
                client.cont()
            except Exception as exc:  # cleanup must still stop the owned process
                print(f"GDB cleanup: {exc!r}", flush=True)
            client.close()
        if fly is not None:
            fly.terminate()
            try:
                fly.wait(timeout=5)
            except subprocess.TimeoutExpired:
                fly.kill()
                fly.wait()
            log(f"Flycast cerrado; status={fly.returncode}")
    return 0 if found else 1


if __name__ == "__main__":
    raise SystemExit(main())
