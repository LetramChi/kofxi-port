"""Importa una instalación preparada de Fase 6/7 a un kit nuevo de Fase 8.3."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import tempfile
import tomllib
from player_config import compact

TEMPLATE_SHA256 = '2eef58defe553060f5ae54359561ea411ae7fc976b49d5beaa9fabf9c1fd2952'
PADS = {'keyboard': 'teclado_p1', 'keyboard2': 'teclado_p2',
        'gamepad': 'mando_p1', 'gamepad2': 'mando_p2'}
SWITCHES = set('cheat_p1_health cheat_p2_health cheat_p1_super cheat_p2_super cheat_p1_tag '
               'cheat_p2_tag cheat_p2_ko cheat_p1_ko unlock_bosses same_chars cheat_time_stop '
               'cheat_ldm_any cheat_cpu_stop fps'.split())
INTEGERS = set('scale volume cheat_judge cheat_stage cheat_vs_limit cheat_round_time'.split())
STRINGS = {'filter','textures','present'}

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def lines(path):
    if not path.is_file():
        return []
    data = path.read_bytes()
    try:
        return data.decode('utf-8-sig').splitlines()
    except UnicodeDecodeError:
        return data.decode('cp1252').splitlines()

def pairs(path):
    section = ''
    for raw in lines(path):
        raw = raw.strip()
        if not raw or raw.startswith(('#',';')):
            continue
        if raw.startswith('[') and raw.endswith(']'):
            section = raw[1:-1].strip().lower()
        elif '=' in raw:
            key,value = raw.split('=',1)
            yield section,key.strip().lower(),value.strip()

def value_toml(value):
    return json.dumps(value, ensure_ascii=False)

def profile(old):
    desktop = {'mostrar_consola':False, 'pantalla_completa':False, 'mostrar_overlay':True,
               'archivo_overlay':'overlays/kofxi.png'}
    for _, key, value in pairs(old/'kofxi.cfg'):
        value = value.strip('"')
        if key == 'archivo_overlay':
            desktop[key] = value.replace('\\','/')
        elif key in ('pantalla_completa','mostrar_overlay'):
            word = value.casefold()
            if word in ('si','sí','on','1','yes','true'): desktop[key] = True
            elif word in ('no','off','0','false'): desktop[key] = False
    settings = dict((k,v) for _,k,v in pairs(old/'guardados/settings.txt'))
    player = {}
    for k,v in settings.items():
        if k in SWITCHES: player[k] = v == 'on'
        if k in INTEGERS: player[k] = int(v,10)
        if k in STRINGS: player[k] = v
    if settings.get('cheat_judge_p1') == 'on' and not player.get('cheat_judge'):
        player['cheat_judge'] = 1
    tables = {'escritorio':desktop,'jugador':player,'mandos':{},**{v:{} for v in PADS.values()}}
    for section,k,v in pairs(old/'guardados/mandos.txt'):
        if section in PADS: tables[PADS[section]][k] = v
        elif not section and k in ('version','deadzone','trigger_ramp'): tables['mandos'][k] = int(v)
    return tables

def run(old, new):
    old, new = old.resolve(), new.resolve()
    if old == new or old.is_relative_to(new) or new.is_relative_to(old):
        raise ValueError('Elige dos carpetas separadas y extrae la Fase 8.3 en una carpeta nueva.')
    source = old/'config/kofxi.toml'
    target = new/'config/kofxi.toml'
    if not source.is_file() or not (old/'datos').is_dir():
        raise ValueError('Selecciona la carpeta de la Fase 6/7 que contiene datos y config.')
    previous = source.read_text(encoding='utf-8-sig')
    if 'escritorio' in tomllib.loads(previous):
        raise ValueError('El origen ya contiene el formato unificado. Selecciona el kit de Fase 6/7.')
    files = {}
    def add(rel, path):
        if rel in files and files[rel] != path:
            raise ValueError(f'Dos archivos de origen corresponden a {rel}.')
        files[rel] = path
    chips = json.loads((new/'tools/chips.json').read_text(encoding='utf-8'))
    for chip in chips:
        name = chip['nombre']+'.dec'
        p = old/'datos'/name
        if not p.is_file() or digest(p) != chip['sha256_dec']:
            raise ValueError(f'Falta o difiere el chip preparado {name}.')
        add(Path('data')/name,p)
    payload = old/'config/extracted/kofxi_payload.bin'
    with (old/'datos'/(chips[0]['nombre']+'.dec')).open('rb') as f:
        f.seek(0x100)
        expected = f.read(0x122820)
    if not payload.is_file() or payload.read_bytes() != expected:
        raise ValueError('El payload preparado no coincide con el primer chip del juego.')
    add(Path('config/extracted/kofxi_payload.bin'),payload)
    if (old/'datos/preparado.txt').is_file():
        add(Path('data/prepared.flag'),old/'datos/preparado.txt')
    for p in (old/'guardados').glob('*.bin'):
        add(Path('saves')/('console.bin' if p.name.casefold() == 'consola.bin' else p.name),p)
    if (old/'guardados/ultima_sesion.txt').is_file():
        add(Path('logs/phase7_last_session.log'),old/'guardados/ultima_sesion.txt')
    for p in (old/'overlays').rglob('*'):
        if p.is_file() and p.suffix.lower()=='.png':
            add(p.relative_to(old),p)
    tables = profile(old)
    overlay = tables['escritorio']['archivo_overlay']
    if overlay:
        p = (old/overlay).resolve()
        if p.is_file() and p.is_relative_to(old):
            rel = p.relative_to(old)
            if not rel.parts or rel.parts[0].lower()!='overlays': rel=Path('overlays')/p.name
            add(rel,p)
            tables['escritorio']['archivo_overlay'] = rel.as_posix()
    front = []
    for name,fields in tables.items():
        front.append(f'[{name}]')
        front.extend(f'{value_toml(k)} = {value_toml(v)}' for k,v in fields.items())
        front.append('')
    # Keys are ASCII identifiers in both menus. Keep normal TOML keys simple for hand editing.
    import re
    front=[re.sub(r'^"([a-zA-Z0-9_-]+)" = ',r'\1 = ',line) for line in front]
    document = ('# KOF XI para Windows. Ajustes de la instalación importada.\n'+'\n'.join(front)+'\n'+compact(previous)).encode('utf-8')
    tomllib.loads(document.decode('utf-8'))
    original = target.read_bytes()
    if original != document and hashlib.sha256(original).hexdigest() != TEMPLATE_SHA256:
        raise ValueError('El TOML de destino ya tiene cambios. Importa en una copia nueva del kit.')
    todo=[]
    for rel,p in files.items():
        out = new/rel
        if out.exists():
            if not out.is_file() or digest(out) != digest(p):
                raise ValueError(f'El destino ya contiene una versión diferente de {rel}.')
        else:
            todo.append((out,p))
    # Validate the complete inventory first. Durable copies are installed one by one; a retry
    # recognises matching files. The unified config is committed last.
    for out,p in todo:
        out.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=out.parent,delete=False) as temp:
            name=Path(temp.name)
        try:
            shutil.copyfile(p,name)
            if digest(name)!=digest(p): raise OSError(f'Falló la copia de {p.name}.')
            # Never replace an established destination in a concurrent import.
            try: os.link(name,out)
            except FileExistsError:
                if digest(out)!=digest(p): raise
            except OSError:
                if os.name!='nt': raise
                try: name.rename(out)
                except FileExistsError:
                    if digest(out)!=digest(p): raise
        finally:
            name.unlink(missing_ok=True)
    if original != document:
        with tempfile.NamedTemporaryFile(dir=target.parent,delete=False) as temp:
            name=Path(temp.name)
        try:
            name.write_bytes(document)
            if target.read_bytes()!=original: raise ValueError('El TOML de destino cambió durante la importación.')
            name.replace(target)
        finally:
            name.unlink(missing_ok=True)
    print(f'Importación completada en {new}. Ya puedes abrir kofxi_boot.exe en la raíz de esa carpeta.')
