"""Start an interactive Windows game without the automated versus driver."""
from datetime import datetime, timezone
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--max-frames', type=int, default=0)
    parser.add_argument('--no-audio', action='store_true')
    parser.add_argument('--present-mode', choices=('vsync', 'mailbox', 'immediate'),
                        default='vsync')
    parser.add_argument('--fresh', action='store_true',
                        help='arrancar con flash nueva (la de recomp/defaults y la AW en blanco) en vez '
                             'de la persistente; el test menu guarda en la persistente')
    parser.add_argument('--cheats-file', type=Path,
                        help='archivo de cheats en caliente (KOFXI_CHEATS_FILE); si no existe se crea desde '
                             'recomp/defaults/cheats-template.txt. Editalo con el juego corriendo.')
    parser.add_argument('--cheats', default='',
                        help='cheats fijos de arranque (KOFXI_CHEATS), por ejemplo "stage5,dbg1=0x4000000"')
    parser.add_argument('--unthrottled', action='store_true',
                        help='disable guest-clock pacing for performance experiments')
    args = parser.parse_args()
    binary = ROOT / 'build/recomp-win-window/games/kofxi/kofxi_boot.exe'
    if not binary.is_file():
        raise FileNotFoundError(binary)
    stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')
    out = ROOT / 'artifacts/freeplay-windows' / stamp
    save = out / 'save'
    save.mkdir(parents=True)
    # Flashes persistentes: SAVE&EXIT del test menu escribe la flash de consola y el juego la de AW; se
    # conservan entre sesiones (y entre reinicios del sistema). --fresh las reinicia desde cero.
    persistent = ROOT / 'artifacts/freeplay-windows/persistent'
    persistent_save = persistent / 'save'
    persistent_save.mkdir(parents=True, exist_ok=True)
    console_flash = persistent / 'console-flash.bin'
    aw_flash = persistent_save / 'aw_bios_flash.bin'
    if args.fresh or not console_flash.is_file():
        shutil.copyfile(ROOT / 'recomp/defaults/kofxi_unlocked_console_flash.bin', console_flash)
    if args.fresh or not aw_flash.is_file():
        aw_flash.write_bytes(b'\xff' * 0x20000)
    initial_aw_flash = aw_flash
    env = {k: v for k, v in os.environ.items()
           if not k.startswith(('KOFXI_', 'DREAM_'))}
    env['KOFXI_SAVE_DIR'] = str(persistent_save)
    if args.cheats:
        env['KOFXI_CHEATS'] = args.cheats
    if args.cheats_file:
        cheats_file = args.cheats_file if args.cheats_file.is_absolute() else ROOT / args.cheats_file
        cheats_file.parent.mkdir(parents=True, exist_ok=True)
        if not cheats_file.is_file():
            shutil.copyfile(ROOT / 'recomp/defaults/cheats-template.txt', cheats_file)
        env['KOFXI_CHEATS_FILE'] = str(cheats_file)
        print(f'Cheats en caliente: {cheats_file} (editalo con el juego corriendo)', flush=True)
    env['KOFXI_C_FUNCS'] = 'none'
    env['KOFXI_ARCADE_CAPTURE_DIR'] = str(out)
    env['KOFXI_ARCADE_KEYFRAME_EVERY'] = '0'
    command = [str(binary), '--config', str(ROOT / 'recomp/games/kofxi/kofxi.toml'),
               '--window', '--fps', '--present-mode', args.present_mode, '--rtc-seed', '1',
               '--flash', str(console_flash), '--flash-persist',
               '--bindings', str(ROOT / 'artifacts/windows-player-bindings.txt'),
               '--report', str(out / 'report.txt')]
    if args.max_frames:
        command += ['--max-frames', str(args.max_frames)]
    if args.no_audio:
        command.append('--no-audio')
    if args.unthrottled:
        command.append('--unthrottled')
    metadata = dict(command=command, mode='freeplay', automatic_versus_driver=False,
        recording=True, manual_c_functions='none',
        seed=1, keyframe_every=0, audio_enabled=not args.no_audio,
        present_mode=args.present_mode, unthrottled=args.unthrottled,
        binary_sha256=digest(binary),
        rom_sha256={path.name: digest(path) for path in sorted((ROOT / 'decrypted').glob('ax32*.dec'))},
        persistent_flash=str(console_flash), fresh_flash=args.fresh,
        initial_flash_sha256=digest(console_flash),
        initial_aw_bios_flash_sha256=digest(initial_aw_flash))
    (out / 'launch.json').write_text(json.dumps(metadata, indent=2) + '\n')
    print('Juego libre: teclado activo desde el arranque.', flush=True)
    print('5 = moneda; Enter = Start; flechas = direccion.', flush=True)
    print('Z/X/A/S/C = LP/HP/LK/HK/E. F1 = controles; F10 = FPS.', flush=True)
    print(f'Registro: {out}', flush=True)
    print('Grabacion activa: inputs.csv y events.ndjson.', flush=True)
    with (out / 'stdout.txt').open('w') as stdout, (out / 'stderr.txt').open('w') as stderr:
        proc = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stdout, stderr=stderr)
        try:
            rc = proc.wait()
        except KeyboardInterrupt:
            proc.terminate()
            proc.wait()
            rc = 130
    print(f'Fin de la sesion: {rc}. Registro: {out}', flush=True)
    inputs = out / 'inputs.csv'
    events = out / 'events.ndjson'
    metadata.update(returncode=rc, inputs_recorded=inputs.exists() and inputs.stat().st_size > 100,
                    events_recorded=events.exists() and events.stat().st_size > 100)
    if metadata['inputs_recorded']:
        metadata['inputs_sha256'] = digest(inputs)
    if metadata['events_recorded']:
        metadata['events_sha256'] = digest(events)
    (out / 'launch.json').write_text(json.dumps(metadata, indent=2) + '\n')
    if not metadata['inputs_recorded'] or not metadata['events_recorded']:
        print('No se obtuvo una grabacion util de entradas y eventos.', file=sys.stderr)
    if rc:
        print((out / 'stderr.txt').read_text(errors='replace'))
    return rc


if __name__ == '__main__':
    try:
        sys.exit(main())
    except OSError as error:
        print(f'Error: {error}', file=sys.stderr)
        sys.exit(2)
