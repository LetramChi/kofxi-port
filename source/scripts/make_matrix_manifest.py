#!/usr/bin/env python3
"""Write a compact, auditable manifest for a matrix run.

The matrix JSON that `scripts/run_f4_matrix.py` writes carries one `evidence` block per cell with the
paths of the base/candidate/compare artifacts of that run. Those captures are scratch: they are large,
they live outside the repository (or in `artifacts/` until they are cleaned) and they can be
regenerated from the spec with the documented command. What must survive is the **provenance** of the
run: which binary, spec and initial flash produced it, and the per-cell result. Without that nothing
distinguishes «the corpus passed with clang» from «the corpus passed with something else and the file
is named clang».

This writes that manifest. It does not copy captures and it does not invent results: every number
comes from the matrix JSON and every hash from the file as it is now, with the file's mtime recorded
so a reader can check that the binary predates the run it is being credited for.
"""
import argparse
import hashlib
import json
import os
from datetime import datetime, timezone
from pathlib import Path


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def file_identity(path):
    path = Path(path)
    if not path.is_file():
        raise SystemExit(f'falta {path}')
    stat = path.stat()
    return {'path': str(path), 'sha256': digest(path), 'bytes': stat.st_size,
            'mtime': datetime.fromtimestamp(stat.st_mtime, timezone.utc).isoformat()}


def cell_summary(cell):
    measured = cell.get('measured') or {}
    per_frame = measured.get('per_frame_fighter_ram') or {}
    return {'id': cell.get('id'), 'mechanic': cell.get('mechanic'), 'frames': cell.get('frames'),
            'scenario': cell.get('scenario'),
            'declared_boot_activated': (cell.get('declared') or {}).get('boot_activated'),
            'status': measured.get('status'), 'accepted': cell.get('accepted'),
            'sample_frames': measured.get('sample_frames'),
            'sample_state_first_divergence': measured.get('sample_state_first_divergence'),
            'observable_event_first_divergence': measured.get('observable_event_first_divergence'),
            'frame_cycle_difference_count': measured.get('frame_cycle_difference_count'),
            'per_frame_fighter_ram_equal': per_frame.get('equal'),
            'per_frame_fighter_ram_complete': per_frame.get('complete')}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--matrix', type=Path, required=True, help='JSON de la matriz corrida')
    parser.add_argument('--binary', type=Path, required=True, help='kofxi_boot usado en esa corrida')
    parser.add_argument('--spec', type=Path, required=True)
    parser.add_argument('--flash', type=Path, help='flash inicial que usan las celdas de versus')
    parser.add_argument('--provenance', default='reconstructed_after_capture_cleanup',
                        choices=['observed_during_run', 'reconstructed_after_capture_cleanup'],
                        help='observed_during_run solo si las identidades salen de los session.json '
                             'de la corrida, no de los ficheros de ahora')
    parser.add_argument('--run-identity', action='append', default=[],
                        help='identidad leida de un session.json de la corrida ("clave=valor"), '
                             'repetible')
    parser.add_argument('--note', help='que cambio respecto a la corrida anterior, en una linea')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()

    matrix = json.loads(args.matrix.read_text())
    # Todo lo de `current_files` es el estado de HOY. Si la limpieza de capturas ya ocurrio, estos
    # hashes no demuestran que la corrida usara esos ficheros: el mtime solo acota la posibilidad.
    current = {'matrix': file_identity(args.matrix), 'binary': file_identity(args.binary),
               'spec': file_identity(args.spec)}
    if args.flash:
        current['initial_flash'] = file_identity(args.flash)
    run_identity = dict(item.split('=', 1) for item in args.run_identity)
    cells = [cell_summary(cell) for cell in matrix['cases']]
    accepted = [cell for cell in cells if cell['accepted']]
    manifest = {
        'provenance': args.provenance,
        'provenance_note': (
            'observed_during_run: las identidades salen de los artefactos de la corrida.'
            if args.provenance == 'observed_during_run' else
            'Reconstruccion POSTERIOR: los hashes de `current_files` son de los ficheros de hoy y el '
            'mtime solo acota que el binario existia antes de la corrida; no hay identidad observada '
            'en el momento de la corrida porque las capturas por celda se limpiaron. Para proximas '
            'corridas, generar este manifiesto ANTES de limpiar, leyendo binary_sha256, '
            'initial_console_flash_sha256, commit y hashes de instrumentacion de cada scenario.json '
            '(run_recomp_versus.py los registra).'),
        'run': {'matrix_updated': matrix.get('updated'), 'cells': len(cells),
                'accepted': len(accepted), 'note': args.note},
        'run_identity': run_identity,
        'current_files': current,
        'scope': matrix.get('scope'),
        'split': matrix.get('split'),
        'limits': [
            'Cada celda compara su mitad base (KOFXI_C_FUNCS=none) contra su mitad candidata dentro '
            'del MISMO binario; con provenance reconstructed_after_capture_cleanup, la identidad de '
            'ese binario queda reconstruida, no observada.',
            'No se declara equivalencia de contexto CPU, RAM global, IRQ ni ciclos.',
            'Las capturas por celda no se versionan: son scratch y se regeneran con '
            'run_f4_matrix.py a partir del spec, que si esta versionado (hash arriba).',
        ],
        'cells': cells,
        'uncovered_conditions': matrix.get('uncovered_conditions'),
    }
    args.out.write_text(json.dumps(manifest, indent=2) + '\n')
    print(f'{args.out}: {len(cells)} celdas, {len(accepted)} aceptadas, provenance={args.provenance}, '
          f'binary_sha256_hoy={current["binary"]["sha256"][:16]}')


if __name__ == '__main__':
    main()
