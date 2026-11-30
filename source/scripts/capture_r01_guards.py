#!/usr/bin/env python3
"""Recupera las guardas R01 de una grabación Arcade sin guardar RAM de 16 MiB.

Reproduce la grabación, captura el primer retorno de cada callsite y escribe
solo metadatos: SP+24, bits 0x08000000/0x02000000, SP+132, actor+1500 y Ctx.
Pensado para ejecutarse donde la grabación se reproduzca (el build original).
"""
import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "scripts" / "run_recomp_arcade.py"
DEFAULT_PROBE = ROOT / "rom_samples" / "personajes" / "0004_0000.UNI"
# The 0A2060 frame used by the guards report. The returned SP is shifted by the
# popped arguments, so the guard words must be read from the frame anchor.
DEFAULT_FRAME_ANCHOR = 0x8C00EE00
CALLERS = [0x8C0A23FE, 0x8C0A24C8, 0x8C0A24EE, 0x8C0A24F8,
           0x8C0A2424, 0x8C0A242E]
TARGETS = [0x8C0C6338, 0x8C0A377A]


def guard_from_ram(json_path, data, frame_anchor):
    """Fallback for binaries that predate the guard fields in the JSON."""
    post_sp = data.get("post_sp")
    ram_path = json_path.with_suffix(".ram")
    if post_sp is None or not ram_path.is_file():
        return None
    image = ram_path.read_bytes()

    def word(address):
        if address is None:
            return None
        offset = address & 0xFFFFFF
        if offset + 4 > len(image):
            return None
        return int.from_bytes(image[offset:offset + 4], "little")

    sp24 = word(frame_anchor + 24)
    actor = word(frame_anchor + 132)
    actor_1500 = word(actor + 1500) if actor is not None else None
    return {
        "sp24": sp24,
        "guard_08000000": None if sp24 is None else bool(sp24 & 0x08000000),
        "guard_02000000": None if sp24 is None else bool(sp24 & 0x02000000),
        "actor": actor,
        "actor_1500": actor_1500,
        "actor_1500_valid": actor_1500 is not None,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--replay", type=Path,
                        help="Directorio con inputs.csv y session.json")
    parser.add_argument("--out", required=True, type=Path,
                        help="Directorio nuevo para la corrida y guards.json")
    parser.add_argument("--frames", type=int, default=None,
                        help="Frames a reproducir (por defecto max_frames de la sesión)")
    parser.add_argument("--uni-probe", type=Path, default=DEFAULT_PROBE)
    parser.add_argument("--binary", type=Path, default=None)
    parser.add_argument("--allow-binary-mismatch", action="store_true")
    parser.add_argument("--from-existing", action="store_true",
                        help="No relanzar; parsear los return-*.json de --out")
    parser.add_argument("--frame-anchor", type=lambda value: int(value, 0),
                        default=DEFAULT_FRAME_ANCHOR,
                        help="Marco de 0A2060 para las guardas (por defecto 0x8C00EE00)")
    args = parser.parse_args()
    if not args.from_existing and not args.replay:
        parser.error("--replay es obligatorio salvo con --from-existing")

    frames = args.frames
    if not args.from_existing:
        session = json.loads((args.replay / "session.json").read_text())
        frames = frames or int(session.get("max_frames", 0))
        if frames <= 0:
            parser.error("no se pudo determinar el número de frames")

    env = os.environ.copy()
    env.update({
        "KOFXI_UNI_TRACE_CALLS": ",".join(f"{value:08x}" for value in TARGETS),
        "KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT": "1",
        "KOFXI_UNI_TRACE_CALL_RETURN_CALLER": ",".join(f"0x{value:08x}" for value in CALLERS),
        "KOFXI_UNI_TRACE_CALL_RETURN_ONLY": "1",
        "KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY": "1",
        "KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR": f"0x{args.frame_anchor:08x}",
    })
    if not args.from_existing:
        command = [sys.executable, str(RUNNER), "--replay", str(args.replay),
                   "--headless", "--no-audio", "--uni-probe", str(args.uni_probe),
                   "--uni-calls-only", "--uni-first", "0", "--uni-last", str(frames - 1),
                   "--max-frames", str(frames), "--out", str(args.out)]
        if args.binary:
            command += ["--binary", str(args.binary)]
        if args.allow_binary_mismatch:
            command.append("--allow-binary-mismatch")
        subprocess.run(command, check=True, env=env, cwd=ROOT)

    probe = args.out / "uni-probe"
    rows = []
    for path in sorted(probe.glob("return-*.json")):
        data = json.loads(path.read_text())
        row = {
            "caller": data.get("caller"),
            "target": data.get("target"),
            "frame": data.get("frame"),
            "post_sp": data.get("post_sp"),
            "sp24": data.get("sp24"),
            "guard_08000000": data.get("guard_08000000"),
            "guard_02000000": data.get("guard_02000000"),
            "actor": data.get("actor"),
            "actor_1500": data.get("actor_1500"),
            "actor_1500_valid": data.get("actor_1500_valid"),
            "snapshot": path.name,
        }
        if row["sp24"] is None:
            fallback = guard_from_ram(path, data, args.frame_anchor)
            if fallback:
                row.update(fallback)
                row["guard_source"] = path.with_suffix(".ram").name
        rows.append(row)
    result = {"recording": str(args.replay) if args.replay else None,
              "frames": frames,
              "frame_anchor": f"0x{args.frame_anchor:08x}",
              "guards": rows}
    # --from-existing can recover the provenance from the replay session.
    run_session = args.out / "session.json"
    if run_session.is_file():
        run_meta = json.loads(run_session.read_text())
        result["recording"] = result["recording"] or run_meta.get("source_session")
        result["frames"] = result["frames"] or run_meta.get("input_frames")
    (args.out / "guards.json").write_text(json.dumps(result, indent=2) + "\n")

    def hx(value):
        return f"{value:>10x}" if isinstance(value, int) else f"{'—':>10}"

    def dec(value):
        return f"{value:>7}" if isinstance(value, int) else f"{'—':>7}"

    print(f"{'caller':>10} {'target':>10} {'frame':>7} {'SP+24':>10} "
          f"{'0800':>5} {'0200':>5} {'SP+132':>10} {'+1500':>10}")
    missing = 0
    for row in rows:
        if row["sp24"] is None:
            missing += 1
        print(f"{hx(row['caller'])} {hx(row['target'])} {dec(row['frame'])} "
              f"{hx(row['sp24'])} {str(row['guard_08000000']):>5} "
              f"{str(row['guard_02000000']):>5} {hx(row['actor'])} "
              f"{hx(row['actor_1500'])}")
    if not rows:
        print("No se capturó ningún retorno: el replay no alcanzó la ruta "
              "(revisa que use el build/plataforma donde se grabó).", file=sys.stderr)
        return 2
    if missing:
        print(f"{missing} retorno(s) sin campos de guarda: el binario es anterior "
              "a los campos nuevos y no dejó .ram junto al JSON. Recompila "
              "kofxi_boot con el código actual o conserva los .ram para el fallback.",
              file=sys.stderr)
        return 3
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
