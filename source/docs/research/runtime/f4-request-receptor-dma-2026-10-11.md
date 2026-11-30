# Receptor del tramo de solicitudes: el buffer sale por G2 DMA, no por despacho SH-4

Fecha: 2026-10-11. Base de código y evidencia: `a899953` + sondas de esta sesión.
Alcance: el tramo `031E54 → 04B3D4 → 055784 → 05567C → 0556F0` que F4 dejó abierto
(«seguir `01BB58`/`0320DC`, estado `04BE14`, notificador `058D0C` y receptor»).

## Qué se estableció

| Pieza | Evidencia |
|---|---|
| Geometría real de la cola | `system = read32(0x8C13E044) = 0x8C154260`; `buffer = read32(system+8) = 0x8C154F00`; capacidad `read32(system+20) = 256`; registros de 16 B |
| Descriptor del recurso | `resource = read32(system+48) = 0x8C14BEF0`: `+0x00 = 0x4B4C424D` (firma «KLBM» que valida `8C031F78`), `+0x0C = 0x8C154F00` (buffer), `+0x10 = 0x20` (32 B = 2 registros), `+0x14 = 0x8C0556F0` (callback de confirmación), `+0x18 = 0x8C154268` (contexto); `+0x1C..+0x28` repiten el par (dos canales); `+0x2C/+0x30 = 0x071E2AB0/4`; `+0x34 = 0xFFFFFFFF` |
| Programación del transporte | `fn_8C058714` (0x8C058714..0x8C0587D0) escribe `[r13] = [r14+4]`, `[r13+4] = [r14+8]`, `[r13+8] = [r14+12]`, `[r13+12] = [r14+16]`, `[r13+20] = r2`. Eso mapea los offsets de canal del G2 DMA (`STAG=0x00, STAR=0x04, LEN=0x08, DIR=0x0C, EN=0x14`, base `0x005F7800`) |
| Lector host del buffer | `runtime/src/holly/g2dma.cpp`: `for (i = 0; i < len; i += 4) memory_.write32(dst+i, memory_.read32(src+i));` — lecturas de 4 B, que es exactamente el patrón observado |
| Destino | **Medido (agregado de la corrida)**: informe del replay: `G2 DMA: 16268 transfers (13982656 bytes, 13982656 to sound RAM), 0 refused`; `unmapped memory accesses: 0`. **No medido**: el destino de *estas dos* transferencias — los registros del G2 (`0x005F7800`) no se registraron (el observador de escrituras se alimenta de `note_ram_write`, y los accesos MMIO no pasan por ahí) |
| Estado del lado de sonido | `AICA: arm7 running at pc 0x00000948, 356427243 ARM instructions, 123511 FIQs, 11691 channel writes, 2720 dsp writes; mixer: 427 key-ons, 0 channels active, 5310504/5444509 samples non-zero, dsp running; SCPU sh4->arm 0, arm->sh4 0; reg writes sh4 2 arm 3186077` |

Interpretación: los paquetes de solicitud (opcodes decimales 34 y 18 observados en
frames 7351 y 7360, con confirmación en 7352 y 7360) **no se entregan a un handler
de script SH-4 por despacho directo**: lo medido es que el buffer se lee en tandas
de 32 B en el camino que programa el G2 DMA, y el descriptor del recurso lleva
`buffer = 0x8C154F00`, `len = 0x20` y `callback = 0x8C0556F0`. La hipótesis —apoyada
por esos dos hechos y por `r7 = 0x80000020`— es que cada paquete sale hacia la RAM
de sonido por G2 DMA; **el destino por transferencia no está medido** (sólo los
contadores agregados de la corrida). Esto ofrece una explicación al pendiente
histórico «no se identificó un handler SH-4 de opcode 18», sin probarlo por ausencia.

El ARM7 **sí** está corriendo (no está parado en pc 0, como decía la nota histórica
de Fase 4 de `plan_dream_recomp.md`), con 427 key-ons y el DSP activo.

## Qué NO se establece aquí

- **Que el ARM7 consuma esos paquetes.** `SCPU sh4->arm 0` indica que no hay
  tráfico de mailbox, así que si los consume es leyendo RAM de sonido. Las
  métricas del AICA no observan lecturas de esa región y no hay instrumento para
  ello en la emulación actual.
- **Que no exista un handler SH-4.** El DMA copia; no despacha. La ausencia de
  handler sigue sin probarse; lo que cambia es dónde buscarlo.
- **Que los 13,98 MB de DMA sean estos paquetes.** La media por transferencia es
  ~860 B, muy superior a los 32 B del descriptor: el grueso del tráfico es carga
  de datos de sonido, no los paquetes de solicitud.
- Que `0x071E2AB0/4` sea registro o descriptor: no aparece en este repo ni en
  `recomp/devices`, y no se atribuye.
- Equivalencia temporal/CPU/IRQ del tramo.

## Reproducción

Sonda de lecturas (nueva, inerte sin la variable):

```sh
KOFXI_UNI_READ_RANGE=8c154f00:8c155f00 python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/20261010T140935.195789Z \
  --out artifacts/arcade-runs/f4-receptor-reads-20261011 \
  --max-frames 7400 --headless --no-audio \
  --uni-probe rom_samples/personajes/0008_0002.UNI --uni-first 7300 --uni-last 7399 \
  --allow-binary-mismatch
```

`KOFXI_UNI_READ_RANGE=lo:hi` (direcciones guest, se normalizan a offset RAM) obliga
a `set_fast_main_ram(nullptr)` para que las lecturas directas de RAM no pasen
inadvertidas, y registra `kind:"read_range"` con `read_pc`, `ctx_pc`, `pr`,
dirección, tamaño, valor y `r4..r7`. `scripts/run_recomp_arcade.py` reaplica esa
variable tras sustituir el entorno grabado.

Lecturas del buffer: `0x8C04F09E` registra **dos tandas de 8 palabras de 4 B sobre el mismo
intervalo `0x0C154F00..0x0C154F1C` (32 B)** — una por paquete (frames 7352 y 7360; líneas
682-689 y 829-836 de `events.ndjson`). El byte bajo de la primera palabra es 34 y 18
respectivamente, y `r7 = 0x80000020` (32 B con el bit 31) en ambos puntos, que es la forma
del registro `LEN` del G2. También se observan: `0x8C0557C0` (dos tandas de 7 medias
palabras = 14 B, el traslado), `0x8C04B464` (una lectura por paquete del opcode, `0x22` y
`0x12`) y `0x8C04F746` (un campo por paquete). La atribución es **de bloque**, no de
instrucción: el código generado solo fija `c.pc` en inicios de bloque y llamadas, y
`read_pc` sale 0 porque las lecturas no van etiquetadas con PC exacto.

## Instrumentos siguientes, en orden de coste

1. Registrar el **destino** real de la transferencia de 32 B (los registros del G2
   no pasan por el observador de RAM: `on_watch_write` se alimenta de
   `note_ram_write`). Requiere ampliar el observador al camino MMIO o instrumentar
   `holly/g2dma.cpp` (no está en `_patched_files` de `recomp/CMakeLists.txt`).
2. Contar lecturas de ARM7 sobre la región de RAM de sonido donde aterriza el
   paquete, para decidir si el consumo existe.
3. Documentar el contrato `{buffer, len, callback, contexto}` + firma `KLBM` como
   **protocolo de sonido** en el plan, no como handler de script.
