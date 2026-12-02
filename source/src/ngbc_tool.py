"""
NGBC ROM Manager

Herramienta para cargar, analizar, desencriptar y re-encriptar
los archivos ROM de NeoGeo Battle Coliseum (Atomiswave).

Layout de memoria del ROM completo (Type 2 board):

  0x00000000 - 0x007FFFFF  FMEM1 (EPR flash, 8 MB) - código del programa
  0x00800000 - 0x01FFFFFF  (mirror/gap)
  0x02000000 - 0x03FFFFFF  MROM1 (mask ROM, 32 MB) - datos
  0x04000000 - 0x05FFFFFF  MROM2 (32 MB)
  0x06000000 - 0x07FFFFFF  MROM3 (32 MB)
  0x08000000 - 0x09FFFFFF  (gap)
  0x0A000000 - 0x0BFFFFFF  MROM4 (32 MB)
  0x0C000000 - 0x0DFFFFFF  MROM5 (32 MB)
  0x0E000000 - 0x0FFFFFFF  MROM6 (32 MB)
  0x10000000 - 0x11FFFFFF  (gap)
  0x12000000 - 0x13FFFFFF  MROM7 (32 MB)

Clave: 0xa0 (de Flycast naomi_roms.cpp)
Board Type 2: misma configuración que KOF XI.
"""

import os
import sys
import struct
import zlib
from dataclasses import dataclass
from typing import Optional, List, Dict, Tuple

from aw_crypto import AWCrypto

NGBC_KEY = 0xa0
NGBC_ROM_SIZE = 0x14000000  # 320 MB espacio de direcciones total


@dataclass
class RomFileSpec:
    name: str
    offset: int       # byte offset en la imagen combinada
    size: int          # tamaño esperado en bytes
    crc32: int         # CRC32 esperado
    description: str


NGBC_ROM_FILES = [
    RomFileSpec("ax3301en_p01.fmem1", 0x00000000, 0x0800000, 0xf7e24e67, "EPR Flash - Programa"),
    RomFileSpec("ax3301m01.mrom1",    0x02000000, 0x2000000, 0xe6013de9, "MPR Mask ROM 1"),
    RomFileSpec("ax3302m01.mrom2",    0x04000000, 0x2000000, 0xf7cfef6c, "MPR Mask ROM 2"),
    RomFileSpec("ax3303m01.mrom3",    0x06000000, 0x2000000, 0x0cdf8647, "MPR Mask ROM 3"),
    RomFileSpec("ax3304m01.mrom4",    0x0a000000, 0x2000000, 0x2f031db0, "MPR Mask ROM 4"),
    RomFileSpec("ax3305m01.mrom5",    0x0c000000, 0x2000000, 0xf6668aaa, "MPR Mask ROM 5"),
    RomFileSpec("ax3306m01.mrom6",    0x0e000000, 0x2000000, 0x5cf32fbd, "MPR Mask ROM 6"),
    RomFileSpec("ax3307m01.mrom7",    0x12000000, 0x2000000, 0x26d9da53, "MPR Mask ROM 7"),
]

# Config para G1ROM filesystem (Type 2 board - idéntico a KOFXI)
NGBC_MPR_MROM_FILES = [
    "ax3301m01.mrom1.dec",
    "ax3302m01.mrom2.dec",
    "ax3303m01.mrom3.dec",
    "ax3304m01.mrom4.dec",
    "ax3305m01.mrom5.dec",
    "ax3306m01.mrom6.dec",
    "ax3307m01.mrom7.dec",
]
NGBC_MPR_MROM_SIZE = 0x2000000       # 32 MB cada uno
NGBC_HW_GAP_BOUNDARIES = [0x06000000, 0x0C000000]  # Type 2: mismos gaps que KOFXI


class NgbcRom:
    def __init__(self, directory):
        self.directory = os.path.abspath(directory)
        self.crypto = AWCrypto(NGBC_KEY)
        self.file_data: Dict[str, bytes] = {}

    def load(self):
        """Carga los archivos ROM desde el directorio."""
        loaded = 0
        for spec in NGBC_ROM_FILES:
            path = os.path.join(self.directory, spec.name)
            if not os.path.exists(path):
                print(f"  AVISO: {spec.name} no encontrado")
                continue
            with open(path, 'rb') as f:
                data = f.read()
            if len(data) != spec.size:
                print(f"  AVISO: {spec.name} tamaño incorrecto ({len(data)} bytes, esperado {spec.size})")
            self.file_data[spec.name] = data
            loaded += 1
        print(f"Cargados {loaded}/{len(NGBC_ROM_FILES)} archivos ROM")
        return loaded > 0

    def verify_crc(self):
        """Verifica CRC32 de todos los archivos cargados."""
        results = []
        for spec in NGBC_ROM_FILES:
            data = self.file_data.get(spec.name)
            if data is None:
                results.append((spec.name, "NO ENCONTRADO", None, spec.crc32))
                continue
            actual_crc = zlib.crc32(data) & 0xFFFFFFFF
            ok = actual_crc == spec.crc32
            results.append((spec.name, "OK" if ok else "FALLO", actual_crc, spec.crc32))
        return results

    def get_header(self):
        """Lee y desencripta el header Atomiswave (AtomiswaveBootID)."""
        epr_name = NGBC_ROM_FILES[0].name
        epr = self.file_data.get(epr_name)
        if epr is None:
            return None

        header_size = 112
        decrypted = self.crypto.decrypt_buffer(epr[:header_size], base_word_addr=0)

        board_name = decrypted[0:16].decode('ascii', errors='replace').rstrip('\x00')
        vendor_name = decrypted[16:48].decode('ascii', errors='replace').rstrip('\x00')
        game_title = decrypted[48:80].decode('ascii', errors='replace').rstrip('\x00')
        year = decrypted[80:84].decode('ascii', errors='replace')
        month = decrypted[84:86].decode('ascii', errors='replace')
        day = decrypted[86:88].decode('ascii', errors='replace')
        unkn0, unkn1, unkn2 = struct.unpack_from('<III', decrypted, 88)
        game_pc = struct.unpack_from('<I', decrypted, 100)[0]
        unkn3 = struct.unpack_from('<I', decrypted, 104)[0]
        test_pc = struct.unpack_from('<I', decrypted, 108)[0]

        return {
            'board_name': board_name,
            'vendor_name': vendor_name,
            'game_title': game_title,
            'year': year,
            'month': month,
            'day': day,
            'unkn0': unkn0,
            'unkn1': unkn1,
            'unkn2': unkn2,
            'game_pc': game_pc,
            'unkn3': unkn3,
            'test_pc': test_pc,
        }

    def decrypt_file(self, spec):
        """Desencripta un archivo ROM individual."""
        data = self.file_data.get(spec.name)
        if data is None:
            raise FileNotFoundError(f"{spec.name} no está cargado")

        base_word_addr = spec.offset // 2
        print(f"  Desencriptando {spec.name} ({len(data) // (1024*1024)} MB)...")

        def progress(current, total):
            pct = current * 100 // total
            print(f"\r  Desencriptando {spec.name}: {pct}%", end="", flush=True)

        result = self.crypto.decrypt_buffer(data, base_word_addr, callback=progress)
        print(f"\r  Desencriptando {spec.name}: 100% - OK")
        return result

    def encrypt_file(self, decrypted_data, spec):
        """Encripta datos de vuelta al formato ROM."""
        base_word_addr = spec.offset // 2
        print(f"  Encriptando {spec.name} ({len(decrypted_data) // (1024*1024)} MB)...")

        def progress(current, total):
            pct = current * 100 // total
            print(f"\r  Encriptando {spec.name}: {pct}%", end="", flush=True)

        result = self.crypto.encrypt_buffer(decrypted_data, base_word_addr, callback=progress)
        print(f"\r  Encriptando {spec.name}: 100% - OK")
        return result

    def decrypt_all(self, output_dir):
        """Desencripta todos los archivos ROM cargados y los guarda en output_dir."""
        os.makedirs(output_dir, exist_ok=True)
        for spec in NGBC_ROM_FILES:
            if spec.name not in self.file_data:
                print(f"  Saltando {spec.name} (no cargado)")
                continue
            decrypted = self.decrypt_file(spec)
            output_path = os.path.join(output_dir, spec.name + ".dec")
            with open(output_path, 'wb') as f:
                f.write(decrypted)
            print(f"  Guardado: {output_path}")
        print("Desencriptación completa.")

    def encrypt_all(self, input_dir, output_dir):
        """Encripta archivos desencriptados de input_dir y los guarda en output_dir."""
        os.makedirs(output_dir, exist_ok=True)
        for spec in NGBC_ROM_FILES:
            input_path = os.path.join(input_dir, spec.name + ".dec")
            if not os.path.exists(input_path):
                print(f"  Saltando {spec.name}.dec (no encontrado en {input_dir})")
                continue
            with open(input_path, 'rb') as f:
                decrypted_data = f.read()
            encrypted = self.encrypt_file(decrypted_data, spec)
            output_path = os.path.join(output_dir, spec.name)
            with open(output_path, 'wb') as f:
                f.write(encrypted)
            print(f"  Guardado: {output_path}")

            actual_crc = zlib.crc32(encrypted) & 0xFFFFFFFF
            if actual_crc == spec.crc32:
                print(f"    CRC32 verificado: OK ({actual_crc:#010x})")
            else:
                print(f"    CRC32 diferente: {actual_crc:#010x} (original: {spec.crc32:#010x})")
                print(f"    (Esto es normal si modificaste los datos)")

        print("Encriptación completa.")
