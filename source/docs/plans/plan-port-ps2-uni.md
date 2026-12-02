# Plan: usar la versión PS2 (SLPS-25660) para decompilar y portar contenido a Atomiswave

> Fecha: 2026-09-28. Medido sobre la ISO `SLPS_256.60.KOFXI.ISO` y sobre
> `fs_extracted/` (AW). Todas las cifras de §2 salen de
> `scripts/ps2/compare_ps2_uni.py` (≈35 s).

## 0. Estado del insumo: la ISO

- ISO de trabajo: `SLPS_256.60.KOFXI.ISO`, 810 858 652 bytes,
  MD5 `ecf3c9d4295a365be203819f6d81e0fd` (395 927 sectores, completa). Una
  primera copia truncada de 508 MB, hecha a mitad de descarga, ya se
  reemplazó.
- **Es un rip de la scene, no un redump**: `NF25_CD.ELF`, `NTGUI2.ELF`,
  `KOF_000x.DAT` y `NTCNFBIN/*` son stubs de 256 bytes con "www.tgbus.com",
  y el ELF tiene cadenas de CRI reescritas ("ADXRT Ver.3020 WWW.TGBUS.COM
  JimPossible"). Los datos del juego (`DATA/PL*`, `PAL*`) tienen fechas de
  2006 y cuadran con AW, así que parecen intactos. Aun así, antes de sacar
  conclusiones finas sobre el **código** conviene validar el ELF contra un
  hash de redump (o conseguir un redump). `SYSTEM.CNF`: `VER = 1.03`.
- Extracción local: `ps2_extracted/` (769 MB, sin `NF/`). La ISO y
  `ps2_extracted/` ya están en `.gitignore`.

Comando usado:
```bash
7z x -ops2_extracted "<iso completa>" -x'!NF'
```

## 1. Qué trae la ISO

| Ruta | Contenido | Relación con AW |
|---|---|---|
| `SLPS_256.60` | ELF MIPS R5900, 3 MB, compilado con **Metrowerks (MW MIPS C 2.4.1)**, sin símbolos | mismo código fuente del juego que el SH-4 de AW |
| `DATA/PL`, `PL2` | 50 `.UNI` (IDs 0x00–0x31), variante "PL" | 43 comparten ID con AW |
| `DATA/PLA`, `PLA2` | 50 `.UNI`, variante "PLA" | **la más parecida a AW** (ver §2.2) |
| `DATA/PAL`, `PAL2` | 50 `.PAL`, 6144 B | 41 byte-idénticos a AW; formato igual |
| `DATA/ZDX/KOFXIBGM.DAT` | contenedor **AFS** (259 entradas, ~4 700 cabeceras ADX) | AW usa ADX sueltos; 0 coincidencias binarias (otros parámetros de codificación) |
| `DATA/BG`, `BG_BIN`, `WIN`, `MENU`, `DEMO`, `GALLERY`, `MISSION*`, `PLUS` | fondos (`.BCC/.BIN`), LZ, GRC, demos, galería, misiones | 9 de 37 archivos `BG` byte-idénticos a AW; el resto por analizar |
| `DATA/PL2/SKILL.DAT`, `VSTABLE.BIN`, `COMMAND.BIN` | datos solo-PS2 | sin equivalente conocido en AW |

**Personajes exclusivos de PS2** (IDs 0x29–0x2F, en `PL2`/`PLA2` y
`PAL2`): EX Kyo, Geese, Mai, Tung Fu Rue, Hotaru, Mr. Big y Robert. El orden
exacto ID→nombre está sin confirmar (la tabla de nombres del ELF lista
`… ROBERT Mr.BIG HOTARU EX KYO`, ver §3).

## 2. ¿Se parecen los UNI? Sí: mismo formato, con dos diferencias de plataforma

### 2.1 Cabecera y secciones

- AW: 22 entradas, bloque de config en `0x60`. PS2: 18 entradas, config en
  `0x80`. Mismo empaquetado `(id<<24)|offset`, mismo terminador.
- PS2 **no tiene las secciones 13, 14, 15 y 16** (contenedores `SOSB/SOSP` y
  sus tablas de coordenadas). La cadena `SOSB`/`SOSP` no aparece en ningún
  archivo PS2 ni en su ELF, mientras que el ejecutable AW la contiene 15
  veces. Es un formato **propio de la versión Atomiswave/PVR**.
- Secciones de la PS2 alineadas a 0x40 (AW a 0x20): de ahí vienen muchas
  diferencias de tamaño que no son de contenido.

### 2.2 Secciones de lógica (identidad byte a byte, sin el relleno final)

| Sec | AW = PL | AW = PLA | total |
|---:|---:|---:|---:|
| 1 | 28 | 38 | 40 |
| 2 | 17 | 19 | 40 |
| 3 | 1 | 1 | 41 |
| 4 (scripts de acción) | 25 | **40** | 41 |
| 5 | 1 | 1 | 41 |
| 6 | 24 | 30 | 30 |
| 7 | 26 | 30 | 31 |
| 8 | 31 | 31 | 31 |
| 9 | 32 | 32 | 32 |
| 10 (animaciones) | 1 | 1 | 41 |
| 12 | 36 | 41 | 43 |
| 17 | 0 | 0 | 41 |
| 18 | 0 | 0 | 40 |
| 19 | 38 | 40 | 40 |
| 20 | 25 | 30 | 30 |

Lectura:

- **`PLA` es prácticamente el balance de AW; `PL` es el rebalanceo de la
  consola.** Hipótesis a confirmar: el juego elige `PLA` en algún modo
  "arcade".
- Sec10 casi nunca es idéntica en bytes, pero **por animación sí**: de las
  20 694 animaciones AW, **20 028 son idénticas campo a campo** (duración,
  flags, hitboxes, extras) en `PLA`; en 38 de 41 personajes coinciden todas.
  PS2 agrega **39 animaciones nuevas por personaje** (1 564 en total) en
  slots que AW no usa. Es decir, Sec10 PS2 ⊇ Sec10 AW.
- Sec3/5/17/18 difieren en casi todos. Es de esperar que sean tablas de
  offsets desplazados por las animaciones nuevas, pero **no está verificado**.

### 2.3 Gráficos: mismos datos, otro layout

- **Sec22 (píxeles 4bpp):** son los mismos tiles 8×8. AW los guarda en
  **orden Morton (twiddled PVR)** y PS2 los guarda **lineales, fila a fila**.
  En Ash coinciden 40 421/40 421 tiles en el mismo índice. En todo el roster,
  el 99,76 % de los tiles PS2 (1 219 325 / 1 222 263) existe en AW; el resto
  de las diferencias es de orden, y ~0,24 % es arte nuevo o retocado (sobre
  todo 0x08, 0x0D, 0x12, 0x26, 0x27). Convertir es una permutación de
  nibbles sin pérdida.
- **Sec11 (descriptores de sprite):** mismo número de descriptores. Cambia la
  codificación:
  - AW: `u8 fmt0, u8 fmt1, u8 wu, u8 hu, u32 base/flags`, una máscara de
    bits por columna y luego referencias a tiles (secuencia, bytes o u16,
    según `fmt1`).
  - PS2: `u8 fmt0, u8 ?, u8 wu, u8 hu` y después registros
    `u16 tile, u16 largo, u16 col, u16 fila`, es decir **runs verticales de
    tiles consecutivos**.
  - Coincidencia de rejilla (celda → tile): **18 082 / 24 250 (75 %)**. Los
    fallos que se revisaron vienen de las dos partes: descriptores AW que
    `pal_uni_parser` todavía no lee bien (por ejemplo `hu` = 46 > 32 bits, o
    padding en el último descriptor) y variantes PS2 con el segundo byte
    ≠ 0 y cuerpo corto (¿referencia/flip a otro descriptor?).
- **PAL:** mismo formato. 41 de 43 son byte-idénticas.

### 2.4 Scripts (Sec4) de los personajes nuevos

Los 7 personajes solo-PS2 usan palabras `A0xx` que no aparecen en ningún UNI
de AW: `A005 A01D A044 A057 A058 A059 A06D A06E A06F A083 A08E A08F A091 A094`.
El censo es estructural, así que parte de estos valores pueden ser operandos
y no opcodes. Si alguno es un opcode real, **el motor AW no lo implementa** y
portar al personaje exige parchear el intérprete (o reescribir esas
acciones).

## 3. Cómo ayuda la PS2 a la decompilación

1. **Mismo código fuente en otra arquitectura.** Ghidra decompila MIPS mucho
   mejor que SH-4 (sin delay slots raros de FPU, sin pools de literales),
   así que para cada función SH-4 difícil se puede leer su gemela MIPS. No
   es un "matching decomp": los compiladores son distintos (Metrowerks en
   PS2, probablemente Hitachi/Renesas SHC en AW). Sirve para entender la
   lógica, no para comparar bytes.
2. **Anclas para emparejar funciones.** 214 cadenas compartidas entre ambos
   ejecutables: nombres de tareas y directores (`1P INFO`, `STAGE SELECT`,
   `2P TELOP`, `ANIMAL_CTL`…), CRI `cvFs*`/`adxf_*` y la tabla de nombres.
   El menú de debug de AW **no** está en PS2. Emparejamiento hecho:
   `docs/decomp/kofxi/ps2_pairs.json`, con 64 pares. A eso se
   suman las constantes de formato (`0xA05C` como terminador de Sec4, IDs de
   sección, tamaños de registro de 20 B en Sec10, stride 0x98 del descriptor
   de personaje).
3. **Oráculo de formato.** Donde AW y PS2 difieren solo en layout (Sec11,
   Sec22), el código PS2 que lee la versión "simple" (runs lineales) aclara
   qué significa cada campo del formato AW, que es más barroco.
4. **Diferencial de datos.** `PL` vs `PLA` vs AW es un experimento natural:
   un campo que cambia solo entre `PL` y `PLA` es de balance (daño, frames,
   hitbox), y uno que se mueve con las animaciones nuevas es un puntero u
   offset. Eso acelera cerrar Sec3/5/17/18 (ver
   `plan-uni-secciones-abiertas.md`).
5. **Runtime.** PCSX2 ya se usó para el memlog (ver `uni.md`). Con el ELF
   local se pueden poner breakpoints en PCSX2 sobre el lector de cada sección
   y confirmar la semántica sin depender de la sesión de flycast.

## 4. ¿Es posible portar los personajes adicionales de PS2 a AW?

**Los datos, sí; el trabajo grueso está en el código y en el espacio de ROM.**

| Pieza | Dificultad | Detalle |
|---|---|---|
| Secciones de lógica 1–10, 12, 17–20 | baja | mismo formato; copiar la variante `PLA2` (y ajustar el alineamiento a 0x20 si hace falta) |
| Paletas | nula | mismo formato |
| Sec22 píxeles | baja | lineal → Morton, sin pérdida |
| Sec11 descriptores | media | runs → máscaras + refs; hay que cerrar las variantes de `fmt1` en ambos lados |
| Sec13–16 (SOSB/SOSP) | **alta / desconocida** | no existen en PS2. No sabemos qué las lee (la sonda runtime de Ash dio negativo en la página 0). Si el motor no las necesita para lo básico, alcanza con un contenedor vacío o copiado de otro personaje; si sí, hay que entender el formato para generarlo |
| Opcodes Sec4 nuevos | media–alta | ver §2.4; hay que implementar esos handlers en el SH-4 o evitarlos |
| Roster en el ejecutable | media | tablas de charID → UNI/PAL (`UNI_idx = 2·charID + 4`), selector de personajes, retratos, orden de equipos, número máximo de IDs, textos. `webapp`/`exe_editor.py`/`scripts/sprites/_analyze_unlock.py` ya tocan parte de esto |
| Assets fuera del UNI | media | retratos y caras de selección (GRC/LZ), win quotes (`WIN/`), cut-ins de super (AW tiene `p_<char>_cut_*`), demos, voces |
| Audio | media | PS2 los guarda en AFS/ADX con otros parámetros; hay que extraer y recodificar al formato y la tasa de muestreo que espera AW |
| **Espacio en ROM** | **alta** | el filesystem G1ROM ocupa hasta `0xDD91D8F` de 224 MiB de MROM: quedan **~2,4 MiB** al final (y esa cola no está vacía, así que hay que revisarla). Un personaje UNI+PAL pesa 1,2–1,6 MB, más cut-ins y voces. Opciones: (a) reemplazar un slot existente, (b) liberar assets (por ejemplo películas "HowToPlay" duplicadas en tres idiomas), (c) una MROM8 extra en un build propio de flycast (no corre en hardware real) |

Ruta recomendada: **primero un reemplazo de slot** (por ejemplo, un personaje
PS2 en lugar de uno AW con el mismo ID de archivo). Así no se toca el roster
ni el espacio y se aíslan los problemas de formato y de opcodes.

## 5. Plan de trabajo

### Fase 0: insumo (≈1 sesión)
- [x] Reemplazar la ISO truncada del repo por la completa y anotar su MD5.
- [ ] Buscar el hash redump de SLPS-25660 y compararlo. Si no coincide,
      tratar el ELF como "posiblemente parcheado" y conseguir un redump para
      el trabajo de código.
- [x] Extraer a `ps2_extracted/` y añadirla a `.gitignore`.

### Fase 1: formato (herramientas, sin tocar el juego) (2–3 sesiones)
- [x] `scripts/ps2/compare_ps2_uni.py`: censo de identidad, tiles,
      descriptores, animaciones y opcodes.
- [ ] Soporte PS2 en `pal_uni_parser.py`: cabecera de 18 entradas, Sec22
      lineal y Sec11 por runs. Criterio: el visor renderiza los sprites
      PS2 de Ash **pixel-idénticos** a los de AW.
- [ ] Cerrar el 25 % de descriptores Sec11 que no cuadran. Método: renderizar
      AW y PS2 y comparar imágenes. Como Sec22 es la misma, cualquier
      diferencia es un bug de parser en uno de los dos lados.
- [ ] Diff estructural de Sec3/5/17/18 entre AW y `PLA`: confirmar que son
      offsets desplazados por las 39 animaciones nuevas.
- [ ] Identificar qué son las 39 animaciones comunes nuevas (¿modo
      desafío/misión?, ¿poses de galería?).
- [ ] Averiguar cuándo usa el juego `PL` y cuándo `PLA`: buscar las rutas
      `PLA` en el ELF y su xref.

### Fase 2: ELF PS2 en Ghidra como apoyo a la decomp (continuo)
- [ ] Importar `SLPS_256.60` (MIPS:LE:32:R5900, base 0x100000) en el
      proyecto Ghidra como programa aparte (`kofxi_ps2`). Aplicar las
      firmas de la SDK Sony 3.1 (`PsIIlib*3100`) para quitar ruido de
      librerías.
- [x] Emparejar funciones (cadenas + call graph): 260 pares en
      `docs/decomp/kofxi/ps2_pairs.json`. Ver
      `docs/research/2026-09-28-handoff-ps2.md`.
- [ ] Prioridad: el intérprete Sec4 (terminador `0xA05C`, dispatch de
      `A0xx`), el lector de Sec10/hitboxes y el loader UNI (tabla de
      secciones). Para cada par, la nota del `re-analyst` cita la versión
      MIPS como segunda fuente.
- [ ] Leer en el intérprete PS2 los handlers de los 14 `A0xx` de §2.4 y
      separar opcodes reales de operandos.

### Fase 3: prueba de concepto de port (2–4 sesiones)
- [ ] Conversor `ps2uni2aw`: `PLA`/`PLA2` → UNI AW (22 entradas; Sec22 en
      Morton; Sec11 recodificada; Sec13–16 copiadas de un personaje donante).
- [ ] **Control:** convertir `PLA/0000.UNI` (Ash) y comparar contra el Ash
      AW original, sin contar Sec13–16 ni las 39 animaciones extra. Tiene
      que dar idéntico o con diferencias explicadas. Luego meterlo en la ROM
      y ver que Ash juega igual (probe scriptado con `pad.py`, savestate
      aislado).
- [ ] Reemplazar un slot AW por un personaje PS2 cuyos scripts **no** usen
      los opcodes nuevos (si alguno cumple) y probarlo en flycast: idle,
      normales, especiales, super, KO.
- [ ] Documentar qué se rompe: SOSB, efectos, voces, cut-ins, retratos.

### Fase 4: port completo (abierto; depende de la Fase 3)
- [ ] Implementar los opcodes que falten en el SH-4 (sale de la Fase 2).
- [ ] Ampliar el roster en el ejecutable (tablas de IDs, selector, equipos).
- [ ] Resolver el espacio en ROM (§4) y reempaquetar con `make pack`.
- [ ] Assets secundarios: retratos, win quotes, cut-ins y audio.

## 6. Riesgos y preguntas abiertas

- **SOSB/SOSP** es la incógnita principal: si el motor AW depende de ellas
  para dibujar al personaje, hay que generarlas y todavía no conocemos su
  semántica.
- Los personajes PS2 pueden depender de **sistemas del motor PS2** que no
  existen en AW (opcodes nuevos, `SKILL.DAT`, modos de juego).
- El ELF de este rip puede tener parches de la scene: no usarlo como
  referencia exacta de código hasta validarlo (§0).
- Límite de hardware: más ROM solo funciona en emulador.

## 7. Reproducir

```bash
7z x -ops2_extracted "<ISO completa>" -x'!NF'
python scripts/ps2/compare_ps2_uni.py
```
