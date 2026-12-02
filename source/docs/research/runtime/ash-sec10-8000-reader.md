# Lector runtime de un payload Sec10 `0x8000` de Ash

## Objetivo

Validar el bloque corto `anim4/seq0` de `0004_0000.UNI` durante un salto de
Ash. El registro aparece en las entradas Sec4 de `actionID 11` y `actionID
20`, correspondientes al aire de salto normal y high jump en el mapeo local.

```text
frame_id = 32
xflags   = 0x8000
extra    = 05 05 00 40
```

## Procedimiento

Se añadió el modo `jump` a la sonda y se ejecutó:

```bash
python3 scripts/run_gato_extra_reader.py \
  --slot 2 \
  --uni fs_extracted/0004_0000.UNI \
  --anim-id 4 --seq 0 --expected-xflags 0x8000 \
  --seconds 5 --hits 8 --exact-read --trace-handlers \
  --motion jump --button BTN_NORTH
```

El slot 2 carga `kofxi_2.state`, con Ash en P1 y Oswald en P2. La sonda
confirmó el payload en RAM antes de armar el watchpoint.

## Evidencia observada

- La lectura objetivo ocurrió en `PC=0x8C08304C`.
- El registro fuente fue `0x8CD330FA`; el payload comenzó en
  `0x8CD33102`.
- El lector despachó la llamada primaria por `0x8C08336A` hacia
  `0x8C084E96`.
- La llamada secundaria específica de la unidad pasó por `0x8C0833C4` hacia
  `0x8C08394C`.
- El proceso produjo `reader_hits=8` y `target_record_hits=1`.

## Alcance de la conclusión

Esto confirma que Ash consume el bloque corto `0x8000` durante la ruta de
salto y que la unidad de cuatro bytes no es padding ignorado. El handler
observado es compatible con la ruta de unidad alta ya localizada, pero esta
prueba todavía no asigna significado a `05 05 00 40` ni distingue por sí sola
si la misma entrada fue seleccionada por actionID 11 o 20.

La siguiente comparación debe usar un `0x8000` de ocho bytes y registrar el
actionID en paralelo para comprobar si el segundo bloque es una continuación
real o una variante del registro.
