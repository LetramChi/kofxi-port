#!/usr/bin/env python3
"""
aica_tool.py — Conversor de audio AICA ADPCM y SOSB/SMLT de Dreamcast/Atomiswave.

Soporta:
  - P04: datos AICA 4-bit ADPCM crudos -> WAV
  - OSB (SOSB): bancos de sonido con múltiples programas -> WAV individuales
  - MLT (SMLT): contenedores multi-banco -> extracción de bancos SOSB

Uso:
    python aica_tool.py p04-to-wav <archivo.p04> [-r 22050] [-o salida.wav]
    python aica_tool.py osb-info <archivo.osb>
    python aica_tool.py osb-extract <archivo.osb> [-o dir_salida] [-r 22050]
    python aica_tool.py mlt-info <archivo.mlt>
    python aica_tool.py mlt-extract <archivo.mlt> [-o dir_salida]
    python aica_tool.py batch <directorio> [-o dir_salida] [-r 22050]
"""

import struct
import sys
import os
import argparse
import wave

# ---------------------------------------------------------------------------
# Constantes AICA ADPCM
# ---------------------------------------------------------------------------
# Tabla de escala para decodificación Yamaha/AICA 4-bit ADPCM
AICA_SCALE_TABLE = [
    0x0E6, 0x0E6, 0x0E6, 0x0E6, 0x133, 0x199, 0x200, 0x266,
    0x0E6, 0x0E6, 0x0E6, 0x0E6, 0x133, 0x199, 0x200, 0x266,
]

AICA_STEP_MIN = 0x007F
AICA_STEP_MAX = 0x6000

# Magics
SOSB_MAGIC = b'SOSB'
SOSP_MAGIC = b'SOSP'
ENDP_MAGIC = b'ENDP'
SMLT_MAGIC = b'SMLT'

# Tamaño de cada SOSP entry (incluyendo ENDP)
SOSP_ENTRY_SIZE = 64

# ---------------------------------------------------------------------------
# Decodificación AICA ADPCM
# ---------------------------------------------------------------------------
def decode_aica_adpcm(data, n_samples=None):
    """
    Decodificar datos AICA 4-bit ADPCM a PCM16.

    Args:
        data: bytes de datos ADPCM (cada byte = 2 muestras, nibble bajo primero)
        n_samples: número de muestras a decodificar (None = todas)

    Returns:
        bytearray de PCM16 LE (2 bytes por muestra)
    """
    sample = 0
    step = 0x7F
    output = bytearray()

    total = n_samples if n_samples else len(data) * 2

    for i in range(len(data)):
        if len(output) // 2 >= total:
            break

        byte = data[i]
        # Nibble bajo primero, luego nibble alto
        for shift in (0, 4):
            if len(output) // 2 >= total:
                break

            nibble = (byte >> shift) & 0x0F

            # Calcular diferencia
            diff = (step * ((nibble & 0x07) * 2 + 1)) >> 3
            if nibble & 0x08:
                diff = -diff

            # Actualizar muestra
            sample = max(-32768, min(32767, sample + diff))

            # Actualizar step
            step = (step * AICA_SCALE_TABLE[nibble]) >> 8
            step = max(AICA_STEP_MIN, min(AICA_STEP_MAX, step))

            # Escribir PCM16 LE
            output.extend(struct.pack('<h', sample))

    return bytes(output)

def write_wav(filename, pcm_data, sample_rate=22050, channels=1, bits_per_sample=16):
    """Escribir datos PCM a archivo WAV."""
    with wave.open(filename, 'wb') as wf:
        wf.setnchannels(channels)
        wf.setsampwidth(bits_per_sample // 8)
        wf.setframerate(sample_rate)
        wf.writeframes(pcm_data)

# ---------------------------------------------------------------------------
# Parsing SOSB (OSB)
# ---------------------------------------------------------------------------
def parse_sosb(data, offset=0):
    """
    Parsear header SOSB y sus programas SOSP.

    Returns:
        dict con estructura del banco de sonido
    """
    magic = data[offset:offset+4]
    if magic != SOSB_MAGIC:
        raise ValueError(f"No es un archivo SOSB (magic: {magic})")

    version = struct.unpack_from('<I', data, offset + 4)[0]
    data_size = struct.unpack_from('<I', data, offset + 8)[0]
    n_programs = struct.unpack_from('<I', data, offset + 12)[0]

    # Leer tabla de offsets
    prog_offsets = []
    for i in range(n_programs):
        off = struct.unpack_from('<I', data, offset + 16 + i * 4)[0]
        prog_offsets.append(off)

    # Parsear cada programa SOSP
    programs = []
    for i, poff in enumerate(prog_offsets):
        abs_off = offset + poff
        if abs_off + 4 > len(data):
            break

        prog_magic = data[abs_off:abs_off+4]
        if prog_magic != SOSP_MAGIC:
            programs.append({
                'index': i,
                'offset': poff,
                'valid': False,
                'magic': prog_magic,
            })
            continue

        # SOSP layout (INGS Manatee engine):
        #   0-3: "SOSP" magic
        #   4-5: format flags (typically 0x0100 = ADPCM4)
        #   6-7: SA lo (sample start address, u16 LE, absolute offset within SOSB)
        #   8-9: LSA (loop start, samples from SA)
        #  10-11: LEA (loop end / total sample count, u16 LE)
        #  12-59: AICA channel parameters (envelope, pitch, etc.)
        #  60-63: "ENDP" terminator
        format_flags = struct.unpack_from('<H', data, abs_off + 4)[0]
        sa_lo = struct.unpack_from('<H', data, abs_off + 6)[0]
        lsa = struct.unpack_from('<H', data, abs_off + 8)[0]
        lea = struct.unpack_from('<H', data, abs_off + 10)[0]

        # SA high bits from format_flags byte 0 (bits 7-0)
        sa_hi = format_flags & 0xFF
        sa = (sa_hi << 16) | sa_lo

        # All KOF NW sounds use ADPCM4 format
        pcm_format = 2  # ADPCM4
        n_samples = lea + 1 if lea > 0 else 0

        # Calculate audio data size from next program's SA
        if i + 1 < len(prog_offsets):
            next_abs = offset + prog_offsets[i + 1]
            if next_abs + 8 <= len(data) and data[next_abs:next_abs+4] == SOSP_MAGIC:
                next_flags = struct.unpack_from('<H', data, next_abs + 4)[0]
                next_sa_lo = struct.unpack_from('<H', data, next_abs + 6)[0]
                next_sa_hi = next_flags & 0xFF
                next_sa = (next_sa_hi << 16) | next_sa_lo
                audio_size = next_sa - sa if next_sa > sa else (n_samples + 1) // 2
            else:
                audio_size = (n_samples + 1) // 2
        else:
            # Last program: data extends to data_size boundary or EOF
            audio_size = (n_samples + 1) // 2

        programs.append({
            'index': i,
            'offset': poff,
            'valid': True,
            'pcm_format': pcm_format,
            'pcm_format_name': 'ADPCM4',
            'format_flags': format_flags,
            'sa': sa,
            'lsa': lsa,
            'lea': lea,
            'audio_size': audio_size,
            'n_samples': n_samples,
        })

    return {
        'magic': 'SOSB',
        'version': version,
        'data_size': data_size,
        'n_programs': n_programs,
        'programs': programs,
        'base_offset': offset,
    }

# ---------------------------------------------------------------------------
# Parsing SMLT (MLT)
# ---------------------------------------------------------------------------
def parse_smlt(data):
    """Parsear header SMLT."""
    magic = data[:4]
    if magic != SMLT_MAGIC:
        raise ValueError(f"No es un archivo SMLT (magic: {magic})")

    version = struct.unpack_from('<I', data, 4)[0]
    n_banks = struct.unpack_from('<I', data, 8)[0]
    mlt_id = struct.unpack_from('<I', data, 12)[0]

    banks = []
    for i in range(n_banks):
        off = 0x20 + i * 32
        entry = data[off:off+32]
        bank_magic = entry[:4].decode('ascii', errors='replace')
        bank_id = struct.unpack_from('<I', entry, 4)[0]
        rom_offset = struct.unpack_from('<I', entry, 8)[0]
        bank_size = struct.unpack_from('<I', entry, 12)[0]
        banks.append({
            'magic': bank_magic,
            'id': bank_id,
            'rom_offset': rom_offset,
            'size': bank_size,
        })

    # Los datos de banco están embebidos después de los headers
    data_start = 0x20 + n_banks * 32

    return {
        'magic': 'SMLT',
        'version': version,
        'n_banks': n_banks,
        'id': mlt_id,
        'banks': banks,
        'data_start': data_start,
    }

# ---------------------------------------------------------------------------
# Extracción de audio
# ---------------------------------------------------------------------------
def extract_sosb_program(data, sosb_info, prog_idx, sample_rate=22050):
    """
    Extraer un programa SOSP como datos PCM.

    Returns:
        (pcm_bytes, sample_rate) o None si no es válido
    """
    if prog_idx >= len(sosb_info['programs']):
        return None

    prog = sosb_info['programs'][prog_idx]
    if not prog['valid']:
        return None

    base = sosb_info['base_offset']
    sa = prog['sa']
    n_samples = prog['n_samples']

    if n_samples == 0:
        return None

    # All KOF NW SOSB programs use ADPCM4
    adpcm_size = (n_samples + 1) // 2
    start = base + sa
    audio_data = data[start:start + adpcm_size]
    if len(audio_data) == 0:
        return None
    pcm = decode_aica_adpcm(audio_data, n_samples)
    return (pcm, sample_rate)

# ---------------------------------------------------------------------------
# Comando: p04-to-wav
# ---------------------------------------------------------------------------
def cmd_p04_to_wav(args):
    """Convertir archivo P04 (AICA ADPCM crudo) a WAV."""
    with open(args.file, 'rb') as f:
        data = f.read()

    rate = args.rate
    print(f"Decodificando AICA ADPCM: {os.path.basename(args.file)}")
    print(f"  Tamaño entrada: {len(data)} bytes")
    print(f"  Muestras: {len(data) * 2}")
    print(f"  Duración: {len(data) * 2 / rate:.2f}s @ {rate} Hz")

    pcm = decode_aica_adpcm(data)

    output = args.output
    if not output:
        output = os.path.splitext(args.file)[0] + '.wav'

    write_wav(output, pcm, sample_rate=rate)
    print(f"  Guardado: {output}")

# ---------------------------------------------------------------------------
# Comando: osb-info
# ---------------------------------------------------------------------------
def cmd_osb_info(args):
    """Mostrar información de un archivo OSB (SOSB)."""
    with open(args.file, 'rb') as f:
        data = f.read()

    sosb = parse_sosb(data)
    name = os.path.basename(args.file)

    print(f"=== {name} (SOSB Sound Bank) ===")
    print(f"  Versión: {sosb['version']}")
    print(f"  Tamaño datos: {sosb['data_size']} bytes ({sosb['data_size'] // 1024} KB)")
    print(f"  Programas: {sosb['n_programs']}")

    for prog in sosb['programs']:
        if not prog['valid']:
            print(f"  [{prog['index']:3d}] INVÁLIDO (magic: {prog['magic']})")
            continue

        duration = prog['n_samples'] / args.rate if prog['n_samples'] > 0 else 0
        print(f"  [{prog['index']:3d}] {prog['pcm_format_name']}"
              f"  SA=0x{prog['sa']:06x}"
              f"  samples={prog['n_samples']:6d}"
              f"  ~{duration:.2f}s"
              f"  audio_sz={prog['audio_size']}")

# ---------------------------------------------------------------------------
# Comando: osb-extract
# ---------------------------------------------------------------------------
def cmd_osb_extract(args):
    """Extraer programas SOSP de un OSB a archivos WAV individuales."""
    with open(args.file, 'rb') as f:
        data = f.read()

    sosb = parse_sosb(data)
    base_name = os.path.splitext(os.path.basename(args.file))[0]
    outdir = args.output or os.path.splitext(args.file)[0] + '_wav'
    os.makedirs(outdir, exist_ok=True)

    rate = args.rate
    extracted = 0
    skipped = 0

    for prog in sosb['programs']:
        if not prog['valid'] or prog['n_samples'] == 0:
            skipped += 1
            continue

        result = extract_sosb_program(data, sosb, prog['index'], rate)
        if result is None:
            skipped += 1
            continue

        pcm, sr = result
        if len(pcm) < 4:
            skipped += 1
            continue

        wav_name = f"{base_name}_prog{prog['index']:03d}.wav"
        wav_path = os.path.join(outdir, wav_name)
        write_wav(wav_path, pcm, sample_rate=sr)
        extracted += 1

    print(f"Extraídos: {extracted} WAVs, Omitidos: {skipped}")
    print(f"Directorio: {outdir}")

# ---------------------------------------------------------------------------
# Comando: mlt-info
# ---------------------------------------------------------------------------
def cmd_mlt_info(args):
    """Mostrar información de un archivo MLT (SMLT)."""
    with open(args.file, 'rb') as f:
        data = f.read()

    mlt = parse_smlt(data)
    name = os.path.basename(args.file)

    print(f"=== {name} (SMLT Container) ===")
    print(f"  Versión: {mlt['version']}")
    print(f"  Bancos: {mlt['n_banks']}")
    print(f"  ID: {mlt['id']}")
    print(f"  Datos embebidos desde: 0x{mlt['data_start']:x}")

    for i, bank in enumerate(mlt['banks']):
        print(f"  [{i}] {bank['magic']}"
              f"  id={bank['id']}"
              f"  rom_off=0x{bank['rom_offset']:x}"
              f"  size={bank['size']} ({bank['size'] // 1024} KB)")

    # Verificar datos embebidos
    if mlt['data_start'] < len(data):
        embedded = data[mlt['data_start']:mlt['data_start']+4]
        if embedded == SOSB_MAGIC:
            sosb = parse_sosb(data, mlt['data_start'])
            print(f"\n  Banco embebido 0: SOSB v{sosb['version']}, {sosb['n_programs']} programas")

# ---------------------------------------------------------------------------
# Comando: mlt-extract
# ---------------------------------------------------------------------------
def cmd_mlt_extract(args):
    """Extraer bancos de un MLT."""
    with open(args.file, 'rb') as f:
        data = f.read()

    mlt = parse_smlt(data)
    base_name = os.path.splitext(os.path.basename(args.file))[0]
    outdir = args.output or os.path.splitext(args.file)[0] + '_banks'
    os.makedirs(outdir, exist_ok=True)

    rate = args.rate

    # Los datos de banco están embebidos secuencialmente después del header
    current_offset = mlt['data_start']
    extracted = 0

    for i, bank in enumerate(mlt['banks']):
        bank_size = bank['size']
        bank_data = data[current_offset:current_offset + bank_size]

        if len(bank_data) == 0:
            print(f"  [{i}] {bank['magic']}: sin datos (posiblemente referencia ROM)")
            continue

        bank_magic = bank_data[:4] if len(bank_data) >= 4 else b''

        if bank_magic == SOSB_MAGIC:
            # Extraer como directorio de WAVs
            bank_dir = os.path.join(outdir, f"bank{i:02d}_{bank['magic']}")
            os.makedirs(bank_dir, exist_ok=True)

            try:
                sosb = parse_sosb(bank_data, 0)
                n_extracted = 0
                for prog in sosb['programs']:
                    if not prog['valid'] or prog['n_samples'] == 0:
                        continue
                    result = extract_sosb_program(bank_data, sosb, prog['index'], rate)
                    if result is None:
                        continue
                    pcm, sr = result
                    if len(pcm) < 4:
                        continue
                    wav_name = f"prog{prog['index']:03d}.wav"
                    write_wav(os.path.join(bank_dir, wav_name), pcm, sample_rate=sr)
                    n_extracted += 1
                print(f"  [{i}] {bank['magic']}: {n_extracted} WAVs extraídos -> {bank_dir}")
            except Exception as e:
                # Si falla como SOSB, guardar como raw
                raw_path = os.path.join(outdir, f"bank{i:02d}_{bank['magic']}.bin")
                with open(raw_path, 'wb') as f:
                    f.write(bank_data)
                print(f"  [{i}] {bank['magic']}: error SOSB ({e}), guardado como raw")

        else:
            # Guardar como archivo raw
            ext = '.bin'
            if bank['magic'] == 'SPSR':
                ext = '.spsr'
            elif bank['magic'] == 'SMSB':
                ext = '.smsb'
            raw_path = os.path.join(outdir, f"bank{i:02d}_{bank['magic']}{ext}")
            with open(raw_path, 'wb') as f:
                f.write(bank_data)
            print(f"  [{i}] {bank['magic']}: {len(bank_data)} bytes -> {os.path.basename(raw_path)}")

        current_offset += bank_size
        extracted += 1

    print(f"\nBancos procesados: {extracted}/{mlt['n_banks']}")

# ---------------------------------------------------------------------------
# Comando: batch
# ---------------------------------------------------------------------------
def cmd_batch(args):
    """Convertir todos los P04/OSB de un directorio."""
    indir = args.directory
    outdir = args.output or os.path.join(indir, 'audio_converted')
    os.makedirs(outdir, exist_ok=True)
    rate = args.rate

    files = sorted(os.listdir(indir))

    # P04 files
    p04_files = [f for f in files if f.lower().endswith('.p04')]
    if p04_files:
        print(f"=== Convirtiendo {len(p04_files)} archivos P04 ===")
        for f in p04_files:
            path = os.path.join(indir, f)
            with open(path, 'rb') as fh:
                data = fh.read()
            pcm = decode_aica_adpcm(data)
            wav_path = os.path.join(outdir, os.path.splitext(f)[0] + '.wav')
            write_wav(wav_path, pcm, sample_rate=rate)
            duration = len(data) * 2 / rate
            print(f"  {f} -> {os.path.basename(wav_path)} ({duration:.1f}s)")

    # OSB files
    osb_files = [f for f in files if f.lower().endswith('.osb')]
    if osb_files:
        print(f"\n=== Extrayendo {len(osb_files)} archivos OSB ===")
        total_wavs = 0
        for f in osb_files:
            path = os.path.join(indir, f)
            with open(path, 'rb') as fh:
                data = fh.read()
            try:
                sosb = parse_sosb(data)
                base = os.path.splitext(f)[0]
                sub_dir = os.path.join(outdir, base)
                os.makedirs(sub_dir, exist_ok=True)
                n_ext = 0
                for prog in sosb['programs']:
                    if not prog['valid'] or prog['n_samples'] == 0:
                        continue
                    result = extract_sosb_program(data, sosb, prog['index'], rate)
                    if result is None:
                        continue
                    pcm, sr = result
                    if len(pcm) < 4:
                        continue
                    wav_name = f"prog{prog['index']:03d}.wav"
                    write_wav(os.path.join(sub_dir, wav_name), pcm, sample_rate=sr)
                    n_ext += 1
                print(f"  {f}: {n_ext} WAVs")
                total_wavs += n_ext
            except Exception as e:
                print(f"  {f}: ERROR - {e}")
        print(f"  Total WAVs: {total_wavs}")

    # MLT files
    mlt_files = [f for f in files if f.lower().endswith('.mlt')]
    if mlt_files:
        print(f"\n=== Extrayendo {len(mlt_files)} archivos MLT ===")
        for f in mlt_files:
            path = os.path.join(indir, f)
            with open(path, 'rb') as fh:
                data = fh.read()
            try:
                mlt = parse_smlt(data)
                mlt_dir = os.path.join(outdir, os.path.splitext(f)[0])
                # Reutilizar la lógica de mlt-extract
                args_proxy = argparse.Namespace(
                    file=path, output=mlt_dir, rate=rate)
                cmd_mlt_extract(args_proxy)
            except Exception as e:
                print(f"  {f}: ERROR - {e}")

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description='Conversor de audio AICA ADPCM y SOSB/SMLT')
    sub = parser.add_subparsers(dest='command')

    # p04-to-wav
    p_p04 = sub.add_parser('p04-to-wav', help='Convertir P04 ADPCM a WAV')
    p_p04.add_argument('file', help='Archivo P04')
    p_p04.add_argument('-r', '--rate', type=int, default=22050,
                       help='Tasa de muestreo (default: 22050)')
    p_p04.add_argument('-o', '--output', help='Archivo WAV de salida')

    # osb-info
    p_oinfo = sub.add_parser('osb-info', help='Información de OSB')
    p_oinfo.add_argument('file', help='Archivo OSB')
    p_oinfo.add_argument('-r', '--rate', type=int, default=22050,
                         help='Tasa de muestreo para estimar duración')

    # osb-extract
    p_oext = sub.add_parser('osb-extract', help='Extraer programas OSB a WAV')
    p_oext.add_argument('file', help='Archivo OSB')
    p_oext.add_argument('-r', '--rate', type=int, default=22050,
                        help='Tasa de muestreo (default: 22050)')
    p_oext.add_argument('-o', '--output', help='Directorio de salida')

    # mlt-info
    p_minfo = sub.add_parser('mlt-info', help='Información de MLT')
    p_minfo.add_argument('file', help='Archivo MLT')

    # mlt-extract
    p_mext = sub.add_parser('mlt-extract', help='Extraer bancos de MLT')
    p_mext.add_argument('file', help='Archivo MLT')
    p_mext.add_argument('-r', '--rate', type=int, default=22050,
                        help='Tasa de muestreo (default: 22050)')
    p_mext.add_argument('-o', '--output', help='Directorio de salida')

    # batch
    p_batch = sub.add_parser('batch', help='Convertir todos los P04/OSB/MLT de un directorio')
    p_batch.add_argument('directory', help='Directorio con archivos de audio')
    p_batch.add_argument('-r', '--rate', type=int, default=22050,
                         help='Tasa de muestreo (default: 22050)')
    p_batch.add_argument('-o', '--output', help='Directorio de salida')

    args = parser.parse_args()
    if args.command is None:
        parser.print_help()
        return

    cmds = {
        'p04-to-wav': cmd_p04_to_wav,
        'osb-info': cmd_osb_info,
        'osb-extract': cmd_osb_extract,
        'mlt-info': cmd_mlt_info,
        'mlt-extract': cmd_mlt_extract,
        'batch': cmd_batch,
    }
    cmds[args.command](args)

if __name__ == '__main__':
    main()
