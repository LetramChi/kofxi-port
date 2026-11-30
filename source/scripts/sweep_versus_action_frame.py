#!/usr/bin/env python3
"""Barrido de una ventana de frames sobre un escenario de versus ya escrito.

Sirve para preguntas de ventana («¿en que frames completa el cambio?»): toma un TOML base, mueve el
`at` de UNA accion a cada frame del rango pedido, corre el conductor de versus en cada uno y resume
**quien queda controlado** despues de una pulsacion de revelacion, leyendo la tabla de objetos
(`KOFXI_VERSUS_SAMPLE_OBJECTS=1`): el objeto cuya accion cambia justo despues de la pulsacion es el
que esta siendo controlado.

No interpreta: publica por frame el objeto y el `char_id` que ejecutan la revelacion, y deja el
veredicto a quien lea la tabla.
"""
import argparse
import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / 'scripts/run_recomp_versus.py'


def variant(base_text, action_index, at, buttons=None):
    """Mueve el `at` de la accion n-esima (0-based, en orden de aparicion) y, si se pide, sus botones."""
    out, seen, inside = [], -1, False
    for line in base_text.splitlines():
        if line.strip().startswith('[[actions]]'):
            inside, seen = True, seen + 1
        elif line.strip().startswith('[['):
            inside = False
        if inside and seen == action_index:
            if re.match(r'\s*at\s*=', line):
                line = re.sub(r'at\s*=\s*\d+', f'at = {at}', line)
            elif buttons is not None and re.match(r'\s*buttons\s*=', line):
                line = 'buttons = [' + ', '.join(f'"{name}"' for name in buttons) + ']'
        out.append(line)
    if seen < action_index:
        raise SystemExit(f'el escenario no tiene una accion con indice {action_index}')
    return '\n'.join(out) + '\n'


def analyze(directory, reveal_frame, window=12):
    """Resume quien ejecuta la revelacion; marca la captura como invalida si falta o esta truncada.

    F1 exige rechazar capturas truncadas en vez de leerlas como un resultado: una ventana de
    revelacion que no llega no es «no cambio de personaje».
    """
    events = directory / 'events.ndjson'
    if not events.is_file():
        return {'capture_valid': False, 'error': 'sin events.ndjson'}
    previous, rows = {}, []
    last_frame, truncated = None, False
    for line in events.open():
        if '"kind":"sample"' not in line:
            continue
        try:
            sample = json.loads(line)
        except ValueError:
            truncated = True
            break
        last_frame = sample['fight_frame']
        if reveal_frame - 2 <= sample['fight_frame'] <= reveal_frame + window:
            for obj in sample.get('objects', []):
                key = obj['object']
                action = obj['actionID']
                if key in previous and previous[key] != action:
                    rows.append({'object': obj['object'], 'char_id': obj['char_id'],
                                 'slot': obj.get('table_index'),
                                 'from_action': previous[key], 'to_action': action,
                                 'frame': sample['fight_frame']})
                previous[key] = action
    session = directory / 'scenario.json'
    status = json.loads(session.read_text()).get('status') if session.is_file() else None
    required = reveal_frame + window
    valid = (status == 'complete' and not truncated and last_frame is not None
             and last_frame >= required)
    return {'status': status, 'capture_valid': valid, 'truncated': truncated,
            'last_sample_frame': last_frame, 'required_frame': required, 'transitions': rows}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--action-index', type=int, default=2,
                        help='indice (0-based) de la accion cuyo `at` se mueve')
    parser.add_argument('--frames', required=True, help='lista "a:b" o "a,b,c"')
    parser.add_argument('--reveal-frame', type=int, required=True,
                        help='frame de la pulsacion de revelacion')
    parser.add_argument('--reveal-window', type=int, default=12)
    parser.add_argument('--buttons', default='',
                        help='botones separados por coma para la accion barrida (por defecto, los del escenario)')
    parser.add_argument('--out-root', type=Path, required=True)
    parser.add_argument('--duration', type=int,
                        help='frames de pelea a correr (por defecto, duration_frames del escenario)')
    parser.add_argument('--debris', type=Path, required=True,
                        help='donde dejar los escenarios generados y las corridas')
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/recomp/games/kofxi/kofxi_boot')
    parser.add_argument('--env', action='append', default=[],
                        help='K=V de instrumentacion, repetible (por defecto SAMPLE_OBJECTS)')
    parser.add_argument('--jobs', type=int, default=6)
    parser.add_argument('--report', type=Path, required=True)
    args = parser.parse_args()

    spec = args.frames.split(':')
    if len(spec) == 2:
        values = range(int(spec[0]), int(spec[1]) + 1)
    elif len(spec) == 3:
        values = range(int(spec[0]), int(spec[1]) + 1, int(spec[2]))
    else:
        values = [int(part) for part in args.frames.split(',')]
    base_text = args.base.read_text()
    args.debris.mkdir(parents=True, exist_ok=True)
    instrumentation = args.env or ['KOFXI_VERSUS_SAMPLE_OBJECTS=1']

    import os
    buttons = [name for name in args.buttons.split(',') if name] or None
    duration = args.duration
    if duration is None:
        match = re.search(r'^\s*duration_frames\s*=\s*(\d+)', base_text, re.M)
        if match is None:
            raise SystemExit('el escenario base no declara duration_frames; pasa --duration')
        duration = int(match.group(1))

    def one(frame):
        scenario = args.debris / f'frame-{frame}.toml'
        scenario.write_text(variant(base_text, args.action_index, frame, buttons))
        out = args.debris / f'run-{frame}'
        env = dict(os.environ)
        for item in instrumentation:
            key, _, value = item.partition('=')
            env[key] = value
        command = [sys.executable, str(RUNNER), '--scenario', str(scenario), '--frames',
                   str(duration), '--headless', '--out', str(out), '--binary', str(args.binary)]
        result = subprocess.run(command, cwd=ROOT, env=env, capture_output=True, text=True)
        row = {'x_plus_y_frame': frame, 'returncode': result.returncode,
               'stderr_tail': result.stderr.strip().splitlines()[-1] if result.stderr.strip() else ''}
        row.update(analyze(out, args.reveal_frame, args.reveal_window))
        return row

    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        rows = list(pool.map(one, values))
    rows.sort(key=lambda row: row['x_plus_y_frame'])
    valid_rows = [row for row in rows if row.get('capture_valid')]
    args.report.write_text(json.dumps({
        'base': str(args.base), 'reveal_frame': args.reveal_frame,
        'instrumentation': instrumentation, 'frames': list(values),
        'rows_valid': len(valid_rows), 'rows_total': len(rows), 'rows': rows}, indent=2) + '\n')
    for row in rows:
        if not row.get('capture_valid'):
            print(f"  x+y en {row['x_plus_y_frame']:>4}  CAPTURA INVALIDA "
                  f"(status={row.get('status')}, ultimo sample {row.get('last_sample_frame')}, "
                  f"se requeria {row.get('required_frame')}) — fuera de las conclusiones")
            continue
        transitions = row.get('transitions') or []
        summary = ','.join(f"{t['char_id']}@{t['frame']}:{t['from_action']}->{t['to_action']}"
                           for t in transitions) or '—'
        print(f"  x+y en {row['x_plus_y_frame']:>4}  controlado tras la revelacion: {summary}")
    print(f'  [{len(valid_rows)}/{len(rows)} capturas validas]')


if __name__ == '__main__':
    sys.exit(main())
