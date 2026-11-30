# UNI: extras 2 y 7, contratos e integración

## Resultado

Ambos C están disponibles mediante selección explícita `KOFXI_C_FUNCS`;
no se activan por defecto ni mediante `all`.

| Nibble | Entrada | C | Operando y destino | Flag |
|---|---|---|---|---|
| 2 | `8c0839e8` | `uni_extra_raw_channel16` | s16 crudo en +0x28/+0x2c | 1 |
| 7 | `8c083cf2` | `uni_extra_flag4_channel16` | s16 crudo en +0x40/+0x44 | 4 |

El modo bajo 1/2 selecciona el canal. Ambos leen el operando incluso en otros
modos, consumen dos bytes y mantienen un frame de stack de 12 bytes con una
escritura de operando de **16 bits**. El 7 guarda el cursor avanzado antes de
leer el operando. El 2 limpia +0x18/+0x20/+0x40/+0x34 o el canal correspondiente;
el 7 limpia +0x28/+0x18/+0x20/+0x34 o el canal correspondiente.

Los ciclos del runtime son 40/42/21 para el 2 y 43/45/24 para el 7
(modo 1, modo 2 y restantes). Los 33/34 sitios de acceso conservan PC de
instrucción. El puente ahora conserva también las escrituras de 16 bits.

## Evidencia

- [Contrato 2](uni-nibble2-contract-2026-10-23.json) y
  [contrato 7](uni-nibble7-contract-2026-10-23.json): por handler, 397992 casos
  semánticos, 864 de registros/stack, 160 RAM/MMIO por API y otros 160 por
  adaptador vivo, 288 de IRQ, 12 IRQ/RTE reales por ruta y cuatro retornos no
  locales. Regresiones 1/3/4/5 conservadas. Incluyen logs y hashes de fuentes,
  ROM y ejecutables de comprobación.
- [Replay 2](uni-nibble2-integrated-replay-2026-10-23.json): 24 entradas/retornos.
- [Replay 7](uni-nibble7-integrated-replay-2026-10-23.json): 28 entradas/retornos.
- [Composición 1/2/3/4/5/7](uni-nibble1-2-3-4-5-7-combined-2026-10-23.json):
  contadores 5228/24/71/89/13/28, todos positivos y equilibrados.

Los tres replays conservan los 3651 frames, 20 archivos binarios (incluido
RAM/CPU final, audio y flash AMD final) y 3360 huellas de render. La igualdad
RAM cubre los snapshots capturados. Son regresiones del mismo runtime y del
corpus Duck/Gato, no demostración independiente de CPU ni aceptación de todas
las rutas UNI. Los handlers siguen siendo opt-in.

## Pendientes de UNI

El bloque 1–7 no agota las tablas. Las tablas originales `8c12a7e0` y
`8c12a850` tienen 32 slots y 29 destinos únicos. Ghidra midió todos: 3508
bytes, sin solapamiento mutuo. Siete direcciones faltaban en el inventario.
La llamada indirecta de `8c084c86` queda sin resolver estáticamente; las dos
llamadas directas del 6 apuntan al cuerpo histórico `8c0840fa` de 66 bytes.

Quedan el contrato e integración del 6 y su callee, los extras 8–F y la
aceptación de los handlers primarios y del noop. Los aliases primarios
0/D, 1/E y 2/F comparten destino: contar una dirección no identifica el slot.
Además siguen abiertas las demás secciones UNI y la comparación independiente
CPU/IRQ con Flycast. La unión y alcanzabilidad global históricas no se han
recalculado con las mediciones independientes.
