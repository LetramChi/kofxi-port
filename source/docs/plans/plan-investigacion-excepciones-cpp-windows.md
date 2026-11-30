# Investigación de costo de excepciones C++ en Windows

**Estado: fases 1–2 completadas (27-oct-2026); puerta no superada, hipótesis no
confirmada como hotspot. Fase 3 recorrida por su rama de evidencia negativa: no se
tocó el runtime.** Resultado en el
[informe de medición](../research/runtime/cpp-seh-exception-cost-measurement-2026-10-27.md)
y la [auditoría estática](../research/runtime/cpp-seh-exception-cost-static-audit-2026-10-27.md).

Este documento detalla una investigación acotada de rendimiento dentro de R05.
No cambia el orden global del proyecto, definido por el
[plan maestro](plan-maestro-decomp-port.md), ni afirma que las excepciones sean
un cuello de botella.

## Pregunta e hipótesis

¿La ejecución del runtime recompilado de KOF XI está pagando un costo relevante
por lanzamientos (`throw`) y capturas (`catch`) de excepciones C++ en una ruta
frecuente? Si es así, ¿se puede reducir ese costo sin cambiar estado guest,
ciclos, interrupciones, audio o dispositivos?

Hipótesis abiertas:

1. La mayoría de excepciones C++ solo comunican errores infrecuentes y no
   explican el tiempo de ejecución habitual.
2. Alguna ruta de fallback/error usa `throw`/`catch` repetidamente y sí pesa en
   el replay medido.
3. Una señal del profiler en `ntdll` corresponde a espera, scheduling,
   instrumentación u otro trabajo del sistema; por sí sola no prueba uso de
   excepciones ni stack unwinding.

El perfil R05 anterior muestreó IPs sin stacks: atribuyó 29,8 % a `ntdll.dll` y
19,5 % a código guest traducido. Estas muestras no identifican llamadas,
frecuencia de throws ni tiempo exclusivo; son motivación para investigar, no
evidencia causal. Véase el [informe R05](../research/runtime/r05-windows-performance-baseline-2026-10-27.md).

## Distinciones obligatorias

- **Excepción C++:** `throw`, `catch`, `_CxxThrowException` y el unwind de la ABI
  C++ de MSVC. El mecanismo de error lanzado no es equivalente al soporte de
  excepciones compilado en el binario; `/EHsc` por sí solo no implica que se
  lance una excepción por instrucción ni por frame.
- **Excepción/interrupt del guest SH-4:** trap, IRQ, RTE, fault o retorno no local
  modelado por el emulador. Puede usar nombres como “exception” sin lanzar una
  excepción C++; debe conservarse la semántica y temporalidad guest.
- **SEH/Windows:** excepciones del sistema operativo y unwind nativo. No
  atribuirlas a `throw` C++ sin call stack/evento que distinga el mecanismo.

No usar `/EHs-c-`, deshabilitar excepciones globalmente ni reemplazar fallos por
valores silenciosos como primer experimento. Cualquiera de esos cambios puede
invalidar objetos C++ o cambiar fallos que forman parte del comportamiento.

## Receta de referencia

Usar el launcher/runners existentes, con salida nueva por ejecución y saves
aislados en `artifacts/`:

1. Registrar hash del ejecutable, input, ROMs, flash inicial y configuración.
2. Repetir **dos veces, serialmente**, el mismo replay seguro y con audio
   habilitado, build Release idéntica, Immediate + linear, `scale=1`, sin
   `--unthrottled`, perfilador, depurador ni capturas en las corridas de tiempo.
3. Para una iteración corta usar un prefijo de hasta 5200 frames de
   `artifacts/freeplay-windows/20261027T040623.410322Z`; para aceptación R05 usar
   el replay completo de 65.739 frames o un corpus representativo que incluya
   Character Select, Order Select y combate. Confirmar antes el return code 0,
   evitar explícitamente F3 y no pasar `--profile` ni usar `recomp/saves/`.
4. Guardar y analizar `host-frame-times.csv` con
   `scripts/analyze_host_frame_times.py`: host total, guest/host, percentiles y
   proporción de intervalos por encima del plazo guest. No comparar números de
   un perfil instrumentado como si fueran tiempos de producción.

Esta receta mantiene como defaults del launcher libre Windows **Immediate +
linear**. VSync puede añadirse como control aparte, no mezclarse dentro de la
pareja control/candidata.

## Fases y puertas de decisión

### 1. Auditoría estática del código generado y runtime

- Buscar `throw`, `catch`, `try`, `std::exception`, `_CxxThrowException`,
  `RaiseException`, `set_terminate` y wrappers de error en el runtime, CPU SH-4,
  intérprete, memoria/dispositivos y renderer.
- Revisar los sitios encontrados con contexto y sus callers; diferenciar ruta
  de arranque, validación, fallo fatal, fallback y ruta que se ejecuta por
  instrucción/frame.
- Inspeccionar opciones CMake/MSVC (`/EHsc`, optimización, LTO si corresponde)
  y binario/mapa de la build. Registrar limitaciones de símbolos/stack.
- **Salida:** inventario fechado de sitios candidatos, semántica, frecuencia
  esperada y si pertenecen al camino observado. No cambiar código todavía.

### 2. Medición de frecuencia/costo

- Tomar primero una traza de profiler adecuada a Windows con stacks/eventos que
  permita distinguir `_CxxThrowException` y unwind C++ de SEH, espera en
  `ntdll`, scheduling y trabajo ordinario. Conservar configuración, símbolos,
  periodo y overhead.
- Si ETW/stack sampling no resuelve conteos, agregar temporalmente contadores
  diagnósticos en puntos identificados o un probe compatible con el linker; no
  instrumentar indiscriminadamente cada instrucción.
- Ejecutar el replay diagnóstico únicamente para frecuencia/callers. Hacer una
  segunda medición de tiempo con build no instrumentada y compararla con la
  referencia no instrumentada. El overhead de breakpoints, ETW, contadores y
  profiler debe quedar explicitado.
- **Puerta:** declarar hotspot solo si se observan throws/catches frecuentes en
  el camino guest y el stack/callsite explica tiempo medible frente a la
  dispersión de las corridas control. Hits aislados en errores no bastan.

### 3. Optimización condicional

Solo si se supera la puerta anterior:

- Formular un cambio local al origen identificado (por ejemplo, quitar un
  throw/catch usado como control de flujo repetido, sustituyéndolo por un
  resultado explícito si sus contratos y todos los callers quedan probados).
- No alterar el orden de ejecución guest, ciclos, polls/IRQ, lecturas/escrituras,
  efectos secundarios, mensajes ni condición de fallo observable.
- Mantener el parche separado y reversible; no combinarlo con cambios de
  renderer, audio, build flags ni otras optimizaciones.
- Si no se confirma costo relevante, no tocar el runtime: registrar evidencia
  negativa y priorizar el siguiente hotspot medido de R05.

### 4. Validación control/candidata

- Compilar el mismo preset/toolchain y guardar hashes/mapas.
- Hacer al menos dos corridas seriales de control y dos candidatas, mismas
  entradas/RTC/ROMs/flashes, modo Immediate + linear, audio habilitado y saves
  aislados. Comparar medianas y dispersión, no escoger la corrida más rápida.
- Exigir estado guest/eventos iguales frame a frame en el dominio probado,
  snapshots finales, flash final y WAV idénticos; ejecutar regresiones relevantes
  de intérprete/runtime y `git diff --check`.
- Si la mejora queda dentro de la variación, se revierte/no se conserva. Si el
  costo o fidelidad no se puede atribuir, registrar el bloqueo y dejar R05
  abierto.
- No presentar PASS de replay del mismo runtime como equivalencia SH-4
  independiente ni como aceptación global/fullspeed. Para aceptación final R05
  siguen vigentes las puertas de plazos y audio físico del plan maestro.

## Evidencia que debe dejar el informe al cerrar

Un informe fechado debe enlazar esta receta y guardar:

- hash de build, input, ROM/flash, equipo, comandos y environment;
- lista de sitios C++/SEH/guest analizados y call stacks o límites de símbolos;
- frecuencia de throws, stacks/callers, tiempo atribuido y overhead del método;
- dos o más mediciones de tiempo no instrumentadas antes/después con percentiles;
- comparaciones de guest, audio, flash, pruebas y alcance exacto;
- decisión explícita: optimización aceptada, descartada o hipótesis no confirmada.

Al cerrar o bloquear esta investigación, actualizar el plan maestro y enlazar
el informe fechado. No cambiar los estados del inventario de funciones por una
medición de rendimiento.

## Cierre (27-oct-2026)

Fase 1 ([auditoría estática](../research/runtime/cpp-seh-exception-cost-static-audit-2026-10-27.md))
y fase 2 ([medición](../research/runtime/cpp-seh-exception-cost-measurement-2026-10-27.md))
completadas. Resumen de la puerta:

- **Frecuencia (sí):** 79 363 retornos no locales en 5 200 frames (15,26/frame):
  conmutador cooperativo del kernel guest (`rts` no local y RTE), no ruta de error.
- **Tiempo medible frente a dispersión (no):** 0,53–2,87 % del host estimado
  (central 0,82–1,12 %) frente a 3,40 % de dispersión control; no separable.
- **Cambio local y reversible (no existe):** quitar el `throw` es un cambio de ABI
  del emisor sobre ≈14 976 sitios en el submódulo fijo.

Decisión: **hipótesis no confirmada como hotspot; no se toca el runtime.** R05
permanece abierto y prioriza el siguiente hotspot medido (`decode_texture` 7,43 %,
`DcMemory::write32` 7,26 %). La fase 4 no se ejecuta porque no hay candidata.
