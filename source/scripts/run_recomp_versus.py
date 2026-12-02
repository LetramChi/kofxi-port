#!/usr/bin/env python3
"""Launch isolated offline KOF XI versus scenarios through ordinary pad input."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tomllib

ROOT = Path(__file__).resolve().parents[1]
ROSTER = ('ash oswald shen-woo elisabeth duo-lon benimaru terry kim duck-king ryo yuri king '
          'b-jenet gato tizoc ralf clark whip athena kensou momoko vanessa blue-mary ramon '
          'malin kasumi eiji k-prime kula maxima kyo iori shingo gai hayate adelheid silber '
          'jyazu shion magaki').split()
ALIASES = {"k'": 'k-prime', 'k': 'k-prime', 'shen': 'shen-woo', 'mary': 'blue-mary',
           'jenet': 'b-jenet', 'duck': 'duck-king', 'duolon': 'duo-lon'}
# Nombres canonicos de KOF XI. Los bits son los del adaptador DC que consume AwPad.
# lp=boton fisico 1/A, hp=2/C, blowback=3/E, lk=4/B, hk=5/D, coin=moneda.
BITS = {'blowback': 0, 'hp': 1, 'lp': 2, 'start': 3, 'up': 4, 'down': 5,
        'left': 6, 'right': 7, 'hk': 9, 'lk': 10, 'coin': 11,
        'light_punch': 2, 'heavy_punch': 1, 'light_kick': 10, 'heavy_kick': 9}

def integer(value, name, low, high):
    if type(value) is not int or not low <= value <= high:
        raise ValueError(f'{name}: debe ser un entero entre {low} y {high}')
    return value

def team(value):
    if isinstance(value, str): value = value.split(',')
    if not isinstance(value, list) or len(value) != 3:
        raise ValueError('Cada equipo debe tener tres personajes')
    result = []
    for name in value:
        if not isinstance(name, str): raise ValueError('Nombre de personaje inválido')
        name = name.strip().lower().replace('_', '-').replace(' ', '-')
        name = ALIASES.get(name, name)
        if name not in ROSTER: raise ValueError(f'Personaje desconocido: {name}; usa --list-characters')
        result.append(ROSTER.index(name))
    if len(set(result)) != 3: raise ValueError('No se permiten personajes repetidos en un equipo')
    return result

def order(value):
    if isinstance(value, str): value = list(value.upper())
    if not isinstance(value, list) or sorted(value) != ['A', 'B', 'C']:
        raise ValueError('El orden debe ser una permutación de ABC')
    return ['ABC'.index(v) for v in value]

def buttons(value):
    if isinstance(value, str): value = value.lower().split('+')
    if not isinstance(value, list) or not value: raise ValueError('buttons debe contener botones')
    held = 0
    for button in value:
        if button not in BITS: raise ValueError(f'Botón desconocido: {button}; usa lp/hp/blowback/lk/hk/coin')
        held |= 1 << BITS[button]
    for a, b in [('up','down'), ('left','right')]:
        if held & (1 << BITS[a]) and held & (1 << BITS[b]):
            raise ValueError(f'Direcciones incompatibles: {a}+{b}')
    return held

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--scenario', type=Path, help='Escenario TOML')
    p.add_argument('--player1', help='Tres personajes separados por comas')
    p.add_argument('--player2', help='Tres personajes separados por comas')
    p.add_argument('--order1', help='Orden ABC, BAC, etc.')
    p.add_argument('--order2', help='Orden ABC, BAC, etc.')
    p.add_argument('--leader1', type=int, help='Slot original 1, 2 o 3')
    p.add_argument('--leader2', type=int, help='Slot original 1, 2 o 3')
    p.add_argument('--frames', type=int, help='Duración desde la pelea lista')
    p.add_argument('--boot-timeout', type=int)
    p.add_argument('--seed', type=int)
    p.add_argument('--uni-probe', type=Path, help='UNI original para capturar lecturas')
    p.add_argument('--uni-first', type=int, default=0)
    p.add_argument('--uni-last', type=int, default=100)
    p.add_argument('--headless', action='store_true')
    p.add_argument('--dump-ta', type=Path,
                   help='Captura visual del render (.ta): se puede renderizar '
                        'sin ventana con kofxi_render_capture')
    p.add_argument('--dump-ta-at-frame', type=int, default=0,
                   help='Captura el primer render en ese frame o despues')
    p.add_argument('--out', type=Path, help='Directorio nuevo para artefactos')
    p.add_argument('--binary', type=Path, default=ROOT/'build/recomp/games/kofxi/kofxi_boot')
    p.add_argument('--dry-run', action='store_true', help='Preparar archivos sin lanzar el juego')
    p.add_argument('--list-characters', action='store_true')
    args = p.parse_args()
    if args.list_characters:
        print('\n'.join(f'{i:2}: {name}' for i, name in enumerate(ROSTER)))
        return 0
    cfg = {}
    if args.scenario:
        with args.scenario.open('rb') as f: cfg = tomllib.load(f)
    if cfg.get('version', 1) != 1: raise ValueError('Versión de escenario desconocida')
    unknown = set(cfg) - {'version','p1','p2','duration_frames','boot_timeout_frames','seed','actions','captures','resource_controls','health','cpu','clock','flags'}
    if unknown: raise ValueError(f'Campos desconocidos: {sorted(unknown)}')
    duration = integer(args.frames if args.frames is not None else cfg.get('duration_frames', 3600), 'frames', 1, 1000000)
    timeout = integer(args.boot_timeout if args.boot_timeout is not None else cfg.get('boot_timeout_frames', 12000), 'boot-timeout', 1, 1000000)
    seed = integer(args.seed if args.seed is not None else cfg.get('seed', 1), 'seed', 0, 0xFFFFFFFF)
    teams, orders, leaders = [], [], []
    for side in (1,2):
        player = cfg.get(f'p{side}', {})
        if not isinstance(player, dict) or set(player) - {'team','order','leader'}:
            raise ValueError(f'p{side}: campos inválidos')
        teams.append(team(getattr(args, f'player{side}') or player.get('team', 'ash,oswald,shen-woo' if side == 1 else 'kim,terry,ryo')))
        orders.append(order(getattr(args, f'order{side}') or player.get('order', 'ABC')))
        leader = getattr(args, f'leader{side}')
        leaders.append(integer(leader if leader is not None else player.get('leader',1), f'leader{side}',1,3)-1)
    for field in ('actions', 'captures', 'resource_controls', 'health', 'cpu', 'flags'):
        if not isinstance(cfg.get(field, []), list) or any(not isinstance(row, dict) for row in cfg.get(field, [])):
            raise ValueError(f'{field}: debe ser una lista de tablas TOML')
    rows = ['KOFXI_VERSUS_1', f'limits {duration} {timeout} {int(not args.headless)}']
    for side in range(2):
        rows.append('team ' + ' '.join(map(str,[side,*teams[side],*orders[side],leaders[side]])))
    for action in cfg.get('actions', []):
        if set(action) - {'player','at','frames','buttons'}: raise ValueError('Campos de acción desconocidos')
        side = integer(action.get('player'), 'action.player',1,2)-1
        at = integer(action.get('at'), 'action.at',0,duration-1)
        frames = integer(action.get('frames',8), 'action.frames',1,duration-at)
        rows.append(f'action {side} {at} {frames} {buttons(action.get("buttons"))}')
    controls_seen = set()
    for control in cfg.get('resource_controls', []):
        if set(control) - {'address'} != {'player','at','first','second'}:
            raise ValueError('resource_controls: requiere player/at/first/second [y address]')
        side = integer(control['player'], 'resource.player',1,2)-1
        at = integer(control['at'], 'resource.at',0,duration-1)
        first = integer(control['first'], 'resource.first',0,0xFFFFFFFF)
        second = integer(control['second'], 'resource.second',0,0xFFFFFFFF)
        address = integer(control.get('address', 0x8C27CBDC), 'resource.address',0x8C000000,0x8DFFFFFC)
        if (side,at) in controls_seen: raise ValueError('Control de recursos repetido')
        controls_seen.add((side,at))
        rows.append(f'resources {side} {at} {first} {second} {address}')
    for control in cfg.get('health', []):
        if set(control) != {'player','at','value'}:
            raise ValueError('health: requiere player/at/value')
        side = integer(control['player'], 'health.player',1,2)-1
        at = integer(control['at'], 'health.at',0,duration-1)
        value = integer(control['value'], 'health.value',0,0xFFFF)
        if (side,at) in controls_seen: raise ValueError('Control de salud repetido')
        controls_seen.add((side,at))
        rows.append(f'health {side} {at} {value}')
    for control in cfg.get('cpu', []):
        if set(control) != {'player','at'}:
            raise ValueError('cpu: requiere player/at')
        side = integer(control['player'], 'cpu.player',1,2)-1
        at = integer(control['at'], 'cpu.at',0,duration-1)
        if (side,at) in controls_seen: raise ValueError('Control de CPU repetido')
        controls_seen.add((side,at))
        rows.append(f'cpu {side} {at}')
    for control in cfg.get('clock', []):
        if set(control) - {'at','value','hold','boot_at','rearm'} or not {'at','value'} <= set(control):
            raise ValueError('clock: requiere at/value y admite hold/boot_at/rearm')
        at = integer(control['at'], 'clock.at',0,duration-1)
        value = integer(control['value'], 'clock.value',0,0xFFFF)
        hold = 1 if control.get('hold') else 0
        # `boot_at` es un frame ABSOLUTO de invitado: el control empieza a
        # aplicarse en la fase de seleccion, antes de que exista pelea.  Hace
        # falta para los personajes cuya entrada tarda mas que los 99 segundos
        # del reloj de ronda (K').
        boot_at = ''
        if 'boot_at' in control:
            boot_at = str(integer(control['boot_at'], 'clock.boot_at',0,timeout+duration+2))
        # `rearm` deja correr el reloj y lo repone SOLO cuando se agota, en vez
        # de sostenerlo: hace falta para los personajes cuya entrada espera a
        # que el reloj de ronda llegue a 0 (K', opcode A075).
        rearm = 1 if control.get('rearm') else 0
        if ('clock',at) in controls_seen: raise ValueError('Control de reloj repetido')
        controls_seen.add(('clock',at))
        rows.append(f'clock {at} {value} {hold} {boot_at} {rearm}'.rstrip())
    for control in cfg.get('flags', []):
        if set(control) != {'at','clear'}:
            raise ValueError('flags: requiere at/clear')
        at = integer(control['at'], 'flags.at',0,duration-1)
        clear = integer(control['clear'], 'flags.clear',0,0xFFFFFFFF)
        rows.append(f'flags {at} {clear}')
    labels = set()
    for capture in cfg.get('captures', []):
        if set(capture) - {'at','label'}: raise ValueError('Campos de captura desconocidos')
        at = integer(capture.get('at'), 'capture.at',0,duration-1)
        label = capture.get('label',str(at))
        if not isinstance(label,str) or not label or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-' for c in label):
            raise ValueError('capture.label: usa letras ASCII, números, guion o subrayado')
        if (at,label) in labels: raise ValueError('Captura repetida')
        labels.add((at,label))
        rows.append(f'capture {at} {label}')
    probe_meta = None
    if args.uni_probe:
        integer(args.uni_first, 'uni-first', 0, duration-1)
        integer(args.uni_last, 'uni-last', args.uni_first+1, duration-1)
        sys.path.insert(0, str(ROOT/'src'))
        from pal_uni_parser import UNIFile
        uni_raw = args.uni_probe.read_bytes()
        parsed_uni = UNIFile.parse(uni_raw)
        probe_meta = dict(uni=str(args.uni_probe.resolve()),
                          uni_sha256=hashlib.sha256(uni_raw).hexdigest(), sections={},
                          relative_first=args.uni_first, relative_last=args.uni_last)
    binary = args.binary.resolve()
    if not binary.is_file(): raise ValueError(f'Falta {binary}; ejecuta make recomp-build')
    stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')
    out = (args.out or ROOT/'artifacts/versus'/stamp).resolve()
    out.mkdir(parents=True, exist_ok=False)
    save = out/'save'; save.mkdir()
    shutil.copyfile(ROOT/'recomp/defaults/kofxi_unlocked_console_flash.bin',out/'console-flash.bin')
    # An erased board flash is seeded from the same baseline for every launch.
    # Do not copy mutable saves from a previous manual session.
    (save/'aw_bios_flash.bin').write_bytes(b'\xff' * 0x20000)
    spec = out/'scenario.native'; spec.write_text('\n'.join(rows)+'\n')
    command = [str(binary),'--config',str(ROOT/'recomp/games/kofxi/kofxi.toml'),
               '--rtc-seed',str(seed),'--max-frames',str(timeout+duration+2),
               '--flash',str(out/'console-flash.bin'),'--dump-flash',str(out/'console-flash-final.bin'),
               '--report',str(out/'report.txt')]
    command.append('--no-audio' if args.headless else '--window')
    if args.dump_ta:
        command += ['--dump-ta', str(args.dump_ta),
                    '--dump-ta-at-frame', str(args.dump_ta_at_frame)]
        # El volcado de VRAM del instante de la captura lo escribe el propio
        # binario junto a la captura (<captura>.vram). El flag --dump-vram sólo
        # activa esa escritura, pero además dispara un volcado final al
        # terminar la run: si pointed al mismo sitio, machacaba el VRAM de la
        # captura con el del final (texturas ya sustituidas) y el render
        # salía con los sprites hecha pedazos. Se le da otra ruta.
        command += ['--dump-vram', str(args.dump_ta) + '.end.vram']
    env = os.environ.copy()
    for key in list(env):
        if key.startswith('KOFXI_') and key not in (
                'KOFXI_DECRYPTED_DIR', 'KOFXI_C_FUNCS', 'KOFXI_C_ACTION_CLASSIFICATION', 'KOFXI_C_CANCEL_CLASSIFICATION', 'KOFXI_C_RESOURCE_GATE', 'KOFXI_C_SEC4_A000', 'KOFXI_C_SEC4_CREATION_CALLERS', 'KOFXI_C_CREATION_CHAIN', 'KOFXI_UNI_ENTRY_SNAPSHOT_PC',
                'KOFXI_C_ENTRY_CAPTURE', 'KOFXI_C_DAMAGE_TRACE', 'KOFXI_COMBAT_SCALE_ENTRY_CAPTURE',
                'KOFXI_COMBAT_BUCKET_ENTRY_CAPTURE', 'KOFXI_VERSUS_READINESS_TRACE', 'KOFXI_VERSUS_SAMPLE_RAM',
                'KOFXI_VERSUS_SAMPLE_OBJECTS',
                'KOFXI_UNI_OBJECT_TRACE_OFFSET', 'KOFXI_UNI_TEAM_RESOURCE_TRACE',
                'KOFXI_UNI_TEAM_RESOURCE_OFFSETS',
                'KOFXI_VERSUS_SELECTOR_FLAGS', 'KOFXI_UNI_ACTION_SELECTOR_TRACE',
                # Cheats de entrenamiento opt-in: una corrida que los activa no es un control.
                'KOFXI_CHEATS', 'KOFXI_CHEAT_TRACE',
                'KOFXI_REMATCH_TRACE', 'KOFXI_REMATCH_SCENE', 'KOFXI_REMATCH_KO_TRACE',
                'KOFXI_REMATCH_SKIP_ENTRY', 'KOFXI_REMATCH_A_SELECT', 'KOFXI_REMATCH_AT_KO',
                'KOFXI_REMATCH_AT_KO_RESTORE', 'KOFXI_REMATCH_308_TIMER',
                'KOFXI_REMATCH_CREDIT_OVERRIDE', 'KOFXI_REMATCH_CREDIT_BASE',
                'KOFXI_REMATCH_FREE_PLAY', 'KOFXI_REMATCH_LEGACY_030A',
                'KOFXI_RAM_TRACE', 'KOFXI_RAM_POKE', 'KOFXI_RAM_WATCH',
                'KOFXI_RAM_WATCH_FROM',
                'KOFXI_STATE_HASH', 'KOFXI_STATE_HASH_EVERY',
                'KOFXI_STATE_HASH_FROM', 'KOFXI_STATE_HASH_TO',
                'KOFXI_ACTION_CANDIDATE_CALL_TRACE',
                'KOFXI_UNI_TRACE_CALLS', 'KOFXI_UNI_CALLS_ONLY',
                'KOFXI_UNI_SEC10_INDEX_TRACE', 'KOFXI_UNI_EXTRA_INDEX_TRACE',
                'KOFXI_UNI_WATCH_WORDS', 'KOFXI_UNI_READ_RANGE',
                'KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT',
                'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO',
                'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4',
                'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET',
                'KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER',
                'KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT',
                'KOFXI_UNI_TRACE_CALL_RETURN_CALLER',
                'KOFXI_UNI_STATE_INDEX_TRACE', 'KOFXI_UNI_CLOCK_TRACE', 'KOFXI_UNI_SEC4_TRACE', 'KOFXI_UNI_ANIM_TRACE', 'KOFXI_UNI_SELECTOR_TRACE',
                # A versus run can arm the probe with a prepared directory (synthetic sections +
                # window.txt) instead of a .UNI file, which is how the movement batch traces the
                # state writes without the original capture set.
                'KOFXI_UNI_PROBE_DIR', 'KOFXI_UNI_RELATIVE', 'KOFXI_UNI_FORCE_ABSOLUTE',
                'KOFXI_UNI_ENTRY_SNAPSHOT_COUNT'):
            env.pop(key)
    env.update(KOFXI_SAVE_DIR=str(save),KOFXI_VERSUS_SPEC=str(spec),KOFXI_VERSUS_OUT=str(out))
    # El binario compilado dentro del contenedor hornea /work/recomp/../decrypted;
    # fuera de Docker hay que apuntarlo al directorio del repo o el juego arranca
    # sin cartucho y el versus muere con "boot timeout" sin llegar a selección.
    decrypted = Path(env.get('KOFXI_DECRYPTED_DIR', ROOT / 'decrypted')).resolve()
    if not (decrypted / 'ax3201p01.fmem1.dec').is_file():
        raise ValueError(f'Falta {decrypted / "ax3201p01.fmem1.dec"}; define KOFXI_DECRYPTED_DIR')
    env['KOFXI_DECRYPTED_DIR'] = str(decrypted)
    with binary.open('rb') as binary_file:
        binary_hash = hashlib.file_digest(binary_file, 'sha256').hexdigest()
    if probe_meta is not None:
        probe = out/'uni-probe'; probe.mkdir()
        # Sec1/2/3: el observador necesita el contenido para reconocer la
        # firma en RAM y poder nombrar las lecturas (los contratos de payload
        # de Sec2 y Sec3 son los que faltaban por observar).
        for sid in (1, 2, 3, 4, 5, 10, 11, 19):
            section = parsed_uni.sections[sid]
            (probe/f'sec{sid}.bin').write_bytes(section.data)
            probe_meta['sections'][sid] = dict(file_offset=section.offset, length=len(section.data),
                                              sha256=hashlib.sha256(section.data).hexdigest())
        (probe/'window.txt').write_text(f'{args.uni_first} {args.uni_last}\n')
        env.update(KOFXI_UNI_PROBE_DIR=str(probe))
        if not env.pop('KOFXI_UNI_FORCE_ABSOLUTE', None):
            env['KOFXI_UNI_RELATIVE'] = '1'
        else:
            env.pop('KOFXI_UNI_RELATIVE', None)
        probe_meta.update(command=command,binary_sha256=binary_hash,
            manual_c_functions=env.get('KOFXI_C_FUNCS',''),
            experimental_action_classification=bool(env.get('KOFXI_C_ACTION_CLASSIFICATION')),
            experimental_cancel_classification=bool(env.get('KOFXI_C_CANCEL_CLASSIFICATION')),
            experimental_resource_gate=bool(env.get('KOFXI_C_RESOURCE_GATE')),
            experimental_sec4_a000=bool(env.get('KOFXI_C_SEC4_A000')),
            experimental_creation_chain=bool(env.get('KOFXI_C_CREATION_CHAIN')),
            experimental_sec4_creation_callers=bool(env.get('KOFXI_C_SEC4_CREATION_CALLERS')),
            resource_controls=cfg.get('resource_controls',[]),
            function_entry_snapshot_pcs=env.get('KOFXI_UNI_ENTRY_SNAPSHOT_PC',''),
            c_entry_capture=env.get('KOFXI_C_ENTRY_CAPTURE',''),
            damage_trace=bool(env.get('KOFXI_C_DAMAGE_TRACE')),
            combat_scale_entry_capture=env.get('KOFXI_COMBAT_SCALE_ENTRY_CAPTURE',''),
            combat_bucket_entry_capture=env.get('KOFXI_COMBAT_BUCKET_ENTRY_CAPTURE',''),
            action_selector_trace=env.get('KOFXI_UNI_ACTION_SELECTOR_TRACE',''),
            team_resource_trace=env.get('KOFXI_UNI_TEAM_RESOURCE_TRACE',''),
            action_candidate_call_trace=env.get('KOFXI_ACTION_CANDIDATE_CALL_TRACE',''),
            project_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
            submodule_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT/'engine',text=True).strip(),
            initial_console_flash_sha256=hashlib.sha256((out/'console-flash.bin').read_bytes()).hexdigest(),
            instrumentation_sha256={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
                for name in ['recomp/devices/uni_probe.cpp','recomp/devices/uni_manual.cpp',
                             'recomp/devices/versus.cpp','recomp/CMakeLists.txt',
                             'scripts/run_recomp_versus.py','docs/historial/parches/0016-uni-ram-read-observer.patch',
                             'docs/historial/parches/0017-uni-read-instruction-pc.patch',
                             'docs/historial/parches/0019-UNI-action-write-PC.patch',
                             'docs/historial/parches/0020-UNI-write64-observer.patch',
                             'docs/historial/parches/0020-manual-function-overrides.patch']})
        (probe/'metadata.json').write_text(json.dumps(probe_meta,indent=2)+'\n')
    metadata = dict(version=1,command=command,seed=seed,duration_frames=duration,
                    teams=[[ROSTER[c] for c in t] for t in teams],orders=orders,leaders=leaders,
                    manual_c_functions=env.get('KOFXI_C_FUNCS',''),
                    readiness_trace=env.get('KOFXI_VERSUS_READINESS_TRACE',''),
            experimental_action_classification=bool(env.get('KOFXI_C_ACTION_CLASSIFICATION')),
            experimental_cancel_classification=bool(env.get('KOFXI_C_CANCEL_CLASSIFICATION')),
            experimental_resource_gate=bool(env.get('KOFXI_C_RESOURCE_GATE')),
            experimental_sec4_a000=bool(env.get('KOFXI_C_SEC4_A000')),
            experimental_creation_chain=bool(env.get('KOFXI_C_CREATION_CHAIN')),
            experimental_sec4_creation_callers=bool(env.get('KOFXI_C_SEC4_CREATION_CALLERS')),
            resource_controls=cfg.get('resource_controls',[]),
                    function_entry_snapshot_pcs=env.get('KOFXI_UNI_ENTRY_SNAPSHOT_PC',''),
                    c_entry_capture=env.get('KOFXI_C_ENTRY_CAPTURE',''),
            damage_trace=bool(env.get('KOFXI_C_DAMAGE_TRACE')),
                    combat_scale_entry_capture=env.get('KOFXI_COMBAT_SCALE_ENTRY_CAPTURE',''),
                    combat_bucket_entry_capture=env.get('KOFXI_COMBAT_BUCKET_ENTRY_CAPTURE',''),
                    versus_selector_flags=env.get('KOFXI_VERSUS_SELECTOR_FLAGS',''),
                    versus_sample_objects=env.get('KOFXI_VERSUS_SAMPLE_OBJECTS',''),
                    object_trace_offset=env.get('KOFXI_UNI_OBJECT_TRACE_OFFSET',''),
                    team_resource_trace=env.get('KOFXI_UNI_TEAM_RESOURCE_TRACE',''),
                    action_selector_trace=env.get('KOFXI_UNI_ACTION_SELECTOR_TRACE',''),
                    action_candidate_call_trace=env.get('KOFXI_ACTION_CANDIDATE_CALL_TRACE',''),
                    binary_sha256=binary_hash,status='prepared')
    def write_metadata(): (out/'scenario.json').write_text(json.dumps(metadata,indent=2)+'\n')
    write_metadata()
    print(f'Artefactos: {out}', flush=True)
    if args.dry_run:
        print('Comando:',json.dumps(command)); return 0
    with (out/'stdout.txt').open('w') as stdout, (out/'stderr.txt').open('w') as stderr:
        proc = subprocess.Popen(command,cwd=ROOT,env=env,stdout=stdout,stderr=stderr)
        try: rc = proc.wait()
        except KeyboardInterrupt:
            proc.terminate(); proc.wait(); rc = 130
    events = []
    if (out/'events.ndjson').exists():
        events = [json.loads(line) for line in (out/'events.ndjson').read_text().splitlines()]
    errors = [e['message'] for e in events if e['kind'] == 'error']
    complete = any(e['kind'] == 'complete' for e in events)
    ready = any(e['kind'] == 'ready' for e in events)
    metadata.update(returncode=rc,ready=ready,status='complete' if rc == 0 and complete and not errors else 'incomplete',errors=errors)
    write_metadata()
    if probe_meta is not None:
        origin = next((e['frame'] for e in events if e['kind'] == 'ready'), None)
        probe_meta.update(returncode=rc, origin=origin,
                          first=None if origin is None else origin+args.uni_first,
                          last=None if origin is None else origin+args.uni_last)
        (probe/'metadata.json').write_text(json.dumps(probe_meta,indent=2)+'\n')
    if metadata['status'] != 'complete':
        print('La ejecución no completó el escenario: '+('; '.join(errors) or f'ver stderr.txt/report.txt (código {rc})'),file=sys.stderr)
        return rc if rc > 0 else 2
    print(f'Versus completado: {duration} frames de pelea. Registro: {out / "events.ndjson"}')
    return 0

if __name__ == '__main__':
    try: sys.exit(main())
    except (ValueError,OSError,tomllib.TOMLDecodeError) as error:
        print(f'Error: {error}',file=sys.stderr); sys.exit(2)
