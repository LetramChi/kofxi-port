# R01 — Caller A029 compuesto: rutas dirigidas y primer control IRQ

Fecha: 2026-10-25. Base `a0be05e`. Amplía la
[primera comparación](a029-caller-context-first-comparison-2026-10-25.md), cuyo
dominio de seis casos se conserva como histórico. El cuerpo C del caller no
cambia: el lote amplía el arnés y corrige su adaptador de poll.

## Matriz de rutas

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-routes
```

60 casos = diez perfiles × seis condiciones CPU/SP:

| Perfil | Estado/resultado exigido |
|---:|---|
| 0 | RAM histórica sin editar, gate082616 cerrado; no se presupone que eso cierre el parser0829AC. |
| 1 | Fila dirigida, espera de timer, sin helper ni parser. |
| 2 | Gate8 activo, helper exitoso y parser real082D78 con sus siete argumentos. |
| 3 | Gate8+bit200: rechazo de helper y proceso, sin parser. |
| 4 | Gate8 con índice wordFFFF: helper rechazado y espera sin parser. |
| 5 | Forwarder real096792, flags18000 inicialmente activos se limpian. |
| 6 | Forwarder real096792, actor+1172 bit08000000 causa flags18000. |
| 7 | Bounds detectados por callees reales0965A4, actor+242=1: retorno temprano0. |
| 8 | Mismos bounds y actor+242=FFFF: retorno temprano32. |
| 9 | Coordenadas/base0/1/7FFF/8000/FFFE/FFFF y acumuladores7FFF/8000. |

Los perfiles1–9 preparan explícitamente fila `8CD00000`, offset relativo80000,
duración10, metadata sentinelFFFF y campos de estado, no punteros absolutos en
state+0. Los perfiles5–8 usan descriptor válido800, no OR900. En5/6 se abren
bounds a signed-word completo, márgenes0, para llegar a retorno final;7/8 usan
mínimos1,máximos7FFF y posición0 para activar flags a través de código real.
Se ponen cero velocidades/fracciones/desplazamientos y contadores de las colas
de recursos en estas entradas sintéticas. No se cambia la RAM histórica perfil0.

Las seis condiciones correlacionan GPR/ciclos>32 bits, SP P1/P2 alineación0/2,
bancos inactivos, FPUL/FR/XF y FPSCR `{0,RM1,SZ,FR,SZ|FR,DN}`. PR permanece0;
no se generaliza a PR1 ni se afirma precisión independiente del intérprete.

Cada caso compara caller emitido+cadena emitida frente a caller C+cadena
082616/082664/0829AC C: Ctx/ciclos completos,RAM16MiB sin excluir pila,accesos
RAM ordenados y contexto por callee. Se exige una entrada082616 conSP=S-32 y
PR09922A, entrada de helper según perfil, parser según preparación y ausencia
de079230 para los dos retornos tempranos. En5/6 se comprueba la **primera**
escritura a actor+624, no solo un valor final que otro callee pudiera producir.
El contador de C0829AC debe ser60: no basta activar una opción sin usar el C.

Después se ejecutan instrucciones completas `call_translated=false`, comprobando
el RTS de reporte exacto `099318`/`099324`/`099370` según perfil y normalizando
solo ese PC para CPU/ciclos/RAM. Los360 controles negativos alteran ciclos,r8,
RAM de frame y actor,valor de acceso y SP de contexto callee: todos detectados.

Salida `artifacts/a029-caller-routes-20261025.txt`:

```text
PASS caller_context=60 guards=360 profiles=10 c_0829ac_entries=60 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 composed_082616=1 natural_acceptance=0 runtime_registered=0
```

### Correcciones de fixtures antes del PASS

No se filtraron fallos ni se redujeron comparadores:

- `0x400` no pertenece a la máscara49200 del helper/proceso; el rechazo dirigido
  debe usar `0x200`. El caso fallaba su aserción de ausencia de parser.
- `descriptor=0x900` combina tipos que `08D738` rechaza, y `08D898` llama a
  `0950EE` (parada de error en095108). Con bounds que fuerzan retorno temprano
  ese fixture podía ocultar el problema; al abrirlos, el callee no retornó.
  Se usó tipo válido800 y se conservó el diagnóstico `CALLEE_NO_RETURN`, sin
  stub, SKIP ni aumento del límite para fingir validez.
- Gate cerrado082616 no implica parser cerrado: la RAM histórica sí alcanza
  el parser por0829AC. Perfil0 no se clasifica como transición activa natural.

## IRQ real: fallo detectado y corregido en el arnés

```text
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-irq
```

Sistema real de scheduler/INTC, TMU0 pendiente según caso. Handler dirigido en
`VBR+600`: `mov #0x42,r8; rte; nop`. Es código guest real que cambia r8 compartido;
no callback de resultado ni simulación de RTE. La RAM restante y el actor son
históricos, CPU/IRQ construidos. El hook registra polls y desactiva TMU0 al RTE.

El primer diferencial rechazado quedó en
`artifacts/a029-caller-irq-initial-20261025.txt`:

```text
CALLER_IRQ_CTX due=1 priority=7 mask=0 BL=0 pending=1 r8=00000042/abcdef01
FAIL A029_082616: caller IRQ differential mismatch
```

El `poll` del verificador solo publicaba ciclos/PC; el handler cambiaba Ctx pero
el `UniSec4Regs` local seguía con r8 viejo. Ahora publica GPR/PR/T/MACH/MACL antes
de `deliver_irq` e importa sus efectos después, además de preservar el contexto
FPU/control vivo del bridge. No se cambió un comparador para aceptar el fallo.
El cuerpo C del caller conserva el mismo contrato; esta corrección es del
adaptador de laboratorio, **no** una aceptación implícita de adaptador runtime.

108 = tres prioridades `{0,7,15}` × tres máscaras × BLsí/no × pendingsí/no ×
tres deadlines `{nunca,0,33}` con ciclos iniciales32. Seis entregas reales y
seis RTE. Referencia/candidato en sistemas independientes coinciden en Ctx/ciclos,
RAM completa,polls exactos,contextos de callees,contador IRQ/RTE,pending e INTEVT.
Se exige el efecto r8=42 cuando IRQ entra antes del frame A029, y su restauración
desde frame cuando se entrega después. No se compara la traza RAM ordenada del
modo IRQ; sí se conserva esa comparación completa en la matriz de rutas.

Salida `artifacts/a029-caller-irq-20261025.txt`:

```text
PASS caller_irq=108 real_deliveries=6 synthetic_handler_changes_r8=1 full_ctx_cycles_ram=1 polls_callee_contexts=1 natural_acceptance=0 runtime_registered=0
```

## Regresiones y estado

Repetidos `--caller-context`:6/36, `--0829ac`:348/2088; archivos
`a029-caller-context-regression2-20261025.txt` y
`a029-caller-routes-regression-20261025.txt` en artifacts. Python13/13,
CTest devices/resume2/2 y build de los tres targets pasan. Estados de función no
se elevan: mismo caller comparado en dominio ampliado,runtime/escenario no.
El manifiesto y tracker registran el alcance nuevo sin sumar otra dirección.

Siguen pendientes IRQ dentro del parser activo, retornos no locales/reanudación
interna y adaptación/registro runtime. No todas las ramas de callees originales
están recuperadas. El caller semántico mantiene cinco bridges, sin retirada por
traslado; R01 sigue abierto. Siguiente: extender el control IRQ/contexto a cadena
activa y contratos de retorno antes de integrar el caller opt-in, y componer
las otras dependencias recuperadas sin reintroducir originales como solución.
