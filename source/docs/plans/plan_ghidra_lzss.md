# Plan: retomar la investigación de LZSS con Ghidra

Contexto completo del rastreo manual (direcciones confirmadas, funciones
descartadas, hipótesis) en `docs/research/rom/pk-lz-pal.md`. Este documento es
solo el plan de instalación/uso de Ghidra para continuar desde ahí.

## 0. Estado del sistema (chequeado 2026-08-27)

- **Disco:** `/home` al 97% de uso, ~8.3 GB libres. Justo pero alcanza —
  liberar espacio antes es buena idea. Candidatos: los `build/` de
  `/home/tortita/Coding/flycast` y `/home/tortita/Coding/flycast-debugger`
  (objetos `.o` de compilación, varios GB, regenerables con un rebuild).
- **RAM:** ~2.9 GB disponibles en el momento del chequeo (de 15 GB
  totales, el resto en buff/cache reclamable). Suficiente para un binario
  de este tamaño (~1.2 MB de código real).
- **Java:** OpenJDK 25 ya instalado — de sobra para cualquier versión
  reciente de Ghidra (piden 17+).
- **Ghidra:** no instalado todavía.

## 1. Instalar Ghidra

Se instala bajando el zip de la release oficial
(`github.com/NationalSecurityAgency/ghidra/releases`) — no requiere
instalador, se descomprime y se corre `./ghidraRun`. Funciona igual en
Fedora/Asahi aarch64 que en cualquier Linux (es Java + un decompilador
nativo que Ghidra ya trae compilado para `linux_arm_64`).

## 2. Verificar soporte de SH-4 (paso crítico, hacerlo primero)

Ghidra no trae SuperH/SH-4 en la distribución base por defecto (sí trae
ARM, MIPS, PowerPC, x86, etc.). Al importar el archivo, fijarse si
`SuperH` / `SH-4` aparece en el selector de lenguaje/procesador. Si no
aparece, hace falta un módulo Sleigh de terceros para SH-4 antes de seguir
— buscarlo en ese momento.

## 3. Importar el ejecutable con la dirección correcta

`File → Import File` sobre `decrypted/ax3201p01.fmem1.dec`. Es un binario
**crudo** (no ELF), así que hay que setear la dirección base a mano en el
diálogo de opciones de importación:

- El header `SYSTEM_X_APP` ocupa los primeros `0x100` bytes del archivo.
- El código real se carga en RAM en `0x8C010000` (dirección `gamePC`,
confirmada en `docs/architecture/executable/analysis.md`).
- Por lo tanto la **dirección base a configurar es `0x8C00FF00`**
  (para que el offset de archivo `0x100` caiga exactamente en `0x8C010000`).

Esta es la misma fórmula que ya usa `scripts/sh4_disasm.py`
(`FILE_TO_RAM_DELTA = RAM_BASE_FOR_CODE - CODE_FILE_OFF`), no hace falta
re-derivarla.

## 4. Auto-análisis

Dejar correr el análisis por defecto (Function ID, referencias, etc.).
Con ~1.2 MB de código real debería tardar minutos.

## 5. Ubicarse en el mapa ya armado

En vez de arrancar de cero, saltar (`G` = Go To) directo a las
direcciones ya mapeadas en `docs/research/rom/pk-lz-pal.md`:

| Dirección | Qué es | Estado |
|---|---|---|
| `0x8C03F218` | Loader DMA / máquina de estados de carga de archivo | Confirmado — NO es el decoder, solo I/O crudo + timeout |
| `0x8C024208` | Dispatch por bit "comprimido" (bit 31, `0x80000000`, de `objeto->campo12->campo28`) | Confirmado |
| `0x8C0248E2` | Rama "no comprimido" — resultó ser parser TLV de chunks PVR reales (tags `"PVRT"`/`"GBIX"` confirmados) | Descartada como decoder |
| `0x8C046AA0` | Dispatch por tipo de wrapper (`0x28`/`0x30`/`0x40`=MAZ/`objeto==3`) | Confirmado |
| `0x8C046B10`, `0x8C046CEA`, `0x8C046DC0`, `0x8C046EA0` | Los 3 reconstructores de header PVR/MAZ (mismo template, distinto tamaño de campo) | Descartadas — operan sobre bytes ya descomprimidos |
| `0x8C053000`, `0x8c040ec0`, `0x8c040640` | Commits a VRAM (`0xA4000000`/`0xA5000000`) | Descartadas |
| `0x8C047388` | Lookup potencia-de-2 → índice (clasificación de mip/tamaño) | Descartada |
| `0x8C03F05C` | Comparación de strings case-insensitive (búsqueda de archivo por nombre) | Descartada |

## 6. Dónde Ghidra ahorra las horas que costó esto a mano

- **Click derecho → "Show References to"**: da todos los callers al
  instante, en vez de buscar literal pools a mano con capstone.
- **Decompilador** (panel automático): pseudocódigo tipo C — un loop
  `while(bit)` con `if/else` se ve de un vistazo, no hay que rastrear el
  flag T instrucción por instrucción.
- **Prioridad de búsqueda**: encontrar **quién más llama al loader DMA**
  aparte de `0x8C024208` — ese consumidor no identificado es el candidato
  más fuerte para contener la descompresión real (ver "Cómo retomar" en
  `docs/research/rom/pk-lz-pal.md`).

## 7. Al encontrar el loop

Leer el pseudocódigo del decompilador da los parámetros reales (orden de
bits, `MIN_MATCH`, fórmula de offset) sin adivinar. Actualizar
`src/lz_tool.py` con el algoritmo confirmado y validar contra los archivos
ya conocidos (buscar `GBIX`/`PVRT` limpio en la salida completa, no
truncada — el criterio que ya se venía usando).
