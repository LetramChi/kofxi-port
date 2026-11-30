# Corrección de una sonda mal etiquetada de Sec18.6

La dirección consignada originalmente como Sec18.6 era `0x8CDBEA1C`. Al
recalcular las fronteras del directorio runtime se confirmó que Sec18 comienza
en `0x8CDBEA00`, por lo que esa dirección es `Sec18 + 0x1C`, es decir,
Sec18.1, no Sec18.6. La entrada 0 de Sec18.6 empieza en
`0x8CDBEA00 + 0x2C08 = 0x8CDC1608`.

Por tanto, la captura histórica sólo confirma una copia de Sec18.1 y no
constituye un control negativo para Sec18.6:

```text
recorded_address=0x8CDBEA1C
correct_sec18_6_entry0=0x8CDC1608
result=invalidated-as-sec18.1
```

Debe repetirse la prueba sobre `0x8CDC1608` y sobre una entrada no nula. Hasta
entonces Sec18.6 no tiene evidencia runtime negativa ni positiva válida.
