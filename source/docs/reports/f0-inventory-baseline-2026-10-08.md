# Línea base inicial F0: inventario KOF XI

Fecha de medición: 2026-10-08. Este informe registra fuentes y sus
denominadores por separado; todavía no declara F0 cerrado.

## Entradas fijadas

| Entrada | Valor |
|---|---|
| Commit Git al empezar la medición | `00fc63e008de73b245f27cf52405755012e84a7f` |
| Submódulo `third_party/dream-recomp` | `51a148c7bf9191fa8593e707c4996cf887076b33` |
| Imagen SH-4 `decrypted/ax3201p01.fmem1.dec` | 8.388.608 bytes; SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| Lenguaje Ghidra | `SuperH4:LE:32:default` |
| Inicio del bloque RAM importado | `0x8C00FF00` |
| Compilador C / C++ | GCC 16.2.1 (Red Hat 16.2.1-2) |
| CMake | Unix Makefiles, `Release`, `-O3 -DNDEBUG` |
| Ejecutable de captura | SHA-256 `b0cf1ad9cc9db026a71e613c519d45581629c1ff419c31eca98375561ac7a477` |
| Escenario | `ash-close-hit.toml`, SHA-256 `0fffe4534bf53a199dbb2f2b5ff7891559537601a8b0a6d3ad4d8db1d355c4f2` |
| Seed y flash de consola | seed `1`; `kofxi_unlocked_console_flash.bin`, SHA-256 `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958` |
| Flash BIOS aislada del runner | 131.072 bytes `0xFF`; SHA-256 `1bda3481b86812bac049031d88053d58b34fe2ae26e31b6d86375592d1ddc8f9` |

Se ejecutó Ghidra 12.1.2 headless con importación binaria cruda, base
`0x8C00FF00`, análisis automático completo y el script temporal de conteo de
cuerpos. El proyecto y los logs quedaron en `/tmp/ghidra-headless-project` y
`/tmp/ghidra-headless-project.log`; no se cambió el proyecto MCP ni se encontró
una instancia MCP activa.

El comando de importación fue:

```sh
analyzeHeadless /tmp/ghidra-headless-project kofxi_aw \
  -import decrypted/ax3201p01.fmem1.dec \
  -loader BinaryLoader -loader-baseAddr 0x8C00FF00 \
  -processor SuperH4:LE:32:default -cspec default \
  -overwrite -analysisTimeoutPerFile 600 \
  -scriptPath scripts/ghidra \
  -postScript GhidraFunctionStats.java docs/decomp/kofxi/headless_functions.tsv
```

Resultado headless fresco: **3.381 funciones y 541.689 bytes de cuerpos**.
El TSV por dirección, nombre y tamaño está en
[`headless_functions.tsv`](../decomp/kofxi/headless_functions.tsv).

## Reconciliación actual

El export anotado versionado en `ghidra_symbols.json` contiene 3.735 entradas.
Las 3.381 entradas del análisis automático fresco son subconjunto exacto de ese
export. Las 354 restantes se clasificaron con `function_boundary_reconciliation.tsv`:
224 inicios se restauraron en el proyecto descartable por estar alineados a
instrucción y fuera de otros cuerpos; 116 más se desensamblaron desde su inicio
con evidencia en un ASM versionado; siete inicios antes clasificados sin
instrucción se decodificaron desde la anotación. Otros siete se habían absorbido
en dos cuerpos automáticos sobreextendidos; los ASM exportados muestran prólogos
y retornos independientes. El proyecto temporal separó esos nueve límites
(ambos contenedores y los siete inicios) usando los bytes de instrucciones del
ASM, y el conteo de bytes no cambió.
Los siete límites antes absorbidos son `0x8C056BC8`, `0x8C056CE6`,
`0x8C057210`, `0x8C057330`, `0x8C057438`, `0x8C0D6016` y `0x8C0D60C0`;
ya figuran como funciones separadas en el manifiesto. Los siete límites recuperados
sin ASM exportado son `0x8C0166C4`, `0x8C0169AA`, `0x8C01750E`,
`0x8C01AAC8`, `0x8C02BA88`, `0x8C02CC70` y `0x8C09CE90`.
Los seis primeros son thunks indirectos SH-4 de 6 bytes; el último es una rutina
de 362 bytes.
Además, las dos direcciones C fuera de ambos exports (`0x8C08394C`,
`0x8C083966`) se decodificaron como funciones de 20 y 124 bytes.

El inventario tiene 3.737 direcciones únicas: las 3.735 del export versionado
más dos inicios C rastreados fuera de Ghidra. La auditoría del diff del merge
contrastó los 19 marcadores de dirección C añadidos en `uni.h`/`uni.c`; todos
están representados en el manifiesto por su dirección, sin duplicar aliases. Hay tamaño medido para las 3.737:
3.381 detectados en el análisis automático inicial, 224 límites anotados
restaurados, 116 inicios decodificados con ASM versionado, siete inicios
decodificados sin ASM exportado, siete límites recuperados al separar los cuerpos
sobreextendidos y dos inicios C. Los dos contenedores quedaron con 186 y 692
bytes; los siete cuerpos separados con 274, 250, 274, 250, 260, 134 y 848
bytes. `function_body_union.tsv` confirma 592.829 bytes únicos y cero
solapamientos en el proyecto Ghidra reconciliado.
La ABI sigue incompleta. `call_site_inventory.tsv` cubre 10.141 instrucciones
de llamada en 3.737 cuerpos: 1.949 llamadas directas resueltas y 8.192 llamadas
calculadas sin destino estático. La exportación Ghidra las identifica como
`COMPUTED_CALL`; sus referencias auxiliares a constantes o candidatos no se
tratan como destinos directos.

## Alcanzabilidad estática y candidatos

`AnalyzeReachability.java` recorrió el proyecto reconciliado en modo headless;
`function_reachability.tsv` conserva una fila por dirección y `function_reachability_summary.json`
registra los agregados y el hash del TSV. Desde la raíz `0x8C010000`, solo una
función entra al cierre de llamadas directas (132 bytes); el startup usa cuatro
llamadas `jsr @rN`, así que este nivel aislado es deliberadamente una cota muy
baja. Si se añaden como semillas las 2.494 entradas a las que Ghidra ve
referencias de datos y se vuelve a propagar por llamadas directas, el conjunto
abarca 3.175 funciones y 497.501 bytes (83,9 % de los cuerpos medidos). Quedan
562 funciones y 95.328 bytes (16,1 %) fuera de ese cierre para revisión. No se
clasifican como código muerto: las 8.192 llamadas computadas siguen sin destino
estático y pueden alcanzar funciones que no aparecen en las referencias de
datos. Los porcentajes son fracciones de los bytes de cuerpo medidos, no de
código recuperado ni de ejecución observada.

La reconciliación es repetible con `write_missing_ghidra_boundaries.py`,
`ReconcileAnnotatedFunctionStarts.java`, `write_undecoded_asm_boundaries.py`,
`DecodeAnnotatedAsmStarts.java`, `merge_boundary_reconciliation.py`,
`merge_unresolved_function_starts.py`, `write_c_only_function_starts.py`,
`write_overmerged_function_inputs.py`, `SplitOvermergedFunctions.java`,
`merge_overmerged_function_reconciliation.py`, `MeasureFunctionBodyUnion.java`,
`ExportCallSiteInventory.java` y `AnalyzeReachability.java`. La división es
reproducible sobre el proyecto headless ya reconciliado con:

```sh
python3 scripts/kofxi/write_overmerged_function_inputs.py
analyzeHeadless /tmp/ghidra-baseline-final kofxi_aw \
  -process ax3201p01.fmem1.dec -scriptPath scripts/ghidra \
  -postScript SplitOvermergedFunctions.java /tmp/kofxi-overmerged-bodies.tsv -noanalysis
python3 scripts/kofxi/merge_overmerged_function_reconciliation.py
```

Después se ejecutan `MeasureFunctionBodyUnion.java`, `ExportCallSiteInventory.java`
y `AnalyzeReachability.java 0x8c010000 docs/decomp/kofxi/function_reachability.tsv`
en el mismo proyecto. Ninguno modifica las anotaciones exportadas del proyecto
MCP.

El manifiesto actual y su resumen generado son
[`function_manifest.json`](../decomp/kofxi/function_manifest.json) y
[`function_manifest_summary.md`](../decomp/kofxi/function_manifest_summary.md).
Las funciones se deduplican por dirección, y los nombres alternativos quedan
como aliases. Los estados no demostrados quedan como `null`.

## Recursos del fixture piloto

La captura headless nueva usa el ejecutable recompilado con SHA-256
`b0cf1ad9cc9db026a71e613c519d45581629c1ff419c31eca98375561ac7a477`, UNI
`rom_samples/personajes/0004_0000.UNI` con SHA-256
`79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`, seed 1,
flash inicial `recomp/defaults/kofxi_unlocked_console_flash.bin` y escenario
`recomp/scenarios/ash-close-hit.toml`. Los cinco hashes/longitudes de secciones
están en los metadatos de la captura y en el fixture exportado.

## Preparación de ROM y build

Se ejecutó `scripts/setup_romset.py` en `/tmp/kofxi-clean-rom` con una copia del
script, `src/kofxi_tool.py`, `src/aw_crypto.py` y el ZIP local. El ZIP tiene SHA-256
`98f16e99824f954a3e21dd4c409c0bc47e46154710871cf0a07262d8bde96710`; validó
los ocho nombres, tamaños y CRC32, extrajo 8/8 ROMs y generó los ocho `.dec` y
`kofxi_payload.bin`. Los nueve artefactos resultaron byte idénticos a los del
checkout. Así se validó el paso de preparación sin escribir en el directorio
de ROMs ni en `decrypted/` del usuario.

La verificación final usó un clon Git local en `/tmp/kofxi-clean-checkout`,
con base `00fc63e008de73b245f27cf52405755012e84a7f`, el diff de código actual
aplicado y los submódulos fijados (`dream-recomp` `51a148c7bf9191fa8593e707c4996cf887076b33`,
`libchdr` `8e7b8bd32bc676b7e5c6b42fe7d2daca986c4a0d`). Desde ese clon se ejecutó
`setup_romset.py --zip /tmp/kofxi-clean-build/kofxi.zip`; los nueve artefactos
resultaron byte idénticos al snapshot temporal anterior. CMake configuró GCC
16.2.1, Linux/aarch64, Release, `DREAM_DEV_INTERPRETER=ON`, pruebas activadas,
Vulkan y SDL3. Con `CCACHE_DIR=/tmp/kofxi-clean-checkout-ccache`, el build de
`kofxi_boot` terminó en 6:20.63; el TU de 45 MiB se compiló y enlazó, con 4.044.160
KiB de RSS máximo. El ejecutable limpio tiene SHA-256
`a9b830f12569f9c1cf9866a16047ed4deecca9fe3ba125f56627be8a79d84110`.

En el mismo clon se compilaron los verificadores. `kofxi_verify_uni_resolvers`
pasó 38.400 comparaciones con un skip explícito; `kofxi_verify_uni_animation`
pasó 84 casos de registros capturados y la matriz sintética de 3.584 casos, sin
skip. La configuración reprodujo el procedimiento local desde un clon y un ZIP
explícitos, sin leer ROMs del checkout original. El binario del clon también
completó `ash-close-hit` en modo headless: retorno 0, `ready=true`, 600 muestras
y un evento `complete`. Su `events.ndjson` (SHA-256
`ac0eab8bef2b851c14f91cc580a85b05639d703c510bf156721758706e84c3bb`) coincide
byte por byte con la captura anterior de hit.

Hashes de los artefactos descifrados reproducidos desde el ZIP:

| Archivo | SHA-256 |
|---|---|
| `ax3201p01.fmem1.dec` | `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| `ax3201m01.mrom1.dec` | `b01f6c9aa008857e8ec61d3946e3381f6d061d76f5981b202daff834f531abbc` |
| `ax3202m01.mrom2.dec` | `e35fa0be1be86bae932d8c97e035e27b9940dd9e7305284666e167d1f1ad7abd` |
| `ax3203m01.mrom3.dec` | `a757f2673f36da7ee1b5a9ab5437d4e998b6b4108811df5f7cf958bd29a11696` |
| `ax3204m01.mrom4.dec` | `0e0d7dd02d1582faf277f9446197b9f748145aec3f783d061d3d65a4e41dc03f` |
| `ax3205m01.mrom5.dec` | `aea526fb086e863674908e6a2cc16d61b537f71395f8203ebd5ef210584b698e` |
| `ax3206m01.mrom6.dec` | `8564eefe87826b31fb5c683daeadca9664f356e9ea21bfd3c2cec34d026d7497` |
| `ax3207m01.mrom7.dec` | `12f4d36453fb73acb80bdc9dedf8a7bdb113ec449c8605d50c786ed09e1e1f92` |
| `kofxi_payload.bin` | `fba042d39067c9b267d0c93f708022e07935d8f1191e1fa6fb1171eca602d738` |

Comando de captura reproducido dos veces:

```sh
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/ash-close-hit.toml \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-first 89 --uni-last 90 --headless --out /tmp/kofxi-p03-capture
python3 scripts/export_uni_fixture.py /tmp/kofxi-p03-capture/uni-probe
```

La segunda ejecución usó `--out /tmp/kofxi-p03-capture-repeat`. Las dos
terminaron con estado `complete`, código 0 y ventana de 600 frames. Los cuatro escenarios disponibles (`ash-close-hit`, `ash-close-block`,
`ash-close-whiff` y `ash-vs-kim`) terminaron con `status=complete`, retorno 0,
evento `ready` y 600 muestras de pelea. El hit se repitió; block, whiff y versus
se ejecutaron una vez con el mismo ejecutable, seed y flash inicial. En los tres,
la salud de ambos jugadores permaneció en 112 durante las muestras; los eventos
registran acciones, pero esto no demuestra contacto ni una respuesta de bloqueo.
Se consideran cobertura de navegación/input y baseline de runtime, no pruebas
aceptadas de hit/block/whiff. Las trazas completas permanecen en los directorios
`/tmp/kofxi-f0-{block,whiff,versus}` de esta sesión; hashes y entradas:

| Caso | SHA-256 escenario | SHA-256 `events.ndjson` | Resultado observado |
|---|---|---|---|
| Ash close block | `7c98d114be17a653705cc38b27c4d6195a866ad2b65fc76a14183354fdf5c212` | `bbdc9490f06cf8cb9c0df5010ba537ffbb50efe9b79f719de062aa863095b545` | 600 frames, complete; salud estable |
| Ash close whiff | `291f25642b168bb8cd5899f05fd0fabca5bcee84e7ea8799a939540346673bd0` | `03aed2ccac8a6e10aeab1ba6a698ddd176adb695db1ed8d1ede3b2f037660c9a` | 600 frames, complete; salud estable |
| Ash vs Kim | `1aaf73508ec8fc42da3d4b0eeeac49111be96ba88dc23a84dd589b007958b822` | `5f0c44089fcb74749703c0887a40f6316b4afc3a277a0c75de4713f84cdd2e02` | 600 frames, complete; salud estable |

Las trazas de los cuatro casos contienen los eventos de arranque/navegación
(`boot`, `input`, `order_transition`, `order_state`, `ready`) y las 600 muestras
de pelea. Falta una captura dedicada de attract, KO y transiciones entre rondas;
las secuencias de combate incluidas tampoco prueban que cada nombre corresponda
al tipo de contacto esperado.

Estado del corpus base para F0: arranque y navegación hasta selección/versus
capturados; el escenario llamado hit tiene una captura determinista reutilizable,
pero su outcome tampoco se considera validado. Block y whiff tienen escenarios
candidatos ejecutados, pero no se aceptan como outcomes hasta observar
contacto/guardia y salud/estado congruentes. Attract, KO y transiciones de ronda
siguen pendientes de captura. Por tanto, este corpus fija entradas, trazas y
faltantes reproducibles; no es todavía el corpus de aceptación de gameplay.

Dos ejecuciones de 600 frames con los mismos commits, ejecutable, UNI, seed 1,
flash inicial, escenario y rango UNI (89–90) produjeron los mismos SHA-256 de
traza NDJSON (`e45d2fec1efd0d2a0486783f5ae4b789efcc1aefe37b942ee4cb652df02a8814`),
RAM (`09ff08ad08baf6600894ca006ffcd379d4d5557f2b3cf7f4a0a443edaf83dc54`),
VRAM (`751a42f415e2f93f7b929493e5b81d94eaae3983b26ee432b9a79170781337c6`) y
flash final (`8921df7494b7ccf614405162881755ec5463a7bed8f8d8bc349c9d3a9a5e951c`).
Los dos fixtures coinciden en los datos del actor `0x8C19711C`, frame 6058, y
las cinco secciones; el hash del metadata completo cambia solo por las rutas
temporales incluidas en el comando.

## Verificación F1/F2 realizada en este bloque

El replay del fixture dio `RESULT PASS comparisons=38400 skipped=1`: compara
retornos, lecturas/escrituras externas (orden, ancho y valor) y estado del
objeto. El único skip explícito es `uni_interp_forward_object`: la llamada a
`0x8C079A54` no retornó con este actor de prueba. Se hicieron tres pruebas de
fallo sembrado; divergencias en retorno, traza de escrituras y estado final
produjeron `RESULT FAIL` en los tres casos. El replay valida el arnés para el
dominio capturado, no las referencias externas que no están en el fixture.
La segunda captura también dio `RESULT PASS comparisons=38400 skipped=1` con
exactamente el mismo fixture lógico.

Se rechazaron fixtures con longitud de objeto incorrecta, hex inválido, rango
RAM fuera de límites, sección duplicada, entero de sección con overflow,
secciones solapadas o sección requerida ausente. El exportador también rechazó
metadata con hash alterado, mapping duplicado y mapping faltante en el frame
del actor.

La captura repetida sí contiene snapshots `object` y el exportador la acepta.
Las dos corridas dieron los mismos eventos, memoria, flash y fixture de actor.
El fixture contiene las cinco secciones y sus mappings del mismo frame. La matriz Sec10
ejercitó 3.584 casos y alcanzó los 13 destinos configurados; esto amplía la
regresión de callbacks, pero no cierra la cadena completa de scripts.

La inspección de `0x8C079A54` mostró mutaciones de nodos vecinos `+0x14/+0x18`,
una rama centinela en `+0x20` y una llamada a `0x8C079CB4`. El modo opcional
`KOFXI_DIAG_079A54=1` registró 200.000 instrucciones, reanudando en
`0x8C079E5A`; la repetición muestreada de PC/estado fue 2 veces y
`next_event` siguió en `UINT64_MAX`, así que no hay evidencia de espera por
IRQ en esta ejecución. El actor de prueba tiene `object+0x10 = 0x036602A0` y
`object+0x20 = 0`; `0x8C079A54` pasa ese valor a `0x8C079E08`, cuyo ASM recorre
una lista enlazada hasta encontrar `param-8`. El PC quedó en el recorrido
`0x8C079E34–0x8C079E5A`, lo que indica que el valor de prueba no está en la lista
que tiene la RAM del harness. Es evidencia de estado de heap/lista incompleto o
de tipo de argumento incorrecto; no demuestra que el scheduler sea necesario.
El skip se mantiene hasta obtener el nodo y las referencias globales reales.

## Deuda registrada para las fases siguientes

- Completar ABI y llamadas pendientes función por función; los estados desconocidos
  se conservan como `null`.
- Corpus de aceptación pendiente: validar hit/block/whiff por sus resultados,
  y capturar attract, KO y transiciones entre rondas. Las limitaciones y las
  corridas candidatas están descritas arriba; no se cuentan como outcomes.
- La receta de ROM y build desde un checkout nuevo está comprobada en el clon
  aislado `/tmp/kofxi-clean-checkout`; hashes, opciones, build y regresiones
  están arriba.
