# KOF XI Atomiswave — Reverse Engineering Notes

## Convenciones

- **SH-4 addr**: dirección absoluta de memoria en CPU SH-4 (big context: `0x8Cxxxxxx`)
- **File offset**: posición dentro de `ax3201p01.fmem1.dec` (programa decriptado)
- **Fórmula de conversión**: `SH4_addr = file_offset + 0x8C00FF00` / `file_offset = SH4_addr - 0x8C00FF00`
- Instrucciones SH-4: 16-bit, little-endian
- El programa se carga desde offset 0 en el .dec, pero la ejecución empieza en `game_pc = 0x8C010000` (file 0x00FF00 en adelante? — verificar)

---

## Arquitectura del Character Select (4 capas)

El sistema de personajes PS (hidden characters) tiene **4 capas** de control. Para que los personajes aparezcan, **todas** deben permitirlo. Actualmente las capas 1-3 están parcheadas, pero la capa 0 (la más fundamental) bloquea todo.

### Capa 0: Roster Count (ROOT CAUSE — sin parche aún)

**Problema**: La función que procesa el roster de personajes lee un COUNT del dato en RAM. Si el cursor del jugador es ≥ count, la función sale temprano y **nunca genera un slot_index ≥ 35**. Esto impide que la capa 1 (gate) sea alcanzada.

| Concepto | SH4 Addr | File Offset | Notas |
|----------|----------|-------------|-------|
| Función roster processor | `0x8C07D114` | `0x06D214` | Lee count, itera entradas |
| Lectura del count | `0x8C07D13A` | `0x06D23A` | `mov.w @R0,R0` — lee primer word del roster data |
| Comparación count vs cursor | `0x8C07D144` | `0x06D244` | `cmp/gt R3, R0` donde R3=count, R0=cursor |
| Branch si cursor ≥ count | `0x8C07D146` | `0x06D246` | `bf → 0x06D572` (sale) |
| Stride de entrada | — | — | 22 bytes (11 × u16) por entrada de roster |
| Output: slot_index | — | — | Se guarda en output_struct[4], luego usado como R5 para la función 0x07114C |

**⚠️ ASUNCIÓN**: El count vale 35 (solo personajes base). Si valiera más, los PS characters ya serían accesibles. **Verificar en emulador**: poner un breakpoint en `0x8C07D13A` y ver el valor de R0 después de la instrucción.

**⚠️ ASUNCIÓN**: El slot_index para personajes PS es ≥ 35. **Verificar**: poner breakpoint en la llamada a `0x8C07114C` (dentro de 0x070F90) y ver qué valor tiene R5.

#### Función 0x06D214 — Detalle

```
0x06D214: prólogo (push registers)
...
0x06D23A: mov.w @R0, R0      ← Lee COUNT del roster data
...
0x06D244: cmp/gt R3, R0      ← R3=count, R0=cursor
0x06D246: bf → 0x06D572      ← Si cursor ≥ count, EXIT EARLY
...
(si cursor < count:)
0x06D2xx: calcula offset = cursor × 22
0x06D2xx: lee entry data (11 words)
0x06D2xx: extrae char_id del byte bajo de entry[1]
0x06D2xx: guarda en output_struct[4] ← esto es el slot_index
...
0x06D572: epílogo (return)
```

**⚠️ ASUNCIÓN**: El offset de cada entrada es `cursor × 22` (stride 22). **Verificar**: observar el cálculo de offset después del check de count.

**⚠️ ASUNCIÓN**: El slot_index viene del byte bajo de `entry[1]` (segundo word de la entrada). **Verificar**: observar qué se escribe en output_struct[4].

---

### Capa 1: Gate (Time-Release Visibility) — PARCHEADA

| Concepto | SH4 Addr | File Offset | Valor Original | Valor Parcheado |
|----------|----------|-------------|----------------|-----------------|
| Función gate | `0x8C07114C` | `0x07114C` | — | — |
| Instrucción parcheada | `0x8C07119C` | `0x07119C` | `0x6001` (`mov.w @R0,R0`) | `0xE005` (`mov #5,R0`) |

**Qué hace**: La función 0x07114C recibe un slot_index en R5. Si slot_index < 35, toma el path de personajes normales (llama a `0x07121C` directamente). Si slot_index ≥ 35, entra al path PS: lee datos de unlock de una estructura en RAM, compara contra un contador de "personajes desbloqueados por tiempo". El parche fuerza el count a 5 para que todos los PS characters pasen.

**⚠️ ASUNCIÓN**: El threshold entre normal y PS es 35 (`mov #35, Rn` o similar). **Verificar**: en `0x8C07114C`, buscar la comparación de slot_index. La instrucción debería ser algo como `cmp/gt R_35, R_slotindex` seguido de un branch.

**Estado**: Parche aplicado pero INÚTIL sin la capa 0, porque slot_index nunca llega a ser ≥ 35.

---

### Capa 2: Validación de Selección PS — PARCHEADA

| Concepto | SH4 Addr | File Offset | Valores Original | Valores Parcheados |
|----------|----------|-------------|------------------|--------------------|
| Función validación | `0x8C06C954` | `0x06C954` | `4F22, 7FF0, 1F43` | `E001, 000B, 0009` |

**Qué hace**: Cuando el jugador intenta seleccionar un personaje PS, esta función valida si está permitido. El parche reemplaza el prólogo con `mov #1, R0; rts; nop` (siempre retorna 1 = válido).

---

### Capa 3: Disponibilidad de Personajes PS — PARCHEADA

| Concepto | SH4 Addr | File Offset | Valores Original | Valores Parcheados |
|----------|----------|-------------|------------------|--------------------|
| Función disponibilidad | `0x8C06EF94` | `0x06EF94` | `4F22, 7FEC, 63F3` | `E0FF, 000B, 0009` |

**Qué hace**: Retorna un byte de disponibilidad para un personaje PS. El parche reemplaza el prólogo con `mov #0xFF, R0; rts; nop` (siempre retorna 0xFF = disponible).

---

## Cadena de Llamadas del Character Select

```
0x0D8232 (SH4: 0x8C0D8132)
  │
  ├─ Llama 0x07114C(slot_index=0)  ← directamente, personaje normal
  │
  └─ Llama 0x070F90(...)            ← función principal de charselect builder
       │
       ├─ Llama 0x07121C() × 10     ← directamente, personajes normales
       │
       ├─ Llama 0x06D214(cursor)    ← obtiene datos del roster (CAPA 0)
       │     │
       │     └─ Llama 0x0ACF94()    ← obtiene puntero a roster data
       │           │
       │           └─ 0x0ACF5C()    ← sub-función de lookup
       │
       └─ Llama 0x07114C(slot_index) ← 1 vez (CAPA 1)
             │
             ├─ Si slot_index < 35: llama 0x07121C() (normal)
             └─ Si slot_index ≥ 35: PS path
                   │
                   ├─ Lee unlock data de RAM
                   ├─ Llama 0x0712F8()  ← bitmask to index
                   └─ Llama 0x07121C()  ← dibuja personaje
```

**⚠️ ASUNCIÓN**: La función 0x070F90 llama a 0x07121C exactamente 10 veces para personajes normales, y luego llama a 0x07114C exactamente 1 vez. **Verificar**: poner breakpoint en las llamadas `bsr` dentro de 0x070F90.

**⚠️ ASUNCIÓN**: El segundo caller (0x07160C) llama a 0x07114C con R5=4 (hardcoded), que es < 35, por lo que siempre toma el path normal. **Verificar**: breakpoint en `0x8C07160C`, inspeccionar R5.

---

## Sistema Time-Release

### Función de Inicialización: `0x0AC290`

| Concepto | SH4 Addr | File Offset | Notas |
|----------|----------|-------------|-------|
| Función init | `0x8C0AC190` | `0x0AC290` | Inicializa datos de time-release |
| Status check | `0x8C0A9D9C` | `0x09EE9C` | Retorna byte — 0xFF si NVRAM es válida |
| ROM config data (src) | `0x8C111A70` | `0x101B70` | Datos estáticos de config time-release en ROM |
| Init data populator | `0x8C0AA340` | `0x0AA440` (⚠️) | `func(buf, 0x8C35A398, 0x8C35BD54)` — llena RAM tables |
| Time-release status flag | `0x8C35A398` | — (RAM) | Se establece a -1 (0xFFFFFFFF) cuando fully released |
| Unlock data pointer | `0x8C35BD54` | — (RAM) | Puntero a unlock data structure |

**⚠️ ASUNCIÓN sobre file offset de 0x8C0AA340**: `0x8C0AA340 - 0x8C00FF00 = 0x0AA440`. **Verificar**: que haya código válido en ese offset.

#### Flujo de 0x0AC290

```
1. Llama 0x8C0A9D9C(0, 0) → R0
2. Si R0 == 0xFF:
   a. Copia datos desde ROM 0x8C111A70 a un buffer
   b. Llama 0x8C0AA340(buffer, 0x8C35A398, 0x8C35BD54)
   c. Continúa inicialización
3. Si R0 != 0xFF:
   a. SALTA la inicialización (bf → 0x0AC2C2)
   b. Los datos de time-release NO se populan
```

**⚠️ ASUNCIÓN CRÍTICA**: Si la NVRAM no es válida (nueva/formateada), `0x8C0A9D9C` retorna != 0xFF, y la inicialización de time-release NO ocurre. Esto podría significar que el roster count queda en su valor por defecto (posiblemente 35). **Verificar en emulador**:
1. Poner breakpoint en `0x8C0AC290`
2. Step into hasta la llamada a `0x8C0A9D9C`
3. Observar R0 al retorno
4. Si R0 != 0xFF, la inicialización SE SALTA

**⚠️ ASUNCIÓN**: Si la inicialización sí ocurre, el countdown de time-release incrementa con el tiempo, y eventualmente el roster count se incrementaría. **Verificar**: observar valor en `0x8C35A398` (si es -1, time-release completado).

---

### Datos del Roster en RAM

| Concepto | SH4 Addr | File Offset | Notas |
|----------|----------|-------------|-------|
| Cursor→byte_index mapping | `0x8C35B058` | — (RAM) | Tabla de mapeo cursor→char_group |
| Data pointer array | `0x8C35B1F8` | — (RAM) | Punteros a datos de personajes, indexados por char_group × 0x98 |
| Alt data pointer array | `0x8C35B21C` | — (RAM) | Similar a 0x8C35B1F8, uso alternativo |

#### Función 0x0ACF94 (Get Roster Data)

```
Entrada: cursor position (en algún registro)
1. Llama 0x0ACF5C(cursor)
   a. Lee byte_index = 0x8C35B058[cursor]
   b. Calcula offset = byte_index × 0x98
   c. Lee pointer = *(0x8C35B1F8 + offset)  — o algo similar
   d. Si pointer == NULL → retorna NULL
   e. Retorna pointer
2. Si retorno de 0x0ACF5C == NULL → retorna NULL
3. Lee section_offset = pointer[section * 2]  (section = 4 para charselect roster)
4. Retorna pointer + section_offset
```

**⚠️ ASUNCIÓN**: La section para character select roster es 4. **Verificar**: observar el valor del parámetro "section" al llamar 0x0ACF94.

**⚠️ ASUNCIÓN**: `byte_index × 0x98` es el stride. **Verificar**: observar el cálculo en `0x8C0ACE5C`.

**Verificación directa del roster data**:
1. Poner breakpoint en `0x8C07D13A` (la instrucción `mov.w @R0, R0` que lee count)
2. ANTES de que se ejecute, R0 contiene el puntero al roster data
3. DESPUÉS, R0 contiene el COUNT
4. Examinar la memoria en el puntero para ver la estructura completa

---

## Direcciones RAM Clave para Verificación

### Tabla de Verificación Rápida

| Dirección RAM | Tipo | Descripción | Verificar |
|---------------|------|-------------|-----------|
| `0x8C35A398` | u32 | Time-release status flag | ¿Es -1 (fully released) o algo más? |
| `0x8C35BD54` | ptr | Puntero a unlock data | ¿Es NULL o apunta a datos válidos? |
| `0x8C35B058` | byte[] | Tabla cursor→byte_index | Leer primeros ~50 bytes, ver mapeo |
| `0x8C35B1F8` | ptr[] | Array de punteros a datos de personajes | ¿Cuántas entries no-NULL hay? |
| `0x8C35B21C` | ptr[] | Alt puntero array | Similar a 0x8C35B1F8 |
| `0x8C21408C` | struct | Base de player struct | Stride = 0x022E |

### Player Struct

| Concepto | SH4 Addr | Notas |
|----------|----------|-------|
| Player 1 base | `0x8C21408C` | — |
| Player 2 base | `0x8C2142BA` | base + 0x022E |
| Player struct stride | `0x022E` | — |

---

## Datos Estáticos en ROM (File Offsets)

### PS Character Definitions

| Offset | SH4 Addr | Notas |
|--------|----------|-------|
| `0x101074` | `0x8C110F74` | Data table: bitmask values [0x0100, 0x0200, ...] + char indices [1, 9, 8, 10, 2, 6] |
| `0x11A660` | `0x8C11A560` (⚠️) | PS char definitions: patrón de triplets (bitmask, count, 0x00FF) |
| `0x101B70` | `0x8C111A70` | Time-release ROM config data (source for init copy) |

**⚠️ ASUNCIÓN sobre 0x11A660**: `0x11A660 + 0x8C00FF00 = 0x8C11A560`. **Verificar**: que el patrón de triplets exista en esa dirección RAM.

### Debug Player Select Flags

| Personaje | Record Offset (file) | Bitmask | Notas |
|-----------|---------------------|---------|-------|
| GAI       | `0x1171D8`          | `0x01`  | — |
| HAYATE    | `0x1171E8`          | `0x02`  | — |
| ADELHIDE  | `0x1171F8`          | `0x04`  | — |
| SILBER    | `0x117208`          | `0x08`  | — |
| JAZU      | `0x117218`          | `0x10`  | — |
| SHION     | `0x117228`          | `0x20`  | — |
| MAGAKI    | `0x117238`          | `0x40`  | — |
| SAME      | `0x117248`          | `0x80`  | — |

Son 8 personajes PS (columna "SAME" es un nombre placeholder — posiblemente un boss como Saiki, o un personaje MIA). Pero en el gate patch usamos `mov #5, R0` (5 PS characters). **El número real de PS characters podría ser 7 u 8.**

**⚠️ ASUNCIÓN**: Hay entre 5 y 8 personajes PS. El total sería 35 + N donde N ∈ {5, 6, 7, 8}. **Verificar**: examinar cuántos entries tienen las tablas en 0x101074 y 0x11A660.

---

## Posibles Soluciones (No Implementadas)

### Opción A: Parchar la lectura del roster count

En `0x06D23A` (SH4 `0x8C07D13A`), reemplazar `mov.w @R0, R0` con `mov #N, R0` donde N = total de personajes (35 + PS count).

- ✅ Simple, una instrucción
- ❌ Requiere saber el conteo exacto
- ❌ Podría romper si la tabla de entradas no tiene las entradas PS

### Opción B: Parchar el branch de inicialización time-release

En `0x0AC2A2` (SH4 `0x8C0AC1A2`), NOP el `bf` que salta la inicialización para que siempre copie los datos ROM e inicialice.

- ✅ Deja que el sistema time-release se inicialice siempre
- ❌ Podría no ser suficiente si el countdown necesita tiempo para completarse
- ❓ Si funciona, ¿auto-unlockea con el tiempo o necesita más parches?

### Opción C: Forzar NVRAM check a retornar 0xFF

Parchar `0x8C0A9D9C` para que siempre retorne `mov #-1, R0; rts; nop` (0xFF byte).

- ✅ Asegura que la init siempre corra
- ❌ Podría afectar otros sistemas que dependen de este check (guardado, settings)

### Opción D: Forzar el status flag directamente

Escribir -1 (0xFFFFFFFF) en `0x8C35A398` al startup.

- ✅ Marca time-release como completado
- ❌ Requiere hook de código al startup (no trivial como un patch estático)
- ❌ Si las tablas no se poblaron porque init no corrió, el flag solo no basta

### Opción E: Modificar datos ROM de time-release config

Editar los datos en `0x101B70` para que el countdown empiece ya completado.

- ✅ No requiere parche de código
- ❌ Requiere entender la estructura exacta de esos datos

---

## Procedimiento de Verificación con Emulador

### Paso 1: ¿Se inicializa el time-release?

1. Cargar ROM con patches actuales (gate + validación + disponibilidad)
2. Breakpoint en `0x8C0AC290` (función init time-release)
3. Observar si se ejecuta
4. Si se ejecuta: step into, observar la llamada a `0x8C0A9D9C`
5. Verificar R0 al retorno de `0x8C0A9D9C`:
   - Si R0 = 0xFF → init procede (la init SÍ corre)
   - Si R0 ≠ 0xFF → init se salta (esta es probablemente la causa raíz)

### Paso 2: ¿Qué dice el time-release status?

1. Una vez que el juego esté en character select
2. Leer `0x8C35A398`:
   - Si = 0xFFFFFFFF → time-release completado
   - Si = otro valor → time-release NO completado (o no inicializado)

### Paso 3: ¿El roster data existe en RAM?

1. Breakpoint en `0x8C07D13A` (lectura de count)
2. Antes de ejecutar: R0 = puntero al roster data
3. Anotar la dirección del puntero
4. Examinar memoria en esa dirección:
   - Primeros 2 bytes = count (¿35? ¿42? ¿0?)
   - Después: entries de 22 bytes cada una
5. Si count = 35 → confirma que el time-release no incrementó el roster
6. Si count = 0 → la tabla no se inicializó

### Paso 4: ¿El unlock data está poblado?

1. Leer `0x8C35BD54`:
   - Si = 0x00000000 → unlock data no fue inicializado
   - Si ≠ 0 → apunta a la estructura de unlock
2. Si apunta a datos: examinar la estructura (formato desconocido, pero debería tener entries para cada PS character)

### Paso 5: ¿Qué hay en las tablas de mapping?

1. Leer 64 bytes desde `0x8C35B058` (tabla cursor→byte_index)
   - Debería mostrar el mapping de posiciones de cursor a índices de personajes
   - ¿Hay entries más allá de posición 34?
2. Leer 256 bytes desde `0x8C35B1F8` (array de punteros)
   - Cada puntero debería apuntar a los datos de un grupo de personajes
   - ¿Cuántos punteros no-NULL hay?

### Paso 6: ¿La función 0x07114C recibe slot_index ≥ 35?

1. Breakpoint en `0x8C07114C`
2. Cada vez que se hite: anotar R5 (slot_index)
3. Si R5 es siempre < 35 → confirma que la capa 0 bloquea
4. Si R5 llega a ≥ 35 → la capa 0 no es el problema (¡algo más está mal!)

---

## Resumen de Asunciones Clave (Quick Checklist)

| # | Asunción | Cómo verificar | Criticidad |
|---|----------|----------------|------------|
| 1 | El count del roster es 35 | BP en `0x8C07D13A`, ver R0 post-ejecución | 🔴 ALTA |
| 2 | slot_index para PS chars es ≥ 35 | BP en `0x8C07114C`, ver R5 | 🔴 ALTA |
| 3 | La init de time-release se salta | BP en `0x8C0AC290`, trazar flujo | 🔴 ALTA |
| 4 | 0x8C0A9D9C retorna ≠ 0xFF con NVRAM nueva | BP en call, ver R0 | 🟡 MEDIA |
| 5 | Stride de roster entry es 22 bytes | BP en `0x8C07D1xx`, ver cálculos | 🟡 MEDIA |
| 6 | Section para charselect es 4 | BP en `0x8C0BCE94`, ver parámetro | 🟡 MEDIA |
| 7 | byte_index × 0x98 como stride en 0x0ACF5C | BP en `0x8C0BCE5C`, ver cálculos | 🟡 MEDIA |
| 8 | 0x8C35A398 = -1 significa fully released | Leer RAM en charselect | 🟡 MEDIA |
| 9 | Hay entre 5 y 8 personajes PS | Contar entries en tablas ROM | 🟢 BAJA |
| 10 | 0x070F90 llama 0x07121C ×10 y 0x07114C ×1 | BP en calls dentro de 0x070F90 | 🟢 BAJA |
| 11 | El segundo caller (0x07160C) usa R5=4 | BP en `0x8C07160C` | 🟢 BAJA |

---

## Errores Anteriores Corregidos

### Error 1: Patches en código de input (joystick roto)
Los primeros 16 patches (bt→nop en 2 clusters) estaban en código de **procesamiento de input**, no de disponibilidad de personajes. Rompían el joystick. Se revirtieron automáticamente con auto-revert en exe_editor.py.

### Error 2: Función incorrecta disassembled
El literal `0x8C0BCE94` corresponde a file offset `0x0ACF94`, NO `0x0AC994`. Diferencia de ~0x600 bytes. Siempre verificar la aritmética de conversión.

### Error 3: `mov #35` ≠ roster count
Las instrucciones `mov #35` encontradas en `0x06D342-0x06D372` son **byte offsets** dentro de un output struct (campo en offset 35), NO comparaciones contra el roster count.
