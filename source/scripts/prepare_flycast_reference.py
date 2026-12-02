#!/usr/bin/env python3
"""Copy a user-supplied Flycast distribution into a fresh, isolated reference directory.

Never copies user config, mappings, saves, replays or credentials. Does not launch.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
from pathlib import Path


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--installation', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--probe-frames', type=int, default=300)
    parser.add_argument('--stop-at-selection', action='store_true',
                        help='exit once scene 0x0301 has selection phase 17')
    parser.add_argument('--start-pulse-at', type=int,
                        help='optional single Start pulse at this vblank callback index')
    parser.add_argument('--start-pulse-frames', type=int, default=10)
    parser.add_argument('--coin-pulse-mask', type=lambda value: int(value, 0),
                        choices=(0x800, 0x100),
                        help='experimental coin mapping hypothesis; requires Start pulse')
    parser.add_argument('--coin-pulse-at', type=int, default=1160)
    parser.add_argument('--coin-pulse-frames', type=int, default=10)
    args = parser.parse_args()
    if not 1 <= args.probe_frames <= 10000:
        raise ValueError('--probe-frames must be between 1 and 10000')
    if args.start_pulse_at is not None and not (
            1 <= args.start_pulse_at <= args.probe_frames and
            1 <= args.start_pulse_frames <= args.probe_frames - args.start_pulse_at):
        raise ValueError('Start pulse must fit within the probe, with a later release callback')
    if args.coin_pulse_mask is not None and not (
            args.start_pulse_at is not None and 1 <= args.coin_pulse_at and
            1 <= args.coin_pulse_frames and
            args.coin_pulse_at + args.coin_pulse_frames < args.start_pulse_at):
        raise ValueError('Coin pulse must finish before the Start pulse')
    source, out = args.installation.resolve(), args.out.resolve()
    if out.exists():
        raise ValueError(f'Refusing to replace existing directory: {out}')
    if source == out or source in out.parents or out in source.parents:
        raise ValueError('Reference directory must be separate from the installation')
    names = ['flycast.exe', 'ROMs/kofxi.zip', 'ROMs/awbios.zip']
    names += [p.name for p in sorted(source.glob('*.dll'))]
    for name in names:
        if not (source / name).is_file():
            raise FileNotFoundError(source / name)
    out.mkdir(parents=True)
    manifest = []
    for name in names:
        target = out / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / name, target)
        original_hash, copied_hash = digest(source / name), digest(target)
        if original_hash != copied_hash:
            raise RuntimeError(f'Copy differs: {name}')
        manifest.append({'file': name, 'bytes': target.stat().st_size,
                         'sha256': copied_hash})
    (out / 'data').mkdir()
    # Windows Dojo 6.46 setupPath() places config beside the executable and
    # writable data in its data/ directory. Use a new config, never the user's.
    (out / 'emu.cfg').write_text(
        '[config]\nDreamcast.AutoLoadState = no\nDreamcast.AutoSaveState = no\n'
        'FetchBoxart = no\nUploadCrashLogs = no\nLuaFileName = reference-probe.lua\n'
        'Dynarec.Enabled = yes\nrend.vsync = no\nrend.Resolution = 480\n'
        'SOCDResolution = 2\n'
        f'Dreamcast.ContentPath = {(out / "ROMs").as_posix()}\n'
        '[dojo]\nEnableTrainingLua = no\nTraining = no\nLaunchReplay = no\n'
        'TransmitReplays = no\nTransmitting = no\nEnable = no\n'
        '[network]\nEnable = no\nGGPO = no\nEnableWinFWPolicy = no\n'
        '[input]\nEnableDiagonalCorrection = no\n', encoding='utf-8')
    log = json.dumps((out / 'reference-probe.ndjson').as_posix())
    pulse = ''
    if args.start_pulse_at is not None:
        pulse = f'''    -- DC Start mask, before the Atomiswave controller mapping.
    if count >= {args.start_pulse_at} and count < {args.start_pulse_at + args.start_pulse_frames} then
      flycast.input.pressButtons(1, 8)
    else
      flycast.input.releaseButtons(1, 8)
    end
'''
    if args.coin_pulse_mask is not None:
        pulse += f'''    -- Mapping hypothesis only; consumption is checked separately.
    if count >= {args.coin_pulse_at} and count < {args.coin_pulse_at + args.coin_pulse_frames} then
      flycast.input.pressButtons(1, {args.coin_pulse_mask})
    else
      flycast.input.releaseButtons(1, {args.coin_pulse_mask})
    end
'''
    (out / 'reference-probe.lua').write_text(r'''-- Isolated capability probe; no guest-memory writes. Optional Start pulse recorded in preparation.json.
local output = assert(io.open(LOG_PATH, "w"))
local count = 0
output:write('{"kind":"probe","cpu_registers":false,"irq":false}\n')
output:flush()
flycast_callbacks = {
  vblank = function()
    count = count + 1
INPUT_PULSE
    local scene = flycast.memory.read32(0x8c27cb64)
    local selection_phase = flycast.memory.read8(0x8c18f184)
    output:write(string.format(
      '{"kind":"vblank","sample":%d,"api_frame":%d,"scene":%u,"scene_counter":%u,"signature":%u,"sel_phase":%u,"order_phase":%u,"p1_buttons":%u,"p2_buttons":%u}\n',
      count, flycast.state.getFrameNumber(), scene,
      flycast.memory.read32(0x8c27cb90), flycast.memory.read32(0x8c10ff50),
      selection_phase, flycast.memory.read8(0x8c18f1fe),
      flycast.input.getButtons(1), flycast.input.getButtons(2)))
    if count % 30 == 0 then output:flush() end
    if count >= PROBE_FRAMES or (STOP_AT_SELECTION and scene % 65536 == 0x0301 and selection_phase == 17) then
      output:flush()
      flycast.emulator.exit()
    end
  end,
  terminate = function() output:flush() end
}
'''.replace('LOG_PATH', log).replace('PROBE_FRAMES', str(args.probe_frames))
       .replace('INPUT_PULSE\n', pulse), encoding='utf-8')
    probe_file = out / 'reference-probe.lua'
    probe_file.write_text(probe_file.read_text(encoding='utf-8').replace(
        'STOP_AT_SELECTION', 'true' if args.stop_at_selection else 'false'), encoding='utf-8')
    command = [str(out / 'flycast.exe'), str(out / 'ROMs/kofxi.zip')]
    report = {'source': str(source), 'copies': manifest, 'command': command,
              'probe_frames': args.probe_frames,
              'stop_at_selection': args.stop_at_selection,
              'initial_config_sha256': digest(out / 'emu.cfg'),
              'probe_source_sha256': digest(out / 'reference-probe.lua'),
              'input_profile': {'SOCDResolution': 2, 'EnableDiagonalCorrection': False},
              'start_pulse': ({'at_callback': args.start_pulse_at,
                               'frames': args.start_pulse_frames, 'dc_mask': 8}
                              if args.start_pulse_at is not None else None),
              'coin_pulse_hypothesis': ({'at_callback': args.coin_pulse_at,
                                         'frames': args.coin_pulse_frames,
                                         'mask': args.coin_pulse_mask}
                                        if args.coin_pulse_mask is not None else None),
              'scope': 'Prepared only; Lua capability and frame alignment unverified. No CPU/IRQ capture.'}
    (out / 'preparation.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Prepared isolated reference: {out}')


if __name__ == '__main__':
    main()
