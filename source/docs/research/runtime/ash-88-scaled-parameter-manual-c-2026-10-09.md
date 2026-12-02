# Helper de parámetros escalados de Ash 88 en C

Se recuperó `0x8C0A500C` como `uni_combat_scaled_parameter` y se añadió una
captura completa de RAM y registros en la entrada real del override para poder
comparar el cuerpo SH-4 y la implementación C desde el mismo estado.

La primera matriz se ejecutó con un valor bruto cero y no distinguía el orden
ni el truncamiento intermedio de las escalas. Una captura viva posterior al
golpe Ash B contra Kim encontró un parámetro no nulo y reveló el algoritmo
exacto: el invitado recorre los 32 bits en orden ascendente; solo los bits
`0`, `2`, `11` y `26` escalan el valor, con factores `1.25`, `1.125`, `1.125`
y `1.5`. Cada escala convierte con `FTRC` hacia cero y almacena de vuelta un
word con signo antes de inspeccionar el siguiente bit. Por eso los bits 2 y 11
no son una sola rama y sí pueden aplicar dos truncamientos sucesivos. El
resultado final vuelve como word con signo. La implementación C ahora conserva
ese orden y paso intermedio.

El verificador usa el snapshot vivo de Kim y compara retorno y RAM externa para
seis categorías (`0`, `1`, `2`, `3`, `4` y `255`) y 21 patrones de flags: las
16 combinaciones de `0x1`, `0x4`, `0x800` y `0x04000000`, más `0x2`,
`0x80000000` y `0xffffffff`. Los 126 casos pasan, incluido el retorno y la RAM.
La secuencia guest se inspeccionó directamente en `0x8C0A509A–0x8C0A5136`;
cada bit reconocido carga una constante de pool, multiplica en precisión
simple, ejecuta `FTRC` y guarda el resultado en el slot de word.

La validación integrada anterior de Ash 88 conserva su alcance acotado de 119
muestras. Tras corregir el orden/truncamiento del helper se repitió además Ash B
contra Kim con el calculador y la cadena de input C activos, en una pareja de
corridas idénticas de 180 frames. El comparador da `pass`: no hay diferencia en
status/eventos visibles ni en las dos regiones RAM de luchador; ambas mantienen
vida `112→101` y stun `112→98`. Reporte reproducible:
`artifacts/versus/f3-ash-b-kim-recheck-comparison-2026-10-09.json`; corridas:
`artifacts/versus/f3-ash-b-kim-recheck-{base2,c}-2026-10-09/`.
El evento `external_parameter_result` de la lectura guest no está presente en
la ruta C; retorno, RAM del actor y resultado de combate quedan cubiertos por
los diferenciales aislado e integrado.

Ejecución diferencial reproducible:

```sh
build/recomp/kofxi_verify_uni_combat_scaled_parameter \
  artifacts/uni-decomp/ash-versus/f3-ash-b-kim-helper-capture-2026-10-09/uni-probe/scaled-parameter-entry.ram \
  artifacts/uni-decomp/ash-versus/f3-ash-b-kim-helper-capture-2026-10-09/uni-probe/scaled-parameter-entry.json
python3 scripts/compare_recomp_manual_c.py \
  artifacts/versus/f3-ash-b-kim-recheck-base2-2026-10-09 \
  artifacts/versus/f3-ash-b-kim-recheck-c-2026-10-09 \
  --out artifacts/versus/f3-ash-b-kim-recheck-comparison-2026-10-09.json \
  --function uni_combat_compute_damage_effect --address 0x8c0a5378
```

Esta evidencia cierra el helper y su uso en un golpe capturado, no la fórmula
completa de efectos para todos los movimientos. El significado de los campos
sigue dependiendo de la categoría y del caller; la cadena de acción completa,
variantes adicionales y las demás condiciones de combate siguen pendientes
en F3.
