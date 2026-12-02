#!/usr/bin/env python3
"""Build a replayable arcade session from a recorded run, with declared interventions.

`scripts/run_recomp_arcade.py --replay` replays a recorded session's own `inputs.csv` and takes
the instrumentation from the session's `instrumentation_environment`, so a variant of a recorded
run is expressed as a new session directory: the same flash and seed, a modified `inputs.csv`, and
the environment the variant needs. This writes that directory.

Two interventions cover the experiments in
`docs/research/runtime/f4-arcade-defeat-branch-2026-10-15.md`:

  --pin      "lado:frame:valor[;...]"  value handed to KOFXI_POINT_HEALTH (the active point's
                                       health word, dense from `frame`). Without it the session
                                       carries no instrumentation at all.
  --inert    "lado:frame"              from `frame` on, that side's pad reports nothing: buttons
                                       zeroed and the stick left centred. Used to stop a player
                                       from damaging the opponent (or from recovering) inside a
                                       fight, which is what makes the round end on the clock.

The output directory is a normal session for the runner (`--replay <out> --allow-binary-mismatch`):
the binary of the replay is the one in the build, not the recorded one.
"""
import argparse
import json
import shutil
from pathlib import Path

NEUTRAL_STICK = 128


def build(source, out, pin, inert_side, inert_frame):
    source = source.resolve()
    metadata = json.loads((source / 'session.json').read_text())
    flash = source / 'console-flash-initial.bin'
    inputs = source / 'inputs.csv'
    if not flash.is_file() or not inputs.is_file():
        raise SystemExit(f'{source}: falta console-flash-initial.bin o inputs.csv')
    header, rows = None, []
    changed = 0
    for line in inputs.read_text().splitlines():
        if line.startswith('#'):
            header = line
            continue
        if not line.strip():
            continue
        fields = line.split(',')
        frame = int(fields[0])
        if inert_side is not None and frame >= inert_frame:
            if inert_side == 1:
                fields[1] = '0'          # 1P buttons
                fields[4] = str(NEUTRAL_STICK)
                fields[5] = str(NEUTRAL_STICK)
            else:
                fields[8] = '0'          # 2P buttons
                fields[6] = str(NEUTRAL_STICK)
                fields[7] = str(NEUTRAL_STICK)
            changed += 1
        rows.append(','.join(fields))
    out = out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    (out / 'inputs.csv').write_text((header + '\n' if header else '') + '\n'.join(rows) + '\n')
    shutil.copyfile(flash, out / 'console-flash-initial.bin')
    metadata['instrumentation_environment'] = {'KOFXI_POINT_HEALTH': pin} if pin else {}
    metadata['source_session'] = str(source)
    (out / 'session.json').write_text(json.dumps(metadata, indent=2) + '\n')
    return changed


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--source', type=Path, required=True,
                        help='directorio de una Arcade run grabada (con session.json e inputs.csv)')
    parser.add_argument('--out', type=Path, required=True, help='directorio nuevo de la sesión')
    parser.add_argument('--pin', help='"lado:frame:valor" (KOFXI_POINT_HEALTH); sin él, sin control')
    parser.add_argument('--inert', help='"lado:frame": desde ese frame ese lado no pulsa nada')
    args = parser.parse_args()
    inert_side = inert_frame = None
    if args.inert:
        side, frame = args.inert.split(':')
        inert_side, inert_frame = int(side), int(frame)
        if inert_side not in (1, 2):
            raise SystemExit('--inert acepta lado 1 o 2')
    changed = build(args.source, args.out, args.pin, inert_side, inert_frame)
    print(f'{args.out}: {changed} frames con el lado {inert_side} inerte, pin={args.pin or "ninguno"}')


if __name__ == '__main__':
    main()
