# R05: frentes medidos de optimización en Windows

> Subplan de R05. Detalla cinco investigaciones acotadas de rendimiento. El
> [plan maestro](plan-maestro-decomp-port.md) fija el orden global R01–R05 y la
> aceptación; este documento no mantiene una prioridad independiente. No cambia
> el orden guest ni declara fullspeed.

**Estado: abierto (28-oct-2026). Frentes A (`write32`) y B (`decode_texture`)
ejecutados con evidencia negativa; C (overrides kernel) cerrado con contrato
documentado y sin sobrescribir ejecución; D (ARM7/DSP) cerrado con evidencia:
espera cooperativa del guest y modelado obligatorio de audio, sin optimización;
y E (stores directos a RAM del código emitido, parche `0061`) medido con pareja
intercalada: **−7,9 % de tiempo host, palanca aceptada y conservada**, con
equivalencia guest intacta.** El frente
precedente —costo de excepciones C++/SEH— cerró con la
[puerta no superada](plan-investigacion-excepciones-cpp-windows.md)
y no tocó el runtime.

## Punto de partida

Baseline reproducible del [informe R05 del 27-oct](../research/runtime/r05-windows-performance-baseline-2026-10-27.md):
632 frames de juego libre (10,534 s guest), build `45087539…`, Immediate + linear
como control opt-in. Perfil de IP Windows (5964 muestras, instrumentada, no usada
para tiempos):

| Costo | Muestra | Nota |
|---|---:|---|
| `ntdll.dll` | 29,8 % | Espera, scheduling y presentación; por sí solo no es trabajo del guest. |
| Código guest traducido | 19,5 % | Incluye helpers inlineados. |
| Memoria fuera de línea | 13,1 % | Incluye `write32`; las categorías se solapan. |
| `decode_texture` | 7,43 % | Decodificación de texturas del renderer. |
| `DcMemory::write32` | 7,26 % | Hoja rápida (parche 0036) más ruta lenta deliberada. |
| Guest `0x8C03C6E4` | 6,74 % | Rutina de contexto/scheduler del kernel. |
| `Arm7::step` | 6,17 % | Núcleo de audio ARM7. |
| DSP (mixer) | 5,32 % | AICA. |
| Guest `0x8C022EE8` | 3,64 % | Rutina de kernel, por identificar. |

Son muestras de IP sin stack: incluyen espera y helpers inlineados, no son
tiempos exclusivos ni causalidad. La barra de comparación es la **dispersión
control** medida para el tramo corto: mediana 92,04 s en 5 200 frames, spread
3,40 % (90,78–93,91 s). Un cambio solo se conserva si su efecto aislado se separa
de esa dispersión y la fidelidad queda intacta.

## Reglas invariantes (aplican a los cinco frentes)

1. Sin reemplazar fallos, side effects ni mensajes por valores silenciosos; sin
   `/EHs-c-` ni desactivar excepciones globalmente.
2. No alterar orden guest, ciclos, polls/IRQ, lecturas/escrituras, accesos a
   dispositivos, audio ni condición de fallo observable.
3. Cambio local, separado y reversible: un parche `recomp/patches/00XX` por
   experimento; no combinar con renderer, audio, flags de build ni otras
   optimizaciones.
4. Los parches se aplican a `build/<preset>/boot_tree`; el submódulo fijado no se
   edita. Toda ruta nueva tocada se añade a `_patched_files` en `recomp/CMakeLists.txt`.
5. Toda corrida de tiempo usa build Release, Immediate + linear, `scale=1`, audio
   habilitado, sin `--unthrottled`, perfilador ni capturas; saves aislados en
   `artifacts/`. Las corridas instrumentadas sirven para conteos, nunca para
   tiempos de producción.
6. Al cerrar un frente: actualizar el plan maestro, enlazar el informe fechado y
   dejar R05 abierto salvo que se cumplan las puertas de plazos/audio del maestro.

## Frente A — Desglose diagnóstico de `write32`

**Pregunta.** ¿Qué le queda por optimizar a `DcMemory::write32` después del
parche 0036, que ya convirtió el store común de RAM en hoja (`memcpy` acotado,
sin marco de pila ni recorrido CCN/UTLB, con [5,1–10,7 % menos tiempo host](../research/runtime/write32-performance-windows-2026-10-22.md))?

Hipótesis: la mayoría de las llamadas en juego normal ya toman la hoja y la ruta
lenta restante corresponde a MMIO/registros/SQ/CCN, que no se pueden suprimir.
Si es así, `write32` está agotado como palanca y la muestra de 7,26 % es el
precio de la hoja, no un desperdicio.

**Método.** Contador diagnóstico reversible que clasifica cada `write32`:

- hoja rápida (RAM con observers/journal/hash/watch desarmados);
- ruta lenta por motivo: UTLB asociativa (`0xF6000000` bit 0x80), UTLB addr/data,
  CCN (`0xFF000000`), store queue (P4 `0xE0..`), MMIO de área 0/P4, VRAM/OCRAM/
  flash/AROM, RAM observada (hash/watch/journal armados) y no mapeada.

Se activa con variable de entorno (p. ej. `KOFXI_WRITE32_STATS=1`) y vuelca un
resumen al salir. Con la variable apagada el binario debe comportarse igual que
la base.

**Puerta de decisión.** Si ≥ 90 % de las llamadas ya son hoja y la ruta lenta es
casi toda MMIO/registros/SQ, cerrar A con evidencia negativa: no hay no-op de
memoria viable y se prioriza el frente siguiente. Si aparecen escrituras
redundantes frecuentes en RAM (mismo valor reescrito antes de leerse), registrar
la tasa como **hipótesis de trabajo**, no como cambio aceptado: probar
equivalencia exige traza de lecturas/DMA y timing de IRQ.

**Verificación.** Instrumentado solo para conteos. Repetir un replay corto con la
variable apagada y exigir estado guest/eventos/WAV/flash idénticos a la base;
`git diff --check`; regresiones `kofxi.devices`/`kofxi.resume`.

**Salida.** Informe fechado con la tabla de clasificación, receta, hashes y
límite explícito (un replay, dominio de menú corto). Decisión: palanca agotada o
candidata a investigación de redundancia.

**Ejecutado (27-oct-2026).** Contador `DREAM_WRITE32_STATS` (parche
`0054-write32-split-stats.patch`, off por defecto) sobre el replay corto:
**88,66 % hoja rápida; 11,34 % ruta lenta, y 93,98 % de esta es el área de store
queue**; `ram_observed = unmapped = ocram = 0`. La instrumentación es inerte con
la variable apagada (eventos/flash/WAV idénticos y línea a línea contra la
grabación fuente). **Frente A cerrado con evidencia negativa: no hay no-op de
memoria viable.** Candidato futuro (no aceptado): camino rápido para el área de
store queue, sujeto a medición aislada. Evidencia y límites:
[desglose diagnóstico de `write32`](../research/runtime/r05-write32-split-stats-2026-10-27.md).

## Frente B — Redundancia en `decode_texture`

**Pregunta.** ¿Cuántas decodificaciones de textura del renderer son de una fuente
que no cambió desde la última decodificación de la misma entrada?

Contexto: la reutilización de scratch (`0052`) se ensayó y se retiró por no medir
mejora; la invalidación por bytes de fuente ya existe
(`0039-texture-source-byte-invalidation.patch`). Falta saber **cuánto** trabajo
es redundante antes de volver a tocar el camino de decodificación.

**Método.** Contador diagnóstico (env-gated) de llamadas a `decode_texture`
clasificadas en: fuente sin cambios respecto de su clave de caché vigente,
cambio real de bytes, y no cacheable. No altera la salida ni el orden.

**Puerta de decisión.** Si la fracción redundante es marginal, cerrar B con
evidencia negativa y no reintentar scratch/caché. Si es alta, medir un candidato
local de reutilización por bytes de fuente **separado** del de A y del de C.

**Verificación.** `kofxi_texture_cache_tests`; parejas de replay con el mismo
input comprobando campos de estado, WAV y flash; captura de una escena
representativa para descartar cambio visual; `git diff --check`.

**Ejecutado (27-oct-2026).** Contador `DREAM_TEXTURE_STATS` (parche
`0055-texture-decode-stats.patch`, off por defecto) sobre el replay corto con
ventana: de **122 750 decodificaciones solo 402 (0,33 %) fueron redundantes** y
110 287 (89,85 %) reflejan cambio real de bytes. La fuente de refrescos es el
seguimiento de VRAM (`invalidate_changed_vram`: 118 737 entradas sucias en 4 882
llamadas); `invalidate_range` = 0 y cambios de paleta = 148. La instrumentación
es inerte con la variable apagada (eventos/flash/WAV idénticos y línea a línea
contra la grabación fuente). **Frente B cerrado con evidencia negativa: no hay
redundancia explotable; no procede caché por contenido.** Evidencia y límites:
[redundancia de `decode_texture`](../research/runtime/r05-texture-decode-redundancy-2026-10-27.md).

## Frente C — Override en C de `0x8C03C6E4` y `0x8C022EE8`

**Pregunta.** Las rutinas guest `0x8C03C6E4` (6,74 %) y `0x8C022EE8` (3,64 %)
dominan el perfil; ¿son lógica recuperable con contrato dirigido o son el bucle
de contexto/scheduler (script de `0x8C03C6A4`, ver [`docs/recomp/performance.md`](../recomp/performance.md))
cuya semántica y temporalidad deben conservarse exactamente?

Es el mayor lever único (~10,4 % atribuido) y el de mayor esfuerzo y riesgo.

**Método.** En orden:

1. Recuperar el cuerpo de cada dirección desde el manifiesto/inventario y trazar
   sus dependencias y callers (igual que lotes R01/A029).
2. Determinar si el tiempo de IP es ejecución real o espera/poll (comparte la
   pregunta con el frente D). Si es espera cooperativa observable, no se suprime.
3. Escribir el cuerpo en C solo si existe contrato dirigido: mismo resultado por
   frame, mismos ciclos, polls/IRQ y accesos.
4. Integrar de forma opt-in con corpus de replay y comparador de accesos/estado.

**Puerta de decisión.** Un override solo se conserva si el diferencial
dirigido (RAM/status/accesos ordenados emitido-vs-C, ciclos e IRQ pertinentes) y
el replay con la función en C confirman equivalencia. Omitir ciclos puede alterar
RAM de partículas aunque el combate parezca idéntico (precedente A033). Si la
rutina resulta ser el callejón de conmutación de contexto, cerrar C con contrato
documentado y sin suprimir ejecución.

**Verificación.** Diferencial de accesos/estado; replay con entradas C
confirmadas; pruebas de regresión de CPU/runtime; sin retirar bridges no
justificados; `git diff --check`. No presentar un PASS del mismo runtime como
equivalencia SH-4 independiente.

**Ejecutado (27-oct-2026).** Recuperadas por completo ambas rutinas desde el
código emitido. Son el **callejón de conmutación de contexto y despacho de
tareas del kernel guest**: `0x8C03C6E4` guarda/restaura contexto (registros,
banco, FPU, store queue) y termina en `rte`; `0x8C022EE8` recorre la tabla de 16
handlers `0x8C13D48C` y los invoca con `jsr` indirecto. Conteo con la sonda UNI
(`KOFXI_UNI_TRACE_CALLS`, sin parche nuevo) sobre 5 200 frames: **16,28 M entradas
de cada una (~3 318/frame)**, siempre desde un único PC llamante en el scheduler
(`0x8C023086` y `0x8C02326C`). El perfil de host reparte las muestras por 295 y
85 offsets distintos sin instrucción caliente (máx. 13): **trabajo de línea
recta, no bucle de espera**. Una sola rama hacia atrás por rutina y acotada a 16
iteraciones. La corrida con la sonda es byte a byte idéntica al control sin sonda
(eventos/flash/WAV), `git diff --check` limpio; no se añadió parche ni se tocó el
submódulo. **Frente C cerrado con contrato documentado y sin sobrescribir
ejecución:** no hay contrato dirigido (un cuerpo en C tendría que reproducir
escrituras ordenadas de contexto, pila guest, indirectas, ciclos y semántica de
`rte`/retorno no local; la ruta redundante de RTE ya está cubierta por `0023`). No
se suprime ni sustituye nada. Evidencia y límites:
[conmutación de contexto del kernel](../research/runtime/r05-kernel-context-switch-2026-10-27.md).
Nota no aceptada: un intento futuro debería reducir el *número* de
conmutaciones conservando la semántica, no reescribir el guardado/restauración.

## Frente D — ARM7 y DSP: ¿espera del guest o costo del host?

**Pregunta.** `Arm7::step` (6,17 %) y el mixer/DSP (5,32 %) suman ~11,5 %.
¿Corresponde a espera ocupada del guest sobre registros AICA (intocable, es
comportamiento observable) o a coste de modelado del host reducible sin cambiar
lo que el guest observa?

**Método.** Contadores de actividad (env-gated) en `Arm7::step` y en el bucle del
mixer: fracción de pasos que cambian registros/memoria de audio frente a los que
solo releen estado sin efecto neto; tratamiento del avance de reloj en
`on_device_access`. No se toca la salida PCM ni el orden de acceso.

**Puerta de decisión.** Si el tiempo es espera/poll gubernamental del guest,
cerrar D con evidencia y no optimizar. Si hay trabajo de host sin efecto
observable y un cambio local reversible lo demuestra equivalente (PCM, flashes,
eventos idénticos), proponerlo como parche separado. La aceptación de audio
físico sin cortes sigue siendo puerta del plan maestro.

**Verificación.** WAV byte a byte, hash de escrituras, flashes finales y campos
de estado por frame; regresiones; `git diff --check`.

**Ejecutado (27-oct-2026).** Instrumentados ARM7 (parche `0056`,
`DREAM_ARM7_STATS`) y mixer (parche `0057`, `DREAM_MIXER_STATS`), ambos
env-gated y de solo lectura y sin cambiar `arm7.h` ni el tamaño de `Arm7`. Sobre
5 200 frames: el ARM7 ejecuta 250 294 950 instrucciones (65,4/muestra) por el
presupuesto fijo de **512 ciclos por muestra**; su actividad está en un **bucle
de sondeo en `0x194`** (2 051 806 iteraciones, 122,0 instrucciones cada una) que
sondea el registro AICA `0x2808` y compara punteros de anillo en son RAM, con
**95,1 % de lecturas a RAM y 4,9 % a registros** y solo 3,3 % de pasos con
escritura: **espera cooperativa del guest, no suprimible** (cambiaría ciclos y
lecturas). El mixer tiene **3,98 de 64 canales activos**; el bucle de canales es
**2,0 %** del host y el DSP de 128 pasos **8,2 %** (activo en el 99,2 % de las
muestras; las ranuras NOP actualizan `ACC`, no omisibles). El candidato "omitir
canales inactivos" queda acotado por 2,0 % (< dispersión control 3,40 %): **no
medible, no se conserva**. Corridas byte a byte idénticas al control
(eventos/flash/WAV/14 keyframes, línea guest y AICA), `kofxi.devices` y
`kofxi.resume` 2/2 PASS, `git diff --check` limpio. Evidencia y límites:
[actividad del ARM7 y del mixer/DSP](../research/runtime/r05-arm7-dsp-activity-2026-10-27.md).

## Frente E — Store directo a RAM desde el código emitido (fast-writes)

**Pregunta.** El emisor etiqueta **todos** los stores con su PC
(`m.writeN_at(pc, …)`, parche `0019`); en el código emitido de KOF XI hay
39 321 `write32_at` y **cero** `m.write32(`. Hasta ahora `write32_at` hacía
`WritePcScope` + llamada virtual a `DcMemory::write32`, que entra en la hoja RAM
de `store<T>()`. ¿Cuánto de esa franja de memoria fuera de línea (13,1 % del
perfil; `write32` 7,26 %) es sobrecarga de despacho/llamada evitable sin tocar lo
observable?

**Método.** Un parche local, separado y reversible
(`recomp/patches/0061-fast-main-ram-writes.patch`): dentro de `write32_at`, un
camino directo cuando el store cae en RAM principal
(`std::memcpy(fast_write_ram_ + (addr & 0x00FFFFFFu), …)`).
`DcMemory::enable_fast_writes()` arma `fast_write_ram_` a `ram_.get()` **sólo
si** no hay observación de stores activa (`!on_ram_write && !journaling &&
!tracing_writes()`), y se llama en `boot_main` una vez configurados todos los
observadores. Con cualquier observador armado el puntero queda en `nullptr` y
`write32_at` ejecuta exactamente la ruta original.

**Puerta de decisión.** Conservar el cambio sólo si el efecto aislado supera la
dispersión control (3,40 %) y la equivalencia guest (eventos/WAV/flash) es
byte-idéntica. Si no se separaba o tocaba fidelidad, retirar el parche sin
dejarlo en el árbol.

**Verificación.** Dos binarios congelados (sin y con `0061`) en pareja
**intercalada B-A-B-A** en la misma sesión, comparando contra la dispersión de la
propia pareja; equivalencia guest, flash, WAV y keyframes byte a byte contra el
control del 27-oct; `kofxi.devices`/`kofxi.resume`; reproducir `boot_tree` contra
el staging canónico; `git diff --check`.

**Ejecutado (28-oct-2026).** Pareja intercalada en 5 200 frames (ventana
Immediate + linear, `scale=1`, audio):

| Binario | Host (s) | ms/frame | Guest/Host |
|---|---:|---:|---:|
| sin `0061` (`cb72489b…`) | 107,54 / 108,20 | 20,68 / 20,81 | 0,804 |
| con `0061` (`07f631a9…`) | **99,19 / 99,47** | **19,08 / 19,13** | **0,873** |

**Efecto: −7,9 % de tiempo host (−1,64 ms/frame; +8,6 % de rendimiento
guest/host)**, uniforme en p50/p95/p99; dispersión de la pareja 0,62 %/0,28 %,
muy por debajo del efecto y de la dispersión control (3,40 %). Las 9 corridas de
hoy dieron salidas **byte-idénticas** (`events.ndjson`, `replay-audio.wav`,
`console-flash-final.bin`, keyframes) y coincidentes con el 27-oct; `kofxi.devices`
y `kofxi.resume` 2/2 PASS; `git diff --check` limpio; `boot_tree` reproducido byte
a byte contra el staging canónico (29/29). **Frente E aceptado y conservado.** No
cierra R05: la corrida queda en 0,87× real (4 548 de 5 199 intervalos sobre el
plazo guest), no es aceptación fullspeed ni equivalencia SH-4 independiente.
Evidencia y límites:
[stores directos a RAM](../research/runtime/r05-fast-ram-writes-2026-10-28.md).
Nota no aceptada: acelerar también `write8_at`/`write16_at`/`write_pair` y el área
de store queue queda como candidato sujeto a medición aislada.

**Extensión a 8/16 bits ensayada y retirada (28-oct-2026).** El parche `0062`
extendió el mismo camino rápido a `write8_at`/`write16_at` (14 115 sitios). La
pareja intercalada B-A-B-A dio un efecto **nulo** (+0,02 %, dentro de la
dispersión intra-pareja 0,07 %/0,63 %), coherente con el perfil, donde
`DcMemory::write8` + `write16` sumaban 0,66 % de las muestras frente al 10,06 %
de `write32`. El parche se **retiró** de `recomp/patches`; el árbol vuelve al
estado con `0061` solo. Evidencia:
[extensión 8/16 bits](../research/runtime/r05-fast-ram-writes-816-2026-10-28.md).

**Escaneo de VRAM restringido a páginas vivas ensayado y retirado (28-oct-2026).**
El perfil posterior a `0061` mostró que el bucket `vcruntime140` era **`memcmp`**
(función `0x01da00–0x01dac7`, **5,46 %** del host) llamado por
`TextureCache::invalidate_changed_vram()`, que recorre los 8 MB de VRAM en páginas
de 4 KB cada frame. El parche `0063` restringió el escaneo a las páginas que alguna
entrada viva decodifica (con `adopt_texture_source` al decodificar). Dos sesiones
independientes de pareja intercalada B-A-B-A dieron **−1,68 %** y **−1,04 %**
(pareado n=5: −1,34 %, t = −0,96), dentro de la dispersión control (3,40 %) y de la
intra-brazo (hasta 7,9 %): **no separable**. El perfil confirma que el lever sí
elimina CPU (`memcmp` 5,46 % → 2,49 % del host, residuo del `memcmp` por solape de
`0039`), pero no se traduce en tiempo host separable. **Retirado**; el árbol vuelve
a `0061` solo. Fidelidad intacta (guest y 4 881/4 881 huellas de render idénticas).
Evidencia:
[escaneo de VRAM](../research/runtime/r05-texture-scan-live-pages-2026-10-28.md).

**Bit spreading en `twiddle_index` ensayado y retirado (28-oct-2026).** El parche
`0064` sustituyó para dimensiones potencia de dos el bucle de intercalado de bits
por shifts/máscaras, dejando el algoritmo original como fallback. La fórmula
coincidió con el original en 85 243 coordenadas válidas (dimensiones hasta
512×512); build, staging 30/30 y pruebas 3/3 PASS. La pareja B-A-B-A dio −1,72 %
de host aparente, pero la dispersión intra-brazo fue 5,98 %/8,51 %, mayor que el
efecto y las barras de control (3,40 % headless; 1,45 % ventana): no separable.
El parche se retiró. Informe:
[bit spreading de twiddle](../research/runtime/r05-twiddle-bit-spread-2026-10-28.md).

## Orden, dependencias y paralelismo

| Orden | Frente | Coste | Por qué en este orden |
|---|---|---|---|
| 1 | A · desglose `write32` | Bajo/medio | Barato y decisivo: cierra o abre la línea de memoria sin cambiar comportamiento. |
| 2 | B · redundancia `decode_texture` | Medio | Mide antes de reintentar un camino ya retirado por no mejorar. |
| 3 | C · overrides kernel | Alto | Mayor lever; depende de saber si el cuerpo es lógica o espera. |
| 4 | D · ARM7/DSP | Medio | Caracteriza ~11,5 %; informa a C (misma pregunta trabajo-vs-espera). |
| 5 | E · stores directos a RAM | Medio | Lever de memoria factible tras cerrar A como no-op; medido con pareja intercalada. |

D puede ejecutarse como diagnóstico junto a A/B porque ambos son contadores
reversibles. C no debe empezar antes de que D o el análisis estático aclaren si
`0x8C03C6E4`/`0x8C022EE8` son bucles de espera. E se midió después de A–D, cuando
el frente A ya había descartado el no-op de memoria y quedaba por explotar la
sobrecarga de despacho del store de RAM.

## Evidencia que debe dejar cada frente

Un informe fechado en `docs/research/runtime/` que enlace esta receta y guarde:

- hash de build, input, ROM/flash, equipo, comandos y entorno;
- clasificación/contadores medidos y el overhead del método;
- dos o más corridas no instrumentadas antes/después con percentiles y dispersión;
- comparación de estado guest/eventos, WAV y flash en el dominio exacto;
- regresiones ejecutadas y `git diff --check`;
- decisión explícita: optimización aceptada, descartada o hipótesis no confirmada;
- límites del dominio (frames, escena, hardware) sin generalizar a todo el juego.

Al cerrar o bloquear un frente, actualizar el plan maestro y `docs/plans/README.md`.
No cambiar estados del inventario de funciones por una medición de rendimiento.

## Límites

- El perfil y los tiempos provienen de un tramo libre de 632 frames y de un
  control de 5 200 frames, no de combate, sesión completa ni aceptación F3.
- Las muestras de IP no son tiempos exclusivos; las categorías se solapan.
- Este documento no autoriza a suprimir ejecución guest, audio, MMIO, IRQ,
  accesos ni trabajo de texturas.
- R05 sigue abierto: ningún frente aquí cierra fullspeed ni sustituye la
  referencia CPU independiente de R04.
