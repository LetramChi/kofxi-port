# Pausa de B y conservación de resultados — 06-nov-2026

Trabajo detenido por petición del usuario para guardar y publicar resultados
y recuperar espacio del disco host. No hay un objetivo autónomo activo.

Estado rector: [limpieza guest y equipos](b-scene-cleanup-2026-11-06.md).
La prueba dirigida entra a combate con IDs `0,1,2/7,6,9`, 338 headers/0
inválidos y cero accesos sin mapear, sin los resets aislados anteriores.
P1 camina y provoca daño de P2 112→100. **B/D no están cerrados**: faltan
readiness sin frames fijos, confirmación completa de selección y referencia
independiente/aceptación integrada. Todo sigue opt-in.

## Evidencia pequeña publicada

- [Captura final](evidence/2026-11-06-b/cleanup-final.png), derivada de la PPM
  cuyo SHA-256 es `352091cec03b3510330e590ee4639b21c1e61e450f34bd7bf22710ad6cb2c7a0`.
- Control sin limpieza: PPM SHA-256
  `d538090579eb9ecde2d4f7364bc3289640fe70d629cb3ccacba8c40d71d1e8f7`;
  sin actores válidos ni headers texturados en el corte.
- Binario Vulkan de las dos corridas finales:
  `f58aec9fe926975ea184c70138648abbc864a9d34942ad86ff37e34604fcceb3`.
- Binario headless:
  `f76979d9890b4bb91c4e27a6e5e6d79beea0bf9c24e851b9b580f5b834fd8548`.
- Verificación del lote: 51 tests Python, 8/8 CTest; target launch profile
  6 casos/87 assertions. Ambos builds PASS, no se afirma ausencia de warnings.

El código, tests, parches propios e informes se versionan. Los dumps guest,
replays y trazas voluminosas **no se suben a Git**: siguen siendo evidencia
local, no un respaldo remoto completo. No se incluyen ROMs ni saves.

## Limpieza autorizada, después de commit/push

Alcance limitado a estas carpetas de experimentos de la sesión:

```text
artifacts/modes-perf/20261106-ta-origin/
artifacts/modes-perf/20261106-b-resource-register/
artifacts/modes-perf/20261106-b-character-init/
artifacts/modes-perf/20261106-b-ram-arena/
artifacts/modes-perf/20261106-b-scene-cleanup/
```

Se pueden retirar `replay/keyframe-*.ram` intermedios, conservando recetas,
inputs/eventos y dumps finales. Otros `.ram`, `.ndjson` y `.ppm` se pueden
comprimir sin pérdida a `.gz`, validando el hash al descomprimir **antes** de
retirar el original. Los finales de control/cleanup y el replay dirigido final
se conservan sin comprimir para facilitar la reanudación. No se eliminan
carpetas completas, ROMs, saves, builds ni históricos ajenos a este alcance.

El manifiesto local de limpieza guardará rutas, tamaños y hashes, y distinguirá
archivos descartados de originales recuperables desde `.gz`. Los informes
anteriores conservan los nombres originales como históricos; un archivo
comprimido se consulta descomprimiendo su `.gz` correspondiente.

### Limpieza ejecutada y auditada

Después de publicar el commit `dabbdc0` en `origin/main`:

- Retirados **57 snapshots intermedios de replay**.
- Comprimidos sin pérdida **232 archivos**, con SHA-256 del contenido
  descomprimido verificado antes de retirar cada original y otra vez al terminar.
- Otros dos archivos se conservaron porque comprimirlos no ahorraba espacio.
- Recuperados **1 954 415 574 bytes** (1,95 GB decimales; 1,82 GiB).
- Espacio libre medido por el sistema de archivos: **889 524 224 →
  2 856 767 488 bytes** al terminar. Puede fluctuar por actividad del sistema.
- Se comprobaron los cuatro runs finales de control/cleanup/neutral/input:
  dump de 16 MiB, traza TA y PPM originales intactos. También se mantuvieron
  sin comprimir los controles gráficos anteriores especificados en el plan local.

Manifiesto local:
`artifacts/modes-perf/20261106-b-scene-cleanup/disk-cleanup-manifest.json`,
SHA-256 `d695fa8062125c49473cc02eb9c29118b0f311569c86202ee6f43764c10e74ce`.
El plan y journal de operaciones están junto al manifiesto. **No se suben los
artefactos pesados a Git**; esta publicación guarda el código y la evidencia
pequeña, no garantiza recuperación remota de todos los dumps locales.

Verificación antes del primer commit: nuevamente **51 Python y 8/8 CTest PASS**.
La limpieza no modifica fuentes ni binarios, y no se lanzan más experimentos.

Para retomar: leer el plan maestro, luego el informe de limpieza guest; no
repetir el experimento de entrada 6000 como si fuera una frontera válida.
