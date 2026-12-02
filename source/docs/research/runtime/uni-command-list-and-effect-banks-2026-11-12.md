# UNI — sección 1, lista global de comandos y el último archivo (12-nov-2026)

**Alcance.** Dos preguntas que quedaron abiertas al cerrar el estudio de
tablas de comandos: (1) ¿cómo se lleva el `.UNI` con el intérprete de
inputs?, y (2) ¿qué es el último `.UNI` del corpus (`0089_0031.UNI`)?
**Resultado principal:** la tabla de comandos es la **sección 1** de cada
`.UNI` de personaje, y los patrones de comando que referencia viven en un
archivo global, **`cmndlist.cib`** (117 patrones), cargado al arrancar. El
último `.UNI` no es un personaje ni un archivo de configuración: es un
**banco de efectos visuales** (secciones 10/11/12/22, sin scripts ni
comandos). Nada de esto cierra R01.

## 1. Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `d0a2b29` |
| Corpus | `fs_extracted/*.UNI` (43 archivos), `fs_extracted/0451_cmndlist.cib` |
| Manifiesto | `fs_extracted/_manifest.txt` (índice, nombre original, offset, tamaño) |
| Captura RAM | `/tmp/opencode/action-select/roster-0/capture-300-mid.ram` (16 MiB, base `0x8C000000`) |
| Script | `scripts/decode_command_tables.py` (`--uni` estático, `--ram` runtime) |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `24433a32…5d9917` |

## 2. La sección 1 del UNI es la tabla de comandos

El bloque de comandos que usa `0x8C0BCE5C` en RAM es una **copia de la
sección 1** del `.UNI` del personaje. La estructura es la misma en los 40
personajes:

```text
sección 1 = block
  u16 offsets[5]        ; offsets de las listas 0..3 y de los metadatos
  lista n = block + offsets[n]   ; indices u16 LE (indice en el byte alto), fin 0xFFFF
  metadatos = block + offsets[4]
      u16 count, despues count registros de 22 bytes (11 u16 LE)
      campo 0 = actionID
```

Comprobación byte a byte: para Tizoc, la sección 1 del `.UNI` y el bloque
`0x8CD62D40` de la captura RAM tienen la misma cabecera (`0a 00 38 00 3e 00
42 00 44 00`), las mismas listas y los mismos 26 registros. Para Ash pasa lo
mismo con `0x8CB934C0`. El script lo verifica con `--uni` y `--ram`.

Consecuencia: el censo de comandos se puede hacer **estático** sobre los 40
`.UNI`, sin cargar partidas. El censo completo (207 en 20 personajes, 210 en
20, etc.) está en
[`r01-command-tables-207-210-2026-11-12.md`](r01-command-tables-207-210-2026-11-12.md).

## 3. La lista global de comandos: `cmndlist.cib`

El campo `f1` del registro de 22 bytes (el que `0x8C07D114` escribe en
`out+4`) no es el comando completo: es un **id de patrón** que se resuelve
contra una tabla global.

### 3.1 Dónde está y cómo se carga

| Dato | Valor |
|---|---|
| Archivo | `fs_extracted/0451_cmndlist.cib` (índice 0x451, 3260 bytes) |
| Nombre original | `cmndlist.cib` (`_manifest.txt`) |
| Carga en RAM | `0x8CF6C620` (idéntico al archivo; verificado en la captura) |
| Puntero global | `0x8C35BD54` (getter `0x8C0BC664`) |
| Inicialización | `0x8C0BEB26` inicializa `0x8C35BD54`, `0x8C12C06C/70/74` y `0x8C35BD58` |

### 3.2 Formato

```text
u16 count = 117
u16 offsets[count]        ; offsets a las entradas (primera 0x00EC, ultima 0x0C8A)
entrada i = u16 grupos
            + grupos * 3 u16: (codigo, separador, operando)
```

- `separador` es `0x00FF` en 449 grupos y `0xFF00` en 16.
- Códigos más frecuentes: `0x0B` (204), `0x08` (67), `0x14` (43), `0x12`
  (39), `0x06` (30), `0x0D` (29), `0x09` (22), más casos raros
  (`0x0512`, `0x0792`, `0x4008`, `0x400B`, `0x8B`).
- Operandos típicos: `0x80/0x40/0x20/0x10/0x08/0x04/0x02/0x01` (máscaras de
  dirección/botón) y `0x100/0x200/0x400/0x800` (máscaras de 16 bits).

### 3.3 Cómo lo consume el intérprete

El emparejador `0x8C07DF88` lee del registro `out+4` (`f1`) y `out+10`
(dirección), suma 221 al primero y llama a `0x8C07E170(actor, f1+221,
dirección)`. Esa función:

```text
CIB = 0x8C0BC664()                 ; 0x8CF6C620
if (u16[CIB] <= (u8)(f1+221)) return 0
entry = CIB + u16[CIB + 2 + ((u8)(f1+221))*2]
```

El índice efectivo es `(f1 + 221) & 0xFF`, válido para los comandos
especiales (`f1` entre 35 y 151). Los normales (`f1 = 4/5/8`) no encajan en
ese rango, así que este emparejador no los resuelve (los trata otro de los
12). Ejemplos:

| Acción | `f1` | Índice CIB | Entrada |
|---|---:|---:|---|
| Ash 195 (onda A→B→C→D) | `0x49` | 38 | 3 grupos con máscaras `0x400/0x200/0x100` |
| Ash 206/207/208 (`QCFx2+P/K/E`) | `0x54` | 49 | 4 grupos con máscaras `0x200/0x100/0x400` |
| Ash 190/191 (`QCF+P`) | `0x3C` | 25 | 2 grupos (`0x08`, `0x0512`) |
| Tizoc 211 | `0x27` | 4 | 3 grupos (`0x08`, `0x0B`, `0x0B`) |
| Tizoc 209 | `0x3A` | 23 | 10 grupos (secuencia larga) |
| Tizoc 190/191 | `0x96` | 115 | 3 grupos (`0x08`, `0x12`, `0x12`) |

### 3.4 Uso real: 49 de las 117 entradas

El censo estático de los 40 personajes referencia **49 entradas** del CIB.
Las más usadas son plantillas genéricas compartidas por medio roster:

| CIB | Grupos | Acciones que la usan | Patrón |
|---|---:|---:|---|
| 4 | 3 | 148 | `08/4, 0B/64, 0B/2` |
| 3 | 3 | 147 | `08/8, 0B/128, 0B/2` |
| 19 | 6 | 93 | `08/8, 0B/128, 0B/2, 18/8, 18/128, 0B/2` |
| 5 | 3 | 84 | `08/128, 0B/2, 09/8` |
| 115 | 3 | 57 | `08/128, 18/64, 18/8` |
| 96 | 5 | 36 | `0D/4, 14/2, 14/8, 18/128, 0B/2` |
| 12 | 6 | 34 | `08/8, 0B/128, 0B/2, 0B/64, 0B/4, 18/8` |
| 10 | 5 | 32 | `08/4, 0B/64, 0B/2, 0B/128, 0B/8` |
| 9 | 5 | 31 | `08/8, 0B/128, 0B/2, 0B/64, 0B/4` |
| 97 | 5 | 22 | `0D/8, 14/2, 14/4, 0B/64, 0B/2` |
| 6 | 3 | 21 | `08/64, 0B/2, 18/4` |
| 13 | 6 | 18 | `08/8, 18/4, 0B/64, 0B/2, 0B/128, 0B/8` |
| 23 | 10 | 17 | dos bloques `08/4, 0B/64, 0B/2, 0B/128, 0B/8` |

Casos reconocibles por runtime o por `ACTION_LABELS`:

- **CIB[19]** es la plantilla de los `QCFx2 + botón`: la usan Ash
  193/194/196/206/207/208 y **Tizoc 203/204**, que en runtime salieron con
  `QCFx2+K`; sus dos bloques de motion encajan con dos cuartos de círculo.
- **CIB[25]** la usan Ash 190/191 (`QCF+P`), Kim 186, Ralf 186/187, Shion
  209/210 y Silber 190/191: un patrón corto de dirección + `0x0512`.
- **CIB[38]** sólo la usa Ash 195 (la onda A→B→C→D): sus tres grupos usan
  máscaras `0x400/0x200/0x100` y no bits sueltos, lo que encaja con una
  secuencia de botones.
- **CIB[4]** la usan 148 acciones de casi todo el roster (incluido Tizoc
  211): es la plantilla genérica de "dirección + botón".
- **CIB[0]/[2]** (cuatro grupos `0x06`) las usan Gato, Kim, Terry, Clark,
  Duck King, Magaki y Ramon: patrón de doble toque/repetición.

El volcado completo, con la lista de acciones por entrada, se reproduce con:

```bash
python3 scripts/decode_command_tables.py --uni fs_extracted/0004_0000.UNI \
  --cib fs_extracted/0451_cmndlist.cib
```

### 3.5 Lectura de los códigos (hipótesis)

Los operandos son **máscaras** (bits de dirección/botón o máscaras de 16
bits cuando el separador es `0xFF00`). Por frecuencia y posición:

| Código | Interpretación propuesta | Evidencia |
|---|---|---|
| `0x08` | dirección | operandos 1/2/4/8/32/49/64/70/128/168 |
| `0x0B` | botón | operandos 0/2/4/8/64/128 |
| `0x12` | espera/ventana | operandos 4/8/64/128/194 |
| `0x14` | motion/espera corta | operandos 2/4/8 |
| `0x18` | liberar/neutral | operandos 2/4/8/64/70/128 |
| `0x09` | carga | operandos 8/194/0 |
| `0x06` | doble toque/hold | operandos 0/1/2/4/8/32/128 |
| `0x0D` | inicio de motion | operandos 4/8/128 |
| `0x0C` | fin | operando 0 |
| `0x0512`, `0x0792`, `0x1938`, `0x4008`, `0x400B` | códigos con bits altos de bandera | low bits 0x12/0x08/0x0B |

**No está cerrado**: falta el `switch` del consumidor (`0x8C07E170` y sus
callees) para confirmar cada opcode. Lo demostrado es el enlace `f1` → CIB y
la estructura; la semántica exacta de los códigos queda como hipótesis
respaldada por los operandos y por los casos reconocidos.

El **botón concreto no está en la entrada CIB**: lo pone el campo `f5` del
registro Sec1 (`0x01=A`, `0x02=B`, `0x04=C`, `0x08=D`, `0x10=E`,
`0x20=Start`). La CIB define la forma del motion; `f5` elige la variante. Por
eso `CIB[19]` sirve para 203/204 (LK/HK) y para 206/207/208 (P/K/E). Detalle
en
[`uni-animation-reference-chain-2026-11-12.md`](uni-animation-reference-chain-2026-11-12.md).

## 4. El último UNI: `0089_0031.UNI`

### 4.1 Identidad y secciones

| Dato | Valor |
|---|---|
| Archivo | `fs_extracted/0089_0031.UNI` (índice 0x89, 354 946 bytes) |
| Nombre original | `0031.UNI` |
| Secciones | 10 (6624), 11 (43 840), 12 (32), 22 (304 418) |
| Ausentes | 0 (config), 1 (comandos), 2–5 (scripts), 6–9, 13–20 |
| Contenido | 12 animaciones (ids 0,1,3,4,6,7,8,9,10,11,12,13), 114 descriptores de tiles |
| Tamaños de sprite | 36×18 unidades (288×144 px) ×12, 18×18 ×8, 36×14 ×6, 36×6 ×4, … |
| Carga en RAM | sección 10 en `0x8CEFFDBC`, sección 22 en `0x8CF0C6C0` (igual en 4 capturas) |

### 4.2 Qué se ve

Los sprites renderizados (paleta sintética en escala de grises) son **orbes
de energía/explosión con rayos**, no personajes ni fondos:

- `td000` (96×64): orbe con destello horizontal.
- `td003` (240×128): orbe grande con rayos.
- `td005` (288×144): explosión estrellada.

### 4.3 Cómo se usa

El archivo no tiene sección 1 (comandos), ni 0 (config), ni 2–5 (scripts):
no puede ser un personaje jugable ni un archivo de configuración. Es un
**banco de efectos visuales** que el juego carga al arrancar (misma dirección
en todas las partidas), no por personaje. El grupo vecino `0030` tiene el
juego completo de bancos de una entidad no jugable:

| Archivo | Tamaño | Cabecera / contenido |
|---|---:|---|
| `0084_0030.acb` | 12 164 | tabla de offsets de animación (`0x400`, `0x1004`, …) |
| `0085_0030.cvb` | 32 884 | banco de colisión/vectores (402 entradas) |
| `0086_0030.fcb` | 14 | cabecera de banco (`01 00 e0 ab … 08 00 08 00`) |
| `0087_0030.UNI` | 424 034 | 41 animaciones, 402 descriptores (sprites de chispas) |
| `0088_0030_000.txb` | 379 648 | banco de texturas |

`0083_0028.UNI` es distinto: tiene secciones 2/3/4/5 (scripts), 6 animaciones
(ids 38–43) y 97 descriptores de 16×16; es una entidad pequeña con lógica
(proyectil/partícula), tampoco un personaje jugable.

## 5. Qué cambia

- **La tabla de comandos es parte del formato UNI** (sección 1), no sólo un
  bloque de RAM: el censo de los 40 personajes es estático y reproducible.
- **El intérprete de inputs usa una tabla global** (`cmndlist.cib`, 117
  patrones) además de la tabla por personaje: `f1` selecciona el patrón.
  **49 entradas** están referenciadas por el roster; `CIB[19]` es la
  plantilla `QCFx2+botón` (Ash 193/194/196/206/207/208 y Tizoc 203/204),
  `CIB[25]` la de `QCF+P`, y `CIB[38]` la secuencia de botones de Ash 195.
- **El último UNI es un banco de efectos**, no un personaje ni un config.
  El grupo `0030` es una entidad no jugable con animación/colisión/textura, y
  `0028` una entidad pequeña con scripts.

## 6. Límites

- **La semántica de los códigos del CIB no está cerrada:** se conoce el
  enlace y el formato, no el significado exacto de cada opcode.
- **El índice `(f1+221)&0xFF`** se dedujo de `0x8C07DF88`/`0x8C07E170`; no se
  verificó con una traza runtime de la CIB.
- **El render usa una paleta sintética** (el `0031.UNI` no tiene `.PAL`
  propio); sirve para identificar la forma, no el color real.
- **La carga en RAM se midió en cuatro capturas**; no se siguió el cargador
  paso a paso.
- **Sin Mac/Flycast.** No cierra R01.

## 7. Siguiente paso

1. Decodificar el switch de `0x8C07E170`/callees para fijar los opcodes del
   CIB (dirección, botón, espera, carga, máscara).
2. Verificar `(f1+221)&0xFF` con una traza de la CIB en runtime.
3. Identificar el cargador de `0031.UNI`/`0030` (tabla de recursos) y el
   efecto concreto que usa cada animación.
4. Cerrar el censo de comandos con la sección 1 (ya estático) y enlazarlo con
   los `ACTION_LABELS` de cada personaje.

## 8. Evidencia

- Script: `scripts/decode_command_tables.py` (`--uni` y `--ram`).
- Censo estático: `/tmp/opencode/action-select/command-tables-static.json`.
- CIB: `fs_extracted/0451_cmndlist.cib`; RAM `0x8CF6C620`; getter
  `0x8C0BC664`; init `0x8C0BEB26`; consumidor `0x8C07DF88 → 0x8C07E170`.
- Último UNI: `fs_extracted/0089_0031.UNI`; sprites en
  `/tmp/opencode/uni31/td*.png`; carga `0x8CEFFDBC`/`0x8CF0C6C0`.
- Grupo 0030: `fs_extracted/0084_0030.acb`, `0085_0030.cvb`,
  `0086_0030.fcb`, `0087_0030.UNI`, `0088_0030_000.txb`.
- Manifiesto: `fs_extracted/_manifest.txt`.
- Tablas de comandos y cadena 195→207→208→209:
  [`r01-command-tables-207-210-2026-11-12.md`](r01-command-tables-207-210-2026-11-12.md).
