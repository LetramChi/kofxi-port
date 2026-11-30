# Modos y Quick Shift: primer incremento de ejecución (5-nov-2026)

## Alcance y corrección de diagnóstico

El usuario autorizó ejecutar los cuatro frentes del
[plan](../../plans/plan-modos-precarga-rendimiento.md). Este informe registra un
incremento, **no el cierre de los cuatro frentes**, de F7 ni de R05.
No se modifican el ROM, el submódulo ni los archivos UNI del colaborador.

El diagnóstico anterior fue demasiado categórico: `guest_updates` cuenta entradas
de caché cuyo origen difiere de la copia anterior; no identifica el escritor ni
demuestra que el fondo esté animado por software. Reutilizar saves cambió el
frame de readiness de 6030 a 5862. Por eso no era válido llamar «idle» al frame
7574 ni afirmar que el Quick Shift estaba limpio.

La corrida nueva `artifacts/modes-perf/20261105-stage-baseline/` usa directorio,
flash y settings aislados y spec no interactivo. Readiness = 6030; el bache
empieza en 7742 = **fight_frame 1712**, cuando Ash pasa de acción 94 a 85;
Oswald entra en 1713. Esta receta es AC, no BD.

## C: causa medida y optimización

`0055-render-stage-log.patch` separa en cada render lento preparación, accesos
de texturas, seguimiento VRAM, espera GPU y creación de pipelines.
En la ventana del cambio:

- ~34 ms dentro de `texture_get`;
- ~0,28 ms de seguimiento VRAM;
- ~1,2–1,4 ms de espera GPU;
- ningún pipeline nuevo.

`0057-texture-trace.patch` añade `KOFXI_TEXTURE_TRACE=archivo.csv`: serial de
render, TCW/TSP, dimensiones, dirección VRAM, formato, VQ/mip, hit/decode y
tiempos separados de decode/upload. En
`artifacts/modes-perf/20261105-texture-trace/textures.csv`, una textura 1024×1024
cuesta ~23 ms de decode frente a ~0,1–0,5 ms de upload. La traza con I/O no es
la medición final de plazos. Las direcciones aún no se atribuyen a tablas de
recursos del juego: la enumeración C.1 es parcial.

El decoder recorre los bits x/y para cada texel al calcular Morton/twiddle.
`0058-texture-twiddle-lookup.patch` calcula por decode las contribuciones de
cada eje y combina `x_bits | y_bits`: O(ancho+alto) recorridos de bits en lugar
de O(ancho×alto). Conserva la función original como definición, incluido el
caso rectangular, VQ por bloques y YUV por pares. No omite texturas ni difiere
actualizaciones visibles. No introduce precarga, subrects ni otro algoritmo
de render.

### Comparaciones A/B en el mismo ejecutable

macOS arm64/M2 Pro, MoltenVK, ROM original, RTC=1, escala 1, presentación
inmediata, **sin audio y sin pacing**. Cada rama usa flash y settings nuevos,
sin entrada física de juego. `KOFXI_TEXTURE_REFERENCE=1` conserva el bucle
previo; su ausencia activa las tablas. `DREAM_RENDER_DIGEST` verifica cada
render; el coste del digest está presente en ambas ramas.

| Escenario | Frames de combate | Máximo previo | Máximo con tablas | >20 ms previo → tablas | p99 tablas |
|---|---:|---:|---:|---:|---:|
| Ash→Oswald (AC) | 2000 | 41,746 ms | 9,463 ms | 11 → 0 | 9,404 ms |
| Ash→Shen (BD) | 2200 | 42,821 ms | 9,457 ms | 10 → 0 | 9,366 ms |

En ambos pares coinciden **todos los digests por render y todas las muestras
de combate** (incluidos ciclos/IRQ/inputs). Se cumple el umbral de C en estas
dos corridas unthrottled, no en todo el juego ni en la sesión manual original.

Artefactos:

- `artifacts/modes-perf/20261105-twiddle-ab/comparison.json`;
- `artifacts/modes-perf/20261105-twiddle-shen-ab/comparison.json`.

Ejecutables de esos pares (SHA-256, conservado en cada JSON):

- AC: `17dcb8afae0ae9ea63327af58d92352383c9b5d4b26c99f3bfb1a38661129ad5`;
- BD: `d9e3cb173fc9662d9e5227398dfeb120069f91d1f6ff5ffed2a122809447683a`.

Son revisiones locales intermedias; los cambios posteriores del lanzador
requieren regresión. No se infiere equivalencia frente a hardware independiente.

### Par con audio y ritmo real

`artifacts/modes-perf/20261105-twiddle-shen-paced-audio/comparison.json` añade
2200 frames de combate BD, esta vez con dispositivo de audio abierto y pacing
del guest (presentación inmediata, no vsync). Ejecutable SHA-256
`566c9f3d1d5460331109ffbc59d278f991885132ccaeee1a3f57138576dbb09e`.

| Decoder | p50 | p99 | Máximo | Frames >20 ms |
|---|---:|---:|---:|---:|
| Referencia | 16,684 ms | 17,624 ms | 45,358 ms | 10 |
| Tablas | 16,684 ms | 17,441 ms | 17,720 ms | 0 |

Coinciden todos los digests y muestras de combate entre ambas ramas. También
coinciden con el par BD sin audio. El log de la rama optimizada confirma audio
por dispositivo: 6 055 165 muestras, **0 descartadas**, 3325 todavía en cola al
salir. Esto no mide underruns del dispositivo, latencia ni calidad auditiva;
no acredita audio perfecto. El umbral de C se cumple también en este par paced,
sin extenderlo a otros escenarios ni al modo vsync.

Receta (cada `--out` debe ser nuevo):

```sh
python3 scripts/bench_recomp_quick_shift.py --out artifacts/modes-perf/mi-ac
python3 scripts/bench_recomp_quick_shift.py \
  --scenario recomp/scenarios/f4-teams-quick-shift-shen-window.toml \
  --out artifacts/modes-perf/mi-bd
```

El arnés conserva órdenes, entorno de medición, hashes del ejecutable/escenario,
flashes, logs, CSV de frames y digests. El input no es interactivo. No reutiliza
salvados ni modifica los artefactos anteriores. Admite `--paced --audio` para
otra condición que debe reportarse por separado.

### Pruebas dirigidas

- Rojo de rendimiento antes de 0058: 8 decodes Palette8 de 1024×1024,
  referencia 173,520 ms frente a parche previo 169,659 ms; falla la mejora mínima.
- Verde tras 0058: `kofxi.texture_decode` compara píxeles con el decoder fijado
  compilado en otro namespace, para formatos 0–6, tamaños rectangulares,
  mip/VQ y benchmark sintético. El código original no se modifica.
- `kofxi.texture_cache`: regresiones de uploads/reutilización; se amplía con
  writes al mip no usado, nivel base y codebook VQ para comprobar 0054.
- La regresión final de este incremento pasa las seis suites dirigidas:
  launch_profile, devices, texture_decode, system_menu, texture_cache y resume.
  Incluye los casos nuevos mip/VQ de texture_cache. Pasan también los dos tests
  Python del cálculo de intervalos y del rechazo de muestras sin combate.
- Compilan `kofxi_boot` y las pruebas de perfiles en builds macOS con renderer
  y headless. El verificador de descifrados confirma los ocho `.dec` y payload
  originales; no se regeneraron ni modificaron.

## A: lanzador y perfiles internos

`0056-launcher-profiles.patch` añade pantalla previa a la primera instrucción
guest, selección Arcade/Versus/Training y seis slots de equipo. Se persisten
`char0`…`char5`; se evita repetir personajes dentro de un equipo. Primera versión:
roster normal 0–32, orden ABC y líder en primer slot. Arcade conserva su flujo
normal y no consume los equipos del perfil.

`--launch-menu --window` abre la pantalla explícitamente. Las sesiones de
ventana sin límites ni escenario la abren automáticamente; una medición con
`--max-frames`/`--max-seconds` no. `--mode arcade|versus|training` elige perfil
sin abrir la pantalla. Se rechaza mezclar esas órdenes con un escenario/replay
diagnóstico, en lugar de sustituirlo silenciosamente.

Versus/Training construyen su spec internamente: no requieren Python ni
`KOFXI_VERSUS_SPEC`. Todavía conducen la selección mediante el driver, no son
el salto directo B. Sesiones interactivas sin duración fija; salida por ventana
o menú. Cada sesión crea un directorio nuevo bajo `KOFXI_SAVE_DIR/sessions/`
(por defecto `recomp/saves/sessions/`) y conserva el perfil y muestras cada
60 frames, no un registro por frame ilimitado.

Training es un **perfil del port**, no un modo original completo: P2 humano
inmóvil si no recibe input, salud del punto a 112, recursos DM/LDM y skill a
224, reloj real sostenido a 99 una vez listo. No incluye grabación de dummy,
análisis de combos ni garantía contra KO ocurrido entre dos polls. No confundir
DM/LDM (`team+0x88`) con skill (`team+0x8C`).

La imagen `artifacts/modes-perf/20261105-twiddle-ab/launcher-fixed.png` procede del
test de dibujo, **no** acredita navegación física en ventana. Se acortó el pie
para evitar que el texto excediera la tarjeta. La selección/persistencia en
ventana requiere verificación adicional antes de cerrar A. Los perfiles sí se
ejecutaron headless en directorios nuevos:
`artifacts/modes-perf/20261105-launch-profiles/summary.json` registra Versus y
Training hasta frame 9000, readiness en 5969 y sin errores del driver. En la
última muestra (fight_frame 3000), Training conserva salud 112/112, medidor
224/224 y reloj 99; Versus deja correr el reloj a 67. Arcade sólo tiene smoke
de 1000 frames en este incremento, no aceptación de combate.

## B y D: descubrimiento, sin salto inseguro

La lectura de `main_loop.h/.c`, el informe `scene-scheduler-2026-09-23.md` y el
emitido confirma que no hay un PC universal de «iniciar combate»:

- `0x8C0EAB7C` instala una ruta normal/Leader, no construye por sí solo pelea;
- `0x8C0EA44C` espera la bandera de recursos `0x8C217544`;
- `0x8C0EA498` consulta estado del selector y avanza el descriptor mediante
  `0x8C079B50` con contexto en r4;
- el modelo C de `main_loop` sólo recupera observables, no inicializa roster,
  tareas, recursos ni resultado.

Se añade `KOFXI_LAUNCH_TRACE=1` al driver: hasta 32 fronteras de escena y primera
entrada en siete funciones candidatas, con RAM/CPU locales y contexto de la
bandera/selector. Encadena el hook de llamadas previo, sin sustituir el probe
del colaborador. Es lectura de diagnóstico,
no mecanismo de restauración ni fixture de aceptación UNI. El siguiente paso
es extraer del estado observado las tareas y barreras que se deben reconstruir.
La corrida `artifacts/modes-perf/20261105-launch-entry-trace/` captura:

| Entrada | Frame | r4/contexto | Estado observado |
|---|---:|---|---|
| `0x8C0EA218` | 47 | `0x8C213C54` | humanos 0, roster/orden todavía 255 |
| `0x8C0CA038` | 5040 | `0x8C213C54` | humanos 1, equipos 0/1/2 y 7/6/9, orden ABC, asignaciones 128/1/2; salud aún 0 |

No se observaron las otras cinco entradas en este recorrido: **no se debe
imponer la ruta `0EA44C/0EA498` del estudio histórico a esta sesión**. La entrada
concreta candidata es `0CA038`: en el emitido fija escena `0x0303` mediante
`0950CC`, instala `0CD9C4` mediante `07A118`, registra descriptor `111C14` vía
`07A156` y tarea `0CA0C8` con el contexto original vía `079B32`. Hay snapshots
de entrada, no sólo de vblank, para seguir esas dependencias. `entry-analysis.json`
conserva el roster/orden observado; el recorrido de listas de tareas usado como
sonda devuelve cero en esas dos entradas y no demuestra ausencia de tareas.

No se cambia el PC desde vblank ni se activa un rematch que conserve tareas
colgantes. **B no está implementado; D sigue dependiendo de B.** El siguiente
spike debe reconstruir los datos previos a `0CA038` y conservar registro/carga
de sus tareas en lugar de restaurar estos dumps como un savestate.

## Verificación posterior: ¿sigue el slowdown en Quick Shift?

Corridas nuevas, cada una en directorio propio, escenario no interactivo,
`KOFXI_SLOW_FRAME_MS=20`, tres repeticiones y detección de escena por muestras
(no por offset supuesto). BD Ash→Shen, 2200 frames de combate:

| Condición | p50 | p99 | Máximo | >20 ms | Frames lentos cerca del shift | Audio |
|---|---:|---:|---:|---:|---:|---|
| BD vsync + audio, rep. 1–3 | 16,680 ms | 17,42–17,64 ms | 17,70–17,84 ms | 0 | 0 | 0 muestras descartadas |
| BD vsync sin audio, rep. 1–3 | 16,680 ms | 17,40–17,55 ms | 17,71–17,86 ms | 0 | 0 | — |
| BD inmediato + audio, con pacing | 16,684 ms | 17,44 ms | 17,72 ms | 0 | 0 | 0 descartadas |
| BD inmediato sin audio (sin pacing) | 8,31 ms | 9,37 ms | 9,45 ms | 0 | 0 | — |
| AC vsync + audio, rep. 1–3 | 16,680–16,682 ms | 17,51–17,59 ms | 17,69–17,81 ms | 0 | 0 | 0 muestras descartadas |
En las tres repeticiones con vsync el cambio ocurre en el **mismo**
`fight_frame 1713` y el pico de la ventana del shift no aparece en ninguna de
las dos variantes AC y BD. El máximo de 17,8 ms no es un frame doble: un frame
perdido con vsync se vería como ~33 ms. Es jitter de entrega de 1–1,2 ms
alrededor de 16,68 ms. No se observó ningún frame >20 ms en 6×2200 frames con
vsync ni con presentación inmediata.

Evidencia: `artifacts/modes-perf/20261106-quickshift-vsync-audio/summary.json`,
`artifacts/modes-perf/20261106-quickshift-ac-vsync-audio/summary.json` y
`artifacts/modes-perf/20261106-quickshift-vsync/summary.json`. Las corridas de
este último directorio se lanzaron con un error de bandera en el script y
salieron **sin audio**; se conservan como tales y no se presentan como si
tuvieran sonido. Esas repeticiones no recogieron digest de render: el resumen lo
marca con `digest_collected: false`, no como paridad demostrada.

### Lo que la traza dice sobre precargar

`scripts/analyze_texture_trace.py` cruza `textures.csv` con `frames.csv` y
marca el primer uso real de cada clave `(tcw, tsp)`:

- 215 449 peticiones de textura en 8231 frames;
- **0 primeros usos durante el combate**;
- sólo 5 peticiones >1 ms en toda la corrida (11,18 ms acumulados), todas antes
  de `ready`;
- el peor decode posterior a `ready` es 1,97 ms en `fight_frame 1365`;
- con el decoder actual, la textura 1024×1024 más cara tarda **2,969 ms** por
  decode (antes ~23 ms); ninguna otra supera 0,6 ms.

Esto respalda la intuición del usuario: **las texturas del combate no aparecen
de la nada**; ya están y se reutilizan. El coste que quedaba era convertir a
formato de GPU un contenido que el juego ya tenía, y en esta escena casi todo
el trabajo caro ocurre en las ventanas de carga previas, no en el shift.
Precargar durante la carga sigue teniendo sentido para esas ventanas
(máximo 3,35 ms), pero **no cambiaría el Quick Shift medido**: no hay primeros
usos que adelantar allí. La actualización parcial tampoco tiene objetivo en
esta ventana: los frames del shift ya no acumulan re-decodificaciones grandes.
Sigue pendiente el mapeo `Sec22 → VRAM` para precargar recursos antes de que
los pida la primera lista de un combate nuevo; no se ha tocado el parser UNI.

## Mipmaps: probados y descartados (6-nov)

Antes de tocar el renderer se comprobó si el juego pide mipmaps. Traza de
texturas con el bit 31 del TCW:

| Ruta | Peticiones | Mipmapped |
|---|---:|---:|
| Combate BD Ash→Shen | 215 449 | **0** |
| Attract, menús y selección (4000 frames) | 132 184 | **0** |

No hay nada que corregir: KOF XI no usa cadenas de mipmaps en lo observado. Aun
así se implementó una cadena generada en CPU (nivel base + box filter, subida
por niveles) y se midió:

- con todas las texturas: 2 frames >20 ms, máximo 75,5 ms y 40 448 muestras de
  audio descartadas;
- con umbral ≤256 px: un frame de 28,7 ms antes del combate y 0 muestras
  descartadas; el resto limpio;
- captura del frame 8000 con y sin mipmaps: **0 píxeles distintos**.

El coste venía del mayor tamaño de imagen y de la presión del presupuesto, no de
un beneficio visible. Se retiró el parche y su prueba. Evidencia:
`artifacts/modes-perf/20261106-mips-vsync/` (regresión),
`20261106-mips-small-vsync/` (umbral), `20261106-mips-visual2/` (capturas) y
`20261106-mip-probe/textures.csv` (0 peticiones en menús).

## Pendientes explícitos
- Validar navegación real del lanzador y perfiles completos, incluido combate
  Arcade; no presentarlo como menú original del guest.
- Ampliar pacing/audio a repeticiones, vsync y más equipos/etapas; la sesión
  manual del usuario sigue siendo una referencia distinta.
- Mipmaps no aplica: el juego no marca texturas mipmapped; el intento se retiró
  tras medir regresión sin cambio visual.
- Enumerar recursos antes de su primer uso y evaluar precarga; sigue pendiente
  aunque 0058 quite este bache. Subrects sólo tras medir el coste residual.
- Entrada preparada B y revancha D, con comparación de estado, recursos y
  memoria por vuelta. Sin declaraciones de cierre ni commits/push automáticos.
