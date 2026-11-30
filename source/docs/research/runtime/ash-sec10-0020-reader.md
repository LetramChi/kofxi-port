# Lector runtime de Sec10 `0x0020` en Ash

Se probó un registro corto de la familia de nibble bajo:

```text
anim_id = 116
seq     = 3
frame_id = 287
xflags  = 0x0020
extra   = 10 00
```

La cadena estática enlaza `anim116` con `actionID 160`, el standing E de Ash.
Se usó `kofxi_2.state`, `BTN_TR` y el modo `button` de la sonda.

## Evidencia

- Lectura objetivo en `PC=0x8C08304C`.
- Registro fuente: `0x8CD36670`.
- Payload: `0x8CD3667E`.
- Ruta primaria: `0x8C08336A → 0x8C084E7C`.
- Ruta secundaria: `0x8C08340A → 0x8C0839E8`.
- Resultado: `reader_hits=8`, `target_record_hits=1`.

El handler `0x8C0839E8` coincide con la entrada recuperada para el nibble 2.
La prueba confirma consumo runtime de una familia baja de 2 bytes, sin unidad
alta asociada en este registro. No atribuye todavía el valor `0x0010` a un
campo físico específico.
