# F4: selector de continuación0CD84C y dependencias completas en C

## Selector recuperado

`uni_8c0cd84c()` conserva el cuerpo semántico completo observado:

1. Scene word0102 devuelve1 sin las consultas posteriores.
2. Consulta0A39C8 low2 y recorre hasta cuatro bits de27CB5D. Ese recorrido no determina directamente el retorno, pero se conservan sus lecturas y corte al primer bit activo.
3. Si selected low2 es distinto de0, consulta0A3B50 y lee long35BF24. Sus ramas coinciden para los únicos retornos posibles0/1/2 de la consulta:0 devuelve6 si byte27CA9C==7, de lo contrario1;1/2 devuelven1. Se conserva la lectura del flag aunque no cambie esos retornos.
4. Si no se retornó, consulta otra vez0A3AF0 y usa **todo el byte**, no sólo low2. Actividad no nula devuelve2.
5. Ejecuta0CECEC y luego0CED80; devuelve7 si word27CA8A tiene algún bit bajo0/1, de lo contrario4.

No se etiqueta cada retorno como victoria/derrota a falta de la relación demostrada con callbacks y escenas. El dispatcher0CD9C4 es un caller pendiente de recuperación completa.

## Hojas recuperadas

- **0EB008**: primer índice0..9 cuyo long de18914C+i*16 es <= argumento unsigned32;10 si ninguno. Conserva orden físico, sin asumir tabla ordenada ni usar búsqueda binaria.
- **0EB054**: primer índice0..9 cuyo word de1891EA+i*12, extendido con signo, es <= argumento low16 extendido con signo **en comparación unsigned32**.10 si ninguno. Se conserva esta combinación inusual de signed load y unsigned compare.
- **0CECEC**: limpia bit0 de27CA8A, relee máscara27CB5D para cada lado0..3; lados activos consultan0EB008 con long27CBE8+i*504. Índice<=9 activa bit0, escribe byte36A464+i y contador global369DE4=index+1. El último lado que cumple sobreescribe ese contador.
- **0CED80**: equivalente para bit1, word27CBB8+i*504, consulta0EB054, bytes36A468+i y contador369DE5.

Los cuerpos C llaman sus dependencias C reales; no tienen bridges sintéticos. Los efectos de estas hojas no se denominan medidores, ranking o ganador hasta confirmar la semántica de los datos.

## Evidencia diferencial

| Matriz | Casos |
|---|---:|
| Selector:4 escenas ×16 masks selected ×16 activity ×2 modos ×2 layouts/flag35BF24 | 4.096 |
| Lookup word: todos65536 argumentos low16 con highbitsA511, más límites long/tablas no-match/unordered | 65.594 |
| Updates:256 máscaras ×8 seeds/flags ×2 hojas | 4.096 |
| Regresión consultas de actividad/combinación | 8.192 |
| Regresión máscara exact-value2 | 8.192 |
| Regresión scene transition word | 524.288 |

Se comparan retornos de queries/selector, accesos externos ordenados, flags/índices/contadores observados y bytes vecinos. Callees SH-4 reales interpretados en la ruta original, C real en la candidata. ABI/ciclos/private stack/IRQ excluidos, sin activación boot. No se agotó todo el dominio de tablas y estados posibles. La primera comparación de selector evidenció una omisión del filtro native para27CB70; se añadió la observación del límite antes de repetir toda la matriz.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec
```

Manifiesto con hashes: `f4-scene-continuation-selector-2026-10-10.json`. Originales: unidades12 (selector/updates) y14 (lookups); C enuni.c. F4 sigue abierto: integración temporal/runtime, dispatcher y política de resultado/progresión, además de los demás lotes generales.
