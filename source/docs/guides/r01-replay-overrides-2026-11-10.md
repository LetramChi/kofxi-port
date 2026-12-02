# R01 — replay completo con overrides C (receta para el Mac)

**Objetivo:** comparar la grabación Arcade manual completa con
`KOFXI_C_FUNCS=none` frente a `uni_a029_0c6338_regs,uni_a029_0c3b34_regs`,
usando `KOFXI_STATE_HASH` y `scripts/compare_state_hash.py`. Es el paso 3 de
«Retomar R01» del [plan maestro](../plans/plan-maestro-decomp-port.md).

**Dónde se ejecuta:** en el Mac con un build que reproduzca la grabación
(`build/recomp-macos`, p. ej. `f76979d9…`). El replay Linux no entra en escena
(`scene=0`), así que allí no produce evidencia de la ruta.

## Receta

Partiendo de la raíz del repo y de
`artifacts/arcade-runs/r01-manual-20261109-02`:

```sh
OUT=artifacts/r01-replay-2026-11-10
mkdir -p "$OUT"

KOFXI_C_FUNCS=none \
KOFXI_STATE_HASH="$PWD/$OUT/base.state" \
KOFXI_STATE_HASH_EVERY=1 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/r01-manual-20261109-02 \
  --headless --no-audio --allow-binary-mismatch \
  --binary build/recomp-macos/games/kofxi/kofxi_boot \
  --out "$OUT/base" --keyframe-every 0 2>"$OUT/base.stderr"

KOFXI_C_FUNCS=uni_a029_0c6338_regs,uni_a029_0c3b34_regs \
KOFXI_STATE_HASH="$PWD/$OUT/cand.state" \
KOFXI_STATE_HASH_EVERY=1 \
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/r01-manual-20261109-02 \
  --headless --no-audio --allow-binary-mismatch \
  --binary build/recomp-macos/games/kofxi/kofxi_boot \
  --out "$OUT/cand" --keyframe-every 0 2>"$OUT/cand.stderr"

python3 scripts/compare_state_hash.py "$OUT/base.state" "$OUT/cand.state" \
  --min-shared 2 --json
```

`--allow-binary-mismatch` es obligatorio con `f76979d9…` porque el binario de la
grabación (`26b3ca…`) ya no existe; la corrida es **candidata**, no aceptación
del build original. Si se dispone del binario exacto, no pasar el flag. El
runner escribe `stderr.txt` dentro de cada `--out`; los `2>` de arriba sólo
conservan además una copia. `--keyframe-every 0` evita snapshots de 16 MiB que
no hacen falta para el hash.

Candidato ampliado (opcional, corrida separada): añadir
`uni_a029_0c6200_regs,uni_a029_0a2060_regs` a `KOFXI_C_FUNCS` para cubrir los
dos cuerpos nuevos. No mezclar esta corrida con la de sólo `0C6338/0C3B34`:
`0A2060` directo tiene precedencia sobre la composición `08258C` y el
diferencial debe compararse contra `none`, no contra otra combinación. En el escenario
Oswald de 600 frames, `0C6200+0A2060` dio 670 muestras EQUAL.

## Criterio de PASS

- `compare_state_hash.py --min-shared 2` devuelve `EQUAL` en RAM, VRAM, `Ctx`
  y ARAM en todas las muestras compartidas.
- El `stderr.txt` base contiene `translated baseline selected` y **no**
  `default boot configuration`; el candidato contiene las dos líneas
  `kofxi C override selected: 0x8c0c6338/0x8c0c3b34` y, en el `stderr.txt` de
  la corrida, los contadores `kofxi C a029_0c6338: entries=N returns=M` y
  `kofxi C a029_0c3b34: entries=N returns=M`. “Seleccionado” no prueba
  ejecución: exigir `entries > 0` para afirmarla.
- 0 destinos sin traducir. No exigir 0 accesos sin mapear en Linux: el replay
  actual reporta 58 en `0xa05f70xx`; en el Mac se revisa el `report.txt`.
- La sesión llega a selección/combate (`scene != 0`), no sólo al arranque, y la
  ventana de hash cubre los frames de los callsites.

Si la primera muestra difiere, el PASS no aplica: conservar el primer frame,
la dirección y el estado; no normalizar la diferencia.

## Verificación del transporte de entorno (Linux, no aceptación)

`scripts/run_recomp_arcade.py` conserva ahora
`KOFXI_STATE_HASH`, `_EVERY`, `_FROM` y `_TO` al reproducir una grabación
(antes los descartaba junto con el resto de variables `KOFXI_*`). Se comprobó
con la grabación manual y `--max-frames 60` en Linux:

```text
Sesión complete: 60 frames
shared frames: 6
ram: 0 differing; vram: 0 differing; cpu: 0 differing; aram: 0 differing
EQUAL
```

Ese resultado sólo prueba que el hash y los overrides llegan al binario; el
replay Linux sigue en `scene=0` y **no** es evidencia de la ruta ni de R01.

## Límites

- Compara dos pasadas del mismo runtime: es regresión, no referencia
  independiente (R04).
- Una sesión, un build y un equipo; no cubre todo el roster ni todas las ramas.
- El hash muestrea por frame; no sustituye el diferencial instrucción a
  instrucción de los fixtures ni la aceptación runtime.
