"""Selecciona dos equipos con el guardado preparado y comprueba 300 cuadros de combate."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parent


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--sin-ventana', action='store_true', help='Usar el mismo escenario sin vídeo ni salida de audio')
    cli.add_argument('--con-golpes', action='store_true', help='Añadir entradas de ataque de Gai y verificar el daño a Adelheid')
    opciones = cli.parse_args()
    if not (RAIZ / 'data' / 'prepared.flag').is_file():
        cli.error('Abre kofxi_boot.exe una vez (Windows) o ejecuta ./preparar.sh (macOS/Linux) para preparar el juego.')
    perfil = RAIZ / 'saves'
    requeridos = ('console.bin', 'aw_bios_flash.bin')
    if any(not (perfil / n).is_file() for n in requeridos):
        cli.error('Esta prueba usa las dos memorias de Flycast importadas en el perfil del port.')
    padre = AQUI / 'results'
    padre.mkdir(exist_ok=True)
    salida = Path(tempfile.mkdtemp(prefix='versus_', dir=padre))
    copias = salida / 'profile'
    copias.mkdir()
    for n in requeridos:
        shutil.copyfile(perfil / n, copias / n)
    escenario = 'hits.native' if opciones.con_golpes else 'teams.native'
    entorno = os.environ.copy()
    entorno.update(KOFXI_C_FUNCS='none', KOFXI_DECRYPTED_DIR=str(RAIZ / 'data'),
                   KOFXI_SAVE_DIR=str(copias), KOFXI_VERSUS_SPEC=str(AQUI / escenario),
                   KOFXI_VERSUS_OUT=str(salida))
    for nombre in ('KOFXI_CHEATS', 'KOFXI_CHEATS_FILE'):
        entorno.pop(nombre, None)
    modo = ['--no-audio'] if opciones.sin_ventana else ['--window']
    cmd = [str(RAIZ / ('kofxi_boot.exe' if os.name == 'nt' else 'kofxi_boot')), '--config', str(RAIZ / 'config' / 'kofxi.toml'),
           '--rtc-seed', '1', '--max-frames', '12242', '--flash', str(copias / 'console.bin'),
           '--settings', str(copias / 'isolated.settings'), '--bindings', str(copias / 'isolated.bindings'),
           '--report', str(salida / 'report.log'), *modo]
    print(f'Se probará una copia del perfil. Resultados en {salida}', flush=True)
    with (salida / 'run.log').open('wb') as log:
        codigo = subprocess.run(cmd, cwd=salida, env=entorno, stdout=log, stderr=subprocess.STDOUT).returncode
    registro = salida / 'events.ndjson'
    if codigo or not registro.exists():
        raise RuntimeError(f'Revisa run.log. Código de salida {codigo}.')
    eventos = [json.loads(linea) for linea in registro.read_text(encoding='utf-8').splitlines() if linea]
    muestras = [e for e in eventos if e['kind'] == 'sample']
    completo = any(e['kind'] == 'complete' and e.get('fight_frames') == 300 for e in eventos)
    orden = {e['player'] for e in eventos if e['kind'] == 'order_transition' and e['count'] == 3}
    luchadores = [s['char_id'] for s in muestras[0]['players']] if muestras else []
    if not completo or orden != {1, 2} or luchadores != [33, 35]:
        raise RuntimeError('El juego no confirmó ambos equipos y los 300 cuadros. Revisa events.ndjson.')
    if opciones.con_golpes:
        antes = muestras[0]['players'][1]['health']
        despues = muestras[-1]['players'][1]['health']
        if despues >= antes:
            raise RuntimeError('Las entradas de ataque no redujeron la vida de Adelheid.')
        print(f'Vida de Adelheid: {antes} al comienzo, {despues} al terminar.')
    print('PASS. Entraron los dos equipos. Gai y Adelheid completaron 300 cuadros de combate.')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, RuntimeError) as exc:
        sys.exit(f'Prueba incompleta. {exc}')
