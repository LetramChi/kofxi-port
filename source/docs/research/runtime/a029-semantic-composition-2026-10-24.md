# R01 — Primera retirada de puente del A029 C semántico

Base: `313d918`. Se añade `uni_a029_079230(object)` y se sustituye la llamada
original de esa dirección en `uni_script_a029`. Quedan **siete** destinos
originales, no cero. No se registra un override nuevo para A029.

## Contratos separados

- `uni_a029_079230_regs`: contrato vivo ya aceptado opt-in desde el A029
  recompilado; conserva pila, registros, ciclos y polls IRQ mediante su adaptador.
- `uni_a029_079230`: vista semántica para el coordinador C existente. Conserva
  r0, anchos, orden y relecturas externas sobre RAM ordinaria. No sintetiza la
  pila guest ni promete contexto CPU, ciclos o IRQ. Tampoco admite punteros a
  BIOS/MMIO como si fueran RAM. Las APIs no son intercambiables en el runtime.

La hoja relee el cursor antes y después de incrementarlo, permite solapamientos
de campos y guarda el byte antes de leer/modificar `+0x498`. No se reordena esa
secuencia ni se elimina una lectura por parecer redundante.

## Evidencia y límites

### Hoja aislada

`artifacts/a029-semantic-leaf-final.log` registra:

- **2816 casos semánticos**: r0, accesos externos ordenados y ventana RAM de
  4 KiB, excluyendo los 16 bytes de marco guest original. Cada caso comprueba
  también que añadir una lectura se detecta como diferencia.
- **256 casos de wrap hacia BIOS** quedan fuera de esta API semántica; siguen
  probados en la API de registros, no se descartan de la regresión original.
- Se mantienen **3072** casos de gates/punteros contra emitido e instrucciones,
  **448** de solapamiento actor/pila/puntero y **384** de RAM/MMIO viva con
  **64** mutaciones y **1152** controles negativos. Esas matrices no equivalen a
  comparar los registros de A029 completo.

### Composición de A029 completo

El [JSON reproducible](a029-semantic-composition-2026-10-24.json) verifica los
cuatro actores publicados por el frame 3650 de
`artifacts/arcade-runs/a029-leaf-control-20261024-02`. Se usa RAM completa de
16 MiB; no se inventa un fixture parcial para reemplazar los históricos ausentes.
El driver verifica ROM frente a identidad de sesión y los cuerpos de A029
(366 bytes) y hoja (92 bytes) en RAM frente a ROM, con tamaños del manifiesto.

| Actor | Accesos externos ordenados iguales | Diferencias RAM | Llamadas originales a la hoja |
|---|---:|---:|---:|
| `0x8c197594` | 488 | 0 | 0 |
| `0x8c198398` | 298 | 0 | 0 |
| `0x8c19919c` | 286 | 0 | 0 |
| `0x8c19bbec` | 296 | 0 | 0 |

Los cuatro retornan cero en ambos lados y ejercitan los otros siete destinos
de bridge. El verificador rechaza un acceso no RAM del original o de los
bridges del candidato; no puede llamarlo PASS sin estado de dispositivos.

**Dominio exacto:** llamadas dirigidas sobre estado capturado al final del
frame, no entradas naturales a A029. Los bytes gate `+0x281` están inicialmente
en cero en estos cuatro actores; no atribuirles cobertura natural de todas las
ramas activas de la hoja. Esa cobertura procede de la matriz aislada.

El comparador heredado excluye RAM `[0xD000,0xF000)`; traza lecturas de offset
`>=0x110000` y escrituras fuera de `[0xD000,0xE000)`. No compara contexto CPU,
ciclos ni IRQ del coordinador semántico. Se conservan los filtros, sin recortarlos
para obtener un PASS. La API semántica usa HAL de RAM; el rechazo de dispositivos
del journal no convierte ese HAL en un bus MMIO.

El driver exige una única pareja de resúmenes, retorno del proceso cero,
identidad del actor, r0 igual, cero diferencias RAM, conteos positivos iguales y
`leaf_original=0`. Tres tests con controles negativos comprueban esos criterios;
el inventario añade un cuarto test para exigir exactamente los siete puentes.

La suite completa de resolvers, reconstruida con la instrumentación final,
termina con **22001398 comparaciones, `skipped=1`**, incluidos los cinco caminos
sintéticos A029. Log: `artifacts/a029-semantic-resolvers-final.log`. El omitido
es el bloque que necesita fixture histórico real; no cuenta como cobertura.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resolvers kofxi_verify_uni_a029_leaf --parallel 3
build/recomp-win-window/kofxi_verify_uni_a029_leaf.exe decrypted/ax3201p01.fmem1.dec
tools/window-sdk/python312/python.exe scripts/kofxi/verify_a029_snapshot_composition.py artifacts/arcade-runs/a029-leaf-control-20261024-02 --verifier build/recomp-win-window/kofxi_verify_uni_resolvers.exe --rom decrypted/ax3201p01.fmem1.dec --out artifacts/a029-semantic-composition-repeat.json
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
tools/window-sdk/python312/python.exe scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --out artifacts/a029-dependencies-repeat.json
```

En Windows, importar primero `vcvars64.bat` y usar CMake de VS BuildTools si no
está en PATH. Build final: `artifacts/a029-semantic-trace-build.log`. El inventario
requiere `kofxi.cpp`, que contiene todos los cuerpos; un `kofxi_part_08.cpp`
aislado fue rechazado por faltarle dependencias, sin producir informe incompleto.

## Continuidad

El [inventario posterior](a029-dependencies-after-leaf-2026-10-24.json) mantiene
las ocho dependencias históricas y distingue los siete puentes actuales:
`082616`, `0844FC`, `0824B8`, `08258C`, `076808`, `0B1804`, `078F80`.
No se reescribe el inventario histórico ni el replay opt-in anterior.

R01 sigue abierto. Falta recuperar esos callees, componer sus recorridos y
aceptar las entradas naturales del A029 C con ABI/temporización pertinentes.
H1/H2, referencia CPU independiente y fullspeed siguen pendientes.
