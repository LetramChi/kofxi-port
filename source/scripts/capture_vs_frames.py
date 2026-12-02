#!/usr/bin/env python3
"""Captura frames del combate **sin ventana** y los deja como PNG.

El recomp ya sabe volcar la lista de display de un render
(`--dump-ta`) junto con la VRAM de ese mismo instante
(`--dump-vram`), y `kofxi_render_capture` sabe dibujar esa lista en un
PPM con Vulkan por software (lavapipe). Encadenando las dos cosas se
puede **ver el juego desde el arnés**: sin ventana, sin SDL y sin que
nadie esté delante del teclado.

El volcado del TA lo emula el PVR (no el renderer), así que vale cualquier
`kofxi_boot`; lo que necesita el build con renderer es el dibujante
(`kofxi_render_capture`, con Vulkan: el del sistema o lavapipe por software).
El resto del arnés (el que mide daño, bloqueo y barra) sigue siendo el mismo,
de modo que lo que se ve en el PNG y lo que miden las muestras del
`events.ndjson` son el mismo instante del mismo juego.

    python3 scripts/capture_vs_frames.py --frames 6160 6165
    python3 scripts/capture_vs_frames.py --scenario docs/.../s.toml --frames 700

Cada frame capturado deja:

- `<out>/frame-<n>.png`: la imagen;
- `<out>/summary.json`: el estado del juego en ese frame (vida, stun,
  guardia, barra de super, acción, reloj), leído de las muestras del
  arnés.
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
RUNNER = ROOT / "scripts/run_recomp_versus.py"
DEFAULT_BINARY = ROOT / "build/recomp-vk/games/kofxi/kofxi_boot"
DEFAULT_BOOT = ROOT / "build/recomp/games/kofxi/kofxi_boot"
DEFAULT_RENDER = ROOT / "build/recomp-vk/kofxi_render_capture"
LAVAPIPE = "/usr/share/vulkan/icd.d/lvp_icd.json"


def default_scenario() -> str:
    """Escenario por defecto: P1 camina hacia P2 y pega un normal."""
    lines = [
        "version = 1", "seed = 3", "duration_frames = 200",
        "boot_timeout_frames = 40000", "",
        "[p1]", 'team = ["ralf", "terry", "shen-woo"]', 'order = "ABC"', "leader = 1", "",
        "[p2]", 'team = ["oswald", "gato", "ryo"]', 'order = "ABC"', "leader = 1", "",
    ]
    at = 55
    for _ in range(7):
        lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 2",
                  'buttons = ["right"]', ""]
        at += 2
    lines += ["[[actions]]", "player = 1", f"at = {at}", "frames = 4",
              'buttons = ["hp"]', ""]
    return "\n".join(lines) + "\n"


def samples_of(events: Path) -> list[dict]:
    rows = []
    with events.open() as handle:
        for line in handle:
            try:
                row = json.loads(line)
            except json.JSONDecodeError:
                continue
            if row.get("kind") == "sample":
                rows.append(row)
    return rows


def state_at(samples: list[dict], frame: int) -> dict | None:
    """La muestra más reciente que no pasa del frame pedido."""
    best = None
    for row in samples:
        if row.get("frame", 0) <= frame:
            best = row
        else:
            break
    if best is None:
        return None
    out = {
        "sample_frame": best.get("frame"),
        "fight_frame": best.get("fight_frame"),
        "clock": best.get("clock"),
        "scene": best.get("scene"),
        "players": [],
    }
    for player in best.get("players", []):
        out["players"].append({
            "player": player.get("player"),
            "char_id": player.get("char_id"),
            "actionID": player.get("actionID"),
            "health": player.get("health"),
            "stun": player.get("stun"),
            "guard": player.get("guard"),
            "meter": player.get("meter"),
            "x": player.get("x"),
        })
    return out


def to_png(ppm: Path, png: Path) -> None:
    from PIL import Image
    Image.open(ppm).save(png)


def render_capture(args, capture_ta: Path, ppm: Path):
    """Renderiza la captura; si no hay GPU, reintenta con lavapipe (Vulkan por software)."""
    command = [str(args.render_binary), str(capture_ta), str(ppm)]
    render = subprocess.run(command, capture_output=True, text=True)
    used = os.environ.get("VK_ICD_FILENAMES", "")
    if render.returncode and args.vk_icd and Path(args.vk_icd).exists():
        env = dict(os.environ)
        env["VK_ICD_FILENAMES"] = args.vk_icd
        render = subprocess.run(command, capture_output=True, text=True, env=env)
        used = args.vk_icd
    return render, used


def capture(frame: int, args, scenario: Path, work: Path) -> dict:
    """Un arranque del arnés por frame: el volcado del TA es de un solo uso."""
    run = work / f"run-{frame:06d}"
    capture_ta = run / "visual.ta"
    command = [
        sys.executable, str(RUNNER), "--headless",
        "--binary", str(args.binary),
        "--scenario", str(scenario),
        "--out", str(run),
        "--dump-ta", str(capture_ta),
        "--dump-ta-at-frame", str(frame),
    ]
    env = dict(os.environ)
    env.setdefault("TMPDIR", str(Path.home() / ".cache/kofxi-tmp"))
    proc = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, env=env)
    record: dict = {"frame": frame, "ok": False}
    if proc.returncode:
        record["error"] = (proc.stderr or proc.stdout)[-800:]
        return record
    # El render busca la VRAM junto a la captura, sin la extensión del TA.
    base = capture_ta.with_suffix("")
    for suffix in (".vram", ".vram.regs"):
        link = Path(str(base) + suffix)
        source = Path(str(capture_ta) + suffix)
        if source.exists() and not link.exists():
            shutil.copy(source, link)
    ppm = run / "frame.ppm"
    png = args.out / f"frame-{frame:06d}.png"
    render, used_icd = render_capture(args, capture_ta, ppm)
    if render.returncode or not ppm.exists():
        record["error"] = (render.stderr or render.stdout)[-800:]
        return record
    to_png(ppm, png)
    record.update({
        "ok": True,
        "png": str(png.relative_to(args.out)),
        "render": render.stdout.strip(),
        "vk_icd": used_icd,
    })
    events = run / "events.ndjson"
    if events.exists():
        state = state_at(samples_of(events), frame)
        if state:
            record["state"] = state
    return record


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--scenario", type=Path, help="Escenario TOML del arnés")
    parser.add_argument("--frames", type=int, nargs="+", required=True,
                        help="Frames de invitado a capturar")
    parser.add_argument("--out", type=Path, default=ROOT / "artifacts/visual")
    parser.add_argument("--binary", type=Path, default=DEFAULT_BINARY)
    parser.add_argument("--render-binary", type=Path, default=DEFAULT_RENDER)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--vk-icd", default=LAVAPIPE,
                        help="ICD de Vulkan para el repliegue por software (lavapipe)")
    args = parser.parse_args()

    if not args.binary.is_file():
        # El volcado del TA lo emula el PVR, no el renderer: vale cualquier
        # kofxi_boot. El que sí necesita el renderer es el dibujante.
        args.binary = DEFAULT_BOOT
    for path, what in ((args.binary, "kofxi_boot"), (args.render_binary, "kofxi_render_capture")):
        if not path.is_file():
            print(f"Falta {path} ({what}); compila el build con renderer "
                  f"(make recomp-render-build)", file=sys.stderr)
            return 2
    args.out.mkdir(parents=True, exist_ok=True)
    work = args.out / "work"
    work.mkdir(exist_ok=True)

    scenario = args.scenario
    if scenario is None:
        scenario = args.out / "scenario.toml"
        scenario.write_text(default_scenario())

    results = []
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        for record in pool.map(lambda frame: capture(frame, args, scenario, work), args.frames):
            results.append(record)
            flag = "ok" if record["ok"] else "ERROR"
            print(f"[{flag}] frame {record['frame']}"
                  + ("" if record["ok"] else f": {record.get('error','')[:200]}"))
    results.sort(key=lambda r: r["frame"])
    summary = args.out / "summary.json"
    summary.write_text(json.dumps(results, indent=2, ensure_ascii=False) + "\n")
    print(f"resumen: {summary}")
    return 0 if all(r["ok"] for r in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
