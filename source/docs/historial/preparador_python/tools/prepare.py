"""Prepara el cartucho local de KOF XI y copia los guardados de Flycast en un perfil del port."""
import argparse
import hashlib
import json
import os
import sys
import tempfile
import zipfile
from contextlib import ExitStack
from pathlib import Path

from aw_crypto import AWCrypto

AQUI = Path(__file__).resolve().parent
RAIZ = AQUI.parent
CHIPS = json.loads((AQUI / 'chips.json').read_text(encoding='utf-8'))
EPR = CHIPS[0]['nombre']
BIOS_CRC = 0x719B2B0B
TAM_SRAM = 131072
TAM_MEDIA = 65536


def hash256(datos):
    return hashlib.sha256(datos).hexdigest()


def localizar(origen, raiz):
    if origen is None:
        for carpeta in (raiz / 'roms', raiz):
            if (carpeta / 'kofxi.zip').is_file() or (carpeta / EPR).is_file():
                origen = carpeta
                break
    if origen is None and os.name == 'nt':
        try:
            from tkinter import TclError, Tk, filedialog
        except ImportError as exc:
            raise ValueError('Coloca kofxi.zip en roms o indica su ruta con --roms.') from exc
        try:
            ventana = Tk()
        except TclError as exc:
            raise ValueError('Coloca kofxi.zip en roms o indica su ruta con --roms.') from exc
        ventana.withdraw()
        try:
            valor = filedialog.askopenfilename(title='Seleccionar kofxi.zip o el chip ax3201p01.fmem1',
                        filetypes=[('ROM KOF XI', '*.zip *.fmem1'), ('Todos los archivos', '*.*')])
        finally:
            ventana.destroy()
        if valor:
            origen = Path(valor)
    if origen is None:
        raise ValueError('Indica kofxi.zip o la carpeta de los ocho chips con --roms.')
    origen = Path(origen).resolve()
    if origen.name.lower() == EPR:
        origen = origen.parent
    if origen.is_dir() and (origen / 'kofxi.zip').is_file():
        origen = origen / 'kofxi.zip'
    if not (origen.is_dir() or origen.is_file() and zipfile.is_zipfile(origen)):
        raise ValueError(f'No se encontró el ZIP o la carpeta de chips en {origen}')
    return origen


def lector(origen, contexto):
    if origen.is_dir():
        def leer(nombre, tamano):
            p = origen / nombre
            if not p.is_file() or p.stat().st_size != tamano:
                raise ValueError(f'Falta {nombre} de {tamano} bytes en {origen}')
            return p.read_bytes()
        return leer
    archivo = contexto.enter_context(zipfile.ZipFile(origen))
    def leer(nombre, tamano):
        candidatos = [p for p in archivo.infolist() if Path(p.filename).name.lower() == nombre.lower()
                      and not p.is_dir() and p.file_size == tamano]
        if len(candidatos) != 1:
            raise ValueError(f'Se esperaba una copia de {nombre} de {tamano} bytes en {origen.name}')
        return archivo.read(candidatos[0])
    return leer


def bios0(ruta, carpetas):
    import zlib
    candidatos = [ruta] if ruta else [d / n for d in carpetas for n in ('bios0.ic23','awbios.zip','kofxi.zip')]
    for p in candidatos:
        if not p.is_file():
            continue
        if zipfile.is_zipfile(p):
            with zipfile.ZipFile(p) as z:
                for info in z.infolist():
                    if info.file_size == TAM_SRAM and info.CRC == BIOS_CRC:
                        return z.read(info)
        elif p.stat().st_size == TAM_SRAM:
            datos = p.read_bytes()
            if zlib.crc32(datos) == BIOS_CRC:
                return datos
    raise ValueError('Para importar .nvmem2, coloca awbios.zip o bios0.ic23 (CRC 719B2B0B) junto a los guardados o a la ROM.')


def guardados(raiz, carpeta_rom, origen, bios, archivo_rom):
    carpetas = [origen, carpeta_rom, raiz / 'roms', raiz, carpeta_rom / 'nvram']
    if carpeta_rom.name.casefold() == 'roms':
        carpetas.append(carpeta_rom.parent / 'nvram')
    carpetas.append(raiz / 'nvram')
    carpetas = list(dict.fromkeys(p for p in carpetas if p is not None))
    destino = raiz / 'saves'
    destino.mkdir(exist_ok=True)
    for sufijo, nombre, tam in (('nvmem','console.bin',TAM_SRAM), ('nvmem2','aw_bios_flash.bin',TAM_MEDIA)):
        dest = destino / nombre
        if dest.exists():
            if not dest.is_file() or dest.stat().st_size != TAM_SRAM:
                raise ValueError(f'Revisa el guardado del port {dest}. Se esperaba un archivo de 128 KiB.')
            print(f'Perfil existente: se conserva {nombre}.')
            continue
        f = next((d / ('kofxi.zip.'+sufijo) for d in carpetas if (d / ('kofxi.zip.'+sufijo)).is_file()),None)
        if f is None:
            print(f'No se encontró kofxi.zip.{sufijo}. El port puede arrancar con un perfil nuevo.')
            continue
        if f.stat().st_size != tam:
            raise ValueError(f'Tamaño inesperado en {f}. Se esperaban {tam} bytes.')
        datos = f.read_bytes()
        if sufijo == 'nvmem2':
            try:
                base = bios0(bios, carpetas)
            except ValueError:
                if bios is not None or not archivo_rom.is_file():
                    raise
                base = bios0(archivo_rom, [])
            datos = base[:TAM_MEDIA] + datos
        # Publicar la copia completa sólo si otra ejecución no ha creado el perfil entretanto.
        temporal = None
        try:
            with tempfile.NamedTemporaryFile(dir=destino, delete=False) as tmp:
                temporal = Path(tmp.name)
                tmp.write(datos)
            try:
                os.link(temporal, dest)
            except FileExistsError:
                print(f'Otra sesión ya creó {nombre}.')
            except OSError:
                # FAT/exFAT no admiten enlaces duros. En Windows rename() se niega a reemplazar.
                if os.name != 'nt':
                    raise
                try:
                    temporal.rename(dest)
                except FileExistsError:
                    print(f'Otra sesión ya creó {nombre}.')
        finally:
            if temporal:
                temporal.unlink(missing_ok=True)
        print(f'Guardado del port disponible: {nombre}.')


def verify_prepared(root):
    """Validate a prepared portable installation, even when the original ROM has been archived."""
    for chip in CHIPS:
        path = root / 'data' / (chip['nombre'] + '.dec')
        if not path.is_file() or path.stat().st_size != chip['tamano'] or hash256(path.read_bytes()) != chip['sha256_dec']:
            raise ValueError(f'Falta o difiere {path.name}. Vuelve a preparar desde tu ROM.')
    with (root / 'data' / (CHIPS[0]['nombre'] + '.dec')).open('rb') as f:
        f.seek(0x100)
        expected = f.read(0x122820)
    payload = root / 'config/extracted/kofxi_payload.bin'
    if not payload.is_file() or payload.read_bytes() != expected:
        raise ValueError('El payload preparado difiere del cartucho. Vuelve a preparar desde tu ROM.')


def preparar(origen, ubicacion_guardados=None, bios=None, raiz=RAIZ):
    origen = localizar(origen, raiz)
    if ubicacion_guardados is not None and not ubicacion_guardados.is_dir():
        raise ValueError(f'La carpeta de guardados no existe: {ubicacion_guardados}')
    if bios is not None and not bios.is_file():
        raise ValueError(f'No se encontró la BIOS indicada: {bios}')
    datos = raiz/'data'
    datos.mkdir(exist_ok=True)
    extraidos = raiz/'config'/'extracted'
    extraidos.mkdir(parents=True, exist_ok=True)
    with ExitStack() as pila:
        leer = lector(origen, pila)
        trabajo = Path(pila.enter_context(tempfile.TemporaryDirectory(dir=datos, prefix='prepare_')))
        motor = None
        cambios = []
        for i, chip in enumerate(CHIPS,1):
            n, tam = chip['nombre'], chip['tamano']
            bruto = leer(n, tam)
            if hash256(bruto) != chip['sha256']:
                raise ValueError(f'{n}: el SHA-256 difiere del set de Atomiswave de esta compilación.')
            destino = datos/(n+'.dec')
            if destino.is_file() and destino.stat().st_size == tam and hash256(destino.read_bytes()) == chip['sha256_dec']:
                dec = destino
            else:
                if motor is None:
                    motor = AWCrypto(0xD3)
                imagen = motor.decrypt_buffer(bruto,chip['offset']//2)
                if hash256(imagen) != chip['sha256_dec']:
                    raise ValueError(f'{n}: los datos preparados difieren de la referencia.')
                dec = trabajo/(n+'.dec')
                dec.write_bytes(imagen)
                cambios.append((dec,destino))
            if i == 1:
                with dec.open('rb') as epr:
                    epr.seek(0x100)
                    carga = epr.read(0x122820)
                payload = trabajo/'kofxi_payload.bin'
                payload.write_bytes(carga)
                cambios.append((payload, extraidos/payload.name))
            print(f'[{i}/8] {n} verificado.', flush=True)
        for temporal, destino in cambios:
            temporal.replace(destino)
    guardados(raiz, origen if origen.is_dir() else origen.parent, ubicacion_guardados, bios, origen)
    (datos/'prepared.flag').write_text('KOF XI Atomiswave AX3201. Ocho chips verificados.\n',encoding='utf-8')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--roms', type=Path)
    p.add_argument('--guardados', type=Path)
    p.add_argument('--bios', type=Path)
    args=p.parse_args()
    if sys.version_info < (3,11):
        sys.exit('Prepare_KOF_XI requiere Python 3.11 o posterior.')
    try:
        if args.guardados is not None and not args.guardados.is_dir():
            raise ValueError(f'La carpeta de guardados no existe: {args.guardados}')
        if args.bios is not None and not args.bios.is_file():
            raise ValueError(f'No se encontró la BIOS indicada: {args.bios}')
        from player_config import upgrade
        if (args.roms and args.roms.is_dir() and (args.roms / 'datos').is_dir()
                and (args.roms / 'config/kofxi.toml').is_file()):
            from legacy_import import run
            run(args.roms, RAIZ)
        elif args.roms is None and ((RAIZ / 'data/prepared.flag').is_file() or
                all((RAIZ / 'data' / (chip['nombre'] + '.dec')).is_file() for chip in CHIPS)):
            verify_prepared(RAIZ)
            # Preserve the original search next to a ROM for optional Flycast saves.
            rom = next((p / 'kofxi.zip' for p in (RAIZ / 'roms', RAIZ) if (p / 'kofxi.zip').is_file()),
                       RAIZ / 'roms/kofxi.zip')
            guardados(RAIZ, rom.parent, args.guardados, args.bios, rom)
            marker = RAIZ / 'data/prepared.flag'
            if not marker.exists():
                marker.write_text('KOF XI Atomiswave AX3201. Ocho chips verificados.\n', encoding='utf-8')
            print('Los ocho chips y el payload ya están preparados.')
        else:
            preparar(args.roms, args.guardados, args.bios)
        upgrade(RAIZ / 'config/kofxi.toml')
    except (ValueError, OSError, zipfile.BadZipFile) as e:
        print(f'Preparación incompleta. {e}',file=sys.stderr)
        sys.exit(1)
