#!/usr/bin/env python3
"""Verifica que un set de KOF XI sea el original antes de usarlo.

Comprueba nombre, tamaño, CRC32, SHA-1 y SHA-256 de los 8 ficheros del zip,
y opcionalmente los `.dec` descifrados y el payload que consume el recomp.
No descarga nada y no modifica ningún archivo.

    python3 scripts/verify_rom.py --zip kofxi.zip
    python3 scripts/verify_rom.py --zip roms/kofxi_original.zip
    python3 scripts/verify_rom.py --decrypted decrypted
    python3 scripts/verify_rom.py --all --json

Sale con 0 si todo coincide, 1 si algo no coincide (incluido el zip "bilinear"
de la comunidad, que anula dos funciones) y 2 si el uso o la ruta son inválidos.
"""
import argparse
import hashlib
import json
import pathlib
import sys
import zipfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from kofxi_tool import (  # noqa: E402
    KOFXI_MODDED_FMEM1_CRC32,
    KOFXI_MODDED_FMEM1_SHA256,
    KOFXI_ORIGINAL_ZIP_SHA256,
    KOFXI_PAYLOAD_SHA256,
    KOFXI_ROM_FILES,
)

PAYLOAD_DST = ROOT / "recomp/games/kofxi/extracted/kofxi_payload.bin"


def digests(data):
    return {
        "size": len(data),
        "crc32": zlib.crc32(data) & 0xFFFFFFFF,
        "sha1": hashlib.sha1(data).hexdigest(),
        "sha256": hashlib.sha256(data).hexdigest(),
    }


def compare(spec, got):
    """Devuelve la lista de diferencias entre lo que hay y el manifiesto."""
    problems = []
    if got["size"] != spec.size:
        problems.append(f"tamaño {got['size']:,} != {spec.size:,}")
    if got["crc32"] != spec.crc32:
        problems.append(f"CRC32 {got['crc32']:08x} != {spec.crc32:08x}")
    if spec.sha1 and got["sha1"] != spec.sha1:
        problems.append(f"SHA-1 {got['sha1'][:12]}… != {spec.sha1[:12]}…")
    if spec.sha256 and got["sha256"] != spec.sha256:
        problems.append(f"SHA-256 {got['sha256'][:12]}… != {spec.sha256[:12]}…")
    return problems


def row(name, got, problems):
    return {"name": name, "status": "OK" if not problems else "FALLO",
            "got": got, "problems": problems}


def check_zip(path):
    rows = []
    with zipfile.ZipFile(path) as archive:
        entries = {pathlib.PurePath(i.filename).name: i for i in archive.infolist()}
        for spec in KOFXI_ROM_FILES:
            info = entries.get(spec.name)
            if info is None:
                rows.append(row(spec.name, None, ["no está en el zip"]))
                continue
            got = digests(archive.read(info))
            rows.append(row(spec.name, got, compare(spec, got)))
    fmem = next(r for r in rows if r["name"] == "ax3201p01.fmem1")
    is_mod = bool(fmem["got"]) and (
        fmem["got"]["sha256"] == KOFXI_MODDED_FMEM1_SHA256
        or fmem["got"]["crc32"] == KOFXI_MODDED_FMEM1_CRC32)
    return rows, is_mod


def check_decrypted(directory):
    rows = []
    for spec in KOFXI_ROM_FILES:
        path = directory / (spec.name + ".dec")
        if not path.is_file():
            rows.append(row(spec.name + ".dec", None, ["no existe"]))
            continue
        got = digests(path.read_bytes())
        problems = []
        if got["size"] != spec.size:
            problems.append(f"tamaño {got['size']:,} != {spec.size:,}")
        if spec.decrypted_sha256 and got["sha256"] != spec.decrypted_sha256:
            problems.append(
                f"SHA-256 {got['sha256'][:12]}… != {spec.decrypted_sha256[:12]}…")
        rows.append(row(spec.name + ".dec", got, problems))
    # El payload es derivado: comprobarlo si existe, no exigirlo.
    if PAYLOAD_DST.is_file():
        got = digests(PAYLOAD_DST.read_bytes())
        problems = ([] if got["sha256"] == KOFXI_PAYLOAD_SHA256 else
                    [f"SHA-256 {got['sha256'][:12]}… != {KOFXI_PAYLOAD_SHA256[:12]}…"])
        rows.append(row("kofxi_payload.bin", got, problems))
    return rows


def print_rows(title, rows, stream=sys.stdout):
    print(title, file=stream)
    print(f"  {'archivo':<22} {'tamaño':>12}  {'CRC32':>8}  {'SHA-1':<13}  {'SHA-256':<13}  estado",
          file=stream)
    for r in rows:
        got = r["got"] or {}
        crc = f"{got['crc32']:08x}" if got else "-"
        sha1 = got["sha1"][:12] + "…" if got else "-"
        sha256 = got["sha256"][:12] + "…" if got else "-"
        size = f"{got['size']:,}" if got else "-"
        print(f"  {r['name']:<22} {size:>12}  {crc:>8}  {sha1:<13}  {sha256:<13}  {r['status']}",
              file=stream)
        for problem in r["problems"]:
            print(f"      {problem}", file=stream)
    print("", file=stream)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--zip", type=pathlib.Path, help="zip del set (los 8 ficheros sueltos)")
    ap.add_argument("--decrypted", type=pathlib.Path, help="directorio con los 8 .dec")
    ap.add_argument("--all", action="store_true",
                    help="zip por defecto (kofxi.zip o roms/kofxi_original.zip) y decrypted/")
    ap.add_argument("--json", action="store_true", help="salida legible por máquina")
    args = ap.parse_args()

    if args.all:
        candidates = [ROOT / "kofxi.zip", ROOT / "roms/kofxi_original.zip", ROOT / "roms/kofxi.zip"]
        args.zip = next((p for p in candidates if p.is_file()), None)
        dec = ROOT / "decrypted"
        args.decrypted = dec if dec.is_dir() else None

    if args.zip is None and args.decrypted is None:
        print("error: no hay zip que verificar. Pasa --zip RUTA o --all.", file=sys.stderr)
        return 2
    if args.zip is not None and not args.zip.is_file():
        print(f"error: no existe {args.zip}", file=sys.stderr)
        return 2
    if args.decrypted is not None and not args.decrypted.is_dir():
        print(f"error: no existe el directorio {args.decrypted}", file=sys.stderr)
        return 2

    report = {"zip": None, "decrypted": None}
    ok = True
    mod = False

    if args.zip is not None:
        try:
            rows, mod = check_zip(args.zip)
        except (OSError, zipfile.BadZipFile) as exc:
            print(f"error: {args.zip}: {exc}", file=sys.stderr)
            return 2
        zip_sha = hashlib.sha256(args.zip.read_bytes()).hexdigest()
        report["zip"] = {"path": str(args.zip), "sha256": zip_sha,
                         "reference_sha256": KOFXI_ORIGINAL_ZIP_SHA256,
                         "mod": mod, "files": rows}
        ok &= all(r["status"] == "OK" for r in rows)
        if not args.json:
            print_rows(f"Zip: {args.zip}", rows)
            if zip_sha == KOFXI_ORIGINAL_ZIP_SHA256:
                print("  zip: coincide con el zip de referencia\n")
            else:
                print("  zip: SHA-256 distinto al de referencia (puede ser un reempaquetado;"
                      " mandan los ficheros de arriba)\n")

    if args.decrypted is not None:
        rows = check_decrypted(args.decrypted)
        report["decrypted"] = {"path": str(args.decrypted), "files": rows}
        # El payload es opcional: si no está, no cuenta como fallo.
        required = [r for r in rows if r["name"] != "kofxi_payload.bin"]
        ok &= all(r["status"] == "OK" for r in required)
        if not args.json:
            print_rows(f"Descifrado: {args.decrypted}", rows)

    if args.json:
        report["ok"] = ok
        report["mod"] = mod
        print(json.dumps(report, indent=2))
    else:
        if mod:
            print("AVISO: ax3201p01.fmem1 coincide con el mod \"bilinear\" de la comunidad.")
            print("       Ese zip anula dos funciones; no es el ROM original y el decomp no")
            print("       corresponde a él. Usa el set original (ver docs/rom-checksums.md).")
        print("Set original verificado." if ok else "El set NO coincide con el original.")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
