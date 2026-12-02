# Fase 1 del plan dream-recomp: cartucho Atomiswave — 2026-09-29

Plan: [`../plans/plan_dream_recomp.md`](../plans/plan_dream_recomp.md) (Fase 1).
Spike previo: [`2026-09-29-spike-dream-recomp.md`](2026-09-29-spike-dream-recomp.md).
Convención: **[M]** medido, **[E]** estimado.

**Resultado: el criterio de la fase se cumple [M].** El DMA G1 del cartucho completa, la
espera activa sobre `SB_GDST` desaparece (99,78 % de las muestras de PC → 0,01 %) y el juego
carga la tabla de records del filesystem G1ROM. El siguiente bloqueo, a ~0,1 s de guest, ya no
es el cartucho: es un borrado de sector de la flash de la BIOS AW (`0xA0000000`), que es
persistencia (Fase 2).

## Diseño

Todo en `recomp/` (el submódulo no se toca; `git -C third_party/dream-recomp status` limpio).

| Pieza | Archivo | Qué hace |
|---|---|---|
| Imagen de ROM | `recomp/devices/aw_rom.{h,cpp}` | `RomImage`: espacio de direcciones "RomPtr" de Flycast (`naomi_roms.cpp`, `kofxi`: fmem1 en 0, mrom1 en `0x02000000` ... mrom7 en `0x12000000`, tamaño `0x14000000`). `FileRomImage` mapea las `.dec` con `mmap`; `SegmentRomImage` (memoria) sirve a los tests. |
| Cartucho | `recomp/devices/aw_cart.{h,cpp}` | `AwCart`: `MmioHandler` en `0x005F7000..0x5F70FF` + `DmaSource`. Registros `AW_EPR_OFFSETL/H`, `AW_MPR_RECORD_INDEX`, `AW_MPR_FIRST_FILE_INDEX`, `AW_MPR_FILE_OFFSETL/H`, `AW_PIO_DATA`. Modos EPR / MPR_RECORD / MPR_FILE, centinela `0x7FFFFF` + PIO = banco. |
| Origen de DMA | `recomp/devices/dma_source.h` | Interfaz `DmaSource::dma_read(dst, want)` (bloques de ≤32 B, 0 = fin de ROM) y `dma_begin` (trazas). |
| GD-DMA G1 | `recomp/devices/g1_dma.{h,cpp}` | `G1Dma`: `MmioHandler` en `0x005F7400..0x5F74FF` que sustituye al `RegisterFile` inerte de `boot_main.cpp`. `SB_GDST=1` arranca; ráfagas de ≤1024 B por evento, 27 ciclos/byte (Atomiswave), longitud redondeada a 32, `GDSTARD/GDLEND`, aborto con `GDEN=0`, IRQ `GdromDma` al final. |
| Registro | `recomp/devices/register_devices.cpp` | `kofxi_register_devices(dream::System&)`: lee `KOFXI_DECRYPTED_DIR`, mapea cartucho y G1. |
| Gancho | `recomp/patches/0002-kofxi-register-devices-hook.patch` | 4 líneas en `boot_main.cpp`: declara y llama `kofxi_register_devices(sys)` justo antes del stub G1 (el primer mapeo que coincide gana, así el nuestro lo tapa). |
| Build | `recomp/CMakeLists.txt` | `kofxi_devices` (lib estática) enlazada **solo** a `kofxi_boot`; `kofxi_devices_tests`; `enable_testing()` en la raíz de `recomp/` para que `ctest` funcione desde `build/recomp`. |

### Cómo se desacopla del modelo `Disc`

`runtime/gdrom` (`Disc`) solo lo usa el GD-ROM HLE de la BIOS (`Bios::sys_gdrom`), que **no
toca `0x5F74xx`**; los registros G1 eran un `RegisterFile` sin comportamiento. Por tanto no hubo
que imitar un disco: `G1Dma` habla con una interfaz mínima (`DmaSource`) y el cartucho la
implementa. Un origen distinto (otro cartucho, un `Disc` para GD-DMA de Dreamcast) solo tendría
que implementar `dma_read`. Sin `DmaSource`, `G1Dma` completa al instante como Flycast sin
cartucho.

### Sin descifrado

Las `.dec` ya están descifradas y el cifrado de la placa depende solo de (clave, índice de
palabra de 16 bits), así que `dec[byte i] == decrypt16(i/2)` sobre el espacio completo. El
cartucho lee la `.dec` en el offset que Flycast leería el ciclado. Rutas: `KOFXI_DECRYPTED_DIR`
(defecto `<repo>/decrypted`, fijado por CMake como ruta, no como datos). Otras variables:
`KOFXI_CART_TRACE=<archivo|->` (traza + resumen al salir), `KOFXI_NO_CART=1` (comportamiento
anterior, para comparar). Falta el directorio o `fmem1`: mensaje y se sigue sin cartucho.

## Fórmulas verificadas

Contra `docs/decomp/kofxi/cart_io.md`, `docs/research/rom/pk-lz-pal.md` (§ flujo de carga),
`docs/architecture/formats/g1rom-filesystem.md` y Flycast `awcartridge.cpp` / `naomi.cpp`:

| Fórmula | Flycast | Docs | Test |
|---|---|---|---|
| EPR: `dma = epr_offset*2`, límite `mpr_offset` | igual | boot-analysis §3 | `awcart: modo EPR` |
| `mpr_offset` = u32 LE en la cabecera `+0x58` | igual | boot-analysis §4 (`0x02000000`) | `awcart: mpr_offset` |
| MPR_RECORD: `dma = mpr_offset + idx*0x40` | igual | cart_io.md `F12A` (records de 64 B, `GDLEN = n<<6`) | `modo MPR_RECORD` |
| MPR_FILE: `abs = u32 @ (bank*0x8000000 + mpr_offset + first*0x40 + 8)`; `dma = (mpr_offset + abs + off*2) & 0x7FFFFFF` | igual | pk-lz-pal.md l.786 igual; g1rom-filesystem.md: offset en `+0x08` | `modo MPR_FILE`, banco 2 con `abs` distinto por banco |
| Banco: si `dma >= mpr_offset`, `dma += bank*0x8000000` (y al límite) | igual | pk-lz-pal.md l.788 | `centinela ... banco` |
| Centinela: `EPR_OFFSET == 0x7FFFFF` y luego PIO → `bank = data & 3`; no recalcula el DMA | igual | cart_io.md (`FBD4`) | `PIO solo cambia banco ...` |
| GD-DMA: `GDSTAR & 0x1FFFFFE0`, `GDLEN & 0x1FFFFFF`, redondeo a 32, ráfagas de 1024 B, 27 ciclos/byte AW, fin → IRQ `GdromDma` | igual (`naomiDmaSched`, `Naomi_setDmaDelay`) | cart_io.md `F12A` (orden de escrituras) | tests de `G1Dma` |
| Datos de banco 2 = mrom7 en `0x12000000`; banco 3 fuera de `RomSize` | igual | — | (observado: no se usa DMA en banco 3) |

Comprobado también sobre datos reales (solo lectura): el record 3 de `mrom1` tiene
`FILE_ABS_OFFSET = 0x11000` en `+0x08`, como dice pk-lz-pal.md.

### Discrepancias (deliberadas o pendientes)

1. **`AW_PIO_DATA` devuelve datos descifrados; Flycast devuelve la ROM en bruto (cifrada)**
   (el registro es "sin descifrado" por hardware). Solo hay `.dec`. El juego la lee 12 veces al
   arrancar (`0x8C05A8xx`: 3 palabras por banco en `epr = 0x01000000/02000000/03000000`, las
   guarda en pila). Con datos descifrados las palabras de los 3 bancos salen iguales (`0x3147`,
   cabecera del FS); con la ROM cifrada serían distintas. Si algún código compara bancos, el
   resultado puede diferir. No hay evidencia de efecto (el juego siguió), pero es el punto a
   revisar si un banco se detecta mal. Solución si hace falta: portar `decrypt`/invertirlo solo
   para PIO (tablas de `awcartridge.cpp`).
2. Huecos de la imagen (p. ej. `0x00800000..0x02000000`, mask ROMs ausentes): aquí `0`; en
   Flycast `decrypt(0, addr)` (basura). Irrelevante mientras nadie lea ahí.
3. `dma_offset > dma_limit` (banco 3): Flycast desborda `u32` en `dma_limit - dma_offset` y lee
   basura envuelta; aquí es fin de ROM (0 bytes + relleno con ceros). El resumen cuenta
   `bank3_dmas` y `past_end`; ambos 0 en 60 s.
4. Los datos de `EPR_OFFSETH` y demás se enmascaran a 16 bits (Flycast hace `data << 16` sin
   máscara). Igual para escrituras de 16 bits, que son las que hace el juego.
5. Lecturas de registros no manejados devuelven `0xFFFF` como Flycast, pero sin `verify(size != 1)`.
6. Sin `0x5F7008` ni escrituras CFI (programación) por PIO, como Flycast (TODO allí también).

## Validación

### Tests unitarios [M]

`recomp/tests/` (doctest, del submódulo; imágenes sintéticas de ~48 KB con patrón por offset
absoluto, sin datos del juego): 15 casos, 314 aserciones. `ctest --test-dir build/recomp -R kofxi`.

### Mutación [M]

17 mutantes, cada uno restaurado con `touch` (memoria del proyecto) y build de tests repetido.
Al principio 4 sobrevivieron (offset de banco al leer `abs` de MPR_FILE, suma de banco en PIO,
condición de doble arranque, cancelación del evento al abortar): se añadieron tests
(`abs` distinto por banco, PIO con banco, arranque con DMA en curso, IRQ tras aborto) y patrón
con byte alto para que no colisione. Resultado final: **17/17 muertos**: `*0x40`, `epr*2`,
`file_off*2`, `+8`, `/2`, suma de banco, banco en lectura de `abs`, máscara de banco, centinela,
límite EPR, banco en PIO, 27 ciclos, redondeo a 32, rango de ráfaga (1024), condición de aborto,
cancelación del evento, IRQ.

### Arranque headless de 60 s [M]

Comando (README): `kofxi_boot --config kofxi.toml --no-audio --max-seconds 60 --rtc-seed 1
--sample 120000 --sample-file s.txt` (100 000 muestras).

| | Sin cartucho (`KOFXI_NO_CART=1`) | Con cartucho |
|---|---:|---:|
| Muestras en `0x8C0FD2F8` / `0x8C1025EC` / `0x8C0FD088` | 53,5 % / 38,4 % / 7,9 % (99,78 %) | 12 muestras (0,01 %) |
| PC dominante | `0x8C0FD2F8` | `0x8C0FBD4A` (98,95 %) |
| Frames / interrupciones | 3 596 / 3 594 | 3 596 / 7 186 |
| Velocidad de host | 5,4x | 8,0x |
| Accesos sin mapear | 14 entradas / 10 871 accesos (incluye `5F7000/04/0C/80`) | 9 entradas / 10 813 accesos: **desaparecen todos los `5F70xx`** |

DMA del cartucho (traza `KOFXI_CART_TRACE`): **19 DMAs, 68 032 B, todos MPR_RECORD, banco 0,
0 EPR y 0 MPR_FILE**, más 12 lecturas PIO y el barrido de bancos 0-3 (`bank=0,1,2,3,0`).
- 2 lecturas de 64 B a `0x0C15EA80` (records 0 y 3: cabecera del FS y record de primer archivo);
- 16 lecturas de `0x1000` B a `0x0C166CC0` (records 0..1023) y una
  final de `0x940` (records 1024..1060; tabla completa del FS G1ROM): son 1 061 records en `mrom1` `+0..+0x10940`;
- no llega a pedir ningún archivo MPR (`AW_MPR_FIRST_FILE_INDEX/FILE_OFFSET` sin escribir).

Registros nuevos sin mapear: **ninguno**. El inventario que queda es el conocido de Fase 2:
`0x600000/04` (r1), `0x600280` (r1 ×3 592), `0x600288` (r1 ×3 592, w1 ×3 623),
`0x01000400/800/1400/1800` (r4).

### Dónde se atasca ahora [M]

En `0x8C0FBD4A`, ~0,1 s de guest (muestra 160 de 100 000), 99 % del resto del arranque. Es la
función `0x8C0FBC5E`: **secuencia de comandos de flash AMD** (`0xAA→0xA0000555`,
`0x55→0xA00002AA`, `0x80`, `0xAA`, `0x55`, `0x30→sector`) sobre la tabla de sectores
`{0xA0000000, 0xA0010000, 0xA0018000, 0xA001A000, 0xA001C000}`, y luego sondeo del byte del
sector hasta leer `0xFF`. Es la flash de la BIOS AW (área 0, `DCFlashChip` escribible en
Flycast), que en dream-recomp es un array de ROM sin máquina de estados de comandos: el borrado
nunca "termina". Es la pieza **Persistencia** de la Fase 2 (menús de operador/config), no el
cartucho. Estado: TA 0, renders 0, G2/ARM7 parado en pc 0 (aún sin programa de sonido),
maple sí activo (3 592 transferencias, 3 591 polls del pad P1); el juego **no llega a TA ni a
ARM7** en esta fase.

## Medido vs estimado

| | Estimado (plan) | Medido |
|---|---|---|
| Esfuerzo Fase 1 | 2–4 días | una sesión; el DMA y los registros salieron a la primera |
| Registros que se ven al abrir archivos MPR | `5F7010/14/18` "aún no alcanzado" | siguen sin alcanzar: el juego se detiene antes (flash) |
| Riesgo "acoplar al modelo Disc" | principal | no existió: G1 era un stub y `Disc` solo lo usa el HLE de GD-ROM |

## Pendientes

1. Fase 2: flash de la BIOS AW (máquina de comandos AMD sobre `0xA0000000..`, con
   persistencia), `0x600280/88` y sondeos, pad AW. Hasta entonces `MPR_FILE` y los bancos 1-2
   no se ejercitan en el juego real (sí en tests).
2. Decidir sobre `AW_PIO_DATA` cifrado (discrepancia 1) si aparecen síntomas de detección de banco.
3. Si más adelante el juego pide archivos, usar `KOFXI_CART_TRACE` (el resumen mapea cada
   `dma` a `mromN.dec+offset`) contra `_manifest.txt`.
