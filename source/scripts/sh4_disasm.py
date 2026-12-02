#!/usr/bin/env python3
"""Desensamblador SH-4 offline contra el ejecutable ya descifrado del
cart de Atomiswave (`decrypted/ax3201p01.fmem1.dec` - descifrado por el
usuario fuera de este proyecto, no reimplementamos el cifrado acá).

Encontrado 2026-08-23 (`docs/plans/plan_debugging_runtime.md` §12.14): el
archivo tiene el header estándar Naomi/Atomiswave `SYSTEM_X_APP`
(256 bytes) seguido del segmento de programa real. La tabla de carga en
el header (offset 0x64) dice: cargar en RAM SH-4 en `0x8C010000`,
tamaño `0x122820` (~1.16MB), entry point también `0x8C010000` - así que
el payload de código empieza en el offset de archivo 0x100 (justo
después del header) y se mapea 1:1 a partir de esa dirección.

Verificado cruzando contra un volcado de RAM en vivo (`GdbClient`,
dirección conocida de `read_input @ 0x8C01BAE0`, ya usada en sesiones
anteriores para Objetivo C): los mismos 64 bytes aparecen en el archivo
en el offset `0xBBE0` - confirma `RAM = file_offset + 0x8C00FF00`
(equivalentemente `file_offset = RAM - 0x8C00FF00`), válido para
`file_offset >= 0x100`.

Uso:
    from sh4_disasm import disasm, disasm_around, read, addr_to_fileoff

    disasm(0x8C01BAE0, 64)              # imprime instrucciones
    insns = disasm(0x8C01BAE0, 64, show=False)  # devuelve lista de capstone.CsInsn
    read(0x8C01BAE0, 16)                # bytes crudos en esa direccion RAM
"""
import os
import pathlib

import capstone

# Repo-relative so the module works from any checkout; override with KOFXI_EXE_PATH.
_ROOT = pathlib.Path(__file__).resolve().parents[1]
FILE_PATH = os.environ.get("KOFXI_EXE_PATH", str(_ROOT / "decrypted/ax3201p01.fmem1.dec"))
CODE_FILE_OFF = 0x100
CODE_SIZE = 0x122820
RAM_BASE_FOR_CODE = 0x8C010000
# RAM = file_offset + FILE_TO_RAM_DELTA (válido sólo dentro del segmento de código)
FILE_TO_RAM_DELTA = RAM_BASE_FOR_CODE - CODE_FILE_OFF  # 0x8C00FF00

_md = capstone.Cs(capstone.CS_ARCH_SH, capstone.CS_MODE_SH4 | capstone.CS_MODE_LITTLE_ENDIAN)
_md.detail = False
_md.skipdata = True

with open(FILE_PATH, "rb") as _f:
    _DATA = _f.read()


def addr_to_fileoff(addr: int) -> int:
    return addr - FILE_TO_RAM_DELTA


def fileoff_to_addr(off: int) -> int:
    return off + FILE_TO_RAM_DELTA


def read(addr: int, length: int) -> bytes:
    off = addr_to_fileoff(addr)
    return _DATA[off:off + length]


def disasm(addr: int, length: int, show: bool = True):
    code = read(addr, length)
    insns = list(_md.disasm(code, addr))
    if show:
        for insn in insns:
            print(f"{insn.address:08X}: {insn.mnemonic} {insn.op_str}")
    return insns


def disasm_around(addr: int, before: int = 64, after: int = 16, show: bool = True):
    return disasm(addr - before, before + after, show=show)


if __name__ == "__main__":
    import sys
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    addr = int(sys.argv[1], 16)
    length = int(sys.argv[2], 0) if len(sys.argv) > 2 else 64
    disasm(addr, length)
