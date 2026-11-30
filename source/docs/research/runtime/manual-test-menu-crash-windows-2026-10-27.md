# Incidente de Test Menu en Windows: crash al pulsar F3

Fecha: 2026-10-27  
Build: `build/recomp-win-window/games/kofxi/kofxi_boot.exe`  
Lanzador: `JUGAR-KOFXI-EVENTO.cmd` → `scripts/run_recomp_freeplay_windows.py --profile event-mode`

## Receta reportada

El usuario abrió el perfil Evento en Windows, probó F2 (SERVICE) y luego pulsó
F3 para entrar al Test Menu. Reporta que el ejecutable crasheó al intentar abrir
ese menú. Esta secuencia es observación del usuario; no se volvió a ejecutar el
juego durante la inspección de este incidente.

## Resultado y evidencia disponible

- El wrapper informó `Fin de la sesion: 3221225477`, equivalente a
  `0xC0000005` (violación de acceso del proceso nativo `kofxi_boot.exe`). Esto
  identifica la clase de terminación, no su causa ni la instrucción que falló.
- La captura conservada está en
  `artifacts/freeplay-windows/20261027T125722.020180Z/` (datos locales ignorados
  por Git). `launch.json` identifica el perfil `event-mode`, el binario y las
  ROM usadas; `stderr.txt` solo informa que se seleccionó el baseline traducido.
- `inputs.csv` registra SERVICE (`4096`, máscara `0x1000`) en frames 173–175,
  consistente con F2. No registra F3 (`8192`, máscara `0x2000`); por ello la
  captura no demuestra por sí sola la última entrada ni el instante exacto del
  crash. El usuario confirma que F3 fue la acción que precedió al crash.
- `events.ndjson` contiene frames 0–234 y termina en `scene=0x70201`; la última
  entrada F2 registrada no cambia esa escena. No hay `report.txt` final, lo cual
  es consistente con terminación abrupta.
- La flash de consola Evento conserva el mismo SHA-256 que el seed original:
  `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`.
  No se observó modificación de esa flash por esta ejecución. La persistencia de
  AW flash es independiente y no cambia esta conclusión.

## Estado y límites

El acceso al Test Menu por F3 en esta build Windows queda **bloqueado por un
crash reportado por el usuario**. No se concluye que F2 lo cause; solo se
confirma que F2 se intentó y quedó en el registro antes del F3 reportado. No se
conoce la dirección de excepción, stack nativo, ni si el problema está en el
menú guest, input, renderer o runtime. No se acepta cobertura del Test Menu ni
del modo Evento; hace falta investigar el crash con una captura que conserve la
entrada F3 y evidencia nativa suficiente, sin volver a pedir al usuario que
repita la prueba hasta decidir una receta segura.

## Diagnóstico aislado del capturador (27-oct)

Se hizo una prueba acotada con el mismo ejecutable, RTC seed 1, perfil de flash
inicial clonado desde el seed y flash AW inicial clonada desde la captura
original. Todas las salidas quedaron bajo
`artifacts/manual-test-menu-headless-replay-20261027T182200Z/`; no se usaron ni
modificaron los saves persistentes del usuario.

- Sin capturador, el ejecutable headless recibió `--press service@173,test@190`
  (ocho frames por entrada), llegó al límite de 300 frames y salió con código 0.
- Con capturador, el ejecutable headless reprodujo un CSV equivalente. El log
  contiene SERVICE (`0x1000`) en frames 173–180 y TEST (`0x2000`) en frames
  190–197; también llegó a 300 frames y salió con código 0.
- Ambas corridas recorrieron las escenas `0 → 0x7 → 0x70201`; la segunda no
  produjo una transición adicional al Test Menu. Por tanto esto **no** demuestra
  que el Test Menu haya funcionado: demuestra solo que esas entradas y la
  escritura del capturador no bastan para provocar el crash en el recorrido
  headless probado.
- La flash Evento persistente y el seed siguieron con SHA-256
  `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`. Las
  flash modificadas por las pruebas son copias desechables. Las dos salidas AW
  de diagnóstico conservan el hash de su copia inicial
  `1bda3481b86812bac049031d88053d58b34fe2ae26e31b6d86375592d1ddc8f9`.
- Un intento anterior de control con ventana se detuvo por timeout del host a
  los 90 s y no se contó como resultado; no completó el límite de frames.
- No hay dump `kofxi_boot.exe` ni reporte WER disponible de la sesión manual.

## Segunda ocurrencia observada en captura (27-oct, 10:04 local)

Tras el nuevo aviso del usuario de que el crash acababa de ocurrir y había
cerrado la aplicación, se encontró una captura distinta de la sesión original:
`artifacts/freeplay-windows/20261027T130416.163781Z/` (el sufijo UTC equivale
a 10:04 local). No se volvió a iniciar el juego para obtenerla.

- `launch.json` identifica `event-mode`, el mismo ejecutable Windows en modo
  ventana con VSync/audio y `returncode=3221225477` (`0xC0000005`). Conserva
  SHA-256 del ejecutable `2b914ad8…fb0ffee` y los hashes de las ROM.
- `events.ndjson` registra TEST (`input_p1=8192`, `0x2000`) en los frames
  78–81. Después, la escena continúa como `0x70201` hasta el último frame
  completo 107; el archivo termina con un registro parcial del frame 108. La
  captura corrobora que TEST/F3 llegó al runtime antes de la terminación abrupta,
  pero no fija el instante exacto ni demuestra que el menú se haya abierto.
- `launch.json` no tiene `report.txt` final; `stdout.txt` está vacío y
  `stderr.txt` solo selecciona el baseline traducido. La sesión no generó un
  dump junto a la captura.
- La copia inicial de flash AW tiene SHA-256
  `1bda3481…d1ddc8f9`, igual al seed ya usado en la investigación; la flash de
  consola inicial registra `7dff873d…db20958`. La ruta de `--dump-flash` en el
  comando apunta al save persistente `event-mode`; su timestamp disponible es
  anterior a la sesión (18-oct), sin indicio en estos datos de que se haya
  reescrito. En futuras reproducciones se debe usar una copia desechable para
  ambos saves, no esa ruta persistente.
- La búsqueda local de CrashDumps, colas/archivo WER y eventos Application,
  WerKernel y WER-Diag no encontró un dump, reporte ni evento de Windows
  atribuible a `kofxi_boot.exe` de esta ocurrencia. Los `.dmp` presentes son de
  verificadores de investigación del 24-oct, no del juego.

### Actualización del diagnóstico

La nueva sesión elimina la limitación anterior de que ninguna captura hubiese
registrado F3: ahora existe evidencia de entrada TEST en una ejecución que acabó
con el mismo código de acceso inválido. Junto con el relato del usuario, refuerza
la asociación temporal F3 → crash. No identifica la instrucción, el stack ni el
componente responsable; la última escena registrada permanece en `0x70201`, por
lo que tampoco acredita una transición completada al Test Menu. Se mantiene el
bloqueo: no pedir otra repetición manual ni iniciar partidas hasta preparar una
captura nativa controlada con saves desechables, preservación de la entrada y
stack/dirección de excepción.

### Conclusión provisional

La prueba reduce la probabilidad de que **crear/escribir** `inputs.csv` y
`events.ndjson` sea, por sí solo, la causa. No separa todavía el caso que falló:
ventana Vulkan + entrada física F3 + menú guest, ni una interacción entre
renderizado, Test Menu y captura interactiva. El camino de captura headless usa
replay CSV; no es idéntico al polling SDL de la ventana. Sigue siendo necesario
capturar la excepción nativa en una futura reproducción aislada y con saves
desechables antes de atribuir causa o declarar corregido el fallo.

## Resolución (28-oct)

El 28-oct se cumplió exactamente lo que este informe pedía: una reproducción
aislada con saves desechables, sin volver a pedir la repetición al usuario, que
capturó la excepción nativa. La causa resultó ser de presentación y no del
Test Menu guest ni del logger: `Live::present` emparejaba el tamaño de un frame
anterior con el búfer del frame actual al pasar el framebuffer guest a `2x1`, y
la copia leía fuera del vector (`0xC0000005`). El fallo se reproduce incluso sin
aplicar la entrada TEST, por lo que la asociación temporal con F3 era
correlación. Quedó corregido en `recomp/patches/0060-windows-present-source.patch`
con equivalencia guest, determinismo y regresiones en verde; el detalle está en
[la resolución del 28-oct](test-menu-crash-windows-2026-10-28.md). Este documento
se conserva como el registro del incidente tal como se observó.
