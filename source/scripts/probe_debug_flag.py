#!/usr/bin/env python3
"""Prueba A/B de una bandera de RAM en una pelea versus headless.

Corre el mismo escenario nativo (spec de versus) dos veces, sin y con una escritura
`KOFXI_RAM_POKE`, y compara por frame de pelea: vida, stun, guard, meter, accion, reloj y
timeover de ambos lados. Sirve para ver si una bandera del menu de debug
(0x8C35AB38/3C/40) o cualquier otra palabra de RAM cambia algo medible.

  python3 scripts/probe_debug_flag.py --spec SPEC.txt --poke '8C35AB3C:0x04000000:32@0+' \\
      [--also-poke '8C27CBA5:1:8@0+'] [--binary build/recomp-docker/games/kofxi/kofxi_boot]

`--also-poke` se aplica en AMBAS corridas (sirve para preparar el contexto, por ejemplo forzar
el lider). Varias escrituras se separan con `;`. El valor va en hex con 0x (sin prefijo se lee
en decimal). Un spec de ejemplo y los de las pruebas del 10-nov estan descritos en
docs/research/runtime/unlock-bosses-2026-11-10.md.
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIELDS = ('health', 'stun', 'guard', 'meter', 'actionID')


def run(binary, spec, poke, tag, work, max_frames):
    out = work / f'out_{tag}'
    save = work / f'save_{tag}'
    out.mkdir(parents=True)
    env = os.environ.copy()
    env.update(KOFXI_DECRYPTED_DIR=str(ROOT / 'decrypted'), KOFXI_SAVE_DIR=str(save),
               KOFXI_VERSUS_SPEC=str(spec), KOFXI_VERSUS_OUT=str(out))
    env.pop('KOFXI_CHEATS', None)
    if poke:
        env['KOFXI_RAM_POKE'] = poke
    else:
        env.pop('KOFXI_RAM_POKE', None)
    cmd = [str(binary), '--config', str(ROOT / 'recomp/games/kofxi/kofxi.toml'), '--no-audio',
           '--rtc-seed', '1', '--unthrottled', '--max-frames', str(max_frames)]
    log = (work / f'log_{tag}.txt').open('w')
    return subprocess.Popen(cmd, cwd=ROOT / 'recomp/games/kofxi', env=env, stdout=log, stderr=log), out


def samples(out):
    path = out / 'events.ndjson'
    if not path.is_file():
        return None, []
    ev = [json.loads(line) for line in path.open()]
    err = [e.get('message') for e in ev if e['kind'] == 'error']
    return err, [e for e in ev if e['kind'] == 'sample']


def row(e):
    r = {'clock': e['clock_real'], 'timeover': e['timeover']}
    for i, p in enumerate(e['players'], 1):
        for k in FIELDS:
            r[f'p{i}.{k}'] = p[k]
    return r


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--spec', type=Path, required=True)
    ap.add_argument('--poke', required=True, help="escritura de la bandera: 'addr:valor:bits@frame+'")
    ap.add_argument('--also-poke', default='', help='contexto aplicado en ambas corridas')
    ap.add_argument('--binary', type=Path, default=ROOT / 'build/recomp-docker/games/kofxi/kofxi_boot')
    ap.add_argument('--max-frames', type=int, default=11500)
    args = ap.parse_args()
    with tempfile.TemporaryDirectory(prefix='flagprobe-') as tmp:
        work = Path(tmp)
        join = lambda a, b: ';'.join(x for x in (a, b) if x)
        pa, oa = run(args.binary, args.spec, args.also_poke, 'A', work, args.max_frames)
        pb, ob = run(args.binary, args.spec, join(args.also_poke, args.poke), 'B', work, args.max_frames)
        pa.wait(), pb.wait()
        ea, sa = samples(oa)
        eb, sb = samples(ob)
        if not sa or not sb:
            sys.exit(f'sin muestras (A: {ea}, B: {eb}); revisa {work}/log_*.txt')
        diffs = []
        for a, b in zip(sa, sb):
            ra, rb = row(a), row(b)
            changed = {k: (ra[k], rb[k]) for k in ra if ra[k] != rb[k]}
            if changed:
                diffs.append((a['fight_frame'], changed))
        print(f'muestras A={len(sa)} B={len(sb)}; frames con diferencias: {len(diffs)}')
        for ff, changed in diffs[:12]:
            print(f'  fight_frame {ff}: ' + ', '.join(f'{k} {v[0]}->{v[1]}' for k, v in changed.items()))
        if not diffs:
            print('SIN DIFERENCIAS medibles en este escenario (no prueba que la bandera sea inerte en otros).')


if __name__ == '__main__':
    main()
