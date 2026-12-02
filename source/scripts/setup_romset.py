#!/usr/bin/env python3
"""Prepara el set de KOF XI AW desde un zip local: valida, extrae, verifica, descifra y saca el payload.

La validacion es por nombre, tamano, CRC32, SHA-1 y SHA-256 (los que trae el manifiesto de
src/kofxi_tool.py). Despues de descifrar se comprueba el SHA-256 de cada .dec y el del payload:
asi un zip o una imagen descifrada de otra version no puede colarse en el build.

No descarga nada: el zip tiene que estar ya en el disco. Pasa --zip o deja kofxi.zip en la raiz.

    python3 scripts/setup_romset.py
    python3 scripts/setup_romset.py --zip /ruta/al/set.zip --force

Cada paso es idempotente y solo escribe cuando los bytes cambian. Eso importa sobre todo para el
payload: el build de recomp usa generador Unix Makefiles (por timestamps), asi que reescribirlo con
contenido identico dispara una recompilacion completa de ~5700 ficheros sin necesidad.
"""
import argparse
import hashlib
import pathlib
import sys
import zipfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from kofxi_tool import KOFXI_PAYLOAD_SHA256, KOFXI_ROM_FILES, KofxiRom  # noqa: E402

PAYLOAD_OFF, PAYLOAD_LEN = 0x100, 0x122820
PAYLOAD_SRC = "ax3201p01.fmem1.dec"
PAYLOAD_DST = ROOT / "recomp/games/kofxi/extracted/kofxi_payload.bin"
STAMP = ".romset.stamp"


def fail(msg, code=2):
    sys.stdout.flush()  # stderr no esta bufferizado: sin esto el error sale antes que el paso
    print(f"error: {msg}", file=sys.stderr)
    raise SystemExit(code)


def write_if_changed(path, data, label):
    """Escribe solo si cambia. Conservar el mtime evita rebuilds espurios aguas abajo."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and path.stat().st_size == len(data) and path.read_bytes() == data:
        print(f"  = {label}: sin cambios")
        return False
    path.write_bytes(data)
    print(f"  + {label}: {len(data):,} B")
    return True


def check_zip(zip_path):
    """Valida el zip contra el manifiesto antes de extraer 243 MB."""
    with zipfile.ZipFile(zip_path) as z:
        entries = {pathlib.PurePath(i.filename).name: i for i in z.infolist()}
    problems = []
    for spec in KOFXI_ROM_FILES:
        got = entries.get(spec.name)
        if got is None:
            problems.append(f"{spec.name}: falta en el zip")
        elif got.file_size != spec.size:
            problems.append(f"{spec.name}: {got.file_size:,} B, esperado {spec.size:,} B")
        elif got.CRC != spec.crc32:
            problems.append(f"{spec.name}: CRC {got.CRC:#010x}, esperado {spec.crc32:#010x}")
    if not problems:
        with zipfile.ZipFile(zip_path) as z:
            for spec in KOFXI_ROM_FILES:
                data = z.read(entries[spec.name])
                if spec.sha1 and hashlib.sha1(data).hexdigest() != spec.sha1:
                    problems.append(f"{spec.name}: SHA-1 distinto del original")
                if spec.sha256 and hashlib.sha256(data).hexdigest() != spec.sha256:
                    problems.append(f"{spec.name}: SHA-256 distinto del original")
    return problems, entries


def extract(zip_path, entries, roms_dir, force):
    roms_dir.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zip_path) as z:
        for spec in KOFXI_ROM_FILES:
            dst = roms_dir / spec.name
            if not force and dst.exists() and dst.stat().st_size == spec.size:
                if zlib.crc32(dst.read_bytes()) & 0xFFFFFFFF == spec.crc32:
                    print(f"  = {spec.name}: ya extraido")
                    continue
            dst.write_bytes(z.read(entries[spec.name]))
            print(f"  + {spec.name}: {spec.size:,} B")


def stamp_value(rom):
    return "\n".join(f"{s.name}:{zlib.crc32(rom.file_data[s.name]) & 0xFFFFFFFF:08x}"
                     for s in KOFXI_ROM_FILES if s.name in rom.file_data)


def decrypt(rom, out_dir, force):
    """Descifra solo si el stamp no coincide: cada mask ROM cuesta segundos de CPU."""
    out_dir.mkdir(parents=True, exist_ok=True)
    stamp_path = out_dir / STAMP
    want = stamp_value(rom)
    have = stamp_path.read_text() if stamp_path.exists() else None
    complete = all((out_dir / (s.name + ".dec")).exists()
                   and (out_dir / (s.name + ".dec")).stat().st_size == s.size
                   for s in KOFXI_ROM_FILES)
    if not force and have == want and complete:
        print("  = los 8 .dec ya corresponden a este set (stamp coincide)")
        return
    for spec in KOFXI_ROM_FILES:
        write_if_changed(out_dir / (spec.name + ".dec"), rom.decrypt_file(spec), spec.name + ".dec")
    stamp_path.write_text(want)


def payload(dec_dir):
    src = dec_dir / PAYLOAD_SRC
    data = src.read_bytes()
    if len(data) != 0x800000:
        fail(f"{src}: tamano inesperado {len(data):#x}")
    payload = data[PAYLOAD_OFF:PAYLOAD_OFF + PAYLOAD_LEN]
    digest = hashlib.sha256(payload).hexdigest()
    if digest != KOFXI_PAYLOAD_SHA256:
        fail(f"el payload no coincide con el original ({digest[:12]}... != {KOFXI_PAYLOAD_SHA256[:12]}...)")
    write_if_changed(PAYLOAD_DST, payload, "kofxi_payload.bin")


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--zip", default=str(ROOT / "kofxi.zip"), help="zip del set (default: <repo>/kofxi.zip)")
    ap.add_argument("--roms", default=str(ROOT / "roms"), help="destino de los ficheros sueltos")
    ap.add_argument("--decrypted", default=str(ROOT / "decrypted"), help="destino de los .dec")
    ap.add_argument("--force", action="store_true", help="rehacer aunque ya este al dia")
    args = ap.parse_args()

    zip_path = pathlib.Path(args.zip)
    roms_dir, dec_dir = pathlib.Path(args.roms), pathlib.Path(args.decrypted)

    if not zip_path.is_file():
        fail(f"no existe {zip_path}\n"
             f"       Este script no descarga nada. Deja tu copia del set ahi, o pasa --zip RUTA.\n"
             f"       Debe contener los 8 ficheros sueltos: ax3201p01.fmem1 y ax3201m01.mrom1 .. ax3207m01.mrom7.")

    print(f"[1/5] validando {zip_path.name} contra el manifiesto de src/kofxi_tool.py")
    problems, entries = check_zip(zip_path)
    if problems:
        fail("el zip no coincide con el manifiesto:\n       " + "\n       ".join(problems))
    print(f"  los 8 ficheros coinciden en nombre, tamano y CRC32")

    print(f"[2/5] extrayendo a {roms_dir}")
    extract(zip_path, entries, roms_dir, args.force)

    print(f"[3/5] verificando CRC32 de lo extraido")
    rom = KofxiRom(str(roms_dir))
    if not rom.load():
        fail("no se pudieron cargar los ficheros extraidos")
    bad = [(n, a, e) for n, st, a, e in rom.verify_crc() if st != "OK"]
    if bad:
        fail("CRC32 incorrecto tras extraer:\n       " +
             "\n       ".join(f"{n}: {a:#010x} != {e:#010x}" if a else f"{n}: ausente" for n, a, e in bad))
    print("  8/8 OK")
    bad_sha = [s.name for s in KOFXI_ROM_FILES
               if s.sha256 and hashlib.sha256((roms_dir / s.name).read_bytes()).hexdigest() != s.sha256]
    if bad_sha:
        fail("SHA-256 incorrecto tras extraer: " + ", ".join(bad_sha))

    print(f"[4/5] descifrando a {dec_dir}")
    decrypt(rom, dec_dir, args.force)
    bad_dec = []
    for spec in KOFXI_ROM_FILES:
        path = dec_dir / (spec.name + ".dec")
        if not spec.decrypted_sha256:
            continue
        if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != spec.decrypted_sha256:
            bad_dec.append(spec.name + ".dec")
    if bad_dec:
        fail("el descifrado no coincide con el original:\n       " + "\n       ".join(bad_dec))
    print("  8/8 SHA-256 del descifrado OK")

    print(f"[5/5] extrayendo el payload")
    payload(dec_dir)

    print(f"\nSet listo. Siguiente paso:  make recomp-report")


if __name__ == "__main__":
    main()
