# Limpieza local de artifacts, 2026-11-06

## Autorización y alcance

El usuario solicita vaciar **la carpeta local `artifacts/`** por su tamaño,
y preparar después un arnés portable de replays Fightcade/Dojo para R04.
Se elimina sólo su contenido, conservando el directorio. `git ls-files artifacts`
no devuelve archivos versionados. No se borran `build/`, ROMs originales,
`decrypted/`, código, documentación ni saves fuera de `artifacts/`.

El borrado incluye material de sesiones anteriores, no sólo el piloto de este
día. Los informes históricos conservan sus resultados, pero los paths locales
enumerados abajo dejarán de estar disponibles: **no confundir un hash conservado
con conservar el archivo ni asumir que todas las capturas se pueden regenerar**.

## Inventario previo

Tamaños lógicos de archivos regulares; `du` puede informar otro uso físico.

| Directorio | Archivos regulares | Bytes |
|---|---:|---:|
| fightcade-pilot | 459 | 601265292 |
| incident-rom-mod-2026-11-05 | 3 | 9578788 |
| macos-input | 357 | 994562684 |
| macos-perf | 167 | 253303387 |
| macos-smoke | 6 | 34550 |
| macos-vk | 12 | 18742364 |
| modes-perf | 3108 | 10206575362 |
| versus | 113 | 89422263 |
| **Total** | **4225** | **12173484690** |

El inventario no detectó symlinks de archivos. El borrado verifica la ruta
canónica, rechaza una raíz symlink y comprueba de nuevo que Git no siga archivos
dentro. No sigue enlaces a directorios externos.

## Resultado

Ejecutado y verificado: **8 entradas de primer nivel, 4225 archivos regulares,
12173484690 bytes lógicos eliminados** (≈11,34 GiB). La comprobación posterior
confirma que `artifacts/` existe y está completamente vacía. No se crearon
copias ocultas del material eliminado. Los tamaños físicos/libres pueden
diferir por APFS, compresión y snapshots del sistema.

## Continuidad

La receta, quarks y hashes del piloto permanecen en
[el informe Fightcade](fightcade-replay-pilot-2026-11-06.md); se eliminan los
streams, binarios descargados, perfiles aislados, capturas y logs de ese ensayo.
No se trasladan automáticamente fuera de `artifacts/` para ocultar su consumo.
El siguiente incremento deberá versionar scripts y pruebas sintéticas, nunca
ROMs, BIOS, savestates ni replays reales, y limitar el almacenamiento por defecto.
