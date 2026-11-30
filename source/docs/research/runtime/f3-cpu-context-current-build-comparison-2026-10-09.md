# F3: contexto CPU con matriz de inputs, ejecutable actual (2026-10-09)

## Pregunta

Completar la corrida candidata que faltaba en
`f3-cpu-context-capture-progress-2026-10-09.md`: repetir los mismos 200 frames
con selector y hojas de acción/combate C, y comparar el contexto CPU, RAM de
ambos luchadores y eventos contra una base SH-4 con el mismo ejecutable.

## Método y artefactos

Se usó `/tmp/f3-action-trace-matrix.toml`, con Ash/Oswald/Shen contra
Kim/Terry/Ryo y las mismas nueve entradas programadas. Ambas corridas usaron
el ejecutable `kofxi_boot` con SHA-256
`49cd19ff0a86ef794b2b0d227558bb8abd9962bf7735b4a59bd7dd9d6af1899b`, el
mismo escenario nativo y la flash inicial de la herramienta. La base no
habilitó overrides C; la candidata habilitó las 16 funciones listadas en su
`scenario.json`. Se activó `KOFXI_VERSUS_SAMPLE_RAM=1` en ambas.

- Base SH-4: `artifacts/versus/f3-cpu-matrix-baseline-current-2026-10-09/`
- Candidata: `artifacts/versus/f3-cpu-matrix-candidate-resume-2026-10-09/`

Cada muestra conserva PC, PR, SR, R0–R15, ciclos, `next_event`, 0x600 bytes de
cada actor y el evento de estado visible por frame.

## Resultado

- Ambas corridas completaron 200/200 frames; los 200 eventos de muestra son
  iguales.
- La RAM de Ash y Kim coincide byte a byte en las 200/200 muestras de cada
  actor. En particular, no reaparecen las diferencias aisladas de Kim en
  `+0x4B2`, `+0x4CE` o `+0x57D` que figuraban en la corrida de otro build.
- Los ciclos absolutos muestreados no son idénticos: base menos C varía entre
  −309 y +91.497 ciclos y sólo una muestra coincide exactamente. La mayoría
  de las muestras mantiene un adelanto candidato de unos 86–91 mil ciclos, sin
  que esto altere la RAM de los luchadores ni los eventos comparados.
- El contexto de CPU completo difiere en las 200 muestras, con frecuencia en
  PC/PR/registros/`next_event`. Es esperable que una ruta C no deje al SH-4 en
  el mismo punto de ejecución para una muestra tomada al cierre del frame; por
  sí solo, esto no identifica una divergencia de gameplay ni un callback
  culpable.

## Conclusión y límites

En esta matriz concreta, los overrides C preservan los eventos y el estado
completo de ambos objetos de luchador por frame. La diferencia de temporización
que queda no se acumula hasta provocar cambios observables durante estos 200
frames, pero la equivalencia de ciclos exacta sigue abierta. Esto no cierra la
selección de acciones para otras entradas/estados, ni cubre la tabla de ocho
que todavía no se activa naturalmente en la matriz.
