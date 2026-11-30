#!/usr/bin/env python3
"""Calibra los nombres de boton del escenario contra el juego, midiendo (no traduciendo tablas).

El conductor acepta los nombres canonicos (`lp`, `hp`, `blowback`, `lk`, `hk`); esta herramienta
comprueba la accion que produce cada uno: un pulso aislado desde neutral y la
accion resultante del actor, contrastada con las acciones conocidas de los normales (LP=89, LK=92,
HP=95, HK=98) y, para los pares, con quien queda controlado despues (el cambio de equipo mete al
tercer miembro, asi que una pulsacion de revelacion la ejecuta otro `char_id`).

Reutilizable cada vez que se dude del mapeo: es la unica medida que no depende de leer `aw_pad.cpp`.
"""
import argparse
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / 'scripts/run_recomp_versus.py'

TEMPLATE = """version = 1
seed = 1
duration_frames = 200
boot_timeout_frames = 12000

# Calibracion de botones: pulso aislado en el frame 20 desde neutral y dos pulsaciones de
# revelacion (100 y 160) para ver quien queda controlado si el candidato fuera un cambio de equipo.
[p1]
team = ["ash", "oswald", "shen-woo"]
order = "ABC"
leader = 1

[p2]
team = ["oswald", "terry", "ryo"]
order = "ABC"
leader = 1

[[actions]]
player = 1
at = 20
frames = 4
buttons = [{buttons}]

[[actions]]
player = 1
at = 100
frames = 3
buttons = ["lp"]

[[actions]]
player = 1
at = 160
frames = 3
buttons = ["hp"]
"""


def run(name, buttons, debris, binary):
    directory = debris / f'run-{name}'
    if directory.exists():
        return None
    scenario = debris / f'{name}.toml'
    scenario.write_text(TEMPLATE.format(buttons=', '.join(f'"{b}"' for b in buttons)))
    command = [sys.executable, str(RUNNER), '--scenario', str(scenario), '--frames', '200',
               '--headless', '--out', str(directory), '--binary', str(binary)]
    env = dict(os.environ)
    env['KOFXI_VERSUS_SAMPLE_RAM'] = '1'
    env['KOFXI_VERSUS_SAMPLE_OBJECTS'] = '1'
    subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True)
    return directory


def summarize(directory):
    samples = []
    for line in (directory / 'events.ndjson').open():
        if '"kind":"sample"' not in line:
            continue
        samples.append(json.loads(line))
    if not samples:
        return {'error': 'sin muestras'}
    actions, reveal = {}, {}
    for sample in samples:
        frame = sample['fight_frame']
        for player in sample.get('players', []):
            if player.get('player') == 1 and 18 <= frame <= 40:
                actions[sample['fight_frame']] = player.get('actionID')
        for obj in sample.get('objects', []):
            if 100 <= frame <= 106 and obj.get('char_id') is not None:
                reveal.setdefault((obj['char_id'], obj.get('table_index')),
                                  []).append((frame, obj.get('actionID')))
    first = [actions[f] for f in sorted(actions) if actions[f] not in (0, 87)]
    controller = {}
    for (char_id, slot), rows in reveal.items():
        for frame, action in rows:
            if action not in (0, 87) or True:
                controller.setdefault((char_id, slot), (frame, action))
    return {'press_actions': first[:6], 'objects_during_reveal': {f'{k[0]}#{k[1]}': v
                                                                  for k, v in sorted(controller.items())}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--debris', type=Path, required=True)
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/recomp/games/kofxi/kofxi_boot')
    parser.add_argument('--jobs', type=int, default=6)
    args = parser.parse_args()
    args.debris.mkdir(parents=True, exist_ok=True)

    names = ['lp', 'hp', 'blowback', 'lk', 'hk']
    candidates = [(name, [name]) for name in names]
    candidates += [(f'{a}+{b}', [a, b]) for i, a in enumerate(names) for b in names[i + 1:]]

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        directories = list(pool.map(lambda pair: run(pair[0].replace('+', ''), pair[1], args.debris,
                                                    args.binary), candidates))
    rows = []
    for (name, buttons), directory in zip(candidates, directories):
        entry = {'candidate': name, 'buttons': buttons}
        if directory is not None:
            entry.update(summarize(directory))
        rows.append(entry)
    print('candidato  acciones tras el pulso (P1)   objetos con accion en la revelacion')
    for row in rows:
        print(f"  {row['candidate']:>5}   {str(row.get('press_actions'))[:28]:28} "
              f"{json.dumps(row.get('objects_during_reveal', {}))[:70]}")
    args.report.write_text(json.dumps({'rows': rows}, indent=2) + '\n')


if __name__ == '__main__':
    sys.exit(main())
