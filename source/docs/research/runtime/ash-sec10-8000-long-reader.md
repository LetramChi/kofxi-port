# Variante larga runtime de Sec10 `0x8000` en Ash

Se probó un registro de ocho bytes alcanzable desde la cadena estática de Ash:

```text
anim_id = 93
seq     = 2
frame_id = 233
xflags  = 0x8000
extra   = 02 01 00 c0 01 02 30 40
```

El registro aparece en la entrada de `actionID 95`, que el mapeo runtime de
Ash identifica como standing HP. Se ejecutó con el mismo `kofxi_2.state`, usando
el modo `button` de la sonda y `BTN_WEST`.

## Evidencia

- Lectura objetivo en `PC=0x8C08304C`.
- Registro fuente: `0x8CD352E6`.
- Payload: `0x8CD352EE`.
- Ruta primaria: `0x8C08336A → 0x8C084E7C`.
- Ruta secundaria: `0x8C08340A → 0x8C08394C`.
- Resultado: `reader_hits=8`, `target_record_hits=1`.

La traza observó una sola llamada al handler de unidad alta para este registro.
Por eso los cuatro bytes iniciales tienen consumidor runtime confirmado, pero
los cuatro bytes finales (`01 02 30 40`) se conservan como cola no atribuida.
No se debe convertir automáticamente el payload de 8 bytes en dos unidades
de 4: el binario observado no produjo una segunda llamada equivalente.

Este caso confirma que una longitud estática de 8 bytes puede compartir el
handler de `0x8000` con la variante de 4 bytes, y que la longitud total no
determina por sí sola cuántas unidades procesa el lector.
