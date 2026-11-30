# Handoff de investigación — KOF XI Atomiswave

Fecha: 2026-09-23  
Propósito: retomar la investigación desde una conversación nueva sin perder el
estado de los extractores, la decompilación UNI ni el protocolo Flycast/GDB.

## Estado operativo actual

- Flycast fue iniciado en una sola instancia con GDB habilitado, sin
  `AutoLoadState`, puerto `3400`.
- El operador dejó preparado el savestate 6 para el siguiente ciclo de
  investigación. No se deben instalar breakpoints ni leer memoria hasta que el
  juego haya pasado visualmente el warning regional japonés.
- El warning de “illegal to run the game outside Japan” es el hito operativo:
  antes de verlo, el ejecutable todavía puede estar en BIOS/MPR/DMA y los
  breakpoints pueden ser sobrescritos o producir lecturas inválidas.
- El protocolo futuro debe ser: confirmar visualmente el warning superado,
  indicar esa confirmación en la sonda, cargar/usar el savestate 6, y recién
  entonces armar watchpoints, breakpoints y lecturas.
- No hay que mezclar esta instancia con otra de Flycast ni dejar daemons de pad
  duplicados.

## Qué quedó resuelto en recursos y pipeline

El repositorio ya tiene un flujo reproducible para extraer, inspeccionar,
modificar y reempaquetar recursos del filesystem G1ROM:

```text
ROM Atomiswave → decrypt → fs_extracted/
             → LZSS → PVR/MAZ/DMX/raw
             → previews human-friendly
             → encoder → LZSS → pack/repack
```

Herramientas principales:

- `src/g1rom_fs.py`: parser, extractor y repacker del filesystem.
- `src/lz_tool.py`: decoder/encoder LZSS con round-trip.
- `scripts/kofxi_resource_tool.py`: CLI unificada para `info`, LZSS, DMX,
  MAZ, PVR y paletas.
- `scripts/extract_browseable.py`: genera PNG, GIF, atlas, hojas y vistas
  recompuestas en `artifacts/kofxi_browse/`.
- `scripts/audit_resource_roundtrips.py`: auditoría estructural y round-trip.
- `Makefile`: conserva los comandos `browse-extract`, `lz-decode`,
  `lz-encode`, `dmx-extract`, `dmx-pack`, `maz-frame`,
  `maz-frame-replace`, `pvr-indexes`, `pvr-indexes-replace`, `pal-bank`,
  `pal-bank-replace`, `resource-check`, `resource-audit` y los probes runtime.

Comandos útiles:

```bash
make browse-extract
make resource-check
make resource-audit
make lz-decode INPUT=fs_extracted/0547_dmoLogo.lz OUTPUT=/tmp/dmoLogo.dec
make lz-encode INPUT=/tmp/dmoLogo.dec OUTPUT=/tmp/dmoLogo.lz
make dmx-extract INPUT=fs_extracted/0546_dmoLogo.dmx OUTPUT=/tmp/dmoLogo
```

### LZSS, DMX y MAZ

- Los `.lz` no son todos recursos gráficos autónomos. Algunos son índices o
  directorios que apuntan a contenedores y otros producen buffers internos sin
  magic visible.
- El formato DMX quedó demostrado como un contenedor de slices LZSS. Tiene un
  contador en `0x00` y registros de 12 bytes (`id`, offset físico, tamaño
  comprimido). Los slices de `0546_dmoLogo.dmx`, `dmoCoinIn.dmx` y
  `dmoMiddle_03.dmx` se descomprimen completamente y producen MAZ válidos.
- Los `.lz` asociados funcionan como catálogo lógico de los slices DMX; no hay
  que tratarlos como si cada uno contuviera la imagen completa.
- La auditoría cubre 303 `.lz`, 169 bancos MAZ, 126 recursos PVR y todos los
  contenedores DMX válidos encontrados, incluyendo DMX con extensión perdida.
- La regla de MAZ detecta dimensiones, cantidad de frames, formato y swizzle.
  Se soportan ARGB1555 twiddled, ARGB4444, 8bpp Morton y 4bpp Morton.
- El header MAZ, en particular el campo de formato, es importante: asumir
  siempre ARGB1555 produce colores incorrectos en el logo KOF XI y en el
  opening demo. La extracción ya distingue ARGB1555 (`0`) y ARGB4444 (`2`).

### Vistas human-friendly y jigsaws

- `*_sheet.png` conserva el layout físico.
- `*_atlas.png` elimina etiquetas y facilita inspección.
- `*_anim.gif` muestra frames en orden cuando el banco se comporta como
  animación.
- `*_jigsaw.png` se genera sólo cuando la detección de bordes encuentra una
  grilla claramente recompuesta. Esto se aplica tanto a slices DMX como a MAZ
  directos; no todos los bancos son rompecabezas.
- La detección recompone correctamente varios `p_cut_*`, `rating`, `win_*` y
  recursos del opening. Los bancos ambiguos se dejan sin forzar una composición.

### Player Select, paletas y Win

- Las texturas `ps_c_00`–`ps_c_27` son PVR 8bpp twiddled, no PVP autónomos.
- `0580_FACE.PAL` contiene 40 bancos ARGB1555 de 256 colores y se asigna uno a
  uno a los retratos `ps_c_*`. El extractor ya usa esa paleta y el round-trip
  de índices Morton pasa byte a byte.
- `HOW` usa PVP vecinos; `ST_*_GP` lleva la paleta dentro de su propio PVPL.
- Las texturas Win sí están presentes: `0930_win_000` es PVR y las familias
  `win_b_*` y `win_c_{l,M,s}_*` son principalmente bancos MAZ.
- La selección runtime exacta de Player Select y Win aún debe confirmarse con
  Flycast; el formato estático y la extracción visual ya no son el cuello de
  botella principal.

## UNI: modelo y cobertura actual

El target principal es `0004_0000.UNI` (Ash), comparado con el corpus de 43
archivos UNI. El parser y los sidecars estructurales están en
`src/pal_uni_parser.py`, `scripts/disassemble_uni_scripts.py` y
`docs/research/uni-mapped/`.

Está confirmado estructuralmente:

- Header, directorios y límites de las secciones observadas.
- Sec1–Sec22 con variantes, terminadores y offsets conservados.
- Sec4/Sec6/Sec8: dominio conservador de dispatchers `A0xx`; no se inventan
  nombres de opcodes.
- Sec10: registros compactos, hitboxes y payloads extra segmentados.
- Sec11–16/Sec22: descriptores gráficos, SOSB/SOSP, transformaciones y tiles
  exportados con sus bytes crudos.
- Sec17: getter/lector runtime confirmado para varias filas y selectores.
- Sec18: directorio, seis subtablas, cues de stride 8 y consumidores estáticos.
- Sec19: categorías y fórmula `actionID → animID` materializadas.
- Sec20: inventario byte a byte y copia runtime confirmada; consumidor CPU aún
  abierto.
- Sec21: no aparece en los 43 archivos y queda documentada como ID no observado.

La matriz de Ash conserva la diferencia entre evidencia estática, candidata y
confirmada. Hay 642 acciones primarias; 87 tienen timing estático candidato por
hitboxes explícitas. Se confirmó runtime el daño de algunas acciones, incluido
`actionID 91` y `184`, además de la arista de cancel `91 → 184`. Daño en block,
hitstun, blockstun, startup/active/recovery y la mayoría de cancelaciones siguen
abiertos; no deben inferirse sólo por correlación de bytes.

## Hallazgos recientes de Ghidra/Flycast sobre escenas

El foco actual ya no es sólo la pelea: es separar las rutas de opening demo,
Player Select, roster y transición de combate.

### Player Select

- `0x8C0EA218` es un preparador candidato de Player Select: arma el objeto,
  escribe el estado `0x0201`, instala el descriptor y registra la tarea
  `0x8C0EA2C4`.
- La tarea `0x8C0EA2C4` corre por frame, avanza `0x8C36A320` y eventualmente
  puede instalar `0x8C0EA364`; no conviene vigilarla durante ventanas largas.
- El write-watch de `0x8C369956` observó la secuencia `0x01 → 0x02 → 0x03 →
  0x04 → 0x05` con PCs de store documentados.
- `0x0201` no distingue por sí solo Player Select: una lectura pausada durante
  la pelea demo Benimaru–Terry también mostró `0x0201` en la ventana de attract.
  `LEADER_SELECT` conserva el código candidato `0x0302`, pero la asociación
  visual/runtime de ambos sigue abierta.

### Roster, CharaDirector y dispatcher UNI

- `0x8C0CD84C`: selector de escena; consulta `0x8C27CB64` y helpers de
  transición.
- `0x8C0CD9C4`: dispatcher; distribuye resultados hacia pools de callbacks en
  `0x8C0CDAD8` y `0x8C0CDB7C`.
- Los selectores observables estáticamente incluyen `1`, `2`, `4`, `6` y `7`,
  pero aún no están asignados de forma runtime a opening, Player Select o juego.
- `0x8C066992` es el padre de CharaDirector; el bit `0x40` de `0x8C369E19`
  elige entre `0x8C0669EE` y `0x8C081BE8`, y la rama normal prepara `0x0301`.
- `0x8C0699BC` prepara `LEADER_SELECT` y `0x8C06E0F2` es un gate de evento;
  las pruebas de menú anteriores no alcanzaron esas rutas.
- Sec3[11] tiene caller directo en `0x8C0CAD92`, dentro de la inicialización de
  roster; Sec3[12] (`0x8C0BD718`) no tiene xrefs estáticos y se conserva como
  sentinel/ausencia hasta obtener evidencia.
- La cadena de registro de roster queda:

```text
0x8C0C9FF8 → 0x8C079B32 → tarea/dispatcher → 0x8C0CA0C8
```

- `0x8C0CA0C8` depende de `0x8C27CB98`; los savestates probados y el coldboot
  automatizado no activaron esa máquina.

### Transición común de combate

- `FUN_8C0CB596` está viva durante peleas y transición, pero el gate no siempre
  instala la cadena UNI.
- Una captura desde `kofxi_2.state` observó `0x8C27CB64=0x0303`, contador
  `0x8C27CB90=0`, flags `0x07000000`, `0x8C27D394=3` y
  `0x8C27CBA4=0`.
- Los writers directos de `0x8C27CB64` quedaron reducidos a:
  `FUN_8C0950CC` (setter), `FUN_8C0D9C58` y `FUN_8C0D9E30` (resetters).
- El siguiente experimento debe capturar el writer/callsite que lleva el estado
  a `0x0102` y deja expirar `0x8C27CB90`, no repetir inputs de combate sobre el
  mismo estado.

## Instrumentación y cambios pendientes

Cambios locales relevantes para el próximo commit:

- `scripts/probe_sec3_consumer_entries.py`: watchers de callers indirectos,
  roster, selector/dispatcher, Player Select, transición, categorías y gates;
  espera firma de código antes de armar breakpoints en coldboot.
- `scripts/test_probe_sec3_consumer_entries.py`: cobertura de los nuevos
  argumentos y opciones.
- `scripts/ghidra/inspect_uni_scene_region.py`: inspección headless de la región
  de escenas, pools, xrefs y decompilación temporal.
- `scripts/probe_opening_demo_transition.py`: sonda separada para opening demo
  → ficha → Player Select. Exige `--visual-ready`; no inicia Flycast ni debe
  usarse antes del hito visual.
- `docs/plans/plan-uni-secciones-abiertas.md`: plan y estado de cierre de
  Sec3/Sec18/escenas.
- `docs/research/runtime/ash-sec3-pending-consumers-slot2-2026-09-23.md`:
  evidencia detallada de Sec3, roster y transición.

La sonda opening ya tuvo una corrida real con el savestate 6: el operador
guardó `/home/tortita/.local/share/flycast/kofxi_6.state` desde el warning y la
instancia instrumentada cargó exactamente ese archivo. Sin ninguna entrada
durante 90 segundos, la ventana pasó de `INSERT COIN(S)` a mostrar el opening
demo con el logo de KOF XI y la pelea de demostración. Las capturas de ventana
están en `/tmp/flycast-slot6-t0.png` y `/tmp/flycast-slot6-t90.png`; el detalle
técnico está en `docs/research/runtime/main-loop-cpu-only-2026-09-23.md`.

En particular, su manejo de respuestas GDB debe permanecer bajo observación: las
corridas coldboot anteriores encontraron respuestas no hexadecimales cuando se
intentó leer registros demasiado pronto o después de un stop/watchpoint
asíncrono. El gate visual y el savestate 6 reducen ese riesgo, pero no lo
eliminan; conservar siempre el JSON raw y no sobreinterpretar una corrida
interrumpida.

### Corrida CPU-only desde frío — resultado

El 2026-09-23 se ejecutó una instancia única desde frío, sin `AutoLoadState`,
sin daemon de pad y sin fichas. La sonda se amplió con `--cpu-only` y
`--soft-reset`; la evidencia y su alcance están en
`docs/research/runtime/main-loop-cpu-only-2026-09-23.md`. En 120 segundos se
observaron transiciones crudas `0400 → 0001 → 0800 → 0401`, con registro de
tareas y descriptores, pero no `LEADER_SELECT`, Player Select, dispatcher UNI,
GAME_PLAY ni la cadena de combate. Es un negativo acotado al attract CPU-only:
no asigna esos códigos a pantallas ni demuestra la cadena completa. El slot 6
ya está confirmado y debe ser la base de las siguientes corridas; no se deben
usar los slots 2–4 para sustituirlo.

## Próximo protocolo recomendado

1. Confirmar visualmente que el warning regional ya quedó atrás.
2. Conectar al GDB de la instancia única y cargar/usar savestate 6 según la
   configuración de Flycast, sin introducir créditos.
3. Tomar una captura visual del estado inicial para dejar documentado si es
   opening demo, ficha, Player Select u otra pantalla.
4. Armar primero breakpoints de bajo costo:
   `0x8C0950CC`, `0x8C0CD84C`, `0x8C0CD9C4`, `0x8C0CDAD8`, `0x8C0CDB7C`,
   `0x8C0CB596` y los writers de `0x8C27CB64`.
5. Registrar por hit: PC, `r0-r7`, estado de escena, contador, flags y destino
   indirecto. No leer memoria adicional hasta validar que la respuesta GDB es
   un stop válido.
6. Ejecutar una secuencia mínima y lenta desde opening demo: observar ficha,
   confirmar entrada a Player Select y detenerse antes de añadir créditos o
   iniciar pelea.
7. Sólo después repetir con watchers de roster/Sec3 y comparar el selector
   `0..7` con la familia de callback que realmente se instaló.
8. Guardar los resultados bajo `/tmp/` con nombres por escenario y añadir al
   plan únicamente conclusiones con control positivo/negativo.

## Archivos que no deben entrar en el commit

- `.hist/` es metadata local de la sesión y debe permanecer sin seguimiento.
- Capturas, estados y JSON temporales bajo `/tmp/` tampoco forman parte del
  repositorio salvo que se copie deliberadamente un artefacto reproducible a
  `docs/research/`.

## Criterio de continuidad

La investigación se considera correctamente retomada cuando una nueva sesión
puede responder estas tres preguntas sin repetir trabajo:

1. ¿Qué recurso/tabla se carga en cada escena y qué formato produce?
2. ¿Qué selector/dispatcher instala la ruta opening → ficha → Player Select?
3. ¿Qué consumidor runtime conecta esa ruta con los datos UNI, y qué parte
   sigue siendo sólo una hipótesis?

Hasta que exista una captura runtime positiva de esa transición, no afirmar que
la cadena opening demo → Player Select está documentada o depurada.
