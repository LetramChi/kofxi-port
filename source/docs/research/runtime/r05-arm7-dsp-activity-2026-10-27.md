# R05 · Frente D: actividad del ARM7 y del mixer/DSP — 27-oct-2026

## Resultado

Se instrumentaron con contadores reversibles (env-gated, solo lectura) el core
ARM7 del AICA (parche `0056`, `DREAM_ARM7_STATS`) y el mixer/DSP (parche `0057`,
`DREAM_MIXER_STATS`) y se ejecutó el replay corto de 5 200 frames. Cierre del
frente D con evidencia, **sin optimización**:

- **El tiempo del ARM7 es espera cooperativa observable del guest.** El core
  ejecuta 250 294 950 instrucciones (65,4 por muestra) porque el AICA le da un
  presupuesto fijo de **512 ciclos por muestra** (`kClockHz 22 579 200 / 44 100`),
  no porque tenga trabajo que hacer. La actividad se concentra en un **bucle
  principal de sondeo en `0x194`** que itera 2 051 806 veces (395/frame, 122,0
  instrucciones por iteración) y, por vuelta, sondea una vez el registro AICA
  `0x2808` y llama cuatro veces a dos rutinas de comprobación que comparan
  punteros de anillo en son RAM. El **95,1 % de sus lecturas son a RAM de sonido
  y solo el 4,9 % a registros AICA**; las escrituras son el 3,3 % de los pasos.
  No hay trabajo de host suprimible sin cambiar ciclos o lecturas.
- **El tiempo del mixer/DSP es modelado obligatorio de audio activo.** De los 64
  canales, solo **3,98 están activos de media** (15 236 835 llamadas de canal
  sobre 244 862 848 posibles); los inactivos ya salen por la hoja temprana de
  `step_channel`. El bucle de 64 canales cuesta **2,0 % del host** y el DSP de
  128 pasos **8,2 %** (19 % y 78 % del mixer). El DSP corre en el **99,2 % de las
  muestras** (programa del driver no vacío: 485,7 M pasos DSP) y las ranuras NOP
  actualizan `ACC` por semántica del DSP, así que no son omisibles.

La única parte potencialmente eliminable —las iteraciones de canales inactivos—
está **acotada por el bucle de canales completo, 2,0 % del host**, por debajo de
la dispersión control del tramo (3,40 %): no es medible ni conservable. R05
permanece abierto.

## Receta e identidad

```powershell
# build con los parches diagnósticos 0056 (ARM7) y 0057 (mixer)
$env:DREAM_ARM7_STATS="1"
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --max-frames 5200 --present-mode immediate --scale 1 --allow-binary-mismatch `
  --out artifacts/performance/r05-arm7-stats-20261027

# corrida aparte para el mixer (DREAM_MIXER_STATS + DREAM_HOST_PROFILE)
$env:DREAM_MIXER_STATS="1"; $env:DREAM_HOST_PROFILE="1"
python scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261027T040623.410322Z `
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --max-frames 5200 --present-mode immediate --scale 1 --allow-binary-mismatch `
  --out artifacts/performance/r05-mixer-stats-20261027
```

- Ejecutable instrumentado SHA-256:
  `d11af15d45cd9df3c38d599c1eb4a113e7bdfdd3b63fe604ddeff4d234a3a7ca`
  (incluye 0056 y 0057).
- Contadores: `recomp/patches/0056-arm7-activity-stats.patch` (solo
  `runtime/src/aica/arm7.cpp`; contadores *file-local*, no cambia `arm7.h` ni el
  tamaño de `Arm7`) y `recomp/patches/0057-mixer-activity-stats.patch` (solo
  `runtime/src/aica/mixer.cpp`). Ambas variables apagadas dejan el comportamiento
  intacto.
- Artefactos: `artifacts/performance/r05-arm7-stats-20261027` (ARM7),
  `artifacts/performance/r05-mixer-stats-20261027` (mixer) y el control sin
  variables `.../r05-texture-stats-off-20261027`.
- El renderer/sondeo del ARM7 necesita el motor de ventana; se usa el mismo modo
  opt-in (immediate + linear, scale 1) de los frentes previos. Las corridas
  instrumentadas sirven para **conteos y clasificación, no para tiempos**.
- Replay fuente: `artifacts/freeplay-windows/20261027T040623.410322Z`.
- Máquina: Windows, Intel Core i7-9750H, NVIDIA RTX 2070 Max-Q.

## ARM7: espera cooperativa, no trabajo suprimible

Histograma exacto por PC de instrucción (5200 frames):

| PC (ARAM) | Pasos ejecutados | Papel |
|---|---:|---|
| `0x1d10`,`0x1d14`,`0x1d18`,`0x1d1c`,`0x1d20`,`0x1d24`,`0x1d28`,`0x1d2c`,`0x1d48` | 8 207 224 (el último, 8 207 223) | Hoja que compara `*(0x12000)` con `*(0x12004)` y vuelve si coinciden |
| `0x0d60`,`0x0d64` | 8 207 223 | Despacho de evento con salida temprana (`movs r1,r1; moveq pc,lr`) |
| `0x2130`,`0x2134`,`0x2138`,`0x213c`,`0x2170` | 2 051 806 | Sondeo del registro AICA `0x2808`; solo copia si cambió |

Estructura recuperada del propio driver (volcado de ARAM con
`DREAM_ARM7_DUMP`, solo lectura):

- `0x2124`: `ldr r1,[0x802808]` (registro AICA) → `ldr r2,[0x1242c]` (espejo en
  son RAM) → `cmp` → **si igual, retorna**; si no, copia una palabra entre dos
  anillos en `0x15000`/`0xB000` y avanza el puntero. Sondeo del buzón SCPU→ARM.
- `0x1d10`: `ldr r1,[0x12000]` / `ldr r2,[0x12004]` → `cmp` → **si igual,
  retorna**. Chequeo de punteros de anillo internos del driver.
- El **bucle principal está en `0x194`** (tres ramas atrás hacia él, desde
  `0x1d4`, `0x1e0` y `0x220`) y contiene las llamadas `bl` a `0x198`
  (`0x2124`), `0x19c/0x1a4/0x1ac/0x1b4` (`0x1d10`) y
  `0x1a0/0x1a8/0x1b0/0x1b8` (`0x0d60`). El conteo cuadra exacto:
  `8 207 224 = 4 × 2 051 806`, y `2 051 806` iteraciones × 122,0
  instrucciones = 250,3 M.

Conteo global del ARM7:

| Métrica | Valor | Por muestra |
|---|---:|---:|
| Instrucciones ejecutadas | 250 294 950 | 65,42 |
| Lecturas | 70 407 373 | 18,40 (`aram` 66 986 307 = 95,1 %; `reg` 3 421 066 = 4,9 %) |
| Escrituras | 8 226 714 | 2,15 (`aram` 5 901 170; `reg` 2 325 544) |
| Iteraciones del bucle `0x194` | 2 051 806 | 0,536 |

Interpretación: el driver de sonido pasa su presupuesto de ciclos **sondeando**
el buzón del SH-4 y sus propios anillos; casi todo es lectura sin efecto neto
(3,3 % de pasos escriben). Es exactamente la "espera ocupada cooperativa" que el
frente D debía distinguir. **No se suprime**: el presupuesto de 512 ciclos por
muestra es estado observable (interleave con el SH-4, IRQ y lecturas del
registro `0x2808`), y saltarse vueltas cambiaría el número de lecturas y la
cuenta de ciclos.

## Mixer/DSP: modelado obligatorio, partes inactivas ya acotadas

Contadores del mixer (5200 frames, 3 825 982 muestras):

| Métrica | Valor |
|---|---:|
| Muestras | 3 825 982 |
| Llamadas de canal con `enabled` | 15 236 835 (3,982/muestra de 64) |
| `dsp_step` con DSP activo | 3 794 916 (99,19 %) |
| `dsp_step` con DSP detenido | 31 066 (0,81 %) |
| Pasos DSP ejecutados | 485 749 248 (128/muestra activa) |

Tiempo de host dentro del mixer (cronómetro, corrida instrumentada de 122,75 s):

| Tramo | ns | % del host | % del mixer |
|---|---:|---:|---:|
| Bucle de 64 canales | 2 458 716 700 | 2,00 % | 19,1 % |
| `dsp_step` (128 pasos) | 10 047 204 000 | 8,19 % | 77,9 % |
| Resto de `sample()` | 382 030 200 | 0,31 % | 3,0 % |
| **Mixer total** | **12 887 950 900** | **10,50 %** | 100 % |

(Con `DREAM_HOST_PROFILE`, la misma corrida atribuye `arm_ms 13 466,5` y
`mixer_ms 13 229,5`; el cronómetro infla ambos lados y solo se usan las
proporciones internas.)

Interpretación:

- Los **60 de 64 canales inactivos** ya toman la salida temprana
  `if (!enabled) { oLeft=oRight=oDsp=0; return false; }` de `step_channel`
  (evidencia de código). El candidato "omitir canales inactivos" está **acotado
  por el bucle completo (2,0 % del host)**; por debajo de la dispersión control
  (3,40 %) no es medible y no se conserva.
- El **DSP de 128 pasos** no es omisible: el driver carga un programa no vacío
  en `MPRO` (99,2 % de muestras activas) y las ranuras todo-cero igualmente
  actualizan `ACC` según la semántica del DSP.
- Los 3,98 canales activos hacen el trabajo real de mezcla; suprimirlo cambiaría
  el PCM, que es salida observable.

## Verificación de equivalencia

Las dos corridas instrumentadas coinciden byte a byte con el **control sin
variables** `r05-texture-stats-off-20261027`:

| Artefacto | SHA-256 (16 hex) |
|---|---|
| `events.ndjson` | `5bbbb58037edef13…` |
| `console-flash-final.bin` | `4f3d39563cc3eb1e…` |
| `replay-audio.wav` | `2f71a8df5a5a57ba…` |
| 14 keyframes (`.ram` + `.cpu.bin`) | idénticos uno a uno |

Además coinciden la línea de guest (`86,754 s`, `17 350 832 794` ciclos, 5 200
frames, pc `0x8c0344d4`) y la línea AICA del informe (`250 294 950`
instrucciones, `86 726` FIQ, `9 901` escrituras de canal, `2 720` escrituras
DSP, 3 canales activos, `3 717 792/3 825 982` muestras no nulas, DSP en marcha).
Los resúmenes `arm7 stats:`/`mixer stats:` solo aparecen con su variable activa.
Regresiones `kofxi.devices` y `kofxi.resume`: 2/2 PASS. `git diff --check`:
limpio.

## Límites

- Un tramo libre de 5 200 frames, no combate ni sesión completa. La estructura
  del driver y las proporciones internas del mixer pueden variar con más voces
  activas (aquí 3,98 de 64), p. ej. en efectos densos.
- Los conteos del ARM7 son exactos por PC; la clasificación de cada rutina
  proviene de leer el código subido a son RAM, no de una traza por frame. Los
  tiempos del mixer son proporciones internas con cronómetro, no tiempos
  absolutos (el instrumento infla lo que mide).
- La cota del candidato de canales inactivos es una **cota superior**; el efecto
  real es aún menor. No se ejecutaron pares no instrumentados antes/después
  porque la cota ya queda por debajo de la dispersión control (3,40 %).
- Una corrida del mismo runtime es regresión, no equivalencia SH-4
  independiente.

## Decisión y siguiente

Frente D **cerrado con evidencia y sin optimización**: el tiempo del ARM7 es
espera cooperativa del guest (presupuesto de ciclos fijo, sondeo del buzón AICA
y de sus anillos) y el del mixer/DSP es modelado obligatorio de audio activo. Se
registra como candidato futuro **no aceptado** "omitir canales inactivos en el
bucle de mezcla", acotado por 2,0 % del host (< dispersión 3,40 %) y por tanto
no conservable sin una medición aislada que lo separe del ruido. Con A, B, C y D
ejecutados, R05 pasa a su cierre de plan (auditoría y estado), sin declarar
fullspeed: la aceptación de audio físico sin cortes y la referencia CPU
independiente de R04 siguen pendientes.
