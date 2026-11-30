#!/usr/bin/env python3
"""Launch the Ash savestate and probe reads from UNI sprite sections."""
from __future__ import annotations

import argparse
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEBUGGER = Path("/home/tortita/flycast-debugger")
FLYCAST = DEBUGGER / "flycast-gdb"
ROM = Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
PAD = DEBUGGER / "virtual_pad_daemon.py"
sys.path.insert(0, str(ROOT / "scripts"))
from leader_select_probe import require_gdb_free, wait_gdb_owned  # noqa: E402


def wait_device(side: str) -> None:
    sock = Path(f"/tmp/kof_pad_{side.lower()}.sock")
    deadline = time.monotonic() + 3
    while time.monotonic() < deadline and not sock.exists():
        time.sleep(0.01)
    if not sock.exists():
        raise RuntimeError(f"pad socket ausente: {sock}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--section", type=int, choices=(3, 12, 13, 14, 15, 16, 17, 18, 20), required=True)
    ap.add_argument("--offset", type=lambda value: int(value, 0), default=None)
    ap.add_argument("--entry", type=int, default=0)
    ap.add_argument("--motion", choices=("idle", "button", "jump"), default="idle")
    ap.add_argument("--seconds", type=float, default=8.0)
    ap.add_argument("--hits", type=int, default=20)
    ap.add_argument("--dump", action="store_true",
                    help="pasa --dump a la sonda Sec20")
    ap.add_argument("--watch-pointer", action="store_true",
                    help="pasa --watch-pointer a la sonda Sec20")
    ap.add_argument("--early-pointer", action="store_true",
                    help="pasa --early-pointer y conecta antes del boot")
    ap.add_argument("--early-read-address", type=lambda value: int(value, 0), default=None,
                    help="pasa --early-read-address y conecta antes del boot")
    ap.add_argument("--early-read-size", type=int, default=4)
    ap.add_argument("--slot", type=int, default=2)
    ap.add_argument("--uni", type=Path,
                    default=ROOT / "fs_extracted/0004_0000.UNI")
    args = ap.parse_args()
    children = []
    try:
        require_gdb_free()
        for side in ("P1", "P2"):
            child = subprocess.Popen([sys.executable, str(PAD), side],
                                     cwd=DEBUGGER, start_new_session=True)
            children.append(child)
            wait_device(side)
        config = ("config:Debug.GDBEnabled=yes,"
                  f"config:Debug.GDBWaitForConnection={'yes' if (args.early_pointer or args.early_read_address is not None) else 'no'},"
                  "config:Dreamcast.AutoLoadState=yes,"
                  f"config:Dreamcast.SavestateSlot={args.slot}")
        fly = subprocess.Popen([str(FLYCAST), "-config", config, str(ROM)],
                               cwd=DEBUGGER, start_new_session=True)
        children.append(fly)
        wait_gdb_owned(fly)
        time.sleep(0.2 if args.early_pointer else 5)
        command = [sys.executable, str(ROOT / "scripts" / "probe_sprite_section_reader.py"),
                   "--uni", str(args.uni), "--section", str(args.section),
                   "--entry", str(args.entry), "--motion", args.motion,
                   "--seconds", str(args.seconds), "--hits", str(args.hits)]
        if args.offset is not None:
            command += ["--offset", hex(args.offset)]
        if args.dump:
            command += ["--dump"]
        if args.watch_pointer:
            command += ["--watch-pointer"]
        if args.early_pointer:
            command += ["--early-pointer"]
        if args.early_read_address is not None:
            command += ["--early-read-address", hex(args.early_read_address),
                        "--early-read-size", str(args.early_read_size)]
        return subprocess.run(command, cwd=ROOT, check=False).returncode
    finally:
        for child in reversed(children):
            if child.poll() is None:
                child.terminate()
        for child in reversed(children):
            try:
                child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=3)


if __name__ == "__main__":
    raise SystemExit(main())
