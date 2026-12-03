#!/usr/bin/env python3
"""Escribe la version de compatibilidad en red: huella de las fuentes que forman el juego.

Igual en cualquier plataforma (rutas con '/', saltos de linea normalizados) y sin datos de la ROM.
"""
import hashlib
import pathlib
import sys

SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hpp", ".inl", ".inc", ".toml", ".tsv", ".py", ".cmake",
            ".txt", ".vert", ".frag", ".comp", ".glsl"}
SKIP = {"extracted", "__pycache__", "tests", "docs", "build"}

root, out, version = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3]
files = {}
for top in ("engine", "recomp", "third_party"):
    for path in (root / top).rglob("*"):
        rel = path.relative_to(root)
        if path.is_file() and path.suffix in SUFFIXES and not SKIP.intersection(rel.parts):
            files[rel.as_posix()] = path
digest = hashlib.sha256()
for name in sorted(files):
    data = files[name].read_bytes().replace(b"\r\n", b"\n")
    digest.update(f"{name}\0{len(data)}\0".encode())
    digest.update(data)
text = f'#pragma once\n#define KOFXI_COMPAT_ID "{version}+{digest.hexdigest()[:8]}"\n'
if not out.exists() or out.read_text() != text:
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)
