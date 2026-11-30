# P1 Windows script smoke check (16-nov-2026)

## Resultado

Se intentó ejecutar `scripts/windows/build.ps1` desde el host Windows con:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\windows\build.ps1
```

La primera ejecución no encontró `cmake` en el `PATH` heredado. La caché de
CMake del build antiguo identificaba las rutas de CMake/Ninja/MSVC instaladas
en Visual Studio Build Tools. Se verificaron y se repitió el script desde
`VsDevCmd.bat`, añadiendo CMake/Ninja al `PATH`. La configuración arrancó, pero
falló al aplicar la serie de parches al submódulo:

```text
Reversed (or previously applied) patch detected!
5 out of 5 hunks ignored -- saving rejects to file
render/src/vk/texture_cache.cpp.rej
No aplica el parche recomp/patches/0057-texture-trace.patch
```

La revisión fue no destructiva respecto al submódulo: `third_party/dream-recomp`
permanece limpio en `51a148c7`; CMake trabaja sobre copias en
`build/recomp-win/boot_tree_staging`. El rechazo muestra incompatibilidad entre
la serie de parches actual y la base/subconjunto de cambios producidos en ese
árbol. No se editó el parche ni se forzó su aplicación.

Comprobaciones del host:

- `python` y PowerShell están disponibles.
- CMake, Ninja y MSVC `cl` están instalados en Visual Studio 2022 Build Tools,
  pero no están en el `PATH` normal; `VsDevCmd.bat` los habilita.
- Los ocho ficheros `.dec` del ROM están presentes.
- Existe un `CMakeCache.txt` y un `kofxi_boot.exe` en `build/recomp-win`, pero
  sus fechas son del 18-oct-2026; no se consideran una build del código actual.
- La sesión `mac-p1-v2-20261114T221149` es completa como artefacto del runner,
  pero solo contiene 19.010 frames y termina al abrirse el primer combate; no
  llega a KO/resultado.

## Qué no se ejecutó

- No se ejecutó `record_p1.ps1`: requiere una persona para jugar hasta KO y
  resultado, y primero hace falta una build actual con los eventos de crédito.
- No se ejecutó `replay_p1.ps1`: el ejecutable disponible es antiguo y la única
  captura v2 no cubre el KO/resultado requerido. Correrla no cerraría el punto
  semanal de replay de la captura completa.
- No se cambió ni se reutilizó ningún artefacto de sesión.

## Siguiente paso y límites

Corregir la incompatibilidad de aplicación de `0057-texture-trace.patch` con
evidencia de la base y el patch que fallan; después volver a ejecutar
`build.ps1`, comprobar eventos de crédito y hashes por VBlank, y solo entonces
pedir la grabación manual. Las herramientas de Visual Studio deben invocarse
desde su entorno de desarrollador o añadirse al `PATH`. El hash en el callback
de VBlank (tarea 1 semanal) también debe quedar implementado antes de grabar,
para que la sesión sirva a P2. Este smoke check no es una build válida, un
replay ni una aceptación P1.

## Actualización: build Windows con ventana (16-nov-2026)

Se logró una build actual con renderer Vulkan/SDL3 en un árbol separado,
`build/recomp-win-window`, sin reemplazar la build headless de
`build/recomp-win`. Se configuró con MSVC/Ninja y:

```text
DREAM_RENDERER=ON
VULKAN_SDK=tools/window-sdk/VulkanSDK-1.4.363.0
SDL3_DIR=tools/window-sdk/SDL3/cmake
```

CMake confirmó `Vulkan backend enabled` y `SDL3 playback enabled`; `glslc`
quedó localizado en el SDK. La configuración de ventana descubrió además que
`offscreen.cpp` usa `std::clamp` sin incluir `<algorithm>`; se corrigió el
parche local `recomp/patches/0040-render-frame-digest.patch` (incluido el
contador del hunk). El link de MSVC necesitó añadir al `PATH` el directorio
`Windows Kits/10/bin/10.0.26100.0/x64` para resolver `rc.exe`. Tras esos
ajustes, `kofxi_boot` enlazó correctamente y CMake copió `SDL3.dll` junto al
ejecutable.

- Ejecutable: `build/recomp-win-window/games/kofxi/kofxi_boot.exe`
- SHA-256: `9C991E71418AE19FAE707BD048B8B04ECFA98CE150C8E30F965F98794625686F`
- `SDL3.dll`: presente junto al ejecutable.
- Build headless de referencia: sin cambios; conserva SHA-256
  `4EDCF5D98DEE9348627DD86BB0D4B906DCAE18441D5586BF8116822A8B1F8993`.
- Smoke headless anterior: 600 frames, eventos de crédito presentes y 600 filas
  de hash en `artifacts/arcade-runs/win-p1-smoke-20261116T122916`. Esos hashes
  no están alineados a VBlank.

La build con ventana está compilada, pero no se ha validado todavía su arranque
interactivo ni se ha iniciado una grabación. P1 sigue bloqueado para grabación
útil por la alineación VBlank pendiente; la captura manual hasta KO/resultado
sigue requiriendo que una persona juegue. No se ejecutó el replay Windows.

## Actualización: hash sincronizado a VBlank y smoke (16-nov-2026)

Se movió la toma de `KOFXI_STATE_HASH` del timer de scheduler (sondeo cada
200.000 ciclos) a `kofxi_state_hash_vblank`, llamado dentro de
`sys.spg.on_vblank_out` antes de las acciones host del callback. El archivo
mantiene columnas y formato, hash FNV, filtro `EVERY/FROM/TO`, y protección
contra una segunda llamada con el mismo frame. La política de selección de
frames quedó en `recomp/devices/state_hash_sampling.h` con tests C++ nuevos.

Verificación en Windows/MSVC/Ninja:

- `kofxi.state_hash_sampling`: PASS (CTest, 1/1).
- `kofxi_boot` compilado con renderer Vulkan/SDL3 ON.
- Smoke headless de 600 frames: sesión `complete`, `credit_events=true`, 600
  hashes con frames consecutivos 0–599.
- Smoke con ventana de 120 frames: sesión `complete`, `credit_events=true` y
  screenshot producido en el frame solicitado. Esto verifica arranque/render
  corto, no aceptación de juego ni grabación P1.

Artefactos locales (no versionados): `artifacts/arcade-runs/`
`win-vblank-smoke-20261116T125930` y
`win-window-smoke-20261116T130040`. Build con ventana en
`build/recomp-win-window/games/kofxi/kofxi_boot.exe`; SHA-256 después del
cambio: `CCB4157F2E1041E67D49B5DE4B13A80D455FC8D84F7DBAE3DF8C9E8B5E7EE851`.

El bloqueo técnico de hash VBlank queda resuelto para que el usuario empiece a
probar. Sigue pendiente la grabación manual completa hasta KO/resultado, la
ampliación de su `expected.json` y el replay Windows; no se hicieron en este
smoke.

## Incidente al iniciar grabación manual y corrección

Al primer intento del usuario (`win-p1-full-20261116T135753`), el script
PowerShell precreó el directorio de salida y luego el runner falló al crearlo
de nuevo (`WinError 183`, porque el runner usa `exist_ok=False`). Se quitó el
`New-Item` redundante; ahora el runner es el único que crea la carpeta, y el
nombre incluye un sufijo aleatorio corto para evitar colisiones de timestamp.
La carpeta del intento fallido se dejó intacta. El script pasó el parser de
PowerShell; falta que el usuario reintente la grabación real.

## Captura Windows hasta Shion y replay (16-nov-2026)

El usuario produjo `artifacts/arcade-runs/win-p1-full-20261116T141841-15bd9d`:
sesión v2 de 24.000 frames, modo Arcade, binario windowed SHA-256
`ccb4157f2e1041e67d49b5de4b13a80d455fc8d84f7dbae3df8c9e8b5e7ee851`,
`credit_events=true` y ancla `credit_accepted` observada en frame 5. Los
eventos cubren las transiciones de Arcade hasta la escena de pelea
`0x03020303` al frame 23.999; el usuario informa que llegó a Shion. El proceso
terminó por el límite de 24.000 frames, no por completar esa pelea, por lo que
no hay KO/resultado final de Shion y no se debe declarar P1 completa.

El primer replay llegó a 17.808 frames válidos y coincidió exactamente en
todos los campos de eventos con la grabación en 0–17.807, pero alcanzó el
timeout de 20 minutos. Durante ese intento se descubrió un bug del runner: en
replay, `KOFXI_STATE_HASH` apuntaba al `state-hash.txt` de la captura y lo abrió
en modo escritura. Ese archivo quedó sobrescrito con el prefijo del replay;
`inputs.csv`, `events.ndjson`, keyframes y demás artefactos no se sobrescribieron.
El hash parcial quedó preservado como
`replay-hash-partial-after-timeout.txt` en el directorio del primer replay.

Se corrigió el runner para redirigir hashes de replay a su propia salida; los
11 tests de `scripts.test_recomp_arcade_capture` pasan. El segundo replay
terminó 24.000 frames y los 24.000 eventos por frame coinciden campo por campo
con la grabación (sin divergencias, 0–23.999). Su hash VBlank contiene también
24.000 muestras consecutivas, frames 0–23.999. El prefijo disponible del
primer replay coincide exactamente con el hash del segundo. Como recuperación
se copió ese hash completo, sin reemplazar el archivo sobrescrito, a
`state-hash-reconstructed-from-replay.txt` junto a la sesión original; SHA-256
`4653B963F0864C2E3C58B21FE491CDD525C258F1C5B384618EF776FE687DA721`.
Debe citarse como reconstrucción por replay determinista, no como el archivo
capturado originalmente.

El límite predeterminado de `record_p1.ps1` se elevó a 48.000 frames, porque
24.000 detuvo la sesión justo al llegar al encuentro con Shion. Para completar
el ancla KO hace falta una nueva captura desde el inicio con al menos un KO
real. La inspección de los nueve cierres de combate de esta sesión muestra
`timeover=1` en todos y ningún luchador activo con salud cero; el cheat
`time10` terminó las rondas por tiempo. Se generó un `expected.json` de alcance
parcial en la carpeta de captura: el gate pasa con 6/7 anclas observadas y
`--require-complete-anchors` queda limitado únicamente por `ko_events`. El
resultado sí está observado. La captura actual sigue siendo útil como replay
Windows reproducible hasta el comienzo de Shion.

Para la repetición que busque completar la ancla KO, usar `-Cheats "cpustop"`
(sin `time10`) y jugar al menos un combate hasta KO y resultado. No hace falta
volver a jugar hasta Shion para cumplir ese ancla; hacerlo queda a elección del
usuario.

## Variante con vida baja en P2 (16-nov-2026)

Se probó sin alterar la captura fuente una variante de replay con
`KOFXI_POINT_HEALTH="2:0:1:cap"` y sin los cheats grabados (en particular, sin
`time10`). El replay terminó 24.000 frames y escribió la instrumentación en su
propio directorio: `artifacts/arcade-runs/20261116T190024.152660Z`.

El cap sí bajó la vida del punto activo de P2 a 1 y no la fijó continuamente
por debajo del objetivo. Sin embargo, la secuencia de entradas grabada no logró
quitarle esa última vida: P1 perdió a sus tres personajes, P2 seguía con vida 1
y el flujo entró en la rama de derrota en el frame 13.517 (`side_bits=1`,
`timeover=0`). La sesión llegó a ese resultado mucho antes que la captura con
`time10`, pero es una derrota de P1, no el KO favorable buscado. Por tanto,
`cap` es una alternativa técnicamente válida para bajar la vida inicial, pero
no basta con esta entrada grabada para garantizar que P1 venza.

## Cheat host `damage1xN` (16-nov-2026)

Se añadió el token opt-in `KOFXI_CHEATS=damage1` (alias de x8) y
`damage1xN` (x2..x32). En cada fin de frame el host observa la vida del punto
activo de P2; si detecta una pérdida, amplifica esa pérdida hasta N veces,
clampando a cero. La intervención usa PC 0 y no modifica la fórmula retail.
Las escrituras de `KOFXI_POINT_HEALTH` se notifican al tracker para que no se
confundan con golpes.

Verificación headless sobre las entradas de la captura original, sin `time10`,
sin `cap`, con `damage1x8` y el ejecutable windowed recompilado
(SHA-256 `f10d91929aa06d7bea94ec949b67c3d76d574bf223ceb30ddc79a128fe2f9d3e`):
`artifacts/arcade-runs/20261116T195840.586415Z`, 16.000 frames. La traza
registra pérdidas amplificadas de P2 en frames 2311, 2335, 2568, 4061, 6464,
6476 y 15904. En la primera pelea, los tres miembros de P2 llegan a vida cero;
la secuencia sale de combate al frame 9075, avanza al siguiente encuentro y
arranca la segunda pelea en frame 10510. La segunda pelea seguía en curso al
límite de 16.000. Esto demuestra que el boost permitió que la secuencia
grabada ganara el primer encuentro sin vida baja inicial ni `time10`; no prueba
P1 completo ni reemplaza una captura humana con KO/resultado.

La primera prueba combinó el boost con `2:0:1:cap` antes de excluir deltas
escritos por el host; las escrituras de cap se confundieron con daño. Ese
resultado (`20261116T195116.744933Z`) no es evidencia válida del boost y se
conserva solo como prueba descartada del diseño inicial. Tras añadir la
notificación de escrituras instrumentales, pasó el build de Windows y
`kofxi_devices_tests.exe`: 78 casos, 918.225 aserciones.

La corrección de esa interacción se comprobó además en una corrida de 3.000
frames con `2:0:1:cap` y `damage1x8`
(`artifacts/arcade-runs/20261116T201021.545974Z`): hubo tres escrituras de cap
del host y cero líneas `kofxi damage boost`, por lo que el cap ya no se cuenta
como golpe.

## Captura manual con KO y resultado (16-nov-2026)

El usuario grabó `artifacts/arcade-runs/win-p1-full-20261116T220300-78adfc`
con `damage1x8,cpustop`. La sesión está completa, tiene 3.276 frames y acepta
crédito en frame 5. En el combate, el log confirma boost sobre P2 (por ejemplo
frame 1840: HP 16→0); los eventos VBlank reflejan P2 con un miembro a cero en
ese frame. Arcade transiciona a la escena de resultado `0x03030308` en frame
2809 y al siguiente combate `0x03080302` en frame 3064. El usuario avanzó hasta
el segundo stage, así que esta evidencia cubre KO, resultado y progresión; no
hace falta otra sesión interactiva para esa ancla. El `expected.json` específico
de la captura pasa el gate estricto completo.

La sesión no tiene `host_frame_times` ni `present_profile`. Su `report.txt`
registra 54.659 s guest para 3.276 frames y 187.98 s de host, equivalente a
0.3x tiempo real en esa ejecución (aprox. 18 fps). Confirma la lentitud
percibida, pero no permite atribuirla a una causa concreta; conviene perfilar
por separado sin hash por frame antes de optimizar.

El `expected.json` de esta captura registra 9 transiciones, las 7 anclas P1 y
7 checkpoints de hash (cada 600 frames y el último). El gate estricto pasó
contra la captura. Replay Windows headless
`artifacts/arcade-runs/20261117T011736.077379Z`: sesión completa, 3.276/3.276
eventos idénticos y 3.276/3.276 líneas de hash idénticas; el gate estricto
también pasó contra el replay. El binario de replay coincide con el grabado
(SHA-256 `f10d91929aa06d7bea94ec949b67c3d76d574bf223ceb30ddc79a128fe2f9d3e`).
Esto cierra la reproducción local Windows de esta sesión, no la aceptación
multiplataforma P1: falta correrla en macOS arm64 y Linux x86-64.
Como la captura completa queda ignorada en `artifacts/` y no se puede transferir
fuera de Git, se preparó el fixture compacto versionado
`tests/data/arcade-p1-damage1x8-20261116/` (inputs, session metadata, settings
y expected gate; ~110 KB). Omite eventos, hashes por frame y otros outputs
regenerables. El fixture es una excepción acotada a la regla de no versionar
capturas completas; hace posible llevar la receta de replay a los otros hosts
usando únicamente Git.

La portabilidad local del fixture se verificó además reproduciéndolo desde su
ruta versionable (sin usar la carpeta de captura como fuente):
`artifacts/arcade-runs/20261117T012841.893088Z`. El replay completó 3.276
frames; las filas de eventos y las 3.276 líneas de hashes son idénticas a la
captura original, y el gate estricto pasa 7/7 anclas con 7 checkpoints.
