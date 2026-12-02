# Lector runtime de Sec10 `0x8011` en Ash

Se probó el registro de standing LP de Ash:

```text
anim_id = 81
seq     = 0
frame_id = 180
xflags  = 0x8011
extra   = 00 01 00 c0 00 02 30 40
```

La cadena estática enlaza `anim81` con `actionID 89`. El mapeo runtime local
identifica ese actionID como standing LP. Se usó `kofxi_2.state` y `BTN_NORTH`
con el modo `button` de la sonda.

## Evidencia

- Lectura objetivo en `PC=0x8C08304C`.
- Registro fuente: `0x8CD34A12`.
- Payload: `0x8CD34A20`.
- Ruta primaria: `0x8C08336A → 0x8C084E96`.
- Ruta secundaria observada: `0x8C08340A → 0x8C083966`.
- Resultado: `reader_hits=8`, `target_record_hits=1`.

No apareció una llamada separada a `0x8C08394C`, que sí se observó con
`xflags=0x8000` puro. Por eso este caso confirma el consumo de `0x8011`, pero
no permite descomponer el valor en un handler de nibble 1 más otro handler
independiente de unidad alta. La combinación debe conservarse como una ruta
compuesta hasta observar sus límites de lectura con un watchpoint más fino.
