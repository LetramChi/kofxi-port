# UNI extras 8–F: contratos recuperados

Este corte conserva los primeros contratos dirigidos. Posteriormente C/D
obtuvieron [contrato FPU e integración opt-in](uni-aux-c-d-integration-2026-10-23.md);
sus límites y aceptación actuales están en ese informe.

## C implementado

| Extra | Entrada | Payload | Efecto del canal 1 / canal 2 |
|---|---|---:|---|
| 8 | `8c083d80` | 2 | s16 en +0x40/+0x44, flag 8 |
| 9 | `8c083e0e` | 2 | s16 desplazado aritméticamente 8 a derecha en +0x28/+0x2c, flag 1 |
| A | `8c083ea4` | 4 | primer s16 ×256 en +0x18/+0x1c; segundo s16 >>8 como word en +0x58/+0x5a; flag 16 |
| B | `8c083f64` | 6 | primer s16 ×256, segundo s16 ×16; tercer s16 >>8 como word en +0x58/+0x5a; flag 16 |
| C | `8c084c14` | 0 | ningún efecto externo; conserva escrituras de stack en API de registros |
| D | `8c084c2e` | 0 | 1.0f en +0/+4; cero en +8/+12 y +16/+20; API semántica bajo FPSCR=0 |
| F | `8c084d02` | 4 | dos s16 ×4 en +8/+12 y +16/+20; no llama helpers |

Los modos bajos 1/2 seleccionan el canal; el resto no escribe destino. Los
operandos de 8/9/A/B/F se leen antes de decidir el modo, incluidos los modos
inactivos. En A/B/F se leen todos antes de cualquier escritura a destino.
Esto difiere del 6, que lee el segundo operando después de algunas escrituras.
Las rutinas mantienen los ceros y el orden de escrituras exactos, no solo los
campos resumidos en la tabla.

Hay API semántica y API de registros/stack para 8/9/A/B/C/F. D solo tiene API
semántica: su FR3 y sus accesos dependientes de FPSCR no caben en `UniSec4Regs`.
No se añadieron overrides seleccionables ni aceptaciones runtime nuevas.

## Pruebas dirigidas

`kofxi_verify_uni_late_extras` compara con las instrucciones originales mediante
el intérprete actual, sin llamar funciones traducidas:

- **1191730 casos semánticos** entre las siete entradas. Por operando se barre
  u16 completo en ambos modos activos, manteniendo los demás fijos; no es el
  producto cartesiano de todos los operandos. Incluye todos los modos bajos,
  aliases, límites de signo y 21 posiciones de solapamiento stream/destino.
- **3672 casos de registros/stack**, 612 por cada una de las seis entradas
  enteras. Incluyen HAL RAM, puente y adaptador vivo genérico, mezclas de
  RAM/MMIO para stack/stream/destino, direcciones P1/P2, lecturas del propio
  stack y destino próximo al stack. Compara contexto completo (con convenios
  de PC de retorno comprobados por separado), los 16 MiB de RAM y bytes del
  dispositivo. Las rutas con puente conservan el PC de accesos ordenados.
- **1728 casos IRQ** (288 por entrada entera), con 12 entregas reales de
  TMU IRQ/RTE por ruta y entrada: prioridad, máscara, bloqueo, pendiente,
  vencimiento y clocks de 64 bits sin evento vencido. Se comparan polls,
  contexto, RAM y pending/INTEVT. Pasan también **24 retornos no locales**,
  cuatro por entrada. El noop C usa una mutación durante su escritura de
  stack, pues no tiene una lectura externa que dispare ese observador.

Los resultados y pruebas IRQ se materializan en el
[informe con hashes](uni-late-extras-contract-2026-10-23.json). Estas pruebas
no son evidencia independiente de CPU ni aceptación por replay del juego.

## Extra E y FPU pendientes

El literal original en `8c084cec` contiene `8c095110`. El helper reconstruye
el operando como **8.8 sin signo**: byte bajo convertido a float / 256.0f,
más byte alto convertido a float. La constante 256.0f se lee de `8c09514c`.
El signo que introducen las lecturas s16 se elimina al extraer los dos bytes.
Esta descripción se limita al flujo de precisión simple con la ROM original;
no acepta otras configuraciones de FPSCR ni un literal cambiado en RAM.
E llama a ese helper antes de decidir el modo: el consumo y los efectos FPU
también ocurren en los modos que no escriben destino.

E sigue sin cuerpo C y depende de ese helper FPU. D conserva FR3 como efecto
arquitectural aunque su API semántica ya emita los bytes correctos. Para ambos
faltan estado FPU/FPUL/FPSCR, parejas FMOV, contrato de stack, polls, IRQ y
retornos. El helper usa lecturas rápidas además de accesos etiquetados; deben
mantenerse sus efectos al diseñar el puente. La llamada de E sigue clasificada
como calculada en el inventario; el valor inicial del literal no prueba que
el destino sea inmutable durante toda ejecución.

## Cobertura natural y trabajo restante

El replay existente observa 8728 llamadas al C y 464 al D. No observa llamadas
a 8/9/A/B/E/F; cero no demuestra inalcanzabilidad. Las pruebas dirigidas de
este bloque cubren semántica fuera de ese recorrido, sin inventar aceptación
runtime con contador cero. No se requiere repetir Duck/Gato.

Quedan integrar C y luego D con su contrato FPU, resolver E/helper, obtener
corpus que ejecute los otros extras y verificar las tablas primaria/noop y
los consumidores del resto de secciones UNI. La decompilación global, EQ-01,
la reconciliación de límites y fullspeed siguen abiertos.
