#!/usr/bin/env python3
"""Bounded KOF XI Dojo replay acquisition, isolated playback and evidence comparison.

Playback is not parity. Real comparison requires independent, complete guest traces.
Python 3.11+, standard library only. See docs/recomp/fightcade-replays.md.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import socket
import struct
import subprocess
import sys
import threading
import time
import urllib.error
import urllib.request
import zipfile

MIB = 1024 * 1024
DEFAULT_BUDGET = 512 * MIB
MAX_REPLAY = 32 * MIB
MAX_MESSAGE = 4 * MIB
HOST = 'ggpo.fightcade.com'
MARKER = '.fightcade-workspace.json'
MAGIC = {'schema': 1, 'owner': 'kofxi-fightcade-replay-harness'}
QUARK_RE = re.compile(r'\d{13}-\d{1,8}\Z')
IDENTITY_KEYS = ('rom_sha256', 'bios_sha256', 'initial_state_sha256',
                 'rtc_state_sha256', 'input_sha256', 'input_poll_schedule_sha256')
DOMAINS = {'synthetic-v1': {'scene', 'health'},
           'gameplay-v1': {'scene', 'teams', 'actors', 'clock', 'rng'}}


def digest(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def positive(value):
    value = float(value)
    if not math.isfinite(value) or value <= 0:
        raise ValueError('El límite debe ser positivo y finito')
    return value


def parse_target(value):
    if QUARK_RE.fullmatch(value):
        return value
    match = re.fullmatch(r'https://replay\.fightcade\.com/flycast/flycast_kofxi/(\d{13}-\d{1,8})', value)
    if not match:
        raise ValueError('Se requiere un ID o enlace HTTPS de replay Flycast KOF XI')
    return match[1]


def parse_redirect(value, quark):
    match = re.fullmatch(r'fcade://stream/flycast/flycast_kofxi/(\d{13}-\d{1,8})\.(\d{1,8}),7007', value)
    if not match or match[1] != parse_target(quark):
        raise ValueError('Redirect no permitido o quark incompatible')
    return match[2]


def spectate_request(quark, key):
    parse_target(quark)
    if not re.fullmatch(r'\d{1,8}', key):
        raise ValueError('Spectate key inválida')
    body = b''
    for value in (quark, key, 'kofxi'):
        raw = value.encode('ascii') + b'\0'
        body += struct.pack('<I', len(raw)) + raw
    return struct.pack('<III', len(body), 1, 4) + body


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def resolve_key(quark, timeout):
    url = 'https://replay.fightcade.com/flycast/flycast_kofxi/' + parse_target(quark)
    opener = urllib.request.build_opener(NoRedirect)
    try:
        with opener.open(url, timeout=timeout):
            raise ValueError('El enlace no devolvió el redirect esperado')
    except urllib.error.HTTPError as error:
        if error.code not in (301, 302, 303, 307, 308):
            raise ValueError(f'HTTP {error.code}; no se intentará eludir el control de acceso') from error
        return parse_redirect(error.headers.get('Location', ''), quark)


def messages(data):
    offset = 0
    while offset < len(data):
        if offset + 12 > len(data):
            raise ValueError(f'Cabecera truncada en offset {offset}')
        size, sequence, command = struct.unpack_from('<III', data, offset)
        if size > MAX_MESSAGE or offset + 12 + size > len(data):
            raise ValueError(f'Tamaño inválido/truncado en offset {offset}')
        if command not in (3, 5, 6, 7):
            raise ValueError(f'Comando {command} no soportado en offset {offset}')
        yield offset, sequence, command, data[offset + 12:offset + 12 + size]
        offset += 12 + size


class Reader:
    def __init__(self, data):
        self.data, self.offset = data, 0

    def integer(self):
        if self.offset + 4 > len(self.data):
            raise ValueError('Entero truncado')
        value = struct.unpack_from('<I', self.data, self.offset)[0]
        self.offset += 4
        return value

    def text(self):
        size = self.integer()
        if not 1 <= size <= 4096 or self.offset + size > len(self.data):
            raise ValueError('Longitud de cadena inválida')
        raw = self.data[self.offset:self.offset + size]
        self.offset += size
        if raw[-1:] != b'\0' or b'\0' in raw[:-1]:
            raise ValueError('Cadena no terminada o NUL incrustado')
        try:
            return raw[:-1].decode('utf-8')
        except UnicodeError as error:
            raise ValueError('Cadena UTF-8 inválida') from error

    def finish(self):
        if self.offset != len(self.data):
            raise ValueError('Bytes sobrantes en mensaje')


def validate_stream(data, quark):
    quark = parse_target(quark)
    if not data or len(data) > MAX_REPLAY:
        raise ValueError('Stream vacío o demasiado grande')
    header, players, count, wins, packets = None, [], 0, [], 0
    input_hash = hashlib.sha256()
    for offset, sequence, command, body in messages(data):
        packets += 1
        reader = Reader(body)
        if command == 3:
            if header is not None:
                raise ValueError('Cabecera de sesión duplicada')
            version = reader.integer()
            game, p1, p2, actual_quark, match = (reader.text() for _ in range(5))
            analog = reader.integer()
            state_md5, state_commit = reader.text(), reader.text()
            reader.finish()
            if version != 3 or game != 'kofxi' or actual_quark != quark or analog != 0:
                raise ValueError('Versión/juego/quark/ejes no soportados o incompatibles')
            if state_md5 and not re.fullmatch(r'[0-9a-fA-F]{32}', state_md5):
                raise ValueError('MD5 de estado inválido')
            if state_commit and not re.fullmatch(r'[0-9a-fA-F]{7,40}', state_commit):
                raise ValueError('Commit de estado inválido')
            header = dict(version=version, game=game, quark=quark, analog_axes=analog,
                          state_md5=state_md5, state_commit=state_commit)
        elif command == 5:
            if players:
                raise ValueError('Información de jugadores duplicada')
            players = [reader.text(), reader.text()]
            reader.finish()
        elif command == 7:
            winner = reader.integer()
            reader.finish()
            if winner not in (0, 1):
                raise ValueError('Jugador de victoria inválido')
            wins.append(winner)
        else:
            if header is None or reader.integer() != 24 or len(body) <= 4 or (len(body) - 4) % 24:
                raise ValueError(f'Buffer de inputs inválido en {offset}')
            first = count
            for pos in range(4, len(body), 24):
                frame = struct.unpack_from('<I', body, pos)[0]
                if frame != count:
                    raise ValueError(f'ID {frame}, esperado {count}, en offset {offset + 12 + pos}')
                input_hash.update(body[pos:pos + 24])
                count += 1
            # Dojo's first MAPLE_BUFFER uses sequence 0; later batches use frame+1.
            if sequence != first + 1 and not (first == 0 and sequence == 0):
                raise ValueError(f'Secuencia de buffer incompatible en {offset}')
    if header is None or count == 0 or len(players) != 2:
        raise ValueError('Falta identidad, jugadores o inputs')
    return dict(**header, frame_count=count, first_frame=0, last_frame=count - 1,
                players=players, messages=packets, player_win_messages=wins,
                input_sha256=input_hash.hexdigest(), sha256=hashlib.sha256(data).hexdigest(),
                bytes=len(data), format_valid=True, playback_complete=False,
                warning='EOF/framing no prueban final de partida, determinismo ni paridad')


def capture_socket(connection, path, quark, max_bytes=MAX_REPLAY, timeout=120):
    path = Path(path)
    if path.exists() or path.is_symlink():
        raise ValueError('El destino ya existe; no se sobrescribe evidencia')
    positive(max_bytes)
    timeout = positive(timeout)
    partial = path.with_name(path.name + '.partial')
    deadline, total = time.monotonic() + timeout, 0
    try:
        with partial.open('xb') as stream:
            while True:
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise ValueError('Límite total de descarga; captura incompleta')
                connection.settimeout(remaining)
                chunk = connection.recv(min(65536, int(max_bytes) - total + 1))
                if not chunk:
                    break
                if total + len(chunk) > max_bytes:
                    raise ValueError('Límite de bytes; captura incompleta')
                stream.write(chunk)
                total += len(chunk)
    except (socket.timeout, TimeoutError) as error:
        raise ValueError('Timeout; captura incompleta, no EOF') from error
    result = validate_stream(partial.read_bytes(), quark)
    # Exclusive publication: link fails if a different process created the target.
    os.link(partial, path)
    partial.unlink()
    result['termination'] = 'EOF'
    return result


def workspace(path):
    path = Path(path).absolute()
    if path.is_symlink():
        raise ValueError('La raíz administrada no puede ser un symlink')
    path.mkdir(parents=True, exist_ok=True)
    marker = path / MARKER
    if marker.is_symlink():
        raise ValueError('Marker symlink no permitido')
    if marker.exists():
        if read_json(marker) != MAGIC:
            raise ValueError('Marker de workspace desconocido')
    else:
        if any(path.iterdir()):
            raise ValueError('No se adopta un directorio ajeno/no vacío')
        write_json(marker, MAGIC)
    workspace_size(path)
    return path.resolve()


def workspace_size(root):
    size = 0
    if Path(root).is_symlink():
        raise ValueError('Workspace symlink no permitido')
    for base, dirs, files in os.walk(root, followlinks=False):
        for name in dirs + files:
            path = Path(base) / name
            if path.is_symlink():
                raise ValueError(f'Symlink no permitido en workspace: {path}')
        for name in files:
            size += (Path(base) / name).stat().st_size
    return size


def ensure_budget(root, additional, budget=DEFAULT_BUDGET):
    positive(budget)
    if additional < 0 or workspace_size(root) + additional > budget:
        raise ValueError('Presupuesto de almacenamiento insuficiente; no se borrarán archivos automáticamente')


def read_json(path):
    path = Path(path)
    if path.stat().st_size > MAX_REPLAY:
        raise ValueError('JSON demasiado grande')
    return json.loads(path.read_text(encoding='utf-8'))


def write_json(path, value):
    with Path(path).open('x', encoding='utf-8') as stream:
        json.dump(value, stream, ensure_ascii=False, indent=2, allow_nan=False)
        stream.write('\n')


def select_sample(rows, count=5, seed=1, max_duration=300, include=()):
    if type(count) is not int or count <= 0:
        raise ValueError('Cantidad inválida')
    if type(seed) is not int:
        raise ValueError('Seed debe ser un entero')
    positive(max_duration)
    includes = list(dict.fromkeys(parse_target(value) for value in include))
    if len(includes) > count:
        raise ValueError('Más inclusiones obligatorias que plazas de muestra')
    eligible, excluded, seen = [], [], set()
    for row in rows:
        quark = parse_target(row['quark'])
        duration = row.get('duration')
        reason = None
        if quark in seen:
            reason = 'duplicate'
        elif type(duration) not in (int, float) or not math.isfinite(duration) or duration <= 0:
            reason = 'missing/invalid duration'
        elif duration > max_duration:
            reason = 'duration'
        seen.add(quark)
        if reason:
            excluded.append({'quark': quark, 'reason': reason})
        else:
            eligible.append(dict(row, quark=quark))
    # Stable across Python versions: no dependence on random.shuffle's implementation.
    eligible.sort(key=lambda row: (hashlib.sha256(f'{seed}:{row["quark"]}'.encode()).digest(), row['quark']))
    by_id = {row['quark']: row for row in eligible}
    missing = [value for value in includes if value not in by_id]
    ordered = [by_id[value] for value in includes if value in by_id]
    ordered += [row for row in eligible if row['quark'] not in includes]
    return dict(status='READY' if len(eligible) >= count and not missing else 'INSUFFICIENT', seed=seed,
                requested=count, selected=ordered[:count], excluded=excluded, missing_includes=missing,
                eligible=len(eligible), unselected=[r['quark'] for r in ordered[count:]],
                selection_algorithm='sha256-seed-quark-v1',
                coverage='NO VERIFICADA: metadata/lista no son cobertura de gameplay')


def trace_error(trace):
    if not isinstance(trace, list) or len(trace) < 3 or not all(isinstance(row, dict) for row in trace):
        return 'BLOCKED', 'La traza requiere objetos JSON de identidad/frame/end'
    if trace[0].get('kind') != 'identity':
        return 'BLOCKED', 'Falta cabecera de identidad'
    header = trace[0]
    identity = header.get('identity', {})
    if not isinstance(identity, dict) or not all(isinstance(identity.get(key), str) and re.fullmatch(r'[0-9a-f]{64}', identity[key]) for key in IDENTITY_KEYS):
        return 'BLOCKED', 'Identidad ausente/inválida'
    if header.get('initial_state_verified') is not True or header.get('input_alignment_verified') is not True:
        return 'BLOCKED', 'Estado inicial o calendario/input no verificados por el adaptador'
    fields, domain = header.get('fields'), header.get('domain')
    if domain not in DOMAINS or not isinstance(fields, list) or not all(isinstance(f, str) for f in fields):
        return 'BLOCKED', 'Dominio/campos no soportados'
    if len(set(fields)) != len(fields) or not DOMAINS[domain].issubset(fields) or not header.get('anchor'):
        return 'BLOCKED', 'Contrato de observables/ancla incompleto'
    expected = header.get('expected_frames')
    if type(expected) is not int or not 1 <= expected <= 1000000:
        return 'BLOCKED', 'Cantidad esperada de frames inválida'
    end = trace[-1]
    if (end != {'kind': 'end', 'last_frame': expected - 1, 'frames': expected, 'complete': True}
            or type(end.get('last_frame')) is not int or type(end.get('frames')) is not int):
        return 'INCOMPLETE', 'Falta final de replay verificado'
    frames = trace[1:-1]
    if len(frames) != expected:
        return 'INCOMPLETE', 'Cantidad de muestras incompatible'
    for number, frame in enumerate(frames):
        state, inputs = frame.get('state', {}), frame.get('inputs')
        if frame.get('kind') != 'frame' or type(frame.get('frame')) is not int or frame['frame'] != number:
            return 'INCOMPLETE', 'Frames perdidos/duplicados/fuera de orden'
        if not isinstance(state, dict) or any(f not in state or state[f] is None for f in fields):
            return 'INCOMPLETE', 'Observables obligatorios ausentes'
        if not isinstance(inputs, list) or len(inputs) != 2 or any(type(v) is not int or not 0 <= v <= 0xffff for v in inputs):
            return 'INCOMPLETE', 'Inputs consumidos P1/P2 ausentes/inválidos'
    return None


def compare_traces(reference, candidate):
    for name, trace in (('reference', reference), ('candidate', candidate)):
        error = trace_error(trace)
        if error:
            return {'status': error[0], 'reason': name + ': ' + error[1]}
    a, b = reference[0], candidate[0]
    for key in ('identity', 'domain', 'fields', 'anchor', 'expected_frames'):
        if a[key] != b[key]:
            return {'status': 'BLOCKED', 'reason': 'Precondición incompatible: ' + key}
    for left, right in zip(reference[1:-1], candidate[1:-1]):
        if left['inputs'] != right['inputs']:
            return {'status': 'BLOCKED', 'reason': f'Inputs diferentes en frame {left["frame"]}'}
        for field in a['fields']:
            left_value = json.dumps(left['state'][field], sort_keys=True, allow_nan=False)
            right_value = json.dumps(right['state'][field], sort_keys=True, allow_nan=False)
            if left_value != right_value:
                return {'status': 'DIVERGED', 'domain': a['domain'], 'first_difference': {
                    'frame': left['frame'], 'field': field,
                    'reference': left['state'][field], 'candidate': right['state'][field]}}
    return dict(status='PASS', domain=a['domain'], fields=a['fields'], frames=a['expected_frames'],
                scope='Sólo las trazas y precondiciones suministradas; no equivalencia global de hardware')


def read_trace(path):
    path = Path(path)
    if path.stat().st_size > MAX_REPLAY:
        raise ValueError('Traza demasiado grande; reducir dominio o segmentar con anclas explícitas')
    def invalid_constant(value):
        raise ValueError('Constante JSON no finita: ' + value)
    return [json.loads(line, parse_constant=invalid_constant) for line in path.read_text(encoding='utf-8').splitlines() if line.strip()]


def safe_child(root, relative):
    child = root / relative
    if Path(relative).is_absolute() or child.is_symlink() or not child.resolve().is_relative_to(root.resolve()):
        raise ValueError('Ruta fuera del workspace')
    return child


def verify_original_rom(path):
    # Reuse the project's canonical checksum table, not the archive's own CRCs.
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        if len(entries) != 8 or sum(item.file_size for item in entries) != 243269632:
            raise ValueError('El zip no tiene la estructura/tamaño del set original')
    verifier = Path(__file__).with_name('verify_rom.py')
    try:
        result = subprocess.run([sys.executable, str(verifier), '--zip', str(path), '--json'],
                                capture_output=True, text=True, timeout=60)
    except subprocess.TimeoutExpired as error:
        raise ValueError('Timeout comprobando ROM original') from error
    if result.returncode:
        raise ValueError('ROM no original o verificación fallida; ejecutar scripts/verify_rom.py --zip RUTA')


def prepare(root, quark, binary, rom, bios, state, commit, label, budget, dojo_version):
    quark = parse_target(quark)
    if dojo_version != '6.53' or not re.fullmatch(r'[0-9a-f]{40}', commit):
        raise ValueError('Se admite Dojo macOS 6.53 con commit de estado explícito de 40 hex')
    if not re.fullmatch(r'[a-zA-Z0-9_-]{1,48}', label):
        raise ValueError('Etiqueta de sesión inválida')
    metadata = read_json(root / 'replays' / quark / 'download.json')
    replay = root / 'replays' / quark / 'replay.flyr'
    validated = validate_stream(replay.read_bytes(), quark)
    if metadata.get('termination') != 'EOF' or metadata.get('sha256') != validated['sha256']:
        raise ValueError('Captura no validada hasta EOF o hash incompatible')
    binary = Path(binary).resolve(strict=True)
    verify_original_rom(rom)
    if validated['state_commit'] and not commit.startswith(validated['state_commit'].lower()):
        raise ValueError('El commit explícito no coincide con la cabecera del replay')
    if validated['state_md5']:
        with Path(state).open('rb') as stream:
            actual_md5 = hashlib.file_digest(stream, 'md5').hexdigest()
        if actual_md5 != validated['state_md5'].lower():
            raise ValueError('El savestate no coincide con el MD5 del replay')
    sources = [(Path(rom).resolve(strict=True), 'ROMs/kofxi.zip'),
               (Path(bios).resolve(strict=True), 'ROMs/awbios.zip'),
               (Path(state).resolve(strict=True), 'data/kofxi.state.net'),
               (Path(state).resolve(strict=True), 'data/kofxi.state.net.' + commit)]
    bundled = binary.parent.parent / 'Resources' / 'data'
    for name in ('kofxi.zip.nvmem', 'kofxi.zip.nvmem.net'):
        source = bundled / name
        if source.is_file():
            sources.append((source, 'data/' + name))
    ensure_budget(root, sum(src.stat().st_size for src, _ in sources) + MIB, budget)
    profile = root / 'runs' / (quark + '-' + label)
    profile.mkdir(parents=True, exist_ok=False)
    files = []
    for source, relative in sources:
        target = profile / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        files.append(dict(path=target.relative_to(root).as_posix(), sha256=digest(target)))
    for name in ('home', 'replays', 'training'):
        (profile / name).mkdir(exist_ok=True)
    # Pin the caller-selected state locally; no historical-index HTTP request at playback.
    for name, content in (('commits', f'0 {commit} kofxi.state.net;\n'),
                          ('kofxi.state.net.commit', commit + '\n')):
        target = profile / 'data' / name
        target.write_text(content, encoding='ascii')
        files.append(dict(path=target.relative_to(root).as_posix(), sha256=digest(target)))
    data = dict(schema=1, platform='macos', dojo_version=dojo_version, quark=quark,
                binary=str(binary), binary_sha256=digest(binary), files=files,
                replay=replay.relative_to(root).as_posix(), replay_sha256=validated['sha256'],
                frame_count=validated['frame_count'], state_commit=commit,
                profile=profile.relative_to(root).as_posix(),
                capture_adapter='NONE', parity_status='BLOCKED',
                reason='Sin adaptador guest/final ni inicio equivalente demostrado en recomp')
    write_json(profile / 'session.json', data)
    return data


def config_text(port, quark):
    # No user paths in config; ROM is passed as a subprocess argument.
    return ('[config]\nDreamcast.AutoLoadState = no\nDreamcast.AutoSaveState = no\n'
            'Dreamcast.Region = 0\nFetchBoxart = no\nUploadCrashLogs = no\n'
            'Dynarec.Enabled = yes\nrend.vsync = yes\nrend.Resolution = 480\n'
            'SOCDResolution = 2\n[dojo]\nEnable = yes\nReceiving = yes\nActAsServer = no\n'
            f'SpectatorIP = 127.0.0.1\nSpectatorPort = {port}\nQuark = {quark}\nSpectateKey = 2\n'
            'EnableTrainingLua = no\nTraining = no\nLaunchReplay = no\nTransmitting = no\n'
            'TransmitReplays = no\nEnableMemRestore = yes\nRecordMatches = no\n'
            '[network]\nGGPO = no\nEnable = no\nEnableWinFWPolicy = no\n'
            '[input]\nEnableDiagonalCorrection = no\n')


def serve_replay(listener, data, quark, stop, outcome):
    try:
        listener.settimeout(30)
        connection, address = listener.accept()
        with connection:
            connection.settimeout(5)
            expected = spectate_request(quark, '2')
            request = bytearray()
            while len(request) < len(expected):
                chunk = connection.recv(len(expected) - len(request))
                if not chunk:
                    raise ValueError('Petición local incompleta')
                request.extend(chunk)
            if bytes(request) != expected:
                raise ValueError('Petición local distinta de la sesión preparada')
            sent = 0
            for offset, sequence, command, body in messages(data):
                if stop.is_set():
                    break
                connection.sendall(data[offset:offset + 12 + len(body)])
                if command == 6:
                    frames = (len(body) - 4) // 24
                    sent += frames
                    if stop.wait(frames / 720):
                        break
            outcome.update(transport_frames_sent=sent, transport_complete=sent == validate_stream(data, quark)['frame_count'])
    except (OSError, ValueError) as error:
        outcome['server_error'] = str(error)
    finally:
        listener.close()


def run_session(root, session_path, timeout, budget):
    if sys.platform != 'darwin':
        raise ValueError('UNSUPPORTED: aislamiento de ejecución sólo verificado para Dojo macOS; download/validate/sample/compare son portables')
    session_path = Path(session_path).resolve(strict=True)
    if not session_path.is_relative_to(root):
        raise ValueError('La sesión debe estar dentro del workspace')
    metadata = read_json(session_path)
    profile = safe_child(root, metadata['profile'])
    if metadata.get('platform') != 'macos' or metadata.get('dojo_version') != '6.53':
        raise ValueError('Sesión de plataforma/versión incompatible')
    if (profile / 'run.json').exists() or (profile / 'stdout.log').exists():
        raise ValueError('Sesión ya ejecutada; preparar otra etiqueta para repetir')
    binary = Path(metadata['binary'])
    if digest(binary) != metadata['binary_sha256']:
        raise ValueError('Cambió el ejecutable')
    for item in metadata['files']:
        if digest(safe_child(root, item['path'])) != item['sha256']:
            raise ValueError('Cambió un recurso de la sesión')
    replay = safe_child(root, metadata['replay']).read_bytes()
    if hashlib.sha256(replay).hexdigest() != metadata['replay_sha256']:
        raise ValueError('Cambió el replay')
    validated = validate_stream(replay, metadata['quark'])
    if validated['frame_count'] != metadata['frame_count']:
        raise ValueError('Frame count incompatible')
    ensure_budget(root, 9 * MIB, budget)
    stop, outcome = threading.Event(), {}
    listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    listener.bind(('127.0.0.1', 0))
    listener.listen(1)
    port = listener.getsockname()[1]
    config = config_text(port, metadata['quark'])
    with (profile / 'emu.cfg').open('x', encoding='utf-8') as stream:
        stream.write(config)
    server = threading.Thread(target=serve_replay, args=(listener, replay, metadata['quark'], stop, outcome), daemon=True)
    server.start()
    env = os.environ.copy()
    env.update(DOJO_BASE_DIR=str(profile), HOME=str(profile / 'home'), NSUnbufferedIO='YES',
               XDG_CONFIG_HOME=str(profile / 'home'), XDG_DATA_HOME=str(profile / 'home'))
    command = [str(binary), str(profile / 'ROMs/kofxi.zip')]
    start, log_limited, disk_limited, child = time.monotonic(), threading.Event(), threading.Event(), None
    termination, code = 'launch failed', None
    def kill_owned_child():
        try:
            child.kill()
        except ProcessLookupError:
            pass

    def watch_budget():
        # Best effort monitor, not an OS quota: third-party writes may overshoot between checks.
        while not stop.wait(0.25):
            try:
                ensure_budget(root, 0, budget)
            except (ValueError, OSError):
                disk_limited.set()
                kill_owned_child()
                break

    def save_log(pipe):
        total = 0
        with (profile / 'stdout.log').open('xb') as output, pipe:
            while True:
                chunk = pipe.read(65536)
                if not chunk:
                    break
                allowed = max(0, 8 * MIB - total)
                output.write(chunk[:allowed])
                total += len(chunk)
                if total > 8 * MIB:
                    log_limited.set()
                    kill_owned_child()
                    break
    try:
        child = subprocess.Popen(command, cwd=profile, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logger = threading.Thread(target=save_log, args=(child.stdout,), daemon=True)
        logger.start()
        guard = threading.Thread(target=watch_budget, daemon=True)
        guard.start()
        try:
            code = child.wait(timeout=positive(timeout))
            termination = ('storage limit' if disk_limited.is_set() else
                           'log limit' if log_limited.is_set() else 'process exit')
        except subprocess.TimeoutExpired:
            child.kill()
            code = child.wait()
            termination = 'safety timeout; owned child killed'
        logger.join(5)
    finally:
        stop.set()
        listener.close()
        server.join(6)
    result = dict(status='INCOMPLETE', playback_complete=False, parity_status='BLOCKED',
                  termination=termination, returncode=code, elapsed_seconds=round(time.monotonic() - start, 3),
                  command=command, binary_sha256=metadata['binary_sha256'],
                  config_sha256=hashlib.sha256(config.encode()).hexdigest(), transport=outcome,
                  expected_frames=metadata['frame_count'],
                  workspace_bytes=workspace_size(root),
                  reason='Sin adaptador de captura guest/último frame: EOF enviado o salida del proceso no demuestran playback completo')
    write_json(profile / 'run.json', result)
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, default=Path(__file__).resolve().parents[1] / 'artifacts/fightcade')
    parser.add_argument('--budget-mib', type=int, default=512)
    sub = parser.add_subparsers(dest='command', required=True)
    download = sub.add_parser('download', help='descargar y validar un único replay público')
    download.add_argument('target')
    download.add_argument('--timeout', type=float, default=120)
    download.add_argument('--max-mib', type=int, default=32)
    download.add_argument('--redirect', help='fcade:// público ya resuelto explícitamente; no consultar HTTP')
    validate = sub.add_parser('validate', help='validar formato; no acredita EOF ni playback')
    validate.add_argument('file', type=Path)
    validate.add_argument('--quark', required=True)
    prep = sub.add_parser('prepare', help='preparar perfil Dojo macOS 6.53, sin ejecutarlo')
    prep.add_argument('target')
    for name in ('dojo', 'rom', 'bios', 'state'):
        prep.add_argument('--' + name, type=Path, required=True)
    prep.add_argument('--state-commit', required=True)
    prep.add_argument('--dojo-version', choices=['6.53'], required=True)
    prep.add_argument('--label', default='run1')
    run = sub.add_parser('run', help='reproducir captura local vía loopback; sin afirmar paridad')
    run.add_argument('session', type=Path)
    run.add_argument('--timeout', type=float, default=300)
    sample = sub.add_parser('sample', help='selección offline reproducible desde manifiesto')
    sample.add_argument('manifest', type=Path)
    sample.add_argument('--count', type=int, default=5)
    sample.add_argument('--seed', type=int, default=1)
    sample.add_argument('--max-duration', type=float, default=300)
    sample.add_argument('--include', action='append', default=[], help='ID elegible que debe estar en la muestra')
    compare = sub.add_parser('compare', help='comparar trazas JSONL completas de adaptadores')
    compare.add_argument('reference', type=Path)
    compare.add_argument('candidate', type=Path)
    clean = sub.add_parser('clean', help='vaciar sólo el workspace explícito administrado')
    clean.add_argument('--yes', action='store_true', required=True)
    args = parser.parse_args(argv)
    try:
        budget = int(positive(args.budget_mib)) * MIB
        if args.command == 'validate':
            if args.file.stat().st_size > MAX_REPLAY:
                raise ValueError('Replay demasiado grande')
            result = validate_stream(args.file.read_bytes(), args.quark)
            result['termination'] = 'UNKNOWN: validación offline no demuestra EOF del servidor'
        elif args.command == 'sample':
            manifest = read_json(args.manifest)
            rows = manifest if isinstance(manifest, list) else manifest['replays']
            result = select_sample(rows, args.count, args.seed, args.max_duration, args.include)
        elif args.command == 'compare':
            result = compare_traces(read_trace(args.reference), read_trace(args.candidate))
        else:
            root = workspace(args.workspace)
            if args.command == 'download':
                quark = parse_target(args.target)
                positive(args.max_mib)
                timeout = positive(args.timeout)
                limit = min(args.max_mib * MIB, MAX_REPLAY)
                ensure_budget(root, limit + 65536, budget)
                start = time.monotonic()
                key = (parse_redirect(args.redirect, quark) if args.redirect else
                       resolve_key(quark, min(timeout, 20)))
                path = root / 'replays' / quark
                path.mkdir(parents=True, exist_ok=False)
                request = spectate_request(quark, key)
                remaining = timeout - (time.monotonic() - start)
                if remaining <= 0:
                    raise ValueError('Tiempo agotado resolviendo redirect')
                with socket.create_connection((HOST, 7007), timeout=min(remaining, 10)) as connection:
                    connection.sendall(request)
                    remaining = timeout - (time.monotonic() - start)
                    result = capture_socket(connection, path / 'replay.flyr', quark, limit, positive(remaining))
                result.update(source='https://replay.fightcade.com/flycast/flycast_kofxi/' + quark,
                              host=HOST, port=7007, request_hex=request.hex())
                write_json(path / 'download.json', result)
            elif args.command == 'prepare':
                result = prepare(root, args.target, args.dojo, args.rom, args.bios, args.state,
                                 args.state_commit, args.label, budget, args.dojo_version)
            elif args.command == 'run':
                result = run_session(root, args.session, positive(args.timeout), budget)
            else:
                for child in list(root.iterdir()):
                    if child.name == MARKER:
                        continue
                    if child.is_dir():
                        shutil.rmtree(child)
                    else:
                        child.unlink()
                result = {'status': 'CLEANED', 'workspace': str(root), 'bytes_remaining': workspace_size(root)}
        print(json.dumps(result, ensure_ascii=False, indent=2, allow_nan=False))
        return 0 if result.get('status') not in ('BLOCKED', 'INCOMPLETE', 'INSUFFICIENT', 'DIVERGED') else 1
    except (ValueError, OSError, KeyError, TypeError, struct.error, zipfile.BadZipFile) as error:
        print(json.dumps({'status': 'ERROR', 'reason': str(error)}, ensure_ascii=False), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
