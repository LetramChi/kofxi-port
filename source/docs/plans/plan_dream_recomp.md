# Plan: recompilación estática de KOF XI AW con dream-recomp

> Plan especializado con cortes históricos. La fuente de verdad a seguir y
> actualizar es el [plan maestro](plan-maestro-decomp-port.md): estado vigente,
> prioridades, hitos H1/H2 y aceptación. Conservar aquí contratos y recetas,
> sin tratar sus estimaciones antiguas como progreso o calendario actual.

> Estado: fases 1–2 implementadas; fases 3–4 en curso, con título, selección y pelea
> renderizados ([mediciones](../research/2026-09-29-fase3-4-arranque-grafico.md)).
> Plan original: 2026-09-29. Base de evidencia:
> [`../research/2026-09-29-spike-dream-recomp.md`](../research/2026-09-29-spike-dream-recomp.md)
> (spike de un día, veredicto *go con condiciones*). Este plan **no
> reemplaza** a [`plan_port_multiplataforma.md`](plan_port_multiplataforma.md)
> ni a la decompilación manual: es una segunda vía a la misma meta.

Convención: **[M]** medido en el spike, **[E]** estimado. Los esfuerzos son de
un desarrollador con contexto, en días de trabajo efectivo.

## 1. Por qué

La decompilación manual (`decomp/kofxi/`) está en 0,62 % del código y el eje
de gráficos/audio en 0 % (`../reports/distancia-a-la-meta.md`). Son ~140
sesiones solo para el eje A, y el eje C ni empieza.

[dream-recomp](../../../dream-recomp) (`/home/tortita/Coding/dream-recomp`)
ataca justo esos dos ejes:

- traduce **todo** el SH-4 a C++ mecánicamente, sin entender cada función;
- trae PVR2 (TA + Vulkan), AICA + ARM7, planificador de interrupciones,
  store queues, TMU y un intérprete de desarrollo como red de seguridad.

Es además compatible con la meta de Switch/PS4: el código generado es C++ sin
codegen en runtime.

## 2. Qué NO es

- **No produce C legible.** Sale C++ generado, una función por función guest.
  No sirve para documentar el juego; Ghidra y `decomp/kofxi/` siguen siendo el
  camino para eso.
- **No cambia el modding de datos** (UNI, gráficos, ROM tools). Eso ya funciona
  sobre la ROM y no depende de este plan.
- Las 94 funciones `verified` pasan a ser **tests de regresión** del recomp
  (mismo comportamiento, dos implementaciones), no trabajo perdido.

## 3. Punto de partida medido [M]

| | |
|---|---|
| Ubicación | `recomp/` en este repo, con dream-recomp como submódulo (migrado el 2026-09-29; el worktree del spike ya no hace falta) |
| Config del juego | `recomp/games/kofxi/` (`kofxi.toml`, `symbols.tsv`, `CMakeLists.txt`); payload en `extracted/` (ignorado por git) |
| Imagen | payload de `decrypted/ax3201p01.fmem1.dec` desde `file+0x100`, 1 189 920 B, cargado en `0x8C010000`, entry `0x8C010000` |
| Compila | sí en aarch64 Asahi; `ctest` 6/6. Sin Vulkan/SDL3 el renderer y el audio se omiten |
| Cobertura del translator | 88,7 % de bytes sin semillas; 88,8 % con las nuestras; 5 699 funciones |
| Funciones ejecutadas de verdad cubiertas | 2 176 / 2 177 (99,95 %), por dirección de entrada |
| Tiempo | traducir 1,6 s; compilar `kofxi_boot` 1 min 28 s |
| Arranque headless | 60 s de guest a 5,5× tiempo real, 3 594 interrupciones, 0 llamadas sin traducir |
| Bloqueo | espera activa sobre `SB_GDST` (`0xA05F7418`): un DMA G1 del cartucho que nunca completa |

Cambios ya hechos (ahora en `recomp/`): 4 líneas en `runtime/boot/boot_main.cpp`
(compilar sin renderer), 4 relocaciones de vectores en el TOML (`0x8C00F400`,
`F500`, `F800`, `FA00`) y `exclude = [0x8c0a9d9c]`.

## 4. Fases

Cada fase tiene una salida verificable. No se pasa a la siguiente sin ella.

### Fase 0 — Cerrar dudas baratas (0,5–1 día [E])

Es la condición 1 del spike: no comprometer trabajo de release sin saber si
hay código fuera de la imagen.

1. **Código fuera de imagen.** Correr el comando de la § 1 del informe (varias
   corridas: attract, arcade, versus, selección de personaje) y listar PCs
   fuera de `0x8C010000–0x8C108B68`. Esperable: solo `0x8C00F400–0x8C00FBFF` y
   `0x8C000000–0x8C00001F`. **Guardar los bitmaps** en `artifacts/` esta vez.
   - Si aparece algo más: es un overlay cargado desde mask ROM. +1–3 días de
     relocaciones (la mecánica ya existe en dream-recomp).
2. ~~Higiene del worktree~~ — **hecho**: la config se migró a `recomp/` y el
   submódulo está agregado (falta commitear).
3. Decidir si el parche de `boot_main.cpp` se manda a upstream (PR pequeño) o
   se mantiene local (hoy: `recomp/patches/0001-...patch`).

*Salida:* respuesta escrita a la pregunta de overlays, bitmaps guardados.

### Fase 1 — Cartucho AW (2–4 días [E]) — **primer entregable**

Nada más se puede medir hasta que el DMA G1 complete.

- Registros `0x5F7000/04/0C/10/14/18/80` (`AW_EPR_OFFSETL/H`,
  `AW_MPR_RECORD_INDEX`, `AW_PIO_DATA` y los de archivo MPR). Hoy solo aparecen
  4 de los 7; el resto se ve al abrir archivos MPR.
- El código va en `recomp/devices/` (no en dream-recomp). Como `boot_main.cpp`
  mapea los dispositivos a mano, hace falta un parche mínimo con un gancho
  para dispositivos extra (opción A); ese `.patch` va en `recomp/patches/`.
- Origen del GD-DMA que sirva bytes del EPR/MPR. Modos: EPR, MPR_RECORD,
  MPR_FILE, con el centinela de banco `0x007FFFFF`.
- Se sirven las `.dec` ya descifradas de `decrypted/` por offset
  (`epr_offset*2`, `mpr_offset + idx*0x40`, `file_abs_offset + 2*mpr_file_offset`,
  según `../decomp/kofxi/cart_io.md`). No hace falta portar el cifrado.
- Guía: `atomiswave.cpp` de Flycast (misma licencia GPL que dream-recomp).
- **Riesgo principal:** acoplar el DMA al modelo de disco de `runtime/gdrom`,
  que hoy solo lee de un `Disc`. Conviene una interfaz de "origen de DMA" en
  vez de imitar un disco.

*Salida:* `kofxi_boot` sale de la espera sobre `SB_GDST` y el juego empieza a
pedir archivos. **Criterio medible:** desaparece el 99 % de muestras de PC en
`0x8C0FD2F8/0x8C1025EC` y aparecen accesos nuevos en el fault log.

### Fase 2 — Placa e I/O (2,5–6 días [E])

Se puede hacer en paralelo con el final de la fase 1 una vez que el juego pase
del DMA.

| Pieza | Detalle | Esfuerzo [E] |
|---|---|---|
| Registros de placa | `0x600280` (monedas JAMMA, por frame), `0x600288`, sondeos `0x600000/4`, `0x01000400/800/1400/1800` | 0,5–1 día |
| Entrada | pad AW como dispositivo maple (difiere del pad DC), tipos de dispositivo, coin | 1–3 días |
| Persistencia | flash/SRAM de configuración y récords (menús de operador en `0x8C04BCC0`) | 1–2 días |
| Estado de boot AW | hoy `Bios::setup_boot` imita una BIOS DC. Validar qué deja el awbios (SRAM/flash/cart) al saltar al juego | incluido arriba |

*Salida:* el juego recibe monedas y botones, y guarda/lee su configuración.

### Fase 3 — Emisor y correctitud (0,5–1,5 días + decisión FP)

- **Bug de `0x8C0A9D9C`:** `emit_unit` no termina con esta función real y
  ejecutada (150 B; pool a mitad del cuerpo). Sospecha no confirmada: el
  `while (changed)` de partición de bloques en `translator/src/emit/emit.cpp`
  (~l.486). Reducir a un caso mínimo, arreglar en upstream si es posible y
  añadir test.
- **13 718 ramas FP en runtime:** el modo FPSCR PR/SZ no se deduce
  estáticamente. Medir su costo real antes de invertir (el spike no lo hizo).
- **119 palabras "not lowered":** clasificarlas (¿datos decodificados como
  código o instrucciones sin cubrir?).

*Salida:* `[functions] exclude` vacío y la traducción completa sin cuelgues.

### Fase 4 — Que dibuje y suene (semanas [E]; el grueso)

Etapas 3–5 de `per-game-bring-up.md`. Aquí se ve si la apuesta paga:

1. Primer display list al renderer (`--stop-on-ta`). Esto responde de un golpe
   la pregunta de gráficos que en la vía manual sigue abierta
   (`../research/2026-09-28-gfx-question.md`).
2. Arranque del ARM7/AICA (hoy parado en pc 0 porque el juego aún no cargó el
   programa de sonido).
3. Attract completo, luego selección de personaje, luego pelea.
4. Fallos de traducción incorrecta: se buscan con el harness diferencial contra
   el intérprete de Flycast (no probado en el spike).

Requiere instalar SDL3 y Vulkan para ver ventana y oír audio (no están en el
host; hasta entonces solo `--wav` y capturas).

*Salida:* attract y una pelea completa jugables en ventana.

### Fase 5 — Release sin intérprete (días–semanas [E])

100 % de lo ejecutado traducido, sin `DREAM_DEV_INTERPRETER`. Cada hueco que el
intérprete absorbía se vuelve un tope duro. Usar la unión de cobertura
dinámica (`pc_coverage.json`, ahora en aumento) como lista de verificación.

### Fase 6 — Portabilidad y mods (abierta)

Compilar en Windows/macOS y, después, Switch/PS4 (sin codegen en runtime: el
C++ generado ya cumple). Ganchos para mods (widescreen, 60 fps) sobre el código
nativo.

## 5. Resumen de esfuerzo

| Fase | Esfuerzo [E] | Acumulado |
|---|---:|---:|
| 0 dudas baratas | 0,5–1 d | 1 d |
| 1 cartucho AW | 2–4 d | 5 d |
| 2 placa e I/O | 2,5–6 d | 11 d |
| 3 emisor | 0,5–1,5 d | 12,5 d |
| **Hasta "el juego pide assets y recibe input"** | | **≈ 1–2,5 semanas** |
| 4 dibuja y suena | semanas | — |
| 5 release | días–semanas | — |

El tramo cierto (fases 0–3) es corto. **La incertidumbre está entera en la
fase 4**: upstream reconoce que ningún título ha pasado las 7 etapas y que las
etapas 4–5 son "el grueso". No hay que leer la estimación de 1–2,5 semanas como
"juego funcionando".

## 6. Puntos de decisión

- **Tras la fase 0:** si hay overlays de código, recalcular fase 5.
- **Tras la fase 1:** si el DMA sale limpio y el juego pide assets, seguir. Si
  el modelo de cartucho resulta mucho más intrincado de lo previsto (p. ej.
  temporización del DMA), parar y reevaluar.
- **Tras el primer display list (fase 4.1):** es el verdadero go/no-go. Si el
  renderer de dream-recomp dibuja la pantalla de título de KOF XI sin trabajo
  de reversing gráfico, la vía recomp gana claramente. Si no, la vía manual
  sigue siendo la principal y este plan queda como oráculo de comportamiento.

## 7. Riesgos

| Riesgo | Mitigación |
|---|---|
| dream-recomp es joven: solo Crazy Taxi juega, con un bug de emisor abierto (`docs/handover.md` allí) | Usar el harness diferencial; contribuir fixes a upstream; no depender de un solo título como prueba |
| Proyecto de pocos autores | Mantener la rama local con nuestros cambios mínimos; los cambios de KOF van en `games/kofxi/` |
| Overlays de código no descartados | Fase 0 |
| El juego es un VM de tareas con muchas llamadas indirectas | Cierre iterativo con el log de destinos sin traducir + cobertura dinámica propia |
| Flycast se degrada tras horas (memoria del proyecto) | Recargar savestate antes de depurar; no confundir con fallos del recomp |
| Licencia | dream-recomp y Flycast son GPL. No se versiona ningún dato del juego |

## 8. Convenciones de trabajo

- **Todo el código va en este repo, bajo `recomp/`.** dream-recomp es un
  submódulo (`third_party/dream-recomp`, fijado en `51a148c`) que **no se
  edita**: lo mantiene otro equipo. Config y dispositivos en `recomp/`; los
  cambios inevitables a upstream, como `.patch` en `recomp/patches/` (se aplican
  sobre una copia de `boot_main.cpp` al configurar). Nada de datos del juego en
  git. Ver `recomp/README.md`.
- El worktree `/home/tortita/Coding/dream-recomp-kofxi-spike` queda obsoleto:
  ya se migró todo; se puede borrar.
- Aislar `XDG_DATA_HOME` en toda corrida de flycast (un cold boot borra el save).
- Delegar la implementación mecánica a subagentes `sonnet` (presupuesto de
  tokens limitado); el diseño del dispositivo de cartucho y los puntos de
  decisión los revisa una persona.
- Cada fase deja una nota en `docs/research/` con números medidos, marcando
  **[M]**/**[E]** como en el spike.

## 9. Primer paso concreto

Fase 0, punto 1: correr `scripts/kofxi/run_pc_coverage.py` en varios modos
guardando los bitmaps, y aplicar el filtro de PCs fuera de imagen. Es barato,
no toca dream-recomp y define el alcance de todo lo demás.
