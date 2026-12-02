# UNI 6: adaptador vivo, IRQ y aceptación del replay

## Cambios

`uni_extra_scaled_pair_relative` puede seleccionarse explícitamente mediante
`KOFXI_C_FUNCS`; no se incluye por defecto ni en `all`. El adaptador publica
los registros y ciclos antes de los accesos y recupera las mutaciones del
contexto. La llamada anidada usa `call_guest_direct`, conserva su hook y ejecuta
el auxiliar C con su propio poll de entrada. Los retornos no locales se
propagan mediante el mecanismo del runtime.

## Oráculos y diferencia detectada

La semántica y el contrato de registros/memoria se comparan con instrucciones
originales interpretadas. Para un plazo que vence entre handler y auxiliar,
el intérprete de desarrollo y el cuerpo recompilado tienen calendarios de
poll distintos: en el caso dirigido, el primero consulta en `8c083c8e`, ciclo
117, y el segundo en `8c0840fa`, ciclo 84 (entrada inicial en ciclo 32).

Por ello la matriz de IRQ anidada compara el adaptador con **los cuerpos
recompilados originales**, copiados sin cambios de instrucciones a un fixture
de prueba. `scripts/kofxi/check_uni_relative_fixture.py` verifica ambos cuerpos
y el hash del archivo generado de origen. La diferencia no se oculta relajando
la comparación de polls. No se ha determinado aquí qué calendario coincide
con hardware/Flycast: esa pregunta sigue en EQ-01.

## Evidencia ejecutada

- 151162 casos aritméticos y 265994 semánticos del handler conservados.
- 1904 casos de registros/stack/RAM/MMIO, ampliados a adaptador vivo y mezclas
  entre memoria normal y dispositivo; compara contexto, todos los 16 MiB,
  bytes del dispositivo y accesos ordenados con PC en las rutas con puente.
- 432 casos de IRQ: máscaras, prioridades, bloqueo, pendiente y vencimiento
  a la entrada o entre handler y auxiliar. 21 IRQ/RTE reales por ruta.
  Compara polls, contexto, RAM, pending/INTEVT y observaciones de llamadas.
- Cuatro retornos no locales del handler y dos desde el auxiliar preservan
  contexto, destino y RAM. Clocks de 64 bits se comprueban sin evento vencido.
- Dos callbacks de entrada consumen mutaciones posteriores al poll.

El detalle de cantidades finales y hashes queda en el
[contrato vivo](uni-nibble6-live-contract-2026-10-23.json).

El [replay individual](uni-nibble6-integrated-replay-2026-10-23.json) conserva
3651 frames, 20 binarios y 3360 huellas de render, con **45 entradas y retornos**.
Los binarios incluyen snapshots RAM/CPU finales, audio y flash AMD final.
La igualdad RAM cubre los snapshots guardados, no cada instrucción.

La [composición 1–7](uni-nibble1-2-3-4-5-6-7-combined-2026-10-23.json)
también conserva frames, binarios y render. Contadores de entradas/retornos:
5228/24/71/89/13/45/28, todos positivos e iguales. El auxiliar se ejecuta como
callee C del 6, sin una aceptación independiente indexada por su dirección.
Estos resultados aceptan el corpus y los casos dirigidos; no
cierran todas las rutas UNI ni prueban equivalencia independiente de CPU/PVR.

## Resto de UNI

Aunque el bloque 1–7 avanza, siguen los extras 8–F, noop, aceptación de la tabla
primaria, consumidores de las demás secciones y la reconciliación global de
cuerpos/alcanzabilidad. Las tablas completas tienen 29 destinos únicos; el
corpus solo observa 15. No se requiere una nueva partida manual Duck/Gato.
