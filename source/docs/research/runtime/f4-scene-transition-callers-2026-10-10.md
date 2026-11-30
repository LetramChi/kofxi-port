# F4: callers de transición de escena y selector candidato

Inventario estático reproducible de **36 llamadas directas** a0950CC en las 16 unidades generadas actuales. Cada callsite tiene literal r4 explícito y delay slot nop; el JSON conserva función, PC de llamada, argumento, archivo/línea, hashes y ocurrencias del puntero de función en el payload. El inventario no demuestra ejecución de los callbacks ni incluye todas las llamadas indirectas.

## Rutas que solicitan0308

| Función | PC de llamada0950CC | Ocurrencias de puntero en payload |
|---|---|---|
| 0x8C0D1BF8 | 0x8C0D1C02 | 0x8C0D2F54 |
| 0x8C0D1CAC | 0x8C0D1CB6 | 0x8C0D2F64 |
| 0x8C0D1D60 | 0x8C0D1D6A | 0x8C0CDADC, 0x8C0CDB88 |
| 0x8C0D1E14 | 0x8C0D1E1E | 0x8C0CDAEC |

Los punteros detectados **no constituyen por sí solos tablas de callbacks**: varios son literal pools de instrucciones mov.l. La inspección del código generado sí demuestra referencias como argumento r4 de llamadas a079B32/07A118; esto es evidencia estática de registro/selección de continuación, no una llamada directa al callback ni ejecución durante las capturas.

## Selector0D2EF4

La función lee byte8C3695F4 y extiende unsigned:

| Valor | Llamadas observadas en ASM |
|---|---|
| 1 | 07A118(0D1BF8), luego079B32(0D2F68, argumento original) |
| 2 | 07A118(0D1CAC), luego079B32(0D2F68, argumento original) |
| 0,3 y resto | retorna sin esas llamadas |

Callsites:0D2F18/0D2F22 y0D2F2E/0D2F38 respectivamente.0D1BF8 y0D1CAC comienzan solicitando0308. La función0D2EF4 se pasa a079B32 como continuación en0D2EC6. No se etiqueta byte3695F4 como ganador P1/P2: el significado requiere su escritor y correlación runtime.

El dispatcher0CD9C4 registra0D1D60 vía079B32 en0CDA64; también contiene otras referencias a0D1D60 y0D1E14. Las ramas/condiciones restantes requieren recuperación antes de atribuirles victoria/derrota/modo.

## Relación con las capturas

Las capturas entran al word0308 varias veces después de0303. Las cuatro funciones son candidatos compatibles con ese word, pero no hay prueba causal de cuál corrió en cada frame. No se deduce un resultado sólo de health=0/FFFF. La siguiente instrumentación debe observar byte3695F4, registro de continuación079B32 y entrada a estos callbacks alrededor de los seis límites de salud y cambios de escena ya indexados.

## Reproducción

```sh
python3 scripts/study_recomp_scene_callers.py --out docs/research/runtime/f4-scene-transition-callers-2026-10-10.json
```

Fuente de la inspección del selector/registro: `build/recomp/games/kofxi/gen/kofxi_part_12.cpp`, funciones0D2EF4/0D2E94 y0CD9C4. La interpretación de079B32/07A118 como infraestructura de tareas se apoya en las llamadas y contratos de scheduler ya estudiados; todavía no prueba política de partida ni elimina dependencias guest. F4 sigue abierto.
