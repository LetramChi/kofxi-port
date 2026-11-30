# R03 — verificadores dirigidos de extras UNI en Linux x86-64 (08-nov-2026)

**Alcance:** ejecutar en Linux los comparadores dirigidos de los extras del UNI
que hasta ahora se habían validado en Windows/MSVC, y registrar el resultado y
sus límites. **No cierra R03**: son contratos dirigidos, no escenarios de juego
ni activación runtime.

**Corrección 10-nov-2026:** el rango `8c12a7e0:8c12a800` de este informe es
semiabierto, pero eso no explica la ausencia de 8: el parser usa
`(xflags & 0xF0)>>4` y `xflags & 0x0F`, y el censo de los 43 sidecars no tiene
ningún nibble > 7. `0x8064` despacha 6/4; los slots 8–F no son naturales. Ver
[selector y censo](r03-extras-selector-2026-11-10.md) y
[runtime de slots](r03-slot8-runtime-2026-11-10.md). Las conclusiones dirigidas
de este documento siguen siendo válidas.

## Identidad

| Dato | Valor |
|---|---|
| Commit | `883b20a` |
| Build | `linux-x86_64-release`, gcc 12.2, Docker `kof02um-build:bookworm` |
| ROM | `decrypted/ax3201p01.fmem1.dec` (original, SHA-256 `6374d8cf…`) |
| Interprete | `DREAM_DEV_INTERPRETER=ON` |
| GUI / audio | No usados; todo headless |

## Comandos y resultados

```sh
./build/recomp/kofxi_verify_uni_late_extras decrypted/ax3201p01.fmem1.dec
./build/recomp/kofxi_verify_uni_extra_relative decrypted/ax3201p01.fmem1.dec
./build/recomp/kofxi_verify_uni_extra_scaled_channel16 decrypted/ax3201p01.fmem1.dec
./build/recomp/kofxi_verify_uni_extra_e decrypted/ax3201p01.fmem1.dec
./build/recomp/kofxi_verify_uni_extra_entry_irq decrypted/ax3201p01.fmem1.dec --operandfloat
```

Los cinco binarios terminaron con código 0.

### Extras de nibble (`late_extras`)

```text
PASS: nibble 8 132798 semantic cases; ...
PASS: nibble 8 612 register/stack cases; ...
PASS: nibble 9 132798 semantic cases; ...
PASS: nibble 9 612 register/stack cases; ...
PASS: nibble A 263870 semantic cases; ...
PASS: nibble A 612 register/stack cases; ...
PASS: nibble B 394942 semantic cases; ...
PASS: nibble B 612 register/stack cases; ...
PASS: nibble C 1726 semantic cases; ...
PASS: nibble C 612 register/stack cases; ...
PASS: nibble D 1726 semantic cases; ...
PASS: nibble F 263870 semantic cases; ...
PASS: nibble F 612 register/stack cases; ...
```

Cobertura declarada por el verificador: barridos u16 por operando en ambos
modos, alias de RAM P1/P2, solapamiento stream/destino, accesos ordenados,
RAM externa de 4096 bytes, `Ctx` completo en los casos de registro/pila,
16 MiB de RAM y bytes de dispositivo, y PC de puente/ruta viva. **IRQ y
activación runtime quedan excluidos** por el propio verificador.

### Nibble 6 y helper relativo (`extra_relative`)

```text
PASS: 151162 helper arithmetic cases against original ROM; modulo-32 products and independent truncation.
PASS: 265994 nibble6 semantic cases; exhaustive first/second u16 sweeps in both modes, aliases and stream/destination overlap.
PASS: 1904 register/stack cases across both functions, raw/tagged/live RAM and tagged/live MMIO routes; full Ctx except separately checked return-PC conventions.
PASS: two entry poll callbacks before handler/helper stack frames; exact poll PC/cycles/PR/SP and post-poll register mutations consumed. Real IRQ/RTE not tested.
```

### Nibble 5 escalado (`extra_scaled_channel16`)

```text
PASS: 397992 cases; all u16 operands in modes 1/2, signed boundaries, low-byte mode aliases, P1/P2 RAM aliases, aligned stream/destination overlap.
PASS: 864 register/stack cases; Ctx fields and runtime cycles, separately checked RTS-site/return-target PC contracts, all 16 MiB RAM and ordered data accesses including stack.
PASS: entry poll callback occurs once before the stack frame and body consumes post-poll registers; real IRQ delivery remains unverified.
PASS: 160 memory bridge cases; RAM/MMIO operand and destination, ordered instruction-PC-tagged accesses, device state, Ctx/return contracts and 16 MiB RAM.
PASS: 160 additional live-Ctx adapter RAM/MMIO cases with the same checks.
```

### Extra E y helper (`extra_e`)

```text
PASS: 65536 u16 helper cases against emitted body, instructions and u8.8 oracle; complete Ctx and 32-byte stack window.
PASS: 18432 E/helper full-Ctx, per-access Ctx, ordered-access, 16 MiB RAM/MMIO and call-hook cases; 3072 FPU observer mutations.
```

### E con IRQ de entrada (`extra_entry_irq`)

```text
PASS: 2 nested-helper observer PR changes preserve nonlocal transfer, context and full RAM against original emitted bodies
PASS: 6912 cases, 384 real TMU IRQ/RTE deliveries per route; poll contexts, Ctx except return-site PC, 16 MiB RAM, pending/INTEVT; also 64-bit guest clocks without due event
PASS: 4 observer-induced PR changes preserve nonlocal target, context and full RAM
```

## Lectura

Los contratos dirigidos de los extras (5, 6, 8, 9, A, B, C, D, F), del extra E,
de su helper u8.8, de los polls de entrada y de las entregas IRQ/RTE del camino
E pasan con el compilador y la plataforma Linux, no solo con MSVC/Windows. Es
una mejora de portabilidad y de reproducibilidad del banco de pruebas.

## Alcance runtime del opcode A009 (corrección)

El censo de opcodes da al **opcode Sec4 `0xA009`** 11 acciones en Benimaru,
Kasumi, Kyo y Shen Woo. La acción 184 de Shen Woo lo contiene en el offset 4:

```text
A001 0082  A009 0001 A010  A029 A01A FFFF ...
```

El primer opcode `A001` consume un operando, así que `A009` es el segundo
opcode real. Se forzó la acción 184 y el override C de
`uni_script_a009` (`0x8C09811A`) registró **una entrada**. Ese handler ya está
en `default_boot`; la acción forzada sirve como evidencia acotada de que la
ruta Sec4 lo ejecuta, no como aceptación de gameplay.

**Corrección importante:** el `A009` de un script Sec4 es
`uni_script_a009` (`0x8C09811A`), **no** el extra UNI `0x8C083E0E`. Los extras
8–F viven en otra tabla (base `0x8C12A7E0`) y no se alcanzan con este opcode.
El intento anterior de vigilar `0x8C083E0E` desde esta acción no era una prueba
válida de su alcanzabilidad; el cero observado no dice nada sobre los extras.
La tabla de extras sigue sin una ruta runtime observada.

## Dos tablas y dos selectores

La inspección del parser `0x8C082D78` separa dos dispatch distintos que el
informe anterior mezclaba:

- **Sec10**: la tabla `0x8C12A850` (13 operaciones × 2 modos) se indexa con
  `byte[record+24]`, el nibble alto de la palabra de opcode del stream. El
  handler recibe `r6 = 0` o `1` y el cursor del stream.
- **Extras**: la tabla `0x8C12A7E0` se indexa con los **nibbles alto y bajo de
  `state+16`**, copiados a `sp+18`/`sp+19` en `0x8C08338A..0x8C0833A4`, y se
  despacha en `0x8C083402` (canal `r6=1`) y `0x8C08341E` (canal `r6=2`).
- Hay una tercera familia en `0x8C0823F4`, usada cuando `state+8 & 0x180` está
  activo; no se ha identificado por completo y es la candidata a explicar las
  llamadas C/D.

Por eso `record+24` **no es** el selector de los extras. La traza que lo
registra se llama ahora `sec10_index`; el selector de extras es
`state+16 & 0xF0 >> 4` y `state+16 & 0x0F`.

### Distribución runtime de los extras

Con `KOFXI_UNI_READ_RANGE=8c12a7e0:8c12a800`, las lecturas de la tabla de
extras se ven en los PCs `0x8C083402` (nibble alto) y `0x8C08341E` (nibble
bajo). Cuatro escenas dan **13.694 lecturas** y solo índices 0–6:

| Escenario | Lecturas | Índices |
|---|---:|---|
| Oswald 600 | 3.380 | 0:1.111, 1:2.226, 2:9, 3:20, 4:9, 6:5 |
| AI match | 2.932 | 0:799, 1:2.108, 2:2, 3:10, 4:8, 5:2, 6:3 |
| Shen Woo 600 | 3.266 | 0:976, 1:2.208, 2:42, 3:26, 4:9, 6:5 |
| Duck King victoria | 4.116 | 0:1.225, 1:2.861, 2:8, 3:5, 4:11, 5:1, 6:5 |

Ninguno usa 8/9/A/B/F. Los handlers observados por calls-only incluyen además
C/D; como no aparecen en las lecturas de `0x8C12A7E0`, se atribuyen
provisionalmente a la familia `0x8C0823F4`, no a esta tabla.

### Sec10: `record+24`

La traza `sec10_index` (antes `extra_index`) registra la escritura de
`record+24` en `0x8C083028`. En seis escenas suma **7.015 escrituras** con
índices 0/1/2/6/9; ninguna con 8/A/B/F. Son índices de **Sec10**, no de los
extras.

El cursor del stream confirma la estructura:

```text
0x8C9F7DC4  cursor de entrada
0x8C9F7DD4  0x1074  -> índice Sec10 1 (nibble alto)
0x8C9F7DD6  cursor tras leer el opcode (primera escritura de record+24)
```

Preámbulo: 16 bytes; la palabra de opcode está en `entry+0x10`; después el
handler consume sus operandos.

### Candidatos Sec10 en la fila de Oswald

La tabla de offsets de la fila (`row+4+4*i`, offsets `0x1004..0x45a8`) tiene
128 entradas. Al recorrer los tres primeros registros desde `row+offset+0x10`
con los anchos de la tabla de Sec10, **59 de 128 entradas** contienen un índice
8/A/B/F de **Sec10**; la mayoría son un `0x8000`/`0x8011` como segundo registro
(offsets `0x1320`, `0x13b4`, `0x148e`, `0x1b8c`). La animación jugada en el
escenario (offset `0x2324`) no está entre ellas.

Prueba dirigida: forzar `state+0 = 0x1320` produce **10 escrituras de índice
Sec10 8**, `table=sec10`, `active=1`. No es una prueba del extra 8: el selector
de extras es `state+16`, que no se tocó. El handler `0x8C083D80` no se llamó
porque el nibble de extras no era 8.

### Herramienta

- `KOFXI_UNI_SEC10_INDEX_TRACE=1` (alias `KOFXI_UNI_EXTRA_INDEX_TRACE`) registra
  `record+24` con frame, índice, registro, cursor, `r5`, activo, flags y tabla.
- `KOFXI_UNI_READ_RANGE=lo:hi` funciona también en modo traza y permitió leer el
  byte activo, `state+8` y las tablas.
- Para los extras falta trazar los nibbles de `state+16` en `0x8C083402/41E`.
- El poke directo de `state+16` (`0x8C197394`) a `0x80` no produjo índice 8:
  el juego reescribe ese campo antes del parser. No se usa como control
  positivo; la lectura de la tabla es la evidencia válida.

Durante el intento se encontró y corrigió que `run_recomp_versus.py` no
preservaba `KOFXI_UNI_CALLS_ONLY`; sin él, la receta calls-only se degradaba a
la traza normal y no emitía `guest_call`. Con la corrección, el escenario
Oswald de 600 frames emitió **28.328** llamadas a `0x8C0A377A`, así que la ruta
calls-only vuelve a ser reproducible desde el runner.

## Límites

- Los verificadores comparan contra cuerpos emitidos/interpretados del mismo
  runtime; no son la referencia independiente de R04.
- No hay activación runtime de estos extras en una partida ni en un escenario
  versus. Los propios mensajes excluyen IRQ o activación fuera de los casos
  dirigidos (según el verificador).
- No se probaron FPSCR distinto de cero, reanudación no local general ni
  registros de dispositivo reales.
- Pasar contratos dirigidos no demuestra que la ruta se use en el juego ni
  cierra R03.

## Siguiente

1. Trazar los nibbles de `state+16` en `0x8C083402/41E`, que son el selector
   real de los extras, y buscar acciones que produzcan 8/9/A/B/F.
2. Elegir una ruta de extra que el juego ejecute de verdad y añadir un
   escenario versus con activación runtime explícita.
3. Medir IRQ y `FPSCR` en esa ruta, no solo en los fixtures.
4. Cruzar los contadores dirigidos con los del corpus natural para descartar
   rutas muertas o no representativas.
