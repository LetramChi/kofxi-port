# R01 — Caller A029 de registros: primera comparación compuesta

Fecha: 2026-10-25. Base `4346677`. Continúa el requisito de implementación del
[contrato de frame](a029-082616-composition-contract-2026-10-25.md), no reabre
ni presenta de nuevo la investigación terminada como recuperación.

## Implementación

`decomp/kofxi/src/uni_a029_context_regs.c`, API `uni_a029_context_regs`, cuerpo
entry-only alternativo de `0x8C0991BE` sobre `UniSec4Regs/UniExtraMemory`.
Conserva PR/r8, sus24 bytes locales y **32 bytes totales de frame guest**;
accesos con PC/ancho y todos los sitios de llamada explícitos. No es un scratch
host ni una ampliación silenciosa del contrato de `uni_script_a029`.

El adaptador del verificador selecciona `082616/082664/0829AC` C manteniendo el
contexto guest vivo. Entra en `082616` con `SP=S-32`, PR `09922A`, sin `Ctx{}`
nuevo. El parser `082D78` y demás callees de esa cadena permanecen originales.
Los otros callees de A029 también son originales en este arnés, incluso aquellos
ya recuperados en el dominio semántico anterior: no se atribuye esta composición
a la integración de todos ellos ni se reintroducen bridges en `uni_script_a029`.

El cuerpo nuevo se transcribe completo con sus tres retornos y ciclos por bloque;
este primer test **solo** verifica el camino de retorno final0 de la RAM histórica.
Auditoría estática: los72 sitios de memoria coinciden en orden, lectura/escritura,
ancho y PC con el emitido. No es equivalencia de todas las ramas.

## Receta y resultados

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-context
```

Salida `artifacts/a029-caller-context-20261025.txt`:

```text
PASS caller_context=6 guards=36 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 instructions_cpu_ram=1 composed_082616=1 natural_acceptance=0 runtime_registered=0
```

Seis variantes de GPR/ciclos iniciales (>32 bits), SP P1/P2 y alineaciones0/2,
actor `8C197594` y contexto enlazado leído de la RAM histórica intacta. Mismo
snapshot que los informes previos; gate activo natural no obtenido. Son seis
condiciones de CPU sobre **una** RAM, no seis capturas naturales de entrada.

Referencia: A029 emitido extraído a namespace separado, que llama a082616
emitido y sus cuerpos emitidos recuperados. Candidato: caller C y cadena C.
Comparación Ctx/ciclos completos (incluida FPU/control preservados),16MiB RAM sin
excluir pila,accesos RAM ordenados y contextos por callee. Cada variante llega a
17 llamadas instrumentadas y6034 accesos; cuenta una entrada082616 y exige su
SP/PR exactos. Los seis resultados son0. Los callbacks no son stubs.

Después del undo-journal se ejecutan todas las instrucciones de A029 con
`call_translated=false`; CPU/ciclos y RAM coinciden tras comprobar RTS reportado
`099370` y normalizar solo el campo PC de reporte. No se declara hardware
independiente ni igualdad de traza fetch/literales con el emitido.

36 controles negativos = ciclos, r8, byte de frame, byte de actor, valor de acceso
y SP de contexto callee alterados por cada variante; todos detectados sin nuevos
filtros ni exclusiones. No se rebajan los comparadores anteriores. Regresión
`--0829ac` conserva348 casos/2088 controles en
`artifacts/a029-caller-context-regression-20261025.txt`.
Regresiones adicionales: Python `test_a029*.py`13/13, CTest devices/resume2/2,
resumen del manifiesto regenerado y `git diff --check` limpio. El incremento de
comparadas del resumen corresponde a esta dirección ya escrita, no una función
nueva ni una aceptación runtime.

## Estado y siguiente paso

Manifiesto: misma dirección única, alias para el cuerpo nuevo; comparación
dirigida y runtime/escenario no aceptados. No se suma otra función por el alias.
El caller semántico no se modifica y sigue con cinco bridges. No hay override
runtime ni cierre R01. El build conserva warnings preexistentes de otras fuentes;
la unidad C nueva no añade etiquetas sin uso ni casts dependientes de `long`.

Siguiente: ampliar el diferencial del caller a gates activos con datos explícitos,
ambos resultados del forwarder, retornos tempranos0/32 y bordes de coordenadas;
sembrar contextos FPU/bancos y auditar IRQ/resume antes de pensar en registro
runtime. Componer los demás cuerpos recuperados sin perder frame ni contar
callbacks originales trasladados como eliminados. La tarea de contexto de R01
**sigue en curso**: este lote no es su aceptación completa.

## Publicación solicitada

La nueva petición autoriza GitHub: los23 commits previos se publicaron sin force
push y `git ls-remote origin refs/heads/main` confirmó
`4346677bf94f33e0f78b96060cb7371ce088a754`. Los hallazgos de los cinco puentes
ya están en el repositorio. Este lote se commitea y publica con su receta y límites.
