# Referencia del original en Flycast: selección, orden y cadena de escena (2026-10-18)

Base: `83b6dab` + cambios locales (`scripts/flycast_ref_log.py`,
`scripts/analyze_flycast_ref.py`).
Cierra la parte de **referencia original** de ORD-01/F2 y aporta el primer tramo
de EQ-01/F4: una ejecución del ROM original en Flycast Dojo leyendo la RAM del
SH-4 desde el proceso, con las **mismas direcciones guest** que usa el recomp.

No es un replay con los mismos inputs ni una placa Atomiswave: es una corrida
jugada a mano con la que se contrastan códigos de escena, tabla de orden y
banderas de resultado. Los volcados de RAM quedan en
`artifacts/flycast-ref/session1/` (ignorados por Git).

## 1. Instrumento

`scripts/flycast_ref_log.py` adjunta a `flycast.exe` (Windows) con
`ReadProcessMemory`, localiza la base de los 16 MB de RAM del SH-4 por la firma
de la imagen del juego (32 bytes en guest `0x10FF50`) y registra a ~60 Hz:

- `scene` (`0x27CB64`, u32 `(anterior<<16)|actual`), `scene_counter`, `clock`;
- `result{side_bits,rank}` (`0x27CA8A` u16, `0x27CA9C` u8), `gate` (`0x369E19`);
- fases `sel_phase` (`0x18F184`) y `order_phase` (`0x18F1FE`);
- por lado: `point`(`+0x53`, el miembro activo; **corregido el 19 de octubre**,
  antes leía `+0x03`, que el programa no referencia — ver
  [ord01-cierre-point](ord01-cierre-point-2026-10-19.md)), `size`(`+0x55`),
  `human`(`+0x5A`), tabla de orden (`+0x78`), personajes/`flags`/`hp`
  (`+0x150`/`+0x15C`/`+0x154`), contadores (`+0x20..+0x26`, `b1`, `b2b`).

Salida: `events.ndjson` (una línea por muestra), transiciones por stdout y, con
`--dump-ram-on-scene`, un volcado de 16 MB por cambio de escena.

```sh
# Flycast Dojo abierto con kofxi.zip cargado, en Windows:
python scripts/flycast_ref_log.py --seconds 900 --dump-ram-on-scene \
  --out artifacts/flycast-ref/session1
python scripts/analyze_flycast_ref.py artifacts/flycast-ref/session1/events.ndjson
# Modo offline (valida el parseo sobre un volcado de 16 MB):
python scripts/flycast_ref_log.py --snapshot memorysnapshots/snapshots/char_select_ash.bin
```

Corrida analizada: `artifacts/flycast-ref/session1/events.ndjson`, **45 721
muestras**, 0.00–760.12 s, intervalo 16 ms. Base host de RAM
`0x7ff464930000`; los offsets citados son guest.

## 2. Cadena de escena del original

La cadena mezcla pantallas de la BIOS Atomiswave (`0x01xx`) y del juego
(`0x02xx`/`0x03xx`). Tras insertar crédito, la corrida de arcade es:

| t (s) | escena | lectura |
|---:|---|---|
| 27.7 / 38.2–38.3 / 51.1 / 82.4–82.5 / 90.6 | `0x0103`, `0x0000→02→04`, `0x0100`, `0x0008→0104`, `0x0102` | arranque y bucle de atracción de la BIOS (se repite 3×) |
| 253.6 | `0x0100 → 0x0201` | primer crédito: entra el juego |
| 254.5 | `0x0201 → 0x0300` | arranque/copyright → **`0x0300` durante 28.4 s** |
| 282.9 | `0x0300 → 0x0301` | selección de personaje |
| 286.5 | `0x0301 → 0x0302` | preparación (LEADER SELECT / VS / ORDER SELECT) |
| 304.0 | `0x0302 → 0x0303` | **combate 1** |
| 406.9 | `0x0303 → 0x0308` | winner 1 |
| 410.8 | `0x0308 → 0x0302` | ORDER SELECT |
| 429.4 | `0x0302 → 0x0303` | **combate 2** |
| 529.6 | `0x0303 → 0x0308` | winner 2 |
| 533.8 | `0x0308 → 0x0302` | ORDER SELECT |
| 543.2 | `0x0302 → 0x0303` | **combate 3** |
| 649.7 | `0x0303 → 0x0308` | winner 3 |
| 653.6 | `0x0308 → 0x030A` | `HERE COMES A NEW CHALLENGER` |
| 657.4 | `0x030A → 0x0302` | ORDER SELECT |
| 666.5 | `0x0302 → 0x0303` | **combate 4** |
| 753.7 | `0x0303 → 0x0308` | winner 4 |
| 760.0 | `0x0000` | reinicio de la BIOS (fin de la captura) |

Las duraciones de `0x0302` son 17.5 s, 18.6 s, 9.4 s y 9.1 s; todas terminan en
`0x0303`. La secuencia `0x0302 → 0x0303` entre combates **es** el ORDER SELECT
entrando en combate, igual que en el recomp (replay de control A:
`0x0308`@5870, `0x0302`@6238, `0x0303`@6786, `0x0308`@12792, `0x0303`@13702,
`0x0308`@19570, `0x030A`@19845, `0x0302`@20078, `0x0303`@20653, `0x0308`@26992).
La misma cadena, sin `0x0307` ni `0x030C`, porque el jugador ganó todos los
combates.

## 3. Menú de orden: CAB y CBA sí entran en combate

El jugador pulsó órdenes distintas antes de cada combate. La tabla de orden
(`team+0x78`) empieza en `255,255,255` y cada pulsación **añade** al final el
miembro de su botón (A/B/C = slots 0/1/2), como describía F2:

```
286.50s  order=[255,255,255]
301.27s  order=[  2,255,255]   <- primer botón (C)
301.46s  order=[  2,  0,255]   <- segundo (A)
301.63s  order=[  2,  0,  1]   <- tercero (B)
```

| # | t (s) | orden P1 (`team+0x78`) | secuencia pulsada | `flags` por slot (`+0x15C+slot*0x20`) | escena siguiente |
|---:|---:|---|---|---|---|
| 1 | 286.5–304.0 | `[2,0,1]` = **CAB** | Shen, Ash, Oswald | `[1,2,0]` | `0x0303` combate |
| 2 | 410.8–429.4 | `[2,0,1]` = **CAB** | Shen, Ash, Oswald | `[1,2,0]` | `0x0303` combate |
| 3 | 533.8–543.2 | `[2,1,0]` = **CBA** | Shen, Oswald, Ash | `[2,1,0]` | `0x0303` combate |
| 4 | 657.4–666.5 | `[0,1,2]` = **ABC** | Ash, Oswald, Shen | `[0,1,2]` | `0x0303` combate |

**Conclusión:** en el ROM original, CAB, CBA y ABC **entran igualmente en la
pantalla de combate** (`0x0303`). No hay regla que rechace un orden que empiece
por C. Los cuatro combates se jugaron hasta el KO.

El byte `+1` del equipo se quedó en 0 y **no** apareció el bit `0x80` de líder en
ningún miembro: en esta corrida no se marcó líder. (Ese `+1` tampoco es un campo
del juego — ver la corrección del 19 de octubre.) El byte `flags` de cada miembro
terminó con la **posición** de ese miembro (0..2), no como bandera de líder.

El equipo de P2 lo eligió la CPU y varió por combate (ABC, ACB, BAC, ABC); el
último rival fue un equipo de un solo personaje (`size=1`, `Gai`).

## 4. Cruces con el recomp

Se confirmó sobre el original lo que el recomp asume en
`recomp/devices/versus.cpp` y `docs/architecture/runtime/runtime-globals.md`:

- **Equipos:** base `0x27CB54`/`0x27CD4C`, stride `0x1F8`; `size` en `+0x55`;
  `human` en `+0x5A` (P1 = 1, CPU = 2); `char_id` en `+0x150+slot*0x20`; tabla
  de orden en `+0x78`; `flags` en `+0x15C+slot*0x20`.
- **Resultado:** `side_bits=0`, `rank=0`, `gate=127` durante las cuatro
  victorias; `rank` pasa a 1 más tarde dentro de `0x0308`. Coincide con lo
  medido en el recomp (`side_bits=0` en victoria, `rank`/`side_bits` distintos
  en derrota). Los contadores `+0x20..+0x26`/`b1`/`b2b` se mueven por lado.
- **Tareas:** el sistema de tareas del original usa la misma estructura que el
  recomp: grupo de 256 entradas de 52 B en `0x8C18FC44`, matriz de ranuras
  activas en `0x8C18EF30`, tabla de cabeza/cola por prioridad en
  `0x8C18F444 + prioridad*8` (`+8` callback, `+0x10` datos, `+0x14` siguiente).
  El callback de la **tarea de orden es `0x8C06D89C`** también en el original
  (`kOrderTask`), y durante el menú aparece viva con datos en `0x8C195CDC`
  (lado 1) y `0x8C1938B4` (lado 2).

No se observó divergencia de datos entre ambos en este tramo. El único punto
que **no** se puede contrastar aquí es la dirección `0x18F444` en el instante de
transición: los volcados se toman en el borde de escena y ahí el juego
reinicializa el sistema de tareas (ver §5).

## 5. Límites de método

- **La partida es manual, no un replay con los mismos inputs.** Vale para
  contrastar flujo, tabla de orden y banderas; no para atribuir diferencias
  frame a frame ni de RNG.
- **Flycast no es una placa Atomiswave.** Es una referencia independiente del
  recomp, no una medición directa del hardware.
- **Los volcados se toman en el borde de escena** (`scene` cambia). En el
  instante exacto de una transición el juego reinicializa el sistema de tareas:
  en el volcado de entrada a `0x0303` la tabla `0x18F444` está a cero y el
  estado de la tarea de orden no es fiable. Para leer tareas hay que muestrear
  *dentro* de la escena, no en su borde.
- **`0x0300` dura ~28 s** en el original (arranque/attract del modo arcade). El
  recomp lo vio ~1 s en el arranque; no se investigó la diferencia aquí.
- La firma de imagen se validó contra `char_select_ash.bin`
  (`0x0300→0x0301`, `sel_phase=17`); las constantes de resultado y de fase se
  leen tal cual, sin normalizar.

## 6. Qué queda abierto

- Pantallas no vistas en esta corrida (el jugador no perdió): `0x0304`
  (`CONTINUE?`), `0x0306` (`GAME OVER`), `0x0307` (interludio), `0x030C`
  (`NAME ENTRY`), `0x0005` (final). No bloquean ORD-01.
- **ORD-01 lado recomp: cerrado el 19 de octubre.** La matriz con
  `KOFXI_VERSUS_READINESS_TRACE=1` mostró que la condición que no se cumplía era
  el selector de actor del conductor (H3): leía `team+3` en vez del miembro
  activo real (`team+0x53`), así que todo orden que empezara por un miembro
  distinto de A parecía un arranque colgado. Causa, evidencia y arreglo en
  [ord01-cierre-point](ord01-cierre-point-2026-10-19.md); matriz en
  [estudio-orden-readiness](estudio-orden-readiness-2026-10-18.md).
- **EQ-01:** ampliar el muestreo de tareas dentro de escena y comparar contra un
  volcado del recomp; aquí solo se cerró la parte de flujo y estado lógico. El
  **lado recomp** ya está preparado (19 de octubre): publica el bloque `teams[]`
  con los mismos campos que este logger y hay comparador de dominio
  ([eq01-recomp-side-2026-10-19.md](eq01-recomp-side-2026-10-19.md)). Falta la
  corrida del original con los mismos inputs.

## 7. Evidencia

- Instrumento: `scripts/flycast_ref_log.py`, `scripts/analyze_flycast_ref.py`,
  `scripts/compare_recomp_flycast_ref.py` (comparador de dominio contra el recomp).
- Corrida y volcados (no versionados): `artifacts/flycast-ref/session1/` —
  `events.ndjson` (45 721 muestras) y 34 volcados de 16 MB en los bordes de
  escena.
- Validación previa: `artifacts/flycast-ref/validate/` (arranque `0x0201`).
- Cruces: [f1-pantallas-render-headless-2026-10-18.md](f1-pantallas-render-headless-2026-10-18.md),
  [estudio-orden-readiness-2026-10-18.md](estudio-orden-readiness-2026-10-18.md),
  [f4-frentes-abiertos-2026-10-18.md](f4-frentes-abiertos-2026-10-18.md).
