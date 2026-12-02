# Spike de factibilidad: dream-recomp con KOF XI Atomiswave — 2026-09-29

Pregunta: ¿puede `dream-recomp` (recompilador estático SH-4 para Dreamcast,
C++) traducir y arrancar el binario de KOF XI AW de este repo?

**Veredicto corto: GO CON CONDICIONES.** El binario se traduce y el juego
arranca de verdad bajo dream-recomp (kernel, timers, 3 594 interrupciones en
60 s de guest). Se atasca en el primer dispositivo que falta: el cartucho AW
(DMA G1). La distancia medida está en la sección 5; los esfuerzos son
estimaciones, no medidas.

Convención: **[M]** medido en este spike, **[E]** estimado.

## Entorno y artefactos

- dream-recomp: worktree `/home/tortita/Coding/dream-recomp-kofxi-spike`,
  rama `kofxi-spike` (desde `51a148c`), sin commits. Config del juego en
  `games/kofxi/` (`kofxi.toml`, `kofxi_noseeds.toml`, `kofxi_ghidra.toml`,
  `symbols.tsv`, `CMakeLists.txt`). `games/kofxi/extracted/` (payload) está
  ignorado por git: no hay datos del juego en el árbol versionable.
- Único cambio a código de dream-recomp: 4 líneas en
  `runtime/boot/boot_main.cpp` (ver 2).
- Este repo (kofxi): solo este informe.
- Host: Linux aarch64 (Asahi, Fedora 44), 12 núcleos, 15 GB RAM.

## 1. ¿Código fuera de la imagen?

**Conclusión: no hay evidencia de código que no esté en la imagen del EPR,
salvo lo que la propia imagen copia a RAM baja. La pregunta dinámica queda
abierta para fases posteriores del juego (ver comando abajo).**

Evidencia:

- Imagen [M]: `decrypted/ax3201p01.fmem1.dec` mide 8 388 608 B. La cabecera
  `SYSTEM_X_APP` ocupa `0x100`; el payload (`file+0x100`, longitud
  `0x122820` = 1 189 920 B) se carga en `0x8C010000..0x8C13281F`, entry
  `0x8C010000` (`docs/decomp/kofxi/README.md`, cabecera leída con xxd). El
  código llega hasta `0x8C108B68`; el resto es datos.
- Copias de código a RAM [M, runtime bajo dream-recomp]: en el arranque el
  juego copia 4 stubs de vectores desde la imagen a `VBR+0x000/0x100/0x400/
  0x600`: `0x8C00F400` (52 B desde `0x8C0399EC`), `0x8C00F500` y `0x8C00F800`
  (52 B desde `0x8C039958`), `0x8C00FA00` (80 B desde `0x8C039990`). Todo el
  código copiado sale de la imagen; con esas 4 relocaciones en el TOML las
  llamadas sin traducción bajan a 0 (antes: 2 392 en 20 s, solo esos dos
  destinos).
- `startup_install_vectors` (`0x8C0102FA`) copia 8 dwords a `0x8C000000`
  (stub de halt/rte/rts). También viene de la imagen
  (`docs/decomp/kofxi/startup.md`).
- Escrituras a bytes de la imagen en zona de código [M]: en 20 s cambian 4
  rangos (36 B en total) entre `0x8C03998C` y `0x8C03C91C`. Desensamblados,
  son palabras de pool de literales y punteros de los stubs, no
  instrucciones. El emisor ya trata esos casos (`no_fold`, pasada 0 de
  `emit_unit`). Los otros 79 rangos cambiados son datos (`>= 0x8C1164CC`).
- La rama de "monitor de debug Sega" en `0x8C004000` está muerta en AW
  retail (`startup.md`).
- Lo que no se puede afirmar todavía: el juego carga assets desde las mask ROM
  con `cart_io` (loader MPR_FILE `0x8C03F218`, `cart_io.md`; no descomprime
  en ese módulo, `pk-lz-pal.md` para PK-LZ). Ningún doc ni escaneo estático
  descarta que algún blob de las mask ROM sea código ejecutable (overlays) en
  pantallas que el spike no alcanza. Los bitmaps de `KOFXI_PC_TRACE` no se
  conservaron (solo `pc_coverage.json`, que ya está proyectado sobre
  funciones de la imagen y por tanto no puede ver PCs fuera de ella).

Para cerrarla (no lo ejecuté: abre flycast; el runner ya aísla `XDG_DATA_HOME`
en un tmp, pero preferí no lanzarlo):

```
cd /home/tortita/Coding/kofxi_aw_modding
python3 scripts/kofxi/run_pc_coverage.py --out $SCRATCH/cov.bin --duration 300 --pad-drive
python3 - <<'E'
bm=open('cov.bin','rb').read()
out=[0x8C000000+2*i for i in range(len(bm)*8) if bm[i>>3]>>(i&7)&1]
bad=[a for a in out if not (0x8C010000<=a<0x8C108B68)]
print(len(out),len(bad),[hex(a) for a in bad[:50]])
E
```

Esperable: los PCs fuera de rango deben caer en `0x8C00F400..0x8C00FBFF`
(stubs) y `0x8C000000..0x8C00001F`. Cualquier otro PC es código cargado. Hay
que repetir con la unión de varias corridas (attract, arcade, versus), porque
un overlay solo aparece al entrar en ese modo.

## 2. Compilar dream-recomp

**Compila en este host [M].** Comandos:

```
cd dream-recomp-kofxi-spike
git submodule update --init --recursive        # libchdr
cmake -S . -B build -DDREAM_DEV_INTERPRETER=ON [-DDREAM_WERROR=OFF]
cmake --build build --parallel 8
ctest --test-dir build                          # 6/6 pasan, 1 skip (dcdisc.pytest)
```

- Dependencias: ninguna dura faltó. `cmake` reportó `Vulkan TRUE, SDL3 0`:
  el backend Vulkan y el audio se omiten automáticamente (sin SDL3 no hay
  ventana ni sonido; `--wav` sigue funcionando). glslc no se necesitó.
- Dos problemas en el árbol upstream cuando no hay renderer (hallazgos, no
  arreglados en upstream):
  1. `runtime/boot/boot_main.cpp` no compila sin `DREAM_WITH_RENDERER`:
     `--present-mode` usa `dream::render::vk::Window::PresentMode` fuera de
     `#ifdef` (`error: 'PM' has not been declared`). Parcheé 4 líneas (rama
     `#ifndef DREAM_WITH_RENDERER` que ignora el argumento).
  2. Con el parche sigue fallando por `-Werror=unused-but-set-variable`
     (5 variables solo usadas con renderer). Se resuelve con
     `-DDREAM_WERROR=OFF`.
- Tiempos [M]: configurar+compilar todo el proyecto ≈ 1 min; el target
  `kofxi_boot` (45 MB de C++ generado, `-O1`) compila en 1 min 28 s con 4
  trabajos; traducir todo el juego tarda 1,6 s. RAM del host no fue problema.

## 3. Config de título y cobertura del translator

**El translator acepta una imagen cruda [M].** `[binary] path` apunta a un
fichero plano y `load_address`/`link_address` se dan a mano; no hace falta
IP.BIN ni GDI. Se extrajo el payload (`file+0x100`, 0x122820 B) a
`games/kofxi/extracted/kofxi_payload.bin` (ignorado por git). Los literales del
juego usan direcciones `0x8C…`, así que `link_address = load_address =
0x8C010000` (Crazy Taxi usa `0x0C010000` como link).

Config mínima:

```toml
[binary]
path = "extracted/kofxi_payload.bin"
load_address = 0x8C010000
link_address = 0x8C010000
entry = 0x8C010000
[functions]
exclude = [0x8c0a9d9c]   # ver hallazgo
extra = [...]            # semillas
```

### Líneas `coverage:` [M]

| Config | Semillas | Línea |
|---|---|---|
| `kofxi_noseeds.toml` | solo `entry` | `coverage: 840678 of 948140 bytes decoded (88.7%); 51788 bytes are neither instruction nor literal pool, in 478 runs of 16 bytes or more` |
| `kofxi_ghidra.toml` | 3 589 funciones de `ghidra_symbols.json` | `coverage: 841332 of 947780 bytes decoded (88.8%); 51022 …, in 482 runs …` |
| `kofxi.toml` | 3 589 + 697 `probable_new_entries` (4 286) + 89 símbolos | `coverage: 841354 of 947918 bytes decoded (88.8%); 51024 …, in 482 runs …` |

Las semillas casi no cambian el porcentaje porque descubrimiento (llamadas +
punteros en pools + barrido) ya encuentra 5 699 funciones desde el entry. Los
~51 KB "ni instrucción ni pool" son mayoritariamente datos entre funciones. Sin
semillas, el pase de punteros acepta 9 485 de 18 701 candidatos: parte serán
falsos positivos (datos decodificados como código), lo que infla las 5 699
funciones (el juego real tiene ~4 286 entradas conocidas).

### Contra las 2 177 funciones ejecutadas de verdad [M]

Criterio: la dirección de inicio de cada función con `exec_slots > 0` en
`pc_coverage.json` es un entry emitido. Es una cota, no una cobertura de
instrucciones: los bitmaps originales no se guardaron.

| Config | Entradas ejecutadas cubiertas | Faltan |
|---|---:|---|
| sin semillas | 2 174 / 2 177 (99,9 %) | `0x8c07c854`, `0x8c0a9d9c`, `0x8c0f3254` |
| Ghidra | 2 174 / 2 177 | `0x8c08394c`, `0x8c0a9d9c`, `0x8c0f3254` |
| Ghidra + probables | 2 176 / 2 177 (99,95 %) | `0x8c0a9d9c` |

Por bandas (descubrimiento sin semillas, criterio "dentro de un rango
emitido"): plataforma 904/904, juego 968/969, runtime 304/304.
`0x8c0a9d9c` falta solo porque hay que excluirla (siguiente hallazgo).

### Hallazgo: el emisor no termina con `0x8C0A9D9C` [M]

`dream-translate game` se quedó >13 min al 100 % de CPU en `emit_unit` (sin
salida). Se aisló probando cada función por separado con `dream-translate
emit` y un timeout de 5 s: **1 de 5 700 cuelga**, `0x8C0A9D9C..0x8C0A9E32`
(150 B, función real y ejecutada: `add #-12,r15`, bucle con `@(4,r15)` y
palabra de pool `0x8C38DB20…` a mitad del cuerpo). No cambia con
`--no-fold`/`--no-irq`. Causa no verificada; sospecha (no confirmada): el
bucle de partición de bloques de `FunctionEmitter` (`while (changed)` en
`translator/src/emit/emit.cpp` ~l.486), que puede no converger con este
patrón de etiquetas/pool. Workaround: `[functions] exclude`; esa función queda
sin traducir y pasa al intérprete de desarrollo. Para release hace falta
arreglarlo. [E] 0,5–1,5 días.

Otros números del emisor [M]: 5 699 funciones, 427 928 instrucciones, **119
palabras "not lowered"**, **13 718 ramas de FP en tiempo de ejecución** (modo
FPSCR PR/SZ no deducible: riesgo de rendimiento/correctitud, no bloqueante),
72 tablas de `switch` recuperadas.

## 4. Arranque headless con el intérprete de desarrollo

`kofxi_boot` enlaza [M]. Comando:

```
build/games/kofxi/kofxi_boot --config games/kofxi/kofxi.toml --no-audio \
  --max-seconds 60 --rtc-seed 1 --report r.txt [--suggest-config s.toml]
```

**Resultado [M]:** sin disco (`[disc]` es opcional), el juego ejecuta el CRT,
inicializa el kernel, instala vectores y llega a planificar tareas:

- 60 s de guest = 12 000 M ciclos en 11 s de host (5,5× tiempo real), 3 596
  frames, 3 594 interrupciones (vblank a 60 Hz), 3 592 cambios de tarea por
  `rte`. Cero trampas, cero fallos, **0 llamadas sin traducción** (con las 4
  relocaciones de vectores; sin ellas 2 392 hacia `0x8C00F400/0x8C00FA00`).
- **Bloqueo:** 99 % de las muestras de PC (`--sample`, 100 000 muestras) caen
  en `0x8C0FD2F8` (52 %), `0x8C1025EC` (38 %) y `0x8C0FD088` (8 %). Es una
  espera activa sobre `SB_GDST` (`0xA05F7418`, byte leído en `0x8C0FD2F8`;
  literal confirmado en el pool `0x8C0FD310`) dentro del bucle de
  `0x8C1025E0`: el juego lanzó un DMA G1 (cartucho) que nunca completa. 0 TA,
  0 renders, 0 transferencias de maple, 0 sectores GD-ROM.
- El ARM7 de AICA queda parado en pc 0 (el juego todavía no cargó el
  programa de sonido).

### Inventario de dispositivos/registros sin mapear [M] (60 s)

Ordenado por frecuencia; "cuándo" indica si es por frame o solo al inicio.

| # | Dirección | Acceso | Veces | Significado (fuente) |
|---:|---|---|---:|---|
| 1 | `0xA0600288` | w1 | 3 623 | registro AW `0x00600288` (Flycast: "???, Dolphin Blue", escritura sin efecto). Por frame. |
| 2 | `0xA0600288` | r1 | 3 592 | ídem, devuelve 0 en Flycast. Por frame. |
| 3 | `0xA0600280` | r1 | 3 592 | **entrada de monedas JAMMA** 1P/2P (bits 0–3 activos en bajo). Flycast `atomiswave.cpp`. Por frame. |
| 4 | `0xA05F7000` / `0xA05F7004` | w2 | 19 c/u | **AW_EPR_OFFSETL/H** (offset EPR / selección de banco MPR con centinela `0x007FFFFF`). Arranque. |
| 5 | `0xA05F7080` | r2 12 / w2 7 | 19 | **AW_PIO_DATA** (acceso PIO a la placa de cart). Arranque. |
| 6 | `0xA05F700C` | w2 | 1 | **AW_MPR_RECORD_INDEX**. Arranque. |
| 7 | `0xA0600000`, `0xA0600004` | r1 | 1 c/u | área "módem" `0x00600000..07FF`, sondeo. Flycast no lo modela. |
| 8 | `0xA1000400`, `0xA1000800`, `0xA1001400`, `0xA1001800` | r4 | 1 c/u | `0x01000400…` (área 0, ext. G2); sin identificar. |

Registros que el runtime sí mapea y que el juego usa (no aparecen en el fault
log; son la superficie ya existente): Holly SB (`5F68xx`: 113 literales en
código), GD-DMA (`5F74xx`: `GDSTAR/GDLEN/GDDIR/GDEN/GDST`), PVR (`5F80xx`),
AICA/RTC, TA FIFO.

Lectura del inventario:

1. **El dispositivo que falta es el cartucho AW**: registros `5F7000/04/0C/
   10/14/18/80` + un origen para el GD-DMA que sirva bytes del EPR/MPR (en
   AW el cart_io usa la maquinaria GD-DMA del System Bus apuntada al cart:
   `cart_io.md`, `boot-analysis.md` §3). Solo aparecen 4 de los 7 registros
   AW (`5F7000/04/0C/80`; `5F7010/14/18` se usarán al abrir archivos MPR, aún no alcanzado).
2. Después: `0x600280..0x60028C` (monedas, tipos de dispositivo maple, salida
   digital/lámparas), triviales.
3. Aún invisible porque el juego no pasó del DMA: maple/entradas del pad AW
   (en Flycast el pad AW es un dispositivo maple, `maple_atomiswave_*`), datos
   persistentes (flash/SRAM de la BIOS AW, `DCFlashChip` escribible), y
   cualquier cosa que toque el juego tras cargar assets.

### Estado de boot AW [M/E]

Aunque el juego arrancó, `Bios::setup_boot` reproduce el estado de una BIOS
Dreamcast, no del awbios: rellena `0x8C000000..0x8C00FFFF` con `0xFF`,
instala vectores de syscall DC y pone `r15 = 0x8C00F400`, `vbr = 0x8C000000`.
El juego no lee nada de eso (su startup pone `VBR = 0x8C00F400` y
`SP = 0x8C00F000`, `startup.md`), y por eso arranca. Según `boot-analysis.md` el awbios
copia el EPR a `0x8C010000` por DMA y salta al entry (en Flycast
`RomBootID.gamePC/gameLoad` no se usan; el trabajo lo hace el awbios); su
estado exacto de registros/SRAM/cart al saltar no se midió aquí.
Medido: no hizo falta reproducir más para que el CRT y el kernel corran.
Falta validar, cuando avance el juego, el estado de SRAM/flash y de la placa
que el awbios deja antes de saltar al juego.

## 5. Distancia a la meta

Etapas de `per-game-bring-up.md`: etapa 1 (compila) y 2 (el código del
programa corre) [M]. Etapa 3 (dibuja) bloqueada por el cart DMA. Referencia:
upstream dice que Crazy Taxi está en etapa 5 y que las etapas 4–5 son "el
grueso" del trabajo.

| Pieza | Estado | Esfuerzo [E] |
|---|---|---|
| Dispositivo cartucho AW: registros `5F70xx`, origen de GD-DMA desde EPR/MPR, modo EPR/MPR_RECORD/MPR_FILE, sentinel de banco | falta | 2–4 días. Las `.dec` de `decrypted/` ya vienen descifradas: se puede servir con offsets (`epr_offset*2`, `mpr_offset + idx*0x40`, `file_abs_offset + 2*mpr_file_offset` según `cart_io.md`), sin portar el cifrado. El riesgo es acoplar el DMA al modelo de disco de `runtime/gdrom` (hoy solo lee de un `Disc`). |
| Regs `0x600280..28C`, sondeos `0x600000/4` y `0x01000400…` | falta | 0,5–1 día (Flycast `atomiswave.cpp` como guía) |
| Entrada: pad AW por maple, dispositivos, coin | falta | 1–3 días (el runtime tiene maple para pads DC; el pad AW y sus tipos difieren) |
| Persistencia: flash/SRAM de configuración y récords | sin evaluar | 1–2 días |
| Bug del emisor con `0x8C0A9D9C` (bucle infinito) | reproducible | 0,5–1,5 días |
| Renderer/parche de `boot_main` sin Vulkan/SDL3 (hallazgo upstream) | parche de 4 líneas + `-DDREAM_WERROR=OFF` | ≤0,5 día para dejar limpio |
| Etapas 3–5: PVR real de KOF XI (TA, texturas, PK-LZ ya lo hace el juego), audio AICA/ARM7, fallos de traducción incorrecta | desconocido | semanas [E]; es el grueso en cualquier título (upstream) |
| Release sin intérprete: 100 % de lo ejecutado traducido; `119` palabras no bajadas y 13 718 ramas FP en runtime | desconocido | días–semanas [E] |
| Overlays de código cargados desde mask ROM (si existen) | pregunta abierta (sec. 1) | 0 si no hay; si hay, 1–3 días de relocaciones/overlays con la mecánica ya existente |

## 6. Veredicto

**Go con condiciones.**

A favor [M]: el binario se traduce sin semillas (99,9 % de las 2 177 funciones
ejecutadas están ya en el conjunto emitido, 88,7 % de bytes decodificados),
compila en un host aarch64 sin dependencias exóticas y arranca hasta el
planificador del juego con cero llamadas sin traducir tras 4 relocaciones de
vectores. La superficie de hardware que falta en el arranque es pequeña y
está bien documentada en este repo y en Flycast.

Condiciones:

1. Cerrar la pregunta de código fuera de imagen (sec. 1) antes de comprometer
   trabajo de release.
2. Tratar al cartucho AW como el primer entregable: hasta que el DMA G1
   complete, no se puede medir nada más (TA, entradas, sonido).
3. Arreglar el cuelgue del emisor y decidir cómo tratar las 13 718 ramas FP.
4. Asumir que la fase de fallos (etapas 4–5) es abierta: ningún título ha
   pasado las 7 etapas con esta herramienta (upstream).

Límites de este spike: no se probó el intérprete puro (`--interpret`) ni el
harness diferencial; no se ejecutó flycast; la comparación con las 2 177
funciones es por entry (no por instrucción) porque los bitmaps de PC no se
conservaron; los esfuerzos de la sec. 5 son estimaciones.

## Resultado Fase 0 (punto 1): código fuera de la imagen — 2026-09-29

**Veredicto: overlays descartados en lo cubierto.** Ningún PC ejecutado cae
fuera de `0x8C010000–0x8C108B68` salvo 23 slots de 2 B dentro de los stubs de
vectores `0x8C00F400–0x8C00FBFF` (esperables, ver § 1). Cero PCs en
`0x8C000000–0x8C00001F` y cero PCs "otros".

Método [M]: `scripts/kofxi/run_pc_coverage.py` (trazador de SDRAM de
flycast-gdb, `XDG_DATA_HOME` aislado en tmp por el runner), 14 corridas cortas,
inputs por script. Bitmaps (2 MiB c/u, 1 bit por slot de 2 B desde
`0x8C000000`), logs y nombres descriptivos en `artifacts/pc_coverage/`
(`fase0_*.bin`; ruta ignorada por git vía `/artifacts/`, no se añadió).

| Corrida | Duración | Slots PC | Fuera de imagen | De ellos "otros" |
|---|---:|---:|---:|---:|
| attract (sin pad, cold boot) | 240 s | 151 243 | 23 | 0 |
| arcade `--pad-drive` seed 1 / 2 / 3 | 300 s c/u | 162 559 / 159 443 / 154 775 | 23 c/u | 0 |
| arcade + `--cpu-select` seed 4 | 300 s | 160 966 | 23 | 0 |
| `--vs` seed 1 / 7 | 300 s c/u | 142 944 / 152 928 | 23 c/u | 0 |
| savestate slot 1..6 + pad-drive (seeds 11..16) | 90 s c/u | 51 619 / 60 436 / 70 150 / 68 086 / 125 920 / 121 267 | 23 c/u | 0 |
| **Unión (14)** | | **183 248** | **23** | **0** |

Los 23 slots: `0x8C00F400/02` (stub del vector 0x000) y `0x8C00FA00..0A`,
`0x8C00FA26..42` (stub de 80 B); idénticos en todas las corridas. Los stubs
`0x8C00F500/F800` no se ejecutaron.
La unión toca 2 147 / 4 286 funciones (50,1 %; `analyze_pc_coverage.py`), 82/94
`verified`. Cada corrida aporta código nuevo respecto al attract (arcade
+15–21 k slots; vs +15–20 k; slots 5–6 +12–14 k; slots 1–4 +3–4 k; el attract
tiene 8 111 slots que ninguna otra corrida toca).

Modos alcanzados: **no verificados visualmente** (por instrucción no hice
capturas de ventana). Solo hay evidencia indirecta: el aumento de cobertura
del modo arcade/vs sobre el attract y su reproducibilidad entre semillas
indican que los inputs sacaron al juego del attract y ejecutaron código de
juego; no puedo afirmar qué pantallas concretas (selección de personaje,
pelea, continue, resultados) se vieron. Los `--vs` sí levantan pads P1 y P2.

Límites:
- El trazador solo cubre los primeros 32 MiB de SDRAM desde `0x8C000000`. Una
  ejecución desde mirrors (`0xAC…`/`0x0C…`), área 0 o cualquier otra región
  **no queda registrada** (ni descartada).
- Solo lo cubierto en 14 corridas de 1,5–5 min: 50,1 % de funciones. Modos no
  alcanzados (modos de operador/test, ending, ciertos personajes/equipos,
  servicio) siguen sin evidencia; un overlay allí no se vería.
- Cada corrida tiene como máximo 5 min de juego; en las corridas de pad hubo un
  `BrokenPipeError` del hilo de inputs solo al cerrar (el daemon se termina
  antes que el hilo); no afecta a los bitmaps.

### Cierre del hallazgo: causa del cuelgue de `0x8C0A9D9C` y arreglo (11 octubre 2026)

Reproducido con `dream-translate emit --function 0x8C0A9D9C:0x8C0A9E32` (seguia sin
terminar). Trazas por fases (descubrimiento → particion de bloques → analisis FP → emision) y
por instruccion situaron el punto exacto: **el escaneo de almacenes de `scan_stores()`**, en
`0x8c0a9e18` (`80f3 mov.b r0,@(3,r15)`).

Causa, medida: el bucle que marca las palabras del pool que un almacen va a escribir,

```cpp
for (std::uint32_t w = addr & ~3u; w < addr + size; w += 4)
```

no puede terminar cuando `addr + size` se queda en el borde del espacio de 32 bits: con
`addr = 0xfffffffd` y `size = 1` la condicion compara `w` contra `0xfffffffe`, `w` pasa por
`0xfffffffc` y al sumar 4 **da la vuelta a 0**, con lo que la condicion sigue siendo cierta y el
bucle recorre los 2^32 valores (de ahi >13 min al 100 % de CPU, sin salida).

Bug secundario, en el mismo sitio: para `mov.b r0,@(disp,Rm)` (`MOV_{B,W}_S_DISP0`) el registro
base es **`r(m)`** y el valor almacenado es `r0` (asi lo desensambla `decoder.cpp`), pero el
escaneo analizaba `i.n` en todos los almacenes. En esta funcion eso analizaba r0 (`mov #-6,r0`)
como direccion, que es de donde salia el `0xfffffffd`. Auditadas las demas formas de almacen
(`MOV_*_S`, `MOV_*_SD`, `MOV_L_S_DISP`, `MOV_*_S_R0`, `FMOV_STORE*`): todas direccionan por
`r(n)`, asi que solo esas dos formas estaban mal.

Arreglo (`recomp/patches/0027-emitter-store-scan-fixes.patch`): el recorrido cuenta palabras
(un almacen de 8 bytes como maximo empieza como mucho tres palabras de 4) en vez de comparar
contra un final que puede dar la vuelta, y la base se lee del campo correcto por forma.

Verificacion: `dream-translate emit` de esa funcion pasa de **no terminar** a **0,13 s**, con
`coverage: 146 of 150 bytes decoded (97.3%)` y **0 funciones no reducidas**. `0x8c0a9d9c` deja
de estar en `[functions] exclude` de `kofxi.toml`: era lo que impedia un build sin interprete.

### Que cambio el arreglo en el juego traducido, medido

El arreglo del escaneo de almacenes desbloqueo `0x8C0A9D9C` (de no terminar a 0,13 s) y cambio el
codigo emitido, pero **no** por el camino que parecia: un A/B aislado con el mismo config (exclusion
puesta en ambos lados) y el mismo instrumento del emisor - `patched pool words (not folded)` por
unidad, `main.cpp:432` - da **296 palabras marcadas con el parche y 296 sin el**, sobre las mismas
5700 funciones y 426 541 instrucciones.

Y no solo el recuento: las dos mitades dejaron sus salidas completas y `diff -rq /tmp/ab-a
/tmp/ab-b` no encuentra **ninguna** diferencia, ni una linea (`diff -r | wc -l` = 0). El codigo
emitido es byte a byte identico con y sin el parche, que es la comparacion de conjuntos y no la de
cardinalidades. Es decir: el marcado de palabras de pool escritas **no** cambia. El recorrido que daba la vuelta al
desbordar marcaba palabras de mas solo cuando la direccion caia en el borde del espacio, y la base
mal leida en `mov.b/w r0,@(disp,Rm)` no llega a marcar nada en esta imagen porque esos almacenes
direccionan pila. Que el marcado sea el mismo explica que el unico efecto medido del arreglo sea
quitar el cuelgue, y que la mejora de tiempos observada al reconstruir el binario no se le pueda
atribuir sin mas.
