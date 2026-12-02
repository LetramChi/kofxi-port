# Cobertura real de handlers extra de UNI

El replay Duck/Gato de 3651 frames observa los siete handlers mediante llamadas
directas e indirectas. La captura conserva los 23 campos por frame y los 19
binarios frente al control del mismo ejecutable: ocho pares RAM/CPU, WAV y flash
final/inicial AMD. No prueba fidelidad independiente de CPU ni cobertura de todos
los archivos UNI.

| Nibble | Handler | Llamadas | Modo bajo 0 | Modo bajo 1 | Modo bajo 2 |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | `8c083966` | 5228 | 19 | 2598 | 2611 |
| 2 | `8c0839e8` | 24 | 0 | 16 | 8 |
| 3 | `8c083a70` | 71 | 0 | 66 | 5 |
| 4 | `8c083afc` | 89 | 0 | 5 | 84 |
| 5 | `8c083b9c` | 13 | 0 | 9 | 4 |
| 6 | `8c083c20` | 45 | 1 | 44 | 0 |
| 7 | `8c083cf2` | 28 | 0 | 14 | 14 |

Son 5498 llamadas observadas. El nibble 5 coincide con las 13 entradas contadas
por el override en su aceptación previa. Los callers predominantes son
`8c08340a` y `8c083426`; también aparecen `8c084070`, `8c0833c4` y `8c0833e0`.
El modo 2 del nibble 6 no aparece: cero no significa rama inalcanzable.
La referencia UNI usada para preparar secciones no identifica al dueño de cada
llamada; no se atribuyen todas a Ash ni se extrapolan a los 43 UNI.

## Dos problemas corregidos en la instrumentación

1. El runner preparaba Sec4/5/10/11/19, pero el runtime requería además Sec1/2/3.
   Ahora prepara las ocho, con hashes en session.json. La captura termina bien.
2. El hook de llamadas solo estaba en `call_guest_direct`. Los despachos por
   tabla quedaron invisibles y produjeron un falso conteo cero de estos handlers.
   El parche 0050 añade el hook a `call_guest_indirect`. Una prueba dirigida
   comprueba una observación por llamada directa, indirecta e indirecta con
   override, antes del callee; sin hook el despacho sigue funcionando.

El nuevo `--uni-calls-only` evita timers y observadores RAM de la sonda completa.
Su alcance es toda la sesión, según el header, no la ventana de muestreo UNI.
El analizador exige ese header, la lista completa de destinos y un control del
mismo ejecutable. La captura antigua se conserva marcada **inválida para
cobertura**, aunque conservase estado. Sus ceros no se usan como negativos.

## Siguiente recuperación

Actualización más reciente: nibble 4 recuperado y aceptado opt-in, solo y junto
con 1/5; el siguiente cuerpo es nibble 3. La auditoría de esta tabla incorpora
cinco entradas que faltaban en el inventario, conservando pendientes sus tamaños
formales. Ver [nibble 4](uni-nibble4-integration-2026-10-23.md).

Actualización posterior: nibble 1 ya pasa su contrato dirigido y aceptación
opt-in de 5228 entradas, tanto solo como junto al nibble 5. Ver
[integración del reset](uni-nibble1-integration-2026-10-23.md). El siguiente
cuerpo de esta familia es ahora el nibble 4, seguido por el 3.

Prioridad: nibble 1, cuyo helper semántico `uni_extra_reset_channel` ya existe
y figura comparado en la cadena Ash. Revisar esa evidencia y añadir contraste
dirigido del contrato de stack/registros/ciclos, puente de memoria, IRQ y
aceptación opt-in con cobertura. Hay modos 0/1/2
observados para contrastar su integración. Después, nibbles 4 y 3; conservar
pruebas sintéticas del modo 2 del nibble 6 hasta obtener cobertura natural.
La cantidad de llamadas no equivale a porcentaje de tiempo ni a ganancia posible.

## Reproducir el análisis

```powershell
tools/window-sdk/python312/python.exe scripts/analyze_uni_extra_coverage.py artifacts/arcade-runs/uni-extra-coverage-calls-02 --reference artifacts/arcade-runs/uni-extra-coverage-control-02 --out artifacts/audit-20261022/extra-coverage-repeat.json
```

[Datos y comparación binaria](uni-extra-handler-coverage-2026-10-23.json).
[Prueba y hashes del hook](uni-guest-call-hook-fix-2026-10-23.json).
[Captura antigua invalidada](uni-extra-handler-coverage-invalid-direct-only-2026-10-23.json).
