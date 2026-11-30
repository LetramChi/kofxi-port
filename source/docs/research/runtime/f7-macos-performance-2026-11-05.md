# F7 — Rendimiento en macOS arm64 con Vulkan/MoltenVK (5 noviembre 2026)

> **Corrección de origen del ROM, mismo día.** La primera versión de este
> informe midió el payload construido desde un zip de la comunidad que anula dos
> funciones. Todas las cifras de abajo están **re-medidas con el ROM original**
> (`roms/kofxi_original.zip`, fmem1 `4131ec97…`; imagen descifrada `6374d8cf…`,
> payload `fba042d3…`). Los valores anteriores se conservan, como históricos, en
> [`rom-mod-incident-2026-11-05.md`](rom-mod-incident-2026-11-05.md). El cambio
> importa: el juego limpio hace más trabajo y baja de 5,2× a 4,1× headless.

Medición del techo de emulación (headless) y de la entrega sostenida con ventana
en `kofxi_boot`, con y sin audio de dispositivo. No es aceptación de R05 (que
sigue siendo Windows) ni cierra F7: aquí no se prueba mando físico en partida
medida, sesión completa ni comparación por frame contra el original.

## Resultado en una línea

Con ventana y vsync el juego sostiene **59,94 fps durante 10 000 frames de
combate** (166,97 s de host frente a 166,83 s de guest: 0,14 s de diferencia en
167 s). Sin límite de presentación el mismo tramo corre a **2,5×** tiempo real, y
headless a **4,1×**: el renderer cuesta ≈2,4 ms de los 16,67 ms de presupuesto y
la emulación no es el cuello de botella.

## Entorno e identidad

- Apple M2 Pro, 12 núcleos, 16 GB, **macOS 26.5** (build 25F71).
- ROM: `roms/kofxi_original.zip`, `ax3201p01.fmem1` SHA-256
  `4131ec97f94f5311f40888342436b8aec59ee98e9359d971cf0f8a4a2543db39`.
  Imagen descifrada `decrypted/ax3201p01.fmem1.dec`:
  `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
  Payload extraído: `fba042d39067c9b267d0c93f708022e07935d8f1191e1fa6fb1171eca602d738`.
- Headless: preset `darwin-arm64-clang-release` (`DREAM_RENDERER=OFF`),
  `build/recomp-macos/games/kofxi/kofxi_boot`.
- Ventana: preset `darwin-arm64-vulkan-release` (`DREAM_RENDERER=ON`),
  `build/recomp-vk/games/kofxi/kofxi_boot`.
- Vulkan loader 1.4.363, MoltenVK 1.4.2, SDL3 3.4.18, shaderc 2026.4
  (`glslc`), resolución 640×480, escala 1.
- Común a todas las corridas de la tabla: `--config
  recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1`, un proceso a la vez,
  misma flash y misma build. La sección de audio repite el combate sin
  `--no-audio`. El combate usa el guion `--press
  "coin@2600,start@2700,lp@5600,lp@5900,lp@6200,start@6500"`, que atraviesa aviso,
  selección y VS hasta `STAGE 04`.

Los tiempos «host» son el reloj de pared de `/usr/bin/time -l`; la columna
guest y el desglose de render son los del reporte interno. `user+sys` sobre
`real` da el uso medio de CPU de una sola máquina (no el pico). El RSS es el
máximo del proceso, incluidos binario y recursos, no solo el guest.

## Mediciones

| Corrida | Frames | Guest (s) | Host (s) | Velocidad | CPU media | RSS máx. | Render / present |
|---|---:|---:|---:|---:|---:|---:|---|
| Headless, attract | 6 000 | 100,100 | 25,23 | **4,0×** | 97,0 % | 95 MiB | — |
| Headless, combate | 10 000 | 166,827 | 40,98 | **4,1×** | 99,6 % | 101 MiB | — |
| Ventana, vsync, attract | 1 200 | 20,027 | 20,02 | 1,0× (59,94 fps) | 35,3 % | 155 MiB | 1,56 + 0,30 ms |
| Ventana, sin límite, attract | 1 800 | 30,036 | 13,68 | **2,2×** | 70,6 % | 156 MiB | — |
| Ventana, sin límite, combate | 10 000 | 166,827 | 66,49 | **2,5×** | 81,0 % | 213 MiB | 1,44 + 0,95 ms |
| Ventana, vsync, combate | 10 000 | 166,827 | 166,97 | 1,0× (**59,94 fps**) | 44,8 % | 206 MiB | 1,95 + 2,47 ms |

Desglose de render por llamada (reporte interno):

| Corrida | Render total | Preparar | Espera GPU | Present | Texturas (get/decode, VRAM) |
|---|---:|---:|---:|---:|---|
| Vsync, attract | 1,56 ms | 0,63 ms | 0,82 ms | 0,30 ms | 0,01 / 0,61 ms |
| Sin límite, combate | 1,44 ms | 0,52 ms | 0,78 ms | 0,95 ms | 0,14 / 0,37 ms |
| Vsync, combate | 1,95 ms | 0,79 ms | 0,98 ms | 2,47 ms | 0,16 / 0,63 ms |

En todas las corridas: **0 destinos de llamada sin traducir**, **0 traps** y
**0 accesos sin mapear**, salvo las dos lecturas de `0xFFFFFFFF` del attract
headless que se explican abajo. El combate decodificó 34 748 texturas y registró
18 cambios de paleta en 10 000 frames; el attract de 1 800 frames, 344 texturas
y 1 cambio de paleta.

**Verificación de escena:** una corrida aparte con el mismo guion y
`--screenshot-at 9800` capturó el frame 9800 en `clean-combat-9800.png`
(640×480): `STAGE 04`, contador `49`, ambas barras de vida, marcador 183 800 y
los dos personajes en combate. Es decir, las filas de «combate» miden una pelea
real. Esa corrida marcó 2,2× en lugar de 2,5× porque la captura lee el frame de
vuelta (66,49 s → 76,20 s): no forma parte de la tabla de rendimiento.

## Con audio (la condición de R05)

Las corridas de la tabla anterior usan `--no-audio`. Como R05 exige fullspeed
**sin cortes de audio**, se repitió el combate con el sonido del dispositivo
activado (que es el valor por defecto con `--window`):

| Corrida (ventana, vsync, combate 10 000) | Guest (s) | Host (s) | Descartes del sink |
|---|---:|---:|---:|
| Con audio | 166,827 | 166,97 | 7 168 muestras (0,16 s) |

El sink recibió 7 357 317 muestras y las envió en 14 356 bloques de 512. Los
descartes son 14 bloques sueltos (0,16 s, ≈0,1 %) que el `high_water` de 8 192
muestras tira cuando la cola del dispositivo se llena; el WAV no los pierde,
porque se graba antes del sink. La AICA confirma el driver de sonido en marcha.

Coste del render con audio: 1,95 ms (preparar 0,79, espera GPU 0,98) y present
2,47 ms, en línea con la corrida sin audio.

**Una corrida anómala** de la primera tanda (payload mod) descartó 100 352
muestras y el guest se adelantó 2,3 s al reloj de pared; no se reprodujo. Se
mantiene en vigilancia como evento de *pacing*, no del juego.

## Lectura

1. **El techo de emulación es 4,0–4,1×.** Headless consume una sola CPU al
   97–100 % y escala igual en attract y en combate: el coste de host por frame
   es ≈4,1 ms. El juego limpio hace más trabajo que el mod (que anulaba dos
   funciones y por eso llegaba a 5,2×).
2. **La ventana sostiene el ritmo de la consola.** El vblank de Atomiswave es
   NTSC (59,94 Hz): 10 000 frames son 166,83 s de guest. El host tardó 166,97 s,
   es decir 0,14 s más en 167 s (≈0,08 %). No hay caída acumulada.
3. **El 1,0× de vsync es pacing, no el límite.** Con `--unthrottled
   --present-mode immediate` el mismo combate corre a 2,5×, o sea 6,65 ms por
   frame de los 16,67 ms de presupuesto: ≈60 % de margen. De esos 6,65 ms,
   ≈4,1 son emulación y 2,4 render+present.
4. **El coste real del renderer es ≈2,4 ms.** En vsync el reporte suma la espera
   de GPU (0,98 ms), que en gran parte es la espera al panel; la medida sin
   límite (1,44 + 0,95 ms) es la que sirve para presupuestar. El `present` de
   2,47 ms en vsync incluye la espera al vblank.
5. **La CPU con ventana baja al 45 %** porque el proceso duerme en el vsync.
   Ese porcentaje no mide el coste: mide el hueco. El coste está en la fila sin
   límite (81 % de un núcleo).
6. **La memoria crece con la ventana y con la caché de texturas** (95 MiB
   headless, 155 MiB en ventana de attract, 206–213 MiB en combate). No hay
   evidencia de fuga: el RSS es máximo, no una serie temporal. Queda pendiente
   una prueba de soaking con la misma escena repetida.

## Hallazgo: dos lecturas de `0xFFFFFFFF` (solo attract headless)

En la corrida headless sin `--press`, a frame 5386, el reporte cuenta 2 accesos
sin mapear a `0xFFFFFFFF` (`read8`). Con `--press` desaparecen (0). No es una
traducción faltante: son datos, no código.

Diagnóstico con `DREAM_STOP_ON_UNMAPPED=1`:

```
unmapped read8 of 0xffffffff at frame 5386: pc 0x8c0e8cbe pr 0x8c0e8cc2 r15 0x8c00eec8
  r0  ffffffff  r1  00000000  r2  8c198b64  r3  00000000
  r4  8c198b64  r5  00000002  r6  00000000  r7  00000000
  ...
  guest call chain (innermost first):
    fn_8c0e8b8c
    fn_8c0e46c4
    fn_8c0e24e4
    fn_8c0744e0
    ...
```

El `pc` reportado es el **último límite de llamada**, no la instrucción que
falla: el código generado solo actualiza `c.pc` en llamadas y saltos. La
instrucción real se identifica por los registros. En `fn_8c0e8b8c`
(`0x8c0e8cf0`–`0x8c0e8cf8`) el C generado dice:

```cpp
// 0x8c0e8cf2: mov.w 0x8c0e8d6a,r0      -> r0 = 520 (0x208)
// 0x8c0e8cf4: mov.l @(r0,r4),r3        -> r3 = *(u32*)(obj + 0x208)
c.r[3] = ...;
// 0x8c0e8cf6: mov #-1,r0               -> r0 = 0xFFFFFFFF
// 0x8c0e8cf8: mov.b @(r0,r3),r4        -> r4 = *(s8*)(r3 - 1)
c.r[4] = ... m.read8_fast(c.r[3] + c.r[0]) ...;
```

Con `r3 = 0` (el campo `obj+0x208` vale NULL) y `r0 = 0xFFFFFFFF`, la dirección
es exactamente `0xFFFFFFFF`. Encaja con los registros observados y con el
tamaño de 1 byte.

Es una **desreferencia nula del propio juego**: lee el byte anterior a un
puntero que trata como cadena con prefijo de longitud (`p[-1]`) y ese puntero
está a NULL en esta ruta. El runtime devuelve 0 y continúa; ese 0 entra como
argumento en `sub_8C0E5A74` y su resultado se compara con 2 y con rangos en
`0x8c0e8d02`–`0x8c0e8d66`, así que el veredicto de esa rama no es fiable
respecto a la consola.

Estado: **observación de fidelidad, no hueco del port**. No se debe «arreglar»
el guest ni enmascarar el contador. Recomendación: mantener el contador visible
en las corridas de aceptación y, si se quiere cerrar el punto, capturar el
estado natural de `obj+0x208` en esa ruta y compararlo con el original.

> **Actualización (6-nov-2026):** ruta identificada. `uni_8c0e23bc` inicializa
> `obj+0x208 = NULL`; una reinicialización borra un texto válido y el manejador
> `8C0E8B8C` sigue leyendo `p[-1]`. Es una ruta latente del propio guest; el
> runtime devuelve 0 y la partida continúa. Reproducción, sonda
> `KOFXI_TEXT_PROBE=1` y límites en
> [`attract-null-text-read-2026-11-06.md`](attract-null-text-read-2026-11-06.md).

Mejora de diagnóstico pendiente (no aplicada): escribir `c.pc` al inicio de
bloque en el emisor, o un `instruction_pc` solo bajo variable de entorno, para
que el `pc` del aviso señale la instrucción y no la última llamada.

## Comparación con Flycast

Medida aparte, en la misma máquina y la misma escena estática (aviso de SEGA,
1280×960, vsync, audio), **ambos con el ROM original**: el recomp usa
**158 MiB** de RSS medio (175 máx.) y **0,461 núcleos**; Flycast 2.6 usa
**582 MiB** (601 máx.) y **0,329 núcleos**. Es la primera comparación real de
RAM/CPU con el ROM correcto. Método, recetas y límites en
[`bench-flycast-vs-recomp-2026-11-05.md`](bench-flycast-vs-recomp-2026-11-05.md),
actualizado con estas cifras.

## Recetas

```sh
# Techo de emulación (headless)
./build/recomp-macos/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --max-frames 10000 \
  --press "coin@2600,start@2700,lp@5600,lp@5900,lp@6200,start@6500" \
  --report artifacts/macos-perf/clean-headless-combat-10000.txt

# Entrega con ventana (vsync real, 59,94 Hz) y audio
./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --window --rtc-seed 1 \
  --max-frames 10000 \
  --press "coin@2600,start@2700,lp@5600,lp@5900,lp@6200,start@6500" \
  --report artifacts/macos-perf/clean-window-vsync-combat-10000.txt

# Margen sin límite de presentación
./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --window --no-audio --rtc-seed 1 \
  --unthrottled --present-mode immediate --max-frames 10000 \
  --press "coin@2600,start@2700,lp@5600,lp@5900,lp@6200,start@6500" \
  --report artifacts/macos-perf/clean-window-unthrottled-combat-10000.txt
```

Rodear cada una con `/usr/bin/time -l` para CPU y RSS.

## Artefactos

`artifacts/macos-perf/`, prefijo `clean-` para las corridas del ROM original:
`clean-headless-6000`, `clean-headless-combat-10000`,
`clean-window-vsync-1200`, `clean-window-unthrottled-1800`,
`clean-window-unthrottled-combat-10000`,
`clean-window-vsync-combat-10000`, `clean-stop-unmapped`,
`clean-combat-9800.png` y `clean-menu3.png`. Los artefactos sin prefijo son de
la tanda anterior (payload mod) y quedan como históricos. Ignorados por Git.

## Límites

- **No acredita R05**: R05 es fullspeed en Windows. Aquí se mide macOS, con
  audio de dispositivo y sin él, pero sin comparación contra el original ni
  percentiles por frame.
- **No acredita F7**: falta mando físico en partida medida, sesión completa,
  audio juzgado de oído y comparación por frame contra el original. El audio
  medido tiene 14 bloques descartados (0,1 %), así que no se puede afirmar
  «sin cortes»: solo «sin cortes grandes ni acumulados».
- **Sin p99 por frame en macOS**: la captura de tiempos de frame del launcher
  (`scripts/run_recomp_arcade.py`) solo se ejecuta en Windows
  (`os.name != 'nt'`). La estabilidad se afirma por la deriva total y por la
  media, no por una distribución de intervalos.
- **1,0× no es el límite**: el vsync recorta; el margen real es la fila sin
  límite.
- **MoltenVK traduce a Metal**: no es un driver Vulkan nativo; el coste del
  renderer no es trasladable a Windows/Linux sin medir.
- **CPU media, no pico**: `user+sys` sobre `real` incluye sys y no muestra
  picos por frame.
- **Combate guionado**: el guion llega a `STAGE 04` (verificado con captura) y
  mantiene el combate, pero no es una partida completa jugada de principio a
  fin.
- **RSS máximo, no serie temporal**: no distingue caché de fuga.
