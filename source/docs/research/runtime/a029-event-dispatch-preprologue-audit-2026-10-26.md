# R01 — auditoría de entradas pre-prólogo a `0A2060` (26-oct-2026)

Esta revisión corrige la lectura de los 49 snapshots de entrada disponibles para
`0A2060`. El hook conserva RAM y `Ctx` **antes** de ejecutar el prólogo; por ello
los bytes de sus futuros locales no son valores válidos de esos locales. La
reconstrucción sigue el emitido desde `r4/r5`, el global consultado por
`0A0A84` y las ramas/lecturas guest posteriores. No se normalizó ningún snapshot,
no se reemplazaron callees y no se generaron fixtures.

## Receta y alcance del censo

Desde la raíz del repositorio, Python 3 recorre cada `call-8c0a2060-*.json` que
tenga al lado RAM completa de 16 MiB y contexto CPU de 296 bytes. El contexto
contiene los 16 registros generales como `uint32` little-endian al inicio; RAM
guest se indexa por `address & 0x00ffffff`:

```powershell
@'
import hashlib, json, struct
from collections import Counter
from pathlib import Path

rows = {}
files = 0
entry_descriptors = Counter()
for meta in Path('artifacts/arcade-runs').rglob('call-8c0a2060-*.json'):
    try:
        d = json.loads(meta.read_text(encoding='utf-8'))
    except (OSError, ValueError):
        continue
    ram_path = meta.with_suffix('.ram')
    cpu_path = ram_path.with_suffix('.cpu.bin')
    if not ram_path.is_file() or not cpu_path.is_file():
        continue
    ram, cpu = ram_path.read_bytes(), cpu_path.read_bytes()
    if len(ram) != 0x1000000 or len(cpu) != 296:
        continue
    files += 1
    r = struct.unpack_from('<16I', cpu)
    desc, ptr = r[4], r[5]
    entry_descriptors[f'{desc:08x}'] += 1
    word = lambda a: struct.unpack_from('<I', ram, a & 0xffffff)[0]
    key = (hashlib.sha256(ram).hexdigest(), hashlib.sha256(cpu).hexdigest())
    mode = struct.unpack_from('<H', ram, 0x27cb64)[0]
    rows.setdefault(key, (int(d['frame']), desc, ptr, word(ptr+220),
                          word(ptr+1500), ram[(ptr+1436) & 0xffffff], mode))

print('valid_entries', files, 'unique_RAM', len({k[0] for k in rows}),
      'unique_Ctx', len({k[1] for k in rows}), 'unique_RAM_Ctx', len(rows))
print('entry_descriptor_counts', entry_descriptors)
print('unique_state_rows: frame, r4, r5, *(r5+220), *(r5+1500), u8(r5+1436), u16(8c27cb64)')
for (hram, hcpu), row in sorted(rows.items(), key=lambda item: (item[1][1], item[1][0])):
    frame, desc, ptr, table, tail, b1436, mode = row
    print(f'{frame} {desc:08x} {ptr:08x} {table:08x} {tail:08x} '
          f'{b1436:02x} {mode:04x} RAM={hram} CTX={hcpu}')
'@ | python -
```

Resultado: 49 entradas válidas, 21 hashes RAM distintos, 21 hashes `Ctx`
distintos y 21 parejas RAM+Ctx distintas. Descriptores de entrada: 41
`0x08000103`, dos `0x08000109`, cinco `0x0800012A` y uno `0x10000605`.
Las capturas repetidas no se cuentan como estados independientes.

## Reconstrucción y guardas

- El prólogo de `0A2060` guarda el `r4` de entrada en `SP+144`, `r5` en
  `SP+140`, inicializa `SP+124=0`, y la ruta abierta propaga `r5` a `SP+132`.
  Por tanto, `SP+24` no se lee de la RAM pre-prólogo: su valor se forma más
  adelante durante el flujo de la función/callbacks. No debe confundirse el slot
  de RAM que casualmente ocupa esa dirección antes de la llamada con el local vivo.
- `0A0A84` lee el word global `u16(0x8C27CB64)`; no clasifica tipos de `r4`.
  En los 21 estados distintos el valor es `0x0303`, que no pertenece a los
  valores aceptados por esa rutina (`2`, `3`, `4`, `0x100..0x104`). Retorna cero;
  así, `0A2060` conserva `SP+124=0` y sigue hacia la comprobación de
  `SP+132 != 0`. Los 49 `r5` capturados son punteros guest dentro de RAM.
- En los 48 estados con descriptor `0x08000103/109/12A`, el objeto apuntado por
  `r5` tiene `*(u32 *)(r5+1500)=0`. Si `SP+132` conserva el `r5` propagado por
  el prólogo/ruta abierta, esto descarta la subrama de campo no nulo en
  `0A23FE`; no decide por sí solo entre las alternativas de campo cero ni
  demuestra qué valor post-callee tiene `SP+24`. Las capturas correlacionadas de
  frames 1659/1920/2223 sí observan `0A2424/0A242E`, pero ese resultado no se
  extrapola a todos los snapshots ni a los cuatro callsites pendientes.
- El estado restante (frame 1040) tiene `r4=0x10000605`, `r5=0x8C196ED4`,
  `*(u32 *)(r5+1500)=0x44A10880`, `u8(r5+1436)=2` y `table+220=0`. No tiene
  esos bits en la palabra descriptora `r4`. Pero el local `SP+24` no es una
  copia simple de `r4`: el flujo hace un callback mediante la tabla y forma
  después sus locales a partir del descriptor/retorno. La captura de entrada
  sola no contiene ese retorno ni un snapshot post-callee; por ello no usamos
  los bits de `r4` como prueba de los gates `0A2464/0A2488`, ni afirmamos si
  llega o no a `0A23FE`/`0A24C8`.

Los campos observados de `r5` son: `+1500=0` en los 48 estados con descriptor
`08000103/109/12A`, y no nulo solo en el outlier. En los 21 pares únicos,
`table+220` es
`0x100` para los grupos `08000103/12A`, `0x205` para `08000109` y cero para
`10000605`. `+1436` vale cero excepto en dos pares `0800012A` (uno contiene
`0x18`) y el outlier (`0x02`); esos bytes no abren por sí solos la rama que
requiere primero `0x01000000`.

El censo no entrega una entrada post-callee que demuestre las guardas completas
de ninguno de los cuatro sitios pendientes `0A23FE`, `0A24C8`, `0A24EE` y
`0A24F8`. Para las 48 entradas con `+1500=0` descarta el predicado de campo no
nulo de `0A23FE` (y no equivale a excluir rutas de campo cero); para el outlier,
la interpretación de bits locales sigue indeterminada sin observar el retorno
del callback. Esto solo limita la evidencia de estas capturas; no demuestra que
las ramas sean inalcanzables ni que el replay/corpus sea exhaustivo.

## Estados representativos y hashes

| Estado | `r4` / `r5` | `r5+220` / `r5+1500` / `r5+1436` | RAM SHA-256 | Ctx SHA-256 |
|---|---|---|---|---|
| frame 1659 | `08000103` / `8c197594` | `00000100` / `00000000` / `00` | `b054d38e3d2bc586ad27e4acc138ab3fb34458841b604fb90b09265851211133` | `f322e787289d0d6e8788a00cbf3027e49286d95b69988f3609e76edd221b91c1` |
| frame 1920 | `08000109` / `8c199fe4` | `00000205` / `00000000` / `00` | `a7e3cda33c491a4f3b19513e0b84befe495728a3b3a16f27f7dfe2310c841f61` | `605dbe6cbe0762d4803e4e930b629c2ecb243b5213c1962d188fc12dc5b5c02b` |
| frame 3149 | `0800012a` / `8c197594` | `00000100` / `00000000` / `00` | `fc8bdb364955ac2cc5ba1789995a72e6d7eb9741e334a97bb6b87bd3866220a8` | `32ec85b4125db34411df1c520d049308921c22474318e64dc0766d2fbe515580` |
| frame 1040 | `10000605` / `8c196ed4` | `00000000` / `44a10880` / `02` | `c9966d22a8f71e0cb06c403e74d47f1e6e17bc838ce500f4b8119ce03e576b37` | `6a12d233183572aa0e7dceabe3cc56d3f38d422ee51162d9b3a648879abf5299` |

El estado de frame 3149 tiene capturas repetidas en el árbol; los hashes de la
tabla identifican un par concreto, no afirman que esos cuatro registros sean
todo el corpus. Los artefactos completos permanecen bajo
`artifacts/arcade-runs/` y no se agregan al repositorio.

## Revisión ampliada de fronteras locales

Se hizo una búsqueda adicional desde `artifacts/`, primero por parejas de
snapshots `call-*.json`/`.ram`/`.cpu.bin` completas (RAM de `0x1000000` bytes y
Ctx de 296 bytes), y luego por todos los `events.ndjson`. La receta de conteo,
desde la raíz del repositorio, es:

```powershell
@'
from pathlib import Path
import re

root = Path('artifacts/arcade-runs')
rx = re.compile(r'^call-([0-9a-f]{8})(?:-([0-9a-f]{8}))?-(\d+)\.json$', re.I)
counts = {}
for meta in root.rglob('call-*.json'):
    match = rx.match(meta.name)
    if not match:
        continue
    ram = meta.with_suffix('.ram')
    cpu = ram.with_suffix('.cpu.bin')
    if not (ram.is_file() and cpu.is_file()):
        continue
    if ram.stat().st_size != 0x1000000 or cpu.stat().st_size != 296:
        continue
    target, caller, _ = match.groups()
    key = (target.lower(), (caller or 'entry-only').lower())
    counts[key] = counts.get(key, 0) + 1
for key, count in sorted(counts.items()):
    print(key, count)
'@ | python -
```

El censo obtiene 349 parejas completas: 49 entradas a `0A2060`; 78 fronteras
de `0A377A` (74 con caller `0A2424` y cuatro sin caller en el nombre); 78 de
`0C6338` (74 con caller `0A242E` y cuatro sin caller en el nombre); 102 de
`0A0D00`; y 22/15/5 entradas a `0A1548`/`0A1602`/`0A16AA`. Las últimas cuatro
familias de wrappers no son evidencia de entrada a las ramas pendientes de
`0A2060`. Las capturas de callees disponibles son fronteras de entrada a esos
callees, no una captura de retorno para las alternativas no observadas.

En los 157 `events.ndjson` locales, 22 contienen llamadas a alguno de los tres
targets `0A2060`, `0A377A` o `0C6338` (22 logs bajo 21 raíces de run; varios son
replays de la misma fuente). Los registros relacionados son eventos
`guest_call`: no incluyen un estado post-retorno del callback ni una traza de
instrucciones. Ninguna llamada registrada usa `0A23FE`, `0A24C8`, `0A24EE` o
`0A24F8` como caller; las únicas fronteras observadas de `0A2060` con RAM+Ctx
en las rutas resource-table siguen siendo `0A2424→0A377A` y `0A242E→0C6338`.
Por tanto, la búsqueda no aporta el valor derivado de `SP+24` ni las guardas de
ninguna de las cuatro alternativas. Es un resultado del corpus local
inspeccionado, no prueba de inalcanzabilidad ni de exhaustividad; se mantiene
bloqueada la preparación de esos fixtures.

La siguiente receta reproduce el conteo del log por caller (los logs repetidos
se cuentan como artefactos, no como ejecuciones independientes):

```powershell
@'
from collections import Counter
from pathlib import Path
import json

root = Path('artifacts/arcade-runs')
targets = {0x8c0a2060, 0x8c0a377a, 0x8c0c6338}
pending = {0x8c0a23fe, 0x8c0a24c8, 0x8c0a24ee, 0x8c0a24f8}
logs = 0
matching_logs = set()
matching_roots = set()
calls = Counter()
for path in root.rglob('events.ndjson'):
    logs += 1
    with path.open(encoding='utf-8', errors='replace') as stream:
        for line in stream:
            try:
                row = json.loads(line)
            except ValueError:
                continue
            if row.get('kind') != 'guest_call' or row.get('target') not in targets:
                continue
            matching_logs.add(path)
            matching_roots.add(path.relative_to(root).parts[0])
            calls[(row['target'], row.get('caller'))] += 1
print('event_logs', logs, 'logs_with_target_calls', len(matching_logs),
      'run_roots_with_target_calls', len(matching_roots))
for (target, caller), count in sorted(calls.items()):
    print(f'{target:08x} <- {caller or 0:08x}: {count}')
print('pending_callers', {
    f'{caller:08x}': sum(n for (_, c), n in calls.items() if c == caller)
    for caller in sorted(pending)
})
'@ | python -
```

## Resultado y límite operativo

No se crea un fixture para las cuatro ramas, no se normalizan `r4/r5` ni objetos,
y no se altera ningún callee original. Se mantiene bloqueada la preparación de
fixtures hasta disponer de RAM+Ctx guest válida y evidencia de los locales tras
el callback que satisfaga las guardas de una ruta pendiente. Las ausencias de
estos estados no prueban inalcanzabilidad, aceptación runtime ni cierre de
R01/port global. La corrección complementa la
[auditoría de cobertura transitiva](a029-event-dispatch-coverage-audit-2026-10-25.md)
y la [búsqueda instrumentada](a029-resource-path-search-2026-10-27.md).
