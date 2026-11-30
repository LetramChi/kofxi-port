"""Utilidades compartidas por los scripts headless de Ghidra (PyGhidra).

Ghidra 12 ya no trae Jython: los scripts Python headless corren con PyGhidra.
Venv esperado (lo usa también `support/pyghidraRun`):
    ~/.config/ghidra/ghidra_12.1.2_PUBLIC/venv
Crear con:
    ~/.pyenv/versions/3.11.3/bin/python -m venv <venv>
    <venv>/bin/pip install --no-index \
        -f ~/ghidra_12.1.2_PUBLIC/Ghidra/Features/PyGhidra/pypkg/dist pyghidra

El proyecto vivo (`~/kofxi_atomis`) suele estar abierto en la GUI, que lo
bloquea. Para leerlo, `open_project_snapshot` copia el proyecto guardado a un
directorio temporal y abre la copia (lo que no esté guardado en la GUI no se ve:
guardar antes de exportar).
"""
import os
import shutil
import tempfile
from contextlib import contextmanager
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
GHIDRA_INSTALL = Path(os.environ.get("GHIDRA_INSTALL_DIR", Path.home() / "ghidra_12.1.2_PUBLIC"))
DEFAULT_PROJECT = Path.home() / "kofxi_atomis"   # <dir>/<name>.gpr + <name>.rep

# Descripción de cada target: cómo se importa desde cero. Debe coincidir con
# la tabla "Binarios" de decomp/CONVENTIONS.md.
TARGETS = {
    "bios": {
        "program": "/bios0.ic23",
        "binary": REPO / "roms" / "bios0.ic23",
        "language": "SuperH4:LE:32:default",
        "base": 0x00000000,
    },
    "kofxi": {
        "program": "/ax3201p01.fmem1.dec",
        "binary": REPO / "decrypted" / "ax3201p01.fmem1.dec",
        "language": "SuperH4:LE:32:default",
        "base": 0x8C00FF00,
    },
}


def start():
    import pyghidra
    if not pyghidra.started():
        pyghidra.start(install_dir=GHIDRA_INSTALL)
    return pyghidra


def split_project(project: Path):
    project = Path(project).expanduser()
    if project.suffix == ".gpr":
        project = project.with_suffix("")
    return project.parent, project.name


@contextmanager
def open_project_snapshot(project: Path):
    """Abre una copia de solo lectura del proyecto (evita el lock de la GUI)."""
    pyghidra = start()
    parent, name = split_project(project)
    tmp = Path(tempfile.mkdtemp(prefix="ghidra_snap_"))
    try:
        shutil.copy2(parent / f"{name}.gpr", tmp / f"{name}.gpr")
        shutil.copytree(parent / f"{name}.rep", tmp / f"{name}.rep")
        proj = pyghidra.open_project(tmp, name)
        try:
            yield proj
        finally:
            proj.close()
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


@contextmanager
def open_project_rw(project: Path, create: bool = False):
    pyghidra = start()
    parent, name = split_project(project)
    parent.mkdir(parents=True, exist_ok=True)
    if (parent / f"{name}.lock").exists():
        raise SystemExit(f"{parent / name} está bloqueado (¿abierto en la GUI?). Ciérralo o usa otro proyecto.")
    proj = pyghidra.open_project(parent, name, create=create)
    try:
        yield proj
    finally:
        proj.close()


@contextmanager
def program(proj, path: str):
    import pyghidra
    with pyghidra.program_context(proj, path) as prog:
        yield prog


def hexa(v: int) -> str:
    return f"0x{v:08X}"
