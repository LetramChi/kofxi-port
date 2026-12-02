# Sec2: contraste con el dominio de acciones

Fecha: 2026-09-21. Continuación de [la cadena de consumidores](sec2-indirect-findings.md).

## Reproducción

```sh
python3 scripts/compare_sec2_actions.py fs_extracted --json /tmp/sec2-actions.json
python3 -m unittest discover -s scripts -p 'test_*sec2*.py' -q
```

El JSON conserva hashes SHA256 de cada UNI, rutas Sec1→Sec3→Sec2, valor s16,
offset de Sec5 y registro de despacho. El análisis no modifica UNI, ROM ni DB.

## Resultado

Los 173 valores referenciados en 40 archivos caben en el primer bloque de
registros de Sec5 del mismo archivo. Son 92 pares únicos (archivo, índice
Sec2); las rutas repetidas no son observaciones independientes.

| Valor Sec2 / ID candidato | Rutas |
|---|---:|
| 176 | 108 |
| 177 | 52 |
| 178 | 6 |
| 189, 192, 195, 202, 203, 204, 205 | 1 cada uno |

130 rutas coinciden con registros de tipo 1 y 43 con tipo 0. Todos contienen
un índice Sec4 distinto de cero. **Tipo 0 no equivale a ausencia de datos**:
se conserva el registro, conforme al matiz documentado en uni-animations.md §3.5.1.
No aparecen valores negativos, ceros ni índices fuera del bloque entre estas
rutas filtradas; eso no elimina el caso especial cero del código del motor.

Tres UNI quedan fuera del cruce por carecer de alguna de las secciones
1/2/3/5: 0083_0028, 0087_0030 y 0089_0031. Esto incluye la variante conocida
con Sec2 de 320 bytes; no se extrapola a ella el layout de 256 bytes.

## Fronteras y controles

El lector toma el inicio del primer bloque del directorio u16 de Sec5 y su
final del siguiente offset válido, o del fin de sección. Salta seis bytes de
cabecera y exige cuatro bytes completos por registro. Conserva los tres words
de cabecera como evidencia: no interpreta el primero como un conteo validado.
Los bloques observados tienen 642 registros completos y dos bytes finales.
Uno de los 40 archivos tiene otro bloque después de 0xA20; sus bytes no se
cuentan como acciones adicionales del primer bloque.

Los tests comprueban que un registro tipo 0 conserva su entrada, que un índice
negativo o situado en padding/el bloque siguiente se rechaza, y que un
directorio truncado o inválido no permite una lectura. La batería acotada de
scripts Sec2 pasa 10 tests.

## Interpretación y siguiente paso

Es compatibilidad numérica con una tabla de acciones documentada mediante
capturas previas, y refuerza la hipótesis de que Sec2 aporta el ID esperado en
la comparación objeto+0x24C frente a acción actual (+0xEC). Por sí sola, la
coincidencia no prueba semántica: muchos enteros pequeños cabrían en Sec5.
Tampoco demuestra que esos registros tipo 0 se despachen o que ambos caminos
reciban la misma clase de objeto.

Pendiente prioritario: cerrar el origen común del objeto en E3A8/E6388/E8164
y seguir quién lee el bit 0x4000 de +0x238. Luego contrastar en runtime una
ruta concreta, registrando conjuntamente valor Sec2, +0x24C y actionID. No
etiquetar todavía el campo como cancel, hitstun o destino de transición.
