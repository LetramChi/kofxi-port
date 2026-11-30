#!/usr/bin/env python3
"""Captura frames del **arcade** sin ventana y los deja como PNG.

El arcade se puede **reproducir** desde una sesión grabada (los inputs y los
keyframes de RAM), así que da para ver el flujo completo del juego: el
arranque, la pantalla deVS, la carga del escenario, el combate, la transición
de ronda y la pantalla de victoria.

Cada frame capturado deja:

- `<out>/frame-<n>.png`: la imagen;
- `<out>/summary.json`: el frame pedido y la escena que el juego tenía en ese
  momento (la lee del log de la corrida).

    python3 scripts/capture_arcade_frames.py \
        --session artifacts/arcade-runs/20261010T020041.480546Z \
        --frames 700 1200 3000 --out artifacts/visual/arcade
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts/run_recomp_arcade.py"
DEFAULT_BINARY = ROOT / "build/recomp-vk/games/kofxi/kofxi_boot"
DEFAULT_RENDER = ROOT / "build/recomp-vk/kofxi_render_capture"
LAVAPIPE = "/usr/share/vulkan/icd.d/lvp_icd.json"


def to_png(ppm: Path, png: Path) -> None:
    from PIL import Image
    Image.open(ppm).save(png)


def capture(frame: int, args, session: Path, work: Path) -> dict:
    run = work / f"f{frame:06d}"
    if run.exists():
        shutil.rmtree(run)
    capture_ta = run / "visual.ta"
    command = [
        sys.executable, str(RUNNER), "--replay", str(session),
        "--headless", "--allow-binary-mismatch",
        "--binary", str(args.binary),
        "--max-frames", str(frame + 60),
        "--dump-ta", str(capture_ta),
        "--dump-ta-at-frame", str(frame),
        "--out", str(run),
    ]
    env = dict(os.environ)
    env.setdefault("TMPDIR", str(Path.home() / ".cache/kofxi-tmp"))
    proc = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, env=env)
    record: dict = {"frame": frame, "ok": False}
    if proc.returncode:
        record["error"] = (proc.stderr or proc.stdout)[-600:]
        return record
    # Los keyframes del arcade son 16 MiB cada uno y no hacen falta aqui.
    for keyframe in run.glob("keyframe-*"):
        keyframe.unlink()
    base = capture_ta.with_suffix("")
    for suffix in (".vram", ".vram.regs"):
        link = Path(str(base) + suffix)
        source = Path(str(capture_ta) + suffix)
        if source.exists() and not link.exists():
            shutil.copy(source, link)
    ppm = run / "frame.ppm"
    png = args.out / f"frame-{frame:06d}.png"
    render = subprocess.run([str(args.render_binary), str(capture_ta), str(ppm)],
                            capture_output=True, text=True)
    if render.returncode or not ppm.exists():
        record["error"] = (render.stderr or render.stdout)[-600:]
        return record
    to_png(ppm, png)
    record.update({
        "ok": True,
        "png": str(png.relative_to(args.out)),
        "render": render.stdout.strip(),
    })
    events = run / "events.ndjson"
    if events.exists():
        for line in events.open():
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            if event.get("kind") == "keyframe" and event.get("frame") == frame:
                record["scene"] = event.get("scene")
    return record


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--session", type=Path, required=True,
                         help="directorio de una sesión de arcade grabada")
    parser.add_argument("--frames", type=int, nargs="+", required=True)
    parser.add_argument("--out", type=Path, default=ROOT / "artifacts/visual/arcade")
    parser.add_argument("--binary", type=Path, default=DEFAULT_BINARY)
    parser.add_argument("--render-binary", type=Path, default=DEFAULT_RENDER)
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    for path, what in ((args.binary, "kofxi_boot"), (args.render_binary, "kofxi_render_capture")):
        if not path.is_file():
            print(f"Falta {path} ({what}); compila el build con renderer", file=sys.stderr)
            return 2
    args.out.mkdir(parents=True, exist_ok=True)
    work = args.out / "work"
    work.mkdir(exist_ok=True)
    results = []
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        for record in pool.map(lambda frame: capture(frame, args, args.session, work),
                               args.frames):
            results.append(record)
            flag = "ok" if record["ok"] else "ERROR"
            print(f"[{flag}] frame {record['frame']}")
    results.sort(key=lambda r: r["frame"])
    summary = args.out / "summary.json"
    summary.write_text(json.dumps(results, indent=2, ensure_ascii=False) + "\n")
    print(f"resumen: {summary}")
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
