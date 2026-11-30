#!/usr/bin/env python3
"""Genera el desensamblado lineal completo del segmento de código del
ejecutable (`sh4_disasm.py`, ~1.16MB, 0x8C010000-0x8C132820) a un archivo
de texto en `disasm/` (gitignored - es contenido derivado del binario
del cart, mismo criterio que `/decrypted/` en .gitignore).

No es desensamblado "inteligente" (no separa código de literales/datos
embebidos - eso queda mezclado, ver docs/plans/plan_debugging_runtime.md
§12.14 para cómo leerlo con cuidado cerca de literal pools), pero sirve
como índice completo y grepeable de todo el segmento de programa sin
tener que volver a golpear el emulador para explorar direcciones nuevas.

Uso: python3 scripts/build_full_disasm.py
Salida: disasm/ax3201p01_full.txt (~14MB, ~595k líneas)
"""
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from sh4_disasm import _md, _DATA, CODE_FILE_OFF, CODE_SIZE, RAM_BASE_FOR_CODE  # noqa: E402

OUT_PATH = Path(__file__).resolve().parent.parent / "disasm" / "ax3201p01_full.txt"


def main():
    code = _DATA[CODE_FILE_OFF:CODE_FILE_OFF + CODE_SIZE]
    t0 = time.time()
    count = 0
    OUT_PATH.parent.mkdir(exist_ok=True)
    with open(OUT_PATH, "w") as out:
        for insn in _md.disasm(code, RAM_BASE_FOR_CODE):
            out.write(f"{insn.address:08X}: {insn.mnemonic} {insn.op_str}\n")
            count += 1
    print(f"{count} instrucciones -> {OUT_PATH} ({time.time()-t0:.1f}s)")


if __name__ == "__main__":
    main()
