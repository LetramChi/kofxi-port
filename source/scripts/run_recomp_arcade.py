#!/usr/bin/env python3
"""Record or replay a full manual KOF XI Arcade run in DreamRecomp."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
import csv
import re
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / 'recomp/games/kofxi/kofxi.toml'
DEFAULT_BIN = ROOT / 'build/recomp/games/kofxi/kofxi_boot'
DEFAULT_FLASH = ROOT / 'recomp/defaults/kofxi_unlocked_console_flash.bin'
BUTTON_HEADER = ROOT / 'recomp/devices/aw_input.h'
PATCHES = ROOT / 'docs/historial/parches'
SUBMODULE = ROOT / 'engine'
SESSION_VERSION = 2
# The recorder points these at the new session directory; they are paths, not settings.
PATH_ENVIRONMENT = ('KOFXI_SAVE_DIR', 'KOFXI_ARCADE_CAPTURE_DIR', 'KOFXI_ARCADE_REPLAY_INPUTS')
ERASED_AW_FLASH = 'erased:131072'

PRESERVED_ENV = {
    'KOFXI_DECRYPTED_DIR', 'KOFXI_CHEATS', 'KOFXI_C_FUNCS',
    'KOFXI_UNI_ENTRY_SNAPSHOT_PC',
    'KOFXI_C_ENTRY_CAPTURE', 'KOFXI_COMBAT_SCALE_ENTRY_CAPTURE',
    'KOFXI_COMBAT_BUCKET_ENTRY_CAPTURE', 'KOFXI_VERSUS_SAMPLE_RAM',
    'KOFXI_VERSUS_SELECTOR_FLAGS', 'KOFXI_UNI_ACTION_SELECTOR_TRACE',
    'KOFXI_SCENE_DISPATCH_TRACE', 'KOFXI_POINT_HEALTH', 'KOFXI_UNI_WATCH_WORDS',
    'KOFXI_RAM_WATCH', 'KOFXI_RAM_WATCH_FROM', 'KOFXI_UNI_TRACE_CALLS',
    'KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT', 'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO',
    'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4', 'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET',
    'KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER',
    'KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT', 'KOFXI_UNI_TRACE_CALL_RETURN_CALLER',
    'KOFXI_UNI_TRACE_CALL_RETURN_ONLY', 'KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY',
    'KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR',
    'KOFXI_STATE_HASH', 'KOFXI_STATE_HASH_EVERY',
    'KOFXI_STATE_HASH_FROM', 'KOFXI_STATE_HASH_TO',
}
ROM_FILES = (
    'ax3201p01.fmem1.dec', 'ax3201m01.mrom1.dec', 'ax3202m01.mrom2.dec',
    'ax3203m01.mrom3.dec', 'ax3204m01.mrom4.dec', 'ax3205m01.mrom5.dec',
    'ax3206m01.mrom6.dec', 'ax3207m01.mrom7.dec',
)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def button_map(header=BUTTON_HEADER):
    """Canonical button name to Dreamcast bit, read from the one authoritative table."""
    text = header.read_text(encoding='utf-8')
    pairs = re.findall(r'\{\s*"([a-z_]+)"\s*,\s*1u\s*<<\s*(\d+)\s*\}', text)
    if not pairs:
        raise ValueError(f'No button table in {header}')
    mapped = {}
    for name, bit in pairs:
        value = 1 << int(bit)
        if mapped.get(name, value) != value:
            raise ValueError(f'{header}: button {name} declared twice with different bits')
        mapped[name] = value
    return mapped


def repo_relative(path):
    """Repository-relative POSIX path, or None when the path lives elsewhere."""
    try:
        return Path(path).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return None


def repository_identity(binary):
    """Commit, submodule, patch series and binary hash of the build that recorded."""
    def commit(path):
        return subprocess.check_output(['git', '-C', str(path), 'rev-parse', 'HEAD'],
                                       text=True).strip()

    series = sorted(PATCHES.glob('*.patch'))
    if not series:
        raise ValueError(f'No patch series in {PATCHES}')
    series_hash = hashlib.sha256()
    for patch in series:
        series_hash.update(patch.name.encode('utf-8') + b'\0' + patch.read_bytes() + b'\0')
    dirty = bool(subprocess.check_output(['git', '-C', str(ROOT), 'status', '--porcelain'],
                                         text=True).strip())
    return {'repository_commit': commit(ROOT),
            'submodule_commit': commit(SUBMODULE),
            'patch_series_sha256': series_hash.hexdigest(),
            'binary_sha256': digest(binary),
            'worktree_dirty': dirty}


def flash_descriptor(path, default=None):
    """Describe a flash image by reference when it is reproducible without the file."""
    sha = digest(path)
    if default is not None and default.is_file() and sha == digest(default):
        return {'image': f'repo-default:{repo_relative(default)}', 'sha256': sha}
    data = path.read_bytes()
    if data and set(data) == {0xFF}:
        return {'image': f'erased:{len(data)}', 'sha256': sha}
    return {'image': 'file', 'sha256': sha}


def environment_block(env):
    """Every KOFXI_* variable set, minus the ones that only point at the session paths."""
    return {key: env[key] for key in sorted(env)
            if key.startswith('KOFXI_') and key not in PATH_ENVIRONMENT
            and key != 'KOFXI_DECRYPTED_DIR'}


def child_environment(parent):
    """Apply the runner allowlist without silently dropping mutable cheat files."""
    if parent.get('KOFXI_CHEATS_FILE'):
        raise ValueError('KOFXI_CHEATS_FILE no es hermético; usa KOFXI_CHEATS '
                         'con tokens explícitos para grabar/reproducir')
    env = dict(parent)
    for key in list(env):
        if key.startswith('KOFXI_') and key not in PRESERVED_ENV:
            env.pop(key)
    return env


def replay_instrumentation_environment(env, recorded_environment, output_dir):
    """Apply recorded instrumentation without letting replay overwrite source artifacts."""
    for key in PRESERVED_ENV - {'KOFXI_DECRYPTED_DIR'}:
        env.pop(key, None)
    env.update(recorded_environment)
    if recorded_environment.get('KOFXI_STATE_HASH'):
        env['KOFXI_STATE_HASH'] = str(output_dir / 'state-hash.txt')
    return env


def prepare_decrypted_directory(env, default=ROOT / 'decrypted'):
    """Resolve, validate and export the ROM directory for the child runtime."""
    requested = env.get('KOFXI_DECRYPTED_DIR') or default
    decrypted_dir = Path(requested).resolve()
    missing = [name for name in ROM_FILES if not (decrypted_dir / name).is_file()]
    if missing:
        raise ValueError(f'Faltan ROM descifradas en {decrypted_dir}: {", ".join(missing)}')
    env['KOFXI_DECRYPTED_DIR'] = str(decrypted_dir)
    return decrypted_dir


SETTINGS_SNAPSHOT = 'settings-initial.txt'
SETTINGS_DEFAULTS = b'mode=arcade\n'


def session_settings_files(output_dir, *, source_dir=None, descriptor=None):
    """Create the isolated session settings input and preserve its initial bytes."""
    if source_dir is None:
        contents = SETTINGS_DEFAULTS
        snapshot = {'file': SETTINGS_SNAPSHOT,
                    'sha256': hashlib.sha256(contents).hexdigest(),
                    'source': 'arcade-defaults'}
    else:
        if (not isinstance(descriptor, dict) or
                descriptor.get('file') != SETTINGS_SNAPSHOT or
                descriptor.get('source') != 'arcade-defaults'):
            raise ValueError('La sesión no registra un settings inicial reproducible; '
                             'hay que regrabarla con el runner actual')
        source_file = Path(source_dir) / SETTINGS_SNAPSHOT
        if not source_file.is_file() or digest(source_file) != descriptor.get('sha256'):
            raise ValueError('Falta settings-initial.txt o no coincide con su SHA-256')
        contents = source_file.read_bytes()
        if contents != SETTINGS_DEFAULTS:
            raise ValueError('settings-initial.txt no contiene los defaults Arcade esperados')
        snapshot = dict(descriptor)

    Path(output_dir).mkdir(parents=True, exist_ok=True)
    initial_file = Path(output_dir) / SETTINGS_SNAPSHOT
    initial_file.write_bytes(contents)
    runtime_file = Path(output_dir) / 'settings.txt'
    runtime_file.write_bytes(contents)
    return snapshot, runtime_file


def arcade_mode_arguments(settings_file):
    """Select Arcade via the session file; --mode conflicts with diagnostic captures."""
    return ['--settings', str(settings_file)]


def replay_settings_descriptor(metadata):
    """Reject legacy recordings whose settings input was never captured."""
    state = metadata.get('initial_state') or {}
    descriptor = state.get('settings_file')
    if not descriptor:
        raise ValueError('La sesión no registra settings iniciales; '
                         'hay que regrabarla con el runner actual')
    if state.get('game_mode') != 'arcade':
        raise ValueError('El replay solo admite sesiones con game_mode=arcade')
    return descriptor
def session_paths(*, binary, decrypted_dir, config=CONFIG, inputs='inputs.csv'):
    """Relative paths of the session, plus the ones that live outside the repository."""
    named = {'binary': binary, 'config': config, 'decrypted': decrypted_dir}
    paths = {name: repo_relative(value) for name, value in named.items()}
    paths['inputs'] = inputs
    outside = sorted(name for name, value in paths.items() if value is None)
    return paths, outside


def validate_session_v2(metadata):
    """Fail closed on a session that a v2 reader cannot reproduce."""
    if metadata.get('version') != SESSION_VERSION:
        raise ValueError(f'session version is {metadata.get("version")!r}, expected {SESSION_VERSION}')
    for name, value in metadata.get('paths', {}).items():
        if value is not None and (Path(value).is_absolute() or ':' in value):
            raise ValueError(f'paths.{name} is not repository-relative: {value!r}')
    buttons = metadata.get('button_map') or {}
    missing = {'start', 'up', 'down', 'left', 'right', 'lp', 'hp', 'blowback', 'lk', 'hk',
               'coin', 'service', 'test'} - set(buttons)
    if missing:
        raise ValueError(f'button_map lacks {sorted(missing)}')
    identity = metadata.get('identity') or {}
    missing = {'repository_commit', 'submodule_commit', 'patch_series_sha256',
               'binary_sha256'} - set(identity)
    if missing:
        raise ValueError(f'identity lacks {sorted(missing)}')
    state = metadata.get('initial_state') or {}
    for flash in ('console_flash', 'aw_bios_flash'):
        descriptor = state.get(flash) or {}
        if not descriptor.get('sha256') or not descriptor.get('image'):
            raise ValueError(f'initial_state.{flash} needs image and sha256')
    if not isinstance(state.get('rtc_seed'), int):
        raise ValueError('initial_state.rtc_seed must be an integer')
    if state.get('launcher_mode') not in ('window', 'headless'):
        raise ValueError('initial_state.launcher_mode must be window or headless')
    settings = state.get('settings_file')
    if settings is not None:
        if (not isinstance(settings, dict) or
                settings.get('file') != SETTINGS_SNAPSHOT or
                settings.get('source') != 'arcade-defaults' or
                not isinstance(settings.get('sha256'), str) or
                not re.fullmatch(r'[0-9a-f]{64}', settings['sha256'])):
            raise ValueError('initial_state.settings_file is malformed')
    if state.get('game_mode', 'arcade') != 'arcade':
        raise ValueError('initial_state.game_mode must be arcade')
    for key in metadata.get('environment', {}):
        if not key.startswith('KOFXI_'):
            raise ValueError(f'environment key is not KOFXI_*: {key}')


def upgrade_session(source, force=False):
    """Convert a recorded v1 session in place; never invent the recording's identity."""
    source = Path(source).resolve()
    meta_path = source / 'session.json'
    if not meta_path.is_file():
        raise ValueError(f'{source} no contiene session.json')
    metadata = json.loads(meta_path.read_text())
    reupgrading_v2 = metadata.get('version') == SESSION_VERSION
    prior_initial_state = metadata.get('initial_state') or {} if reupgrading_v2 else {}
    if metadata.get('version') == SESSION_VERSION and not force:
        raise ValueError('la sesión ya es v2; usa --force para reescribirla')
    command = metadata.get('command') or []
    config = next((token for token in command
                   if token.replace('\\', '/').endswith('recomp/games/kofxi/kofxi.toml')), None)
    if not config:
        raise ValueError('la sesión no registra la ruta de kofxi.toml; no se pueden '
                         'hacer relativas sus rutas')
    prefix = config.replace('\\', '/')[:-len('recomp/games/kofxi/kofxi.toml')]

    def rewrite(value):
        if prefix and isinstance(value, str) and value.replace('\\', '/').startswith(prefix):
            return value.replace('\\', '/')[len(prefix):]
        return value

    def relativized(value):
        """Rewrite a recorded path to repository-relative, or drop it."""
        if not value:
            return None
        rewritten = rewrite(value)
        if rewritten != value:
            return rewritten
        return None if Path(rewritten).is_absolute() or ':' in rewritten else rewritten

    metadata['source_format'] = metadata.get('source_format') or 'arcade-session-v1'
    metadata['version'] = SESSION_VERSION
    metadata['command'] = [rewrite(token) for token in command]
    metadata['binary'] = relativized(metadata.get('binary'))
    metadata['rom_directory'] = relativized(metadata.get('rom_directory'))
    metadata['source_session'] = relativized(metadata.get('source_session'))
    metadata['paths'] = {'binary': metadata['binary'],
                         'config': relativized(config),
                         'decrypted': metadata['rom_directory'],
                         'inputs': 'inputs.csv'}
    metadata['paths_outside_repository'] = sorted(
        name for name, value in metadata['paths'].items() if value is None)
    metadata['button_map'] = button_map()
    metadata['button_map_source'] = ('recomp/devices/aw_input.h at conversion time; '
                                     'a v1 session did not declare it')
    metadata['identity'] = {
        'repository_commit': None, 'submodule_commit': None, 'patch_series_sha256': None,
        'binary_sha256': metadata.get('binary_sha256'),
        'unrecorded': ['repository_commit', 'submodule_commit', 'patch_series_sha256'],
        'note': 'A v1 session recorded no repository identity; these stay null rather than '
                'claiming the checkout used for the conversion.'}
    console = source / 'console-flash-initial.bin'
    aw_bios = source / 'aw-bios-flash-initial.bin'
    metadata['initial_state'] = {
        'console_flash': (flash_descriptor(console, DEFAULT_FLASH) if console.is_file()
                          else {'image': 'recorded-sha-only',
                                'sha256': metadata.get('initial_console_flash_sha256')}),
        'aw_bios_flash': (flash_descriptor(aw_bios) if aw_bios.is_file()
                          else {'image': 'recorded-sha-only',
                                'sha256': metadata.get('initial_aw_bios_flash_sha256')}),
        'rtc_seed': metadata.get('seed'),
        'launcher_mode': 'window' if '--window' in command else 'headless',
        'audio': bool(metadata.get('audio_enabled')),
        'keyframe_every': metadata.get('keyframe_every'),
        'present_mode': (command[command.index('--present-mode') + 1]
                         if '--present-mode' in command
                         and command.index('--present-mode') + 1 < len(command) else None),
        'unthrottled': '--unthrottled' in command}
    if reupgrading_v2:
        for key in ('game_mode', 'settings_file'):
            if key in prior_initial_state:
                metadata['initial_state'][key] = prior_initial_state[key]
    if 'environment' not in metadata:
        environment = dict(metadata.get('instrumentation_environment') or {})
        environment.pop('KOFXI_DECRYPTED_DIR', None)
        metadata['environment'] = environment
    for block in ('instrumentation_environment', 'environment'):
        if isinstance(metadata.get(block), dict):
            metadata[block] = {key: rewrite(value)
                               for key, value in metadata[block].items()}
    inputs = source / 'inputs.csv'
    if metadata.get('input_frames') is None and inputs.is_file():
        metadata['input_frames'] = input_count(inputs)
    validate_session_v2(metadata)
    meta_path.write_text(json.dumps(metadata, indent=2) + '\n', encoding='utf-8')
    return metadata


CREDIT_EVENT_MARKER = b'"credits":{"p1":'


def binary_emits_credit_events(binary):
    """True if the runtime binary contains the frame-event credit field format string.

    Lets a manual P1 recording fail before play starts instead of after minutes of input.
    """
    with Path(binary).open('rb') as stream:
        tail = b''
        while chunk := stream.read(1 << 20):
            if CREDIT_EVENT_MARKER in tail + chunk:
                return True
            tail = chunk[-len(CREDIT_EVENT_MARKER):]
    return False


def events_have_credit_fields(path):
    """True only if every frame event carries credits.source with three counters."""
    frames = 0
    with Path(path).open(encoding='utf-8') as stream:
        for line in stream:
            if '"kind":"frame"' not in line:
                continue
            row = json.loads(line)
            source = (row.get('credits') or {}).get('source')
            if not isinstance(source, list) or len(source) != 3:
                return False
            frames += 1
    return frames > 0


def input_count(path):
    count = 0
    expected = 0
    with path.open(encoding='ascii') as stream:
        for line in stream:
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            parts = line.split(',')
            if len(parts) != 9:
                raise ValueError(f'Input inválido en {path}:{count + 1}')
            try:
                values = list(map(int, parts))
            except ValueError as exc:
                raise ValueError(f'Input no numérico en {path}:{count + 1}') from exc
            limits = [None, 0xFFFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFFFF]
            if values[0] != expected or any(v < 0 or (limit is not None and v > limit)
                                            for v, limit in zip(values, limits)):
                raise ValueError(f'Frames/mandos inválidos en {path}:{count + 1}')
            count += 1
            expected += 1
    if not count:
        raise ValueError(f'No hay inputs en {path}')
    return count


def make_output(path):
    if path is None:
        stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')
        path = ROOT / 'artifacts/arcade-runs' / stamp
    path = path.resolve()
    path.mkdir(parents=True, exist_ok=False)
    (path / 'save').mkdir()
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--record', action='store_true', help='grabar la Arcade run manual')
    mode.add_argument('--replay', type=Path, help='reproducir un directorio grabado')
    mode.add_argument('--upgrade', type=Path, metavar='DIR',
                      help='convertir una sesión v1 grabada a v2, en el sitio')
    parser.add_argument('--force', action='store_true',
                        help='con --upgrade, reescribe una sesión que ya es v2')
    parser.add_argument('--out', type=Path, help='directorio nuevo para esta sesión')
    parser.add_argument('--binary', type=Path, default=DEFAULT_BIN)
    parser.add_argument('--seed', type=int, help='seed del RTC; en replay se toma de la sesión')
    parser.add_argument('--max-frames', type=int, help='límite guest; al grabar ventana cierra la run')
    parser.add_argument('--keyframe-every', type=int,
                        help='snapshot RAM completo cada N frames; 0 desactiva el intervalo')
    parser.add_argument('--headless', action='store_true', help='sin ventana (útil para replay)')
    parser.add_argument('--host-samples', action='store_true',
                        help='sample Windows x64 host RIPs; requires the matching MSVC .map')
    parser.add_argument('--host-frame-times', action='store_true',
                        help='record Windows x64 wall time and guest cycles at every vblank-out')
    parser.add_argument('--render-digests', action='store_true',
                        help='record offscreen pixel fingerprints; adds capture overhead')
    parser.add_argument('--present-profile', action='store_true',
                        help='measure presentation stages on the host; requires window')
    parser.add_argument('--fps', action='store_true', help='show the window FPS overlay')
    parser.add_argument('--unthrottled', action='store_true',
                        help='disable window pacing for a performance experiment')
    parser.add_argument('--present-mode', choices=('vsync', 'mailbox', 'immediate'),
                        default='vsync', help='window presentation mode; default vsync')
    parser.add_argument('--scale', type=int, choices=range(1, 5), default=1,
                        help='render geometry at this multiple of the guest resolution')
    parser.add_argument('--smooth-present', action='store_true',
                        help='use linear filtering when magnifying the final window image')
    parser.add_argument('--dump-ta', type=Path,
                         help='captura visual del render (.ta): se puede renderizar sin ventana')
    parser.add_argument('--dump-ta-at-frame', type=int, default=0,
                         help='captura el primer render en ese frame o despues')
    parser.add_argument('--screenshot-at', type=int, default=0,
                        help='guarda el frame presentado N en el directorio de esta sesión')
    parser.add_argument('--no-audio', action='store_true', help='grabar o reproducir sin sonido')
    parser.add_argument('--allow-binary-mismatch', action='store_true',
                        help='permite replay en otro build para comparar una candidata')
    parser.add_argument('--uni-probe', type=Path, help='UNI para una sonda de replay en frames absolutos')
    parser.add_argument('--uni-calls-only', action='store_true',
                        help='trace requested guest calls throughout the session without scheduler/RAM observers')
    parser.add_argument('--trace-scene-dispatches', action='store_true',
                        help='registrar dispatcher y stores de callbacks dentro de la ventana UNI')
    parser.add_argument('--uni-first', type=int, default=0)
    parser.add_argument('--uni-last', type=int, default=100)
    parser.add_argument('--trace-object-offset', type=lambda v: int(v, 0),
                        help='campo de objeto a observar, por ejemplo 0xec')
    parser.add_argument('--require-credit-events', action='store_true',
                        help='fallar antes de lanzar si el binario no emite créditos por frame, '
                             'y marcar la sesión fallida si events.ndjson no los trae (P1)')
    args = parser.parse_args()
    if args.uni_calls_only and not args.uni_probe:
        raise ValueError('--uni-calls-only requires --uni-probe')
    if args.trace_scene_dispatches and not args.uni_probe:
        raise ValueError('--trace-scene-dispatches requiere --uni-probe')
    if args.render_digests and args.headless:
        raise ValueError('--render-digests requires the window renderer')
    if args.present_profile and args.headless:
        raise ValueError('--present-profile requires the window renderer')
    if args.screenshot_at < 0 or (args.screenshot_at and args.headless):
        raise ValueError('--screenshot-at requiere ventana y un frame no negativo')
    if args.fps and args.headless:
        raise ValueError('--fps requires the window renderer')
    if args.headless and args.present_mode != 'vsync':
        raise ValueError('--present-mode requires the window renderer')
    if args.upgrade:
        metadata = upgrade_session(args.upgrade, force=args.force)
        print(f"Sesión v2: {args.upgrade.resolve()} · "
              f"{len(metadata['environment'])} variables KOFXI_*, "
              f"botones {len(metadata['button_map'])}.")
        return 0
    binary = args.binary.resolve()
    if not binary.is_file():
        raise ValueError(f'Falta {binary}; ejecuta make recomp-build')
    if args.require_credit_events and not binary_emits_credit_events(binary):
        raise ValueError(f'{binary} no emite el campo credits en los eventos de frame; '
                         'recompila el runtime (make recomp-build) antes de grabar')
    source_settings = None
    source = args.replay.resolve() if args.replay else None
    if source:
        source_meta_path = source / 'session.json'
        input_path = source / 'inputs.csv'
        if not input_path.is_file():
            raise ValueError(f'{source} no contiene inputs.csv')
        if source_meta_path.is_file():
            source_meta = json.loads(source_meta_path.read_text())
            initial_flash = source / 'console-flash-initial.bin'
        elif (source / 'launch.json').is_file():
            # Early Windows freeplay recordings used launch.json. Read their
            # existing provenance without modifying or relabelling the source.
            launch = json.loads((source / 'launch.json').read_text())
            recorded_command = launch.get('command', [])
            if not launch.get('recording') or '--rtc-seed' not in recorded_command:
                raise ValueError('La grabacion freeplay no declara captura y seed RTC')
            seed_index = recorded_command.index('--rtc-seed') + 1
            if seed_index >= len(recorded_command):
                raise ValueError('Falta el valor de --rtc-seed en la grabacion freeplay')
            source_meta = dict(launch, seed=int(recorded_command[seed_index]),
                keyframe_every=0,
                instrumentation_environment={'KOFXI_C_FUNCS': launch['manual_c_functions']},
                initial_console_flash_sha256=launch['initial_flash_sha256'],
                source_format='windows-freeplay-launch-v1')
            initial_flash = source / 'console-flash.bin'
        else:
            raise ValueError(f'{source} no contiene session.json ni launch.json')
        frames = input_count(input_path)
        initial_state = source_meta.get('initial_state') or {}
        if source_meta.get('version', 1) >= SESSION_VERSION:
            recorded_buttons = source_meta.get('button_map') or {}
            if recorded_buttons and recorded_buttons != button_map():
                raise ValueError('La sesión v2 declara un mapa de botones distinto del build actual')
            if initial_state.get('rtc_seed') not in (None, source_meta.get('seed')):
                raise ValueError('initial_state.rtc_seed no coincide con el seed de la sesión')
            if (initial_state.get('audio') is not None
                    and bool(initial_state['audio']) != bool(source_meta.get(
                        'audio_enabled', initial_state['audio']))):
                raise ValueError('initial_state.audio no coincide con audio_enabled')
        source_settings = replay_settings_descriptor(source_meta)
        if source_meta.get('binary_sha256') != digest(binary) and not args.allow_binary_mismatch:
            raise ValueError('El build difiere de la grabación; usa --allow-binary-mismatch solo para comparar una candidata')
        seed = source_meta['seed']
        if args.seed is not None and args.seed != seed:
            raise ValueError('El replay debe conservar el seed RTC de la grabación')
        keyframe_every = args.keyframe_every if args.keyframe_every is not None else source_meta.get('keyframe_every', 3600)
        if not initial_flash.is_file() or digest(initial_flash) != source_meta['initial_console_flash_sha256']:
            # The unlocked console flash is a repository default; a recording that
            # used it is replayable from a clean checkout without copying 128 KB.
            if digest(DEFAULT_FLASH) == source_meta['initial_console_flash_sha256']:
                initial_flash = DEFAULT_FLASH
            else:
                raise ValueError('La flash inicial de la sesión falta o no coincide con su SHA-256')
    else:
        frames = None
        seed = 1 if args.seed is None else args.seed
        initial_flash = DEFAULT_FLASH
        keyframe_every = args.keyframe_every if args.keyframe_every is not None else 3600
    if source:
        # Older sessions encoded the audio setting only in their runtime command.
        recorded_command = source_meta.get('command', [])
        audio_enabled = source_meta.get('audio_enabled',
            '--window' in recorded_command and '--no-audio' not in recorded_command)
    else:
        audio_enabled = not args.headless and not args.no_audio
    if keyframe_every < 0:
        raise ValueError('--keyframe-every no puede ser negativo')
    if not 0 <= seed <= 0xFFFFFFFF:
        raise ValueError('--seed debe estar entre 0 y 0xffffffff')
    max_frames = args.max_frames if args.max_frames is not None else (frames if frames else 1_000_000)
    if not 1 <= max_frames <= 1_000_000:
        raise ValueError('--max-frames debe estar entre 1 y 1000000')

    source_aw_hash = source_meta.get('initial_aw_bios_flash_sha256') if source else None
    source_aw_flash = source / 'aw-bios-flash-initial.bin' if source_aw_hash else None
    erased_aw_flash_sha256 = hashlib.sha256(b'\xff' * 0x20000).hexdigest()
    if source_aw_flash and (not source_aw_flash.is_file() or
                            source_aw_flash.stat().st_size != 0x20000 or
                            digest(source_aw_flash) != source_aw_hash):
        # A fresh AMD flash is the erased image; derive it instead of storing it.
        if source_aw_hash == erased_aw_flash_sha256:
            source_aw_flash = None
        else:
            raise ValueError('La flash AMD inicial no coincide con la sesión original')

    image_map = binary.with_suffix('.map')
    if (args.host_samples or args.host_frame_times) and os.name != 'nt':
        raise ValueError('Host timing captures require Windows x64')
    if args.host_samples and not image_map.is_file():
        raise ValueError('--host-samples requires a .map beside the binary')
    out = make_output(args.out)
    settings_descriptor, settings_path = session_settings_files(
        out, source_dir=source, descriptor=source_settings)
    host_samples = None
    if args.host_samples:
        shutil.copyfile(image_map, out / 'host-image.map')
        host_samples = {'map_sha256': digest(image_map), 'file': 'host-samples.csv'}
    host_frame_times = {'file': 'host-frame-times.csv', 'guest_clock_hz': 200_000_000} if args.host_frame_times else None
    flash_copy = out / 'console-flash-initial.bin'
    shutil.copyfile(initial_flash, flash_copy)
    shutil.copyfile(flash_copy, out / 'console-flash.bin')
    aw_flash_copy = out / 'aw-bios-flash-initial.bin'
    if source_aw_flash:
        shutil.copyfile(source_aw_flash, aw_flash_copy)
    else:
        aw_flash_copy.write_bytes(b'\xff' * 0x20000)
    shutil.copyfile(aw_flash_copy, out / 'save/aw_bios_flash.bin')
    report = out / 'report.txt'
    command = [str(binary), '--config', str(CONFIG),
               *arcade_mode_arguments(settings_path), '--rtc-seed', str(seed),
               '--max-frames', str(max_frames), '--flash', str(out / 'console-flash.bin'),
               '--dump-flash', str(out / 'console-flash-final.bin'), '--report', str(report)]
    if audio_enabled and not args.headless and not args.no_audio:
        command.append('--audio')
    else:
        command.append('--no-audio')
    if audio_enabled:
        # Preserve PCM evidence whether playback is active or the replay runs silently.
        command.extend(['--wav', str(out / 'replay-audio.wav')])
    if not args.headless:
        command.extend(['--window', '--present-mode', args.present_mode])
        command.extend(['--scale', str(args.scale)])
        if args.smooth_present:
            command.append('--smooth-present')
    if args.fps:
        command.append('--fps')
    if args.screenshot_at:
        command.extend(['--screenshot-presented', '--screenshot-at', str(args.screenshot_at)])
    if args.unthrottled:
        command.append('--unthrottled')
    if args.dump_ta:
        # Captura visual de un render (su lista TA y la VRAM de ese instante).
        # Se puede renderizar sin ventana con kofxi_render_capture.
        command += ['--dump-ta', str(args.dump_ta),
                    '--dump-ta-at-frame', str(args.dump_ta_at_frame),
                    '--dump-vram', str(args.dump_ta) + '.end.vram']
    env = child_environment(os.environ)
    if args.host_samples:
        env['KOFXI_HOST_SAMPLES'] = str(out / 'host-samples.csv')
    if args.host_frame_times:
        env['KOFXI_HOST_FRAME_TIMES'] = str(out / 'host-frame-times.csv')
    if args.render_digests:
        env['DREAM_RENDER_DIGEST'] = str(out / 'render-digests.csv')
    if args.present_profile:
        env['DREAM_PRESENT_PROFILE'] = '1'
    env.update(KOFXI_SAVE_DIR=str(out / 'save'),
               KOFXI_ARCADE_CAPTURE_DIR=str(out),
               KOFXI_ARCADE_KEYFRAME_EVERY=str(keyframe_every))
    if source:
        recorded_environment = source_meta.get('instrumentation_environment', {})
        replay_instrumentation_environment(env, recorded_environment, out)
        env['KOFXI_ARCADE_REPLAY_INPUTS'] = str(input_path)
        # Instrumentation that reads raw RAM ranges must survive the recorded-environment
        # substitution, or the probe would run unarmed and report "no readers" for a live path.
        for _key in ('KOFXI_UNI_READ_RANGE', 'KOFXI_C_FUNCS', 'KOFXI_UNI_PROBE_DIR',
                     'KOFXI_G2DMA_TRACE', 'KOFXI_UNI_WATCH_WORDS', 'KOFXI_UNI_TRACE_CALLS',
                     'KOFXI_STATE_HASH', 'KOFXI_STATE_HASH_EVERY',
                     'KOFXI_STATE_HASH_FROM', 'KOFXI_STATE_HASH_TO',
                     'KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT',
                     'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R5_NONZERO',
                     'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4',
                     'KOFXI_UNI_TRACE_CALL_SNAPSHOT_R4_TARGET',
                     'KOFXI_UNI_TRACE_CALL_SNAPSHOT_CALLER',
                     'KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT',
                     'KOFXI_UNI_TRACE_CALL_RETURN_CALLER',
                     'KOFXI_UNI_TRACE_CALL_RETURN_ONLY',
                     'KOFXI_UNI_TRACE_CALL_RETURN_METADATA_ONLY',
                     'KOFXI_UNI_TRACE_CALL_RETURN_FRAME_ANCHOR',
                     'KOFXI_UNI_ACTION_SELECTOR_TRACE'):
            if _key in os.environ:
                env[_key] = os.environ[_key]

    probe_metadata = None
    if args.uni_probe:
        if args.trace_scene_dispatches:
            env['KOFXI_SCENE_DISPATCH_TRACE'] = '1'
        if not 0 <= args.uni_first < args.uni_last < max_frames:
            raise ValueError('La ventana UNI debe estar dentro de --max-frames')
        if args.trace_object_offset is not None and not 0 <= args.trace_object_offset < 0x600:
            raise ValueError('El offset de objeto debe estar entre 0 y 0x5ff')
        sys.path.insert(0, str(ROOT / 'src'))
        from pal_uni_parser import UNIFile
        raw = args.uni_probe.read_bytes()
        uni = UNIFile.parse(raw)
        probe = out / 'uni-probe'
        probe.mkdir()
        sections = {}
        # Keep in sync with kofxi_install_uni_probe's section_ids. Sec1/2/3
        # are also required even when only call tracing is requested.
        for sid in (1, 2, 3, 4, 5, 10, 11, 19):
            section = uni.sections[sid]
            (probe / f'sec{sid}.bin').write_bytes(section.data)
            sections[sid] = {'file_offset': section.offset, 'length': len(section.data),
                             'sha256': hashlib.sha256(section.data).hexdigest()}
        (probe / 'window.txt').write_text(f'{args.uni_first} {args.uni_last}\n')
        env['KOFXI_UNI_PROBE_DIR'] = str(probe)
        if args.uni_calls_only:
            if not env.get('KOFXI_UNI_TRACE_CALLS'):
                raise ValueError('--uni-calls-only requires KOFXI_UNI_TRACE_CALLS')
            env['KOFXI_UNI_CALLS_ONLY'] = '1'
        env.pop('KOFXI_UNI_RELATIVE', None)
        if args.trace_object_offset is not None:
            env['KOFXI_UNI_OBJECT_TRACE_OFFSET'] = str(args.trace_object_offset)
        probe_metadata = {'uni': str(args.uni_probe.resolve()),
                          'uni_sha256': hashlib.sha256(raw).hexdigest(),
                          'absolute_first': args.uni_first, 'absolute_last': args.uni_last,
                          'object_trace_offset': args.trace_object_offset, 'sections': sections,
                          'calls_only': args.uni_calls_only}
    elif args.trace_object_offset is not None:
        raise ValueError('--trace-object-offset requiere --uni-probe')

    decrypted_dir = prepare_decrypted_directory(env)
    rom_hashes = {name: digest(decrypted_dir / name) for name in ROM_FILES
                  if (decrypted_dir / name).is_file()}
    if source and source_meta.get('rom_sha256') and source_meta['rom_sha256'] != rom_hashes:
        raise ValueError('Las ROM descifradas no coinciden con la sesión original')

    paths, paths_outside = session_paths(binary=binary, decrypted_dir=decrypted_dir)
    identity = repository_identity(binary)
    metadata = {
        'version': SESSION_VERSION,
        'mode': 'replay' if source else 'record',
        'status': 'prepared',
        'seed': seed,
        'max_frames': max_frames,
        'keyframe_every': keyframe_every,
        'uni_probe': probe_metadata,
        'audio_enabled': audio_enabled,
        'host_timing_enabled': 'DREAM_HOST_PROFILE' in env,
        'present_profile_enabled': 'DREAM_PRESENT_PROFILE' in env,
        'host_samples': host_samples,
        'host_frame_times': host_frame_times,
        'render_digests': ({'file': 'render-digests.csv', 'algorithm': 'FNV-1a-u32-RGBA',
                            'scope': 'offscreen renders; not all presented frames'}
                           if args.render_digests else None),
        'binary': str(binary),
        'binary_sha256': digest(binary),
        'rom_directory': str(decrypted_dir.resolve()),
        'rom_sha256': rom_hashes,
        'instrumentation_environment': {key: env[key] for key in sorted(PRESERVED_ENV)
                                        if key in env and key != 'KOFXI_DECRYPTED_DIR'},
        'initial_console_flash_sha256': digest(flash_copy),
        'initial_aw_bios_flash_sha256': digest(aw_flash_copy),
        'paths': paths,
        'paths_outside_repository': paths_outside,
        'identity': identity,
        'button_map': button_map(),
        'environment': environment_block(env),
        'initial_state': {
            'console_flash': flash_descriptor(flash_copy, DEFAULT_FLASH),
            'aw_bios_flash': flash_descriptor(aw_flash_copy),
            'rtc_seed': seed,
            'launcher_mode': 'headless' if args.headless else 'window',
            'audio': audio_enabled,
            'keyframe_every': keyframe_every,
            'present_mode': None if args.headless else args.present_mode,
            'unthrottled': bool(args.unthrottled),
            'game_mode': 'arcade',
            'settings_file': settings_descriptor,
        },
        'source_session': str(source) if source else None,
        'source_binary_sha256': source_meta.get('binary_sha256') if source else None,
        'source_format': source_meta.get('source_format', 'arcade-session-v1') if source else None,
        'source_rom_hashes_available': bool(source_meta.get('rom_sha256')) if source else None,
        'source_aw_bios_flash_hash_available': bool(source_aw_hash) if source else None,
        'input_frames': frames,
        'command': command,
    }
    validate_session_v2(metadata)
    session_file = out / 'session.json'

    def write_meta():
        session_file.write_text(json.dumps(metadata, indent=2) + '\n')

    write_meta()
    print(f'Artefactos: {out}', flush=True)
    with (out / 'stdout.txt').open('w') as stdout, (out / 'stderr.txt').open('w') as stderr:
        # Presented screenshots use the runtime's fixed screenshot-###.ppm name.
        # Isolate it in this session directory instead of risking a root-level overwrite.
        proc = subprocess.Popen(command, cwd=out if args.screenshot_at else ROOT,
                                env=env, stdout=stdout, stderr=stderr)
        try:
            rc = proc.wait()
        except KeyboardInterrupt:
            proc.terminate()
            rc = proc.wait()
    events = out / 'events.ndjson'
    if events.is_file():
        frames_seen = sum(1 for line in events.open() if '"kind":"frame"' in line)
        keyframes = sum(1 for line in events.open() if '"kind":"keyframe"' in line)
    else:
        frames_seen = keyframes = 0
    replay_complete = not source or frames_seen == max_frames
    metadata.update(returncode=rc, frames_captured=frames_seen, keyframes=keyframes,
                    status='complete' if rc == 0 and frames_seen and replay_complete else 'failed')
    if args.host_samples:
        samples_file = out / 'host-samples.csv'
        sample_count = max(0, sum(1 for _ in samples_file.open()) - 1) if samples_file.is_file() else 0
        metadata['host_samples']['samples_captured'] = sample_count
        metadata['host_samples']['sha256'] = digest(samples_file) if samples_file.is_file() else None
        if not sample_count:
            metadata['status'] = 'failed'
    if args.host_frame_times:
        times_file = out / host_frame_times['file']
        times_count = max(0, sum(1 for _ in times_file.open()) - 1) if times_file.is_file() else 0
        metadata['host_frame_times']['frames_captured'] = times_count
        metadata['host_frame_times']['sha256'] = digest(times_file) if times_file.is_file() else None
        if not times_count:
            metadata['status'] = 'failed'
    if args.render_digests:
        pixels_file = out / 'render-digests.csv'
        if pixels_file.is_file():
            with pixels_file.open(encoding='ascii', newline='') as pixels_stream:
                rows = list(csv.reader(pixels_stream))
        else:
            rows = []
        valid = bool(rows)
        for index, row in enumerate(rows, 1):
            try:
                valid = valid and len(row) == 4 and int(row[0]) == index and \
                    int(row[1]) > 0 and int(row[2]) > 0 and len(row[3]) == 16 and \
                    all(c in '0123456789abcdefABCDEF' for c in row[3])
                if valid:
                    int(row[3], 16)
            except (ValueError, IndexError):
                valid = False
        drawn = re.search(r'^window: (\d+) frames drawn',
                          (out / 'stdout.txt').read_text(), re.MULTILINE)
        expected_renders = int(drawn[1]) if drawn else None
        valid = valid and expected_renders == len(rows)
        metadata['render_digests'].update(renders_captured=len(rows), valid=valid,
            expected_renders=expected_renders,
            sha256=digest(pixels_file) if pixels_file.is_file() else None)
        if not valid:
            metadata['status'] = 'failed'
    metadata['credit_events'] = events.is_file() and events_have_credit_fields(events)
    if args.require_credit_events and not metadata['credit_events']:
        metadata['status'] = 'failed'
    write_meta()
    if metadata['status'] != 'complete':
        print(f'La sesión terminó sin captura válida (código {rc}); revisa stderr.txt.', file=sys.stderr)
        return rc if rc > 0 else 2
    print(f"Sesión {metadata['status']}: {frames_seen} frames, {keyframes} keyframes. {out}")
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as error:
        print(f'Error: {error}', file=sys.stderr)
        sys.exit(2)
