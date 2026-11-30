# B: campos confirmados de personajes y fallo de reserva en RAM

**Continuado en [fragmentación/salida de arena](b-ram-arena-2026-11-06.md):**
se mide la lista libre en el instante de fallo y la liberación natural del
respaldo. Este informe conserva la hipótesis y las pruebas del lote anterior.

Continuación de [liberación de texturas](b-guest-texture-release-2026-11-06.md).
**Resultado: candidato rechazado; B/D siguen abiertos.** Los tests del helper
no acreditan entrada al combate ni paletas/retratos correctos.

## Campos y frontera omitida

La directa sembraba IDs visibles en `team+0x150`, pero `0CA158`, en `0CAC34`,
lee `team+0x14D` para inicializar personajes. `07961E`, store `07963C`, escribe
el ID en `actor+0xEA`. El control muestra seis actores ID 0, pese a las ternas
visibles `{0,1,2}/{7,6,9}`. No es prueba suficiente para atribuir todo el defecto
de paleta a ese único campo.

La ruta natural trabaja con records en
`8C27CCA0 + side*0x1F8 + slot*0x20`. Watch `8C27CCC0`:

- `0686B6` escribe el marcador +0 en frame 5107.
- `06C984` copia +4/+5/+6 (ID/color/variante) a +1/+2/+3 en frame 6572,
  stores `06C9D4`, `06CA04`, `06CA34`.
- Está condicionado por `8C18F1FF`, llama a `095800` y encola `06CA7C`.
  Este último llama a `06AB6C` (limpieza) y opera sobre el scheduler: **no es
  correcto sustituir toda esa frontera por una copia de bytes sin verificarla**.

`direct_selection.h`, activado sólo con `KOFXI_DIRECT_PREPARE_TEAMS=1`, prueba
escribir `[0,id,0,0,id,0,0,FF]` justo antes de la transición, frame 6000. Valida
roster 0–39 y duplicados por equipo antes de cualquier escritura; no toca salud
ni flags de orden posteriores al prefijo. Dos tests verifican 48 bytes y rechazo
atómico. El significado completo de +0/+7 y la seguridad de esta frontera
siguen sin aceptación runtime. No se activa en el launcher de producto.

## A/B inicial: cero headers no es éxito

Artefactos: `artifacts/modes-perf/20261106-b-character-init/`.
`control-window/` y `prepared-window/` conservan recetas absolutas, hash del
binario, dump frame 7400, trazas y captura. Misma RTC=1, flash inicial, etapa,
reset diagnóstico de texturas y 7404 frames; sólo cambia el flag de preparación.

| Medida | Control | Preparación |
|---|---:|---:|
| Headers SQ texturados, frames 7400–7402 | 322 | **0** |
| Headers inválidos | 0 | 0 (sin muestras) |
| IDs leídos vía tabla de actores | seis 0 | seis 65535 |

Los 65535 no son personajes creados válidos: la tabla no proporciona actores
vivos. El proceso devuelve 0 por alcanzar el límite de frames, pero falla el
assert de aceptación que exige headers no vacíos. El log confirma que los
equipos fueron aceptados y escritos; **no** se tomó el rechazo `invalid teams`.
En ventana, la primera lectura sin mapear se registra en frame 6309,
PC de bloque `0BE300`, PR `0BDD64`. La ejecución queda interpretando datos
inválidos; no se acepta ni se normaliza como combate.

## Causa adicional localizada: carga RAM devuelve cero

Se repite sin ventana con watches dirigidos:

1. `prepared-source-watch/`: watch de `8C35B4B0` (slot de carga 4,
   `35B250+4*152`). `0BDCF6` lo limpia y `0BDD2E` recibe cero de `0E9498` en
   frame 6295. No aparece una publicación posterior de un buffer válido antes
   de `0BE2D0` en frame 6297.
2. `prepared-load-watch/`: `KOFXI_ENTRY_TRACE_ALL_FRAMES=6294:6297`, 115592
   llamadas en esa ventana. La carga pasa por `0E9498→0E9048→0E9080`.
   `0E910C` llama a `02364E` con arena **`8C3698A4`** y tamaño
   **`0x176000 = 1 531 904 bytes`**. Después ejecuta la rama de fallo que cierra
   el archivo sin publicar destino.
3. `prepared-alloc-watch/`: el observador de retornos, ampliado con
   `ram_alloc_return` bajo `KOFXI_TA_LIST_RESOLVE=1`, confirma en frame 6295:
   **caller `8C0E910C`, resultado 0**. Es independiente de peticiones de textura
   pendientes, acotado por frames y máximo 20000 eventos; señala truncación.

`0BE286` toma el buffer desde `35B250 + slot*152`, lo mueve a
`35B1EC + slot*152` y lee su contador. Con puntero cero lee un contador inválido
y recorre direcciones sin mapear; `0BE300` es el bloque del bucle, no la
instrucción exacta que necesariamente originó la primera lectura.

**Hecho probado:** falla la reserva RAM de esa carga. **Hipótesis pendiente:**
agotamiento o fragmentación por cargas de escenas anteriores no liberadas.
No se ha medido aún el estado completo de la arena ni demostrado la causa
exacta del rechazo. El reset `0242C4` sólo libera el pool gráfico y no demuestra
que el ciclo RAM sea correcto. No se amplía el heap, fuerza puntero, ignora
contador ni parchea el intérprete para ocultar este fallo.

## Verificación, límites y continuidad

- Build Vulkan `kofxi_boot` y tests del helper PASS; rojo inicial por header
  ausente y verde **5 casos/79 assertions** en el target launch profile.
- **47 tests Python, 8/8 CTest PASS**, ambos builds macOS PASS; warnings
  registrados en logs, no se afirma compilación sin warnings.
- `character-init-summary.json`: resultado rechazado y hashes de ejecutables
  y helper al verificar. Los binarios cambian al ampliar el observador;
  cada receta registra el suyo. La anotación posterior del header no cambia código.
- El watch natural inicial de un actor reutilizaba una dirección de otra
  corrida: no sirve para atribuir identidad. Se usa el store semántico y la
  tabla `8C217FD0`. `natural-selection-record/` sí observa el record estable.
- No cambian C decompilado, manifiesto ni estados por función. Sin commits.

Para reproducir el rechazo visual, usar `prepared-window/recipe.json` con un
directorio nuevo y el binario correspondiente; para el retorno de reserva,
`prepared-alloc-watch/recipe.json`. Conservar la flash inicial, no reutilizar
saves de salida. El observador no debe cambiar inputs ni RAM.

Siguiente lote: inventariar reservas/liberaciones de la arena `8C3698A4` en la
ruta natural y directa, medir espacio y bloques en el instante de fallo y
recuperar la salida de escena/fin de selección con ownership correcto. Volver
a probar equipos sólo con carga completa, actores vivos y headers no vacíos;
después paletas/retratos y combate. D permanece detrás de B.
