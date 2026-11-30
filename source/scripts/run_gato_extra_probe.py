#!/usr/bin/env python3
"""Launch one isolated Flycast session and run the Gato runtime probe.

The wrapper owns every child it creates.  It exists because the regular
leader-select launcher keeps the single GDB connection open while waiting for
input, which prevents an independent observer from attaching.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEBUGGER = Path("/home/tortita/flycast-debugger")
ROM = Path("/home/tortita/Documents/Flycast CDI/kofxi.zip")
FLYCAST = DEBUGGER / "flycast-gdb"
PAD = DEBUGGER / "virtual_pad_daemon.py"

sys.path.insert(0, str(ROOT / "scripts"))
from leader_select_probe import require_gdb_free, wait_gdb_owned  # noqa: E402


def wait_pad_socket(side: str, timeout: float = 3.0) -> None:
    """Wait until the named uinput pad has created its command socket."""
    socket_path = Path(f"/tmp/kof_pad_{side.lower()}.sock")
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if socket_path.exists():
            return
        time.sleep(0.01)
    raise RuntimeError(f"pad socket did not appear: {socket_path}")


def wait_input_device(side: str, timeout: float = 3.0) -> None:
    """Wait until Linux has registered the named uinput device."""
    needle = f"KOF Virtual Pad {side}"
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            devices = Path("/proc/bus/input/devices").read_text()
        except OSError:
            devices = ""
        if needle in devices:
            return
        time.sleep(0.01)
    raise RuntimeError(f"input device did not appear: {needle}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--slot", type=int, default=4)
    ap.add_argument("--pad", choices=("P1", "P2"), default="P1")
    ap.add_argument("--button", choices=("BTN_NORTH", "BTN_SOUTH",
                                          "BTN_WEST", "BTN_EAST"),
                    default="BTN_NORTH")
    ap.add_argument("--motion", choices=("236", "236236", "214214"),
                    default="236236")
    ap.add_argument("--post-frames", type=int, default=120)
    ap.add_argument("--p1-x", type=int, default=820)
    ap.add_argument("--p2-x", type=int, default=1400)
    ap.add_argument("--settle-frames", type=int, default=30)
    ap.add_argument("--startup-wait", type=float, default=5.0)
    args = ap.parse_args()

    children: list[subprocess.Popen] = []
    try:
        require_gdb_free()
        for side in ("P1", "P2"):
            children.append(subprocess.Popen(
                [sys.executable, str(PAD), side], cwd=DEBUGGER,
                start_new_session=True))
            wait_pad_socket(side)
            wait_input_device(side)
        config = ("config:Debug.GDBEnabled=yes,"
                  "config:Debug.GDBWaitForConnection=no,"
                  "config:Dreamcast.AutoLoadState=yes,"
                  f"config:Dreamcast.SavestateSlot={args.slot}")
        fly = subprocess.Popen([str(FLYCAST), "-config", config, str(ROM)],
                               cwd=DEBUGGER, start_new_session=True)
        children.append(fly)
        wait_gdb_owned(fly)
        time.sleep(args.startup_wait)
        probe = subprocess.run([
            sys.executable, str(ROOT / "scripts/probe_gato_extra_runtime.py"),
            "--pad", args.pad, "--button", args.button,
            "--motion", args.motion,
            "--post-frames", str(args.post_frames),
            "--p1-x", str(args.p1_x), "--p2-x", str(args.p2_x),
            "--settle-frames", str(args.settle_frames),
        ], cwd=ROOT, check=False)
        return probe.returncode
    finally:
        for proc in reversed(children):
            if proc.poll() is None:
                proc.terminate()
        for proc in reversed(children):
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=3)


if __name__ == "__main__":
    raise SystemExit(main())
