# Replay Linux de la grabación Arcade manual (09-nov-2026)

**Alcance:** comprobar si la grabación manual `r01-manual-20261109-02` se
reproduce en el build Linux headless de este equipo y si sus cuatro callsites
resource-table vuelven a aparecer. **No sustituye** la evidencia macOS del
[informe de captura](r01-arcade-manual-2026-11-09.md).

## Identidad

| Dato | Valor |
|---|---|
| Merge | `557061a` (`origin/main` + lotes laterales) |
| Build | `linux-x86_64-release`, gcc 12.2, Docker `kof02um-build:bookworm` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…` |
| Grabación | `artifacts/arcade-runs/r01-manual-20261109-02` (24 000 frames) |
| Replay | `scripts/run_recomp_arcade.py --replay … --headless --no-audio --allow-binary-mismatch` |

## Reproducibilidad del material versionado

La carpeta versionada solo contiene `inputs.csv` y `session.json`. El replay
necesitaba dos flashes que no están en git:

- `console-flash-initial.bin`: coincide con
  `recomp/defaults/kofxi_unlocked_console_flash.bin`
  (`7dff873d…`), el default del repo.
- `aw-bios-flash-initial.bin`: coincide con la imagen **borrada** de 128 KB
  (`0xFF` repetido, `b5a41c37…`).

Se ajustó `scripts/run_recomp_arcade.py` para derivarlas cuando el hash de la
sesión coincide con esos valores. Un replay desde una copia limpia (solo los dos
ficheros versionados) arranca, copia los flashes correctos y completa la sesión.

## Resultado del replay

```text
Sesión complete: 24000 frames, 7 keyframes.
```

El `events.ndjson` de la sesión muestra **24 000 frames en `scene 0`**, sin
entrada a combate. La traza calls-only no registra ninguna llamada a
`0A2060`, `0A377A` ni `0C6338` en toda la sesión. Por tanto, **en este build
Linux no se reproducen los cuatro callsites ni las guardas** del informe de
captura.

El mismo replay con `KOFXI_C_FUNCS=none` y con ventanas de 600/3 000/9 000
frames tampoco sale de `scene 0`, así que no se atribuye a los overrides C.

## Interpretación y límites

- La evidencia de guardas del informe principal procede de la corrida macOS con
  el binario de la grabación (`26b3ca07…`), no de este build Linux.
- La diferencia más probable está en el **flujo de entrada**: la grabación
  guarda `p1_buttons` crudos del mando macOS y el replay los escribe directos en
  el `AwPad`; si el orden de bits del build Linux no coincide, moneda/Start y
  navegación no llegan al juego. También podría faltar estado de `save/` o
  `settings.txt` no versionado.
- Esto **no invalida** la captura original: el replay Linux solo demuestra que
  las entradas versionadas no bastan por sí solas en este build. No hay
  conclusión sobre R01 ni sobre las guardas.
- No se creó ningún fixture ni se sembró estado.

## Siguiente

1. Repetir el replay en macOS con el binario original de la grabación (el que
   produjo el informe) y conservar los cuatro snapshots de retorno.
2. O comparar el mapa de bits de `AwPad` entre macOS y Linux y registrar una
   tabla de traducción para replays cruzados.
3. Con los snapshots disponibles, empezar el fixture RAM+`Ctx` de `0A23FE`.

## Recuperación sin RAM de 16 MiB

Para no volver a llenar el disco con snapshots, se añadió
`scripts/capture_r01_guards.py`. Reproduce la grabación y escribe solo
`guards.json` y un JSON pequeño por retorno (`SP+24`, bits `0x08000000` /
`0x02000000`, `SP+132`, `actor+1500`); no escribe `.ram` ni `.cpu.bin`.

```sh
python3 scripts/capture_r01_guards.py \
  --replay artifacts/arcade-runs/r01-manual-20261109-02 \
  --out artifacts/r01-guards --allow-binary-mismatch
```

Debe ejecutarse donde la grabación se reproduzca (el build macOS original). En
este Linux devuelve 0 snapshots y sale con código 2, como se describió arriba.

## Reproducción

```sh
cp artifacts/arcade-runs/r01-manual-20261109-02/{inputs.csv,session.json} \
   /tmp/opencode/recording-clean/
python3 scripts/run_recomp_arcade.py \
  --replay /tmp/opencode/recording-clean \
  --headless --no-audio --allow-binary-mismatch \
  --uni-probe rom_samples/personajes/0004_0000.UNI \
  --uni-calls-only --uni-first 0 --uni-last 23999 \
  --out /tmp/opencode/r01-clean-replay
```
