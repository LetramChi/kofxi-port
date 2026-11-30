# Arnés Fightcade: primer incremento implementado, 2026-11-06

## Autorización y alcance

El usuario autorizó vaciar `artifacts/` y aprobó expresamente el contrato
OpenSpec mediante «Aprobar e implementar»: scripts Python, presupuesto
512 MiB, piloto antes de muestra de cinco y comparación fail-closed.
No autorizó commits automáticos ni instrumentación de runtimes de terceros.

Contrato: [build-fightcade-replay-harness](../../../openspec/changes/build-fightcade-replay-harness/proposal.md).
Receta portable, CLI, formato de trazas y límites:
[docs/recomp/fightcade-replays.md](../../recomp/fightcade-replays.md).
La limpieza original y pérdida de capturas históricas se documentan
[por separado](artifacts-cleanup-2026-11-06.md).

## Implementación

- `scripts/fightcade_replays.py`: `download`, `validate`, `prepare`, `run`,
  `sample`, `compare` y limpieza administrada `clean --yes`.
- Descarga identificada, tiempos/tamaños acotados, publicación exclusiva,
  captura fallida `.partial`, parser LE estricto y hashes del stream/inputs.
- Perfil nuevo y recursos verificados; ROM contrastada con el verificador
  canónico existente, commit/MD5 de estado si vienen en cabecera. Índice de
  estado local fijado por el usuario; sin cookies, scraping masivo ni bypass.
- Ejecución Dojo 6.53 macOS con recursos locales y servidor 127.0.0.1 de puerto
  efímero: no hace falta descargar otra vez la partida para repetir.
- Lógica portable Python; ejecución de Dojo sólo habilitada en macOS porque
  allí se comprobó aislamiento. Windows/Linux devuelven UNSUPPORTED en `run`.
- Presupuesto administrado 512 MiB y logs de 8 MiB. El monitor del emulador es
  best effort, no una cuota del SO; una escritura externa puede sobrepasar el
  umbral entre comprobaciones. No hay snapshots RAM/VRAM/audio por defecto.
- Muestreo offline estable por SHA-256 seed/ID, filtros, deduplicación e IDs
  obligatorios; no confunde lista elegida con corpus ejecutado.
- Comparación de trazas completas: precondiciones/identidad, anclas, inputs,
  campos y final obligatorios. No realinea ni convierte ausencias en igualdad.
  Resultado acotado por dominio y primera divergencia; `synthetic-v1` no acepta
  gameplay real. `gameplay-v1` no abarca CPU/IRQ/PVR/audio.

## TDD y controles

1. Fixtures escritos antes del script: rojo observado por ausencia del módulo.
2. Pruebas de prepare/recursos locales: rojo antes de añadir verificación de
   ROM y recursos de status/índice local.
3. Descarga real reveló que el primer buffer Dojo usa secuencia 0. Se conservó
   la captura del intento, se añadió fixture rojo y se aceptó explícitamente
   esa secuencia inicial, sin alterar inputs ni resincronizar bytes.
4. Pruebas adicionales rojas de inclusión obligatoria y `true` frente a `1`;
   implementación verde sin aceptar coerción de observables.

Controles finales de este incremento:

```sh
python3 -m unittest discover -s tests -p 'test_*replay*.py' -v
# 23/23 PASS: 19 nuevas y 4 de identidad de replay existentes.
python3 -m unittest discover -s tests
# 70/70 PASS.
openspec validate build-fightcade-replay-harness --strict --no-interactive --json
# válido, cero issues.
git diff --check
# sin errores.
```

Tests con mensajes/trazas sintéticos, socketpair y proceso falso con ruta con
espacios; no necesitan ROM ni Fightcade. Comprueban timeout vs EOF, rechazo
de truncamientos/duplicados, recursos cambiados, no sobrescritura, presupuesto,
symlinks y proceso con exit 0 que **no** produce playback PASS.

## Integración real y límites

Entorno: macOS arm64, Dojo oficial 6.53 arm64. Se regeneraron recursos de forma
temporal dentro del workspace administrado para probar el nuevo script.

La resolución HTTP con urllib encontró **403**. Un GET ordinario con curl
devolvió el redirect público 301; se aportó explícitamente mediante
`--redirect`, validando el mismo quark/juego/puerto. No se usaron cookies,
credenciales, rotación de IP ni intentos de resolver el challenge.

```sh
python3 scripts/fightcade_replays.py download 1793804014826-6269 \
  --redirect 'fcade://stream/flycast/flycast_kofxi/1793804014826-6269.2,7007' \
  --timeout 60
```

Resultado: EOF, **359310 bytes, 14880 IDs exactamente 0–14879**,
130 mensajes compatibles. SHA-256 del replay igual al piloto anterior:
`1443084540e7220fa93a1575c2e2f0fde782ef6f38c4c28ba8f66db82b19ee73`.
SHA-256 de registros de input:
`424f513ccb670257a7c89c31165ecdae6a5ee5f2df1136b53be22d54e91ef311`.
No se dedujo resultado final de sus cuatro mensajes de victoria.

Preparación real con ROM original (`8fbafb86…`), BIOS del usuario copiada,
Dojo 6.53 (`517c1338…` ejecutable) y estado del commit
`4269410e3303f8b69d2a83cd5991dcc23fea38a2` (`2359ee8d…`). El log confirma
carga de estado versión 814, 34030259 bytes descomprimidos.

`run --timeout 75` sirvió **14880/14880 frames por loopback**, terminó por el
límite a los **75,036 s**, cerrando exclusivamente su hijo (returncode -9).
El informe emitió correctamente:

```json
{
  "status": "INCOMPLETE",
  "playback_complete": false,
  "parity_status": "BLOCKED",
  "transport": {"transport_frames_sent": 14880, "transport_complete": true},
  "workspace_bytes": 288532458
}
```

**Enviar todos los inputs no prueba haberlos consumido.** En esta nueva corrida
no se capturó último frame ni estado guest; tampoco se acredita un combate
completo. El piloto anterior sí había mostrado selección/combate en ventana,
pero su evidencia histórica no convierte este smoke en una prueba por frame.

## Bloqueos que no se deben esconder

1. El [CMake del tag Dojo 6.53](https://github.com/blueminder/flycast-dojo/blob/dojo-6.53/CMakeLists.txt)
   activa `USE_LUA` sólo con `NOT APPLE AND LUA_FOUND`. El binario oficial macOS
   no ofrece por esa vía el adaptador Lua guest/final necesario. Hace falta
   una interfaz alternativa verificada o aprobar una extensión instrumentada;
   no se modificó Dojo ni dream-recomp para sortear el bloqueo.
2. Recomp no restaura el conjunto de dispositivos/scheduler del savestate Dojo.
   Sigue faltando un inicio equivalente y consumo de input alineado. Los hashes
   y banderas del formato de traza no fabrican esa evidencia.
3. El [manifiesto de candidatos](../../recomp/fightcade-replay-candidates.json)
   contiene **un** replay corto confirmado. `sample --count 5 --seed 1 --include
   1793804014826-6269` devuelve INSUFFICIENT/exit 1. Faltan cuatro enlaces
   legítimos con duración conocida y, antes de ampliar, determinismo del piloto.

Por tanto, este incremento **no** cumple aún final de replay verificable,
determinismo Flycast, muestra diferencial de cinco ni equivalencia recomp.
No cierra R04/EQ-01, no acepta funciones del inventario ni cambia prioridades.

## Retención posterior

Se ejecutó `clean --yes`: eliminó los recursos y sesiones temporales de la
integración, dejando únicamente el marker de 63 bytes. Tras verificar su
identidad y que no quedaba otro contenido, se retiraron también marker y
subdirectorio vacío. **`artifacts/` vuelve a estar completamente vacía**.
Los resultados compactos y hashes anteriores quedan aquí; no se versionan ROMs,
BIOS, estados, binarios ni capturas reales. Esto incluye los archivos de esta
nueva integración: no se deben presentar como disponibles localmente al retomar.
