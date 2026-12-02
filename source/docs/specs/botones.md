# Botones de KOF XI: nombres canónicos

**Corte:** 10-nov-2026. Sustituye la nomenclatura `a/x/b/y/c` de los manuales
antiguos. Los nombres canónicos describen la **función del juego**, no la letra
física del mando Atomiswave.

| Nombre canónico | Botón físico | Etiqueta del juego | Adaptador DC | Bit DC | Función |
|---|---:|---|---|---:|---|
| `lp` | 1 | A | A | 2 | puñetazo leve |
| `hp` | 2 | C | B | 1 | puñetazo fuerte |
| `blowback` | 3 | E | C | 0 | blowback / guard cancel |
| `lk` | 4 | B | X | 10 | patada leve |
| `hk` | 5 | D | Y | 9 | patada fuerte |
| `coin` | — | — | D | 11 | moneda; no va por maple |

`start`, `up`, `down`, `left`, `right`, `service` y `test` no cambian.
En escenarios y `KOFXI_PRESS_P2`, `light_punch`, `heavy_punch`, `light_kick`
y `heavy_kick` se aceptan como alias largos de `lp/hp/lk/hk`; `--press` usa
los nombres cortos.

## Por qué los nombres viejos confundían

En el adaptador Dreamcast, la correspondencia histórica era:

```text
juego A -> adaptador a    juego B -> adaptador x    juego C -> adaptador b
juego D -> adaptador y    juego E -> adaptador c    moneda  -> adaptador d
```

Eso hacía que `d` significara **moneda** aunque la letra D del juego sea
**patada fuerte**, y que `c` significara **E/blowback** aunque la letra C del
juego sea **puñetazo fuerte**. No uses `a/b/c/d/x/y/z` en escenarios nuevos.

## Cómo se escriben los escenarios

```toml
[[actions]]
player = 1
at = 120
frames = 3
buttons = ["lp"]
```

```sh
KOFXI_PRESS_P2='blowback@120,start@300'
--press coin@600,start@660
```

`--press` conserva los alias históricos de dream-recomp para no romper sus
pruebas, pero la documentación y los escenarios de KOF XI usan sólo los
nombres canónicos.

## Menú F1

La pantalla de bindings muestra `LP (A)`, `HP (C)`, `LK (B)`, `HK (D)` y
`BLOWBACK (E)`, con su tecla o botón asignado. Para KOF XI se ocultan las filas
de `L/R TRIGGER` y `STICK` (no se usan) y el archivo de bindings deja de
escribirlas; las claves antiguas se ignoran sin warning. Las **claves de los
controles visibles no cambian** (`a`, `b`, `x`, `y`, `c`, `coin`): un guardado
anterior sigue siendo válido y solo cambia la etiqueta visible. Los parches
`0069-kofxi-pad-labels.patch` y `0070-hide-analog-bindings.patch` aplican
etiquetas y filtrado al menú.

## Dónde vive el mapeo

- `recomp/devices/aw_input.h` (`ButtonScript` para `KOFXI_PRESS_P2`): nombres y
  bits canónicos.
- `scripts/run_recomp_versus.py` (`BITS`): nombres de `buttons` en escenarios.
- `recomp/devices/aw_pad.h/.cpp`: conversión DC→Atomiswave; los bits no cambian.
- `recomp/patches/0004-kofxi-attach-input-hook.patch`: alias canónicos para
  `--press`; `0068-canonical-input-help.patch` actualiza su ayuda;
  `0069-kofxi-pad-labels.patch` pone las etiquetas del menú F1;
  `0070-hide-analog-bindings.patch` oculta triggers/stick y limpia el archivo.
