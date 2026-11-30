# B: liberación guest del pool de texturas y prueba dirigida de P1

Continuación de [origen TA](b-ta-origin-2026-11-06.md). **B y D siguen abiertos.**
Se elimina el sentinel en un experimento opt-in, no se acepta todavía una ruta
de producto ni la inicialización de todos los personajes.

## 1. Causa medida, no sólo falta de registro

Watch de `8C217B64` (cabecera de la entrada 4 del recurso `12A914`):

| Ruta | Frame | Escritura |
|---|---:|---|
| Directa | 6049 | `0129C6`: ID `0x25`; no conversión posterior |
| Natural | 6619 | `0129C6`: ID `0x25`; `012EDC`: puntero `8CF968B0` |

Para `359F0C` (`12B598`, entrada 0), la directa escribe el ID `0x0B` en 6145
sin resolverlo. El registro `091F22` no convierte cabeceras: encola un
descriptor en registros de 28 bytes de `25BA5C`, contador en `25BA56`.

Se observa la cadena de resolución:

```text
0F3988 → 012FA2 ┬→ 012D12 (lookup)
               └→ 012E30 (reserva) → 0249E0 → 03FC10 → 040960
```

En la entrada 4, `012D12` devuelve 0 (recurso nuevo), `024600` obtiene un slot
de cabecera válido (187 en directa, 6 en natural), y `011AF0` devuelve 0.
`040960` devuelve **3** en directa frente a **0** en natural; `0249E0` y
`012E30` propagan `-1` y `012FA2` termina sin instalar el puntero. La petición
es de 512×512, formato `0x700`, 262 144 bytes en los metadatos. No es un índice
de tabla fuera de rango ni agotamiento de slots de cabeceras.

Los dumps posteriores, frame 7400, confirman el presupuesto del asignador:

| Lista libre (`122128`) | Control | Liberación guest |
|---|---:|---:|
| Bloques | 2 | 1 |
| Bytes libres totales | 197 632 | 489 472 |
| Mayor bloque | 131 072 | 489 472 |

La segunda lista (`122138`) está vacía en ambos. Son cifras **post-carga**, no
una muestra exacta del instante de fallo. El control no tiene un bloque capaz
de alojar esos 262 144 bytes. Recetas/datos: `direct-metadata/`,
`natural-metadata/`, `window-comparison.json`.

La traza de ciclo de vida natural ejecuta `012928` para recursos `130770`,
`13077C`, `130788`, `12A7AC`, `1294B0`, `1294A4` en las salidas de escenas
(702/703, 3033, 5188, 6573). La directa no observa ninguna de esas liberaciones.
Por tanto, **el diagnóstico anterior de «tareas retiradas antes de resolver»
era insuficiente**: la petición sí se hace después del salto, pero falla al
reservar espacio. No basta esperar más ni volver a registrar el descriptor.

## 2. Experimento conservado: `KOFXI_DIRECT_TEXTURE_RESET=1`

Después de retirar las listas de la escena anterior y antes de encolar
`0CA038`, el experimento llama al destructor global guest **`0242C4`** con un
marco de pila propio, mediante `run_guest`, y restaura el contexto host usado
por el experimento de entrada. Esa función libera asignaciones mediante
`029E20` y limpia los slots del pool. No se fabrican cabeceras, no se copian
recursos de otra corrida ni se filtran polígonos fallidos.

El flag está **apagado por defecto** y sólo se aplica a la entrada directa,
no al perfil versus con selección automatizada. El destructor global no se
observó en la ruta natural: allí las liberaciones son por recurso. Sigue
pendiente sustituir esta intervención por un ciclo de vida verificado, con
cancelación/finalización de cargas y referencias vivas. No se acepta como
seguro para todas las escenas ni para revancha.

## 3. A/B de ventana, misma etapa y binario

`control-window-verified/` y `reset-window-verified/`: RTC=1, etapa cargada 2,
Arcade, flash inicial idéntica, sin audio, presentación inmediata/unthrottled,
7404 frames. Única diferencia de entorno: `KOFXI_DIRECT_TEXTURE_RESET=1`.

| Ventana 7400–7402 | Control | Liberación guest |
|---|---:|---:|
| Headers SQ texturados | 330 | 322 |
| `tcw=FFFFFFFF` | **120** | **0** |
| Bindings con cabecera numérica | **120** | **0** |

Se recuperan el escenario y las barras del HUD. **No todos los defectos
visuales están resueltos:** P1 sigue monocromo rojo; los retratos se repiten y
no acreditan los equipos configurados. La antigua interpretación «P1 rojo =
paleta correcta» queda retirada. Sigue sin compararse la imagen contra una
referencia independiente de la misma etapa.

SHA-256 PPM de frame 7400:

- Control: `d9d3c0f5195ec55452788aad263b9dc04a4a08ef740ecb64327e0fb007c0504f`.
- Reset: `e197fc2d2e16f724f1d1c43c7691d95ddc5716bacc0f098c2339923c076ec4a0`.

Las corridas intermedias `*-window-final/` contienen rutas de salida mal
construidas y no sirven para las cifras de cabeceras/dumps. Se sustituyen por
las dos carpetas `*-window-verified/`, comprobando explícitamente traza,
RAM de 16 MiB y captura no vacía. No se interpreta `rc=0` como prueba suficiente.
Los nueve archivos de diagnóstico creados en la ruta errónea `Users/…` se
trasladaron a `misdirected-output/`; se retiraron sólo sus directorios vacíos.

## 4. Dirección y ataques de P1, sin fijar salud

Se generaron dos replays de 8000 frames: neutral y otro con derecha en
6800–6859, pulsos B de 8 frames cada 30 en 7000–7399 e izquierda en 7450–7509.
Ambos usan el reset y **ninguna escritura host de salud**. Archivos en
`p1-neutral-v2/` y `p1-input-v2/`; `input.csv`, recetas y eventos por frame.

- Frame 6830: neutral P1 `x=608`, derecha P1 `x=706`, acción 1.
- Izquierda: `x=630` al inicio → `482` al final, acción 2.
- Durante los pulsos B aparecen acciones 94/95 y P2 pierde salud en frames
  7029 (**112→100**), 7067 (**100→88**) y 7213 (**88→73**). El neutral conserva
  P2=112 en frame 7400. Es una respuesta dirigida a inputs, no validación
  completa de comandos, personaje, balance ni todas las colisiones.
- `fighters[1].object=0` en el muestreo no significa ausencia de CPU: el helper
  de versus sólo busca bit `0x100`. `actors[]` sí captura al CPU con descriptor
  `0x205`, bit `0x200`. La salud usada viene del bloque de equipo y el CPU vivo.

Se corrigió además una condición del experimento: `kofxi_versus_active()`
también es verdadero en captura/replay Arcade. Eso hacía omitir constructor,
siembra y limpieza, suponiendo selección ya hecha. Ahora se excluye
`kofxi_versus_arcade_capture()` al calcular `selection_done`. Las primeras
corridas `p1-input/`/`p1-neutral/` no llegaron a pelea y **no son PASS**; la
corrección permite las corridas `-v2` con entradas efectivas.

## 5. No hay paridad global de lógica

`p1-neutral-control/` repite el replay neutral sin reset. La proyección
`scene, clock_real, timeover, result, fighters, teams, actors` difiere en
**1591/8000 frames**. Salud 112/reloj 99 se inicializan en 6409 con reset y
6413 en control. También hay diferencias posteriores de acciones/posición y
salud: **no se han normalizado ni ocultado**. `comparison.json` conserva los
frames diferentes y la evidencia dirigida de inputs.

Las escenas/resultados coinciden, pero eso no basta para afirmar equivalencia.
Retirar el fallo de carga modifica costes/carga y temporalidad guest; queda
pendiente compararlo contra una ruta correcta y alinear readiness, sin borrar
campos divergentes para aceptar. Nada de esto cierra R04/R05 ni F5/F7.

## 6. Receta y controles

Crear `<dir>/save`, `<dir>/dump` en un directorio nuevo. Desde la raíz:

```sh
KOFXI_DIRECT_ENTRY=6000 KOFXI_DIRECT_SELECT=1 KOFXI_DIRECT_NO_STEPS=1 \
KOFXI_MODE_SEED=1 KOFXI_DIRECT_TEXTURE_RESET=1 KOFXI_SAVE_DIR=<dir>/save \
KOFXI_TA_LIST_TRACE=<dir>/ta.ndjson KOFXI_TA_LIST_FRAMES=7400:7402 \
KOFXI_TASK_TRACE=<dir>/tasks.ndjson KOFXI_FRAME_DUMP_VALUE=7400 \
KOFXI_FRAME_DUMP_DIR=<dir>/dump KOFXI_ARCADE_FLOW_TRACE=<dir>/flow.ndjson \
build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --mode arcade \
  --max-frames 7404 --unthrottled --flash recomp/saves/kofxi_console_flash.bin \
  --settings <dir>/settings.txt --report <dir>/report.txt
```

Quitar sólo `KOFXI_DIRECT_TEXTURE_RESET` para el control. Para capturar, añadir
`--window --present-mode immediate --screenshot-at 7400`; la PPM se guarda en
el cwd. Las recetas verificadas usan rutas absolutas y cwd aislado.
Para inputs, quitar `--mode` y usar `KOFXI_ARCADE_REPLAY_INPUTS=<input.csv>`,
`KOFXI_ARCADE_REPLAY_OUT=<dir>/replay`, `KOFXI_ARCADE_KEYFRAME_EVERY=0` (no evita
keyframes en cambios de escena).

`KOFXI_TA_LIST_RESOLVE=1` amplía la sonda TA con entradas/retornos de `012FA2`,
metadatos y retornos de sus dependencias, más eventos de liberación. Ventanas
6049–6050 y 6619–6620 no truncadas; las trazas largas saturan la fuente de
bindings y sirven sólo para los eventos de ciclo de vida registrados aparte.

Identidad: base `5731ade1594d5aa4a0ff57eb68688ac1be23bfa7` más diff local;
submódulo sin cambios `51a148c7bf9191fa8593e707c4996cf887076b33`; Apple clang
21.0.0, macOS arm64 Release. SHA-256 del ejecutable Vulkan final, también usado
en las capturas verificadas:
`8084e46545cb45206d968e4b92491ce3752f7b08f8f9779b25e348a8df9d6159`.
`identity.json` registra ROM original (`6374d8cf…`), flash inicial (`bcaace16…`)
y build headless. Artefactos bajo `artifacts/modes-perf/20261106-b-resource-register/`.

- Python: **47 tests PASS**, incluido rojo/verde del resumen de retornos.
- CTest `^kofxi\.`: **8/8 PASS**, sin SKIP.
- Builds `kofxi_boot` headless macOS y Vulkan: **PASS**.
- No cambia C decompilado, submódulo, manifiesto ni estados por función. Sin commits.
- Una captura natural se interrumpió por disco lleno; `natural-resolve/` no
  sirve. `natural-steps/`/`natural-metadata/` son las corridas completas.
  Se liberaron sólo RAM keyframes duplicados de replays creados por esta sesión,
  con nombres/hashes en `pruned-replay-keyframes.json` de esta carpeta y de
  `20261106-ta-origin/`. Se conservan trazas, inputs, capturas, CPU y dumps
  finales de comparación; no se tocaron saves ajenos ni históricos previos.

## 7. Siguiente lote

Reconstruir inicialización de personajes/paletas/retratos y el ciclo de salida
de escenas con recursos vivos. No declarar correcta una paleta por ser roja,
ni adoptar el reset global como reparación general sin probar referencias y
cargas. Con B visual/lógicamente correcto, probar combate y revancha idéntica D.
