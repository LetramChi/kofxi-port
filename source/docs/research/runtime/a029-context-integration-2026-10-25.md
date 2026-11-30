# R01 — Integración opt-in de A029 con contexto guest y cadena `082616` C

Fecha: 2026-10-25. Base `f5f822e`. Este lote verifica y registra el caller de
registros y su composición `082616/082664/0829AC` en el runtime. **No modifica
el A029 semántico ni cuenta un bridge trasladado como retirado.** R01 sigue abierto.

## Adaptador de producción

`recomp/devices/uni_a029_context_abi.h` reutiliza `ExtraBridge`: publica
GPR/PR/T/MACH/MACL y ciclos en memoria/polls/calls, e importa efectos del guest.
FPU/bancos/control permanecen en el Ctx vivo. No construye scratch host ni
reinicia SP/contexto por callee. Cada cuerpo captura PR **antes** de su poll de
entrada y propaga `NonLocalReturn` si su PR final cambia, antes de continuar el
frame C padre. Los ciclos no se cuentan dos veces.

Tres targets anidados seleccionan C por `call_guest_direct`; los demás pasan por
`call_guest_indirect` a código original u override explícito ya registrado. El
parser082D78 sigue original con sus siete argumentos. El template permite al
laboratorio elegir el mecanismo de despacho hacia las mismas instrucciones
originales: no cambia su comportamiento por stubs. Todos los modos del caller
ahora prueban **este mismo header**, no solo un adaptador privado de laboratorio.

Registro exclusivo `KOFXI_C_FUNCS=uni_a029_context_regs` o dirección `0x8c0991be`.
No se activa por defecto ni por `all`. Compila los cuatro cuerpos en
`kofxi_devices`; no registra overrides independientes para las tres dependencias.
Contadores por cuerpo distinguen entrada/retorno normal de salida no local.

## IRQ de la cadena activa y retorno no local

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_a029_082616 --parallel 8
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-active-irq
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-nonlocal
build\recomp-win-window\kofxi_verify_uni_a029_082616.exe artifacts\a029-082616-entry-20261025.ram --caller-resume
```

- **216 IRQ activas /15 entregas reales**: tres prioridades × tres máscaras ×
  BLsí/no × pendingsí/no × seis deadlines. Un pilot sin IRQ mide entradas
  `082664=90`, `0829AC=212`, `082D78=417` ciclos con caller inicial32. Los otros
  deadlines son nunca,0,33. Se exige PC del **primer poll** exacto por etapa:
  `0991BE,082616,082664,0829AC,082D78`, no basta que alguna IRQ llegue al final.
- **180 casos no locales /12 salidas**: misma matriz sin etapa parser original,
  handler dirigido cambia r8 y PR a `8C00F100` antes de RTE. Se exige misma
  excepción/destino,Ctx/ciclos,RAM completa,polls,contextos callee y estado de
  INTC en referencia/candidato. No cubre cambio de PR dentro del parser original.
- **4 continuaciones internas**: capturadas tras llamadas reales en
  `09922A,09927A,099338,099368`. Registrar override de entrada no cambia el
  resume emitido. `resume_at` produce Ctx/ciclos/RAM idénticos a ese resume y
  cero reentradas al prólogo C. Un control comprueba que una llamada de entrada
  sí usa el override C por `call_guest_direct`.

El primer intento no local fue rechazado: el adaptador privado retornaba
normalmente aunque PR hubiera cambiado; la referencia emitida lanzaba salida
no local. Artefacto `a029-caller-nonlocal-initial-20261025.txt`. Se añadió la
comprobación PR y se trasladó al header de producción; **no** se normalizó ese
PC ni se excluyó el contexto. La normalización RTS de pruebas sin IRQ sigue
limitada al sitio de reporte explícitamente comprobado.

Archivos finales en `artifacts/a029-context-adapter-final-*-20261025.txt`:
`caller-routes`60/360, `caller-irq`108/6 entregas, `caller-active-irq`216/15,
`caller-nonlocal`180/12 salidas, `caller-resume`4, regresión `0829ac`348/2088 y
`frame-contract` conserva166 diferencias deliberadas sin exclusiones.

## Replay control/candidato del mismo ejecutable

```powershell
$env:KOFXI_C_FUNCS='none'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --render-digests --present-mode immediate --keyframe-every 3650 --out artifacts/arcade-runs/a029-context-control-20261025-01
$env:KOFXI_C_FUNCS='uni_a029_context_regs'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --render-digests --present-mode immediate --keyframe-every 3650 --out artifacts/arcade-runs/a029-context-candidate-20261025-01
tools/window-sdk/python312/python.exe scripts/compare_uni_override_replay.py artifacts/arcade-runs/a029-context-control-20261025-01 artifacts/arcade-runs/a029-context-candidate-20261025-01 --render-reference artifacts/arcade-runs/a029-context-control-20261025-01/render-digests.csv --expected-renders 3360 --expect-counter 'kofxi C a029_context:12825' --expect-counter 'kofxi C a029_context_082616:12825' --expect-counter 'kofxi C a029_context_082664:256' --expect-counter 'kofxi C a029_context_0829ac:12825' --address 0x8c0991be --address 0x8c082616 --address 0x8c082664 --address 0x8c0829ac --expect-log-line 'kofxi C override selected: 0x8c0991be uni_a029_context_regs (explicit opt-in)' --out docs/research/runtime/a029-context-integrated-replay-2026-10-25.json
```

Usar directorios nuevos al repetir. `--allow-binary-mismatch` permite usar el
input grabado con binario anterior, **no** mezclar ejecutables en la pareja de
comparación. SHA del ejecutable de ambos:
`ae2f352614133aafac0e931d7721908a5ba905c2fe5bc8a6ef1126449f30324d`.

[Reporte generado completo](a029-context-integrated-replay-2026-10-25.json),
SHA `d59e8b3c18d0ef6b34fb9b0f44ff269b5a0f724d6a27e587512ea3358a1f353f`:

| Cuerpo C | Entradas | Retornos |
|---|---:|---:|
| Caller0991BE |12825|12825|
|082616|12825|12825|
|082664|256|256|
|0829AC|12825|12825|

**3651 frames ×23 campos**,20 binarios (ocho pares RAM/CPU incluidos finales,
audio y flashes) y3360 huellas de render coinciden; identidad inicial igual,
sesiones completas,sin errores. El comparador permanece sin cambios. Los counts
se midieron en el candidato y se fijan en la receta para futuras regresiones;
no son un censo independiente de entradas del control.

Las256 entradas reales de082664 prueban que el gate8 activo se alcanza en este
corpus con el caller vivo. Esto amplía la evidencia previa basada en snapshots
de gate cerrado; no contradice la búsqueda histórica ni crea una captura completa
RAM/CPU de entrada activa. Tampoco identifica por sí solo cuántos helpers tuvieron
éxito o rechazo; no se afirma toda la matriz sintética observada naturalmente.

## Estado, límites y siguiente lote

Manifiesto e índice de evidencia: cuatro direcciones existentes pasan a
integradas/aceptadas en este corpus opt-in; sin nuevas funciones por alias.
El código del resume interno sigue **emitido original**, no recuperado C.
Se conserva ese límite en registro e informes, sin contar el fallback conservado
como retirada. La API semántica `uni_script_a029` mantiene cinco bridges.

Regresiones: build boot/verificador/devices/resume,Python13/13,CTest2/2. No es
aceptación global de R01,hardware/Flycast,otros personajes/inputs,PR1,alias de
pila,errores de todos los callees o todos los puntos de reanudación. Las pruebas
IRQ usan handlers/fixtures explícitos; el replay natural no identifica esos casos
de IRQ como cobertura de todas las combinaciones dirigidas.

Requisito de contexto/frame/composición082616 implementado y verificado en el
dominio anterior. Siguiente R01: componer otras dependencias ya recuperadas en
el caller de registros y avanzar por0844FC/084142 con FPU/contexto vivo, seguido
del cierre de las demás dependencias. No recuperar de nuevo leafs existentes
ni presentar un callback original renombrado como puente retirado.
