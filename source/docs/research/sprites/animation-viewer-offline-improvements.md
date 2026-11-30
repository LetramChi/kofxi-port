# Mejoras offline del visor de animaciones UNI

Fecha: 2026-09-22

## Alcance

Esta iteración mejora el visor v2 sin depender de Flycast ni Ghidra en tiempo
de ejecución. Se validó contra los tres `.UNI` incluidos en
`rom_samples/personajes/`.

## Cambios

- El visor deja de afirmar que la verificación `142/142` es reproducible en
  este checkout y muestra `análisis offline`.
- Se añadió búsqueda por acción, nombre, animación o ID.
- Se añadió filtro por animaciones cortas, largas y con bloques extra.
- Se añadió un scrubber de frame para saltar directamente a cualquier frame.
- La información del frame ahora muestra cuántos sprites/candidatos contiene
  y expone los bytes crudos de los candidatos secundarios.
- Se añadió `parse_compact_sprite_entries()` al parser. Reconoce la firma
  observada de entradas compactas de 8 bytes y enmascara el `frame_id` con
  `0x0FFF`, porque los bits superiores contienen flags.

## Validación local

| UNI | Animaciones estructurales | Registros | Registros con `extra` |
|---|---:|---:|---:|
| `0004_0000.UNI` | 504 | 3325 | 1620 |
| `0006_0001.UNI` | 560 | 4222 | 1739 |
| `0008_0002.UNI` | 507 | 3168 | 1550 |

El ejemplo documentado `a4 17 57 00 c3 90 00 80` ahora se interpreta como:

```text
tile_word = 0x17a4
tile_index = 932
aux = 0x0057
frame_word = 0x90c3
frame_id = 195
flags = 0x8000
```

## Decisión importante

Los candidatos compactos se exponen en la API, pero todavía no se dibujan como
sprites secundarios. El bloque contiene referencias plausibles, pero la
posición, transformación y rol exactos aún no están resueltos. Dibujarlos en
la misma posición produciría una visualización engañosa.

El sprite principal continúa usando el `frame_id` como candidato a Tile
Descriptor cuando existe en Section 11. La siguiente mejora debería resolver
la relación entre `tile_index`, `frame_id`, Sections 14/16 y los offsets de
posición antes de convertir los candidatos en capas renderizadas.

## Archivos modificados

- `src/pal_uni_parser.py`
- `src/uni_editor.py`
- `src/editor_static/anims.html`

