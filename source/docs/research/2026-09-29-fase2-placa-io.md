# Fase 2 del plan dream-recomp: placa e I/O — 2026-09-29

Plan: [`../plans/plan_dream_recomp.md`](../plans/plan_dream_recomp.md) (Fase 2).
Fase previa: [`2026-09-29-fase1-cartucho-aw.md`](2026-09-29-fase1-cartucho-aw.md).
Convención: **[M]** medido, **[E]** estimado. Comando de medición: `recomp/README.md`
(60 s de guest, `--sample 120000`, `--rtc-seed 1`, `KOFXI_SAVE_DIR` temporal por corrida).

> **Nota 10-nov-2026:** este informe histórico usa los nombres del adaptador
> Dreamcast (`a/x/b/y/c`, `d`=moneda). Los nombres canónicos actuales son
> `lp/hp/blowback/lk/hk/coin`; ver [botones](../../specs/botones.md).

**Resultado: el criterio de la fase se cumple en lo que depende de la placa [M].** La flash de la
BIOS AW ya no bloquea (el juego la formatea una vez, la graba y la relee en la segunda corrida sin
borrar nada), el arranque llega a cargar el programa de sonido del ARM7 y a enviar la primera
lista TA, y `0x600280` (monedas), `0x600000/04`, `0x600288` y el vacío `0x01000000..` ya no
aparecen como accesos sin mapear (10 812 → 0). El juego lee cada frame las dos ranuras de mando y
la moneda. **Dos hallazgos fuera del alcance de la placa** (secciones "Siguiente bloqueo"):
(1) con el modo por defecto (código traducido) el arranque **falla a los 0,29 s de guest** por un
fallo de traducción (rango aislado por bisección), no por hardware; (2) con `--interpret` el
juego sigue 60 s pero se queda en una barrera de sincronización gráfica (fin de render), que es
Fase 4 (PVR).

## Diseño

Todo en `recomp/` (el submódulo no se toca: `git -C third_party/dream-recomp status` limpio).

| Pieza | Archivo | Qué hace |
|---|---|---|
| Flash AMD | `devices/aw_flash.{h,cpp}` | `AmdFlash`: máquina de comandos (reset F0, autoselect 90, program A0, sector erase 80/30, chip erase 80/10, sondeo DQ7/DQ6/DQ5/DQ3), 128 KB, sectores 64K+32K+8K+8K(protegido)+16K, persistencia a archivo (temporal + `rename`). `AwFlashDevice`: manejador MMIO en `[0, 0x20000)` |
| Parche 0003 | `patches/0003-mem-area0-mmio-over-bios-window.patch` | 10 líneas en `dc_memory.cpp`: un manejador mapeado con `map_mmio` en `[0, 0x20000)` de area 0 pasa por delante de los bytes planos de la ROM. Se aplica a una copia en el árbol de build y se sustituye la fuente de `dream_runtime` (misma técnica que `boot_main.cpp`) |
| Placa | `devices/aw_board.{h,cpp}` | `AwBoard`: `0x600000..0x6007FF` (se repite cada 0x800): `0x280` monedas, `0x284`, `0x288`, `0x28C`; el resto lee `0xFF` |
| Mando AW | `devices/aw_pad.{h,cpp}` | `AwPad`: dispositivo maple de entrada con capacidades `0xFF663F00` y la correspondencia de botones de Flycast; envuelve el `Controller` de dream-recomp (el que mueve `--press`) |
| Guion P2 | `devices/aw_input.h` | `ButtonScript`: sintaxis de `--press` para el jugador 2 (`KOFXI_PRESS_P2`) |
| Parche 0004 | `patches/0004-kofxi-attach-input-hook.patch` | `kofxi_attach_input()` sustituye a `maple.attach(0, pad)` en `boot_main.cpp`; `--press` acepta `d` (moneda), `service` y `test` |
| Registro | `devices/register_devices.cpp` | flash (con `KOFXI_SAVE_DIR`), mandos en puertos A/B, placa y vacío G2-ext |

## 1. Flash AMD de la BIOS

### Dónde vive y por qué hizo falta un parche

En dream-recomp el área 0 con `off < 0x200000` son bytes planos (`bios_`, 2 MB, `dc_memory.cpp`
`resolve()` case 0): se resuelven **antes** de la tabla de manejadores MMIO, así que el hook de
dispositivos (`map_mmio`) no puede interceptar `0xA0000000`. Un borrado de sector es un `AA/55/80/AA/55/30`
sobre bytes planos y el sondeo nunca lee `0xFF` (los datos eran ceros de `Bios`), de ahí el bloqueo de la
Fase 1. Solución mínima: parche 0003 (mapeo MMIO con prioridad en `[0, 0x20000)`), sin tocar el
resto de área 0.

### Tamaño, sectores e ID (evidencia de Flycast)

| Dato | Valor | Fuente |
|---|---|---|
| Ventana | `area0 addr < 0x20000` (128 KB) | Flycast `sb_mem.cpp` (`System == ATOMISWAVE ? 0x20000`) |
| Sectores | SA0 `0x0000-0xFFFF`, SA1 `0x10000-0x17FFF`, SA2 `0x18000-0x19FFF`, SA3 `0x1A000-0x1BFFF` (protegido, FACTORY), SA4 `0x1C000-0x1FFFF` | `DCFlashChip::Write` (sector erase) y la tabla del juego `{0xA0000000, 0xA0010000, 0xA0018000, 0xA001A000, 0xA001C000}` (ASM `0x8C0FBC5E`) |
| ID | fabricante `0x04`, dispositivo `0xB0`, protección SA3 = 1 | `DCFlashChip::Read8` |
| Secuencias | `0xAA→..555`, `0x55→..2AA`, luego `80`/`A0`/`90`; `F0` resetea | `DCFlashChip::Write` |
| Contenido de fábrica | `0xFF` salvo 12 bytes en `0x1A000` | `roms/bios0.ic23`, `bios1.ic23`: `0x10000-0x19FFF` y `0x1C000-0x1FFFF` son `0xFF` |

Las direcciones de comando se aceptan como `(a & 0x7FF) == 0x555 / 0x2AA` (más los alias `0xAAA`
que Flycast tolera). El juego usa solo `0xA0000555` / `0xA00002AA` (ASM `0x8C0FBBD8`, `0x8C0FBC5E`).

### Discrepancias con Flycast (deliberadas)

1. **En Flycast la flash AW es de solo lectura en la práctica** [E, por lectura de código]:
   `nvmem.cpp` crea `DCFlashChip(bios_size=2 MB, write_protect_size=1 MB)` y `Write` comprueba
   `addr >= write_protect_size` con `addr < 0x20000` (la ventana), así que ni programar ni borrar
   surten efecto (el chip erase solo borra la mitad de arriba, que el área 0 nunca lee). Consecuencia:
   en Flycast el juego, al encontrar `0xFF`, "formatea" en cada arranque: el borrado termina al
   instante porque ya es `0xFF`, y las escrituras que no son `0xFF` fallan en silencio (el juego no
   comprueba el resultado). Aquí la flash **sí** se escribe y persiste; es lo que hace el hardware
   real.
2. Autoselect persiste hasta `F0` (Flycast lo consume tras una lectura).
3. Sondeo: N lecturas de estado (N = 3, configurable) antes de completar la operación. Flycast
   completa al instante. El juego (programar: relee hasta igualar; borrar: sondea hasta `0xFF`) funciona con ambos.
4. Un comando que llega con la operación pendiente **la completa antes** (hardware real: se ignora).
   Evita perder escrituras si un juego no sondea.
5. Escrituras de 16/32 bits se ignoran (Flycast igual). Ver "Anomalías": el juego hace muchas.
6. No se modela: borrado multi-sector (ventana de 50 µs), erase-suspend, DQ5 (timeout, siempre 0).

### Lo que graba el juego [M]

Primera corrida (flash de fábrica, `0xFF`): 2 borrados de sector (`0x10000` y `0x1C000`, partición
GAME y USER), 32 768 programaciones (32 KB: los dos sectores completos; casi todo `0xFF`) y
131 080 lecturas de estado. Resultado en el archivo: un registro de 23 bytes duplicado en `0x10000` y
`0x1C000` que empieza por la cadena `SXABOOK` (`53 58 41 42 4F 4F 4B ff a4 ac 3f 00 b2 07 01 01 ...`).
Segunda corrida con el mismo `KOFXI_SAVE_DIR`: `programs=0 sector_erases=0`, "loaded from save".
El mensaje al salir: `kofxi flash: programs=... sector_erases=...`.

### Persistencia

`<KOFXI_SAVE_DIR>/aw_bios_flash.bin` (defecto `<repo>/recomp/saves/`, en `.gitignore`).
Volcado: tras cada borrado, en cada `F0`, cada 4 096 bytes programados y al salir (temporal + `rename`).
Nunca se toca la save de Flycast ni `~/.local/share/flycast`. `KOFXI_AW_BIOS=<volcado>` (opcional)
siembra la primera vez con el volcado de una BIOS; por defecto nace en `0xFF` (idéntico a las
particiones de las BIOS reales, así que no hace falta).

## 2. Registros de placa

Modelo de Flycast `atomiswave.cpp` (`readMem_A0_006`/`writeMem_A0_006`), dirección `& 0x7FF`:

| Registro | Lectura | Escritura | Uso observado en el juego [M] |
|---|---|---|---|
| `0x600280` | `0000dcba`, activas en **bajo**: a/b = 1P/2P (JAMMA), c/d = 3P/4P | — | leída 1 vez por frame (3 588 en 60 s) |
| `0x600284` | tipos de maple de los buses 2 y 3 (`ddcc0000`) | solo `& 0xF0` | no tocada |
| `0x600288` | 0 | nop | (en el informe de Fase 1 aparecía w1 ×3 623; ya no se ve: la lectura se resuelve y la escritura se descarta) |
| `0x60028C` | salida digital (lámparas) | guarda el byte | no tocada |
| `0x600000/04` y demás | `0xFF` (Flycast: "Unhandled read") | descarta | 2 lecturas al arrancar |
| `0x01000000..0x01FFFFFF` | 0 (G2-ext; Flycast devuelve 0 en AW sin BBA) | descarta | r4 en `0x1000400/800/1400/1800` y un w4 en `0x1000000` |

**Moneda**: el pulso dura como máximo 100 ms de CPU (20 000 000 ciclos) desde la primera lectura con
la ficha pulsada, aunque siga pulsada; soltar rearma (timing de Flycast: ggx15 necesita 4-5 lecturas
pero no más de una moneda por pulsación). Medido: `--press coin@200,coin@600` → `coin_pulses=2`.

**Diferencia con Flycast**: la primera lectura de `0x600280` devuelve 0 en Flycast (engaña a la BIOS para
que salte la prueba de RAM). Aquí no hay BIOS y ese 0 llegaría al juego como dos monedas; se omite
(`first_read_zero` lo reactiva en tests).

## 3. Pad AW

**La función `0x8C01BAE0` no es el lector del mando** [M, ASM]: es un envoltorio con sección crítica
(sube IMASK, llama a `0x8C031F78(r4)` y, si vuelve 0, copia `[r4+8]` a `*r5`). La etiqueta
"read_input" de `docs/architecture/executable/disassembly.md` §7 es dudosa. Lo que el juego hace de
verdad se ve en el bus [M]: sondea **los 4 puertos maple cada frame** (`DeviceRequest` ×2 y
`GetCondition` ×2 por frame en los puertos A y B; C y D vacíos) y lee `0x600280` cada frame. No se
identificó todavía en qué buffer deja el estado decodificado (el juego no llega a usarlo: ver
"Siguiente bloqueo").

Modelo de Flycast (`maple_atomiswave_controller`, `awave_button_mapping`): función de entrada
`0x01000000`, capacidades `0xFF663F00`, `GetCondition` = botones u16 activos en bajo + 6 ejes (reposo
`0x80`). Dos mandos, puertos A y B ("two controllers needs to be on bus 0 and 1"). El mando estándar
de dream-recomp **no sirve**: fuerza a "suelto" los bits C, D, Z y D-pad 2 (`| 0xF901`), y KOF XI usa
el botón C.

| `--press` | Botón DC | Bit AW (maple) |
|---|---|---|
| `a` | A | BTN0 (bit 2) |
| `b` | B | BTN1 (bit 1) |
| `c` | C | BTN2 (bit 0) |
| `x` | X | BTN3 (bit 10) |
| `y`, `z` | Y, Z | BTN4 (bit 9) |
| `start`, `up`, `down`, `left`, `right` | igual | bits 3, 4-7 |
| `d` | D | **moneda** (no va por maple; la lee `0x600280`) |
| `service` | D-pad 2 arriba | SERVICE (bit 13) |
| `test` | D-pad 2 abajo | TEST (bit 14) |

Arriba+abajo o izquierda+derecha a la vez se anulan. `--press B@F,...` (8 frames cada una) mueve
al P1; el P2 se guía con `KOFXI_PRESS_P2` (misma sintaxis). Parche 0004 añade a `--press` los
nombres `d`, `service` y `test`.

## Pruebas

### Tests unitarios [M]

`recomp/tests/` (doctest, sin datos del juego): 43 casos (15 de la Fase 1). `ctest --test-dir build/recomp -R kofxi`.
Nuevos: `test_aw_flash.cpp` (máquina de comandos, límites de sector, SA3, secuencias erróneas, reset,
chip erase, autoselect, sondeo, persistencia y tamaño erróneo, integración con el bus real),
`test_aw_board.cpp` (monedas, timing 100 ms, mirror, pad DC→AW, tramas maple, guion).

### Mutación [M]

43 mutantes (fórmulas de sectores, máscara de protección, direcciones y datos de cada ciclo de
comando, AND al programar, DQ3/DQ6/DQ7, autoselect, reset, volcado, tamaño en `load`, escrituras
anchas, polaridad de moneda, 100 ms, alias de 0x800, cada asignación de botón, exclusión mutua,
capacidades, ejes, bit de moneda, 8 frames, nombre `d`). Cada uno restaurado con `touch`.
Primera pasada: 39/43 muertos; sobrevivieron 4 (máscara `0x1E000` de SA3, DQ3 de borrado,
flush sin cambios, duración del pulso) y 1 más por el alias `0x800`: se añadieron tests
(extensión exacta de SA3, DQ3/DQ5, flush sin `dirty`, 100 ms como literal, `0x680` no es alias).
Resultado final: **43/43 muertos** (uno, el de la duración del pulso, muere en compilación por un `static_assert` del test).

## Medido por piezas [M]

`kofxi_boot --config kofxi.toml --no-audio --max-seconds 60 --rtc-seed 1 --sample 120000` con
`KOFXI_SAVE_DIR` nuevo. Fase 1 (referencia): 3 596 frames, 98,95 % en `0x8C0FBD4A` (borrado de flash).

**Modo por defecto (código traducido)** — igual en las tres configuraciones:

| Pieza | Parada | Guest | Frames | Accesos sin mapear |
|---|---|---:|---:|---|
| 1 flash | fallo `pc 0xffffffff` | 0,291 s | 16 | 48 (`5F70xx` no; `0x600000/04/280/288`, `0x1000400/800/1400/1800`, `0xbc759128`, `0xffffffff`) |
| 1+2 placa | fallo `pc 0xffffffff` | 0,291 s | 16 | 6 (`0xbc759128 r4`, `0xbc761150 w4`, `0xffffffff`) |
| 1+2+3 pads | fallo `pc 0xffffffff` | 0,275 s | 15 | 6 (los mismos) |

Los 6 accesos que quedan son consecuencia del fallo (puntero corrupto), no de hardware.

**`--interpret` (solo intérprete, 0,5x tiempo real)** — 60 s completos, 115 s de host:

| Pieza | Frames | Sin mapear | PC dominante | TA / ch2 / G2 DMA |
|---|---:|---:|---|---|
| 1 flash | 3 596 | 10 812 (`0x600280` r1 ×3 588, `0x600000/04`, `0x1000000` w4...) | `0x8C043CBA` 48,8 % / `0x8C028680` 37,4 % / `0x8C028684` 11,5 % | 3 chunks, 2 list inits, 0 renders / 67 DMAs, 131 072 B textura / 8 DMAs, 660 864 B a sound RAM |
| 1+2 placa | 3 596 | **0** | idéntico | idéntico; `coin_reads=3 588` |
| 1+2+3 pads (+ `--press coin@200,start@300,coin@600,lp@700`) | 3 596 | 0 | idéntico | idéntico; `coin_pulses=2`; maple: `GetCondition` ×7 174 en P1/P2 |

Ni las piezas 2 y 3 ni las pulsaciones cambian el punto donde queda el juego: la barrera de abajo
se alcanza en el frame 41, antes de que la entrada tenga efecto.

## Siguiente bloqueo

### A. Modo traducido: fallo de traducción a los 0,29 s (Fase 3, no hardware)

Con `--interpret` no ocurre. Bisección con `DREAM_INTERP_RANGE=lo:hi` (interpretar solo ese rango
y traducir el resto; criterio: sin `stop: fault` en 3 s de guest): el arreglo está en
**`[0x8C02306C, 0x8C023090)`**, dentro de la función `0x8C023040`. Es una función que hace
`table[idx] = f(); f2(table[idx])` con `jsr @r1 (=0x8C021DFE)` en `0x8C023076` y usa `r8` (callee-saved
que ella misma guarda) **después** de la llamada. La traza previa al fallo: `task-switching RTEs` que
pasan por `0x8C023040`/`0x8C02308A` y `r8 = 0xbc761150` (= base de tabla + `idx*4` con
`idx = 0x8C188FC0`, o sea un puntero en lugar de un índice). Sospecha [E]: `0x8C021DFE` hace un
cambio de contexto por RTE (RTOS con hilos) y el código traducido no conserva `r8`/el argumento a
través de ese cambio. Es el tipo de fallo del harness diferencial de la Fase 3; no se investigó
más. Con esto, el modo traducido **no** avanza más allá de 0,29 s y todas las mediciones de más
abajo son en `--interpret`.

### B. `--interpret`: barrera de sincronización gráfica (Fase 4, PVR)

Desde el frame 41 (0,68 s de guest) hasta el final el juego repite un bucle en
`0x8C028620..0x8C0286AE` que llama a `gfx_frame_phase_dispatch` (`0x8C043CA0`) con fase 7 (por
defecto → `0x8C0429E0`) y espera a que un indicador se libere: [M]

- bucle: `while (((*0x8C14ABB8) >> r13) & r12) { *0x8C14ABC4 → limpia bits ...; jsr @r10(7) }`;
- `0x8C14ABB8` se pone a 1 en el frame 41 por el propio bucle (`pc 0x8C0286BE`) y solo se ha
  puesto a 0 en el frame 4; `0x8C14ABC4` no se vuelve a escribir tras el frame 4;
- `docs/decomp/kofxi/gfx.md` describe esa barrera como la que libera `gfx_end_of_render_handler`
  (`0x8C028396`, IRQ Holly de fin de render);
- PVR: 3 chunks TA, 2 `list init`, **0 renders** (el juego no escribe `STARTRENDER`), IRQ de GD-DMA
  pendiente en `ISTNRM` (`0x4010`), niveles de IRQ habilitados `IML6NRM = 0x280FEC` (incluye
  RenderDone y los EOT de lista);
- el ARM7 ya tiene programa (8 DMAs G2, 660 864 B) y corre 172 M instrucciones, pero
  `key-ons = 0` y `sh4->arm = 0` (el driver de sonido no recibe comandos).

Lectura [E]: el juego espera un evento de la cadena TA/PVR (fin de lista o fin de render) que el
`pvr::Core` de dream-recomp no genera todavía con este flujo. Es exactamente el objeto de la Fase 4
("primer display list al renderer, `--stop-on-ta`"), así que no se implementó nada de PVR/AICA aquí.

## Anomalías / abiertos

1. **Escrituras de 32 bits de 0 en `0x0000F040..`** (ventana de la flash): 57 408 en 60 s, el primer
   grupo con `pc ≈ 0x8C03C6F2` (prólogo de interrupción con `pref @r0` / `movca.l r0,@r0`). Se
   ignoran como en Flycast. No se identificó el origen (¿puntero sin bits de área en el prólogo?);
   conviene mirarlo cuando se trate el fallo A porque comparte la ruta de cambio de contexto.
2. La correspondencia de botones y las capacidades vienen de Flycast, sin probar que el juego decodifica
   un botón concreto: hace falta pasar la barrera B. Pendiente: pulsar `c` y ver el buffer de entrada.
3. `AW_PIO_DATA` cifrado (discrepancia 1 de la Fase 1) sigue pendiente.
4. `KOFXI_AW_BIOS` (sembrar la flash desde un volcado) está implementado pero sin ejercitar: las
   BIOS reales y `0xFF` son equivalentes en `0x10000-0x19FFF` y `0x1C000-0x1FFFF`.

## Medido vs estimado

| | Estimado (plan) | Medido |
|---|---|---|
| Registros de placa | 0,5-1 día | ~0,3 día: son 5 registros con la referencia de Flycast |
| Entrada | 1-3 días | ~0,5 día; el riesgo era el pad ("difiere del pad DC"): es el mismo protocolo con otras capacidades y otra correspondencia de bits |
| Persistencia | 1-2 días | ~1 día; el coste real fue que el área 0 son bytes planos (parche 0003) |
| "Estado de boot AW" (`Bios::setup_boot` imita una BIOS DC) | incluido | no hizo falta tocarlo para llegar al frame 41; el `Bios` deja la flash DC sintética en `0x200000` (SRAM AW), que aún no se valida |
| Salida de la fase | "el juego recibe monedas y botones, y guarda/lee su configuración" | cumplido en el bus (lecturas y persistencia medidas); el efecto visible queda tras la barrera de Fase 4 |
