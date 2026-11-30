# Desensamblado del Ejecutable KOF XI — Análisis con dcdis

## Resumen

Se realizó un desensamblado completo del ejecutable decriptado de KOF XI para Atomiswave
(`ax3201p01.fmem1.dec_original`, 8 MB) utilizando el desensamblador **dcdis 0.4a**
(Dreamcast/SH-4 disassembler por Lars Olsson). El desensamblado generó un archivo de
~169 MB con 4,194,305 líneas de código SH-4.

### Herramienta utilizada

| Campo | Valor |
|-------|-------|
| **Herramienta** | dcdis 0.4a (31-Mar-2004) |
| **Ubicación** | `dcdis-0.4a/` |
| **Tipo** | Desensamblador lineal SH-4 / Dreamcast |
| **Compilación** | Recompilado para macOS desde código fuente C |
| **Comando correcto (archivo completo)** | `./dcdis -b0x8c00ff00 -o<output> <input>` |

La corrida histórica usó por error base `0x8C000000`. Las direcciones de este
documento ya están normalizadas: el offset de archivo `0x100` corresponde a
`0x8C010000`. Para un payload extraído desde `0x100`, la base es
`0x8C010000`.

### Archivos generados

| Archivo | Tamaño | Contenido |
|---------|--------|-----------|
| `full_disasm.asm` | 169 MB | Desensamblado completo del ROM de 8 MB |
| `01_boot_entry.asm` | 19 KB | Boot/entrypoint (0x100-0x400) |
| `02_init_code.asm` | 86 KB | Código de inicialización (0x100-0x1100) |
| `03_menu_descriptors.asm` | 17 KB | Tablas de descriptores de menú (0x04BD00-0x04C000) |
| `04_game_settings_timerelease.asm` | 71 KB | Game Settings + Time Release data (0x0FF500-0x100500) |
| `05_timerelease_debug.asm` | 25 KB | Time Release strings + Debug options (0x0FFFA0-0x100500) |
| `06_system_modules.asm` | 104 KB | Módulos sx_* y Test Menu (0x103800-0x106000) |
| `07_game_settings_handler.asm` | 5.9 KB | Función handler del menú Game Settings |
| `08_full_menu_logic.asm` | 39 KB | Lógica completa del menú (0x04BC00-0x04C700) |
| `09_code_section2.asm` | 1.9 MB | Segunda sección de código (0x105F00-0x122900) |

Todos los archivos están en `rom_samples/ejecutable/disasm/`.

---

## 1. Limitaciones del Desensamblado con dcdis

### 1.1 Desensamblador Lineal vs Recursivo

**dcdis** es un **desensamblador lineal** — procesa cada par de bytes secuencialmente
como si fuera una instrucción SH-4, sin distinguir entre código y datos. Esto tiene
implicaciones importantes:

- **Datos interpretados como instrucciones:** Las strings ASCII, tablas de lookup,
  datos gráficos (tiles/fonts), y constantes numéricas se "desensamblan" como
  instrucciones sin sentido. Por ejemplo, el string "SYSTEM_X_APP" en la cabecera
  se decodifica como `mov.l @(3, R5), R9` (los bytes `5953` = "SY").

- **Literal pools mal interpretados:** SH-4 usa "literal pools" (constantes inline
  después de instrucciones `MOV.L @(disp,PC),Rn`). dcdis intenta decodificar estos
  datos como instrucciones adicionales, produciendo líneas como:
  ```
  H'8c01000c: H'811c  ..  mov.w R0, @(12, R1)   ← En realidad es la constante 0xa05f811c
  ```

- **Sin análisis de flujo de control:** No identifica funciones, no sigue branches,
  y no puede marcar zonas de datos. Todo se trata como código.

### 1.2 Lo que SÍ funciona bien

A pesar de las limitaciones, dcdis es útil para:

- **Código SH-4 real:** Las secciones donde hay código legítimo (0x100-0xF8D00 y
  0x105F00-0x122900) se desensamblan correctamente.
- **Búsqueda de cross-references:** Se puede buscar en el texto por direcciones
  para encontrar qué código referencia qué datos.
- **Identificar literal pools:** Las instrucciones `MOV.L @(addr),Rn` muestran
  entre paréntesis el valor cargado, facilitando el rastreo de punteros.

### 1.3 Herramienta Recomendada para Análisis Serio

Para un análisis completo del ejecutable se recomienda usar **Ghidra** (NSA),
que soporta SH-4 nativamente y ofrece:
- Desensamblado recursivo (sigue flujo de control)
- Decompilación a pseudo-C
- Análisis automático de funciones
- Cross-references bidireccionales
- Renombrado de funciones/variables
- Grafos de llamadas

---

## 2. Mapa de Memoria del Ejecutable

### 2.1 Distribución Confirmada

```
┌──────────────────────────────────────────────────────────────────────┐
│ 0x000000 - 0x0000FF  Cabecera Atomiswave Boot (datos, NO código)    │
│ 0x000100 - 0x0F8CFF  ██████ Código SH-4 principal (~993 KB)        │
│ 0x0F8D00 - 0x0FFD00  ░░░░░░ Strings + datos del sistema (~28 KB)   │
│ 0x0FFD00 - 0x100100  ▓▓▓▓▓▓ Game Settings / Time Release (~1 KB)   │
│ 0x100100 - 0x105F00  ░░░░░░ Strings de debug + test menu (~23 KB)  │
│ 0x105F00 - 0x122900  ██████ Código adicional + tablas (~114 KB)     │
│ 0x122900 - 0x130000  ░░░░░░ Tablas de lookup/datos (~30 KB)        │
│ 0x130000 - 0x7FFFFF  ▒▒▒▒▒▒ Datos repetidos/tablas (~6.8 MB)      │
└──────────────────────────────────────────────────────────────────────┘

Leyenda: ██ = código  ░░ = datos/strings  ▓▓ = datos de menú  ▒▒ = padding/tablas
```

### 2.2 Contenido Posterior a 0x122900

Se verificó que a partir de offset `0x200000` el contenido se repite cada 2MB con
el mismo patrón de bytes (`d940 c840 1941 0841...`). Esto son datos constantes
(probablemente tablas de color/gráficos), no código ejecutable.

**El código activo real ocupa ~1.13 MB** (confirmado por la cabecera: programa 
de 0x122820 bytes = 1,189,920 bytes).

---

## 3. Estructura de Boot Desensamblada

### 3.1 Secuencia de Arranque (0x8C010000)

```asm
; === INICIO DEL PROGRAMA ===
; La CPU SH-4 salta aquí después de que el BIOS copia el EPR flash a RAM

; Paso 1: Escribir 0xFF a la dirección de hardware 0xA05F811C
; (registro del controlador de video/Holly)
H'8c010000:  mov.l @(H'8c01000c), R2     ; R2 = 0xA05F811C (HOLLY register)
H'8c010002:  mov.w @(H'8c01000a), R3     ; R3 = 0x00FF
H'8c010004:  mov.l R3, @R2               ; [0xA05F811C] = 0xFF (init Holly)
H'8c010006:  bra H'8c010010              ; Saltar a init
H'8c010008:  nop                         ; delay slot

; Paso 2: Saltar a configuración del hardware
H'8c010010:  nop
H'8c010012:  bra H'8c010034

; Paso 3: Llamar función de inicialización de hardware (en zona P2 uncached)
H'8c010034:  nop
H'8c010036:  nop
H'8c010038:  mov.l @(H'8c010058), R1     ; R1 = 0x8C0100F0 (init_hardware)
H'8c01003a:  mov.l @(H'8c010054), R3     ; R3 = 0xA0000000 (P2 mask)
H'8c01003c:  or R3, R1                   ; R1 |= 0xA0000000 → acceso uncached
H'8c01003e:  jsr @R1                     ; Llamar init_hardware en P2
H'8c010040:  nop

; Paso 4: Configurar Status Register (modo supervisor, interrupciones)
H'8c010042:  stc SR, R0                  ; Leer Status Register
H'8c010044:  mov.w @(H'8c010050), R2     ; R2 = 0xFF0F (máscara)
H'8c010046:  and R2, R0                  ; Limpiar bits de interrupción
H'8c010048:  or H'f0, R0                 ; Establecer nivel de interrupción
H'8c01004a:  ldc R0, SR                  ; Escribir SR modificado

; Paso 5: Configurar Stack Pointer
H'8c01005c:  mov.l @(H'8c010064), R0     ; R0 = 0xAC00F400 (stack en P2)
H'8c01005e:  mov R0, R15                 ; R15 (SP) = 0xAC00F400

; Paso 6: Llamar segunda función de init (también en P2)
H'8c010068:  mov.l @(H'8c010088), R1     ; R1 = 0x8C0100E4
H'8c01006a:  mov.l @(H'8c010084), R3     ; R3 = 0xA0000000
H'8c01006c:  or R3, R1                   ; P2 uncached
H'8c01006e:  jsr @R1                     ; Llamar init2

; Paso 7: Llamar memset en 0x8C0FC8A0
H'8c010072:  mov.l @(H'8c010090), R3     ; R3 = 0x8C0FC8A0
H'8c010074:  mov.l @(H'8c01008c), R4     ; R4 = 0xAC00FC00 (destino)
H'8c010076:  mov.w @(H'8c010080), R6     ; R6 = 0x0400 (tamaño: 1024 bytes)
H'8c010078:  jsr @R3                     ; Poner a cero 1KB
H'8c01007a:  mov H'00, R5                ; R5 = valor 0

; Paso 8: Inicializar todos los registros a cero
H'8c010094:  mov.l @(H'8c0100d8), R0     ; R0 = 0x700000F0
H'8c010096:  ldc R0, SR                  ; SR = 0x700000F0
H'8c010098:  sub R0, R0                  ; R0 = 0
H'8c01009a:  mov R0, R1                  ; R1 = 0
H'8c01009c:  mov R0, R2                  ; R2 = 0
; ... (R3-R14 = 0)

; Paso 9: Configurar Stack Pointer final y continuar el startup
H'8c0100b6:  mov.l @(H'8c0100d0), R0     ; SP final
H'8c0100b8:  mov R0, R15                 ; Establecer SP
H'8c0100c2:  mov.l @(H'8c0100cc), R0     ; R0 = 0x8C010200
H'8c0100c4:  jsr @R0                     ; Continuar startup/CRT
```

**Observaciones del boot:**
- El hardware Holly (GPU del Dreamcast/NAOMI/Atomiswave) se inicializa primero
- Se hacen dos llamadas a funciones uncached (P2 region) para init de hardware
- Se copia un bloque de 1KB a una dirección del stack area
- Secuencia clásica de init: SR → registros → SP → CRT

---

## 4. Funciones del Menú Game Settings — Cross-References

### 4.1 Handler Principal del Game Settings

La función en **0x8C022638** es el handler principal del menú Game Settings.
Se identifica por la secuencia de llamadas a las funciones de menú:

```asm
; === Función: game_settings_main_handler (0x8C022638) ===
; Prólogo
H'8c022638:  mov.l R14, @-R15          ; push R14
H'8c02263a:  mov.l R13, @-R15          ; push R13
H'8c02263c:  sts.l PR, @-R15           ; push return address
H'8c02263e:  sub H'10, R15             ; allocate 16 bytes en stack

; Llamar a init (0x8C031F78 — probablemente sx_SystemSetting init)
H'8c022640:  mov.l @(H'8c0226a4), R3   ; R3 = 0x8C031F78
H'8c022642:  mov R4, R14               ; R14 = parámetro 1
H'8c02264a:  jsr @R3                    ; Llamar init
H'8c02264c:  mov R14, R4
H'8c02264e:  mov R0, R13               ; R13 = resultado

; Si init retorna 0 → configurar las 4 páginas
H'8c022650:  tst R13, R13
H'8c022652:  bf H'8c02268a             ; si resultado ≠ 0, saltar al epílogo

; ── Llamar función de input (0x8C01BAE0)
H'8c022654:  mov.l @(H'8c0226a8), R2   ; R2 = 0x8C01BAE0
H'8c022658:  jsr @R2

; ── Si input == 2 (¿botón SAVE&EXIT?): terminar con código 0x06000001
H'8c02265e:  cmp/eq H'02, R0
H'8c022660:  bf H'8c022668
H'8c022662:  mov.l @(H'8c0226ac), R13  ; R13 = 0x06000001 (exit code)
H'8c022664:  bra H'8c02268a

; ── Función 1: Procesar selección del menú (0x8C04BCF0)
H'8c022668:  mov.l @(H'8c0226b0), R3   ; R3 = 0x8C04BCF0 ← ¡CLAVE!
H'8c02266a:  mov.l @(3, R15), R5
H'8c02266c:  jsr @R3

; ── Función 2: Cargar punteros de página (0x8C04BD18)
H'8c022670:  mov.l @(H'8c0226b4), R3   ; R3 = 0x8C04BD18 ← DATOS DE PÁGINA
H'8c022672:  mov.l @(2, R15), R5
H'8c022674:  jsr @R3

; ── Función 3: Procesar navegación (0x8C04BCC0)
H'8c022678:  mov.l @(H'8c0226b8), R3   ; R3 = 0x8C04BCC0
H'8c02267a:  mov.l @(1, R15), R5
H'8c02267c:  mov.l @(7, R15), R6
H'8c02267e:  jsr @R3

; ── Función 4: Render menú (0x8C032510)
H'8c022682:  mov.l @(H'8c0226bc), R2   ; R2 = 0x8C032510
H'8c022684:  mov H'00, R5
H'8c022686:  jsr @R2

; Epílogo
H'8c02268a:  tst R13, R13
H'8c02268c:  bt H'8c022696              ; si R13==0, retorno normal
H'8c02268e:  mov.l @(H'8c0226c4), R2   ; R2 = 0x8C0336A8 (cleanup)
H'8c022690:  mov.l @(H'8c0226c0), R4   ; R4 = 0x8C032538 (param)
H'8c022692:  jsr @R2
H'8c022694:  mov R13, R5
H'8c022696:  mov R13, R0              ; retorno = R13
; ...rts
```

### 4.2 Funciones Identificadas

| Dirección | Llamada desde | Rol probable |
|-----------|---------------|--------------|
| `0x8C031F78` | `0x022640, 0x02264A` | Init del sistema de menú |
| `0x8C01BAE0` | `0x022658` | Lectura de input del jugador |
| **`0x8C04BCF0`** | `0x02266C` | **Procesar selección de ítem del menú** |
| **`0x8C04BD18`** | `0x022674` | **Cargar punteros de página (los datos están aquí)** |
| **`0x8C04BCC0`** | `0x02267E` | **Navegación del cursor / cambio de página** |
| `0x8C032510` | `0x022686` | Renderizar menú en pantalla |
| `0x8C0336A8` | `0x022692` | Cleanup / terminar menú |
| `0x8C032538` | `0x022690` | Parámetro de cleanup |

### 4.3 Los Punteros Globales de Página (0x8C04BD18)

En la dirección `0x8C04BD18` se encuentran los **punteros a las 4 páginas** del
menú Game Settings. Estos son datos, no código:

```
Offset     Little-endian  → SH-4 Address → Offset ROM   Página
─────────  ─────────────  ──────────────  ────────────  ──────────
0x04BD18:  0x8C10F514     → 0x0FF514      (*)           GS Página 1
0x04BD1C:  0x8C10F754     → 0x0FF754      (*)           GS Página 2
0x04BD20:  0x8C10F898     → 0x0FF898      (*)           Button Settings
0x04BD24:  0x8C10FA80     → 0x0FFA80      (*)           Time Release

(*) dirección_ROM = (dirección_SH4 & 0x1FFFFFFF) - 0x0C000000
    ej: 0x8C10F514 & 0x1FFFFFFF = 0x0C10F514 - 0x0C000000 = 0x10F514
    Pero como la tabla dice 0x0FF514... esto indica que la tabla contiene
    punteros calculados a runtime (relocated).
```

**Observación importante:** Los valores en 0x04BD18 son punteros a runtime —
los datos de configuración se cargan en una zona de RAM diferente durante la
ejecución. La tabla en el ROM sirve como template inicial.

### 4.4 Page Entry Counts Confirmados

Se verificaron los conteos de ítems leyendo los u32 directamente del binario:

| Página | Offset count | Valor | Significado |
|--------|-------------|-------|-------------|
| GS Página 1 | `0x0FF614` | **10** (0x0A) | Título + 9 ítems (incluye >NEXT PAGE) |
| GS Página 2 | `0x0FF854` | **9** | Título + 8 ítems (SAVE&EXIT es último) |
| Button Settings | `0x0FF998` | **7** | Título + 6 ítems |
| Time Release | `0x0FFB80` | **4** | Título + 3 ítems (RELEASE TYPE, RELEASE CHARA, NO SAVE&EXIT) |

---

## 5. Lógica del Menú — Switch de Páginas

### 5.1 El Switch en 0x8C04BD60

La función del menú en `0x8C04BD60` contiene un **switch de 4 casos** que decide
qué página mostrar. El valor en R0 (leído de la variable de estado del menú en SRAM
`0x8C189128`) determina la página actual:

```asm
; ── Estado del menú: leyendo variable de página actual
H'8c04bd06:  mov.l @(H'8c04bd54), R1     ; R1 = ptr a variable de estado
H'8c04bd08:  mov.b @R1, R0               ; R0 = página actual (0-3)
H'8c04bd0a:  extu.b R0, R0               ; Extensión sin signo

; ── Branch a handler de la página (switch/case)
H'8c04bd60:  bt H'8c04bd76               ; case 0: → GS Página 1
H'8c04bd62:  cmp/eq H'01, R0
H'8c04bd64:  bt H'8c04bdd8               ; case 1: → GS Página 2
H'8c04bd66:  cmp/eq H'02, R0
H'8c04bd68:  bt H'8c04be16               ; case 2: → Button Settings
H'8c04bd6a:  cmp/eq H'03, R0
H'8c04bd6c:  bf H'8c04bd72               ; default: → salir
H'8c04bd6e:  bra H'8c04be60              ; case 3: → Time Release
```

**Descubrimiento clave:** El **case 3 (Time Release)** está implementado y su handler está
en `0x8C04BE60`. La lógica para mostrar y navegar el menú Time Release está completa
en el código.

### 5.2 Handler del Time Release (case 3: 0x8C04BE60)

```asm
; === Handler Time Release (0x8C04BE60) ===
H'8c04be60:  mov.l @(...), R3            ; Cargar ptr a tabla de descriptores TR
H'8c04be62:  mov.l @R3, R5               ; R5 = primer record de TR
H'8c04be64:  mov.l @(...), R4            ; R4 = ptr a datos de rendering
H'8c04be66:  bsr H'8c04c5bc              ; Llamar función de render título
H'8c04be68:  nop

; Leer SRAM del Release Type
H'8c04be6a:  mov.l @(H'8c04bf90), R3     ; R3 = 0x8C189260 (SRAM Release Type)
H'8c04be6c:  mov.b @R3, R5               ; R5 = valor RELEASE TYPE actual
H'8c04be6e:  extu.b R5, R5
H'8c04be70:  mov.l @(H'8c04bf94), R4     ; R4 = ptr a opciones de RELEASE TYPE
H'8c04be72:  bsr H'8c04c648              ; Renderizar opción con valor actual

; Leer SRAM de Release Chara slots (5 slots)
H'8c04be74:  mov.l @(H'8c04bf90), R3     ; R3 = 0x8C189260 base
; ... (loop para renderizar cada slot de personaje)
```

**Confirmación:** El menú Time Release funciona completamente — lee su estado del SRAM
(`0x8C189260`), tiene su handler de rendering, y soporta navegación. Solo está oculto.

---

## 6. Mecanismo de Ocultamiento — Análisis del Código

### 6.1 ¿Cómo se oculta Time Release?

Basado en el desensamblado, el mecanismo es:

1. **El switch de 4 páginas existe** — El código en `0x8C04BD60` maneja los 4 casos
   (0=GS P1, 1=GS P2, 2=Button Settings, 3=Time Release).

2. **La navegación entre páginas** se controla con la variable en `0x8C189128`. El
   menú Game Settings normalmente solo navega entre páginas 0, 1 y 2 (a través del
   ítem `>NEXT PAGE`).

3. **Para llegar a la página 3 (Time Release)**, se necesitaría que el código del
   `>NEXT PAGE` de la Página 2 ponga `0x03` en la variable de estado. Actualmente
   la página 2 tiene `SAVE&EXIT` como último ítem navegable, y el flujo de
   `>NEXT PAGE` no incluye una transición a la página 3.

### 6.2 Posibles Puntos de Modificación

Para habilitar el acceso al menú Time Release:

#### Opción A: Agregar >NEXT PAGE en Página 2
- Modificar el `page_entry_count` de GS Página 2 en `0x0FF854` de `9` a `10`
- Insertar un record de `>NEXT PAGE` antes de `SAVE&EXIT`
- Esto requiere espacio en la tabla de records → complejo

#### Opción B: Modificar el flujo de >NEXT PAGE
- Encontrar la función que maneja la transición de página cuando se selecciona
  `>NEXT PAGE`
- Modificar la lógica para que admita ciclar de página 2 → página 3 → página 0

#### Opción C: MAME cheat (ya conocido)
- Modificar la variable en `0x0C189128` en runtime para forzar el valor 3
- Esto permite acceder directamente al menú Time Release

### 6.3 Búsqueda de la Función >NEXT PAGE

La función que cambia de página probablemente modifica la variable en `0x8C189128`.
Las cross-references a esta dirección incluyen:

```
0x8C04BD06: mov.l @(0x8C189128), R1  → lee la variable
0x8C04BCEA: mov.b R2, @R0            → escribe a 0x8C189128 (value 0)
```

La escritura en `0x8C04BCEA` resetea la página a 0 al entrar al menú. La función
de `>NEXT PAGE` debe estar en otra parte — posiblemente en la función de input
(`0x8C01BAE0`) que retorna un código de acción.

---

## 7. Funciones Clave Identificadas

### 7.1 Tabla de Funciones del Sistema

| Dirección | Función Probable | Cross-refs |
|-----------|-----------------|------------|
| `0x8C010000` | **Reset/Boot** — Punto de entrada | Cabecera boot |
| `0x8C0100E4` | **init_hardware2** — Init HW uncached | Boot |
| `0x8C0100F0` | **init_hardware1** — Init HW uncached | Boot |
| `0x8C01BAE0` | **read_input** — Lectura de controles | Menús |
| `0x8C022638` | **game_settings_main** — Handler principal GS | Menú Config |
| `0x8C031F78` | **menu_system_init** — Init del sistema de menús | Varios menús |
| `0x8C032510` | **menu_render** — Renderizar menú | Varios menús |
| `0x8C0336A8` | **menu_cleanup** — Cleanup de menú | Varios menús |
| `0x8C04BCC0` | **menu_navigate** — Navegación cursor/páginas | Game Settings |
| `0x8C04BCF0` | **menu_process_selection** — Procesar selección | Game Settings |
| `0x8C04BD60` | **page_switch** — Switch de 4 páginas | Game Settings |
| `0x8C04BE60` | **time_release_handler** — Handler Time Release | Game Settings |
| `0x8C04C5BC` | **render_title** — Renderizar título de página | Todas las páginas |
| `0x8C04C648` | **render_option_value** — Renderizar valor de opción | Todas las páginas |
| `0x8C0F91BC` | **input_handler** — Handler de input | Menús |
| `0x8C0FC8A0` | **memset** — Relleno byte a byte | Boot + muchos |

### 7.2 Variables de Estado (SRAM/RAM)

| Dirección | Tipo | Uso |
|-----------|------|-----|
| `0x8C189128` | byte | **Página actual del menú GS — verificado en vivo** (`0`=GS P1, `1`=GS P2, `2`=BUTTON SETTINGS, `3`=TIME RELEASE; ver `docs/research/time-release-page-index-2026-11-09.md`) |
| `0x8C189129` | byte | Destino del *reset* del cursor al cambiar de página (se escribe junto con `0x8C189128`, no en cada paso de navegación) — **no es el cursor en sí**, corrige la fila de abajo |
| `0x8C18912A` | byte | Sub-ítem / valor seleccionado |
| `0x8C18912F` | byte | Flag de estado del menú |
| `0x8C189260` | byte | **RELEASE TYPE** (0-5) |
| `0x8C18926C` | byte | **Cursor real del ítem dentro de la página actual** (incrementa 1 por paso de Service/F2, confirmado con `save`/`load` diff) — **no es un flag**, corrige la fila de abajo |

---

## 8. Estadísticas del Desensamblado

| Métrica | Valor |
|---------|-------|
| **Tamaño del ROM** | 8,388,608 bytes (8 MB) |
| **Instrucciones totales** | 4,194,304 (una por cada 2 bytes) |
| **Instrucciones RTS** | ~9,952 (estimación de funciones) |
| **RTS en código real** (0x100-0xF8D00) | ~9,741 |
| **Branch/Call instructions** | ~493,207 |
| **Código activo real** | ~1,189,920 bytes (1.13 MB) |
| **Ratio código/total** | ~14.2% |

---

## 9. Próximos Pasos Recomendados

### 9.1 Para Análisis Más Profundo

1. **Importar a Ghidra:**
   - Si se importa el archivo completo, usar base `0x8C00FF00`; si se
     extraen primero los bytes desde offset `0x100`, usar base `0x8C010000`
   - Definir el entrypoint en `0x8C010000`
   - Ejecutar auto-analysis
   - Ghidra producirá decompilación pseudo-C de todas las funciones

2. **Marcar zonas de datos en Ghidra:**
   - 0x000000-0x0000FF → Data (cabecera)
   - 0x0F8D00-0x105F00 → Data (strings/menú)
   - 0x122900+ → Data (tablas)

3. **Renombrar funciones identificadas** usando la tabla de la sección 7

### 9.2 Para Habilitar Time Release

1. Analizar la función `>NEXT PAGE` para entender cómo incrementa la variable
   de página
2. Buscar dónde se valida el rango de páginas (probablemente un `cmp/eq H'02`
   que limita a 3 páginas)
3. Modificar ese byte para que acepte `H'03` (4 páginas)

### 9.3 Para Modding General

El desensamblado completo en `full_disasm.asm` permite buscar cualquier función
o dato por dirección. Para encontrar una función específica:

```bash
# Buscar xrefs a una dirección (ej: tabla de personajes)
grep -nF '8c100024' rom_samples/ejecutable/disasm/full_disasm.asm

# Extraer una función (ej: 50 líneas desde la dirección encontrada)
grep -n 'H'\''8c04be60:' full_disasm.asm  # obtener número de línea
sed -n 'N,N+50p' full_disasm.asm           # extraer N a N+50
```

---

## 10. Nota sobre Terminología

- **Desensamblar** (disassemble) = Convertir código binario a instrucciones assembly.
  Esto es lo que hace dcdis. Es un proceso mecánico y no pierde información.

- **Decompilar** (decompile) = Convertir código binario/assembly a código fuente
  de alto nivel (C/C++). Esto requiere análisis de flujo de datos y control, y el
  resultado es una aproximación del código original. **dcdis NO decompila**, solo
  desensambla. Para decompilación real se necesita Ghidra o IDA Pro.

El ejecutable de KOF XI fue compilado desde C/C++ para SH-4. Una decompilación con
Ghidra produciría pseudo-C legible de todas las funciones del juego.
