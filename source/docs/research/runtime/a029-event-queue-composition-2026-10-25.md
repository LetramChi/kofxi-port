# R01 — Cola `08258C` de registros y sondas del dispatcher original

Fecha:2026-10-25. Base:`c5f3652`. Continúa el
[contrato de08258C](a029-08258c-contract-2026-10-25.md) y el caller ya integrado.
**Se compone el bucle exterior; no se recupera ni se retira0A2060.**

## Implementación

`uni_a029_08258c_regs` en `decomp/kofxi/src/uni_a029_queue_regs.c` conserva:
frame16,spill del argumento exterior sin desreferenciarlo,índice y fila guest,
contador unsigned byte217958 releído,tabla21795C stride8,argumentos originales
`r4=entry[4]` y `r5=u32(u32(entry[0])+16)`,PR0825BA,limpieza del contador y retorno0.
El poll de backedge0825A0,ciclos y temporales no se sustituyen por un bucle host
con count cacheado.15 sitios estáticos de memoria coinciden en orden/tipo/ancho/PC.

El adaptador de contexto ahora selecciona ese cuerpo y proporciona a0A2060 el
mismo Ctx vivo que antes,con SP de A029=S:entrada S-32,frame exterior S-48,
dispatcher S-204 y gate S-208. La llamada original queda explícita. No se cuenta
como retirar el bridge semántico ni como cierre del dispatcher con38 destinos
directos y una transformación indirecta. El A029 semántico conserva cinco bridges.

## Diferencial y sensibilidad del contador

Desde entorno VS `vcvars64.bat`:

```text
cmake --build build/recomp-win-window --target kofxi_boot kofxi_verify_uni_a029_082616 kofxi_study_uni_a029_event_dispatch --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --event-queue
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --event-irq
```

Salida final `artifacts/a029-event-queue-regs-final-20261025.txt`:

```text
PASS event_queue_registers=2096 guards=12560 original_dispatcher_calls=261200 count_interventions=40 byte_counts=0..255 P1_P2_alignment=1 full_ctx_cycles=1 full_ram=16777216 excluded=0 ordered_accesses=1 callee_contexts=1 whole_instructions=1 dispatcher_recovered=0
```

-2048 casos:todos los counts byte0..255 × SP P1/P2 × alineación0/2 × dos rutas
  reales del dispatcher (gate inicial de rechazo o tipoF no soportado). Owners
  válidos distintos,argumento exteriorDEADBEEF,CPU/FPU/control no triviales.
-48 casos:counts0/1/2/127/128/255 × cuatro variantes × intervención tras el
  primer retorno real a count0 o3. Son40 intervenciones efectivas;count0 no llama
  ni interviene. No se presentan como comportamiento observado de un productor.
-261200 llamadas originales a0A2060 en cada ejecución de referencia/candidato;
  no se sustituye por un stub. Se exige lista/orden/argumentos/PR/SP de todas y
  exactamente `calls+1` lecturas del contador exterior.
- Emitido extraído vs C:Ctx/ciclos completos,RAM16MiB sin excluir pila,accesos
  RAM ordenados y contexto completo en cada llamada. Tercera ejecución:
  instrucciones originales completas,sin llamadas traducidas,CPU/ciclos/RAM.
  Para intervenciones se avanza por instrucciones hasta el retorno real0825BA;
  no se modifica la CPU para saltar el dispatcher. RTS0825D8 se comprueba antes
  de normalizar solo su PC de reporte.
-12560 controles negativos:ciclos,FPUL,byte del frame,contador,valor de acceso y
  SP del primer contexto callee si existe. Cinco controles para los16 count0,
  seis para los2080 casos restantes. Restauración por journal comprobada.

`artifacts/a029-event-queue-irq-20261025.txt`:

```text
PASS event_queue_irq=432 real_deliveries=21 counts=0,1,255 entry_loop_callee_polls=1 full_ctx_cycles_ram=1 polls_callee_contexts=1
```

Counts0/1/255 × prioridades0/7/15 × máscaras0/7/15 × BLsí/no × pendingsí/no ×
deadlines nunca/0/33/50 con ciclos iniciales32. Se exige primer poll en08258C,
backedge0825A0 o entrada0A2060.21 entregas/RTE reales por System/INTC;handler
cambia r8 a0x42. Referencia/C coinciden en Ctx/ciclos,RAM completa,polls,contextos
callee,IRQ/RTE,pending e INTEVT. Gate real de rechazo;no IRQ de todas las rutas
de construcción del dispatcher ni todos los FPSCR.

Regresiones repetidas:caller60/360,IRQ108/6 y216/15,no locales180/12,resume4,
0829AC348/2088,colas previas1120/6716 e IRQ432/21. Salidas
`artifacts/a029-events-final-*-20261025.txt`;no se rebajan comparadores.

## Replay natural del caller ampliado

Control `none` y candidato `uni_a029_context_regs` comparten ejecutable SHA-256
`9b8a367524525d01578c5e4d9c8a11bbe0e9eec8913b460e059370db7a99a5af`.
Nuevas salidas:`artifacts/arcade-runs/a029-context-events-{control,candidate}-20261025-01`.
Misma receta del [lote de movimiento](a029-motion-register-composition-2026-10-25.md):
replay3651,presentación immediate,render-digests,keyframe-every3650.
Comparador sin modificar,con CSV de renders del control,`--expected-renders 3360`,
los diez counters/direcciones previos y el adicional
`--expect-counter 'kofxi C a029_context_08258c:12825' --address 0x8c08258c`;
línea exacta de selección opt-in del caller exigida.

**PASS:**3651 frames completos,20 binarios (RAM/CPU finales3650,audio,flashes
incluidos) y3360 renders iguales.08258C entra/retorna12825 veces. Contadores
previos:caller/082616/0829AC/0824B8/0B1804/079230/0844FC12825 cada uno,
082664256,08414212199,0840FA206;entradas y retornos coinciden.
Estas entradas de cola incluyen colas vacías,no12825 eventos despachados.

[JSON completo](a029-context-events-replay-2026-10-25.json), SHA-256
`703cdf65fb5fdf8c0d18dfa83c822fda4eb7c1772f8db041628286b16982dd06`.
Solo aceptación por escenario del bucle integrado;nunca default/`all`,sin
override independiente,resume C ni prueba independiente del SH-4/PVR.

## Sondas de rutas soportadas de0A2060: evidencia nueva,no C aceptado

Herramienta:`recomp/tools/study_uni_a029_event_dispatch.cpp`. Ejecuta solamente
instrucciones originales con RAM histórica,actor197594,CPU/SP/descriptor
construidos y gate inicial abierto explícitamente. No son capturas naturales.
Se escanean256 descriptores:tipos0..7 × índices0..31. Cada sonda parte de RAM
fresca y registra resultado,PC,instrucciones,profundidad observada,bytes escritos,
faults/primera dirección,accesos a dispositivos,targets del inventario alcanzados
y transformación indirecta/contexto. Límite100000 llamadas de paso (delay slots
pueden hacer que el total de instrucciones sea mayor). No se omiten fallos/límites.

```text
build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --scan
build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --scan --system
build\recomp-win-window\kofxi_study_uni_a029_event_dispatch.exe artifacts\a029-082616-entry-20261025.ram --scan --system-g2
```

| Entorno | No rechazo limpio | Rechazo limpio | Limitadas | Faults | Targets del inventario alcanzados |
|---|---:|---:|---:|---:|---:|
| DcMemory aislada |0|84|46|126|23|
| System con dispositivos core reales en reset |68|84|46|58|30|
| System + G2Dma real en reset |71|84|51|50|30|

**Hallazgo:**94 primeras faltas de la sonda aislada son lecturas TMU
`FFD8000C` en `timer_get_ticks` (`021DFE`,lectura021E02). System aporta el TMU
real y avanza scheduler en accesos a dispositivo;no se devuelve un valor stub.
Las otras32 primeras faltas aisladas son G2 `A05F7818`. Con System se observan
40 faltas iniciales en7818 y18 en781C. El perfil adicional mapea la clase
G2Dma real del runtime (`005F7800..7900`),sin RegisterFile ni callback sintético.
Los50 faults restantes de ese perfil se detienen en `A05F688C` (Holly FFST);
51 rutas siguen limitadas. No se ignoran ni se declaran exitosas.

Ejemplos reproducibles en System:descriptor0100 retorna0E,3151 instrucciones,
frame observado216 bytes,393 bytes escritos/284 fuera de pila,4 accesos a
dispositivo,sin faults;0206 retorna2,25854 instrucciones,frame464,813 bytes
escritos/499 fuera de pila,un acceso a dispositivo. Tipo5 `0505` llega al callback
original0A14A0 y retorna0E. `050D` modifica el contexto por el puntero al frame
a19BBEC pero alcanza el límite:el cambio no es prueba de terminación.

En el perfil G2 los71 retornos no rechazados se reparten por tipo:
0=0,1=15,2=5,3=5,4=0,5=24,6=11,7=11. «No rechazo» significa retorno distinto
deFFFF_FFFF,sin faults/error y con SP/PR/r8 restaurados;**no demuestra por sí
solo publicación correcta de un objeto ni equivalencia de sus consumidores**.
Los30 targets son direcciones del inventario visitadas en toda la ejecución,
incluidos posibles callees anidados,no30 sitios directos nuevos del dispatcher.

Un primer intento de sondeo reusaba Stats acumuladas con max_instructions=1 y
quedaba en2062. Se rechazó esa salida:ahora cada paso usa Stats frescas y acumula
solo el total informativo. Ningún resultado de ese intento cuenta como cobertura.

Evidencia completa de768 sondas (tres perfiles),incluidos fallos y límites:
[JSON de sondas](a029-event-dispatch-probes-2026-10-25.json), SHA-256
`148ac4031d7f06e7dfcfd4fcb06dde4727154ce5629f5797dc67e87f8f874865`.
Generador/verificación de integridad:

```text
python scripts/kofxi/summarize_event_dispatch_scan.py artifacts/a029-event-dispatch-scan-20261025.txt artifacts/a029-event-dispatch-system-scan-20261025.txt --g2 artifacts/a029-event-dispatch-system-g2-scan-20261025.txt --snapshot artifacts/a029-082616-entry-20261025.ram --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --out docs/research/runtime/a029-event-dispatch-probes-2026-10-25.json
```

Snapshot SHA-256 `a9ef445c7a1900cba292a5738ccc6c4395843594ac5807235b791c78c3eb5f04`;
emitido `acf31e67e70827430bca882940d1a92935cfe7ad92f84c9a442631df7ee7d7f5`.
No se publican ROM ni snapshots privados. Dispositivos en reset no equivalen
al estado capturado de hardware;FPSCR de las sondas es0. No son diferenciales C.

## Puertas y continuación

- [x] Bucle de registros completo,15 sitios y2096/12560 diferenciales.
- [x] IRQ del bucle/callee real,432/21;regresiones previas y replay con finales.
- [x] Cierre original explícito,sin contar traslado de callback como retirada.
- [x] Rutas exitosas candidatas del dispatcher con dispositivos reales,fallos y
  límites retenidos;no aceptación artificial de lo que no termina.
- [ ] Recuperación/frame/FPU/ciclos/IRQ completos de0A2060 y sus dependencias.
- [ ] Alineación de dispositivos/capturas para sus rutas restantes,PR1/resume C,
  cobertura natural y aceptación global R01.

Auditoría de cierre del sublote:Python `test_a029*.py`16/16 (incluye tres pruebas
del parser que rechazan salidas incompletas,duplicadas o con faults ocultos),
CTest8 pasan y `dcdisc.pytest`omitida,cero fallos. Movimiento2673/18487 e IRQ576/
36 entregas/18 salidas también se repiten. Resumen regenerado:3754 direcciones,
326 cuerpos C,228 comparados,22 aceptaciones por escenario;20 direcciones con
evidencia runtime indexada. Hashes de informes/binario y `git diff --check`
verificados. La diferencia entre22 estados y20 entradas indexadas no se oculta.

Siguiente dentro de R01:recuperar0A2060 usando los contratos y fixtures anteriores,
resolver las rutas que requieren Holly/dispositivos y preservar contexto tipo5.
Después continúan076808/078F80 y el resto del cierre transitivo según el maestro.
No se cierra R01 por haber integrado un bucle que sigue llamando al dispatcher guest.
