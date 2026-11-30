# UNI 6: contrato de registros, stack y memoria

## Resultado

Se implementaron `uni_extra_scaled_pair_relative_regs` y
`uni_extra_multiply_parts_regs`, conservando instrucciones, recargas de stack,
anchos y PC de los accesos originales. La versión semántica anterior permanece
separada. No se añadió selección runtime ni se aumentaron las seis aceptaciones
por corpus.

El handler reserva 24 bytes propios, guarda r8 y PR, y llama al auxiliar desde
`8c083c8a` o `8c083cd2`. El auxiliar reserva otros 20 bytes. El consumo máximo
anidado es 44 bytes. Los ciclos del runtime son 94/96/28 para modos bajos
1/2/restantes, incluyendo los 33 ciclos del auxiliar en los modos activos.
Son cargos del runtime actual, no una medición independiente del hardware.

## Verificación ejecutada

El target `kofxi_verify_uni_extra_relative` conserva las pruebas semánticas
(151162 aritméticas y 265994 del handler) y agrega **336 casos**:

- 168 del handler y 168 del auxiliar.
- 112 con HAL RAM, 112 con puente RAM y 112 con stack/datos en un dispositivo
  MMIO de prueba. La matriz MMIO coloca conjuntamente stack, stream y destino
  en ese dispositivo; no cubre todavía todas las combinaciones mixtas.
- Registros iniciales pseudoaleatorios, modos bajos/aliases, direcciones P1/P2
  y cuatro posiciones, incluidas lecturas desde el propio stack y destino
  cercano al stack del auxiliar.
- Comparación del contexto completo, todos los 16 MiB de RAM, bytes del
  dispositivo y accesos ordenados. Los accesos por puente incluyen su PC de
  instrucción. La convención de PC de RTS del intérprete y la de destino de
  retorno de la API C se comprueban por separado.

Pasó también un caso con **dos callbacks de entrada**, antes de ambos frames
de stack. Se verifican PC, ciclos, PR y SP; el callback cambia el modo del
handler y los argumentos del auxiliar, y se comprueba que esas mutaciones
se usan después. Este caso no entrega una interrupción real.

[Logs, hashes y alcance](uni-nibble6-register-contract-2026-10-23.json).
[Contrato semántico previo](uni-nibble6-semantic-2026-10-23.md).

## Lo que falta antes del override

1. Adaptador vivo que publique/recupere contexto en los accesos y entregue IRQ
   tanto a la entrada del handler como a la del auxiliar.
2. IRQ/RTE reales en ambos puntos, plazos que vencen entre ellos, clocks de
   64 bits y retornos no locales. La propagación C de un destino de retorno
   diferente todavía no tiene aceptación contra esos escenarios.
3. Casos de MMIO mixto y mutaciones de observadores en el adaptador vivo.
4. Replay individual y compuesto con contador positivo: las 45 llamadas
   naturales disponibles aún no han ejecutado este override.

Estos resultados comparan con instrucciones originales mediante el intérprete
del runtime actual. No prueban CPU independiente ni todas las rutas UNI.
