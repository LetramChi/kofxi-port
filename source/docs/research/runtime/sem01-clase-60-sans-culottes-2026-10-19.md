# SEM-01 · la clase `0x60` aparece en runtime (Sans-Culottes de Ash)

> Cierra el residuo que quedaba en
> [`sem01-clases-accion-2026-10-19.md`](sem01-clases-accion-2026-10-19.md)
> §«`0x60`: candidatos estáticos, todavía sin caso runtime»: la clase `0x60`
> ya tiene **un caso de runtime**, con la acción más fácil del corpus para
> llegar a ella.

## Resultado

Ash (selector 0, variante 0) en la **pose de activación del Sans-Culottes**
(`actionID 195`) lleva la clase de contexto **`0x60`** cacheada en
`actor+0x3EC`.

Es el **primer caso runtime de `0x60`** en todo el corpus: hasta ahora sólo
existía el dato estático (el clasificador `uni_action_classification`,
`0x8C0B6388`, devolvía `0x60` para las acciones 220, 221 y 320 de Shen).

## Método

### 1. La tabla de clases de un personaje, completa y offline

El diagnóstico `KOFXI_DIAG_ACTION_CLASSIFICATION=1` de
`kofxi_verify_uni_action_selector` compara el clasificador C con el SH-4
`0x8C0B6388` para las 512 acciones usando el selector y la variante del actor
indicado. Con un volcado de RAM de un versus Ash vs Kim:

```sh
KOFXI_DIAG_ACTION_CLASSIFICATION=1 build/recomp/kofxi_verify_uni_action_selector \
  artifacts/uni-decomp/ash-versus/close-88-block/capture-90-ash-contact-candidate.ram \
  0x8c19711c > class_ash.jsonl     # Ash  (selector 0, variante 0)
KOFXI_DIAG_ACTION_CLASSIFICATION=1 build/recomp/kofxi_verify_uni_action_selector \
  artifacts/uni-decomp/ash-versus/close-88-block/capture-90-ash-contact-candidate.ram \
  0x8c199b6c > class_kim.jsonl     # Kim  (selector 7, variante 0)
```

| | 0x00 | 0x10 | 0x20 | 0x30 | 0x40 | 0x50 | 0x60 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Ash | 225 | 185 | 73 | 9 | 11 | 4 | **5** |
| Kim | 208 | 184 | 74 | 5 | 27 | 10 | **4** |

Las acciones con `0x60` son **Ash 195, 196, 208, 209, 320** y **Kim 218, 219,
220, 320**. Las de Ash son la cadena del super: la pose de activación
(195) y sus siguientes (196, 208, 209). Eso hace que `0x60` sea alcanzable
sin conocer la entrada exacta de las 220/221 de Shen.

### 2. El mapa de botones del escenario, medido

El formato de escenario nombra los botones del mando de Dreamcast, no los de la
placa. El escenario `ash-button-map` pulsa cada uno por separado (agachado) y
mide la acción resultante:

| Botón del escenario | Botón de la placa | Acción de Ash |
|---|---|---|
| `a` | LP (`BTN_NORTH`) | 90 · 2A (crouch A) |
| `x` | LK (`BTN_SOUTH`) | 93 · 2B (crouch B) |
| `b` | HP (`BTN_WEST`) | 96 · 2C (crouch C) |
| `y` | HK (`BTN_EAST`) | 99 · 2D (crouch D) |
| `c` | E / Blow Off (`BTN_TR`) | 160 · movida única E |

### 3. La activación

`recomp/scenarios/ash-sans-culottes.toml` fuerza tres barras de medidor con
`[[resource_controls]]` (336 en `0x8C27CBDC`, intervención de host explícita) y
repite cinco veces la onda agachada **LP → LK → HP → HK** con 4 frames de
solape (la técnica documentada en `plan_debugging_runtime.md` §12.12). Con la
onda correcta el motor entra en `actionID 195` (66 frames por activación).

### 4. La extracción de la clase

```sh
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/ash-sans-culottes.toml \
  --out artifacts/versus/sem01c-ash-sans-culottes

python3 scripts/extract_context_classes.py \
  artifacts/versus/sem01c-ash-sans-culottes/events.ndjson \
  --ash-frames docs/research/runtime/ash-frame-data.json \
  --json docs/research/runtime/sem01-clases-accion-clase60-2026-10-19.json
```

## La partición medida

900 muestras, 7150 objetos, **91 tuplas, 0 inconsistentes, 0 compartidas**.

| Clase | Acciones de Ash | Acciones de otros | Lectura |
|---|---|---|---|
| `0x00` | 0, 5, 6, 87 | 1, 2, 6, 7, 9 y 190-208 | reposo y estados del rival |
| `0x20` | 90, 99 | — | normales agachados |
| `0x60` | **195** | — | pose de activación del Sans-Culottes |

Las tres clases medidas coinciden **una a una** con la tabla estática del
clasificador para las mismas acciones (`0x00` para 0/5/6/87, `0x20` para
90/99, `0x60` para 195). Es la primera vez que la partición estática y la
cacheada en runtime se pueden contrastar acción por acción sobre el mismo
personaje.

## Límites

- **La clase sigue sin nombre.** `0x60` es un valor, no una categoría de
  gameplay: lo único afirma aquí es *qué acciones* lo llevan.
- El caso es de **un personaje** (Ash). Las 220/221 de Shen y las 218-220 de
  Kim siguen **sin caso runtime**; su tabla estática dice `0x60`, pero eso es
  una predicción, no una observación.
- Todo es **recomp**, no el original: no acredita equivalencia C-vs-SH-4 (eso
  es EQ-01).
- La activación usa una **intervención de host** para el medidor (336): no es
  juego natural, y así queda etiquetado en el evento `resource_override`.
- La captura no cubre las 196/208/209 de Ash (el Sans-Culottes se queda en la
  pose 195 durante los frames medidos): siguen siendo predicción estática.
