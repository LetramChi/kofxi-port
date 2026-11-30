#!/usr/bin/env python3
"""Study Shen supercancel with explicit resource interventions in live frames."""
import argparse
import concurrent.futures
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from compare_recomp_projectile_c import compare, digest, load

ROOT = Path(__file__).resolve().parents[1]


def archive_events(artifact):
    manifest = []
    for relative in ('events.ndjson', 'uni-probe/events.ndjson'):
        source = artifact / relative
        if not source.exists():
            continue
        compressed = Path(str(source) + '.gz')
        expected = digest(source)
        size = source.stat().st_size
        with source.open('rb') as src, gzip.open(compressed, 'wb', compresslevel=6) as dst:
            shutil.copyfileobj(src, dst)
        with gzip.open(compressed, 'rb') as check:
            actual = hashlib.file_digest(check, 'sha256').hexdigest()
        if expected != actual:
            raise ValueError(f'Archive hash differs: {source}')
        manifest.append(dict(path=relative+'.gz', original_bytes=size,
                             decompressed_sha256=expected))
        source.unlink()
    if manifest:
        (artifact/'event-archives.json').write_text(json.dumps(manifest,indent=2)+'\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag', required=True, help='Unique artifact suffix')
    parser.add_argument('--reuse-complete', action='store_true')
    parser.add_argument('--player', type=int, choices=(1,2), default=1)
    args = parser.parse_args()
    if not args.tag or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-' for c in args.tag):
        raise ValueError('Invalid artifact tag')
    binary = ROOT/'build/recomp/games/kofxi/kofxi_boot'
    binary_hash = digest(binary)
    fixture = 'shen-supercancel-resources-111-112.toml' if args.player == 1 else 'shen-warmup-supercancel-p2-adelheid.toml'
    template = (ROOT/'recomp/scenarios'/fixture).read_text().rsplit('[[resource_controls]]',1)[0]
    prefix = 'f4-resource-frame' if args.player == 1 else 'f4-resource-frame-p2'
    cases = [(a,b) for a in (111,112,113) for b in (111,112,113)]
    with tempfile.TemporaryDirectory(prefix='kofxi-resource-grid-') as temp:
        def study(case):
            first, second = case
            key = f'{first}-{second}'
            scenario = Path(temp)/(key+'.toml')
            scenario.write_text(template+f'[[resource_controls]]\nplayer = {args.player}\nat = 2324\nfirst = {first}\nsecond = {second}\n')
            artifacts = [ROOT/f'artifacts/versus/{prefix}-{key}-{mode}-{args.tag}' for mode in ('base','c')]
            def run(mode, artifact):
                if artifact.exists():
                    if not args.reuse_complete:
                        raise ValueError(f'Artifact already exists: {artifact}')
                    meta, _, _, _ = load(artifact)
                    if meta['binary_sha256'] != binary_hash:
                        raise ValueError('Reuse requires the current binary')
                    return
                env = os.environ.copy()
                env.update(KOFXI_C_FUNCS='all', KOFXI_C_ACTION_CLASSIFICATION='1',
                           KOFXI_C_CANCEL_CLASSIFICATION='1', KOFXI_VERSUS_SAMPLE_OBJECTS='1')
                env.pop('KOFXI_C_RESOURCE_GATE',None)
                env.pop('KOFXI_UNI_OBJECT_TRACE_OFFSET',None)
                if mode == 'c': env['KOFXI_C_RESOURCE_GATE']='1'
                command = [sys.executable,str(ROOT/'scripts/run_recomp_versus.py'),
                           '--scenario',str(scenario),'--headless','--uni-probe',
                           str(ROOT/'rom_samples/personajes/0008_0002.UNI'),
                           '--uni-first','95','--uni-last','230','--out',str(artifact)]
                subprocess.run(command,env=env,cwd=ROOT,check=True,capture_output=True,text=True)
            with concurrent.futures.ThreadPoolExecutor(max_workers=2) as runs:
                futures = [runs.submit(run, mode, path) for mode,path in zip(('base','c'),artifacts)]
                for future in futures: future.result()
            if digest(binary) != binary_hash: raise ValueError('Binary changed during study')
            proof = compare(*artifacts,require_damage=True,gate_increment=True)
            observations = {}
            for mode,path in zip(('base','c'),artifacts):
                meta, _, samples, _ = load(path)
                if meta.get('resource_controls') != [dict(player=args.player,at=2324,first=first,second=second)]:
                    raise ValueError('Unexpected resource configuration')
                observations[mode] = [row['fight_frame'] for row in samples if row['players'][args.player-1]['actionID']==216]
            proof['super_action_frames']=observations
            proof['predicted_acceptance_from_injected_values']=first>=112 and second>=112
            expected = first >= 112 and second >= 112
            for mode, frames in observations.items():
                if bool(frames) != expected:
                    raise ValueError(f'Unexpected supercancel acceptance: {key} {mode}')
                if frames and frames[0] != 2326:
                    raise ValueError(f'Unexpected supercancel start: {key} {mode}: {frames[0]}')
            proof['acceptance_and_start_confirmed'] = True
            destination=ROOT/f'docs/research/runtime/{prefix}-{key}-{args.tag}.json'
            destination.write_text(json.dumps(proof,indent=2)+'\n')
            if proof['status'] != 'pass': raise ValueError(f'Boundary differs: {key}')
            for artifact in artifacts: archive_events(artifact)
            print(key,'PASS','super=',bool(observations['base']),flush=True)
            return key,dict(proof=str(destination.relative_to(ROOT)),super_observed=bool(observations['base']))
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
            results=dict(pool.map(study,cases))
    report=dict(status='PASS',binary_sha256=binary_hash,cases=results,shen_player=args.player,
                scope='One controlled Shen/Adelheid input sequence with resource intervention at +2324; not natural accumulation or global CPU/RAM/device equivalence.')
    (ROOT/f'docs/research/runtime/{prefix}-grid-{args.tag}.json').write_text(json.dumps(report,indent=2)+'\n')
    print('GRID PASS',flush=True)


if __name__ == '__main__':
    main()
