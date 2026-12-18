#!/usr/bin/env python3
"""Escribe la version de compatibilidad en red: huella de las fuentes que forman el juego.

Igual en cualquier plataforma (rutas con '/', saltos de linea normalizados) y sin datos de la ROM.

0.9.16: tambien KOFXI_SIM_ID, la version de simulacion de las repeticiones: la huella de solo el codigo que
decide como avanza la pelea (el traductor, la CPU y sus calculos, los dispositivos emulados, las opciones de
compilacion y los dispositivos del juego que tocan su memoria). Un cambio de menu, HUD, imagen, red o
actualizacion no la cambia, asi que las repeticiones de esas versiones se siguen viendo igual. La red sigue
usando KOFXI_COMPAT_ID entero.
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
def fingerprint(names):
    digest = hashlib.sha256()
    for name in sorted(names):
        data = files[name].read_bytes().replace(b"\r\n", b"\n")
        digest.update(f"{name}\0{len(data)}\0".encode())
        digest.update(data)
    return digest.hexdigest()[:8]


# Simulacion de la pelea. Se deja afuera lo que solo dibuja, conversa con la red o maneja archivos.
SIM_DIRS = ("engine/translator/", "engine/runtime/src/", "engine/runtime/include/", "engine/cmake/",
            "recomp/games/", "recomp/devices/")
SIM_FILES = ()  # recomp/CMakeLists.txt no: lleva la version, que cambia en cada entrega
NOT_SIM = ("recomp/devices/kofxi_combo", "recomp/devices/kofxi_framedata", "recomp/devices/kofxi_frameprof",
           "recomp/devices/kofxi_http", "recomp/devices/kofxi_update", "recomp/devices/kofxi_prepare",
           "recomp/devices/kofxi_net", "recomp/devices/kofxi_udp", "recomp/devices/kofxi_restart",
           "recomp/devices/kofxi_replay", "recomp/devices/kofxi_spectate", "recomp/devices/kofxi_watch",
           "recomp/devices/kofxi_deflate", "recomp/devices/host_sampler", "recomp/devices/kofxi_crypt",
           "recomp/devices/kofxi_crash", "recomp/devices/kofxi_portmap",
           "recomp/devices/kofxi_names", "recomp/devices/kofxi_sdk_names",
           "recomp/devices/kofxi_input_audit", "recomp/devices/kofxi_sdk")


def is_sim(name):
    if name in SIM_FILES:
        return True
    return name.startswith(SIM_DIRS) and not name.startswith(NOT_SIM)


sim = fingerprint([n for n in files if is_sim(n)])
text = (f'#pragma once\n#define KOFXI_COMPAT_ID "{version}+{fingerprint(files)}"\n'
        f'#define KOFXI_SIM_ID "{sim}"\n')
if not out.exists() or out.read_text() != text:
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)
