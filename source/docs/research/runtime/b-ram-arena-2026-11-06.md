# B: fragmentación de RAM y salida incompleta de la escena anterior

**Continuado en [limpieza guest/equipos](b-scene-cleanup-2026-11-06.md):** la
cancelación natural completa permite una directa con seis actores y colores,
sin los resets aislados. Este informe conserva las pruebas previas fallidas.

Continuación de [personajes/carga RAM](b-character-init-2026-11-06.md).
**B/D abiertos.** Se explica el rechazo de reserva; no se repara todavía la
frontera de selección ni se aceptan personajes, paletas o retratos.

## Reserva medida en el instante de fallo

`02364E` despacha por vtable `116C6C` al asignador `02365C`. La lista circular
de bloques libres tiene cursor en `arena+32`; cada nodo contiene siguiente
en +0 y tamaño en unidades de **32 bytes** en +4. La arena misma es un
sentinel de tamaño cero. La petición consume `ceil(bytes/32)+1` unidades,
incluida su cabecera. Es first-fit circular, sin compactación de datos vivos.

El observador `ram_alloc_entry`, bajo `KOFXI_TA_LIST_RESOLVE=1`, captura esa
lista **antes de ejecutar** el asignador. Lee sólo RAM, comprueba implementación,
se acota a 256 nodos/20000 eventos y a la ventana de frames. Conserva el enlace
de salida para detectar ciclos incompletos; no escribe ni invoca el asignador.

`prepared/`, frame 6295, caller `0E910C`, arena `3698A4`:

| Medida | Bytes |
|---|---:|
| Petición de datos | **1 531 904** |
| Reserva necesaria, con cabecera | **1 531 936** |
| Libre total, incluidas cabeceras | **3 957 280** |
| Mayor bloque, incluida cabecera | **1 462 720** |
| Mayor payload disponible | **1 462 688** |

Son **siete bloques libres**, lista circular válida y sin solapamiento.
El retorno es 0. Es **fragmentación**, no falta de bytes libres totales:
faltan 69 216 bytes de continuidad en el mayor bloque.

La primera carga del combate, frame 6022, ya encuentra siete bloques: libres
9 450 240 bytes, mayor payload 3 326 400. Las siguientes cargas de 1 900 544
y 1 863 680 bytes caben; la tercera grande, 1 531 904, no. Es evidencia más
precisa que inferir agotamiento a partir de un dump posterior.

`analyze_ram_arena_trace.py` valida ciclo, sentinel, alineación, enlaces,
rangos y solapamientos, y distingue `fits`, `fragmented`, `insufficient_total`
e `invalid_or_unsupported`. Sus cuatro tests verifican cabeceras, ajuste exacto,
fragmentación y entradas inválidas. No diagnostica arenas con otra implementación.

## Diferencia de ciclo de vida: el override del cargador sigue activo

El cargador `0E9080` consulta **`131E60`**. Si no es cero usa esa arena mediante
`02364E`; si es cero usa el asignador general `02193A`.

- Directa preparada: `131E60=8C3698A4`, también después del salto de frame 6000.
- Natural: watch `natural-loader-watch/` observa `0E902C` limpiándolo en
  frame **705**. Ya está a cero al cargar el combate. Por eso la ventana
  natural 6000–7100 no tenía eventos de `02364E`: **no significa ausencia de
  carga**, sino uso de otro asignador. No se comparan sus cifras como si fueran
  dos heaps equivalentes ni equipos/etapas idénticos.

`natural-release-watch/`, traza completa de llamadas en 702–706, confirma en
el frame 705 la secuencia de `0D9134`:

1. `0D9300→0235D6`, argumento `r4=8C3698A4`: destrucción de la arena.
2. `0D930A→021A08`, argumento `r4=8CABC360`: liberación de su bloque de respaldo.
3. `0D9312` pone a cero `131A30`, que guardaba ese respaldo.
4. `0D937C→0E9028`: desactiva el override `131E60`.

Antes de ello, `0D9134` espera/limpia cargas y referencias, retira tareas y
recursos. **No se invoca a ciegas desde el host ni se libera el respaldo de la
directa**: podría contener referencias aún vivas. En la directa el respaldo
actual es `8C671940`, tamaño registrado 9 500 000 bytes; no se puede reutilizar
la dirección natural ni transplantar sus metadatos.

Como pistas, `anchor-candidates.json` correlaciona extremos de bloques libres
con reservas anteriores: dos de 864 bytes y una de 480, caller `0D8C4E`, y
otras desde `0EC266`/`0D7944`. Son **candidatos de origen**, no ownership
demostrado: aún no hay traza completa de frees ni prueba de referencias vivas.

## Experimento negativo: desactivar el override no basta

Se añade **sólo diagnóstico y apagado por defecto**
`KOFXI_DIRECT_FILE_ARENA_RESET=1`. Ejecuta el guest `0E9028` tras retirar tareas
y antes de encolar combate. No libera/reinicializa la arena ni fabrica datos.

A/B de ventana, mismo binario/RTC=1/flash/equipos, con preparación de equipos
y reset gráfico habilitados en ambos:

| Frame 7400 / ventana 7400–7402 | Control preparado | Override desactivado |
|---|---:|---:|
| Headers SQ texturados | **0** | **0** |
| Actores válidos en la tabla | **0** | **0** |
| Override `131E60` | `3698A4` | `0` |
| Primera lectura sin mapear, ventana | 6309 | 6279 |

Carpetas `prepared-window-control/` y `arena-reset-window/`. **Ambos fallan**
aceptación; cero headers inválidos sin muestras no es PASS. En el reset el
guest vuelve al mismo bloque intérprete `0BE300`, ahora al procesar slot 3.
No se ha trazado aún la reserva exacta que falla por el asignador general en
esa variante: no se atribuye automáticamente a la fragmentación de `3698A4`.
Queda probado que cambiar sólo el selector de asignador no reconstruye la
liberación completa del respaldo/recursos de la escena anterior.

## Recetas y verificaciones

Artefactos: `artifacts/modes-perf/20261106-b-ram-arena/`, cada corrida con
`recipe.json`, hash del ejecutable, entorno y rutas absolutas/cwd aislado.

- `prepared/`: ventana de reserva 6000–7100, dump frame 6400; resumen de ocho
  reservas y un retorno cero. No truncada.
- `prepared-full/`: ventana 0–7100, 1350 entradas/retornos de reserva; fuentes
  `bind` y `resolve_steps` se saturan, **no** `ram_alloc_entry`/`ram_alloc`.
- `natural/`: cero reservas por esa interfaz en 6000–7100; no es fallo de sonda.
- `natural-full/`: 14 entradas/retornos de esa interfaz al comienzo, más carga
  y resolución por otras rutas después. Sólo `bind` se satura.
- `natural-loader-watch/` y `natural-release-watch/`: evidencia de desactivación
  y liberación; el último se detiene en frame 710, no es prueba de combate.
- `prepared-observer-off/`: misma receta que `prepared/` sin variables TA.
  **RAM completa idéntica** en frame 6400, SHA-256
  `d1eca56b318d0a45a0e56f430cd1d9c11706e4ea5ff062182493cc008a2affc2`.
  Es control de no interferencia del observador en esta corrida fallida, no
  paridad de lógica general ni aceptación runtime.
- `verified-summary.json`: cifras del fallo y hashes de builds finales.

Resumen reproducible desde la raíz:

```sh
python3 scripts/analyze_ram_arena_trace.py \
  artifacts/modes-perf/20261106-b-ram-arena/prepared/ta.ndjson
python3 -m unittest discover -s tests -p 'test_analyze_ram_arena_trace.py'
```

Verificación final: **51 tests Python, 8/8 CTest PASS**, builds `kofxi_boot`
Vulkan y headless macOS PASS (no se afirma ausencia de warnings). Sin cambios
al submódulo, C decompilado, manifiesto o estados por función; sin commits.

## Próximo trabajo

Reconstruir ownership/salida de `0D9134`: cargas pendientes, recursos y tareas
que anclan bloques; después liberar el respaldo y desactivar el override en
la frontera guest correcta. No expandir el heap ni reutilizar una arena con
referencias vivas para sortear la fragmentación. Sólo volver a paletas/equipos
con cargas completas, actores vivos y headers no vacíos. D continúa detrás de B.
