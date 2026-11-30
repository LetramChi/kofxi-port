# SEM-01 · Clases de contexto asociadas a acciones (2026-10-19)

Cierra el punto que quedaba abierto en F3: **qué acciones producen cada clase**
de `uni_descriptor_context_classify`. La procedencia del byte (`actor+0x3EC`),
la tabla `0x8C111630`, el bucket `b2b` y los consumidores ya estaban cerrados; lo
que faltaba era la asociación runtime clase↔acción, que en la captura original
del 23-sep no pudo hacerse porque el player base por defecto devolvía campos
incoherentes. Aquí se hace en el **recomp headless**, con acciones reales y
`actionID` limpio.

## Método

Las clases viajan en `objects[].ram_hex` del sample de versus (byte `0x3EC`;
`f4-frentes-abiertos` §5). Se corrieron escenarios existentes con
`KOFXI_VERSUS_SAMPLE_OBJECTS=1` y se agregó con
`scripts/extract_context_classes.py`, que:

- lee `(objeto, char_id, actionID, byte[0xF7]) -> clase` de cada sample;
- exige **una sola clase por objeto y tupla** (una violación es error, no se promedia);
- separa las tuplas que comparten objetos distintos con clases distintas.

La clave lleva la **dirección del objeto** porque los objetos de efecto/proyectil
comparten `char_id` y `actionID` con el jugador que los crea; agrupar sólo por
`(char_id, actionID, f7)` mezcla clases legítimas de objetos distintos (§
Contraejemplos).

Corridas usadas (todas headless, `artifacts/versus/f3-*` y `ko-chain`):
`f4-input-sweep-ash-oswald`, `f3-ash-b-{far-whiff,hit,block}-oswald`,
`ash-action91-gato-f3`, `projectile-control-ash`,
`shen-recorded-motion-adelheid` y `f4-teams-tag-ko-chain`.

Muestra: **2700 samples, 17 184 objetos, 216 tuplas**; cinco clases
(`0x00/0x10/0x20/0x30/0x40`). Informe completo en
[`sem01-clases-accion-2026-10-19.json`](sem01-clases-accion-2026-10-19.json).

## Resultado: qué acciones producen cada clase

Sólo jugadores (`char_id < 140`). Los nombres de movida de Ash vienen de
`ash-frame-data.json`; son etiquetas de la acción, no de la clase.

| Clase | Acciones de Ash | Otros personajes | Familia de acciones |
|---|---|---|---|
| `0x00` | 0 idle, 1 walk fwd, 4 crouch (from standing), 5 crouch idle, 6, 87, 270 | char 1: 0, 2, 4, 5, 6, 87, 271, 305; char 2: 0, 1, 2, 4, 5, 6, 87 | reposo, caminar, agacharse y el slot común `87` |
| `0x10` | 29, 30 (run), 308 | char 1: 47, 48, 49, 300, 322, 400; char 6: 76, 77; char 13: 304 | acciones propias del personaje (run/avance y sintéticas `300+`) |
| `0x20` | 89 (5A far), 91 (5B close), 92 (5B far), 94 (5C close), 95 (5C far), 98 (5D far), 176 (throw C hit) | char 1: 89, 92, 95, 98 | **normales de pie** (los cuatro botones, cerca y lejos) y el impacto del agarre C |
| `0x30` | 186 (4B advancing) | — | un único command normal de Ash |
| `0x40` | 188 ([4]6+A proj ly) | char 2: 187, 198, 224 | especiales y proyectiles |

Hitos de la asociación:

- `0x10` y `0x30` **no se habían observado nunca** (ni en runtime ni en la
  captura estática, que vio `0x00/0x20/0x40`).
- `0x40` sí coincide con la captura estática del original: descriptor 14,
  índice 188 → `0x40` (`ash-sec1-context-class-2026-09-23.md`). Ahora, además,
  se sabe que esa fila es el **proyectil de Ash** (acción 188).
- Las acciones estándar de pie (`89/92/95/98`) reutilizan los mismos `actionID`
  en Ash y Oswald y en ambos dan `0x20`: la clase `0x20` cubre el bloque de
  normales de pie, no una acción de un personaje.

## Avance: `0x50` aparece en runtime y `0x30` gana un segundo caso

Sobre la partición original (2700 muestras) se añadieron 12 escenarios dirigidos
—supercancels y agarres de Shen, EX, especiales de IA y tres barridos de
movimientos de Shen con resolución de botón conocida—. La extracción conjunta
queda en **22406 muestras, 158299 objetos, 475 tuplas, 0 inconsistentes y 0
compartidas** ([`sem01-clases-accion-supers-2026-10-19.json`](sem01-clases-accion-supers-2026-10-19.json)).
Aparecen dos acciones nuevas y ninguna pierde su clase:

| Clase | Personaje | Acción | Entrada medida |
|---|---|---|---|
| `0x50` | char 2 (Shen Woo) | 216 | doble cuarto de círculo atrás + A (`214214+A` / `236236+A` según corrida) |
| `0x50` | char 2 (Shen Woo) | 217 | el mismo doble movimiento + B |
| `0x30` | char 2 (Shen Woo) | 184 | `236236+X` (barrido `shen-double-motions`) |

`0x50` pasa de «sin casos» a **dos acciones dirigidas**; `0x30`, que hasta ahora
sólo tenía el `186` de Ash, gana un caso independiente en otro personaje. La
clase sigue siendo determinista por objeto y tupla (sin inconsistencias) y **no
se le asigna nombre**.

### `0x60`: candidatos estáticos, todavía sin caso runtime

> **Actualizado el 19 de octubre de 2026:** la clase `0x60` **ya tiene un caso
> de runtime** (Ash 195, la pose de activación del Sans-Culottes). Ver
> [`sem01-clase-60-sans-culottes-2026-10-19.md`](sem01-clase-60-sans-culottes-2026-10-19.md).
> El texto de esta sección se conserva como estaba cuando se escribió.

El clasificador estático `uni_action_classification` (`0x8C0B6388`) devolvió
`0x60` (96) en 3 de 512 casos del barrido de Shen (selector 2, variante 0):
acciones **220, 221 y 320**. En el despachador de Shen, `216`–`221` son seis
entradas consecutivas del slot 67 (`sec4_entry` 141–146, anims
168/169/172/173/176/177) y `320` es una acción de **tipo 2** (slot 69).

Las corridas dirigidas alcanzaron `214214`/`236236` con los cinco botones, con y
sin medidor forzado (`[[resource_controls]]`), y también `qcf`/`qcb`/`hcf`/`623`
sueltos: aparecen `216`/`217` (`0x50`) y `202`, `208`, `210`, `213` (`0x40`),
pero **nunca** `218`–`221`. La salida de un mismo doble movimiento cambió entre
corridas (`214214+A` → `216` en una, `202` en otra), así que lo que falta no es
el escenario sino identificar la entrada exacta —o el canal de tipo 2— que llega
a `220`/`221`. Queda abierto y sin nombre, como el plan admite.

Escenarios usados: `artifacts/versus/sem01-*` y `sem01b-*` (cinco de la primera
tanda, más `shen-special-sweep`, `shen-super-sweep-meter` y
`shen-double-motions`). Los tres barridos nuevos están versionados en
`recomp/scenarios/` junto a los de Shen que ya existían, con su resultado medido
en el comentario de cabecera. `shen-super-sweep-meter` usa
`[[resource_controls]]` (intervención de host explícita) porque los supers
consumen medidor; los otros dos sólo usan entradas ordinarias.

## Contraejemplos (lo que la clase *no* es)

1. **No es un rango cerca/lejos.** La versión cercana y la lejana de la misma
   fuerza comparten clase: 91/92 (5B close/far) y 94/95 (5C close/far) → `0x20`.
2. **No es la categoría Sec4.** Dentro de `0x20` conviven las categorías 49, 51,
   53 (5A/5B/5C/5D) y 164 (throw C hit); la clase es más gruesa que la categoría
   de acción.
3. **No es función única de `(char, action, f7)`.** El proyectil conserva
   `char_id` y `actionID` del jugador: hay cinco tuplas `(char, action, f7)`
   producidas por dos objetos con clases distintas (p. ej. `char=0 action=0` →
   `0x00` en el jugador y `0x40` en el proyectil). La clase es un campo *por
   objeto*; la determinismo sólo se sostiene al incluir la dirección del objeto.
4. **Un objeto cambia de clase en su ciclo de vida.** El objeto de efecto
   `0x8C1A3504` pasó de `0x40` a `0x00` (una vez) en la misma tupla
   `(207, 32768, f7=63)`: es el único caso de dos clases por objeto de todo el
   lote, y es una transición de vida del efecto, no una clase ambigua.

## Significado funcional (ya establecido por Ghidra; se cita, no se re-deriva)

La clase es la **clase de contexto del registro descriptor de la acción**; su
papel es:

- **seleccionar el modo del intérprete** de `uni_sec1_event_builder`
  (`0x8C0BB05C`): `0x00–0x40 → modo 0`, `0x50 → modo 1`, `0x60 → modo 2`;
- alimentar el **gate `object+0x490`** de `fn_8c06e3a8`: `0x00/0x10` limpian el
  bit `0x02`, `0x20..0x60` lo ponen (confirmado en el original con una clase
  `0x20` real);
- elegir **umbrales de distancia por clase** en `uni_context_distance_gate`
  (`0x8C0B7EC8`) y bits de una máscara en `uni_context_flag_gate` (`0x8C07D8EC`).

Fuentes: `plan-uni-secciones-abiertas.md` (modos `0x00–0x40/0x50/0x60`),
`ash-context-gates-slot4-2026-09-23.md` (gate `+0x490`),
`uni-ghidra-mapping-2026-09-21.md` (tabla `0x8C111630` y consumidores).

Con esto el **significado** requerido por F3 queda respaldado por casos (la
tabla) y contraejemplos (los cuatro de arriba): la clase es una **categoría de
contexto/elegibilidad del registro de la acción**, no un timer, una fase, un
rango ni un nombre de estado. **No se asigna nombre de gameplay a cada valor**
(la nota de UNI lo prohíbe sin variar el campo y ver el resultado).

## Límites

- La clase `0x50` tiene **dos** acciones dirigidas (Shen 216, 217) y `0x30` una
  segunda (Shen 184); `0x60` pasó a tener **un caso runtime** (Ash 195, la pose
  de activación del Sans-Culottes) el 19 de octubre de 2026 — ver
  [`sem01-clase-60-sans-culottes-2026-10-19.md`](sem01-clase-60-sans-culottes-2026-10-19.md).
  Ninguna recibe nombre.
- La separación semántica individual entre `0x10`, `0x20`, `0x30` y `0x40`
  (más allá de los consumidores citados) no se decide aquí.
- El barrido de los tres escenarios nuevos no es prueba de cobertura: dos
  acciones de la misma familia (`218`–`221`) no aparecen aunque sus vecinas sí,
  así que la partición observada es un **mínimo**, no el conjunto completo de
  entradas que produce cada clase.
- Todo es recomp, no original: no acredita equivalencia C-vs-SH-4 (eso es EQ-01).
- La instrumentación no cambia el contrato de versus; el muestreo es opcional y
  fuera del flujo de gameplay.

## Reproducción

```sh
KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/f4-input-sweep-ash-oswald.toml \
  --out artifacts/versus/f3-sweep

python3 scripts/extract_context_classes.py \
  artifacts/versus/f3-sweep/events.ndjson \
  --ash-frames docs/research/runtime/ash-frame-data.json

python3 -m pytest scripts/test_extract_context_classes.py
```

Ampliación (`0x50`/`0x30`); los tres escenarios están en `recomp/scenarios/`:

```sh
for s in shen-special-sweep shen-super-sweep-meter shen-double-motions; do
  KOFXI_VERSUS_SAMPLE_OBJECTS=1 TMPDIR=$HOME/.cache/kofxi-tmp \
  python3 scripts/run_recomp_versus.py --headless \
    --scenario recomp/scenarios/$s.toml --out artifacts/versus/sem01b-$s
done

python3 scripts/extract_context_classes.py \
  artifacts/versus/sem01-*/events.ndjson artifacts/versus/sem01b-*/events.ndjson \
  --ash-frames docs/research/runtime/ash-frame-data.json \
  --json docs/research/runtime/sem01-clases-accion-supers-2026-10-19.json
```
