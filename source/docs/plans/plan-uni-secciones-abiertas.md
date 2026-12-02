# Plan para cerrar las secciones abiertas de UNI

> Detalle técnico del frente UNI. El [plan maestro](plan-maestro-decomp-port.md)
> consolidado al 24-oct fija el estado y las prioridades globales. E/helper ya
> tienen contratos dirigidos; queda aceptación runtime. Los siguientes pasos
> citados en los cortes anteriores no se reabren automáticamente.
>
> **Actualización 2026-11-05:** el manifiesto vigente tiene 3791 direcciones y
> 0 tamaños desconocidos; este documento conserva el corte técnico del 23-oct.
> Cifras y reconciliación en el [informe](../reports/reconciliacion-inventario-0c6338-2026-11-05.md).

Jerarquía documental actualizada: 2026-10-28 (corte estático de tablas de
despacho y lote opt-in de los destinos observados); cortes técnicos detallados:
2026-10-28, 2026-10-23, con E/helper
actualizado en el plan maestro. El objetivo es cerrar, para Ash y después para el
corpus, las preguntas que todavía impiden describir el flujo completo
`acción → datos auxiliares → script → animación → efecto runtime`. “Cerrar”
significa tener un parser, una prueba reproducible y una evidencia de consumo
runtime o una conclusión negativa. Un nombre plausible sin consumidor no cuenta
como resolución.

## Corte actual — 2026-10-28: el universo son tres tablas, no dos

Corrección de universo y respuesta a la contradicción C/D del corte del 23-oct.
El material anterior hablaba de **dos** tablas de 16 slots y **29** destinos
únicos; la revisión estática sobre la ROM original y la traza de llamadas ya
existente demuestra que hay **tres** tablas consecutivas y **33** destinos:

| Tabla | Dirección | Índice | Quién la recorre |
|---|---|---|---|
| extras | `0x8C12A7E0` | nibble de `xflags` (`state+0x10`) | `uni_decode_animation` (`0x8C082D78`) y el envoltorio `0x8C084038` |
| extras' | `0x8C12A820` | campos de 2 bits de la palabra `+14` del registro | `0x8C08A000` |
| primary | `0x8C12A850` | `descriptor+0x18` / tipo | `uni_decode_animation`, `uni_8C084E28`, `0x8C08A000` |

Consecuencias concretas:

- Las **8728** llamadas a C (`0x8C084C14`) y **464** a D (`0x8C084C2E`) que
  contradecían el censo de nibbles (cero para 8–F) **no** entran por el nibble de
  `xflags`: salen de `0x8C08A36C`/`0x8C08A38A`, sitios `computed_indirect` dentro
  de `0x8C08A000`, por la tabla extras' `0x8C12A820` slots 0/1. El analizador
  del 23-oct sobre-atribuía esas llamadas a «low/12» porque agrupa por dirección
  destino sobre las dos tablas que conocía.
- **E/F** viven en esa misma tabla (slots 2/3), que el corpus **sí** despacha;
  quedan alcanzables por estructura aunque sin observación. E no está en los
  nibbles de `xflags`.
- **8/9/A/B** solo existen en `0x8C12A7E0` (slots 8–B); su único camino es el
  nibble de `xflags` (corpus 0–7) o el envoltorio `0x8C084038`, invocado con
  constantes `{1,3,4,6}` en sus llamadas directas. Sin camino con corpus ni con
  constante estática; **no se declaran muertos**.
- Ya tienen corpus y cuerpo: el **noop extras/0** (`0x8C08394C`) y los
  **primary observados** (`0x8C084E7C`, `0x8C084E96`, `0x8C084F4A`,
  `0x8C08506C`, `0x8C085234`). Registrados opt-in y aceptados en este corte.

**Traza ampliada (28-oct).** Una corrida nueva que añadió a `KOFXI_UNI_TRACE_CALLS`
los 4 destinos que faltaban de `0x8C12A820` (33 declarados, `KOFXI_C_FUNCS=none`)
deja **17/33 observados**: `0x8C084DC0` (4364) y `0x8C084DDA` (232) **se ejecutan**
desde `0x8C08A2F4`, y `0x8C084DF4`/`0x8C084E0E` siguen en cero ya instrumentados.
Los conteos de los 15 destinos previos no cambian (0 discrepancias). Los dos
nuevos **no tienen cuerpo C** (ausentes del manifiesto), así que E/F y estos dos
requieren lifting previo antes de poder registrarse.

**Lote opt-in (28-oct).** Los seis destinos con cuerpo y corpus de arriba se
registran como override opt-in (cuerpos `_regs` transcritos del código emitido)
y se **aceptan**: la candidata da `entries == returns > 0` en los seis y los
hashes de `events.ndjson`, `uni-probe/events.ndjson`, WAV y flash final son
idénticos a control y a la referencia (0 frames y 0 destinos discrepantes),
con `kofxi.devices`/`kofxi.resume` 2/2 y `git diff --check` limpio. Inerte en
arranque por defecto; no es mejora medida.
[Informe y receta](../research/runtime/r03-uni-observed-optin-2026-10-28.md).

El **corte de alcance** es solo lectura (no registra cuerpos ni acredita
aceptación); el **lote opt-in** de arriba es una aceptación aparte. Réplica,
mapa de slots, receta y límites:
[alcanzabilidad del despacho extra](../research/runtime/r03-uni-dispatch-reachability-2026-10-28.md),
enumerador `scripts/enumerate_uni_dispatch_tables.py` y evidencias
`artifacts/r03-dispatch-tables-2026-10-28.json` y
`artifacts/r03-dispatch-tables-extended-trace-2026-10-28.json`.

## Corte histórico — 2026-10-23

Último corte: extras 1–7 y C/D aceptados opt-in, solos y compuestos en el
corpus Duck/Gato. Ghidra mide los 29 destinos únicos de las dos tablas de
16 slots; la traza completa observa 15 destinos. El inventario tiene 3753
direcciones, 3750 tamaños conocidos, 311 C y 212 comparadas; nueve aceptaciones
explícitas por corpus. El 6 y su callee pasan el contrato vivo de registros,
stack y MMIO (1904 casos), IRQ (432) y seis retornos no locales. Se documentó
una diferencia de calendario de polls entre intérprete y recompilador, todavía
sin comparación independiente con hardware/Flycast.
Los extras 8/9/A/B/F conservan contratos dirigidos sin aceptación por partida.
D pasa ahora 3072 casos FPU/memoria y 4608 IRQ, además de su replay individual
y compuesto con 1–7/C. E y su helper requieren contrato FPU y lecturas rápidas.
Siguiente: resolver E/helper, ampliar cobertura de los extras restantes
y aceptar noop/tabla primaria. Quedan tres tamaños y reconciliación global.
Ver [contratos e integración C/D](../research/runtime/uni-aux-c-d-integration-2026-10-23.md),
[cobertura](../research/runtime/uni-full-dispatch-coverage-2026-10-23.md)
y [medición](../research/runtime/uni-extra-ghidra-bodies-2026-10-23.md).

### Cortes anteriores

Actualización posterior: el nibble 4 también tiene C y aceptación opt-in,
individual y compuesto con 1/5. Las pruebas confirman primer s16 ×256 y segundo
×16. Se corrigieron cinco entradas de tabla ausentes del inventario, sin asignar
tamaños Ghidra inventados. El siguiente cuerpo es el nibble 3; siguen abiertos
los demás consumidores y secciones de este plan.
Ver [nibble 4 e inventario](../research/runtime/uni-nibble4-integration-2026-10-23.md).

El censo estructural de 43 UNI no cierra sus consumidores ni todos sus campos.
En los extras de Sec10, los handlers 1 y 5 ya tienen cuerpos C con contrato de
registros/stack, memoria etiquetada, IRQ y aceptación opt-in en el replay
Duck/Gato. Son dos handlers de una familia, no dos archivos UNI completados.
Ver [nibble 1](../research/runtime/uni-nibble1-integration-2026-10-23.md),
[nibble 5](../research/runtime/uni-nibble5-integration-contract-2026-10-22.md) y
[cobertura de los siete](../research/runtime/uni-extra-handler-coverage-2026-10-23.md).

Siguientes cuerpos de esta familia: nibble 4 y después 3, ambos con modos 1/2
observados. Nibble 6 modo 2 necesita cobertura adicional. Siguen pendientes el
intérprete Sec4 y callees, consumidores de Sec2/3, selectores Sec6–9, flags/escalas
Sec10 y composición gráfica Sec11–20/22. La prioridad CPU/fullspeed sigue en el
[plan de Windows](plan-cpu-fidelidad-fullspeed-windows.md).

## Plan de fases conservado — 2026-09-23

### Objetivo inmediato

Explicar las animaciones de Sec10 que no aparecen en la cadena principal
`actionID → Sec5 → Sec4 → Sec10`. En los personajes comparados, entre 65% y 70%
de las animaciones quedan fuera de esa ruta. La hipótesis prioritaria es que
entran mediante Sec1, Sec3 y Sec17 a través de la Character Descriptor Table.

### Fase 0 — Preparar una base reproducible

1. Usar Ghidra como fuente principal para resolver límites de función, xrefs,
   llamadas indirectas y tablas de punteros.
2. Mantener el desensamblado lineal sólo como índice auxiliar; no usarlo para
   nombrar funciones cuando atraviesa pools de literales.
3. Recuperar o generar un nuevo framecap de Flycast, porque el framecap
   histórico que demostró 142/142 rutas no está disponible en este checkout.
4. Conservar para cada hallazgo: archivo UNI, sección, offset, función Ghidra,
   captura runtime y nivel de confianza.

### Fase 1 — Sec1/Sec3/Sec17 y animaciones huérfanas

Esta es la prioridad principal.

1. Levantar en Ghidra los getters y callers de la Character Descriptor Table:
   Sec1 en `+0x00`, Sec3 en `+0x24` y Sec17 en `+0x38`.
2. Confirmar si Sec3 y Sec17 usan exactamente el mismo algoritmo de dos niveles
   que Sec1: `base + tabla_offsets[índice]`.
3. Capturar en Flycast el subíndice seleccionado durante acciones normales,
   especiales, intros, poses de victoria, tag y objetos auxiliares.
4. Comparar cada índice observado con las entradas de Sec1/Sec3/Sec17 y con
   los animID huérfanos de Sec10.
5. Promover una ruta sólo cuando exista coincidencia estática y lectura runtime
   positiva; las coincidencias por rango quedan como candidatas.

**Entregable:** mapa `selector → sección → entrada → animID`, con JSON,
Markdown y una prueba que reproduzca al menos una animación actualmente huérfana.

### Fase 2 — Sec4/Sec5/Sec6/Sec8

1. Resolver los argumentos de `A001`, `A01A`, `A01B`, `A01C`, `A024` y `A02C`.
2. Seguir las entradas de Sec4 que no tienen enlace desde Sec5.
3. Confirmar si Sec6 y Sec8 son bytecode ejecutable o tablas auxiliares que
   sólo comparten la firma de `A0xx`.
4. Capturar el cursor runtime de Sec4/Sec6/Sec8 al ejecutar rutas auxiliares.
5. Separar comandos de animación, transición, sonido, efectos y control de
   flujo sólo cuando sus consumidores estén confirmados.

**Entregable:** un desensamblador conservador que produzca un scripting
human-friendly sin inventar nombres de opcodes. Para Sec10, el informe
`scripts/report_sec10_hitbox_lineage.py` añade la vista reproducible de slots
definidos, activos y candidatos a herencia; esto separa el problema de
visualización del problema todavía abierto de semántica runtime.

### Fase 3 — Sec10 y Sec18

1. Decodificar formalmente los registros compactos de 8 bytes de Sec10.
2. Resolver `+14`, `state`, flags secundarios y payloads posteriores al frame.
3. Seguir Sec18 desde el selector runtime hasta sus seis subtablas.
4. Determinar si los cues son SFX, voz, eventos o sincronización de animación.
5. Añadir esos datos al visor y al exportador de scripting.

### Fase 4 — Gráficos y frame data

1. Cerrar los campos de composición de Sec11–16 y Sec22 mediante trazas del
   renderer.
2. Validar anclajes, transformaciones, páginas SOSB y tile descriptors.
3. Continuar la matriz runtime de Ash para daño, blockstun, hitstun, startup,
   recovery y cancelaciones.
4. No atribuir daño o stun a UNI si el consumidor demuestra que vienen de tablas
   externas o de estado del ejecutable.

### Fase 5 — Decompilación general

Cuando la cadena UNI tenga consumidores mejor delimitados, continuar el tracker
general en este orden:

1. `pvr_resource` y lectores de recursos gráficos.
2. `sx_core` y sus tablas de punteros.
3. Menús y flujo de selección.
4. Lógica de juego y combate.

La cobertura actual del target KOF XI es de 94 funciones en el tracker frente a
unas 4.280 estimadas. La meta no es crear nombres para todas de una vez, sino
levantar primero las funciones que explican rutas de datos observables y que
pueden reutilizarse para interpretar varios formatos.

### Definición de “cerrado”

Una sección se considera cerrada sólo si tiene:

1. parser con validación de límites y variantes;
2. consumidor identificado en Ghidra;
3. al menos una prueba runtime o una conclusión negativa reproducible;
4. sidecar/documentación con offsets y nivel de confianza;
5. tests que eviten promover heurísticas a semántica confirmada.

## Estado real de Ash

Ash (`0004_0000.UNI`) tiene directorio válido, todas las secciones observadas
salvo Sec21, 504 animaciones, 3.325 registros de frame y 1.620 registros con
payload extra.

> **Nota (19 octubre 2026):** esas cifras son del parser de Sec10 viejo. Con el
> parser arreglado Ash tiene **580 animaciones y 4.316 registros**; ver
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

| Sección | Estado actual | Falta concreta |
|---|---|---|
| Header/configuración | Resuelto estructuralmente | comparar las tres variantes sin entrada de configuración y documentar todos los bytes no consumidos |
| Sec1 | Offsets y subtabla principal auditados; `uni_sec1_event_builder` enlaza clases de contexto con el intérprete de scripts | clasificar las colas y los 11 campos de cada registro; asociar cada clase/modo con acciones runtime |
| Sec2 | Rutas y consumidores estáticos auditados; variante 320 acotada; **los cuatro bloques tienen consumidor observado en runtime** (el bloque 1 en combate por `0x8C0BC87E`, el decodificador ya documentado; los bloques 0, 2 y 3 sólo aparecen barridos por la subida de la VRAM de la pantalla de resultado, no como lectura de datos) | cerrar el alias global del objeto y resolver los callers indirectos de la cola de 320 B; saber para qué se copia el Sec2+Sec3 del personaje en la pantalla de resultado (ver [Sec2/Sec3 en runtime](../research/runtime/sec2-sec3-runtime-2026-10-19.md)) |
| Sec3 | Getter directo, contratos de payload y consumo runtime positivo confirmados para [0], [1], [2], [3], [4], [5], [6] y [8]; callers indirectos recuperados; Sec3[0] confirmado en slots 2/4 y Sec3[1] dos veces en KO controlado; control de victoria forzada sin entradas nuevas; **las doce subtablas se leen en runtime** tras ampliar la sonda a Sec1/2/3: [1] al entrar el luchador (`0x8C0BCFB6`, el getter de registros), [4] con lector propio (`0x8C082A4C`) durante el combate, [9] con `0x8C0BD46C`, y [7], [10], [11], [12] en la copia de la pantalla de resultado; **la Sec3[0] son 64 registros de 18 bytes que son la tabla de parámetros de combate: el campo 2 es el daño base y el campo 6 menos uno el hitstun, ambos medidos en 15/15 golpes (Ash y Shen Woo) y el hitstun es independiente del receptor** | dar una lectura de datos de [7], [10], [11] y [12] (hasta ahora sólo se han visto barridos por la subida de la VRAM); ver [Sec2/Sec3 en runtime](../research/runtime/sec2-sec3-runtime-2026-10-19.md) y [las tablas de combate en el UNI](../research/runtime/uni-combat-tables-static-2026-10-20.md) |
| Sec4 | Entradas, terminadores y fronteras `A0xx` mapeados; resolver/selector de scripts e intérprete con 23 dispatchers recuperados en Ghidra; acciones runtime enlazadas | decodificar semántica de argumentos por handler y alcanzar las entradas sin enlace |
| Sec5 | Funcionalmente encaminada | la tabla primaria contiene 642 actionID; 636 llegan a animID válidos en Ash; falta confirmar ejecución y excepciones |
| Sec6 | Estructura parcial | 395 candidatos A001, 253 hacia animaciones conocidas; falta demostrar alcance desde Sec7 |
| Sec7 | Estructura parcial | resolver sus índices hacia Sec6 y distinguir configuración de datos ejecutables |
| Sec8 | Estructura parcial | 264 candidatos A001, 170 hacia animaciones conocidas; falta demostrar alcance desde Sec9 |
| Sec9 | Estructura parcial | resolver sus índices hacia Sec8 y sus consumidores |
| Sec10 | Parser integrado; **el nibble 2 de los extras es un parámetro de desplazamiento en unidades de 2** (3824 frames, 95 % de valores pares, handler `0x8C0839E8`); **frontera de registro arreglada el 2026-10-19**: `parse_animation_table` camina los registros como el runtime (`_decode_record`), el corpus pasa de 20744 → 23858 animaciones y de 134244 → 174015 registros, sin registros perdidos ni fantasma; los 43 sidecars `docs/research/uni-mapped/*` se regeneraron con el parser nuevo y la evidencia nativa remontada, y el offset de dibujo del ETL usa el entero de 10 bits con signo del runtime (ver [la nota](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md)) | Pendiente: flags de ejes, escalas y variantes del consumidor. La semántica de escritura del nibble 5 fue resuelta el 21-oct y su helper C pasa 393552 casos el 22-oct; ABI/ciclos e integración pendientes. Ver [auditoría actual](../research/runtime/uni-cpu-audit-2026-10-22.md). |
| Sec11 | Parser integrado | cerrar todos los campos de descriptor que afectan composición y anclaje |
| Sec12 | Inventariada; encabezado con control negativo CPU | determinar si es configuración activa, DMA o padding variante |
| Sec13 | SOSB/SOSP parseado; campos variables inventariados; página 0 sin lectura CPU en una ruta | validar todos los campos de página que usa el renderer |
| Sec14 | Inventariada, sin semántica completa | resolver registros de transformación mediante render y trazas |
| Sec15 | SOSB/SOSP parseado; campos variables inventariados; página 0 sin lectura CPU en una ruta | cerrar campos de página como en Sec13 |
| Sec16 | Inventariada; dos entradas con control negativo en una ruta | resolver su relación con Sec14 y los descriptores por sprite |
| Sec17 | Getter/lector confirmados en runtime; retornos byte-a-byte confirmados para dos filas, cinco offsets y selectores `0`/`0x0d`/`0x18`; controles reproducibles con `r6=0`; **la segunda tabla (un byte por acción) es el registro de daño que el guest pasa a la fórmula: con la Sec3[0] da el daño base y el hitstun de cada acción de forma estática** | localizar el call-site exacto, provocar `r6`/otras filas y nombrar registros/variantes sólo con evidencia adicional; nombrar la primera tabla de Sec17 (índice por acción con valores {0,4,8,16,40,41,71,72,80,136,168,169,200}) |
| Sec18 | Directorio, seis subtablas y offsets absolutos de cues mapeados; seis modos y consumidor stride 8 cubiertos estáticamente; registros globales `CBF8/CC0C` confirmados en runtime y enlazados a payloads P1/P2; peleas no ejecutan la cadena común y Order Select interpreta `+0x208/+0x250` como datos no-puntero | capturar una escena que ejecute la cadena común de objetos, registrar el `r4` de `0x8C0E24E4`, asociar descriptor/selector y obtener una lectura positiva |
| Sec19 | Categorías, puntero runtime y fórmula actionID→animID materializados en sidecars; fórmula validada en Ash/Oswald | mapear subtablas, excepciones y relación exacta con fases de acción |
| Sec20 | Inventariada palabra a palabra; slot 8 de la tabla runtime y copia completa confirmados; lecturas CPU negativas en dos entradas | localizar consumidor/semántica o cerrar como datos auxiliares no leídos por CPU |
| Sec21 | Ausente en los 43 archivos | permanecer documentada como ID no observado |
| Sec22 | Payload segmentado por referencias Sec11; tile `30809` clasificado como huérfano gráfico | resolver su relación con Sec13/15 y confirmar segmentación runtime |

La matemática de daño, hitstop, guardia y parte de la física no debe forzarse
dentro de UNI: si el valor no está almacenado en el archivo, hay que seguir su
consumidor en el ejecutable y marcarlo como dato externo.

## Nueva prioridad: frame data de combate de Ash

Desde 2026-09-21, la prioridad pasa a ser la tabla verificable de frame data de
combate de Ash. Las auditorías generales del corpus quedan pausadas salvo que
aporten directamente a uno de estos campos, en este orden:

1. daño al golpear y daño en block;
2. hitstun y blockstun numéricos;
3. startup, active, recovery y ventanas de cancel;
4. cancelabilidades de supers, Dream Cancel, Quick Shift, command normals,
   specials y variantes standalone/cancelled;
5. diferencias controladas en runtime: mismo movimiento, un campo cambiado,
   efecto observable y control negativo.

La matriz debe registrar para cada acción: archivo/sección, offset, tipo de
dato, actionID, nombre, campo, evidencia estática, evidencia runtime y nivel de
confianza. Los nombres de daño, stun y cancel quedan prohibidos mientras solo
haya correlación estadística.

**Definition of done:** una fila por acción de Ash con `actionID`, nombre,
`hit_damage`, `block_damage`, `hitstun`, `blockstun`, `startup`, `active`,
`recovery` y `cancel_flags`; cada celda debe ser `confirmed`, `candidate` o
`unknown`, y cada valor confirmado debe tener consumidor o captura runtime
controlada. La matriz inicial está en [ash-frame-data.md](../research/runtime/ash-frame-data.md)
y sus datos reproducibles en [ash-frame-data.json](../research/runtime/ash-frame-data.json).

**Estado actual:** las 642 acciones del dispatch primario están presentes. 90
tienen un timing `candidate-static-hitbox` derivado de cajas ofensivas
explícitas en Sec10 (los 3 que suben respecto a los 87 del 19-oct son efecto de
la máscara de `box_id`: cajas que antes se clasificaban como `dummy` o
`vulnerable` pasan a `attack`); 552 no tienen aún un timing candidato. La captura
controlada confirmó `hit_damage=6` para `actionID 91` (standing close LK)
contra Oswald y nuevas corridas confirmaron `4` contra Benimaru y `5` contra
Gato. `actionID 184` (Messidor) conserva `hit_damage=9` contra Oswald y produjo
un delta bruto de vida `15` en una captura contra Gato, registrado como
evidencia observada pendiente de separar por componentes; también está
confirmada la arista de cancel `91 → 184`. La ruta Ghidra
`0x8C0A55A4 → 0x8C0A5378 → 0x8C0A77F8 → 0x8C0A784E` demuestra que el valor
aplicado pasa por parámetros y tablas dependientes del receptor, por lo que
los valores 7 y 10 de la wiki son referencias/base y no constantes universales
del `.UNI`. Hitstun y blockstun numéricos, daño en block y el resto de
cancelaciones permanecen en `unknown`. El script no promueve herencia de cajas
ni `duration` visual a evidencia runtime.

> **Triadas headless (19-oct-2026).** `scripts/run_frame_data_triad.py` mide
> los contadores de una acción en tres condiciones controladas (whiff/hit/
> bloqueo) sin salir del recomp: la 88 da stun 5 y bloqueo 3, y la 91 da 7 de
> vida y 8 de stun **contra cualquier receptor** (Oswald, Kim, Benimaru, Gato),
> donde el original medía 6/4/5. El recomp **perdió la dependencia del
> receptor** y está un punto por encima del original contra Oswald; el stun y
> el blockstun sí son estables. El daño del recomp no sube a `confirmed`
> mientras dure la divergencia. Detalle en
> [ash-frame-data-triads-2026-10-19.md](../research/runtime/ash-frame-data-triads-2026-10-19.md).
El mismo sidecar incorpora ahora nombres e inputs runtime confirmados para
las acciones observadas de Ash (`0, 1, 2, 5, 89, 90, 92, 93, 95, 96, 98, 99,
160, 184, 186, 187, 188, 190, 191, 193, 195, 208 y 209`), separados de los
timings que siguen siendo candidatos estáticos.
El orden de las próximas capturas y los controles de whiff/hit/block está en
[ash-frame-data-next-probes.md](../research/runtime/ash-frame-data-next-probes.md).
El control de liberación de defensa del 2026-09-23 mantuvo la pareja
`91 → 39` sin transición observable, por lo que no cambia todavía ninguna
celda `block_damage`/`blockstun`.

Se añadió la instrumentación reproducible
[ash-combat-probe-tooling.md](../research/runtime/ash-combat-probe-tooling.md):
captura ambos jugadores por VBlank, registra vida/stun/guardia desde
`playerExtra` y conserva los cursores de Sec4 y las cajas crudas. El checkout
actual no tiene una sesión Flycast activa ni un NDJSON de combate, así que los
La matriz conserva cuatro mediciones auditables de daño y un delta bruto
adicional: tres receptores para `actionID 91`, Oswald para `actionID 184` y
una captura de `actionID 184` contra Gato, además de una arista de cancel;
el resto requiere ejecutar las tríadas whiff/hit/block
y los controles de cancel indicados abajo.

La sonda `probe_damage_tables.py` añadió una captura raw de las tablas runtime
del receptor en
[`ash-damage-tables-2026-09-21.json`](../research/runtime/ash-damage-tables-2026-09-21.json).
Confirma en vivo los selectores `object+0xDC/+0xEA` para Ash y Oswald y sigue el
clasificador `charID → tabla de 0x98 bytes → directorio de registros`. En ese
estado se resolvieron las clases de `0x00`, `0x01`, `0x02` y `0x06`; los demás
IDs permanecen sin tabla observada y todavía no se promueven multiplicadores
ni daños por personaje.

La sonda `capture_damage_trial.py` añadió una repetición independiente y
secuencial del golpe: en `kofxi_2.state`, Ash `actionID 91` conectó contra
Oswald (`0x01`), la vida pasó de 112 a 106 y apareció la reacción `304`, sin
relleno durante la ventana. La captura completa queda en
[`ash-close-lk-trial-2026-09-21.json`](../research/runtime/ash-close-lk-trial-2026-09-21.json)
y está enlazada a la fila 91 de la matriz.

El análisis con Ghidra MCP confirmó además dos puntos de la cadena ejecutable:
`0x8C07D114` decodifica los registros de Sec1 y `0x8C096016` resuelve una
entrada concreta de Sec4/Sec6/Sec8 mediante su tabla de offsets. Las referencias
a `0x8C35B200`, `0x8C35B208` y `0x8C35B210` son tablas de datos, no dispatchers
de código. La evidencia y los nombres persistidos en Ghidra están en
[uni-ghidra-mapping-2026-09-21.md](../research/animation/uni-ghidra-mapping-2026-09-21.md);
el sidecar lossless de Ash está en
`docs/research/uni-mapped/0004_0000.UNI.mapped.json`.
El exportador también deja un sidecar estructural para cada uno de los 43
archivos UNI en `docs/research/uni-mapped/`; la matriz de combate se mantiene
solo para Ash para no transferir semántica de personaje entre archivos.

**Avance adicional:** el exportador ahora integra también el mapa gráfico de
Sec11–16 y Sec22. Para Ash, el sidecar enumera 893 descriptores de Sec11 con
sus referencias decodificadas, las páginas de ambos contenedores SOSB, los
prefijos de Sec14/Sec16 como `u16+float32`, y 40.421 tiles de Sec22 con stride,
offset y bytes residuales. Sec19 conserva sus 642 listas de categorías por
`actionID`, y Sec17 conserva su directorio anidado. Esto cierra la cobertura
estructural del archivo; la semántica de renderer de algunos campos sigue
marcada como abierta hasta obtener un consumidor runtime.

La inspección siguió hasta `0x8C07E470`/`0x8C07E536`: allí el ejecutable
compara comandos de tres palabras contra una cola circular de estados y decide
si una transición pasa la ventana. Ya existe un consumidor genérico confirmado
de cancelaciones, con máscaras `0x001F`, `0x0FE0` y ruta alternativa `0x4000`;
la matriz confirma la ruta concreta `actionID 91 → 184` por captura y mantiene
el resto de `cancel_flags` en `unknown`. La topología estática de las rutas y
sus celdas de puntero ya quedó recuperada en los sidecars; falta observar qué
tabla/variante se selecciona por personaje y estado, y recorrerla con inputs
controlados para promover cancelaciones por `actionID`.

## Prioridad y entregables

### Fase 1 — cerrar rutas de acciones auxiliares (en pausa)

**Avance 2026-09-21:** la relación estructural quedó resuelta en las parejas
disponibles: 30/30 para Sec7→Sec6 y 31/31 para Sec9→Sec8. En Ash, los conteos
son 13→13 y 9→9, con todos los índices dentro de rango. Falta únicamente la
prueba de alcanzabilidad runtime y clasificar las entradas ausentes por variante.
El cruce adicional de `A001` con Sec10 encuentra 12 filas en Sec7→Sec6, pero
ninguno de sus IDs coincide con el pool de animaciones de Ash; Sec9→Sec8 tiene
8 filas y 3 IDs reconocidos (`145`, `165`, `192`). Esto separa candidatos de
comando/dato de referencias plausibles a animación sin afirmar ejecución.
Ver [el informe reproducible](../research/animation/uni-auxiliary-routes.md).

El nuevo censo de bytecode encontró `A05C` en las 396 entradas de Sec6 y en
las 268 entradas de Sec8, además de las 8.430 entradas de Sec4. Sec6 comparte
familias A0xx con Sec4, pero también muestra 20 palabras A0xx no observadas en
Sec4; Sec8 muestra 9. Estas diferencias se conservan como familias auxiliares
candidatas: el barrido por palabras alineadas no demuestra que cada A0xx sea un
opcode ni que tenga la misma semántica en otra sección. Ver [el censo auxiliar](../research/animation/uni-auxiliary-opcodes.md).

Resolver primero `Sec7 → Sec6` y `Sec9 → Sec8`, porque son las únicas rutas que
pueden dejar animaciones o comandos fuera de la cadena principal de Ash.

1. Construir tablas por archivo con cada índice, destino, límite, presencia,
   candidato A001 y animID parseado.
2. Comparar índices entre Ash, Oswald y personajes con variantes de tamaño.
3. Seguir el dispatcher de descriptor `+0x10/+0x18` y sus callers indirectos.
4. Capturar una acción que use cada familia y comparar el cursor runtime con el
   offset de script del UNI.

Entregables: `scripts/map_uni_auxiliary_routes.py`, JSON/Markdown del corpus,
tests de límites y `route_status` explícito en la API.

### Fase 2 — convertir Sec4/Sec5/Sec19 en una cadena verificable

**Avance 2026-09-21:** la auditoría primaria queda generalizada a 40 archivos.
Sec5 conserva 642 registros de dispatch en la variante estándar; en Ash, 636
actionID llegan a animID válidos, pero solo 164 de sus 504 animID aparecen en
la cadena estática y 340 quedan fuera. La caracterización de esas 340 entradas
mide sus firmas de Sec10 sin llamarlas basura. `0080_0026.UNI` tiene un bloque
Sec5 adicional que ahora se separa correctamente. Ver [el informe Sec5/Sec19](../research/animation/uni-sec5-sec19-audit.md)
y [la caracterización de huérfanas](../research/animation/uni-orphan-animations.md).

El censo de Sec4 encontró 213 entradas válidas en Ash, todas con `A05C`; la
única excepción de terminación física es la cola `0xFFFF` posterior al
terminador de la última entrada. El cruce completo encontró 41/41 secciones
válidas con `A05C` en cada entrada y, cuando existe cola después del
terminador, todos sus words son `0xFFFF`. En los 41 archivos con Sec4 válida se
mantienen aridades observadas únicas para `A001`, `A01A`, `A01B`, `A01C`,
`A024` y `A02C`. Esto fortalece el parser estructural, pero los argumentos
siguen pendientes de validación con lectores runtime. Ver [el censo de opcodes](../research/animation/uni-sec4-opcodes.md).

**Entregable de navegación 2026-09-23:** se añadió
`scripts/disassemble_uni_scripts.py` y el target `make uni-script-report`.
El decodificador conserva para Sec4/Sec6/Sec8 el offset relativo de cada
entrada, sus words crudos, cada frontera `A0xx`, el número de operandos, el
terminador `A05C` y cualquier cola posterior. En Ash produce 213 entradas
Sec4, 13 Sec6 y 9 Sec8. Las etiquetas son deliberadamente
`opcode-candidate`/`terminator`: todavía no asignan nombres de gameplay. La
salida navegable está en
[uni-script-disassembly.md](../research/animation/uni-script-disassembly.md)
y el sidecar completo en
[uni-script-disassembly.json](../research/animation/uni-script-disassembly.json).

El nuevo cruce `Sec5→Sec4` separa en Ash 154 entradas Sec4 enlazadas por los
642 actionID y 59 entradas sin enlace. Las enlazadas concentran 22 familias
`A0xx`; las no enlazadas quedan como candidatas a rutas auxiliares, sistema o
dispatch indirecto. En el corpus, las variantes con Sec4 muestran entre 0 y
146 entradas sin enlace según el archivo; `0083_0028.UNI` es una variante con
63 acciones y 43 entradas Sec4, por lo que no se mezcla con la tabla primaria
de 642 acciones. Ver [el cruce reproducible Sec5→Sec4](../research/animation/uni-sec4-action-links.md).

La cadena base ya está demostrada para 173 rutas estáticas y la captura runtime
valida una muestra de acción→Sec5→Sec4→animación. Falta cubrir la semántica y
las excepciones.

**Avance 2026-09-23 — frontera Sec1→script:** Ghidra confirma en
`uni_sec1_event_builder` (`0x8C0BB05C`) que los registros Sec1 elegibles calculan
una clase de contexto con `FUN_8C0BB24C(...) & 0xF0`. Las clases `0x00–0x40`
usan el intérprete con modo `0`, `0x50` con modo `1` y `0x60` con modo `2`;
las demás vuelven al modo `0`. El retorno del intérprete avanza el cursor del
evento y las rutinas siguientes generan descriptores/colas de estado. Esto
explica una entrada indirecta a Sec4/Sec6/Sec8, pero todavía no asigna nombres
de gameplay ni demuestra daño, stun o guardia.
La función estaba invocada desde un hueco no definido por Ghidra; se recuperó
`uni_runtime_update_dispatch` (`0x8C0B9234`), que la llama al final de su
secuencia de actualización por frame. Queda así identificada la frontera de
agenda runtime, aunque todavía falta capturar qué acciones producen cada clase
de contexto. Para esa captura quedó preparada
`scripts/capture_sec1_script_dispatch.py`, que registra `r6`/`r7` en
`0x8C0BA950` junto con `actionID` y `charID`.
El primer intento controlado con `kofxi_2.state` fue inconcluso: el bootstrap
repitió más de 41.000 eventos MPR/DMA sin llegar a la pelea antes del timeout;
queda registrado en [el informe de bootstrap](../research/runtime/ash-sec1-script-dispatch-bootstrap-2026-09-23.md).

**Control negativo 2026-09-23 — captura integrada:** se incorporó el breakpoint
`0x8C0BA950` a `scripts/probe_sec3_context_entries.py --watch-interpreter` y se
ejecutó una sola instancia con el slot 2 ya cargado. La ruta de descriptores
produjo 43 eventos (`0x8C0B6388`, `0x8C0B6440` y `0x8C0BCA26`), pero el
intérprete produjo 0 hits. Esto acota la ausencia a esa secuencia/ventanas de
0,5 s: no demuestra que Sec1 no se use. El siguiente intento debe comenzar en
un estado detenido en combate o mantener una acción durante varios frames. Ver
[la captura integrada](../research/runtime/ash-sec1-script-interpreter-slot2-2026-09-23.md).

**Control de pipeline 2026-09-23 — slot 4:** se añadieron a la misma sonda el
dispatcher estático `0x8C0B9234` y el builder `0x8C0BB05C`. En 110 eventos de
contexto del estado de Gato hubo 8 clasificaciones, 47 resoluciones y 55
lecturas del getter Sec3, pero cero entradas al dispatcher, builder o intérprete.
Esto indica que los hits del clasificador tienen otros callers o una ruta
indirecta distinta; no basta con ellos para afirmar que la agenda Sec1 esté
activa. El control queda documentado en
[ash-sec1-pipeline-slot4-2026-09-23](../research/runtime/ash-sec1-pipeline-slot4-2026-09-23.md).

**Callers runtime 2026-09-23:** la sonda ahora conserva `PR` (`r17`). En el
slot 4, el clasificador recibió llamadas desde `0x8C07DA86` y `0x8C06E6D4`, y
el resolvedor desde `0x8C078A3C` y `0x8C078C30`. Ninguna corresponde al
dispatcher/builder Sec1 recuperado en Ghidra. Esto abre una ruta concreta para
la siguiente pasada de Ghidra: nombrar esos cuatro callers y seguir sus gates
de estado antes de volver a buscar el intérprete. Ver
[la captura de callers](../research/runtime/ash-sec3-context-callers-slot4-2026-09-23.md).

**Análisis estático de callers 2026-09-23:** la revisión de literales con base
`0x8C00FF00` cerró los gates inmediatos de los cuatro call-sites. Los
resolvedores usan `object+0x48C`/`+0x4FE` y modos 0/1; los clasificadores usan
`+0xEA`, `+0xEC`, `+0xF7` y gates `+0x490`/`+0x49C`. Esto explica por qué la
clasificación aparece en runtime sin pasar por `uni_sec1_event_builder` y
separa el consumo de contexto de la agenda Sec1. Ver
[el análisis estático](../research/animation/uni-context-callers-static-2026-09-23.md).

**Control Sec3 pendiente 2026-09-23 — slot 4:** la vigilancia completa de las
subtablas físicas `[7,9,10,11]` no observó lecturas. La sonda de consumidores
sí produjo dos entradas en `0x8C0BD39E`, ambas con `r4=1` y `r6=0x0D`; el mapa
estático `r4=1 → Sec3[8]` confirma otra vez esa rama para Gato. No aparecieron
`r4=0/2/3` ni hits en los consumidores propios de `[1]`, `[11]` o `[12]`.
Además, se corrigió la nomenclatura: la tabla física sólo tiene `[0..11]` y
`[12]` es un índice lógico/sentinel del consumidor. Ver
[el control Sec3 del slot 4](../research/runtime/ash-sec3-pending-slot4-2026-09-23.md).

**Corrección estática 2026-09-23 — origen de la clase:** el literal
`0x8C0BB24C` apunta a `uni_descriptor_context_classify` (`0x8C0B6388`). La
función resuelve una fila de descriptor en dos niveles, lee el byte del
registro en `+0x50 + record_word0` —el `word[0]` del registro Sec1— y devuelve
una clase indexada por su nibble alto. Esto
confirma el origen de la selección de modo del intérprete y separa esta ruta
del resolvedor de parámetros externos `0x8C0BCF20`; todavía no asigna un nombre
de gameplay al byte. El mapa persistente está en
[uni-ghidra-mapping-2026-09-21.md](../research/animation/uni-ghidra-mapping-2026-09-21.md)
y en los sidecars exportados.

La tabla local de retorno también quedó leída en `0x8C111630`: los nibbles
`0..6` producen `0x00..0x60` y los restantes colapsan a `0x00` o `0x10` según
la tabla anterior. Esto cierra la codificación de la clase, pero no su nombre
de gameplay.

El primer nivel de esa ruta también quedó recuperado: `0x8C0BCA26` usa
`byte[0x8C35B058 + selector]` y un directorio de filas de stride `0x98` en
`0x8C35B1FC`. Esto identifica el selector de base de la Character Descriptor
Table runtime; falta cruzar cada fila con el bloque concreto del `.UNI`.

Los xrefs de esa función muestran reutilización en gates independientes:
`0x8C0B7EC8` aplica umbrales de distancia por clase, `0x8C07D8EC` transforma
las clases en bits de habilitación, y `0x8C0B374C`/`0x8C0B4482` filtran clases
concretas. Esto sube la evidencia de “selector de script” a “clase de
elegibilidad/estado compartida”, pero no autoriza nombres de gameplay.

La primera captura directa de la frontera entrada→retorno obtuvo 40 llamadas:
clases `0x00` (20), `0x20` (11) y `0x40` (9), con descriptores `10` y `14` y
varios índices reales. La asociación con `actionID` se mantiene abierta porque
el player base por defecto no quedó validado en esa sesión; el informe y el
NDJSON están en
[ash-sec1-context-class-2026-09-23.md](../research/runtime/ash-sec1-context-class-2026-09-23.md).

La sonda quedó ampliada para persistir la resolución RAM completa por llamada:
selector de byte, clase, fila de stride `0x98`, subtabla, registro y
`record+0x50+r6`. La revisión del decompilado corrigió `r6`: es `Sec1 word[0]`,
usado como desplazamiento de byte adicional, no un índice de registro. El siguiente
positivo útil debe cruzar esas direcciones con los
punteros del descriptor del personaje y con el bloque `.UNI` correspondiente;
si el arranque no alcanza combate, el resultado se conserva como inconcluso y
no como ausencia de uso.

La comprobación histórica de 142 episodios de la cadena completa sigue siendo
una referencia útil, pero su `framecap_20260408_201428` no está presente en este
checkout: falta `frame_base.bin`, así que `scripts/verify_full_chain.py` no se
puede repetir aquí. La matriz de siete acciones de abajo sí se conserva en
informes runtime individuales y en el corpus actual.

La matriz runtime dirigida enlaza siete actionID de Ash con sus entradas Sec4:
salto normal/high jump (`11/20` → entrada 10), backdash (`35` → 22), standing
LP (`89` → 61), standing HP (`95` → 67), standing E (`160` → 96) y Germinal
(`208` → 134). Las seis primeras tienen captura positiva; Germinal conserva un
control negativo. Sus referencias `A001` quedan registradas como `[4,5]`,
`[39,40,41]`, `[81]`, `[93]`, `[116]` y `[185]`, respectivamente. Esto prueba
la unión acción→entrada→animID para esa muestra, pero todavía no decodifica la
semántica de los opcodes ni cubre las 59 entradas Sec4 sin enlace. Ver [la
matriz runtime→Sec4](../research/animation/uni-runtime-action-sec4.md).

La matriz ampliada conserva también los campos `type` y `slot`: en Ash hay 636
acciones con algún animID estático y 6 sin él; las seis pertenecen a tipos 0/1
(1 tipo 0 y 5 tipo 1). Los tipos con animID son 101/182/352/1 para tipos
0/1/2/4 respectivamente. El reparto de `slot` queda persistido por actionID
en el JSON, sin asumir que el byte sea una categoría física. Ver [la auditoría
Sec5/Sec19](../research/animation/uni-sec5-sec19-audit.md).

1. Enumerar los tipos de entrada de Sec5 por personaje, incluyendo tipo 0, slot,
   entrada Sec4 y acciones sin referencia directa.
2. Decodificar opcodes Sec4 por familias de longitud y comprobarlos contra los
   cursores `+0x3F8/+0x3FC` del player.
3. Correlacionar Sec19 con `actionID`, `actionCategory`, `animFrameIndex` y
   transiciones de Ash; repetir con Oswald como control.
4. Separar campos de selección de animación de campos que solo cambian estado.

Entregables: parser de opcodes con confianza por campo, matriz acción/entrada/
animación, captura NDJSON dirigida y tests end-to-end. La matriz reproducible se
genera con `scripts/audit_runtime_action_sec4.py`.

### Fase 3 — cerrar Sec10 y sus extras por familias

Ash tiene 1.620 registros con extras y 16.140 bytes de payload. La tabla de
handlers permite calcular fronteras mínimas para nibbles y unidades
`0x4000/0x8000`; faltan consumidores y cadenas posteriores.

**Avance 2026-09-21:** el inventario del corpus reúne 64.973 registros con
extra, 654.480 bytes y 471 valores de `xflags`. En Ash, `0x0077` concentra 935
registros, `0x8000` 94, `0x8064` 57, `0x8011` 54 y `0x8034` 19. Las longitudes
dominantes son estables por familia, mientras que las colas largas quedan
marcadas como no clasificadas. Ver [el inventario de familias](../research/animation/uni-extra-families.md).

La primera validación runtime dirigida para Ash confirmó que `anim40/seq0`,
`xflags=0x8064`, es leído durante el backdash (`actionID 35`) y despacha por
los handlers primario y secundario. El control `236236+NORTH` no leyó ese
registro. Ver [el informe de la sonda runtime](../research/runtime/ash-sec10-8064-reader.md).

La segunda validación confirmó también el bloque corto `anim4/seq0`,
`xflags=0x8000`, durante el salto. Además de la ruta primaria, se observó la
llamada específica de unidad alta `0x8C08394C`. La sonda ahora acepta
`--motion jump` para reproducir este caso. Ver [el informe del lector
0x8000](../research/runtime/ash-sec10-8000-reader.md).

La variante larga `anim93/seq2` (`xflags=0x8000`, 8 bytes) también fue leída
durante el normal HP y volvió a pasar por `0x8C08394C`. Solo se observó una
llamada de unidad alta; sus cuatro bytes finales permanecen como cola no
atribuida. Esto confirma que la longitud no basta para inferir un segundo
stride. Ver [la prueba de variante larga](../research/runtime/ash-sec10-8000-long-reader.md).

La familia compuesta `0x8011` quedó probada con `anim81/seq0`, enlazado a
`actionID 89` (standing LP). Su ruta secundaria pasó por `0x8C083966`, sin
una llamada separada a `0x8C08394C`; se conserva como combinación de handlers
hasta aislar sus límites exactos. Ver [la prueba `0x8011`](../research/runtime/ash-sec10-8011-reader.md).

Como control de una familia baja, `anim116/seq3` (`xflags=0x0020`, 2 bytes),
enlazado a `actionID 160` (standing E), fue leído durante el input `BTN_TR` y
despachó por `0x8C0839E8`, el handler del nibble 2. Ver [la prueba `0x0020`](../research/runtime/ash-sec10-0020-reader.md).

También se intentó `anim185/seq45` (`xflags=0x03C4`, `actionID 208`) con dos
protocolos, incluido uno nuevo que mantiene simultáneamente los cuatro
botones de Sans-Culottes antes de `236236E`; ambos dieron cero lecturas. Se
conserva como experimento inconcluso: el payload fue validado en RAM, pero no
se confirmó el estado previo necesario. Ver [el control negativo `0x03C4`](../research/runtime/ash-sec10-03c4-negative.md).

Orden recomendado: `0x0077`, `0x8034/0x8064`, `0x8000/0x4000/0xC000/0xC011`, y
después familias específicas de Ash y payloads largos.

Cada familia requiere ejemplos exactos, longitud consumida, escrituras runtime,
efecto observable, control negativo y parser. Las colas que no lleguen a una
caja o estado visible se conservarán como recursos o efectos no clasificados.

### Fase 4 — resolver sprites: Sec11/12/13/14/15/16/22

**Avance 2026-09-21:** la auditoría estructural separa el enlace confirmado
`Sec10.frame_id → Sec11.descriptor` de los campos que todavía no tienen
consumidor demostrado. En Ash, 3.304 de 3.325 registros de Sec10 tienen un
`frame_id` dentro de los 893 descriptores; 21 valores quedan como casos
especiales o aliases por revisar. Los descriptores producen 52.161 referencias
de tiles y ninguna queda fuera de la capacidad calculada de Sec22; el parser
descarta palabras de padding posteriores a las celdas de la máscara. Sec13 y
Sec15 quedan inventariadas como contenedores SOSB con 32 y 10 páginas, pero sus
`page_idx` no se convierten en referencias descriptor→página: esa relación
necesita render y traza de lecturas. En 40/43 archivos del corpus que tienen
los cuatro bloques, Sec14 y Sec16 contienen un prefijo de registros de 6 bytes
que cubre al menos una entrada por página de Sec13 y Sec15 respectivamente;
el prefijo se representa consistentemente como `u16 + float32` finito. Esto
confirma una tabla auxiliar paralela, pero todavía no el significado de esos
campos ni si el valor flotante es coordenada, escala o parámetro de DMA. Ver
[el informe de referencias de
sprites](../research/animation/uni-sprite-references.md).

La procedencia de los 21 casos fuera de rango de `frame_id` ya está en el JSON:
seis valores (`957`, `964`, `984`, `987`, `991`, `1003`), todos con
`tile_ref=0`. Se mantienen como excepciones de la relación Sec10→Sec11 hasta
encontrar su tabla global o consumidor runtime; no se rellenan artificialmente
con descriptores.
El informe de huérfanas ahora marca esas 21 animaciones directamente para
seleccionar la próxima captura. Ver [la caracterización de animaciones
huérfanas](../research/animation/uni-orphan-animations.md).

Como control de Sec19, la fórmula `actionID → registro → animID` quedó
verificada en 22/22 entradas conocidas de Ash. La búsqueda de una tabla directa
`animID → frame inicial` no encontró candidatos suficientes; esto mantiene
separada la ruta de acciones de la resolución de los IDs globales. Ver [el
informe de Sec19](../research/animation/uni-sec19-action-starts.md).

El cruce de corpus reforzó la idea de que era una convención compartida: 40 de
40 archivos compatibles presentaban 979 registros con `frame_id` fuera de su pool
local, con 85 valores distintos. Ash es un caso pequeño de ese conjunto, no una
anomalía aislada. En el corpus, 872/979 tienen `tile_ref=0` y 691/979 tienen
`flags=0xFF`; son patrones frecuentes, pero no universales. Falta localizar la
tabla global o el consumidor que resuelve esos IDs. `tile_ref` cae dentro del
pool local en 913/979 casos, pero esa coincidencia no basta para convertirlo en
un índice Sec11. En Ash, las 21 excepciones están dentro de 21 animaciones que
no aparecen en la cadena estática `Sec5→Sec4→Sec10`; quedan clasificadas como
animaciones huérfanas/sistema hasta encontrar su ruta de entrada runtime.

> **Refutado el 2026-10-19:** esos 979 «IDs globales» eran **registros
> fantasma** de la frontera heurística de Sec10 (el parser viejo leía como
> `frame_id` el `u16` de bytes que no eran un registro). Con el parser que camina
> los registros como el runtime, el corpus entero tiene **0** `frame_id` fuera
> del pool local: no hay tabla global que buscar. Detalle en
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

La primera traza runtime de Sec14 confirmó la copia RAM de Ash, pero no vio
lecturas CPU de la entrada inicial durante seis segundos en idle ni durante un
normal `BTN_NORTH`. Se conserva como control negativo, no como prueba de que
Sec14 esté sin uso; puede intervenir una carga previa, DMA o una dirección
derivada. Ver [el control runtime](../research/runtime/ash-sec14-reader-negative.md).

Como verificación independiente, `PAL + Sec11 + Sec22` ya produce sprites
visibles de Ash: los ocho primeros descriptores son imágenes de `80×112` con
entre 2.422 y 2.529 píxeles opacos. Esto cierra la composición básica de tiles,
pero no el anclaje, las transformaciones ni la selección de SOSP. Ver [la
regresión de render](../research/animation/ash-sprite-render.md).

Sec12 también quedó acotada estructuralmente en los 43 archivos: su encabezado
siempre mide 32 bytes, declara stride de tile `0x20`, rejilla `8×8` y su campo
de conteo coincide con `floor(sizeof(Sec22)/0x20)`. Esto confirma parámetros de
la piscina de tiles, pero no identifica todavía el uso del segundo campo del
encabezado (`0xABE0` en Ash). Ver el inventario conjunto de referencias de
sprites.

Como avance de Fase 5, Sec20 ya tiene una auditoría de límites: Ash presenta
un offset interno `0x10` y 56 palabras `u16` (54 no son `0xFFFF`), mientras que
`0080_0026.UNI` conserva una variante de 288 bytes con tres bloques. El rango
signed de Ash es `-65..52`, pero todavía no hay base para llamarlo daño,
movimiento o hitstun. La búsqueda exacta encontró la copia completa en RAM
(`0x8CDC2340`) y un volcado de 128 bytes coincidió byte a byte. La tabla
runtime `0x8C35B34C` ya quedó mapeada: Sec20 es su slot 8. Tras corregir
la sonda para sumar el header interno, las entradas 0 (`+0x10`) y 14
(`+0x2C`) también coincidieron con el archivo; sus watchpoints no vieron
lecturas CPU durante BTN_NORTH ni salto. Esto es un control negativo válido de
esas entradas/ruta, no prueba de inactividad global. Ver [el informe de
Sec20](../research/animation/uni-sec20-corpus.md) y [la sonda runtime](../research/runtime/ash-sec20-reader-negative.md).

Sec17 también avanzó con evidencia del desensamblado: `0x8C0BC748` resuelve
el campo `+0x38` del descriptor y `0x8C0BD2D0` aplica el segundo nivel
`base + (subíndice << 1) → u16 → base + offset`. La cadena estática queda
documentada y un normal `BTN_NORTH` produjo 8 lecturas en `0x8C0BD2E6`, la
instrucción `mov.w @r0,r0` de ese caller. Otra rama produjo otros 8 hits en
`0x8C0BD166`, leyendo realmente `Sec17_base + 8`; junto con el primer PC,
esto confirma en vivo los dos niveles de offsets, no dos entradas
independientes. El rango que incluía `+12` (relleno `FF`) no tuvo hits. Falta
nombrar los registros y asociar la llamada con un status/acción. Ver
[el consumidor de Sec17](../research/animation/uni-sec17-consumer.md)
y [la captura runtime](../research/runtime/ash-sec17-reader.md).

El nuevo inventario de Sec17 separa su tabla externa en spans reproducibles:
en Ash son `1302/14/1302/30` bytes, y en la variante `0080_0026.UNI` son
`1945/23/1945/47`. Los personajes estándar conservan dos spans principales de
`659` bytes y dos bloques cortos cuya longitud cambia; cuatro archivos tienen
entradas externas `0xFFFF` y quedan representados como spans ausentes. La
captura runtime de Ash lee `Sec17_base+8`, el inicio del primer span. Esto
cierra la geometría corpus/runtime de Sec17, pero no asigna todavía significado
a los registros internos. Ver [la auditoría de Sec17](../research/animation/uni-sec17-corpus.md).

La decompilación de su consumidor `0x8C06EAE4`, ahora nombrado
`uni_sec17_apply_combat_state`, añade una frontera concreta: el modo 1 devuelve
un selector usado con dos campos de parámetros externos (`0x0A` y `0x0C`), y
el modo 0 devuelve flags que actualizan estado y efectos. Un campo externo
`0x0E` se acumula multiplicado por 100. Esto confirma que Sec17 alimenta la
preparación de estado de combate, pero mantiene sin nombre los bytes de UNI y
no los convierte automáticamente en daño, stun o cancel.

Las entradas 0 y 1 de Sec16 también tienen un control negativo documentado:
las copias RAM coincidieron con el archivo en `0x8CDBDF40`, pero sus
watchpoints de lectura CPU no registraron accesos durante ocho segundos de
`BTN_NORTH`. El resultado solo cubre esas entradas y esa ruta; no descarta DMA,
otras entradas o acciones distintas. Ver [la sonda de Sec16](../research/runtime/ash-sec16-reader-negative.md).

Usar dos pruebas independientes: render idéntico al juego y traza de
lectura/dirección.

1. Validar Sec11 contra cada tile mostrado y sus offsets de dibujo.
2. Localizar lectores de Sec12, Sec14 y Sec16 o confirmar que solo participan
   en una ruta DMA/render.
3. Enumerar campos SOSP de Sec13/Sec15 que cambian entre páginas.
4. Segmentar Sec22 por referencias reales desde Sec11/SOSP y reconstruir sprites
   de Ash sin depender de heurísticas de tamaño.
5. Comparar transformaciones y anclaje contra `spriteOffsetX/Y` capturado.

**Avance 2026-09-21 — SOSP:** el auditor de encabezados de 64 bytes ya mide
Sec13/Sec15 en 40 archivos compatibles. En Ash, `+0x04`, `+0x06` y `+0x08`
varían entre páginas de ambos contenedores; `+0x14` solo presenta variación
limitada en Sec13. Los offsets se mantienen como campos crudos `u16`/`u32` y
no se les asigna semántica de renderer. Ver [la auditoría de encabezados
SOSP](../research/animation/uni-sosp-headers.md).

**Avance 2026-09-21 — Sec22:** la auditoría de referencias ahora construye
rangos contiguos de tiles usados por Sec11. En Ash hay 40.421 tiles de 32 bytes
por la capacidad de Sec22; las referencias decodificadas cubren 40.420 tiles
únicos válidos, con un solo hueco (`30809`). El tile huérfano contiene 6 bytes
no nulos y tiene un hash propio, por lo que no se clasifica como bloque vacío.
Las dos palabras `0xFFFF` que
seguían al descriptor 892 se clasifican como padding: la máscara del descriptor
solo tiene 67 celdas ocupadas y `get_tile_refs()` ya limita el payload a esas
celdas. La auditoría no mezcla todavía páginas SOSP con este índice. Ver [el
mapa de referencias de sprites](../research/animation/uni-sprite-references.md).

Entregables: descriptor con confianza, mapa Sec11↔Sec13/15↔Sec22, render
round-trip para Ash y regresión sobre Oswald.

### Fase 5 — Sec1/2/3/17/18/19/20 y parámetros de combate

**Avance 2026-09-21 — ruta Sec10→colisión:** Ghidra confirma que
`0x8C082D78` decodifica el stream runtime de Sec10 y materializa registros de
hitbox. El dispatcher `0x8C0B28DC` valida pares por tipo y relación y llega a
`0x8C0B4768`, que encola metadatos y actualiza el estado de colisión mediante
sus helpers. Esta ruta identifica el consumidor de hitboxes, pero las
funciones inspeccionadas no escriben directamente vida o stun; esos campos se
siguen marcando por acción solo cuando existe captura runtime enlazada.

**Avance adicional — escalado por receptor:** la ruta de aplicación quedó
cerrada hasta el mapeo final: `0x8C0A5378` calcula el efecto, `0x8C0A77F8`
clasifica su magnitud y `0x8C0A784E` copia las tablas de
`0x8C11151C/+0x0A` para seleccionar el resultado según el descriptor del
receptor. La inicialización de objetos parte además de `0x8C27CCA0` con
grupos de `0x1F8` y entradas de `0x20`. Esto refuerza la explicación de
`7→6` y `10→9`. La misma acción `91` ya fue capturada contra Oswald (`6`),
Benimaru (`4`) y Gato (`5`); los nombres y valores del roster restante siguen
abiertos.

El cruce adicional de Ghidra precisa la muestra de Oswald: P2 conserva
`object+0xDC=0x0105`, por lo que usa columna `1` y fila `0` en la selección de
`0x8C0A784E`; el byte de estado leído en `0x8C27CDA3` es `0x1C` y cae en la
categoría `>=9`. Ambos golpes observados pasan por esa misma categoría y
conservan la relación `wiki-1`. Se mantiene como hipótesis local del receptor
y estado, no como modificador global.

La construcción del selector quedó enumerada: en `0x8C0CABD6–0x8C0CAD06`,
`objeto+0xDC = base_mode | ((index & 3)<<2) | ((group & 3)<<4) | (index & 3)`,
con bases `0x0100` y `0x0200`. El sidecar conserva los 16 valores posibles de
cada modo y los consumidores estáticos `0x8C0D05CE/0x8C0D063C`. La sonda
runtime enlazó `object+0xEA` con el `charID` activo: Ash (`0x00`) y Oswald
(`0x01`) en `kofxi_2.state`, y Gato (`0x0D`) en ambos lados de
`kofxi_4.state`. `object+0xDC` permaneció `0x0100`/`0x0105` por lado, por lo
que representa el rol del objeto y no el nombre del personaje. Falta repetir
la captura para el roster completo y medir el daño contra cada receptor.

La lectura de Ghidra también deja separados los campos externos al UNI: en el
golpe normal, el registro del receptor aporta los campos `0x0B` (escala de
daño), `0x05` (efecto secundario), `0x0F` (factor del acumulador) y `0x0D+1`
(incremento posterior); en la rama guardada, `0x0B` alimenta el daño y `0x02`
el stun. La rama alternativa usa `0x0B` para daño y no llama al calculador de
stun. Estos nombres describen consumidores confirmados, pero los valores por
acción siguen dependiendo de la captura runtime. El resolvedor `0x8C0AD8AE`
confirma los modos `0` (hit normal), `1` (guardado/secundario) y `2`
(alternativo); el modo `1` llama a `0x8C0A5464`, que usa el campo `0x02` para
el stun y acumula el resultado en `+0x4C4`. El primer intento de block fue un
control negativo porque P2 caminó fuera del alcance; `block_damage` y
`blockstun` permanecen `unknown`.

El lector `0x8C0A500C` selecciona los campos `0x02/0x03/0x08` según categoría
y recorre las flags en orden ascendente; los bits 0, 2, 11 y 26 aplican
factores `1.25`, `1.125`, `1.125` y `1.5`, respectivamente. Cada paso convierte
con `FTRC` y trunca al word con signo antes de continuar. El diferencial de 126
casos con un parámetro vivo no nulo compara retorno y RAM externa con SH-4.
La captura inicial con valor cero no era suficiente para distinguir el orden ni
los truncamientos intermedios. El lector de stun
`0x8C0A5148` usa el campo `0x09` del accessor, equivalente al byte `+0x08` del
registro runtime de 18 bytes; `0x8C0BCF8C` selecciona byte bajo/alto con la
máscara `0x0100`. Estos parámetros ya están mapeados como datos externos al
UNI; sus valores por acción continúan dependiendo de captura.

1. Completar getters indirectos de Sec1/3/17 y asociar registros con acciones.
2. Resolver subtablas 1–5 de Sec18, empezando por las que apuntan a
   `player+0x208/+0x250` durante specials y strikers.
3. Terminar Sec19 como tabla de categorías y fases, incluyendo registros fuera
   de la captura inicial.
4. Buscar consumidores de Sec20; si no hay lecturas, registrar evidencia
   negativa en vez de inventar un formato.
5. Comparar Sec2 con movimiento, salto, reacción y hitstun solo después de
   identificar la ruta runtime que lee cada campo.

**Avance 2026-09-21:** Sec18 tiene un directorio reproducible de seis
subtablas en los archivos compatibles. En Ash, las subtablas quedan en
`0x1C`, `0xB5C`, `0xB8C`, `0xC0C`, `0x240E` y `0x2C08`; la sexta contiene 256
entradas indexadas con offsets monotónicos válidos. La auditoría también mide
las variantes con 255, 257 y otros conteos, pero no les asigna semántica. Ver
[el inventario de Sec18](../research/animation/uni-sec18-corpus.md).

La comparación por `actionID` entre Sec18.6 y Sec19 en Ash encontró 60
coincidencias exactas, todas en registros vacíos `FF`; entre registros no
vacíos no hubo coincidencias exactas ni de primer byte. Esto descarta que el
parser de categorías Sec19 sea suficiente para Sec18.6, pero no identifica aún
el consumidor de la tabla. Ver [el control negativo Sec18/Sec19](../research/animation/uni-sec18-sec19.md).

Sec18.1–.5 ya tienen auditoría de límites en los 40 archivos compatibles.
Ash presenta tamaños `2880/48/128/6146/2042`; cuatro subtablas mantienen el
mismo tamaño en todo el corpus y Sec18.4 tiene tres variantes (`6146`, `6122`,
`6218`). Esto separa variantes reales de errores de segmentación, pero aún no
resuelve los cues ni los consumidores. La caracterización interna de Ash mide
solo 5 valores byte distintos en Sec18.1 y 4 valores `u16` distintos, mientras
Sec18.4 y Sec18.5 contienen `0xFF` y rangos `u16` hasta `0xFFFF`; esto prioriza
trazar Sec18.1 como tabla compacta y deja Sec18.4/.5 como payloads con posibles
sentinelas. Sec18.1 tiene además forma compatible
con 480 grupos de 6 bytes y Sec18.2 con 8 grupos de ese ancho en todos los
archivos compatibles; se conserva como stride observado, no como semántica.
En Ash, las columnas de Sec18.1 tienen cardinalidades `1, 2, 2, 2, 1, 1`;
los offsets 4 y 5 son cero en los 480 registros. Esta regularidad describe el
layout observable y prioriza buscar un consumidor de los tres primeros campos,
sin llamarlos todavía dimensiones o coordenadas. En el corpus, esa forma exacta
aparece en 19/40 archivos; los otros presentan variantes de cardinalidad, pero
los offsets 4 y 5 siguen siendo de cardinalidad 1 en 37/40 archivos.
Ver [la auditoría de subtablas](../research/animation/uni-sec18-subtables-corpus.md).

Las primeras pruebas runtime de Sec18.1 confirmaron las copias en
`0x8CDBEA1C` y `0x8CDBEA22`, pero no registraron lecturas CPU de `+0x1C` durante
`BTN_NORTH` ni de `+0x22` durante una secuencia de salto. Es un control
negativo de dos entradas y dos acciones, no una prueba de inactividad global.
Ver [la sonda runtime de Sec18.1](../research/runtime/ash-sec18-subtable1-reader-negative.md).

**Avance Ghidra 2026-09-23:** la cadena que faltaba ya está separada:
`0x8C0BCBC8` resuelve la subtabla, `0x8C0BCD48` el registro interno y
`0x8C0E82D0` consume registros con stride 8. El byte bajo se acumula como
umbral y el byte alto selecciona grupos de handlers; esto confirma una ruta de
evento/selección temporizada, pero no permite llamarla todavía audio, VFX o
cue de animación. La lectura runtime positiva de una entrada no nula sigue
siendo el siguiente experimento. Ver [la auditoría Ghidra de Sec18](../research/animation/uni-sec18-ghidra-2026-09-23.md).

**Control adicional 2026-09-23:** la sonda configurable por puerto/ROM cargó
`slot 3` y `slot 4`, localizó Sec18 en `0x8CE52180` y `0x8CE185E0`
respectivamente, y vigiló cuatro registros del bloque 3 junto con resolver,
consumidor, categoría, cola y entradas primarias. Ambos resultados fueron
`hits=[]`; se conservan como controles negativos de esas escenas, no como
prueba de que Sec18.3 no se use. La sonda ahora permite `--quiet` y
`--json-output` para no perder el resultado entre logs de MPR.

La sonda complementaria `scripts/capture_sec18_load.py` instala write-watches
antes de `AutoLoadState`. En `slot 3` y `slot 4` no observó stores CPU en los
registros del bloque 3 (`events=[]`), por lo que la restauración puede usar DMA,
una copia anterior o una dirección distinta. Los JSON se conservan como
controles negativos y no se convierten en prueba de inactividad global.

**Avance 2026-09-21 — Sec2:** el corpus contiene 40 Sec2 de 256 bytes y un
único caso de 320 bytes, `0083_0028.UNI`. La variante conserva las fronteras
`0x08/0x68/0xC8/0xD8`, pero extiende la cola desde `0xD8` de 40 a 104 bytes.
El nuevo inventario no interpreta esos 64 bytes adicionales ni los incorpora
al modelo de registros de 96/96 bytes; queda pendiente seguir sus consumidores
o encontrar otra muestra. Ver [la auditoría de variantes de Sec2](../research/animation/uni-sec2-corpus.md).

La cadena estática de Sec2 ya supera la mera validación de tamaños: las 173
rutas `Sec1→Sec3→Sec2` caben en el primer bloque de Sec5 de sus 40 archivos
(92 pares únicos), con 130 filas de tipo 1 y 43 de tipo 0. D114 obtiene el
word firmado de `Sec2 + 104 + 6×índice + 2`; el mismo objeto de consumidor queda
conectado a la comparación `+0xEC` frente a `+0x24C`, al bit `0x4000` de
`+0x238` y a las salidas vecinas `+0x248/+0x24A`. Estas salidas reciben además
campos procesados de Sec1 (`word[5]&0x3F00` y el byte alto de `word[2]`). La
cadena posterior actualiza un estado de entradas mediante máscaras e historial,
pero todavía no permite llamar al valor cancel, hitstun, daño o velocidad. Ver
[el contraste Sec2/acciones](../research/animation/sec2-action-domain.md),
[los consumidores de flags](../research/animation/sec2-flag-consumers.md) y
[los campos vecinos](../research/animation/sec2-neighbor-inputs.md).

**Avance 2026-09-21 — Sec1:** el auditor de subtablas cubre 40 de los 43
archivos; los otros tres no contienen Sec1. En todos los archivos auditados,
los cinco primeros `u16` forman offsets internos válidos y monótonos. En Ash
son `[10, 68, 70, 72, 74]`; el quinto bloque declara 30 registros y ocupa
exactamente `2 + 30×22 = 662` bytes. El corpus conserva colas posteriores a
ese span esperado en varios tamaños, por lo que el parser las reporta y no las
recorta. Esto cierra la geometría inicial de Sec1, pero todavía no el
significado de sus registros ni de sus 11 campos. Ver [la auditoría de Sec1](../research/animation/uni-sec1-subtables.md).

El cruce de consumidores estáticos ya identifica una ruta concreta `Sec1 →
Sec3[4] → Sec2`: en 40 archivos produce 173 filas, todas dentro del primer
bloque de Sec2. En Ash, los registros Sec1 19–22 apuntan a Sec3[0–1]. El
consumidor usa `word[0]` como selector de registro, `word[2] & 3` para la rama
de tipo, el byte alto de `word[2]` para una clasificación secundaria y
`word[5] & 0x3F00` como máscara. La rutina `0x8C07D114` transforma los 11
words del registro; `word[10]` aporta estado y flags en `out+0x1F`, `out+0x25`
y `out.u16[7]`. Esto da uso estructural demostrado a todo el registro, pero
todavía no asigna semántica física ni confirma alcance runtime. Ver [la
auditoría de consumidores de Sec1](../research/animation/uni-sec1-consumers.md).

La caracterización de campos cubre 1.453 registros de 40 archivos. En la ruta
seleccionada, `word[3]`, `word[6]`, `word[8]`, `word[9]` y `word[10]` son cero
en las 173 filas; fuera de esa ruta sí aparecen valores distintos, así que no
se pueden eliminar del formato. En Ash, `word[7]` es constante `0x2D00` y
los campos `word[8]` y `word[10]` son cero en los 30 registros, pero esto queda
clasificado como regularidad de muestra. Ghidra confirma que `word[10]` sí
es consumido como estado y flags, aunque su nombre de gameplay siga abierto.
Ver [la auditoría de campos de Sec1](../research/animation/uni-sec1-fields.md).

El desensamblado y los callers ya documentados añaden cinco sitios que llegan a
D114, además del caller directo `0x8C07CE94`; el wrapper `0x8C081424` devuelve
selectivamente `output+0x00`, `output+0x08` u `output+0x0A`. Esta evidencia
conecta la salida temporal con consumidores posteriores. El dispatcher
`0x8C07DD38` recorre nueve validadores en `0x8C12A440` y rechaza el registro al
primer fallo; sus contratos ya están separados por uso de campos: parámetros,
índices, rangos, coordenadas, máscaras y modos runtime. Esto todavía no prueba
la semántica de gameplay de `word[10]`. La captura existente tampoco permite
llamar a la tabla “hitbox”: el ciclo observado permanece igual en idle y en un
ataque. Se conserva la semántica neutral hasta localizar un caller que lea el
campo final o una ruta de gameplay que cambie la salida. Ver [la cadena de
consumidores Sec2/D114](../research/animation/sec2-indirect-findings.md).

El barrido reproducible sobre la imagen descifrada resolvió cuatro cargas
literales de D114 y un `bsr` directo en `0x8C07CE94`: son cinco sitios estáticos
que entran al parser. Para `0x8C0BCE94` aparecen cinco `mov.l` seguidos de
`jsr`, una dentro de D114 y cuatro en el wrapper de índices 0–3. El getter base
Sec1 tiene un caller directo (`0x8C0BCEAA`) y el getter Sec3 dos (`0x8C0BCB22`
y `0x8C0BCF36`). Esto reduce la incertidumbre sobre callers directos; las
llamadas indirectas por tablas siguen fuera del alcance del barrido. Ver [el
inventario de call targets](../research/animation/uni-sec1-call-targets.md).

La auditoría de offsets confirma además que las subtablas Sec1[0–3] tienen
tamaño par y contienen `0xFFFF` en los 40 archivos con Sec1. En Ash miden
`58/2/2/2` bytes y todas terminan en ese centinela; se comportan como listas
delimitadas, mientras que Sec1[4] conserva el header de conteo y los registros
de 22 bytes. Esto delimita el formato de los índices 0–3 sin afirmar qué
significa cada entrada. Ver [la auditoría de subtablas de Sec1](../research/animation/uni-sec1-subtables.md).

El caller de Ash que precede a D114 ya se puede cruzar con el corpus: Sec1[0]
contiene 1.022 entradas antes de sus centinelas en 40 archivos; 1.020 tienen
un byte alto menor que el conteo de Sec1[4]. Las entradas restantes son dos
casos de `0036_0010.UNI`, que se conservan como excepciones. El byte bajo solo
usa `{0x00, 0x40, 0x60, 0x80, 0xA0, 0xC0, 0xE0}` y el caller lo prueba contra
una máscara dinámica antes de tomar el byte alto como índice. En Ash hay 28
entradas y `count4=30`. Ver [la auditoría de Sec1[0]](../research/animation/uni-sec1-subtable0.md).

El resto de las listas no está poblado de forma uniforme: en el corpus hay 87
entradas no centinela en Sec1[1], 285 en Sec1[2] y 59 en Sec1[3], mientras que
Ash deja las tres listas vacías (`0xFFFF` inmediato). Sus valores son
principalmente múltiplos de `0x100`, con pocos bytes bajos no nulos; esto es una
regularidad de codificación, no una prueba de que sean offsets o índices sin
seguir sus callers. El informe de subtablas conserva estos conteos por índice.

El flujo del wrapper aclara por qué no se puede descartar Sec1[1–3] por estar
vacías en Ash: `0x8C07CE38` pasa a `0x8C07D494` el byte producido en
`stack+75`; `0x8C07CD04` forma `byte+2` (índices 2–3) y `0x8C07CD16` conserva
el byte (índices 0–1), con un guard que limita el byte fuente a 0–1. Las cuatro
subtablas son, por tanto, rutas estructuralmente admitidas por el mismo caller.
Ver el mapa de [consumidores de Sec1](../research/animation/uni-sec1-consumers.md).

La fuente del filtro también quedó confirmada: `0x8C07CE34` lee `player+0xEA`
para el selector de slot y `0x8C07CE5C` lee `player+0xF7`; el caller calcula
`0x80 >> player+0xF7` y lo cruza con el byte bajo de cada entrada Sec1[0]. Esto
convierte ambos offsets en campos realmente consumidos por la ruta, aunque aún
no permite llamarlos facing, dirección o estado sin una captura que varíe el
valor y el resultado.

La revisión de las capturas existentes no aporta todavía esa variación: las
sondas guardan la estructura de salida después de D114, pero no registran el
valor de `player+0xF7` ni un escritor de ese campo. Por tanto, el estado actual
es preciso: el offset, el desplazamiento y la prueba de máscara están
confirmados por desensamblado; la semántica funcional y la escritura runtime
siguen abiertas. El siguiente experimento útil es un breakpoint/watchpoint
sobre el acceso a `player+0xF7` durante idle, movimiento, cambio de lado y
ataques, correlacionado con la entrada Sec1[0] elegida.

El nuevo barrido estático encontró 67 lecturas y 14 escrituras directas del
literal `0x00F7`. La escritura `0x8C07966C` pertenece a la rutina que comienza
en `0x8C07961E`, donde el mismo objeto recibe inicialización en offsets vecinos
como `+0xEA` y `+0xF6`; por eso confirma al menos la inicialización de
`player+0xF7` a cero. Además, diez escritores de la familia
`0x8C0DCC7A–0x8C0DDEC6` alternan `+0xF7` entre cero y uno y actualizan un campo
común en `+0x498`; son candidatos fuertes a transiciones de estado, aunque sus
callers aún deben cruzarse con player structs. El dispatcher `0x8C0DCAA8`
recibe el objeto en `r4`, limpia `object+0xF8` y despacha los bits activos a la
tabla `0x8C131BA8`, que contiene varios de esos handlers. La proximidad
`+0xF7/+0xF8` refuerza la hipótesis de estado, sin convertirla todavía en una
identificación definitiva del objeto. Su pareja `0x8C0DC65A` activa bits en el
mismo `object+0xF8` mediante la tabla `0x8C131AA8`, cerrando el ciclo estático
de alta/baja del estado. Ver [la auditoría de accesos a
F7](../research/animation/uni-player-f7-access.md).

El cruce de callers añade una cadena de inicialización sobre el mismo `r4`:
`0x8C0AAD2C` llama a `0x8C076808`, `0x8C0DC6B4`, `0x8C0B1804` y
`0x8C078F80`, recargando el puntero antes de cada llamada. También existe un
wrapper directo en `0x8C075952` que pasa `r4` sin transformación a
`0x8C0DC6B4`. Esta rutina limpia `+0xFC`, normaliza `+0x498/+0x49C`, prepara
tres subregistros y termina despachando los bits de `+0xF8`. La evidencia
identifica un objeto de estado con ciclo de inicialización y despacho, pero aún
no prueba que el objeto sea exclusivamente el personaje Ash; queda pendiente
capturar el puntero en runtime y cruzarlo con los structs de jugador. Ver [la
auditoría de F7](../research/animation/uni-player-f7-access.md).

**Avance 2026-09-21 — Sec3:** los 41 archivos que contienen Sec3 presentan una
tabla terminada en `0xFFFF` con 12 offsets válidos y monótonos. Los tamaños son
`1408` o `1440` bytes en los personajes y `0083_0028.UNI` conserva `1408` con
solo 39 frames parseados en Sec10. El subíndice 4 tiene 96 bytes en los 41
casos, exactamente 16 registros de 6 bytes, coincidiendo con el stride del
consumidor estático que alimenta la ruta hacia Sec2. El inventario cuenta los
bytes de los demás payloads que caben numéricamente en Sec10, pero no los llama
frames: todavía hay que seguir cada consumidor y contrastar una acción
ejecutada. Ver [la auditoría de secuencias de Sec3](../research/animation/uni-sec3-sequences.md).

El barrido reproducible del getter `0x8C0BCF20` encontró llamadas directas con
índices `0, 1, 3, 4, 7, 8, 9, 10, 11 y 12`; `2, 5 y 6` no aparecen como
constantes en esas llamadas directas. Ghidra añadió callers indirectos para los
tres huecos: `0x8C0A5A80 → 2`, `0x8C07FF10 → 5` y `0x8C0CF05C → 6`, por lo que
los índices `0–12` tienen ahora evidencia de consumo. El índice 12 coincide
con la posición del centinela `0xFFFF` de la tabla de offsets, por lo que se
conserva como prueba de fallo/ausencia y no como un decimotercer payload. Los
tamaños por índice ya quedaron cruzados en los 41 archivos. Ver [el cruce de
consumidores de Sec3](../research/animation/uni-sec3-consumers.md).

La inspección local de esos callers añade operaciones observables: Sec3[0]
selecciona registros con stride 18; Sec3[1] lee words indexados por `2*r6`;
Sec3[3] y Sec3[4] calculan `base + 6*r6`; Sec3[7–10] conservan punteros que
después recorren words; y Sec3[11–12] leen cabeceras/words acotados. Son
descripciones de acceso, no nombres de gameplay ni pruebas de ejecución.

**Corrección de auditoría — 2026-09-23:** la relectura directa en Ghidra separa
la ruta de Sec3 de la ruta de parámetros runtime. En el programa actual,
`0x8C0BCEE8` decompila como selector de una tabla runtime clasificada por
`0x8C35B058`, y `0x8C0BCF20` como resolvedor de un registro mediante un
directorio de offsets; sus consumidores leen registros externos de 18 bytes.
Por tanto, los scripts e informes históricos que llaman a `0x8C0BCF20`
“getter de Sec3” deben considerarse una etiqueta provisional. La forma de
acceso (`base + u16(base + 2*índice)`) sigue siendo una hipótesis útil, pero
esta ruta no demuestra por sí sola que los bytes provengan de la Sec3 del UNI.
El getter real del campo Sec3 ya está localizado en `0x8C0BCA26`; el próximo
trabajo de Fase 1 es separar sus callers indirectos de los consumidores de
parámetros externos y asociar los subíndices con acciones. La evidencia queda en
[la auditoría Ghidra de Fase 1](../research/animation/uni-phase1-ghidra-2026-09-23.md).
La auditoría estática posterior revisó también los getters vecinos de
`0x8C0BCxxx`; confirma Sec2, Sec17 y Sec18 por rutas distintas. El getter
directo de Sec3 ya está confirmado por Ghidra y la captura dinámica. Esa
captura confirmó seis aristas: Sec3[0] de Ash fue leído 7 veces en
`0x8CD2F8DA` por el dispatcher `0x8C0BCFEE` (PCs `0x8C0BD0C8`,
`0x8C0BD0D8`, `0x8C0BD0EE`), Sec3[2] en `0x8CD2FD72` por `0x8C0A5AD8`
dentro de `0x8C0A5A80`, Sec3[3] en
`0x8CD2FD78` por `0x8C0835A0`, Sec3[4] en `0x8CD2FDA8` por `0x8C07D436`, y
Sec3[5]/[6] en `0x8CD2FE08`/`0x8CD2FE10` por `0x8C07FFA6`/`0x8C0CF09E`.
Esto cierra esas seis relaciones para las ramas observadas, pero deja
abiertos `[1]`, `[7–12]` y la semántica de sus payloads; el getter directo
general ya está identificado como `0x8C0BCA26`. La captura serializada
de los índices pendientes está en
`docs/research/runtime/ash-sec3-reads-slot2-2026-09-23.json`; la cobertura
completa de Sec3[0] está en
`docs/research/runtime/ash-sec3-reads-slot2-sec3-0-2026-09-23.json`. Sec3[1]
y `[7–11]` no produjeron hits en `slot 3` con cobertura completa; Sec3[1]
tampoco produjo hits en `slot 2` al cubrir sus 24 bytes completos. Estos
negativos siguen siendo acotados y no se promueven a ausencia global.

**Avance 2026-09-23 — callers indirectos:** se añadieron breakpoints de
ejecución en `0x8C0B6388` (`uni_descriptor_context_classify`), `0x8C0B6440`
(`uni_descriptor_context_resolve`) y el getter directo `0x8C0BCA26`. En el
slot 2, el clasificador llamó al getter con `r5=0`, y Ghidra muestra que ese
argumento indexa directamente el directorio Sec3: es una prueba dinámica de
Sec3[0], no del resolvedor externo `0x8C0BCF20`. El slot 4 repitió la prueba
con selector de personaje `0x0D` y volvió a usar `r5=0`; el intento explícito
de tag-out no produjo un subíndice adicional. El segundo caller mostró
argumentos de contexto (`0`, `1`, `2`, `4`, `0x59`, `0x5C`, `0xFFFFFFFF`)
pero su dataflow deriva el subíndice desde una tabla por objeto, por lo que
no se etiquetan como Sec3 sin seguir esa tabla. Las capturas reproducibles son
`ash-sec3-context-entries-slot2-2026-09-23.json`,
`ash-sec3-context-entries-slot4-2026-09-23.json` y
`ash-sec3-context-tag-slot4-2026-09-23.json`. La ruta correcta queda ahora:

```text
caller indirecto → 0x8C0BCA26 → descriptor+0x24 → directorio Sec3 → r5
```

El próximo experimento debe partir de estados de intro, victoria o cambio de
personaje que hagan que `0x8C0B6388` reciba subíndices distintos de cero, y
debe conservar un control negativo del tag que no cambie el subíndice.

**Control de gates 2026-09-23:** la sonda
`scripts/probe_sec3_context_entries.py --watch-context-gates` vigiló
`object+0x490` y `object+0x49C` para ambos jugadores durante 32 eventos de
transición. Todos los stops provinieron de `0x8C0768EA`, una rutina genérica
que ejecuta `object+0x49C &= 0xFBFFFFFF`; los cuatro valores observados no
cambiaron (`+0x490=0`, `+0x49C=0x800`). Esto es un control negativo y no una
prueba de que la ruta `0x8C06E348` esté inactiva. El detalle está en
[`ash-context-gates-slot4-2026-09-23.md`](../research/runtime/ash-context-gates-slot4-2026-09-23.md).
El siguiente intento debe apuntar directamente al call-site/instrucción de
`0x8C06E348` en una acción sostenida de combate, donde sí sea posible provocar
un cambio de clase y observar una escritura de `+0x490`.

**Arista positiva 2026-09-23:** la captura limpia de slot 2 añadió breakpoints
en `0x8C06E6D4`, `0x8C06E6D8`, `0x8C06E708` y `0x8C06E71A`. La ruta se ejecutó
para P1 (`object=0x8C196D3C`) con `actionID` `0x01`, `0x04` y `0x00`; el
clasificador retornó `0x00` y `0x8C06E708` limpió el bit `0x02` de `+0x490` en
los tres casos. El gate permaneció en `0x00000000`; la rama de set
`0x8C06E71A` no apareció. Esto cierra la existencia del consumidor, pero no la
tabla de clases: falta una captura de golpe/especial real que produzca una
clase `0x20..0x60`. Ver
[`ash-context-gates-slot4-2026-09-23.md`](../research/runtime/ash-context-gates-slot4-2026-09-23.md).

**Cierre parcial del gate 2026-09-23:** `--combat-inputs` produjo la primera
clase alta observada. En `0x8C06E6D8`, el clasificador retornó `0x20` para el
argumento `0x59` sobre P1 (`0x8C196D3C`); después `0x8C06E71A` ejecutó
`object+0x490 |= 2`, cambiando `0x00000001 → 0x00000003`. La misma corrida
conservó la rama de limpieza para clases `0x00`. Así queda cerrado el
consumidor y la decisión del bit `0x02` para `0x00/0x10` frente a
`0x20..0x60`; aún no se asignan nombres de gameplay ni se separan las clases
altas individuales.

La repetición con lectura directa de ambos campos dejó `+0x49C=0x800` sin
cambios para las clases `0x00` y `0x20`. El cambio de clase observado queda
aislado a `+0x490`; las diferencias entre `0x20/0x30/0x40/0x50/0x60` siguen
siendo una pregunta separada.

**Asociación clase↔acción 2026-10-19 (recomp headless):** «qué acciones
producen cada clase» se cerró en el recomp, no en el original. Con
`objects[].ram_hex` del sample de versus (byte `0x3EC`) y escenarios dirigidos
aparecen `0x00` (reposo/caminar/agacharse y slot `87`), `0x10` (run/avance y
acciones propias del personaje), `0x20` (normales de pie y agarre), `0x30` (un
command normal de Ash) y `0x40` (proyectiles/especiales); se conservan
contraejemplos (cerca/lejos comparten clase; el efecto comparte tupla con el
jugador) y **ningún nombre de gameplay por valor**. Herramienta
`scripts/extract_context_classes.py`; detalle en
[`sem01-clases-accion-2026-10-19.md`](../research/runtime/sem01-clases-accion-2026-10-19.md).

Los controles adicionales ya ejecutados son negativos y acotados: Order Select
(slot 1) no llamó a ninguno de los tres breakpoints, y un boot/attract de 25 s
desde reset tampoco. Esto evita confundir la selección o el menú principal con
una intro de personaje; hacen falta estados guardados dentro de la transición
de ronda o instrumentación del consumidor de KO/victoria.

El sidecar ya materializa esos accesos por subíndice: Sec3[4] se exporta como
registros `u16 + 4 bytes` cuando aplica el stride de 6, y los índices 0–12
conservan la forma de lectura confirmada por llamadas directas o Ghidra. Esto cierra
el mapa de consumo de bytes aunque los nombres de gameplay sigan abiertos.

**Repetición de consumidores 2026-09-23:** una captura de slot 2 con transición,
tag y KO controlado volvió a alcanzar `0x8C0BD39E` con `r4=1`, confirmando
Sec3[8] dos veces mediante el mapa estático del consumidor. Los índices [7],
[9], [10], [11] y [12] no aparecieron en esa ventana; el JSON transitorio y
la interpretación están en
[`ash-sec3-pending-consumers-slot2-2026-09-23.md`](../research/runtime/ash-sec3-pending-consumers-slot2-2026-09-23.md).

La revisión del consumidor `0x8C0BD39E` confirma que `r4` es una categoría
intermedia, con el mapa `0/1/2/3 → Sec3[7]/[8]/[9]/[10]`. La repetición siguió
produciendo sólo categoría `1`; el siguiente experimento debe cambiar el
handler/estado que genera esa categoría, no sólo prolongar la misma secuencia.

La repetición ampliada con transición, tag y KO controlado (`slot 2`, ventana
de 1 s, 2026-09-23) produjo nuevamente sólo dos entradas con categoría `1` y
no abrió [7], [9] ni [10], ni los lectores propios de [11]/[12]. Este control
deja la cobertura pendiente bien acotada: la próxima corrida debe partir de un
handler/escena distinta que cambie la categoría intermedia.

La exportación directa de Ghidra de `0x8C0BD39E` refinó el contrato: la rama
`r4=2` no sólo selecciona Sec3[9], también activa una ruta alternativa de
filtro de máscara; [7], [8] y [10] usan el filtro normal. La próxima captura
debe localizar el productor de ese byte de categoría y observarlo antes del
getter, en vez de inferirlo desde el nombre de la acción.

Ese productor ya quedó localizado estáticamente en `0x8C07F724` y su callsite
`0x8C07FC16`. La captura del slot 2 observó allí `r4=0`, que apunta a Sec3[7],
antes de la llamada indirecta a `0x8C0BD39E`; falta ahora repetirlo en una
escena donde el retorno lea un payload no nulo y producir `r4=2/3` para [9]/[10].

**Controles de escena 2026-09-23:** los estados guardados 3 y 4 alcanzaron el
preparador `0x8C07F724`, pero no su callsite `0x8C07FC16` ni ningún getter Sec3
durante la ventana con transición/tag. Un arranque desde reset de 20 segundos
también produjo cero callers/getters. Son controles negativos acotados: ambos
estados convergen en una ruta que no libera el consumidor compartido y boot/attract
no sustituye una escena de pelea. La siguiente prueba debe cargar una escena real
de combate/victoria o seguir otro caller de `0x8C07F724` en Ghidra; no se debe
inferir que Sec3[9]/[10] estén sin uso.

Una ventana extendida sobre slot 2 (`3 s` por acción) produjo 204 entradas en
el preparador y sólo un callsite adicional, todavía con `r4=0`; ningún getter
pendiente apareció. La próxima instrumentación debe separar las familias de
callers del matcher (`0x8C080120`, `0x8C0803D8`–`0x8C0805E0`, `0x8C080764`,
`0x8C080842` y `0x8C080CD0`–`0x8C080E08`) y correlacionarlas con una escena de
victoria/tag real.

**Origen de categoría confirmado 2026-09-23:** Ghidra y Flycast enlazaron el
resolvedor indirecto `0x8C07A3E2`; usa los dos bits bajos de `object+0xDC`
(offset runtime leído desde `0x8C07F77E`). El slot 2 normal sólo produjo
categorías `0/1`. Experimentos descartables forzando los bits a `2` y `3`
confirmaron que ambas ramas son alcanzables, pero no llegaron a un registro
compatible del matcher ni a `0x8C0BD39E`. Por tanto Sec3[9]/[10] siguen
abiertas por falta de consumo runtime normal, no por falta de productor. La
próxima prueba debe localizar una tabla/estado válido con esos bits o aplicar
la modificación sólo durante una transición válida; no se promoverá el
forcing a evidencia de gameplay.

El control adicional desde reset, sin savestate y con inputs de combate,
produjo 57 paradas espurias de boot pero cero callers/getter/gates Sec3. La
sonda se corrigió para tolerar la ausencia de objetos durante esa fase; el
resultado queda documentado en
[`ash-sec3-context-reset-2026-09-23.md`](../research/runtime/ash-sec3-context-reset-2026-09-23.md)
y confirma que el attract no sustituye una escena de pelea real.

Quedó preparada la captura de inicialización que falta en
`scripts/capture_sec3_table_writes.py`, disponible como
`make probe-sec3-writes`. Vigila entradas seleccionadas de
`0x8C35B21C` (`stride=0x98`) usando el remapeo de `0x8C35B058` y registra PC,
registros, puntero escrito y selectores inversos. El resultado sólo se
promoverá a `Sec3 → tabla runtime` si el PC de escritura y una lectura posterior
de Sec3 coinciden; un timeout durante MPR/DMA se conserva como inconcluso.

**Control negativo 2026-09-23:** la primera captura limpia obtuvo ocho stores
consecutivos a cero en `PC=0x8C0BBF1A`, dentro de `FUN_8C0BBE64`, el constructor
que limpia el campo `+0x44` de 19 objetos con stride `0x98`. Es un falso positivo
de población, aunque confirma la geometría del registro. La sonda ahora ofrece
`--nonzero-only` para atravesar esa limpieza; la repetición posterior no produjo
eventos dentro del timeout y el estado cargado devolvió selectores `FF`, por lo
que el enlace Sec3→runtime sigue inconcluso. Ver el
[informe de la captura](../research/runtime/ash-sec3-table-writes-2026-09-23.md).

La ruta de Sec17 también quedó cerrada a nivel de direccionamiento: Ghidra
confirma cuatro bases externas seleccionadas por un byte, la resolución
`base + u16(base + 2*row)` y cuatro rutas de lectura que dependen de `mode`
0/1 y de dos banderas. El consumidor `0x8C0BD116` lee finalmente un byte
signed en un desplazamiento controlado por el caller, y
`uni_sec17_apply_combat_state` (`0x8C06EAE4`) lo usa al preparar
parámetros/efectos de combate. Los sidecars conservan esta fórmula y
la frontera entre la geometría local de Sec17 y los payloads externos; el
significado de gameplay de esos bytes continúa abierto. Ver [la nota Ghidra de
Sec17](../research/animation/uni-sec17-ghidra-2026-09-23.md).

Sus argumentos estáticos quedaron recuperados: `object+0xEA` selecciona el
descriptor/slot, `object+0xF7` el subíndice de fila y `object+0xEC` el
desplazamiento de byte, identificado en esta estructura como `actionID`.
Esto conecta Sec17 con acciones a nivel de direccionamiento; falta observar
los valores seleccionados por cada acción para asignar semántica.

La auditoría corpus-wide calcula además la capacidad de cada fila. En Ash, las
cuatro filas anidadas de los dos spans principales miden `643` bytes (`0..642`),
casi la misma cardinalidad que los `642` actionID de Sec5/Sec19. Es una
regularidad estructural prometedora, no una correlación demostrada: queda un
byte de diferencia y todavía falta una captura que cruce el actionID con la
fila/offset realmente leídos.

**Corrección 2026-09-23:** la sonda que figuraba como Sec18.6 vigiló en realidad
`Sec18 + 0x1C = 0x8CDBEA1C`, que pertenece a Sec18.1. La entrada 0 de Sec18.6
empieza en `0x8CDC1608` (`Sec18 + 0x2C08`), así que aquella captura queda
invalidada como evidencia de Sec18.6. El archivo
[`ash-sec18-subtable6-reader-negative.md`](../research/runtime/ash-sec18-subtable6-reader-negative.md)
conserva la corrección y el siguiente experimento debe usar la dirección real,
preferiblemente una entrada no nula.

La repetición corregida de dirección vigiló Sec18.6[17] (`0x8CDC1840`) y
Sec18.6[91] (`0x8CDC1910`) durante idle, normales, movimiento y salto. No
hubo lecturas y un breakpoint adicional en `0x8C0E82D0` tampoco se alcanzó,
pero ahora se sabe que Sec18.6 no es el slot de modo 2. Es un control negativo
físico acotado, documentado en
[`ash-sec18-subtable6-reader-2026-09-23.md`](../research/runtime/ash-sec18-subtable6-reader-2026-09-23.md);
la prueba correcta de modo 2 usa el tercer bloque de 128 bytes.

La inspección posterior ubicó `0x8C0E82D0` en la categoría 10 de la tabla de
handlers `0x8C131D38`; `0x8C0E4DF4` calcula esa categoría a partir de un
directorio de umbrales. La sonda exploratoria no alcanzó la categoría 10
durante la misma familia de acciones. El próximo protocolo debe provocar una
ruta que seleccione explícitamente esa categoría —special, striker o
transición— y observar el tercer bloque candidato antes de atribuirla a un
bloque físico concreto.

El directorio de umbrales comienza en `0x8C113468`; la categoría 10 se activa
con entradas `191..192`. La sonda conserva ahora `--watch-category` para
registrar ese byte antes del dispatch y evitar inferencias basadas sólo en el
nombre de la acción.

El intérprete de Sec4 quedó además con el dominio completo de sus dispatchers:
Ghidra recuperó 23 casos de `word2`, desde `0x0000` hasta `0x2000`, y la celda
de descriptor asociada a cada uno. Los sidecars exportan ahora ese dominio y
lo marcan como datos descriptor, no como funciones ni nombres de gameplay. Las
tripletas del UNI siguen conservando sus palabras crudas y su confianza por
entrada.
La lectura de las celdas descriptor también quedó resuelta: sus destinos
efectivos abarcan `0x8C1119B8–0x8C1119F0`, y el mapa conserva los casos que
comparten payload.

**Avance posterior — frontera UNI/runtime:** el exportador incorpora ahora en
los 43 sidecars un mapa explícito del objeto runtime que recibe los datos del
UNI. `0x8C07961E` escribe el descriptor en `object+0xDC`, el selector de
personaje en `+0xEA` y reinicia el estado de acción; `+0xF7` queda documentado
como byte de estado consumido por la selección de Sec1[0] y por la familia de
handlers `0x8C0DCC7A–0x8C0DDEC6`, mientras `+0xF8` es la máscara de bits
despachada por `0x8C0DCAA8`/`0x8C0DC65A`. También quedan enlazados `+0x498`,
`+0x49C` y `+0x4EC`, con sus niveles de confianza. Esto mejora el archivo
mappeado al separar procedencia UNI de estado externo del ejecutable; no asigna
a esos campos nombres de gameplay sin una lectura runtime positiva.

## Cierre de jornada 2026-09-21 — ruta auxiliar de Sec18

Ghidra dejó guardada una ruta estática de consumo que conecta el cursor
`object+0x208` con el getter `0x8C0BCD48` y la base de descriptor
`0x8C0BCBC8`. El consumidor `0x8C0E82D0` usa registros de 8 bytes, suma hasta
cuatro bytes bajos para elegir una posición y despacha el byte alto en cinco
rangos hacia `0x8C0E7690`, `0x8C0E79FC`, `0x8C0E7D7E` o `0x8C0E806C`. La cadena
común pasa por `0x8C0E24E4` y `0x8C0E27AC`, que itera hasta 11 entradas.

Esto confirma un consumidor runtime estático relacionado con el objeto de
Sec18, pero todavía no identifica cuál de las seis subtablas alimenta cada
registro ni asigna sus clases a una acción o cue. El sidecar y la API exponen
la evidencia bajo `ghidra_evidence.sec18_runtime_consumer`; la documentación
detallada está en [sec2-dispatch-object.md](../research/animation/sec2-dispatch-object.md).

## Actualización 2026-09-23 — siguiente experimento de Sec18

Ghidra mostró que el consumidor de categoría 10 no se activa directamente por
un botón: `0x8C0E84EA` recorre una cola de bytes del objeto y, en su modo
normal, filtra precisamente las categorías `3, 4, 6 y 8–18`, incluida la 10
que apunta a `0x8C0E82D0`. El predicado `0x8C0E604C` usa el mismo directorio
de umbrales de `0x8C113468`, y `0x8C0E46C4` es una ruta secundaria de
post-proceso. Esto explica los controles negativos realizados con inputs
comunes sin demostrar que el slot de modo 2 esté sin uso.

La próxima sonda debe capturar el byte de la cola y observar conjuntamente
`0x8C0E84EA`, `0x8C0E4660`, `0x8C0E82D0` y el lector del tercer bloque
candidato.
Se priorizan las rutas `0x8C0E7F2A`/`0x8C0E7F64` y los productores usados por
`uni_sec18_consumer_8962`, antes de seguir variando botones.

La cobertura amplia de `kofxi_3.state` ya vigiló los 16 registros candidatos
del tercer bloque sin ningún hit; el siguiente experimento debe cambiar la
escena/transición, no sólo añadir más índices.

### Resultado de la ruta upstream — 2026-09-23

La captura siguiente sí alcanzó la ruta previa a la cadena común: `0x8C0744E0`
y `0x8C074502` tuvieron 13 hits cada uno durante transición, pelea, KO y
tag. Sin embargo, `0x8C074588`, `0x8C0E24E4`, la cola y el consumidor de
categoría 10 siguieron sin hits. Los objetos retornados por el getter
`0x8C0A3866` mostraron `+0xDC = 0`; el objeto P1 observado como local mostró
`+0xDC = 0x100`.

Ghidra permite fijar ahora el bloqueo inmediato: el caller exige
`(resultado + 0xDC) & 0x200`, además de que el global `0x8C35AB38` no tenga
`0x8000`, antes de calcular la categoría desde `+0x49C` y llegar a
`0x8C074588`. La evidencia completa está en
[`ash-sec18-upstream-locals-slot2-2026-09-23.md`](../research/runtime/ash-sec18-upstream-locals-slot2-2026-09-23.md).

El próximo paso deja de ser ampliar índices físicos: hay que provocar o
localizar un objeto con el bit `+0xDC/0x200`, vigilando los productores de
`0x8C0A3866`, las escrituras del descriptor y el global `0x8C35AB38`. Cuando
se alcance `0x8C074588`, se retomará la correlación con la cola y el tercer
bloque de Sec18.

La captura temprana del slot 2 armó esos cinco write-watches antes de liberar
`AutoLoadState` y tampoco encontró stores CPU en 25 segundos (`events=[]`).
Esto descarta el productor SH-4 durante esa restauración concreta; el próximo
intento debe partir de un boot/escena que inicialice objetos en CPU o seguir la
copia host/DMA, en vez de repetir el mismo savestate.

Además, la tabla secundaria `0x8C131D88` ya tiene un handler confirmado en
`0x8C0E8962` (categoría 4), que pasa por `0x8C0E72CE` y
`0x8C0E71B0`. Se investigará como ruta independiente: comparte el índice de
categoría, pero no se asumirá que consume los mismos registros de Sec18.6.

## Retomar después de la sonda de cola

1. Validar en runtime la asociación del slot cero-based `2` de
   `0x8C0BCD48` con el tercer bloque físico de 128 bytes; las tablas reales
   de handlers ya están ubicadas en `0x8C131D38` y `0x8C131D88`, con la
   entrada primaria 10 apuntando a `0x8C0E82D0`.
2. Capturar una lectura positiva de una entrada no nula del candidato de modo
   2 (tercer bloque, registros de 8 bytes) y cruzarla con el descriptor
   runtime, usando una sola instancia de Flycast.
3. Asociar el byte alto y los límites acumulados con actionID/cue sin elevar
   correlaciones a nombres de gameplay.
4. Continuar la búsqueda del consumidor de Sec20 por DMA/copia derivada o en
   escenas alternativas; el slot 8 ya no requiere otra prueba de carga CPU,
   pues tampoco tuvo accesos con GDB temprano. Conservar el volcado byte a
   byte y los watchpoints corregidos como controles de referencia.

## Criterio de cierre

Una sección queda cerrada cuando cumple todos estos puntos:

- parser con validación de límites y variantes;
- cobertura medida en los 43 archivos o explicación de exclusiones;
- consumidor identificado, o prueba negativa de que no es leído por la ruta estudiada;
- caso positivo, control negativo y prueba automatizada;
- documentación con offsets, unidades, ejemplos y nivel de confianza;
- integración en la API/webapp solo cuando el campo tenga procedencia clara.

El objetivo final para Ash no es que todas las bytes tengan un nombre, sino que
cada byte relevante tenga una ruta de consumo demostrada o una clasificación
explícita como padding, recurso gráfico, efecto auxiliar o dato todavía abierto.

## Actualización 2026-09-23 — Sec3[11]/[12]

- [x] Resolver en Ghidra el caller independiente de Sec3[11]: `0x8C0CAD92`
      llama al lector `0x8C0BD284` durante la inicialización de roster.
- [x] Añadir watcher opcional al probe y al Makefile
      (`--watch-independent-callers` / `WATCH_INDEPENDENT_CALLERS=1`).
- [x] Corregir la cobertura cold-boot: esperar la firma de código en
      `0x8C0CADD4` antes de armar breakpoints. La firma apareció y confirmó un
      negativo real de cobertura, no una sobrescritura MPR/DMA.
- [x] Instrumentar el registro `0x8C0C9FF8 → 0x8C079B32` y la máquina
      `0x8C0CA0C8`; ninguno se ejecutó en los savestates ni en la secuencia
      cold-boot automatizada.
- [x] Recuperar los dos preparadores de escena: `0x8C0C9FB8`
      (`GAME_PLAY_DEMO`) y `0x8C0CA038` (`GAME_PLAY`), ambos convergen en
      `0x8C0CA0C8`.
- [x] Vigilar ambas entradas y sus registros (`0x8C0C9FF8` y `0x8C0CA07A`)
      desde cold boot; no se activaron en la secuencia observada.
- [x] Auditar Sec3[12]: `0x8C0BD718` llama al resolvedor con el índice lógico
      `0x0C`, no tiene callers/xrefs y queda clasificada como sentinel de
      ausencia, no como payload físico adicional.
- [x] Recuperar en Ghidra el dispatcher `0x8C0CD9C4` (`uni_scene_dispatcher`)
      y su selector `0x8C0CD84C` (`uni_scene_selector`); los casos `0..7`
      despachan familias de preparadores mediante `0x8C0CDAD8` y
      `0x8C0CDB7C`.
- [x] Repetir el probe desde boot frío con coin/start y navegación de menú;
      la firma de código fue válida y todos los watchers quedaron en cero,
      por lo que el negativo es de cobertura de escena, no de breakpoints.
- [x] Vigilar el registrador genérico `0x8C079B32`: la corrida cold-boot
      produjo 7 registros de tareas, pero ninguno tuvo `r4=0x8C0CBA64`, el
      callback del preloader UNI. Esto confirma que el dispatcher de tareas
      funciona, pero la escena UNI aún no fue instalada.
- [x] Recuperar el callback de transición `FUN_8C0CB596` y sus dos callsites
      de `0x8C0CB790`. Ghidra muestra que la instalación de la cadena UNI exige
      que `0x8C27CB64 == 0x0102` y que expire `0x8C27CB90`; los pools de
      `0x8C0CB790` confirman `0x8C0CB978 → task_update → 0x8C0CBA64`.
- [x] Ejecutar una prueba de pelea con tag/KO: `FUN_8C0CB596` tuvo 39 hits,
      pero `0x8C0CB790`, `0x8C0CB978` y `0x8C0CBA64` tuvieron cero. La ruta
      previa está viva; el gate de transición todavía no se activa.
- [x] Añadir al probe los breakpoints de `0x8C0CB596`, `0x8C0CB790`,
      `0x8C0CB7C6` y `0x8C0CB954`, además de los globals del gate de transición.
- [x] Decompilar las rutas upstream `0x8C0699BC` (`LEADER_SELECT`, estado
      `0x0302`) y `0x8C06E0F2` (gate de máscara `0x0100`), y distinguir los
      registradores genéricos `0x8C079B32`, `0x8C07A118` y `0x8C07A156`.
- [x] Ejecutar una sonda idle limpia con esos upstream watchers: el código
      cargó correctamente, pero no alcanzó `LEADER_SELECT`, el gate de evento
      ni el dispatcher UNI. El hit de `0x8C07A118` correspondió a un descriptor
      (`r4=0x8C0CDB98`), no al callback de roster.
- [x] Repetir la secuencia automatizada de Player Select con los mismos
      watchers; produjo el mismo negativo de cobertura y confirmó que las
      tareas de menú no equivalen aún a la escena de roster.
- [x] Identificar y capturar el preparador separado de Player Select:
      `0x8C0EA218` escribe `0x0201`, registra `0x8C0EA2C4` y se activa durante
      el movimiento del cursor. Documentar `0x8C0EA2C4` como tarea por frame y
      evitar vigilarla en ventanas largas salvo con la opción explícita.
- [x] Vigilar el destino real `0x8C369956` con write-watch y recuperar la
      secuencia `0x01 → 0x02 → 0x03 → 0x04 → 0x05`, incluyendo los PCs de cada
      store. Añadir una ventana final (`--post-wait-seconds`) para comprobar
      el callback posterior sin multiplicar el tiempo por acción.
- [x] Confirmar que `0x8C0EA2C4` se ejecuta por frame y que, dentro de esa
      tarea, `0x8C27CB64` alcanza `0x0102`; el contador `0x8C36A320` avanza y
      `0x8C130D71` se activa. El negativo restante ya no es de preparación de
      Player Select, sino de la llamada que consume ese estado.
- [x] Recuperar estáticamente la instalación de `FUN_8C0CB596` desde
      `FUN_8C0CAEE0` (`0x8C0CB5D4 → 0x8C0CB596`, `0x8C0CB5D8 → 0x8C079B32`)
      y separar esa ruta de la tarea Player Select, que no ejecutó el
      registrador en los controles mínimos.
- [x] Decompilar estáticamente `uni_scene_selector` (`0x8C0CD84C`) y
      `uni_scene_dispatcher` (`0x8C0CD9C4`): el selector toma la rama de
      transición desde `0x8C27CB64`, mientras el dispatcher distribuye los
      resultados `0..7` hacia `0x8C0CDAD8`/`0x8C0CDB7C` con sus ocho pools de
      callbacks. Esto fija el mapa de control, aunque aún falta observarlo en
      una transición real.
- [x] Recuperar el padre `FUN_8C066992`: limpia `0x8C27CAA4`, ejecuta
      `0x8C0DB380` y selecciona `FUN_8C0669EE` o `0x8C081BE8` según el bit
      `0x40` de `0x8C369E19`; la ruta normal prepara el estado `0x0301`.
- [x] Separar los escritores estáticos de `0x8C27CB64`: `FUN_8C0950CC` es el
      setter genérico que conserva el estado anterior, mientras
      `FUN_8C0D9C58` y `FUN_8C0D9E30` son resetters de la máquina (ambos
      inicializan ese word a cero; el segundo además fija varios globals de
      escena). El probe incorpora un watchpoint opcional para buscar el
      escritor runtime sin asumir que `0x0102` sea universal.
- [x] Capturar una transición real desde `kofxi_2.state`: `FUN_8C0CB596`
      recibió 25 entradas y observó `0x8C27CB64=0x0303`, contador
      `0x8C27CB90=0` y flags `0x07000000`; las familias de transición
      `0x8C07FFD8`, `0x8C080764`, `0x8C080842` y auxiliares sí ejecutaron,
      pero no llegaron al dispatcher UNI. Esto confirma que el gate fallido
      es el status/contador, no la ausencia de actividad de transición.
- [ ] Vigilar `0x8C0CD84C`, `0x8C0CD9C4`, `0x8C0CDAD8` y `0x8C0CDB7C`,
      registrando selector, `r4`, `r5` y destino indirecto para mapear qué
      valor corresponde a Player Select, demo y juego.
- [ ] Localizar la escritura o transición que cambia `0x8C27CB64` a `0x0102`
      y deja expirar `0x8C27CB90`; después producir el primer hit en
      `0x8C0CB790 → 0x8C0CB978 → 0x8C0CBA64`.
- [ ] Entrar a una transición real de selección/demo/juego y mapear el
      selector `0..7` a la familia de preparadores; sólo después seguir hasta
      `0x8C0C9FB8`/`0x8C0CA038` y Sec3[11]. Forzar un global aislado no basta.
