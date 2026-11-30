# Informe final — decompilación funcional de la BIOS Atomiswave

Cierre del plan de `docs/decomp/PROMPT_bios.md` (fases 0–3), 2026-09-19.
Reproducción paso a paso: `docs/decomp/REPRODUCIR.md`.

## Resultado

El arranque normal completo de la BIOS (`roms/bios0.ic23`, 0x0000–0x0969) está
decompilado a C99 portable (`decomp/bios/src/`, 8 módulos, 15 funciones) detrás
de una HAL (`decomp/hal/`). Compilado en host y ejecutado contra una HAL stub,
produce **exactamente la misma secuencia de accesos a hardware** que la BIOS
real corriendo en flycast: 1072/1072 transiciones idénticas en operación,
ancho, dirección, valor y orden, hasta el salto al entry del juego
(0xAC010000). La captura de referencia se volvió a tomar y se reprodujo.

## Cobertura

| Región | Funciones | Estado |
|---|---|---|
| Bootrom 0x0000–0x09E0 (boot normal) | 15 | **15 verified** (C revisado contra el asm, PASS) |
| Bloque X 0x9E1C–0xA677 (loader ISO9660/GD-ROM incompleto) | 24 entradas conocidas | **residuo no funcional**: compartido con la BIOS Sega, roto en ambas posiciones; ninguna entrada se ejecutó en el boot normal ni en los 60 s siguientes (`block_x_runtime.md`, `rom_regions.md`) |
| 0x8C000xxx / 0x8CE00000 | 11 | stubs de Ghidra (código que el Bloque X espera en RAM; no está en la ROM) |
| Datos | — | tablas de registros, strings, fuente 16×16 (0x0C98), 3 imágenes del logo: identificados y tipados. Flash alta: particiones identificadas; 0x1A000 = registro de fábrica de la placa. 0xA678–0xA6AB es probable residuo de programación; 0xA6AC–0xFFFF (~22 KB) no se usa y su contenido sigue sin identificar (`rom_regions.md`). |

Unmapped / analyzed-sin-lift: ninguna función del boot normal.

Qué se sabe ahora del boot (detalle en `README.md` y las notas por módulo):
init de BSC/SDRAM y registros por tabla (tabla de video elegida por el tipo de
cable en PDTRA), test de 16 MiB de SDRAM con LFSR que se salta si las monedas
1P+2P están activas al encender, header del cart por GD-DMA con AW_EPR_OFFSET,
logo, ERROR 00 (RAM) / ERROR 01 (header ≠ `SYSTEM_X_APP`), NOTICE + borrado y
programación de la flash de la BIOS si cambió el cart, y carga del programa
según header+0x60..0x6C con salto al entry.

## Pruebas

| Test | Tipo |
|---|---|
| `bios_midboot`, `bios_finalboot` | por módulo, con HAL propia; cubren rutas de error (ERROR 00/01, flash) |
| `bios_smoke_boot` | boot completo contra la HAL stub |
| `bios_trace_vs_flycast` | boot completo vs. traza real de flycast; se comprobó que detecta una mutación |
| `scripts/ghidra/test_roundtrip.sh` | anotaciones de Ghidra reproducibles (export → import → export) |

## Riesgos conocidos

1. **Caminos validados contra flycast (actualizado):** además del boot de
   referencia, los cables 1–3, "ID coincide", el test de RAM completo, ERROR 00
   (falla de SDRAM inyectada) y ERROR 01 (header alterado, dos ciclos de
   parpadeo) coinciden con flycast (`scripts/bios/validate_paths.sh`). Las
   fallas se inyectan en el emulador; no son hardware real.
2. **La referencia es flycast, no hardware.** Donde flycast simplifica (monedas
   simuladas en la primera lectura, registros
   que no emula como 0xA0702C00), la traza hereda esa simplificación.
3. **La traza solo ve MMIO** (P4 y 0x005F0000–0x0070FFFF). VRAM, SDRAM y
   comandos a la flash se validan solo con tests por módulo y revisión.
4. **La HAL stub es un modelo mínimo** (flash AMD sin tiempos ni estado DQ7,
   vsync sintético). Suficiente para el boot, no para otro código.
5. **Semántica sin cerrar**: 0xA0702C00 (tag por tipo de cable), el sentido del
   barrido de lectura de 0x5C y el contenido de 0xA6AC–0xFFFF (se sabe que no se usa, no qué es).
6. **Dependencias fuera del repo**: ROMs, imagen descifrada del cart y
   flycast parcheado (versionado como parche en `tools/flycast/`).

## Reconstrucción de la ROM (agregado después del cierre)

`decomp/bios/asm/bootrom.s` (asm simbólico del bootrom) + `make -C decomp/bios/asm check`
reconstruye `bios0.ic23` **idéntica byte a byte** (el resto de la ROM sale de la
original con `.incbin`). La versión desplazada +0x10 arranca en flycast con la
misma traza MMIO que la original, y un control negativo diverge donde debe
(`scripts/bios/test_relocation.sh`). Base para modificar la BIOS.

## Qué queda para la fase de matching

- El bootrom es **asm escrito a mano**, no salida de un compilador: el binario
  idéntico se obtiene reensamblando (hecho, ver arriba), no recompilando el C.
  El C sigue siendo la versión portable.
- Si se quisiera matching del Bloque X (sí es C compilado, estilo Hitachi SHC),
  haría falta el compilador SHC de la época y antes su análisis completo.
- Mantener la regla actual (una función C por unidad, mismo orden de módulos)
  por si se decide intentarlo.
