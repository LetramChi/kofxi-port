# Guía de Uso: src/exe_editor.py — Editor del Ejecutable KOF XI

## Descripción General

`src/exe_editor.py` es una herramienta de línea de comandos para inspeccionar y modificar
el ejecutable desencriptado de **The King of Fighters XI** para Atomiswave.

El archivo objetivo es el EPR flash desencriptado (`ax3201p01.fmem1.dec_original` o
cualquier copia `.dec`). El ejecutable contiene:

- **Cabecera de boot** con título, publisher, fecha y puntos de entrada SH-4
- **12 grupos de menú** con 177+ strings editables
- **Menú oculto TIME RELEASE** para desbloqueo de personajes
- **63 opciones de debug** del modo desarrollo (MUTEKI, hitboxes, etc.)
- **Registros de color RGBA** que definen la apariencia visual de los menús

---

## Requisitos

- Python 3.6+
- El archivo ejecutable desencriptado (`.dec` o `.dec_original`)

Para obtener el archivo desencriptado desde los ROMs originales:

```bash
python3 src/main.py -d rom_dir decrypt -o ./decrypted
# El archivo será: decrypted/ax3201p01.fmem1.dec
```

---

## Uso Básico

```
python3 src/exe_editor.py <archivo> <comando> [argumentos]
```

Donde `<archivo>` es la ruta al ejecutable desencriptado.

---

## Comandos de Inspección

### `info` — Información general

Muestra un resumen del ejecutable: tamaño, cabecera boot y menús disponibles.

```bash
python3 src/exe_editor.py rom.dec info
```

```
=== Ejecutable KOFXI Atomiswave ===
  Archivo:     rom.dec
  Tamaño:      8,388,608 bytes (8.0 MB)

=== Cabecera Boot ===
  System ID:   'SYSTEM_X_APP    '
  Publisher:   'SNK-PLAYMORE    '
  Título:      'THE KING OF FIGHTERS XI         '
  Fecha build: 20051025
  Game PC:     0x8C010000
  Test PC:     0x8C010000
  Prog size:   0x00122820 (1,189,920 bytes)

=== Menús disponibles ===
  game_settings_p1           GAME SETTINGS (Página 1) (10 strings)
  game_settings_values       GAME SETTINGS Valores (20 strings)
  game_settings_p2           GAME SETTINGS (Página 2) (8 strings)
  button_settings            BUTTON SETTINGS (12 strings)
  time_release               TIME RELEASE SETTINGS (17 strings)
  debug                      DEBUG SETTINGS (27 strings)
  debug_ext                  DEBUG SETTINGS (Extendido) (36 strings)
  system_settings            SYSTEM SETTINGS (22 strings)
  system_menu                SYSTEM MENU (8 strings)
  test_mode                  TEST MODE (7 strings)
  configuration              CONFIGURATION (6 strings)
  coin_settings              COIN SETTINGS (8 strings)
```

---

### `header` — Cabecera boot detallada

Muestra todos los campos de la cabecera Atomiswave con traducción de direcciones SH-4.

```bash
python3 src/exe_editor.py rom.dec header
```

```
=== Cabecera Atomiswave Boot ===
  system_id  = 'SYSTEM_X_APP    '
  publisher  = 'SNK-PLAYMORE    '
  game_title = 'THE KING OF FIGHTERS XI         '
  build_date = '20051025'
  mpr_offset = 0x02000000
  game_pc    = 0x8C010000  (SH-4 → phys 0x0C010000)
  test_pc    = 0x8C010000  (SH-4 → phys 0x0C010000)
  prog_size  = 0x00122820  (1,189,920 bytes)
```

---

### `strings` — Listar strings de menú

Lista todos los strings de un menú específico, o de todos los menús.

```bash
# Todos los menús:
python3 src/exe_editor.py rom.dec strings

# Un menú específico:
python3 src/exe_editor.py rom.dec strings --menu time_release
python3 src/exe_editor.py rom.dec strings --menu system_settings
python3 src/exe_editor.py rom.dec strings --menu game_settings_p1
```

**Menús disponibles:**

| ID del menú | Descripción | Strings |
|-------------|-------------|---------|
| `game_settings_p1` | GAME SETTINGS Página 1 | 10 |
| `game_settings_values` | Valores de opciones GS (SLOW, FAST, OFF, ON, ...) | 20 |
| `game_settings_p2` | GAME SETTINGS Página 2 | 8 |
| `button_settings` | Submenú configuración de botones | 12 |
| `time_release` | Menú oculto Time Release (tras P2) | 17 |
| `debug` | Opciones de debug principales | 27 |
| `debug_ext` | Opciones de debug extendidas | 36 |
| `system_settings` | Ajustes del sistema | 22 |
| `system_menu` | Menú principal Test Mode | 8 |
| `test_mode` | Submenú Test Mode | 7 |
| `configuration` | Menú Configuration | 6 |
| `coin_settings` | Configuración de monedas | 8 |

Cada string muestra su offset, tamaño de slot y texto actual:

```
  [ 0] 0x0FFFA0  slot=24B  'TIME RELEASE SETTINGS'     Título
  [11] 0x100024  slot=12B  'ADELHIDE'                   Adelheid Bernstein
```

---

### `time-release` — Menú Time Release

Muestra el estado del menú oculto de desbloqueo de personajes.
Este menú está definido tras la Página 2 del GAME SETTINGS
(offsets `0x0FFFA0`–`0x10004C`) y se accedería como página adicional.

```bash
python3 src/exe_editor.py rom.dec time-release
```

```
=== TIME RELEASE SETTINGS ===
  (Este menú está OCULTO en el juego original)

  [ 0] 0x0FFFA0  'TIME RELEASE SETTINGS'    Título
  [ 1] 0x0FFFB8  'RELEASE TYPE :'           Tipo de desbloqueo
  [ 3] 0x0FFFD8  ' TYPE 0'                  Tipo 0
  ...
  [11] 0x100024  'ADELHIDE'                 Adelheid Bernstein
  [12] 0x100030  'GAI'                      Gai Tendo
  [13] 0x100034  'SILBER'                   Silber
  [14] 0x10003C  'JAZU'                     Jazu
  [15] 0x100044  'HAYATE'                   Hayate
  [16] 0x10004C  '?'                        Personaje desconocido
```

---

### `debug` — Opciones de debug

Lista las 63 opciones de depuración del modo desarrollo.

```bash
python3 src/exe_editor.py rom.dec debug
```

```
=== DEBUG SETTINGS ===
  [ 0] 0x100050  'MUTEKI      :'       Invencibilidad
  [ 1] 0x100060  'No Life     :'       Sin vida
  [11] 0x100100  'Rect        :'       Hitboxes/colisión
  ...

=== DEBUG SETTINGS (Extendido) ===
  [24] 0x100380  'PS SHION    :'       Player Select: SHION
  [25] 0x100390  'PS MAGAKI   :'       Player Select: MAGAKI
  ...
```

---

### `colors` — Registros de color RGBA

Escanea y muestra los registros de color en la configuración de los menús.

```bash
python3 src/exe_editor.py rom.dec colors
```

```
=== Registros de Color RGBA (Game Settings) ===
  0x0FF808:  R=192 G=192 B=192 A=255  row=12 col= 9  ptr=0x8C10FDA4
  0x0FF92C:  R=  0 G=192 B=  0 A=255  row= 1 col= 4  ptr=0x8C10FDC4
  ...
```

Los colores `C0C0C0` (gris claro) son ítems normales.
El color `00C000` (verde) es usado para títulos de página.

---

### `dump` — Hex dump

Muestra los bytes crudos en cualquier offset del ejecutable.

```bash
# Dump de 64 bytes desde el inicio del Time Release:
python3 src/exe_editor.py rom.dec dump 0x0FFFA0 64

# Dump de la cabecera boot:
python3 src/exe_editor.py rom.dec dump 0x0 256
```

```
=== Hex Dump: 0x0FFFA0 (64 bytes) ===

  0x0FFFA0:  54 49 4D 45 20 52 45 4C 45 41 53 45 20 53 45 54   TIME RELEASE SET
  0x0FFFB0:  54 49 4E 47 53 00 00 00 52 45 4C 45 41 53 45 20   TINGS...RELEASE
```

---

### `diff` — Mostrar cambios

Compara el archivo actual con su estado al momento de cargarse (útil tras hacer modificaciones
durante la misma sesión).

```bash
python3 src/exe_editor.py rom.dec diff
```

---

## Comandos de Modificación

> **Importante:** Todos los comandos de modificación crean automáticamente un archivo
> `.bak` de respaldo la primera vez que se modifica un archivo.

### `set-header` — Modificar cabecera

Cambia un campo de la cabecera boot.

```bash
# Cambiar título del juego:
python3 src/exe_editor.py rom.dec set-header game_title "KOF XI MODDED"

# Cambiar publisher:
python3 src/exe_editor.py rom.dec set-header publisher "MI NOMBRE"

# Cambiar fecha de compilación:
python3 src/exe_editor.py rom.dec set-header build_date "20260322"

# Cambiar punto de entrada (valor hexadecimal):
python3 src/exe_editor.py rom.dec set-header game_pc 0x8C010000
python3 src/exe_editor.py rom.dec set-header test_pc 0x8C010000
```

**Campos disponibles:**

| Campo | Tipo | Tamaño | Descripción |
|-------|------|--------|-------------|
| `system_id` | string | 16 chars | ID del sistema (`SYSTEM_X_APP`) |
| `publisher` | string | 16 chars | Publisher |
| `game_title` | string | 32 chars | Título del juego |
| `build_date` | string | 8 chars | Fecha YYYYMMDD |
| `game_pc` | u32 hex | 4 bytes | Punto de entrada del juego |
| `test_pc` | u32 hex | 4 bytes | Punto de entrada Test Mode |
| `mpr_offset` | u32 hex | 4 bytes | Offset de Mask ROMs |
| `load_offset` | u32 hex | 4 bytes | Offset de carga |
| `prog_size` | u32 hex | 4 bytes | Tamaño del programa |

**Opción `-o`:** Guardar en un archivo diferente al original:

```bash
python3 src/exe_editor.py rom.dec set-header game_title "MI MOD" -o rom_mod.dec
```

---

### `set-string` — Modificar strings de menú

Modifica cualquier string del ejecutable por su offset. El texto nuevo no puede exceder
el tamaño del slot original.

```bash
# Renombrar "SYSTEM MENU" (slot=12 bytes, máximo 11 chars):
python3 src/exe_editor.py rom.dec set-string 0x104530 "MOD MENU"

# Renombrar un personaje del Time Release:
python3 src/exe_editor.py rom.dec set-string 0x100024 "ADELHEID"

# Cambiar etiqueta de una opción de debug:
python3 src/exe_editor.py rom.dec set-string 0x100050 "GOD MODE    :"

# Cambiar una opción de Game Settings:
python3 src/exe_editor.py rom.dec set-string 0x0FFDA0 "LEVEL         "

# Cambiar un valor de dificultad:
python3 src/exe_editor.py rom.dec set-string 0x0FFE14 "MEDIUM"

# Cambiar un nombre de región:
python3 src/exe_editor.py rom.dec set-string 0x1041C8 "JAPON"
```

> **Nota:** El string se rellena automáticamente con null bytes hasta completar el slot.
> Si el texto nuevo es más largo que el slot, el comando mostrará un error con el tamaño
> máximo permitido.

**Truco:** Para encontrar el offset de un string, usa `strings --menu <menu>` primero.

---

### `set-color` — Cambiar colores de menú

Modifica un registro de color RGBA en las configuraciones de menú.

```bash
# Cambiar un color a rojo:
python3 src/exe_editor.py rom.dec set-color 0x0FF92C FF0000

# Cambiar a azul con transparencia:
python3 src/exe_editor.py rom.dec set-color 0x0FF92C 0000FF80

# Ver colores disponibles primero:
python3 src/exe_editor.py rom.dec colors
```

**Formatos de color aceptados:**

| Formato | Ejemplo | Descripción |
|---------|---------|-------------|
| `RRGGBB` | `FF0000` | Rojo, alpha=255 (opaco) |
| `RRGGBBAA` | `FF000080` | Rojo, alpha=128 (semi-transparente) |

---

### `patch` — Escritura directa de bytes

Escribe bytes crudos en cualquier offset del ejecutable. Este es el comando más
poderoso y flexible — permite modificar **cualquier** dato.

```bash
# Escribir 4 bytes en un offset:
python3 src/exe_editor.py rom.dec patch 0x100050 "474F4420"

# Escribir bytes con espacios (se ignoran):
python3 src/exe_editor.py rom.dec patch 0x100050 "47 4F 44 20"

# Escribir un solo byte:
python3 src/exe_editor.py rom.dec patch 0x100050 47
```

El comando muestra un hex dump antes y después del cambio para verificación.

---

## Recetas: Modificaciones Comunes

### 1. Habilitar el menú oculto TIME RELEASE SETTINGS

El menú TIME RELEASE SETTINGS está oculto dentro del submenú **GAME SETTINGS**
(accesible desde CONFIGURATION → GAME SETTINGS → Página 2). Los strings de
TIME RELEASE están definidos inmediatamente después de los strings de la
Página 2 y BUTTON SETTINGS en el ROM (offset `0x0FFFA0`).

La tabla descriptor en `0x04BF88` define TIME RELEASE como una página con
4 entries (título + RELEASE TYPE + NO SAVE&EXIT + SAVE&EXIT). RELEASE TYPE
tiene 6 opciones (TYPE 0–5) en SRAM `0x179360`. Cada TYPE define una lista
creciente de RELEASE CHARA slots (de 2 a 6 opciones).

> **RESUELTO 2026-11-09, verificado en vivo con MAME** — ver
> `docs/research/time-release-page-index-2026-11-09.md` para el detalle
> completo. La nota de abajo (page_entry_count / `0x04BD18`) era una
> suposición estática **incorrecta**: no hay ningún contador de páginas: cada
> página tiene su botón ">NEXT PAGE" hardcodeado con un destino fijo
> (`mov #N,Rn`). El patch real es **un solo byte**, offset de archivo
> `0x4C23C` en `ax3201p01.fmem1` decriptado, `0x00`→`0x03` (hace que el
> ">NEXT PAGE" de GAME SETTINGS Página 2 salte a TIME RELEASE en vez de
> volver a Página 1). El parche funciona igual directo sobre el `.fmem1`
> **encriptado** (el cifrado es sustitución pura por posición, sin
> encadenamiento): mismo offset `0x4C23C`, byte `0x53`→`0xD3`.

> ~~Nota anterior (incorrecta, dejada por contexto histórico):~~ Incrementar
> el `page_entry_count` de la Página 2 para incluir TIME RELEASE como ítem
> adicional, o modificar los punteros globales de página en `0x04BD18`, haría
> visible el menú. Se requiere verificación con MAME.

> **Importante:** La documentación anterior indicaba erróneamente que TIME
> RELEASE estaba oculto en el menú CONFIGURATION (`0x104CA8`). Tras analizar
> el binario original, se comprobó que después de EXIT en CONFIGURATION solo
> hay un string de versión (`sx_ConfigMenu Ver 0.90`), no un ítem de menú.
> Incrementar el contador de CONFIGURATION no habilita TIME RELEASE.

---

### 2. Corregir el typo de "ADELHIDE" → "ADELHEID"

El nombre del personaje Adelheid Bernstein tiene un typo en el ROM original:

```bash
python3 src/exe_editor.py rom.dec set-string 0x100024 "ADELHEID"
```

---

### 3. Personalizar el título del juego

```bash
python3 src/exe_editor.py rom.dec set-header game_title "KOF XI TURBO EDITION"
```

---

### 4. Cambiar los textos del menú principal

```bash
# Renombrar SYSTEM MENU:
python3 src/exe_editor.py rom.dec set-string 0x104530 "MENU SYSTEM"

# Renombrar items:
python3 src/exe_editor.py rom.dec set-string 0x10453C "MODO TEST"
python3 src/exe_editor.py rom.dec set-string 0x104558 "CONFIGURAR"
```

---

### 5. Cambiar colores de los menús

```bash
# Cambiar el título verde del Game Settings a rojo:
python3 src/exe_editor.py rom.dec set-color 0x0FF92C FF0000

# Cambiar ítems grises a blanco:
python3 src/exe_editor.py rom.dec set-color 0x0FF808 FFFFFF
```

---

### 6. Modificar valores por defecto en la memoria SRAM

Los valores de configuración del juego se almacenan en SRAM y se inicializan desde
el ejecutable. El comando `patch` permite modificar los bytes de inicialización:

```bash
# Ejemplo: modificar bytes en el área de configuración
python3 src/exe_editor.py rom.dec patch 0x0FFD50 "C0 C0 C0 FF 13 00 0B 00"
```

Para saber qué modificar, primero haz un `dump` del área y analiza la estructura:

```bash
python3 src/exe_editor.py rom.dec dump 0x0FFD50 128
```

---

### 7. Re-encriptar el ejecutable modificado

Después de hacer todos los cambios, re-encripta el ejecutable para usarlo en
un emulador o hardware real:

```bash
# 1. Copiar el archivo modificado al directorio de desencriptados:
cp rom_mod.dec decrypted/ax3201p01.fmem1.dec

# 2. Re-encriptar con el workflow existente:
python3 main.py encrypt -i decrypted -o encrypted

# 3. Los archivos en encrypted/ están listos para usar
```

---

## Opciones de Debug: Análisis Detallado

### ¿Qué son las opciones de debug?

Las opciones de debug son **flags de desarrollo** que SNK-Playmore usó durante
el desarrollo del juego. Son 63 opciones ON/OFF que controlan comportamientos
especiales:

| Grupo | Offsets | Opciones | Descripción |
|-------|---------|----------|-------------|
| Combate | `0x100050–0x1000E0` | MUTEKI, No Life, Death, Undead, etc. | Invencibilidad, sin vida, muerte instantánea |
| Tiempo | `0x100090–0x1000B0` | Time Stop, Time Down, Time Over | Control del temporizador |
| Display | `0x100100–0x1001F0` | Rect, Status, Debug Disp0, F PARA Disp | Hitboxes, info visual |
| Control | `0x1000F0–0x100180` | CP, Cpu Select, Stage Select | Control del CPU y selección |
| Desarrollo | `0x100200–0x100430` | ACTION TOOL, SEQ TOOL, PAL TOOL, MEM VIEW | Herramientas del desarrollador |
| Personajes | `0x100330–0x1003A0` | PS GAI, PS HAYATE, PS ADELHIDE, PS SILBER, PS JAZU, PS SHION, PS MAGAKI | Selección directa de personajes (incluyendo bosses) |

### ¿Cómo funcionan los debug flags?

Los debug flags son parte del sistema **Debug DIP Switch** del framework SYSTEM_X.
Esto es un conjunto estándar de la librería de desarrollo de SNK para Atomiswave/NAOMI:

1. **Las etiquetas** (`MUTEKI :`, `Rect :`, etc.) están en el ROM como strings fijos
   en offsets `0x100050–0x100430`
2. **Los valores** (`On` / `Off`) están en offsets `0x100458` / `0x100460`
3. **Los flags en sí** se almacenan en **RAM** durante la ejecución del juego
   (no en el ROM), en la región de datos del módulo `sx_GameSetting`
4. El código del juego lee estos flags en RAM para habilitar/deshabilitar
   comportamientos como invencibilidad o visualización de hitboxes

### ¿Cómo habilitar las opciones de debug?

Las opciones de debug están controladas por el sistema **Debug DIP Switch** del
framework SYSTEM_X. Hay varias aproximaciones:

#### Método 1: Vía MAME (Cheat Engine)

En MAME, se puede usar un cheat que modifique la RAM en tiempo de ejecución.
Los flags de debug se almacenan en una tabla en RAM; activando los bytes
correspondientes se habilitan las opciones.

Ejemplo de cheat MAME para activar MUTEKI (invencibilidad):

```xml
<!-- Encontrar la dirección RAM del flag MUTEKI y activarlo -->
<cheat desc="MUTEKI (Invincible)">
  <script state="on">
    <action>maincpu.pb@[DIRECCION_RAM_FLAG]=01</action>
  </script>
</cheat>
```

> **Nota:** Las direcciones exactas de los flags en RAM requieren depuración
> en vivo con MAME debugger.

#### Método 2: Acceso al Debug Menu interno del SYSTEM_X

El framework SYSTEM_X incluye un **menú de debug visual** accesible durante
el desarrollo. En el ROM existen las siguientes entradas del menú de tareas
del framework (en offset `0x0FA5D0`):

```
0x0FA5D4: "&Main Loop"           ← Tarea principal del juego
0x0FA5E0: "&Boot Rom"            ← Arranque desde ROM
0x0FA5ED: "&Debug Menu   ►"      ← Menú de debug con submenú (►)
0x0FA5FD: "&User Menu    ►"      ← Menú de usuario con submenú (►)
0x0FA60D: "&Font Size    ►"      ← Tamaño de fuente con submenú (►)
0x0FA61D: "E&xit         ►"      ← Salir
```

El **"&Debug Menu"** es un menú visual del framework SYSTEM_X que controla
los Debug DIP Switches. Sin embargo, este menú solo es accesible desde la
interfaz de desarrollo del SYSTEM_X, que normalmente requiere:

- Una ROM de desarrollo (development build) con el menú habilitado
- O una modificación del flujo de ejecución para forzar la entrada al menú

#### Método 3: Patch directo de los flags en el ROM (método más práctico)

La aproximación más directa es **patchear el ejecutable** para que los debug
flags se inicialicen como activados (ON) en lugar de desactivados (OFF).
Esto requiere encontrar el código de inicialización de los debug DIP switches
y modificar los valores por defecto.

**Para encontrar las direcciones de los flags en RAM:**

1. Usar el debugger de MAME (`mame kofxi -debug`)
2. Poner un breakpoint de lectura en el string "MUTEKI" (0x8C100050)
3. Cuando el breakpoint se active, examinar los registros para encontrar
   la dirección de la tabla de flags
4. Cada flag es un byte: `0x00` = OFF, `0x01` = ON

Ejemplo de sesión de debug:

```
# En MAME debugger:
> bpset r,0x8c100050,1
> g
# Cuando se detenga, examinar el código para ver dónde se lee el flag
> trace on,debug_trace.txt
```

#### Método 4: Modificar el Test Mode para incluir debug

Se puede intentar agregar más ítems al menú **TEST MODE** modificando su
contador de ítems:

```
Test Mode counter: 0x104644 (valor actual: 0x07 = 7 ítems)
```

Los ítems actuales del TEST MODE son:
- COLOR TEST, CROSS HATCH, I/O TEST, SOUND TEST, MEMORY TEST, EXIT

Si hubiera ítems de debug definidos después de EXIT en los datos del Test Mode,
se podrían habilitar incrementando este contador. Sin embargo, en TEST MODE
no hay ítems ocultos adicionales en la estructura de datos actual.

### Resumen de viabilidad

| Método | Dificultad | Requiere | Resultado |
|--------|------------|----------|-----------|
| **MAME cheat** | Media | Depuración para encontrar direcciones RAM | Flags activos en tiempo de ejecución |
| **Debug Menu SYSTEM_X** | Alta | Reversing del flujo de tareas del framework | Menú visual completo de debug |
| **Patch ROM directo** | Media | Encontrar inicialización de flags | Flags activos desde el arranque |
| **Ampliar Test Mode** | Baja-Media | Solo `patch` en contadores de menú | Agregar ítems existentes al menú |

> **Nota:** La habilitación completa del menú de Debug del SYSTEM_X es un
> objetivo activo de investigación. Los strings y estructuras existen en el ROM;
> el desafío es encontrar y modificar el código que controla el acceso al menú.

---

## Referencia de Offsets Clave

### Contadores de Menú

Estos u32 little-endian controlan cuántos ítems muestra cada menú:

| Menú | Offset | Valor Original | Ítems |
|------|--------|----------------|-------|
| SYSTEM MENU | `0x104644` | `0x07` | TEST MODE, COIN SETTINGS, CONFIGURATION, BOOKKEEPING, BACKUP CLEAR, NETWORK SETTINGS, EXIT |
| CONFIGURATION | `0x104CA8` | `0x06` | CONFIGURATION (título), SYSTEM SETTINGS, CLOCK SETTING, GAME SETTINGS, COMMUNICATION SETTINGS, EXIT |

> **Nota sobre GAME SETTINGS:** El valor `0x06` en `0x0FFD5C` **no** es un
> contador de menú — forma parte de un registro de configuración visual del
> bloque TIME RELEASE (registro de "HAYATE" en los records de rendering).
> La visibilidad de las páginas del GAME SETTINGS se controla desde el código
> SH-4 y requiere más análisis para localizar el flag exacto.

Para habilitar ítems ocultos en menús con contador conocido, incrementar el
contador correspondiente con `patch`:

```bash
# Ejemplo: agregar un ítem al SYSTEM MENU (si existiera después de EXIT)
python3 src/exe_editor.py rom.dec patch 0x104644 08000000
```

### Strings de Personajes Time Release

> **Nota:** Los strings se transcriben tal como aparecen en el ROM original,
> incluyendo errores de escritura del desarrollador (e.g., `ADELHIDE` en vez de `ADELHEID`).

| Offset | Texto | Personaje |
|--------|-------|-----------|
| `0x100024` | `ADELHIDE` *(sic)* | Adelheid Bernstein |
| `0x100030` | `GAI` | Gai Tendo |
| `0x100034` | `SILBER` | Silber |
| `0x10003C` | `JAZU` | Jazu |
| `0x100044` | `HAYATE` | Hayate |
| `0x10004C` | `?` | Desconocido |

### Áreas de Memoria del Ejecutable

| Rango | Contenido |
|-------|-----------|
| `0x000000–0x0000FF` | Cabecera Atomiswave Boot |
| `0x000100–0x0F8CFF` | Código SH-4 principal |
| `0x0FF700–0x0FFD60` | Configuración de menús (records de rendering, colores, punteros SH-4) |
| `0x0FFD60–0x0FFE58` | GAME SETTINGS P1 strings y valores (PLAY TIME, DIFFICULTY, etc.) |
| `0x0FFE58–0x0FFE84` | GAME SETTINGS valores de VERSUS LIMIT (WITHOUT, BEAT BY 10/20/30) |
| `0x0FFE84–0x0FFEC4` | GAME SETTINGS P2 strings (FLASH, VS MODE, BGM/SE VOLUME) |
| `0x0FFEC4–0x0FFFA0` | BUTTON SETTINGS strings y valores (A–E, SHOT 1–5) |
| `0x0FFFA0–0x100050` | TIME RELEASE strings y personajes (oculto tras P2) |
| `0x100050–0x100460` | DEBUG DIP SWITCH labels (63 opciones) |
| `0x104530–0x1045A0` | SYSTEM MENU strings |
| `0x10464C–0x10469C` | TEST MODE strings |
| `0x104CB0–0x104D0C` | CONFIGURATION strings |

---

## Workflow Completo: De ROM Original a ROM Modificado

```bash
# 1. Desencriptar
python3 main.py -d roms/ decrypt -o decrypted/

# 2. Hacer una copia de trabajo
cp decrypted/ax3201p01.fmem1.dec trabajo.dec

# 3. Inspeccionar
python3 src/exe_editor.py trabajo.dec info
python3 src/exe_editor.py trabajo.dec strings --menu configuration

# 4. Modificar (ejemplo: habilitar Time Release + corregir typo + personalizar título)
python3 src/exe_editor.py trabajo.dec patch 0x104CA8 07000000
python3 src/exe_editor.py trabajo.dec set-string 0x100024 "ADELHEID"
python3 src/exe_editor.py trabajo.dec set-header game_title "KOF XI CUSTOM"

# 5. Verificar cambios
python3 src/exe_editor.py trabajo.dec header
python3 src/exe_editor.py trabajo.dec strings --menu time_release

# 6. Copiar al directorio de desencriptados
cp trabajo.dec decrypted/ax3201p01.fmem1.dec

# 7. Re-encriptar
python3 main.py encrypt -i decrypted/ -o encrypted/

# 8. Los archivos en encrypted/ están listos para usar en MAME o hardware
```
