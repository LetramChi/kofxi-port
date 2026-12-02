# Nibble 3 de UNI: valor con signo ×256

`uni_extra_scaled_channel256` recupera `8c083a70`. Lee un s16 incluso cuando
el modo no escribe destino y devuelve 2 bytes consumidos. La variante con
registros conserva 16 bytes de stack, temporales/T, recargas y 33 sitios de
acceso con PC original. Cuentas del runtime: 41/43/21 ciclos en modos 1/2/otros.

| Modo bajo | Valor s16 ×256 | Campos limpiados | Byte de habilitación |
| --- | --- | --- | --- |
| 1 | `+0x18` | `+0x28/+0x20/+0x40/+0x34` | `+0x30=1` |
| 2 | `+0x1c` | `+0x2c/+0x24/+0x44/+0x38` | `+0x31=1` |

Esto corrige la atribución anterior del valor escalado a `+0x28/+0x2c`: esos
campos se ponen a cero. El cambio se documenta en el estudio del consumidor.

## Pruebas y aceptación

Pasan 397992 casos semánticos, 864 de registros/stack, 160 RAM/MMIO de API y
otros 160 por adaptador, callback de entrada, 288 combinaciones IRQ con 12
IRQ/RTE por ruta y cuatro retornos no locales. También pasan las suites de
los nibbles 1/4/5. [Contrato y hashes](uni-nibble3-contract-2026-10-23.json).

El replay opt-in `KOFXI_C_FUNCS=uni_extra_scaled_channel256` tiene **71 entradas
y 71 retornos**, conserva los 23 campos de 3651 frames, los 20 binarios
(ocho pares RAM/CPU, WAV y flashes) y las huellas de los 3360 renders.
[Aceptación individual](uni-nibble3-integrated-replay-2026-10-23.json).

La composición 1/3/4/5 también pasa: 5228/71/89/13 entradas y retornos con
los mismos controles. [Aceptación conjunta](uni-nibble1-3-4-5-composition-2026-10-23.json).
Siguen como opciones explícitas, fuera del arranque por defecto y de `all`.

La comparación de contexto verifica por separado el PC del RTS y el destino
de retorno de la API. El intérprete comparte helpers del runtime; falta CPU
independiente, otros escenarios, dispositivos y excepciones de acceso.

## Medición estática

Ghidra 12.1.4 decodifica un cuerpo de 134 bytes en el proyecto SH-4 aislado.
La medición de los siete handlers reduce los tamaños pendientes del inventario
a tres. La unión global con el proyecto histórico sigue por reconciliar.
Ver [medición y alcance](uni-extra-ghidra-bodies-2026-10-23.md).
