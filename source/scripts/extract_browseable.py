#!/usr/bin/env python3
"""Extrae el corpus de KOF XI a formatos cómodos para inspección humana.

La salida es regenerable y está pensada para ``artifacts/kofxi_browse``:
LZ/DMX quedan decodificados, PVR se convierte a PNG, MAZ obtiene hojas de
contacto aproximadas y ADX se convierte a MP3 mediante ffmpeg. Los formatos
que aún no tienen interpretación segura se conservan como binarios y quedan
registrados en ``manifest.tsv``.
"""

from __future__ import annotations

import argparse
import json
import re
import struct
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from kofxi_formats import (  # noqa: E402
    classify, decode_dmx_entry, find_pvr_blocks, parse_dmx, parse_dmo_directory,
    parse_maz, pvr_index_plane,
)
from lz_tool import decompress_lzss  # noqa: E402
from pvr_tool import convert_pvr, parse_pvrt_header, parse_pvpl  # noqa: E402


def safe_name(path: Path | str) -> str:
    name = path.name if isinstance(path, Path) else path
    return name.replace("/", "_")


def write(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def render_maz(data: bytes, output: Path, jigsaw: bool = False,
               pixel_mode: str | None = None) -> dict:
    """Genera una hoja de contacto MAZ usando el layout PVR twiddled.

    Los bancos gráficos observados tienen dos bytes por texel (ARGB1555 o
    ARGB4444), aunque su ratio payload/pixel sea entero; tratarlos como 8bpp
    producía las franjas verticales de los previews antiguos. El campo 0x18
    del header distingue ambas variantes. Las fuentes grandes son la excepción
    4bpp conocida.
    """
    from PIL import Image, ImageChops, ImageDraw, ImageStat
    from pvr_tool import _get_twiddle_table

    info = parse_maz(data)
    payload = data[info.data_offset:]
    pixels = info.width * info.height
    ratio = len(payload) / pixels if pixels else 0
    # ratio es bytes por texel acumulados a través de todos los frames.
    # Un ratio par equivale a ratio/2 frames de 16bpp; el modo de color se
    # resuelve desde el header más abajo.
    # Las fuentes son la excepción conocida: ratio 0.5 = un frame 4bpp.
    if ratio == 0.5:
        frame_size, count, mode = pixels // 2, 1, "4bpp"
    elif ratio >= 2 and ratio.is_integer() and int(ratio) % 2 == 0:
        frame_size, count = pixels * 2, int(ratio) // 2
        if pixel_mode is None:
            # En MAZ el campo 0x18 del header conserva la variante de texel:
            # 0 = ARGB1555 y 2 = ARGB4444. El payload ocupa dos bytes por
            # texel en ambos casos, así que el ratio por sí solo no basta.
            texel_format = struct.unpack_from("<I", data, 0x18)[0]
            pixel_mode = "ARGB4444-twiddled" if texel_format == 2 else "ARGB1555-twiddled"
        mode = pixel_mode
    elif ratio >= 1 and ratio.is_integer():
        # Fallback conservador para bancos que no encajen con la plantilla
        # ARGB1555; se conserva para no perder previews experimentales.
        frame_size, count, mode = pixels, int(ratio), "8bpp-twiddled"
    else:
        return {"status": "raw-only", "reason": f"payload ratio {ratio:g}"}
    tw_x = _get_twiddle_table(info.width)
    tw_y = _get_twiddle_table(info.height)

    def twiddle_index(x: int, y: int) -> int:
        if info.width == info.height:
            return tw_y[y] | (tw_x[x] << 1)
        min_dim = min(info.width, info.height)
        if info.width < info.height:
            return tw_y[y % min_dim] | (tw_x[x] << 1) + (y // min_dim) * min_dim * min_dim
        return (tw_y[y] << 1) | tw_x[x % min_dim] + (x // min_dim) * min_dim * min_dim

    frames = []
    for frame_index in range(count):
        chunk = payload[frame_index * frame_size:(frame_index + 1) * frame_size]
        image = Image.new("RGBA", (info.width, info.height))
        out = image.load()
        if mode in ("ARGB1555-twiddled", "ARGB4444-twiddled"):
            for y in range(info.height):
                for x in range(info.width):
                    offset = twiddle_index(x, y) * 2
                    value = struct.unpack_from("<H", chunk, offset)[0]
                    if mode == "ARGB4444-twiddled":
                        alpha = ((value >> 12) & 15) * 17
                        red = ((value >> 8) & 15) * 17
                        green = ((value >> 4) & 15) * 17
                        blue = (value & 15) * 17
                    else:
                        alpha = 255 if value & 0x8000 else 0
                        red = ((value >> 10) & 31) * 255 // 31
                        green = ((value >> 5) & 31) * 255 // 31
                        blue = (value & 31) * 255 // 31
                    out[x, y] = (red, green, blue, alpha)
        elif mode == "8bpp-twiddled":
            for y in range(info.height):
                for x in range(info.width):
                    v = chunk[twiddle_index(x, y)]
                    out[x, y] = (v, v, v, 255)
        elif mode == "4bpp":
            for y in range(info.height):
                for x in range(info.width):
                    pixel_index = twiddle_index(x, y)
                    value = chunk[pixel_index // 2]
                    value = (value >> (4 if pixel_index % 2 == 0 else 0)) & 0x0f
                    value *= 17
                    out[x, y] = (value, value, value, 255)
        frames.append(image)
    def edge_cost(left: Image.Image, right: Image.Image, vertical: bool) -> float:
        if vertical:
            a = left.crop((0, info.height - 1, info.width, info.height))
            b = right.crop((0, 0, info.width, 1))
        else:
            a = left.crop((info.width - 1, 0, info.width, info.height))
            b = right.crop((0, 0, 1, info.height))
        return sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 4.0

    def choose_jigsaw_grid() -> tuple[int, int, float, float]:
        candidates = [(cols, count // cols) for cols in range(1, count + 1)
                      if count % cols == 0]
        non_degenerate = [pair for pair in candidates if pair[0] > 1 and pair[1] > 1]
        if non_degenerate:
            candidates = non_degenerate
        scored = []
        for cols, rows in candidates:
            total = 0.0
            seams = 0
            for y in range(rows):
                for x in range(cols):
                    index = y * cols + x
                    if x + 1 < cols:
                        total += edge_cost(frames[index], frames[index + 1], False)
                        seams += 1
                    if y + 1 < rows:
                        total += edge_cost(frames[index], frames[index + cols], True)
                        seams += 1
            scored.append((total / max(1, seams), -min(cols, rows), cols, rows))
        best = min(scored)
        second = sorted(scored)[1] if len(scored) > 1 else best
        return best[2], best[3], best[0], second[0]

    sheet_cols = min(8, max(1, count))
    sheet_rows = (count + sheet_cols - 1) // sheet_cols
    candidate = choose_jigsaw_grid() if count >= 4 else None
    if jigsaw and candidate is not None:
        cols, rows = candidate[0], candidate[1]
    else:
        cols, rows = sheet_cols, sheet_rows
    sheet = Image.new("RGBA", (sheet_cols * info.width, sheet_rows * info.height), (48, 48, 48, 255))
    atlas = Image.new("RGBA", (cols * info.width, rows * info.height), (48, 48, 48, 255))
    draw = ImageDraw.Draw(sheet)
    for index, image in enumerate(frames):
        sx = (index % sheet_cols) * info.width
        sy = (index // sheet_cols) * info.height
        sheet.alpha_composite(image, (sx, sy))
        ax = (index % cols) * info.width
        ay = (index // cols) * info.height
        atlas.alpha_composite(image, (ax, ay))
        draw.text((sx + 2, sy + 2), str(index), fill=(255, 0, 0, 255))
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output)
    suffix = "_jigsaw" if jigsaw else "_atlas"
    atlas_path = output.with_name(output.stem.replace("_sheet", suffix) + ".png")
    atlas.save(atlas_path)
    detected_jigsaw_path = None
    if not jigsaw and candidate is not None:
        # A real tiled image produces a strong seam-score gap. This avoids
        # labelling ordinary animation banks as a puzzle merely because a
        # factorization exists.
        _, _, best_score, second_score = candidate
        if best_score < 800 and best_score < second_score * 0.60:
            detected_jigsaw_path = output.with_name(
                output.stem.replace("_sheet", "_jigsaw") + ".png")
            jigsaw_image = Image.new("RGBA",
                                     (candidate[0] * info.width, candidate[1] * info.height),
                                     (48, 48, 48, 255))
            for index, image in enumerate(frames):
                jigsaw_image.alpha_composite(
                    image, ((index % candidate[0]) * info.width,
                            (index // candidate[0]) * info.height))
            jigsaw_image.save(detected_jigsaw_path)
    animation_path = None
    # A GIF is convenient for animated MAZ banks and remains manageable for
    # the small 64/128px resources. The atlas is still emitted for banks that
    # are really tile collections rather than animations.
    if not jigsaw and count > 1 and info.width <= 256 and info.height <= 256 and count <= 128:
        animation_path = output.with_name(output.stem.replace("_sheet", "_anim") + ".gif")
        gif_frames = [frame.convert("P", palette=Image.Palette.ADAPTIVE, colors=256)
                      for frame in frames]
        gif_frames[0].save(animation_path, save_all=True,
                           append_images=gif_frames[1:], duration=100, loop=0,
                           disposal=2, optimize=False)
    if detected_jigsaw_path is not None and animation_path is not None:
        # A detected puzzle is not an animation. Remove a stale derived GIF
        # from an earlier extraction so the browse directory is unambiguous.
        animation_path.unlink(missing_ok=True)
        animation_path = None
    if jigsaw:
        # DMX pieces are always composed as a still jigsaw, not as frames.
        stale_animation = output.with_name(output.stem.replace("_sheet", "_anim") + ".gif")
        stale_animation.unlink(missing_ok=True)
    result = {"status": "png", "frames": count, "ratio": ratio,
              "dimensions": [info.width, info.height], "mode": mode,
              "swizzle": "morton-z", "atlas_file": atlas_path.name,
              "layout": [cols, rows]}
    if animation_path is not None:
        result["animation_file"] = animation_path.name
    if detected_jigsaw_path is not None:
        result["jigsaw_file"] = detected_jigsaw_path.name
        result["jigsaw_layout"] = [candidate[0], candidate[1]]
    return result


def find_palette(source: Path, root: Path) -> bytes | None:
    # Player Select guarda sus 40 paletas ARGB1555 en un PAL crudo compartido:
    # 0580_FACE.PAL = 40 * 256 * 2 bytes. El sufijo hexadecimal de ps_c_NN
    # selecciona directamente el banco de color NN.
    ps_match = re.search(r"(?:^|\d+_)ps_c_([0-9a-f]+)$", source.stem, re.IGNORECASE)
    if ps_match:
        face = next((p for p in root.iterdir() if p.name.lower() == "0580_face.pal"), None)
        if face is not None:
            bank = int(ps_match.group(1), 16)
            raw = face.read_bytes()
            start = bank * 256 * 2
            end = start + 256 * 2
            if end <= len(raw):
                # Encabezado PVPL sintético para reutilizar el decoder común.
                return (b"PVPL" + struct.pack("<IHH", 0x208, 0, 0)
                        + b"\0\0\0\0" + raw[start:end])
    candidates = sorted(root.glob("*.pvp")) + sorted(root.glob("*.PVP"))
    # Los PVP suelen llevar el índice inmediatamente siguiente al LZ, por lo
    # que comparamos el nombre sin el prefijo numérico del filesystem.
    stem = re.sub(r"^\d+_", "", source.stem).lower()
    best = None
    best_score = 0
    for path in candidates:
        other = re.sub(r"^\d+_", "", path.stem).lower()
        score = 1000 if stem == other else 0
        if stem in other or other in stem:
            score += min(len(stem), len(other))
        left = stem.split("_")
        right = other.split("_")
        common = 0
        for a, b in zip(left, right):
            if a != b:
                break
            common += 1
        score += common * 100
        if score > best_score:
            best, best_score = path, score
    return best.read_bytes() if best is not None and best_score >= 100 else None


def render_pvr(data: bytes, output: Path, source: Path, root: Path) -> list[dict]:
    blocks = find_pvr_blocks(data)
    results = []
    embedded_palette = data.find(b"PVPL")
    palette = data[embedded_palette:] if embedded_palette >= 0 else find_palette(source, root)
    for index, block in enumerate(blocks):
        block_data = data[block.offset:block.end]
        try:
            hdr = parse_pvrt_header(block_data, block.pvrt_offset - block.offset)
            indexed_fallback = bool(hdr and hdr["data_fmt"] in (5, 6, 7, 8) and palette is None)
            if indexed_fallback:
                # Permite inspeccionar la geometría sin inventar colores.
                ncolors = 16 if hdr["data_fmt"] in (5, 6) else 256
                colors = bytes(sum(([i * 255 // max(1, ncolors - 1)] * 3 + [255]
                                    for i in range(ncolors)), []))
                palette_for_decode = (b"PVPL" + struct.pack("<IHH", 8 + len(colors), 0, 0)
                                      + b"\0\0\0\0" + colors)
            else:
                palette_for_decode = palette
            pvp = palette_for_decode if hdr and hdr["data_fmt"] in (5, 6, 7, 8) else None
            image, _ = convert_pvr(block_data, pvp, block.pvrt_offset - block.offset)
            name = source.stem + (f"_block{index:02d}" if len(blocks) > 1 else "") + ".png"
            image.save(output / name)
            result = {"status": "png-indexed" if indexed_fallback else "png", "block": index,
                      "dimensions": [block.width, block.height], "file": name}
            if indexed_fallback and block.data_type == 0x07:
                # El PNG escala de grises sólo muestra la geometría. Conservamos
                # además el plano de índices lineal, que sí es editable aunque
                # la paleta real viva en RAM del juego.
                index_dir = output.parent / "indices"
                index_dir.mkdir(parents=True, exist_ok=True)
                index_name = source.stem + (f"_block{index:02d}" if len(blocks) > 1 else "") + ".bin"
                index_path = index_dir / index_name
                index_path.write_bytes(pvr_index_plane(data, index))
                result["indexes"] = str(index_path.relative_to(output.parent))
            results.append(result)
        except Exception as exc:
            results.append({"status": "error", "block": index, "error": str(exc)})
    return results


def run_ffmpeg(source: Path, output: Path) -> tuple[str, str]:
    output.parent.mkdir(parents=True, exist_ok=True)
    command = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
               "-i", str(source), "-codec:a", "libmp3lame", "-q:a", "3", str(output)]
    proc = subprocess.run(command, capture_output=True, text=True)
    if proc.returncode == 0:
        return "mp3", ""
    # Alguns ADX têm o último bloco truncado. ffmpeg ainda consegue recuperar
    # quase todo o áudio; conservar essa saída é mais útil que descartá-la.
    retry = command[:1] + ["-err_detect", "ignore_err"] + command[1:]
    proc_retry = subprocess.run(retry, capture_output=True, text=True)
    if proc_retry.returncode == 0 or output.exists() and output.stat().st_size:
        return "mp3-partial", proc.stderr.strip()[-500:]
    return "error", proc.stderr.strip()[-500:]


def extract_dmx(path: Path, output: Path, entry: dict) -> None:
    """Extrae DMX y variantes ``.dm`` que tienen la misma tabla de slices."""
    dmx_dir = output / "dmx" / path.stem
    dmx_data = path.read_bytes()
    entries = parse_dmx(dmx_data)
    dmx_lines = [f"# {path.name}\n", "index\tid\toffset\tpacked\tdecoded\tMAZ name\tformat\n"]
    for index in range(len(entries)):
        stream = dmx_data[entries[index].offset:entries[index].offset + entries[index].packed_size]
        unpacked = decode_dmx_entry(dmx_data, index)
        try:
            maz = parse_maz(unpacked)
            label = safe_name(maz.name) or f"id{entries[index].ident:08x}"
            fmt = f"0x{maz.pixel_format:x}"
        except ValueError:
            label, fmt = f"id{entries[index].ident:08x}", "-"
        stem = f"{index:03d}_{label}"
        write(dmx_dir / f"{stem}.lz", stream)
        write(dmx_dir / f"{stem}.dec", unpacked)
        entry["outputs"].extend(str((dmx_dir / f"{stem}{ext}").relative_to(output))
                             for ext in (".lz", ".dec"))
        dmx_lines.append(f"{index}\t{entries[index].ident}\t0x{entries[index].offset:x}\t"
                         f"{entries[index].packed_size}\t{len(unpacked)}\t{label}\t{fmt}\n")
        if unpacked.startswith(b"maz"):
            # No todos los slices DMX son rompecabezas: algunos son bancos de
            # animación o atlas. Reutilizar la detección de MAZ evita forzar
            # una interpretación incorrecta sobre todo el contenedor.
            # El header MAZ selecciona ARGB1555 o ARGB4444 por banco.
            result = render_maz(unpacked, dmx_dir / f"{stem}_sheet.png")
            if result.get("status") == "png":
                entry["outputs"].append(str((dmx_dir / f"{stem}_sheet.png").relative_to(output)))
                for key in ("atlas_file", "animation_file", "jigsaw_file"):
                    if result.get(key):
                        entry["outputs"].append(str((dmx_dir / result[key]).relative_to(output)))
                # La ejecución anterior podía haber generado un jigsaw
                # forzado. Si la clasificación actual no lo confirma, quita
                # sólo ese derivado para no dejar vistas contradictorias.
                if not result.get("jigsaw_file"):
                    (dmx_dir / f"{stem}_jigsaw.png").unlink(missing_ok=True)
    (dmx_dir / "README.md").write_text(
        f"# {path.name}\n\n"
        "Cada fila es un stream LZSS independiente dentro del contenedor. "
        "El `.dec` es el MAZ descomprimido y el `.lz` conserva el slice "
        "comprimido exacto. `*_sheet.png` conserva las piezas numeradas; "
        "`*_jigsaw.png` las recompone por continuidad de bordes cuando el banco "
        "parece un rompecabezas; en caso contrario se conservan atlas y/o GIF.\n\n"
        + "".join(dmx_lines))
    report = output / "reports" / f"{path.name}.txt"
    report.write_text("".join(dmx_lines))
    entry["outputs"].append(str((dmx_dir / "README.md").relative_to(output)))
    entry["outputs"].append(str(report.relative_to(output)))
    entry["kind"] = "DMX"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, nargs="?", default=Path("fs_extracted"))
    parser.add_argument("-o", "--output", type=Path, default=Path("artifacts/kofxi_browse"))
    parser.add_argument("--no-audio", action="store_true")
    parser.add_argument("--no-original-links", action="store_true")
    parser.add_argument("--skip-existing", action="store_true",
                        help="no vuelve a convertir salidas que ya existen")
    args = parser.parse_args()
    source = args.source.resolve()
    output = args.output.resolve()
    if not source.is_dir():
        parser.error(f"no existe el directorio fuente: {source}")
    output.mkdir(parents=True, exist_ok=True)
    for name in ("decoded", "images", "indices", "maz", "audio_mp3", "dmx", "originals", "reports"):
        (output / name).mkdir(exist_ok=True)
    manifest = []
    files = sorted(p for p in source.iterdir() if p.is_file())

    for path in files:
        entry = {"source": path.name, "size": path.stat().st_size, "outputs": []}
        suffix = path.suffix.lower()
        try:
            if suffix == ".lz":
                decoded = decompress_lzss(path.read_bytes())
                dec_path = output / "decoded" / (path.name + ".dec")
                write(dec_path, decoded)
                kind = classify(decoded)
                entry.update(kind=kind, decoded_size=len(decoded))
                entry["outputs"].append(str(dec_path.relative_to(output)))
                if kind == "MAZ":
                    png = output / "maz" / (path.stem + "_sheet.png")
                    result = render_maz(decoded, png)
                    entry["maz_preview"] = result
                    if result.get("status") == "png":
                        entry["outputs"].append(str(png.relative_to(output)))
                        for key in ("atlas_file", "animation_file", "jigsaw_file"):
                            if result.get(key):
                                entry["outputs"].append(str(
                                    (png.parent / result[key]).relative_to(output)))
                elif find_pvr_blocks(decoded):
                    result = render_pvr(decoded, output / "images", path, source)
                    entry["pvr_previews"] = result
                    entry["outputs"].extend(x["file"] for x in result if x.get("file"))
                    entry["outputs"].extend(x["indexes"] for x in result if x.get("indexes"))
                elif kind == "DMO directory":
                    entries = parse_dmo_directory(decoded)
                    txt = output / "reports" / (path.name + ".txt")
                    txt.write_text("\n".join(f"{i:4d} 0x{x.offset:08x} {x.name}"
                                             for i, x in enumerate(entries)) + "\n")
                    entry["outputs"].append(str(txt.relative_to(output)))
            elif suffix in (".dmx", ".dm"):
                try:
                    parse_dmx(path.read_bytes())
                except ValueError:
                    entry["kind"] = "raw"
                else:
                    extract_dmx(path, output, entry)
            elif suffix == ".adx" and not args.no_audio:
                mp3 = output / "audio_mp3" / (path.stem + ".mp3")
                if args.skip_existing and mp3.exists() and mp3.stat().st_size:
                    status, error = "mp3", ""
                else:
                    status, error = run_ffmpeg(path, mp3)
                entry["kind"] = "ADX"
                entry["audio"] = status
                if error:
                    entry["error"] = error
                else:
                    entry["outputs"].append(str(mp3.relative_to(output)))
            elif suffix in (".pvr", ".pvp"):
                # PVR/PVP que ya estaban extraídos sin compresión.
                if suffix == ".pvr":
                    entry["kind"] = "PVR"
                    result = render_pvr(path.read_bytes(), output / "images", path, source)
                    entry["pvr_previews"] = result
                    entry["outputs"].extend(x["file"] for x in result if x.get("file"))
                else:
                    entry["kind"] = "PVP palette"
                    from pvr_tool import parse_pvpl
                    from PIL import Image
                    pal = parse_pvpl(path.read_bytes())
                    image = Image.new("RGBA", (16, (len(pal["colors"]) + 15) // 16))
                    for i, color in enumerate(pal["colors"]):
                        image.putpixel((i % 16, i // 16), color)
                    dest = output / "images" / (path.stem + "_palette.png")
                    image.resize((image.width * 16, image.height * 16)).save(dest)
                    entry["outputs"].append(str(dest.relative_to(output)))
            else:
                # Algunos contenedores DMO perdieron su extensión durante la
                # extracción del filesystem. Sólo se reclasifican si la tabla
                # completa valida como DMX; el resto permanece raw.
                try:
                    parse_dmx(path.read_bytes())
                except ValueError:
                    entry["kind"] = "raw"
                else:
                    extract_dmx(path, output, entry)
        except Exception as exc:
            entry["error"] = f"{type(exc).__name__}: {exc}"
        if not args.no_original_links:
            link = output / "originals" / path.name
            if not link.exists():
                try:
                    link.symlink_to(path)
                    entry["outputs"].append(str(link.relative_to(output)))
                except OSError:
                    pass
        manifest.append(entry)
        print(f"{path.name}: {entry.get('kind', 'raw')} -> {len(entry['outputs'])} salida(s)")

    (output / "manifest.json").write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n")
    with (output / "manifest.tsv").open("w") as handle:
        handle.write("source\tkind\tsize\tdecoded_size\toutputs\terror\n")
        for item in manifest:
            handle.write("\t".join(str(item.get(k, "")) for k in
                                    ("source", "kind", "size", "decoded_size", "outputs", "error")) + "\n")
    (output / "README.md").write_text(
        "# KOF XI browseable extraction\n\n"
        "Generated from `fs_extracted` by `scripts/extract_browseable.py`.\n\n"
        "- `images/`: PVR/PVPL/ST converted to PNG.\n"
        "- `indices/`: planos lineales de índices para PVR 8bpp sin paleta conocida.\n"
        "- `maz/`: contact sheets of every MAZ bank (frames labelled by index).\n"
        "- `*_atlas.png`: MAZ atlas without labels, useful for human inspection.\n"
        "- `*_anim.gif`: MAZ banks detected as animations, in payload order.\n"
        "- `*_jigsaw.png`: MAZ/DMX banks detected as tiled still images.\n"
        "- `dmx/`: DMX streams decoded, with jigsaws assembled by edge continuity.\n"
        "- `audio_mp3/`: ADX converted to MP3 with ffmpeg.\n"
        "- `decoded/`: exact output of every top-level `.lz`.\n"
        "- `reports/`: DMO directory listings.\n"
        "- `originals/`: symlinks back to the source files.\n"
        "- `manifest.json` / `manifest.tsv`: complete inventory and conversion status.\n\n"
        "MAZ previews are visual approximations of the bank layout; the raw `.dec` "
        "files remain available for format-accurate editing.\n")
    print(f"\nSalida: {output}")
    print(f"Archivos procesados: {len(manifest)}")


if __name__ == "__main__":
    main()
