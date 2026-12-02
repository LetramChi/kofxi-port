# Capturar y repetir una Arcade run en DreamRecomp

La herramienta `scripts/run_recomp_arcade.py` graba los dos mandos virtuales en
cada frame guest durante una partida manual. También registra escena, contador,
estado visible de ambos luchadores, PC y contexto SH-4 completo. Es útil para
seguir la ruta de selección de acción, contacto y efectos de F3.

El registro por frame (`kind=frame`) publica, por lado, el bloque `teams[]` con
`point` (miembro activo, `team+0x53`), `leader`, `size`, `human`, la tabla de
orden (`team+0x78`), los tres miembros (`chars[3]`: `char_id`/`health`/`stun`/
`guard`/`flags`, `team+0x150+slot*0x20`) y los contadores (`b1`, `b2b`, `p20..p26`),
además de `scene`, `scene_counter`, `clock_real`, `timeover`, `sel_phase`,
`order_phase`, `result{side_bits,rank,gate}` y los objetos vivos (`actors[]`).
Son los mismos campos que `scripts/flycast_ref_log.py` lee del ROM original, para
poder comparar las dos corridas con `scripts/compare_recomp_flycast_ref.py`
([EQ-01](../research/runtime/eq01-recomp-side-2026-10-19.md)).

```sh
make recomp-build
python3 scripts/run_recomp_arcade.py --record
```

Se abre DreamRecomp con el save inicial desbloqueado, una carpeta de guardado
aislada y seed RTC 1. Juega el Arcade Mode normalmente y cierra la ventana al
terminar. P1 y P2 se leen desde perfiles separados en el menú F1. Por defecto,
P2 usa I/K/J/L, U/O/P/N/M, Start con 2, coin con 6 y SERVICE/TEST con F4/F5;
también puede usar el segundo joystick conectado. Los controles se pueden
reasignar en F1 y quedan en el archivo de bindings del usuario. En `recomp-play`
normal P2 también llega al puerto B del mando Atomiswave. La carpeta nueva bajo
`artifacts/arcade-runs/` contiene `inputs.csv`, `events.ndjson`, `session.json`,
la flash inicial/final, salida del runtime, y snapshots.

La grabación en ventana tiene audio por defecto. Para grabar sin sonido:

```sh
make recomp-arcade-record ARCADE_ARGS=--no-audio
```

La sesión conserva si el mezclador estaba activo. Un replay headless de una
grabación con audio genera `replay-audio.wav` para mantener ese estado sin abrir
el dispositivo de reproducción. Las sesiones anteriores se reconocen por el
comando guardado en su metadata.

El log de inputs incluye el estado digital y analógico de P1 y los botones de
P2 por frame. Se puede repetir sin ventana y con el mismo seed, binario y flash
inicial:

```sh
python3 scripts/run_recomp_arcade.py --replay artifacts/arcade-runs/FECHA --headless
```

El replay valida que los frames sean contiguos, los valores estén en rango, la
flash inicial y las ROM descifradas coincidan con sus SHA-256. Por defecto exige
el mismo binario y restaura las opciones de instrumentación grabadas. Para
comparar una candidata C contra otro build, usa `--allow-binary-mismatch`; la
sesión replay registra los hashes de ambos builds.

Se escribe un snapshot completo de RAM al iniciar, cada 3600 frames por defecto
y cuando cambia el estado global de juego observado en `0x8C27CB64`. Cada punto
guarda también `Ctx` SH-4 (`.cpu.bin`), y el registro por frame incluye PC, PR,
registros generales, registros bancados, especiales y los bancos FR/XF como
bits. Ajusta densidad con `--keyframe-every N`; `0` desactiva los snapshots por
intervalo, pero conserva el inicial y los cambios de estado.

Estos snapshots permiten inspección y comparación de RAM/CPU. Todavía no son
savestates restaurables: el recomp no serializa scheduler, Maple, PVR, AICA,
flash y demás estado de dispositivos como una unidad. El replay vuelve a arrancar
desde el inicio con seed y flash fijados; no salta directamente a un keyframe.

La captura corre a nivel de frame del guest; no introduce pausas ni depende del
reloj de pared. Si el proceso termina de forma abrupta, los archivos de evento e
input se vacían cada 60 frames, además de los snapshots que ya se hayan escrito.
