"""Upgrade the desktop TOML while preserving settings, comments and control bindings."""
from pathlib import Path
import re
import tempfile
import tomllib

BUILD_SECTIONS = {'functions', 'relocations'}
RETIRED = {'mode', 'versus_spec', 'cheat_rematch', 'cheat_rematch_free_play', 'dbg0', 'dbg1', 'dbg2',
           *(f'char{i}' for i in range(6))}
HEADER = re.compile(r'^\s*\[{1,2}([A-Za-z0-9_.-]+)\]{1,2}\s*(?:#.*)?$')
FIELD = re.compile(r'^\s*["\']?([A-Za-z0-9_-]+)["\']?\s*=')


def compact(text):
    original = tomllib.loads(text)
    expected = {k: v for k, v in original.items() if k not in BUILD_SECTIONS}
    if 'jugador' in expected:
        expected['jugador'] = {k: v for k, v in expected['jugador'].items() if k not in RETIRED}
    if expected == original:
        return text
    kept = []
    section = ''
    for line in text.splitlines(keepends=True):
        header = HEADER.fullmatch(line.rstrip('\r\n'))
        if header:
            section = header[1]
        if section in BUILD_SECTIONS:
            continue
        field = FIELD.match(line)
        if section == 'jugador' and field and field[1] in RETIRED:
            continue
        kept.append(line)
    result = ''.join(kept).replace(
        '# F2 guarda aquí los ajustes y trucos. F1 guarda las asignaciones de los dos jugadores.',
        '# F2 abre Controllers, System y Cheats.')
    if tomllib.loads(result) != expected:
        raise ValueError('El TOML contiene una edición personalizada. Se conserva el archivo original.')
    return result


def upgrade(path: Path):
    before = path.read_bytes()
    prefix = b'\xef\xbb\xbf' if before.startswith(b'\xef\xbb\xbf') else b''
    after = prefix + compact(before.decode('utf-8-sig')).encode('utf-8')
    if after == before:
        return
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
        name = Path(f.name)
    try:
        name.write_bytes(after)
        if path.read_bytes() != before:
            raise ValueError('El TOML cambió durante la preparación. Cierra el juego y vuelve a ejecutar el CMD.')
        name.replace(path)
    finally:
        name.unlink(missing_ok=True)
