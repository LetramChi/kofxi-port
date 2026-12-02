# R01 — Recurso `003A`: primer helper `0x8C0BF2B8`

Base: `450101d`. El destino real del selector normal `003A` es `0C3B34`,
observado en la tabla y probado desde el dispatcher en el lote anterior.
Se recupera su primer helper obligatorio, `uni_a029_0bf2b8(actor, first, second)`.
**El handler continúa original y A029 conserva seis bridges.**

## Cadena y alcance, sin duplicar C existente

El [inventario de este corte](a029-resource-003a-inventory-2026-10-24.json)
incluye el cuerpo emitido completo del handler y sus diez destinos directos:

| Dirección | Estado anterior observado en manifiesto |
|---|---|
| `0825E4` | C y comparación: `uni_request_animation` |
| `08D170` | C; comparación sin determinar |
| `0939B0` | C sin determinar |
| `0A2060` | C sin determinar; consumidor de recursos grande, ya inventariado |
| `0B16D4` | C; comparación sin determinar; wrapper de asignación existente |
| `0B1788` | C y comparación: `uni_interp_forward_object` |
| `0BCA62` | C y comparación |
| `0BF2B8` | Recuperado y comparado en este corte |
| `0BF808` | C sin determinar |
| `0C62D6` | C sin determinar |

No volver a escribir los cuerpos ya presentes por no tener aceptación/indexación.
Las inicializaciones, servicios o callees de esos cuerpos tampoco se consideran
cerrados solo porque exista su wrapper C.

`0C3B34` lee dos words de argumentos con el cursor guest, guarda copias y llama
a `0BF2B8` con **punteros a words del marco guest**. Si el helper retorna cero,
el handler retorna cero antes de asignar el efecto. Si retorna uno, continúa
con asignación y nueve destinos adicionales según sus ramas. Por ello este
helper pertenece al camino real elegido, no a un barrido de hojas desconectadas.

El handler tiene cuerpo emitido, pero **no una entrada en el manifiesto actual**.
La herramienta ahora acepta ese caso para inventario downstream y lo marca
`manifest_record_present=false`, tamaños/estado desconocidos. No deduce tamaño
desde comentarios ni añade una frontera supuesta. El test de ausencia verifica
que desconocido no se convierta en falso/no C. El manifiesto sigue siendo un
censo de direcciones conocidas, no prueba de exhaustividad de destinos de tabla.

## Contrato RAM recuperado

- Actor cero: retorna cero, sin leer ni escribir salidas; ambas pueden ser cero.
- Actor no nulo: lee byte `actor+0x8C` y word `first`, después word `actor`.
  Guarda `actor_word + first_word` si flag bit 1 (`0x02`) está activo;
  en otro caso guarda `actor_word - first_word`, truncado a u16.
- **Relee** byte `actor+0x8C`, lee word `second`, después word `actor+2`.
  Guarda suma si flag bit 0 está activo, resta si no, truncado a u16.
- Retorna uno. No cachea el segundo gate ni los words fuente antes del primer
  store: first puede cambiar el gate, la fuente o second mediante solapamiento.

El original extiende words con signo antes de sumar/restar; en esta API se
opera en u32 y se almacena u16. Solo se observan los 16 bits bajos del resultado
(y r0 termina en uno), por lo que se conserva wrap sin overflow C con signo.
Las lecturas y escrituras se mantienen en el mismo orden.

Se admiten aliases RAM P1/P2 y salidas solapadas, no alias con spills del marco
privado guest que esta API no reproduce. No nombra una mecánica a partir de
campos sueltos; no conserva scratch registers, ciclos, IRQ ni pila del CPU vivo.

## Pruebas aisladas ejecutadas

`artifacts/a029-resource-adjust-directed.log`: **1064961 casos** contra
instrucciones de la ROM original, sin skips de dispositivo:

- 1048576: todos los 65536 valores de la primera word, segunda word complementada,
  cuatro modos y cuatro bases (`0`, `0x7FFF`, `0x8000`, `0xFFFF`). No es el
  producto cartesiano de ambas words completas, ni se presenta como tal.
- 16384: ocho layouts de salidas, P1/P2, 256 bytes de flags y cuatro extremos.
  Incluye salidas iguales, sobre las words fuente, sobre flags y stores
  no alineados que cruzan el byte de flags. La siembra puede cambiar el gate
  antes de ejecutar; se compara el estado realmente recibido por ambos lados.
- Un caso actor cero con ambas salidas cero, sin accesos externos.

Se comprueban r0, accesos externos ordenados, bytes escritos y ventana del actor.
El harness comprueba la preservación ABI del original; no implica un adaptador
CPU para el C. Pila privada excluida y lecturas trazadas con offset `>=0x110000`
siguen siendo el contrato heredado. Los stores no alineados son pruebas del
runtime/intérprete actual, no equivalencia independiente de excepciones SH-4.

La suite final pasa **24451104 comparaciones**, `skipped=1` por el bloque que
requiere fixture histórico ausente. Incluye los cinco caminos A029 y las
matrices previas de cola, records y dispatcher, sin nueva exclusión de este
helper. [Evidencia retenida](a029-resource-adjust-verification-2026-10-24.json):
stdout y hashes de código, harness, ejecutable, ROM y manifiesto.
Los tests Python de inventario/drivers pasan **11/11**, incluido el negativo
que mantiene desconocidos el tamaño y estado de un cuerpo ausente del manifiesto.

## Receta y continuidad

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resolvers --parallel 3
$env:KOFXI_VERIFY_RESOURCE_ADJUST_ONLY='1'
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
Remove-Item Env:KOFXI_VERIFY_RESOURCE_ADJUST_ONLY
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
tools/window-sdk/python312/python.exe scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --downstream-address 0x8c0c3b34 --downstream-address 0x8c0bf2b8 --out artifacts/a029-resource-003a-repeat.json
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
```

Importar `vcvars64.bat` en Windows; build en
`artifacts/a029-resource-adjust-build.log`. El modo dirigido ejecuta también
las matrices previas de cola y records antes de terminar.

Próximo: completar la composición de `0C3B34`, reutilizar sus callees ya C y
recuperar/verificar los restantes. Sus words de salida están en el marco guest:
resolver ese contrato al integrarlo, no pasarlas como valores sin conservar
los efectos del helper. No hay override ni aceptación natural nueva. R01 sigue
abierto, al igual que H1/H2 y equivalencia/performance/plataformas.
