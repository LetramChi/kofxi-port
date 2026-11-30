#!/usr/bin/env python3
"""Extrae el payload de KOF XI AW (file+0x100, 0x122820 B) de la imagen descifrada.

Salida: recomp/games/kofxi/extracted/kofxi_payload.bin (ignorado por git).
Se carga en 0x8C010000; el entry es 0x8C010000.
"""
import hashlib, os, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "decrypted/ax3201p01.fmem1.dec"
DST = ROOT / "recomp/games/kofxi/extracted/kofxi_payload.bin"
OFF, LEN = 0x100, 0x122820
# El manifiesto se construyó sobre esta imagen. Una copia distinta (por ejemplo, el zip
# "bilinear" de la comunidad, que anula dos funciones) produce un runtime que no corresponde al
# decomp: fallar aquí es preferible a compilar otro juego en silencio.
EXPECTED = "6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657"

data = SRC.read_bytes()
if len(data) != 0x800000:
    sys.exit(f"{SRC}: tamaño inesperado {len(data):#x}")
digest = hashlib.sha256(data).hexdigest()
if digest != EXPECTED and not os.environ.get("KOFXI_ALLOW_OTHER_ROM"):
    sys.exit(f"{SRC}: SHA-256 {digest} no es la imagen original {EXPECTED}.\n"
             "El manifiesto y el decomp corresponden a la original; usa el ROM sin modificar\n"
             "(roms/kofxi_original.zip) o exporta KOFXI_ALLOW_OTHER_ROM=1 para una prueba aislada.")
DST.parent.mkdir(parents=True, exist_ok=True)
DST.write_bytes(data[OFF:OFF + LEN])
print(f"{DST}: {LEN} bytes")
