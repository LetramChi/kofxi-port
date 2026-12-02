# EQ-01 · Lado recomp preparado para la comparación KO/relevo (19 de octubre de 2026)

Avanza la parte de **recomp** de EQ-01/F4: la captura de arcade ahora publica los
mismos observables de equipo que lee la referencia del original
(`scripts/flycast_ref_log.py`), y hay un comparador de dominio que empareja las
dos corridas. Base `6839025`.

No sustituye a la comparación con el ROM original: eso sigue pendiente y
necesita una corrida del original **con los mismos inputs** (ver §5).

## 1. Lo que publica el recomp

`recomp/devices/versus.cpp`, evento `kind=frame` de la captura de arcade. Se
añadieron tres campos, sin tocar los existentes:

| Campo nuevo | Contenido | Direcciones |
|---|---|---|
| `teams[0..1]` | `point`, `leader`, `leader_byte`, `size`, `human`, `order[3]`, `chars[3]` (`char_id`/`health`/`stun`/`guard`/`flags`), `counters` (`p20`/`p22`/`p24`/`p26`/`b1`/`b2b`) | `team+0x53`, `team+0x15C+slot*0x20`, `team+0x01`, `team+0x55`, `team+0x5A`, `team+0x78`, `team+0x150+slot*0x20`, `0x27CBA4+side*0x1F8` |
| `sel_phase` | fase de la rejilla de selección | `0x18F184` |
| `order_phase` | fase del menú de orden | `0x18F1FE` |

`teams[]` es, campo a campo, el bloque que `flycast_ref_log.py:parse_block`
extrae del original (`p1`/`p2`). El recomp ya emitía `scene`, `scene_counter`,
`clock_real`, `timeover`, `result{side_bits,rank,gate}`, `counters` y los objetos
vivos (`actors[]`); lo que faltaba era la tabla de equipo por lado.

## 2. Cómo se produce el volcado comparable

Igual que las capturas de arcade de F1 (replay de `inputs.csv`), con
`--wav` para reproducir el mezclador:

```sh
D=artifacts/arcade-runs/eq01-ko-relevo
KOFXI_SAVE_DIR=$D/save KOFXI_ARCADE_CAPTURE_DIR=$D \
KOFXI_ARCADE_REPLAY_INPUTS=artifacts/arcade-runs/defeat-c1/inputs.csv \
KOFXI_ARCADE_KEYFRAME_EVERY=0 \
  build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames 11000 --flash $D/console-flash.bin --no-audio \
  --wav $D/replay-audio.wav --report $D/report.txt
```

La variante `defeat-c1` (`--inert 1:1100`) hace que P1 no ataque, así que el
combate contiene KO, relevo, derrota y el cierre `0x0308`→`0x0304`→`0x0306`.

## 3. El tramo KO→relevo→resultado, observable

En `artifacts/arcade-runs/eq01-ko-relevo/events.ndjson` (11 000 frames), con
`order=[2,0,1]` en ambos lados y salud máxima `112`:

| frame | qué pasa en `teams[0]` | escena |
|---:|---|---|
| 1540 | `point` 0→**2**, la tabla de equipo se inicializa (`health` 112) | `0x0303` |
| 4382–4398 | slot 2 baja a 0 y salta al centinela `0xFFFF` (**KO**) | `0x0303` |
| 4492 | `point` 2→**0**: entra el siguiente miembro (**relevo**) | `0x0303` |
| 6414–6416 | slot 0 a `0xFFFF` (**KO**) | `0x0303` |
| 6499 | `point` 0→**1** (**relevo**) | `0x0303` |
| 8082–8095 | slot 1 a `0xFFFF`; el equipo queda seco | `0x0303` |
| 8503 | — | `0x0308` winner |
| 9049 | — | `0x0304` `CONTINUE?` |
| 10372 | — | `0x0306` `GAME OVER` |

El centinela `0xFFFF` en `chars[].health` es la marca de miembro caído que el
comparador usa para contar KO; el `point` en `teams[]` es lo que muestra el
relevo (antes `fighters[]` solo daba la salud del miembro activo y no permitía
seguir la secuencia).

## 4. Comparador

`scripts/compare_recomp_flycast_ref.py` lee el `events.ndjson` del recomp
(`kind=frame`) y el del original (`kind=sample`), los normaliza al mismo conjunto
de observables y:

- contrasta la **cadena de escenas** (`anterior→actual` en cada cambio);
- empareja la k-ésima aparición contigua de cada escena y compara **dominio**:
  `order`, `char_id`s, `human`, `size`, líder, `gate` y `result{side_bits,rank}`;
- dentro de los tramos `0x0303` reconstruye la **secuencia de `point`** y las
  **caídas** (`health`→`0xFFFF`) por lado, que es el observable KO/relevo.

```sh
python scripts/compare_recomp_flycast_ref.py \
  artifacts/arcade-runs/eq01-ko-relevo/events.ndjson \
  artifacts/flycast-ref/<original>/events.ndjson
```

No comparte base de tiempos con el original (vblank de invitado vs. muestreo del
host), así que la comparación es de dominio, no frame a frame; el propio
comentario del módulo lo declara.

### Autocomprobación del comparador

`--self-test` traduce el registro del recomp al esquema de Flycast y lo compara
consigo mismo, para validar el *parser* y el emparejamiento sin el original:

```sh
python scripts/compare_recomp_flycast_ref.py --self-test \
  artifacts/arcade-runs/eq01-ko-relevo/events.ndjson
```

Con el volcado del §3: 12 transiciones y 12 tramos en ambos lados,
`cadena de escenas: COINCIDE`, los 12 tramos coinciden y
`P1 point [0,2,0,1] caídas [2,0,1]` en las dos copias → `dominio coincidente`.
**Es solo la autocomprobación del comparador; no acredita nada del original.**

## 5. Límites y lo que queda

- La corrida de referencia que existe (`flycast-ref/session1`) se **jugó a mano**,
  no es un replay con los mismos inputs (lo dice
  [flycast-original-ref-2026-10-18.md](flycast-original-ref-2026-10-18.md)), así
  que la comparación posible es de dominio.
- Para cerrar EQ-01 falta: (a) una corrida del original con **los mismos inputs**
  que un replay del recomp y (b) el contraste frame a frame / de tareas dentro de
  escena. El lado recomp ya está listo: publica los mismos campos y el comparador
  los empareja.
- El logger del original (`flycast_ref_log.py`) es Windows
  (`ReadProcessMemory` sobre `flycast.exe`); portarlo a Linux queda fuera de este
  avance.
