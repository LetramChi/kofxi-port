#!/usr/bin/env python3
"""Run the F4 mechanic matrix: scenario -> base/candidate differential -> matrix row.

The matrix exists to decide *acceptance for activation*, not to accumulate evidence:
every row separates what the run measured (base vs candidate, compared by
scripts/compare_recomp_manual_c.py) from what the spec declares about the candidate
module's integration state. A cell that does not declare `boot_activated` and
`callees_still_original` is rejected instead of silently recorded as accepted.
"""
import argparse
import json
import os
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSUS = ROOT / 'scripts' / 'run_recomp_versus.py'
COMPARE = ROOT / 'scripts' / 'compare_recomp_manual_c.py'
DEFAULT_MATRIX = ROOT / 'docs/research/runtime/f4-mechanic-matrix.json'

REQUIRED_DECLARED = ('boot_activated', 'callees_still_original')
# Instrumentation must be identical on both sides or the differential is not readable:
# `instrumentation_env` applies to base and candidate, `candidate_env` only to the candidate.
VOLATILE = ('cycles', 'pc', 'pc_context', 'caller_return', 'event_index')


def load_spec(path):
    try:
        import tomllib
    except ModuleNotFoundError:  # Python < 3.11
        import tomli as tomllib
    with path.open('rb') as handle:
        return tomllib.load(handle)


def validate(cell, seen):
    name = cell.get('id')
    for field in ('id', 'mechanic', 'condition', 'scenario', 'frames'):
        if not cell.get(field):
            raise SystemExit(f'celda sin {field!r}: {cell}')
    if name in seen:
        raise SystemExit(f'id repetido en el spec: {name}')
    seen.add(name)
    for field in REQUIRED_DECLARED:
        if field not in cell:
            raise SystemExit(
                f'celda {name}: falta la declaración {field!r}. La matriz registra el estado de '
                'integración; sin declararlo no se puede aceptar la fila.')
    scenario = ROOT / cell['scenario']
    if not scenario.is_file():
        raise SystemExit(f'celda {name}: escenario inexistente {scenario}')
    return scenario


def run(command, env=None, allow_failure=False):
    """Run a step. allow_failure exists for the comparator, whose exit 1 IS the
    differential verdict (`status: fail` with a valid JSON): aborting there would
    discard the evidence of rejection and every row already produced in the batch."""
    full = os.environ.copy()
    for key in list(full):
        if key.startswith('KOFXI_') and key != 'KOFXI_DECRYPTED_DIR':
            full.pop(key)
    full.update(env or {})
    done = subprocess.run(command, cwd=ROOT, env=full, capture_output=True, text=True)
    if done.returncode and not allow_failure:
        sys.stderr.write(done.stdout[-2000:] + done.stderr[-2000:])
        raise SystemExit(f'falló: {" ".join(str(part) for part in command)}')
    return done.returncode, done.stdout


def rel(path):
    """Repo-relative when inside the checkout; absolute otherwise (reused runs and
    negative controls can live outside, and a lost path is worse than a long one)."""
    candidate = Path(path)
    try:
        return str(candidate.relative_to(ROOT))
    except ValueError:
        return str(candidate)


def measured(compare_json):
    data = json.loads(Path(compare_json).read_text())
    keys = ('status', 'sample_frames', 'sample_state_first_divergence',
            'observable_event_first_divergence', 'fighter_object_ram',
            'per_frame_fighter_ram', 'frame_cycle_difference_count',
            'frame_cycle_delta_min', 'frame_cycle_delta_max',
            'first_guest_cycle_difference', 'first_pc_context_difference',
            'manual_c_functions_entered', 'source_identity', 'scope',
            'unverified_observations')
    row = {key: data.get(key) for key in keys}
    row['limits'] = data.get('scope')
    return row


def write_matrix(path, spec, rows, order):
    existing = json.loads(path.read_text()) if path.is_file() else {}
    cases = {case['id']: case for case in existing.get('cases', [])}
    cases.update({row['id']: row for row in rows})
    payload = {
        'scope': spec.get('matrix_scope', existing.get('scope', '')),
        'updated': datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
        'split': {
            'measured': 'lo que comparó scripts/compare_recomp_manual_c.py en base vs candidato',
            'declared': 'estado de integración declarado por el spec; no lo mide esta corrida',
        },
        'cases': [cases[key] for key in order if key in cases]
                  + [case for key, case in cases.items() if key not in order],
        'uncovered_conditions': spec.get('uncovered_conditions', existing.get('uncovered_conditions', [])),
    }
    path.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + '\n')
    tsv = path.with_suffix('.tsv')
    header = ('id\tmechanic\tcondition\tcharacters\tframes\tstatus\tdomain\tcallees_original\t'
              'boot_activated\ttemporal\tirq_directed\tscenario\tcompare')
    lines = []
    for case in payload['cases']:
        dec, meas = case.get('declared', {}), case.get('measured', {})
        lines.append('\t'.join(str(value) for value in (
            case['id'], case.get('mechanic', ''), case.get('condition', ''),
            case.get('characters', ''), case.get('frames', ''), meas.get('status', 'not_run'),
            case.get('domain', ''), ','.join(dec.get('callees_still_original', [])) or 'none',
            dec.get('boot_activated'), ','.join(dec.get('temporal_coverage', [])),
            dec.get('irq_directed'), case.get('scenario', ''),
            case.get('evidence', {}).get('compare', ''))))
    tsv.write_text(header + '\n' + '\n'.join(lines) + '\n')
    return payload


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--spec', type=Path, required=True)
    parser.add_argument('--matrix', type=Path, default=DEFAULT_MATRIX)
    parser.add_argument('--out-root', type=Path, default=ROOT / 'artifacts/versus')
    # Run every cell against another build of the same game: this is how the interpreter-free
    # binary is put through the accepted corpus (F6), instead of testing it on one scenario.
    parser.add_argument('--binary', type=Path, default=None,
                        help='binario kofxi_boot a usar en las dos mitades de cada celda')
    parser.add_argument('--only', help='ejecutar sólo esta celda')
    parser.add_argument('--dry-run', action='store_true', help='validar el spec sin ejecutar')
    args = parser.parse_args()
    binary_args = ['--binary', str(args.binary)] if args.binary else []

    spec = load_spec(args.spec)
    cells, seen = [], set()
    for cell in spec.get('cell', []):
        validate(cell, seen)
        if not args.only or cell['id'] == args.only:
            cells.append(cell)
    if not cells:
        raise SystemExit('el spec no aporta celdas que ejecutar')

    # The base side must say which configuration it is: with the request tramo active by default,
    # a base without KOFXI_C_FUNCS is no longer the translated baseline. `base_env` declares it,
    # and the spec sets KOFXI_C_FUNCS=none there. A candidate that wants the default boot names
    # the same four overrides explicitly, because the comparator reads the candidate's
    # KOFXI_C_FUNCS out of the run metadata to check which manual C functions were entered.
    base_env = spec.get('base_env', {})
    stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')
    rows = []
    order = [cell['id'] for cell in cells]
    verdicts = []
    for cell in cells:
        scenario = ROOT / cell['scenario']
        frames = int(cell['frames'])
        base = (ROOT / cell['base_dir'] if cell.get('base_dir')
                else args.out_root / f"{cell['id']}-{stamp}-base")
        cand = (ROOT / cell['candidate_dir'] if cell.get('candidate_dir')
                else args.out_root / f"{cell['id']}-{stamp}-cand")
        common = ['--scenario', str(scenario), '--frames', str(frames), '--headless']
        # A cell can arm the UNI probe on both sides (`uni_probe`): the runner builds a per-run
        # `uni-probe/` directory, so each side gets its own event log and the comparator compares
        # the probe stream - collisions, combat counters, action writes - instead of the
        # versus-level events only. That is what verifies a contact condition, not just player RAM.
        if cell.get('uni_probe'):
            common += ['--uni-probe', str(ROOT / cell['uni_probe']),
                       '--uni-first', str(int(cell.get('uni_first', 0))),
                       '--uni-last', str(int(cell.get('uni_last', frames - 1)))]
        command_base = [sys.executable, str(VERSUS), *common, '--out', str(base), *binary_args]
        command_cand = [sys.executable, str(VERSUS), *common, '--out', str(cand), *binary_args]
        compare_out = args.out_root / f"{cell['id']}-{stamp}-compare.json"
        command_compare = [sys.executable, str(COMPARE), str(base), str(cand),
                           '--out', str(compare_out),
                           '--function', cell.get('function', 'uni_normal_attack_is_far'),
                           '--address', cell.get('address', '0x8c07ff10')]
        if args.dry_run:
            print(f"[dry-run] {cell['id']}: {frames} frames, candidato {cell.get('candidate_env')}")
            print('  base :', ' '.join(str(part) for part in command_base))
            print('  cand :', ' '.join(str(part) for part in command_cand))
            print('  cmp  :', ' '.join(str(part) for part in command_compare))
            rows.append({'id': cell['id'], 'mechanic': cell['mechanic'],
                         'condition': cell['condition'], 'characters': cell.get('characters', ''),
                         'frames': frames, 'scenario': cell['scenario'],
                         'declared': {key: cell[key] for key in REQUIRED_DECLARED},
                         'measured': {'status': 'not_run'}})
            continue

        print(f'[{cell["id"]}] base…', flush=True)
        if not cell.get('base_dir'):
            run(command_base, base_env | cell.get('instrumentation_env', {}))
        print(f'[{cell["id"]}] candidato…', flush=True)
        if not cell.get('candidate_dir'):
            run(command_cand,
                base_env | cell.get('instrumentation_env', {}) | cell.get('candidate_env', {}))
        print(f'[{cell["id"]}] comparación…', flush=True)
        rc, _ = run(command_compare, allow_failure=True)
        if not compare_out.is_file():
            raise SystemExit(f'celda {cell["id"]}: el comparador no dejó JSON (rc={rc})')
        try:
            json.loads(compare_out.read_text())
        except json.JSONDecodeError as error:
            raise SystemExit(f'celda {cell["id"]}: JSON inválido en {compare_out}: {error}')
        row = {
            'id': cell['id'],
            'mechanic': cell['mechanic'],
            'condition': cell['condition'],
            'characters': cell.get('characters', ''),
            'frames': frames,
            'scenario': cell['scenario'],
            'candidate_env': cell.get('candidate_env', {}),
            'base_env': base_env,
            'declared': {key: cell[key] for key in REQUIRED_DECLARED}
                        | {'temporal_coverage': cell.get('temporal_coverage', []),
                           'irq_directed': cell.get('irq_directed', False),
                           'notes': cell.get('notes', '')},
            'measured': measured(compare_out),
            'evidence': {'base': rel(base),
                         'candidate': rel(cand),
                         'compare': rel(compare_out)},
        }
        # A row is accepted only when the differential matched AND the module is active
        # in boot; today nothing is activated, so every row stays unaccepted by design.
        row['accepted'] = bool(row['measured']['status'] == 'pass'
                               and row['declared']['boot_activated'])
        print(f"[{cell['id']}] {row['measured']['status']} | aceptado={row['accepted']}")
        rows.append(row)
        verdicts.append(row['measured']['status'] == 'pass')
        # Persist after every cell: a later execution error must not erase rows already
        # produced, and a rejected row is evidence, not a reason to discard the batch.
        write_matrix(args.matrix, spec, rows, order)

    if args.dry_run:
        print(f"\n[dry-run] {len(rows)} celdas válidas; no se ejecuta ni se escribe la matriz")
        return 0
    payload = write_matrix(args.matrix, spec, rows, order)
    accepted = sum(1 for case in payload['cases'] if case.get('accepted'))
    failed = sum(1 for verdict in verdicts if not verdict)
    print(f"\nfilas: {len(payload['cases'])} | aceptadas (diferencial + boot): {accepted}")
    print(f"matriz: {args.matrix}")
    if failed:
        print(f"diferenciales fallidos en esta tanda: {failed}", file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
