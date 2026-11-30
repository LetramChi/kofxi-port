# R01 — Composición de coordinadores `076808/078F80`

Fecha: 2026-10-25. Base de implementación local posterior a `3571c6a`.
Recupera ambos coordinadores como cuerpos C entry-only y los compone únicamente
por la cadena de caller A029 opt-in ya existente. **No retira bridges del A029
semántico ni cierra R01.** Los callees de recursos, cámara, tabla y celda siguen
siendo código guest original.

## Implementación

- `decomp/kofxi/src/uni_a029_coordinator_regs.c` contiene las contrapartes de
  registros/frame de `0x8C076808` y `0x8C078F80`. Conserva el poll de entrada,
  frames y ciclos emitidos, todos los sitios/targets/PR de llamada, y el resultado
  final de `r0`; no sintetiza polls internos.
- `076808` conserva la primera llamada condicional por `(u32(actor+220)&0x300)` y
  los seis sitios ordenados a `0A5BF0`, `087CAA`, `0B1A16`, `0B1A64`, `0B1AB4`,
  `0B1B94` cuando aplica. Sus tablas indirectas quedan a cargo de los callees
  originales.
- `078F80` conserva la tabla relativa de 13 destinos de celda, el target de
  defensa para selector fuera de rango y el reset diferido `079130` después de
  procesar la celda. El comportamiento temporal selector5/timer1 se verifica en
  tres llamadas enlazadas: la celda29 permanece durante el reset y solo la
  siguiente llamada procesa selector0.
- `uni_a029_context_abi.h` compone ambos cuerpos en sus callsites existentes.
  No se registran overrides directos de los coordinadores ni se cambia el default;
  la selección de producción sigue siendo `KOFXI_C_FUNCS=uni_a029_context_regs`.
  Se conserva el dispatch emitido/resume interior.

## Diferencial aislado y caller

Fixture local `artifacts/a029-082616-entry-20261025.ram`, SHA-256
`A9EF445C7A1900CBA292A5738CCC6C4395843594AC5807235B791C78C3EB5F04`.
Fuente emitida generada `kofxi.cpp`, SHA-256
`ACF31E67E70827430BCA882940D1A92935CFE7AD92F84C9A442631DF7EE7D7F5`.

Con `DREAM_DEV_INTERPRETER=ON`, desde entorno VS `vcvars64.bat`:

```powershell
cmake --build build/recomp-win-window --target kofxi_boot kofxi_verify_uni_a029_082616 kofxi_verify_uni_a029_event_dispatch kofxi_devices --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --coordinator-076808
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --coordinator-078f80
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-routes
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-active-irq
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-nonlocal
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-resume
```

Resultados del diferencial:

| Caso | Resultado | Cobertura |
|---|---|---|
| `076808` | PASS, 1536 casos, 8448 llamadas originales | Contexto completo/ciclos, RAM16MiB, accesos ordenados, contexto de cada callee, C vs emitido e instrucciones completas CPU/RAM; guardas negativas. |
| `078F80` | PASS, 219 casos, 197 llamadas originales | 216 selector×timer×SP P1/P2 y tres llamadas temporales enlazadas; mismas comparaciones y guardas. |
| Caller integrado | PASS, 60 casos/360 guardas | 10 perfiles × seis variantes; comparación simétrica de referencia emitida contra candidato C, con coordinadores compuestos en ambos modelos correspondientes. |
| IRQ caller | PASS: 108 básicos/6 entregas, 216 activos/15 entregas | Incluye deadlines de entrada y etapas activas; las rutas no-locales pasan 180/12, y 4 resumes internos conservan implementación original. |

Un primer fallo del caller (traza índice 2754) se debió al harness: la referencia
tomaba el wrapper interpretado de instrucciones mientras la candidata componía
C. La referencia se cambió a la función emitida de los coordinadores, y el
candidato conserva los cuerpos C. No se ignoró ni normalizó la diferencia: se
repitieron las matrices caller, IRQ y resume completas y pasan.

## Replay natural del caller opt-in

Control y candidato se ejecutaron con el mismo binario
`87cca82d377288eaf981079bf155ac337e7fce54ac3345a06356f73e0dfe7c41`, fuente de
3651 frames `artifacts/freeplay-windows/20261022T225839.946421Z`; control con
`KOFXI_C_FUNCS=none`, candidato con `KOFXI_C_FUNCS=uni_a029_context_regs`.
Comparador:

```powershell
tools/window-sdk/python312/python.exe scripts/compare_uni_override_replay.py `
  artifacts/arcade-runs/a029-coordinator-control-20261025-01 `
  artifacts/arcade-runs/a029-coordinator-candidate-20261025-01 `
  --render-reference artifacts/arcade-runs/a029-coordinator-control-20261025-01/render-digests.csv `
  --expected-renders 3360 `
  --expect-counter 'kofxi C a029_context_076808:12825' `
  --expect-counter 'kofxi C a029_context_078f80:12825' `
  --address 0x8c076808 --address 0x8c078f80 `
  --expect-log-line 'kofxi C override selected: 0x8c0991be uni_a029_context_regs (explicit opt-in)' `
  --out docs/research/runtime/a029-coordinator-replay-2026-10-25.json
```

**PASS:** sesiones completas, 3651 frames y 23 campos iguales; identidad inicial
igual; 20 binarios iguales, incluidos snapshots CPU/RAM del frame3650, audio y
flashes; 3360 renders iguales. Los contadores positivos muestran 12825 entradas
y retornos reales en cada coordinador. SHA-256 del informe JSON:
`70B9C787AFF4871D7A829270B51A752EF36AFEBF5692B92A798A3FCEF992EEE2`.

## Regresiones y límites

También pasan `--caller-context`, `--caller-irq`, `--queue-regs`, `--queue-irq`,
`--event-queue`, `--caller-routes`, `--caller-active-irq`, `--caller-nonlocal`,
`--caller-resume`; `python -m pytest tests/test_a029_dependency_inventory.py -q`
(5/5); CTest (8 passed, `dcdisc.pytest` skipped por fixture/configuración).

El replay prueba ejecución natural C dentro de la selección explícita del caller,
no aceptación de overrides independientes de cada coordinador. No acredita
equivalencia SH-4/PVR independiente, todas las rutas de tablas, todas las
temporalidades de runtime, cobertura IRQ natural ni cierre transitivo. Los cinco
bridges semánticos de A029 siguen declarados: `082616`, `0844FC`, `08258C`,
`076808`, `078F80`; callees internos continúan originales. No se publican ROMs,
RAMs, saves ni directorios de replay.
