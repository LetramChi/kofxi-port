# Convenciones de decompilación (BIOS Atomiswave + KOF XI)

Documento compartido por el orquestador y todos los subagentes. Leerlo antes de
tocar Ghidra o escribir C.

La hoja de ruta y los criterios vigentes los fija el
[plan maestro](../docs/plans/plan-maestro-decomp-port.md), fuente de verdad a
seguir y actualizar al cerrar lotes o cambiar prioridades. Estas convenciones
definen contratos técnicos; sus fases históricas no sustituyen los hitos H1/H2
ni el orden de trabajo del maestro.

## Fases

1. **Funcional (actual):** C equivalente en comportamiento, suficiente para portar.
2. **Matching (después):** afinar el C hasta que recompile byte a byte (requiere
   toolchain SH-4 de la época; no se persigue todavía, pero no hacer cosas que lo
   impidan: mantener una función C por función original y el mismo orden de módulos).

## Objetivo

Obtener C (C99, compilable con gcc/clang en host) **funcionalmente equivalente**
al código SH-4 original, para portarlo después a otras plataformas. El hardware
(PVR2, AICA, Maple/JVS, G1/G2, registros SH-4, flash) queda detrás de una capa
HAL (`decomp/hal/`) para que la lógica del juego no dependa de él.

## Binarios

| Target | Archivo | Base | Proyecto Ghidra |
|--------|---------|------|-----------------|
| kofxi  | `decrypted/ax3201p01.fmem1.dec` (cabecera 0x100 bytes + payload, entry 0x8C010000) | archivo completo: 0x8C00FF00; payload extraído: 0x8C010000 | `~/kofxi_atomis.gpr` → `ax3201p01.fmem1.dec` |
| bios   | `roms/bios0.ic23` (128 KB, versión Sammy, CRC 0x719b2b0b; es la que carga flycast, ver `flycast/core/hw/naomi/naomi_roms.cpp`) | **0x00000000** (ver nota abajo) | `~/kofxi_atomis.gpr` → `bios0.ic23` |

**Base de la BIOS = 0x00000000 (no 0xA0000000).** El vector de reset está en
0xA0000000 (P2), pero a las pocas instrucciones hace `jmp 0x5C` y desde ahí todo
corre en el espejo P0 (0x00000000). Casi todos los literales-puntero de la ROM son
0x0000xxxx; los 0xA00xxxxx que aparecen son accesos sin caché a la flash (comandos
AMD 0x555/0x2AA, sectores 0x18000/0x1C000). Direcciones en notas y C: usar la
forma P0 (`0x0000099C`). Bloques extra en Ghidra: RAM sin inicializar en
0x0C000000 (P0) y 0x8C000000 (P1, el programa de 0x9E34+ usa GBR=0x8C000000).

**Base de KOF XI:** si se importa el archivo completo de 8 MiB, usar
`0x8C00FF00`, porque el offset de archivo `0x100` se carga en `0x8C010000`.
Si primero se extrae el payload `archivo[0x100:]`, importar ese blob en
`0x8C010000`. El proyecto y los exports actuales usan direcciones runtime y su
primera función reconocida está en `0x8C0102A0`.

## Fuentes de verdad (en este orden)

1. `docs/` del repo, en especial `docs/architecture/**` y `docs/research/**`.
   **No re-derivar** algo que ya está documentado.
2. Ghidra (decompilado + xrefs) vía MCP `ghidra`.
   Para nombres de registros de hardware: fuente de flycast en `~/Coding/flycast`
   (`core/hw/holly/sb.h`, `core/hw/pvr/pvr_regs.h`, `core/hw/naomi/atomiswave.cpp`,
   `core/hw/naomi/awcartridge.cpp`, `core/hw/sh4/modules/`). Grep por la dirección
   física (sin el 0xA0/0x80 de la región P1/P2) antes de adivinar.
3. `decomp/_ghidra_export/<target>/<ADDR>_<nombre>.{c,asm}`: decompilado y listado
   por función, para grep sin pasar por el MCP (regenerar con
   `scripts/ghidra/export_decomp.py <target>` después de cambios en Ghidra).
   Para kofxi también `disasm/ax3201p01_full.txt`.
   **Punto ciego: el grep sobre estos exports no ve las llamadas indirectas.**
   Un `COMPUTED_CALL` no deja la dirección destino en el `.asm` del caller
   (vive en un pool que se alcanza indirectamente), así que "grep no encuentra
   callers" **no** significa "no tiene callers": da falsos negativos.
   Para cualquier pregunta sobre quién llama a qué, la respuesta válida es
   `get_xrefs_to` del MCP, no el grep. Caso real: `0x8C03F04C` parecía huérfana
   por grep y tiene 5 `COMPUTED_CALL` desde `0x8C0FC0E8`.
4. Runtime en flycast-gdb (`~/flycast-debugger/flycast-gdb`, cliente
   `scripts/gdb_client.py`, guía en `docs/plans/plan_debugging_runtime.md` §8+),
   solo para confirmar hipótesis que no se pueden resolver estáticamente.
   `bios1.ic23` y `fpr-24363.ic48` (versión Sega) son variantes: solo sirven para diffs.

## Recursos exclusivos (el orquestador serializa)

- **Escritura en Ghidra:** un agente a la vez.
- **flycast-gdb:** acepta una sola conexión GDB; un agente a la vez. Conectar
  pausa el emulador (llamar `.cont()`); si la sesión se degrada, recargar el
  savestate en vez de depurar el daemon.

## Nombres

- Funciones: `subsistema_verbo_objeto`, por ejemplo `lz_decompress_block`, `player_update_state`.
- Si todavía no se entiende: `FUN_8c0xxxxx` (nombre de Ghidra), nunca inventar un nombre plausible.
- Globales: `g_` + nombre. Structs: `PascalCase`, campos `snake_case`.
- **Globales en Ghidra: el MCP no acepta esta convención.** Su linter rechaza
  `g_` + snake_case (`name_quality` / `missing_hungarian_prefix`) y exige un
  prefijo húngaro que case con el tipo: `dw`/uint, `n`/int, `p`/ptr, `sz`/char*,
  `ab`/byte[], `pfn`/puntero a función. Es una restricción de la herramienta,
  no del repo. Regla: **húngaro en Ghidra, snake_case en el C y en las notas**,
  y anotar el par en la nota de análisis. Ejemplo ya en uso:
  `g_dwLibcLastError` en Ghidra ↔ `g_libc_last_error` en C (`0x8C38DC58`, ver
  `docs/decomp/kofxi/libc.md`). Para globales conviene
  `set_global(address=..., type_name=..., name=..., plate_comment=...)`, que
  valida nombre y tipo en una sola transacción.
- Campos desconocidos: `unk_0x1C` (offset en hex).

## Estados de una función (tracker)

`unmapped` → `analyzed` (nombre/firma/tipos aplicados en Ghidra + nota) →
`lifted` (C escrito) → `verified` (revisado contra el ASM, PASS).

El tracker vive en `docs/decomp/<target>/progress.md`. Una fila por función:
`| addr | nombre | módulo | estado | archivo C | notas |`.

## Niveles de aceptación (T1–T3)

Fija cuánta comprobación exige un cuerpo según sus propiedades, no según quién
lo escribió. Es la tabla del [plan maestro](../docs/plans/plan-maestro-decomp-port.md)
§5 y la implementa el paquete [C1](../docs/plans/packages/C1-acceptance-tiers.md).

| Nivel | Aplica a | Comprobaciones |
|---|---|---|
| **T1** | sin punto de sondeo de IRQ y sin llamada a código guest | retorno, estado, accesos ordenados y total de ciclos en casos sintéticos con controles negativos |
| **T2** | llama a otro código guest | T1 sobre al menos un fixture natural; replay de sesión igual con el contador de entradas por encima de cero |
| **T3** | puntos de sondeo, llamadas bloqueantes o retorno no local | T2; entrega de IRQ en cada punto de sondeo; variantes de `FPSCR`; reanudación |

Reglas:

- **El total de ciclos se comprueba siempre**, también mientras original y C
  conviven en el mismo binario: un conteo equivocado desplaza el planificador
  (caso A033).
- Un resultado *dirigido* no sube de nivel: T2 y T3 exigen replay de sesión; solo
  el resultado *independiente* (P2) sostiene una afirmación de fidelidad.
- Contador a cero, fixture incompleto, omisión o timeout nunca son PASS.
- El nivel se declara por cuerpo en el overlay del inventario (`tier` y el
  booleano `meets_tier`), junto a `evidence`; un cuerpo sin nivel declarado se
  trata como no aceptado.
- Etiquetar un cuerpo usa la evidencia que ya tiene su verificador; no se
  re-verifica para asignar nivel. Si la evidencia está por debajo del nivel, se
  anota `meets_tier: false`; si cumple todos sus checks, `true`.

## Herramientas de Ghidra

- Ghidra 12.1.2 en `~/ghidra_12.1.2_PUBLIC`. En esta máquina (aarch64) el
  decompilador nativo se compiló a mano y está en
  `Ghidra/Features/Decompiler/os/linux_arm_64/` (si se reinstala Ghidra, repetir:
  `make ghidra_opt sleigh_opt ARCH_TYPE=` en `src/decompile/cpp`).
- Scripts headless en `scripts/ghidra/` (PyGhidra; Ghidra 12 ya no trae Jython).
  Correrlos con `~/.config/ghidra/ghidra_12.1.2_PUBLIC/venv/bin/python`
  (venv con Python 3.11, ver `scripts/ghidra/ghidra_common.py`).
  Leen una **copia** del proyecto guardado, así que la GUI puede seguir abierta,
  pero lo que no esté guardado no se exporta.
  - `export_decomp.py <target>` → `decomp/_ghidra_export/<target>/`
  - `export_annotations.py <target>` → `docs/decomp/<target>/ghidra_symbols.json` + `types.h`
  - `import_annotations.py <target> --project <nuevo.gpr> --create [--analyze]`
  - `test_roundtrip.sh <target> [proyecto] [--seed]` (export → import → export idéntico)
- Los scripts inline del MCP están deshabilitados (`GHIDRA_MCP_ALLOW_SCRIPTS`).

## Reglas para Ghidra

- Todo rename o tipo que se aplique en Ghidra también queda anotado en la
  nota de análisis, para que el conocimiento no dependa del `.rep`.
- El proyecto Ghidra (`~/kofxi_atomis.*`) está fuera del repo. La fuente
  versionada de las anotaciones es `docs/decomp/<target>/ghidra_symbols.json`
  (+ `types.h`), generada con `scripts/ghidra/export_annotations.py` y
  reaplicable con `import_annotations.py`. Exportar al cerrar cada módulo.
- En otra máquina: clonar el repo, poner las ROMs, desencriptar, importar el
  binario en Ghidra y correr `import_annotations.py`.
- **No editar `ghidra_symbols.json` ni `types.h` a mano**: se cambian en Ghidra y
  se regeneran con `export_annotations.py`. Si un cambio se hizo a mano, Ghidra
  queda desfasado y el próximo export lo pisa.
- Paso a paso completo para reproducir el proyecto y los experimentos de runtime:
  `docs/decomp/REPRODUCIR.md`. El flycast parcheado está en `tools/flycast/`.
- Worktrees de git no traen `roms/`, `decrypted/` ni `disasm/` (están
  ignorados): un agente aislado en un worktree debe usar rutas absolutas al repo principal.

## Reglas para el C

- Cada función lleva una cabecera con la dirección original:
  `/* 0x8C0123AC | FUN_8c0123ac | verified */`
- Estructuras con aserciones de layout cuando se conoce: tamaño total y
  offset de cada campo relevante.
  **`_Static_assert` es C11 y el build es C99 estricto** (`-std=c99
  -Wpedantic -Werror`), así que no se puede usar. La forma equivalente que
  sí compila, y la que hay que escribir, es el array de tamaño negativo:

  ```c
  typedef char X_size_check[sizeof(X) == 0x40 ? 1 : -1];
  typedef char X_campo_check[offsetof(X, campo) == 0x0C ? 1 : -1];
  ```

  Falla en compilación igual que `_Static_assert`, solo que el mensaje es
  "tamaño de array negativo" en vez del texto de la aserción. Ejemplo real:
  `decomp/kofxi/include/cart_io.h`.
- Tipos de ancho fijo (`uint32_t`, `int16_t`...). No asumir `sizeof(long)`.
- Aritmética: respetar signo/ancho exacto del SH-4 (overflow de 32 bits,
  `shad`/`shld`, `dmuls`, `div0s/div1`). Documentar si se simplifica.
- Punto fijo y FPU: mantener la precisión original (FPSCR PR/SZ). Si una
  operación usa `fsca`/`fsrra` (aproximadas en SH-4), dejar un `TODO(precision)`.
- Accesos a hardware (direcciones 0xA05F..., 0xFF..., 0x00700000, etc.) **solo**
  a través de funciones de `decomp/hal/`. Nunca un puntero crudo en la lógica.
- Endianness: el SH-4 es little-endian aquí; al leer blobs de ROM usar helpers
  explícitos (`rd_u32le`) y no casts de puntero.
- Nada de "mejorar" el algoritmo original. Si hay un bug en el original, se
  replica y se marca con `/* ORIGINAL BUG: ... */`.

## Notas de análisis

`docs/decomp/<target>/<modulo>.md`: por función, propósito, firma, callers y
callees, globals tocados, hipótesis abiertas y **nivel de confianza** (alto/medio/bajo).

## Git

`decomp/` y `docs/decomp/` se commitean (el repo es privado). Los dumps crudos
de Ghidra (`decomp/_ghidra_export/`) no se commitean, igual que `disasm/`.
Si el repo se hace público, hay que revisar esta decisión.
