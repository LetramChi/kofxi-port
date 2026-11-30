# R01 — Auditoría de cobertura transitiva de `0A2060`

Fecha: 2026-10-25; búsqueda adicional de capturas: 2026-10-26. Reevaluación
posterior a `07b1ab3`. Esta auditoría prioriza el siguiente lote; **no** recupera
callees, acepta rutas ni cierra R01.

## Fuentes e identidad

- Inventario estático corregido: `a029-dispatch-inventory-2026-10-24.json`,
  SHA-256 `b52669971cfb00f148fb2d8352046558644dfc0a118496b2ea274837bac2bbd6`.
  Registra 38 destinos directos distintos y un sitio indirecto en `0A2060`.
- Barridos dirigidos System+G2: `a029-event-dispatch-probes-2026-10-25.json`,
  SHA-256 `148ac4031d7f06e7dfcfd4fcb06dde4727154ce5629f5797dc67e87f8f874865`.
- Barridos Holly, límite 5M: `a029-event-dispatch-holly-probes-2026-10-25.json`,
  SHA-256 `6c7aa3380e9e7ac0bd8ceb7446a2c265abe3239187f54af94f6056bd86bb7d84`.
- C transcrito auditado: `uni_a029_0a2060_regs.c`, SHA-256
  `b74532ca009f0c2d2ccebc7f5c6b92ec7a518c20935ed5d50eae4ab74c950099`.
- El emitido usado por esos informes tiene SHA-256
  `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.

La receta original para repetir los perfiles y los verificadores está en
[Holly/FPU/IRQ](a029-event-dispatch-holly-fpu-2026-10-25.md) y
[sondeos de rutas](a029-event-queue-composition-2026-10-25.md). El C tiene
verificación estática del orden de 66 sitios/targets, pero las sondas de cobertura
ejecutan instrucciones originales, no el candidato C.

## Resultado del cruce

Se cruzaron los `callees` de cada descriptor en los JSON de sondas con la lista
`direct_targets` del inventario, sin tratar callees anidados como destinos directos
de un sitio ni contar los destinos tipo5 en esos 38.

| Perfil | Descriptores | Destinos directos observados | No observados | Resultado/límite relevante |
|---|---:|---:|---:|---|
| System+G2, 100k pasos | 256 | 30/38 | 8 | 51 limitados, 50 faults en `A05F688C` |
| System+Holly, 5M pasos | 256 | 31/38 | 7 | 171 retornos no-reject, 85 reject, 0 limit, 0 fault |

Los ocho destinos sin observación en System+G2 son `079A54`, `0A0648`, `0A0E28`,
`0A0E9C`, `0A377A`, `0A3806`, `0BC734` y `0C6338`. Holly añade `079A54`, pero
los otros siete permanecen no observados. Esto describe únicamente esos dominios
dirigidos; **ninguna ruta se declara inalcanzable**.

La transcripción C ubica los sitios que se deben preparar y revalidar contra el
emitido antes de escribir fixtures:

| Destino no observado | Sitios de llamada emitidos anotados en C |
|---|---|
| `079A54` | `0A2EFA`, `0A31FA` |
| `0A0648` | `0A2EE6`, `0A3174` |
| `0A0E28` | `0A32D2` |
| `0A0E9C` | `0A32E2` |
| `0A377A` | `0A2424`, `0A24EE` |
| `0A3806` | `0A2198`, `0A2264` |
| `0BC734` | `0A2E66` |
| `0C6338` | `0A23FE`, `0A242E`, `0A24C8`, `0A24F8` |

La familia `0A23FE..0A24F8` comparte las ramas de tablas de recursos y es la
prioridad de preparación: sus argumentos incluyen punteros guest y entradas de
tabla que el fixture debe construir a partir de RAM válida, no reemplazar por
callbacks sintéticos. `0C6338` ya tiene un cuerpo C aceptado en otro dominio; eso
no demuestra su comportamiento/ABI cuando lo llama `0A2060`.

### Procedencia de `SP+132` / `SP+140` y ABI del caller

El cotejo del 26-oct entre el C registrado y el emitido `kofxi.cpp` (hashes en
§ Fuentes e identidad) confirma el movimiento, no la validez del puntero: en la
entrada `0A2060`, el prólogo guarda `r4` en el local `SP+144` y `r5` en
`SP+140`; la ruta abierta copia `SP+140` a `SP+132` en `0A20C0..0A20C4`. Por
tanto, `0A2060` no fabrica el valor: el objeto/contexto guest llega en `r5` desde
el caller. Los campos `+1436`, `+1444`, `+1500` y la tabla leída desde `SP+140`
siguen necesitando memoria real válida para que las ramas de recursos sean un
fixture representativo.

En el caller `08258C`, el emitido `0x8C0825AC..0x8C0825B6` carga
`r5 = *(u32 *)(*(u32 *)(entry) + 16)` (es decir, lee `entry->owner`, luego
`u32(owner+16)`) y `r4 = *(u32 *)(entry+4)` antes de llamar a `0A2060`; PR es
`0x8C0825BA`. El contrato de cola y `study_uni_a029_08258c.cpp` confirman ese
ABI, pero los 48 casos allí son fixtures dirigidos: los owners/entradas se
construyen en el arnés, y los modos probados rechazan por gate/tipo o intervienen
el contador. No contienen una captura de un `r5` que alcance la familia de
recursos. Además, se recorrieron los 786 snapshots RAM completos: el contador
global `u8(0x8C217958)` es cero en todos, así que ninguno conserva una entrada de
cola viva para recuperar `entry`, `owner` y `r5`.

Hay otra entrada directa del emitido, en `0A11CA`: su caller carga `r5` desde
`SP+24` de su propio frame y `r4` desde el objeto local guardado en `SP+60` más
28. Tampoco hay una muestra CPU en esa frontera ni una RAM asociada a una
observación de esa llamada. No extrapolar el ABI de `08258C` a todos los callers
ni asumir que su `r5` siempre es un actor.

### Contrato de llamadas revalidado en emitido y C

La comprobación directa de `kofxi.cpp` (SHA-256 arriba) contra
`uni_a029_0a2060_regs.c` confirma los seis sitios, destinos y selectores: cuatro
llamadas al dispatcher y dos rutas alternativas al consumidor; no
se infiere el valor del selector desde el descriptor exterior:

| Sitio | Destino | `r4` selector | Datos guest que condicionan/preparan la ruta |
|---|---|---:|---|
| `0A23FE` | `0C6338` | `0x1104` | Ruta desde `0A2398`: `SP+124` es cero, `SP+132` no nulo, bit `0x08000000` en `SP+24`, y `*(u32*)(pointer@SP+132+1500)` no nulo. Modifica `pointer@SP+132+1436` y `+1444`; prepara tres palabras guest: palabra de `SP+144`, cero (word de `SP+148` extendido y desplazado 16) y `*(u32*)(pointer@SP+140+1500)`. |
| `0A2424` | `0A377A` | — | Rama alternativa `0A2408` bajo las mismas condiciones previas, cuando `*(u32*)(SP+132+1500)` es cero. Carga el puntero de tabla de `SP+140`, después `table+220` en `r4`; se conserva el callee original. |
| `0A242E` | `0C6338` | `0x1104` | Continúa tras `0A377A`, apila su `r0` y llama con tres palabras guest previas: word extendido de `SP+144`, cero (word de `SP+148` extendido y desplazado 16) y `r0` de `0A377A`. |
| `0A24C8` | `0C6338` | `0x1107` | Ruta desde `0A2488`: bit `0x08000000` de `SP+24` está ausente; si `0x01000000` está activo, el byte `*(u8*)(pointer@SP+132+1436)` debe tener bit `8`. Requiere `0x02000000` y `*(u32*)(pointer@SP+132+1500)` no nulo. Aplica máscara a `SP+144` y apila tres palabras guest: campo enmascarado, cero (word de `SP+148` extendido y desplazado 16) y `*(u32*)(pointer@SP+140+1500)`. |
| `0A24EE` | `0A377A` | — | Rama `0A24D2` cuando `*(u32*)(SP+132+1500)` es cero; carga puntero de `SP+140` y la entrada `table+220` en `r4`. |
| `0A24F8` | `0C6338` | `0x1107` | Sigue a `0A377A`; apila su retorno y llama con tres palabras guest previas: máscara de `SP+144`, cero (word de `SP+148` extendido y desplazado 16) y `r0` de `0A377A`. |

Guardas confirmadas siguiendo las ramas emitidas: cuando `SP+124` es cero, la
ruta de `0A2398` requiere `SP+132 != 0`; `0A23A4` bifurca según
`0x08000000` de `SP+24`. Con el bit activo, `*(u32*)(SP+132+1500)` elige
`0A23FE` (no cero) o `0A2424` (cero). Si ese bit está ausente, se pasa por
`0A2464`, que bifurca según `0x01000000`; si está activo, la comprobación de
`SP+132+1436` permite continuar solo cuando el bit `8` está presente.
`0A2488` requiere además `0x02000000`; `SP+132+1500` elige `0A24C8`
(no cero) o `0A24EE` (cero). En las alternativas, `0A377A` recibe en `r4` la
entrada `table+220`, con la base guest leída de `SP+140`; su retorno se apila
antes de llamar a `0C6338`. Los argumentos del dispatcher permanecen en la pila
guest real.

Se inspeccionaron el snapshot de entrada de 16 MiB y valores del actor inicial
`0x8C197594`: sus offsets `+1436`, `+1444` y `+1500` contienen cero. Esto es una
observación de memoria, no prueba que el puntero local de `SP+132`/`SP+140` en la
ruta de recursos apunte al actor. La tabla `0x8C12CA70` contiene handlers del
dispatcher de recursos (no es la tabla `table` de `0A2060`) y no constituye por sí
sola un fixture para esas rutas. No hay un estado runtime capturado aquí que
valide una reconstrucción para los cuatro sitios.

El JSON histórico registra explícitamente perfiles, conteos y callees observados.
No fue una reejecución nueva en esta revisión. En System+G2 hay 71 éxitos,
84 rechazos, 51 límites y 50 faults; el barrido Holly completo tiene 171 éxitos,
85 rechazos, cero límites/faults. Ambos carecen de observación de `0A377A` y
`0C6338`. Descriptores de tipo
`0x3xx` producen algunas ejecuciones limpias o limitadas, y `0x4xx`/`0x5xx`
conservan faults/límites, pero ninguna alcanza esos destinos; no son fixtures de
estas rutas. La exploración de captura reduce el espacio conocido, pero no
permite todavía crear un caso reproducible sin fabricar la estructura guest que
falta. No se declara cubierta ninguna de las cuatro llamadas.

Receta para repetir el barrido System+G2 (el resultado registrado se tomó del
JSON histórico citado arriba):
```powershell
& .\build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe .\artifacts\a029-082616-entry-20261025.ram --scan --system-g2 --max-steps 100000
```

### Corrección de snapshots pre-prólogo (26-oct)

La auditoría corregida de las 49 capturas RAM+Ctx de entrada confirma que el hook
las guarda antes del prólogo: los bytes en futuros slots como `SP+24` no se pueden
tratar como locales ya inicializados. `0A0A84` consulta `u16(0x8C27CB64)`, no
clasifica tipos de `r4`; en los 21 pares RAM+Ctx únicos auditados ese global vale
`0x0303` y la rutina retorna cero. La entrada conserva `SP+124=0`, y la ruta
abierta propaga `r5` a `SP+132`.

En 48 entradas con descriptores `08000103/109/12A`, el objeto señalado por `r5`
tiene `+1500=0`; si el flujo conserva ese puntero en `SP+132`, queda descartada
la subrama de campo no nulo en `0A23FE`, pero ese hecho no decide por sí solo las
ramas de campo cero ni prueba todos los locales post-callee. La única entrada
`10000605` tiene `r5+1500=0x44A10880`, pero la captura de entrada no basta para
deducir el `SP+24` derivado después del callback: no se infieren los gates
`0A2464/0A2488` a partir de bits de `r4`. Por tanto, la auditoría no aporta un
fixture que satisfaga las guardas completas de los cuatro sitios pendientes.
El conteo, hashes representativos y receta reproducible están en la
[auditoría pre-prólogo del 26-oct](a029-event-dispatch-preprologue-audit-2026-10-26.md).
Esto corrige la interpretación de slots RAM pre-prólogo, no añade cobertura ni
prueba inalcanzabilidad; los fixtures siguen bloqueados.

## Sitio indirecto tipo 5

El perfil System+G2 vio 12 valores indirectos distintos a través del sitio
`0A20EE`, incluida la ruta que llega a `0A14A0`. La prueba de cobertura verifica
que el callback recibe `r4=descriptor` y `r5=SP_entrada-156+132`, y observa
cambios de contexto en algunos casos; en el barrido histórico hay descriptores
tipo5 limitados/faulting. No se han probado todos los valores de tabla ni el
contrato/efectos transitivos de cada callback. No retirar ni reemplazar esa ruta.

## Reproducción del cruce

Desde la raíz del repositorio, con Python 3:

```powershell
@'
import json
from pathlib import Path
inv = json.loads(Path('docs/research/runtime/a029-dispatch-inventory-2026-10-24.json').read_text(encoding='utf-8'))
targets = set(next(x for x in inv['downstream_functions'] if x['address'] == '0x8c0a2060')['direct_targets'])
for path, key in [
    ('docs/research/runtime/a029-event-dispatch-probes-2026-10-25.json', 'system_g2'),
    ('docs/research/runtime/a029-event-dispatch-holly-probes-2026-10-25.json', 'system_holly_full'),
]:
    rows = json.loads(Path(path).read_text(encoding='utf-8'))[key]['probes']
    reached = {t.lower() for row in rows for t in row['callees']}
    print(key, len(targets & reached), '/', len(targets), 'missing=', sorted(targets - reached))
'@ | python -
```

## Límites y siguiente trabajo

Los descriptores y CPU son sintéticos y el gate inicial se abre por intervención;
System/Holly/G2 en reset no equivalen a capturas del dispositivo en el momento
del evento. Un destino alcanzado solo prueba ejecución del callee original en esa
ruta, no recuperación ni equivalencia de todos sus consumidores. Fallos y límites
no se filtran para mejorar cobertura. R04 aún mantiene diferencias temporales y
falta referencia SH-4/PVR independiente.

### Búsqueda adicional de capturas locales (26-oct)

Se inspeccionaron keyframes RAM/CPU y `events.ndjson` bajo `artifacts/`, no solo
la RAM de entrada citada arriba. Según `recomp/devices/versus.cpp`, los keyframes
guardan RAM completa y `sys.ctx` al borde del frame; los eventos `kind=frame`/
`kind=keyframe` tampoco son un trace por instrucción. Resultado local: 786
archivos `.ram` (todos 16 MiB), 755 `.cpu.bin` (todos 296 bytes) y 137
`events.ndjson`. En los logs hay 532161 filas en total, de las cuales 438722
tienen PC y 377456 tienen PR; 343241 tienen ambos. Las 73178 filas con PC y PR del
subconjunto de 20 logs A029 no muestran PC a menos de `0x100` de `0A2060`, `0A23FE`, `0A2424`,
`0A242E`, `0A24C8`, `0A24EE` o `0A24F8`, ni PR es uno de esos siete destinos. Los
keyframes CPU tienen ocho PCs distintos en bordes del harness/juego, ninguno en
esa región, así que no aportan SP/contexto de caller en los sitios.

Los 16 runs A029 del 25-oct tienen los mismos ocho SHA-256 RAM por número de
frame; control y candidato event-dispatch también coinciden en los ocho. Estos
replays no añaden estados RAM independientes. La ausencia de PCs objetivo no
prueba inalcanzabilidad ni descarta otras fuentes fuera del corpus inspeccionado.
Comprobación reproducible (Python 3 desde la raíz):

```powershell
@'
import hashlib, json, struct
from collections import Counter
from pathlib import Path
root=Path('artifacts')
rams=list(root.rglob('*.ram')); cpus=list(root.rglob('*.cpu.bin'))
logs=list(root.rglob('events.ndjson'))
print('ram',len(rams),Counter(p.stat().st_size for p in rams))
print('cpu',len(cpus),Counter(p.stat().st_size for p in cpus))
print('events',len(logs))
targets=(0x8c0a2060,0x8c0a23fe,0x8c0a2424,0x8c0a242e,
         0x8c0a24c8,0x8c0a24ee,0x8c0a24f8)
rows=pc_rows=pr_rows=both=a029_rows=near=a029_near=pr_hits=0
for p in logs:
    for line in p.open(encoding='utf-8'):
        d=json.loads(line)
        rows+=1
        has_pc=isinstance(d.get('pc'),int); has_pr=isinstance(d.get('pr'),int)
        pc_rows+=has_pc; pr_rows+=has_pr; both+=has_pc and has_pr
        pc=d.get('pc'); pr=d.get('pr')
        hit=has_pc and any(abs(pc-t)<=0x100 for t in targets)
        near+=hit; pr_hits+=has_pr and pr in targets
        if 'a029' in str(p).lower() and has_pc and has_pr:
            a029_rows+=1; a029_near+=hit
pcs=[]
for p in root.rglob('keyframe-*.cpu.bin'):
    b=p.read_bytes()
    if len(b)==296: pcs.append(struct.unpack_from('<I',b,96)[0])
print('event_rows',rows,'pc_rows',pc_rows,'pr_rows',pr_rows,'both',both,
      'near_pc',near,'target_pr',pr_hits,'a029_pc_rows',a029_rows,
      'a029_near_pc',a029_near)
print('cpu_keyframes',len(pcs),'unique_pc',len(set(pcs)),
      'near_target_pc',sum(any(abs(pc-t)<=0x100 for t in targets) for pc in pcs))
hashes={}
for p in root.joinpath('arcade-runs').glob('a029-*20261025*'):
    if not p.is_dir(): continue
    for f in p.glob('keyframe-*.ram'):
        hashes.setdefault(f.name,set()).add(hashlib.sha256(f.read_bytes()).hexdigest())
print('a029_runs',len(list(root.joinpath('arcade-runs').glob('a029-*20261025*'))),
      'ram_hashes_per_frame',{k:len(v) for k,v in hashes.items()})
'@ | python -
```

Actualización 26-oct: un replay diagnóstico instrumentado obtuvo una frontera viva
que el corpus de keyframes no conservaba. La entrada `0A0825B6→0A2060` y las
fronteras siguientes, vinculadas por frame/ciclos, además de un diferencial con
RAM/`Ctx` completos, prueban un caso para `0A2424→0A377A` y otro para
`0A242E→0C6338`. La receta, hashes y límites están en
[el informe de captura](a029-event-dispatch-captured-routes-2026-10-26.md).
Permanece pendiente conseguir/capturar estados que cubran `0A23FE`, `0A24C8`,
`0A24EE` y `0A24F8` y ampliar los dominios de los dos sitios ya observados. El
replay se ejecutó con `--allow-binary-mismatch`; no es aceptación runtime ni
comparación control/candidato. El verificador confirma estado final completo
emitido/C/instrucciones en ese caso y accesos RAM ordenados emitido/C, pero no
puede declarar la equivalencia ordenada de accesos instrucción por instrucción:
el harness no atribuye de modo fiable el PC de datos y mezcla fetches. Mantener
callees originales y registrar faults/límites si aparecen. No inferir
inalcanzabilidad, aceptación natural ni cierre transitivo desde esta cobertura
dirigida.

Actualización 27-oct: la captura natural arcade
[`a029-resource-natural-capture-2026-10-27.md`](a029-resource-natural-capture-2026-10-27.md)
añade 24 llamadas por cada una de las fronteras `0A24EE→0A377A` y
`0A24F8→0C6338`, más un diferencial dirigido PASS para la entrada raíz
`0A2060` de frame 11314 (descriptor `0x42000103`). No es el PASS de
`--captured-entry-cpu` ni cubre callees como aceptados: es un modo de verificación
específico desde RAM/Ctx raíz capturados. El frame 11313 queda PARTIAL por
diferencia del scheduler raw; otros snapshots y límites están descritos en el
informe. `0A23FE` y `0A24C8` no se observaron. Se mantiene que este diagnóstico
no es aceptación runtime ni cierre transitivo de A029.

### Análisis estático de guardas (27-oct)

El seguimiento del emitido confirma que `SP+144` empieza con `r4`, `SP+140`
con `r5`, y que la ruta abierta copia `SP+140` a `SP+132`. `SP+24` se forma
después en `0A231C` desde el valor vivo de `SP+144`; el callback indirecto tipo
5 puede reemplazar ese local con su retorno. Por eso los bits de `r4` de una
frontera pre-prólogo no bastan para decidir las ramas posteriores. La ruta
`0A24C8` necesita `SP+124=0`, `SP+132!=0`, bit `0x08000000` ausente, bit
`0x02000000` presente y `+1500` no nulo; si `0x01000000` está activo también
se requiere bit 8 del byte `+1436`. Esta ruta no consulta el gate `+309`.
`0A23FE` necesita `SP+124=0`, `SP+132!=0`, bit
`0x08000000` presente y `+1500` no nulo; el camino modifica `+1436/+1444`
antes de llamar. El bit `0x10000000` y el gate `+309` se prueban en la rama
alternativa con `SP+124!=0`, no como guardas de estos dos sitios. Detalle y
contraste por frame en la
[captura natural del 27-oct](a029-resource-natural-capture-2026-10-27.md).

Los snapshots tardíos del replay de 27-oct verifican el caso observado
`SP+24=0x42000103`, punteros `SP+132=SP+140=0x8C19B2AC` y `+1500=0`,
consistente con `0A24EE/0A24F8`; no constituyen fixture de `0A23FE` ni
`0A24C8`. La auditoría de 49 entradas pre-prólogo tampoco aporta `SP+24`
post-callback. Se conserva el límite: análisis estático y una ruta natural
vecina no prueban alcanzabilidad/inalcanzabilidad, aceptación runtime ni
cierre de R01.
