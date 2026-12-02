#!/usr/bin/env python3
"""
grc_tool.py — Desempaquetador de archivos GRC de KOF NeoWave (Atomiswave).

Los GRC (Graphics Resource Container) tienen cuatro sub-tipos:
  - Character (pXX.grc): sprites VQ con tabla de offsets
  - Portrait (pbXX.grc): textura VQ con wrapper de 8 bytes
  - PVRT directo: header PVRT + datos comprimidos (compresión INGS desconocida)
  - Raw VQ: datos VQ sin header

NOTA: Los archivos PVRT-directo contienen datos comprimidos con un algoritmo
propio del motor INGS "Manatee". El header PVRT describe el formato destino
(pix_fmt, data_fmt, dimensiones) pero los datos están comprimidos y no pueden
renderizarse directamente. La herramienta extrae los datos crudos para análisis.

Uso:
    python grc_tool.py info <archivo.grc>
    python grc_tool.py extract <archivo.grc> [-o dir_salida]
    python grc_tool.py scan <directorio>
"""

import struct
import sys
import os
import argparse

# Importar funciones de pvr_tool
try:
    from pvr_tool import (
        parse_pvrt_header, detect_grc_type, convert_pvr,
        decode_argb1555, decode_rgb565, PVRT_MAGIC, PF_NAMES, DF_NAMES
    )
except ImportError:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from pvr_tool import (
        parse_pvrt_header, detect_grc_type, convert_pvr,
        decode_argb1555, decode_rgb565, PVRT_MAGIC, PF_NAMES, DF_NAMES
    )

# ---------------------------------------------------------------------------
# Análisis de Character GRC
# ---------------------------------------------------------------------------
def analyze_character_grc(data):
    """
    Analizar un GRC de personaje y extraer sus regiones.

    Estructura:
      - Header: primer u32 = offset a datos gráficos
      - Parámetros: u32s entre offset 4 y data_offset
      - Región de índice/metadata
      - Región de datos VQ de sprites
    """
    data_offset = struct.unpack_from('<I', data, 0)[0]
    n_params = (data_offset - 4) // 4
    params = []
    for i in range(n_params):
        params.append(struct.unpack_from('<I', data, 4 + i * 4)[0])

    # La primera entrada de params suele ser el offset al inicio de datos VQ
    vq_start = params[0] if params else data_offset
    index_region = data[data_offset:vq_start]
    vq_region = data[vq_start:]

    # Intentar detectar estructura interna del índice
    # Los índices suelen ser offsets relativos a vq_start
    index_entries = []
    if len(index_region) >= 4:
        # Calcular cuántos offsets hay en la región de índice
        # El primer u16 o u32 puede indicar el número de sprites
        first_val = struct.unpack_from('<H', index_region, 0)[0]
        if first_val > 0 and first_val < 10000 and first_val * 4 <= len(index_region):
            # Posible tabla de offsets de sprites
            for i in range(first_val):
                off = struct.unpack_from('<I', index_region, 2 + i * 4)[0]
                index_entries.append(off)

    return {
        'data_offset': data_offset,
        'n_params': n_params,
        'params': params,
        'index_region_offset': data_offset,
        'index_region_size': vq_start - data_offset,
        'vq_region_offset': vq_start,
        'vq_region_size': len(data) - vq_start,
        'index_entries': index_entries,
    }

# ---------------------------------------------------------------------------
# Extracción de VQ codebook como paleta de colores
# ---------------------------------------------------------------------------
def extract_vq_codebook(data, offset=0, pixel_decoder=decode_rgb565):
    """Extraer codebook VQ (256 entries x 4 pixels x 2 bytes)."""
    codebook = []
    for i in range(256):
        entry = []
        for j in range(4):
            pixel = struct.unpack_from('<H', data, offset + i * 8 + j * 2)[0]
            entry.append(pixel_decoder(pixel))
        codebook.append(entry)
    return codebook

# ---------------------------------------------------------------------------
# Comando: info
# ---------------------------------------------------------------------------
def cmd_info(args):
    """Mostrar información detallada de un GRC."""
    with open(args.file, 'rb') as f:
        data = f.read()

    name = os.path.basename(args.file)
    size = len(data)
    grc_type, info = detect_grc_type(data)

    print(f"=== {name} ({size:,} bytes) ===")
    print(f"  Tipo: {grc_type}")

    if grc_type == 'pvrt_direct':
        print(f"  Pixel: {info['pixel_fmt_name']} (0x{info['pixel_fmt']:02x})")
        print(f"  Data: {info['data_fmt_name']} (0x{info['data_fmt']:02x})")
        print(f"  Dimensiones: {info['width']}x{info['height']}")
        print(f"  Data length declarado: {info['data_len']}")

        # Verificar si es VQ
        actual_data = size - 16
        expected_raw = info['width'] * info['height'] * 2
        if actual_data < expected_raw:
            ratio = expected_raw / actual_data
            print(f"  Datos reales: {actual_data} (ratio compresión: {ratio:.1f}x)")
            print(f"  -> Probablemente VQ comprimido")

    elif grc_type == 'portrait':
        print(f"  Wrapper: {info['wrapper_size']} bytes")
        print(f"  Descriptor: 0x{info['descriptor']:08x}")
        vq_data_size = size - 12  # 8 wrapper + 4 "PVRT"
        if vq_data_size > 2048:
            n_indices = vq_data_size - 2048
            print(f"  VQ codebook: 2048 bytes")
            print(f"  VQ indices: {n_indices} bytes")
            # Estimar dimensiones posibles
            dims = []
            for bw in [64, 128, 192, 256, 384, 512]:
                bh_blocks = n_indices // (bw // 2)
                if (bw // 2) * bh_blocks == n_indices:
                    dims.append(f"{bw}x{bh_blocks * 2}")
            if dims:
                print(f"  Dimensiones posibles: {', '.join(dims)}")

    elif grc_type == 'character':
        analysis = analyze_character_grc(data)
        print(f"  Data offset: 0x{analysis['data_offset']:x}")
        print(f"  Parámetros ({analysis['n_params']}):")
        for i, p in enumerate(analysis['params']):
            print(f"    [{i}] 0x{p:08x} ({p:,})")
        print(f"  Región índice: {analysis['index_region_size']:,} bytes"
              f" (0x{analysis['index_region_offset']:x}-0x{analysis['vq_region_offset']:x})")
        print(f"  Región VQ: {analysis['vq_region_size']:,} bytes"
              f" (0x{analysis['vq_region_offset']:x}-0x{size:x})")
        if analysis['index_entries']:
            print(f"  Entradas de índice detectadas: {len(analysis['index_entries'])}")

    elif grc_type == 'raw_vq':
        print(f"  Entropía: {info['entropy_hint']}/256 valores únicos")
        # Intentar detectar codebook VQ al inicio
        if size > 2048:
            # Verificar si los primeros 2048 bytes podrían ser un codebook
            cb_data = data[:2048]
            # Un codebook VQ tiene 256 entries de RGB565 pixels
            # Debería tener valores razonables
            unique_pixels = set()
            for i in range(0, 2048, 2):
                unique_pixels.add(struct.unpack_from('<H', cb_data, i)[0])
            print(f"  Pixels únicos en primeros 2KB: {len(unique_pixels)}")
            indices = data[2048:]
            print(f"  Datos restantes: {len(indices):,} bytes")

# ---------------------------------------------------------------------------
# Comando: extract
# ---------------------------------------------------------------------------
def cmd_extract(args):
    """Extraer secciones de un GRC."""
    with open(args.file, 'rb') as f:
        data = f.read()

    name = os.path.splitext(os.path.basename(args.file))[0]
    grc_type, info = detect_grc_type(data)
    outdir = args.output or name + '_extracted'
    os.makedirs(outdir, exist_ok=True)

    print(f"Extrayendo {name} (tipo: {grc_type})...")

    if grc_type == 'pvrt_direct':
        # Guardar como .pvr
        pvr_path = os.path.join(outdir, name + '.pvr')
        with open(pvr_path, 'wb') as f:
            f.write(data)
        print(f"  -> {pvr_path}")

        # Check if file has compressed data (smaller than expected raw size)
        expected_raw = info['width'] * info['height'] * 2
        actual_data = len(data) - 16

        if actual_data < expected_raw:
            ratio = expected_raw / actual_data
            print(f"  Datos comprimidos: {actual_data:,} bytes"
                  f" (esperado: {expected_raw:,}, ratio: {ratio:.1f}x)")
            print(f"  NOTA: Compresion INGS desconocida, datos crudos extraidos")

            # Extraer datos crudos para analisis
            raw_path = os.path.join(outdir, name + '_data.bin')
            with open(raw_path, 'wb') as f:
                f.write(data[16:])
            print(f"  -> {raw_path} ({actual_data:,} bytes)")
        else:
            # Standard PVRT — use pvr_tool directly
            try:
                img, hdr = convert_pvr(data)
                png_path = os.path.join(outdir, name + '.png')
                img.save(png_path)
                print(f"  -> {png_path} ({info['width']}x{info['height']})")
            except Exception as e:
                print(f"  (No se pudo renderizar: {e})")

    elif grc_type == 'portrait':
        # Extraer datos VQ sin wrapper
        vq_start = 12  # 8 wrapper + 4 "PVRT"
        vq_path = os.path.join(outdir, name + '_vq.bin')
        with open(vq_path, 'wb') as f:
            f.write(data[vq_start:])
        print(f"  -> {vq_path}")

        # Intentar renderizar
        n_indices = len(data) - vq_start - 2048
        # Buscar mejor dimensión
        best_dims = None
        for bw in [64, 128, 192, 256, 384, 512]:
            half_bw = bw // 2
            if half_bw > 0 and n_indices % half_bw == 0:
                bh = n_indices // half_bw
                h = bh * 2
                if 32 <= h <= 2048:
                    if best_dims is None or abs(bw - h) < abs(best_dims[0] - best_dims[1]):
                        best_dims = (bw, h)
        if best_dims:
            _try_render_vq_linear(data, vq_start, best_dims[0], best_dims[1],
                                  os.path.join(outdir, name + '.png'))

    elif grc_type == 'character':
        analysis = analyze_character_grc(data)

        # Guardar header
        hdr_path = os.path.join(outdir, name + '_header.bin')
        with open(hdr_path, 'wb') as f:
            f.write(data[:analysis['data_offset']])
        print(f"  -> {hdr_path} (header, {analysis['data_offset']} bytes)")

        # Guardar región de índice
        idx_path = os.path.join(outdir, name + '_index.bin')
        with open(idx_path, 'wb') as f:
            f.write(data[analysis['index_region_offset']:analysis['vq_region_offset']])
        print(f"  -> {idx_path} ({analysis['index_region_size']:,} bytes)")

        # Guardar región VQ completa
        vq_path = os.path.join(outdir, name + '_sprites_vq.bin')
        with open(vq_path, 'wb') as f:
            f.write(data[analysis['vq_region_offset']:])
        print(f"  -> {vq_path} ({analysis['vq_region_size']:,} bytes)")

        # Escribir metadata
        meta_path = os.path.join(outdir, name + '_info.txt')
        with open(meta_path, 'w') as f:
            f.write(f"Archivo: {os.path.basename(args.file)}\n")
            f.write(f"Tipo: character GRC\n")
            f.write(f"Tamaño: {len(data):,} bytes\n")
            f.write(f"Data offset: 0x{analysis['data_offset']:x}\n")
            for i, p in enumerate(analysis['params']):
                f.write(f"Param[{i}]: 0x{p:08x}\n")
            f.write(f"Región índice: {analysis['index_region_size']:,} bytes\n")
            f.write(f"Región VQ: {analysis['vq_region_size']:,} bytes\n")
        print(f"  -> {meta_path}")

    elif grc_type == 'raw_vq':
        # Guardar con separación codebook/indices
        if len(data) > 2048:
            cb_path = os.path.join(outdir, name + '_codebook.bin')
            with open(cb_path, 'wb') as f:
                f.write(data[:2048])
            idx_path = os.path.join(outdir, name + '_indices.bin')
            with open(idx_path, 'wb') as f:
                f.write(data[2048:])
            print(f"  -> {cb_path} (2048 bytes)")
            print(f"  -> {idx_path} ({len(data) - 2048:,} bytes)")
        else:
            raw_path = os.path.join(outdir, name + '_raw.bin')
            with open(raw_path, 'wb') as f:
                f.write(data)
            print(f"  -> {raw_path}")

    print("Extracción completada.")

# ---------------------------------------------------------------------------
# Comando: scan
# ---------------------------------------------------------------------------
def cmd_scan(args):
    """Escanear todos los GRC de un directorio."""
    indir = args.directory
    files = sorted(f for f in os.listdir(indir) if f.lower().endswith('.grc'))

    stats = {'pvrt_direct': 0, 'portrait': 0, 'character': 0, 'raw_vq': 0, 'unknown': 0}

    print(f"Escaneando {len(files)} archivos GRC en {indir}...")
    print()

    for f in files:
        path = os.path.join(indir, f)
        with open(path, 'rb') as fh:
            data = fh.read()

        grc_type, info = detect_grc_type(data)
        stats[grc_type] = stats.get(grc_type, 0) + 1
        size = len(data)

        desc = ""
        if grc_type == 'pvrt_direct':
            desc = f"{info['width']}x{info['height']} {info['pixel_fmt_name']}/{info['data_fmt_name']}"
        elif grc_type == 'portrait':
            desc = f"wrapper={info['wrapper_size']}B desc=0x{info['descriptor']:08x}"
        elif grc_type == 'character':
            desc = f"off=0x{info['data_offset']:x} params={info['n_params']}"
        elif grc_type == 'raw_vq':
            desc = f"entropy={info['entropy_hint']}/256"

        print(f"  {f:30s} {size:>10,}B  {grc_type:14s}  {desc}")

    print()
    print("Resumen:")
    for t, count in sorted(stats.items()):
        if count > 0:
            print(f"  {t}: {count}")

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(
        description='Desempaquetador de archivos GRC de KOF NeoWave')
    sub = parser.add_subparsers(dest='command')

    p_info = sub.add_parser('info', help='Información detallada de un GRC')
    p_info.add_argument('file', help='Archivo GRC')

    p_ext = sub.add_parser('extract', help='Extraer secciones de un GRC')
    p_ext.add_argument('file', help='Archivo GRC')
    p_ext.add_argument('-o', '--output', help='Directorio de salida')

    p_scan = sub.add_parser('scan', help='Escanear todos los GRC de un directorio')
    p_scan.add_argument('directory', help='Directorio con archivos GRC')

    args = parser.parse_args()
    if args.command is None:
        parser.print_help()
        return

    cmds = {'info': cmd_info, 'extract': cmd_extract, 'scan': cmd_scan}
    cmds[args.command](args)

if __name__ == '__main__':
    main()
