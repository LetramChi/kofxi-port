# Lector runtime de un payload Sec10 `0x8064` de Ash

## Objetivo

Validar si el registro `anim40/seq0` de `0004_0000.UNI`, que aparece en la
cadena estática de `actionID 35`, se lee durante el backdash de Ash.

El registro tiene:

```text
frame_id = 107
xflags   = 0x8064
extra    = 00 f6 00 78 c0 01 50 fb 1d 01 00 60
```

La relación estática se obtuvo recorriendo `Sec5 → Sec4 → A001 → Sec10`.

## Procedimiento

Se ejecutó la sonda aislada:

```bash
python3 scripts/run_gato_extra_reader.py \
  --slot 2 \
  --uni fs_extracted/0004_0000.UNI \
  --anim-id 40 --seq 0 --expected-xflags 0x8064 \
  --seconds 5 --hits 8 --exact-read --trace-handlers \
  --motion backdash --button BTN_NORTH
```

El slot 2 carga `kofxi_2.state`, con Ash en P1 y Oswald en P2. La dirección
runtime de Sec10 fue `0x8CD31E20`; la sonda comprobó que el payload en RAM
coincidía byte por byte con el UNI.

## Evidencia observada

- El control `236236+NORTH` produjo `target_record_hits=0`.
- El backdash produjo `target_record_hits=1` y `reader_hits=8`.
- La lectura objetivo ocurrió en `PC=0x8C08304C`, con el registro fuente
  `0x8CD33C90` y el cursor de payload en `0x8CD33C9E`.
- La llamada primaria pasó por `0x8C08336A` hacia el handler
  `0x8C084E96`.
- La llamada secundaria pasó por `0x8C08340A` hacia `0x8C083C20`.
- Se observaron después llamadas al handler `0x8C083966` sobre una estructura
  runtime distinta, lo que demuestra que el lector no se limita a comprobar
  la existencia del payload.

## Alcance de la conclusión

Esto confirma para Ash que la familia `0x8064` tiene un consumidor runtime en
la ruta del backdash y que el registro estático `anim40/seq0` llega a esa
ruta. También confirma que el control de movimiento evita esa lectura.

Todavía no asigna nombres físicos a los 12 bytes ni demuestra que todos los
registros `0x8064` usen exactamente la misma variante. El siguiente control
debe repetir la prueba con un registro `0x8064` largo (`extra_len=16`) y con
un payload corto de `0x8000`, conservando la misma separación entre caso
positivo y negativo.
