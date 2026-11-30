# Test Menu en Windows: causa, corrección y verificación del crash (2026-10-28)

Resuelve la parte investigable del
[incidente del 27-oct](manual-test-menu-crash-windows-2026-10-27.md). Reproduce
el `0xC0000005` de forma controlada, captura la excepción nativa, identifica la
causa y la corrige con un cambio local y reversible, sin tocar el submódulo
fijado ni el orden guest.

## Receta de reproducción (saves desechables)

Directorio de replay reconstruido en
`%TEMP%\opencode\crash-repro\`, con copias desechables de las flash y la
grabación original como testigo:

- `launch.json` y `aw-bios-flash-initial.bin` copiados de
  `artifacts/freeplay-windows/20261027T130416.163781Z/` (SHA-256 de la flash AW
  `1bda3481b86812bac049031d88053d58b34fe2ae26e31b6d86375592d1ddc8f9`).
- `console-flash.bin` = `recomp/defaults/kofxi_unlocked_console_flash.bin`
  (SHA-256 `7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958`).
- `inputs.csv` de 130 frames, sin entrada salvo TEST (`0x2000`) en los frames
  78–81 (SHA-256 `f62e8e7392f8bd99864ac86bc963c93aa8aeb4ddf17d55415a2857b4d5ac6b7e`).

Comando (ventana, immediate, `scale 1`, con audio):

```
python scripts/run_recomp_arcade.py --replay %TEMP%\opencode\crash-repro \
  --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe \
  --max-frames 120 --present-mode immediate --scale 1 --allow-binary-mismatch \
  --out artifacts/crash-test-menu/replayN
```

Instrumentación (env, solo lectura): `DREAM_CRASH_REPORT=<dmp>` y
`DREAM_PRESENT_TRACE=1`. `run_recomp_arcade.py` filtra `KOFXI_*` pero deja pasar
`DREAM_*`.

## Resultado: la ruta de presentación, no el Test Menu guest

- **El crash no necesita F3.** El driver de replay no aplica los inputs
  (`versus: replay input file ended before the emulator run`) y aun así se
  reproduce idéntico: 108 frames, escenas `0 → 0x7 → 0x70201`, `0xC0000005` en
  el frame 108/110. La asociación temporal F3 → crash del 27-oct era
  correlación, no causa.
- La terminación coincide con la captura del usuario
  (`20261027T130416.163781Z`): los primeros 108 frames de `events.ndjson` son
  idénticos en los 25 campos por frame.
- La ruta headless no lo reproduce porque no ejercita la presentación con
  ventana.

## Causa raíz

Pila nativa simbolizada contra `kofxi_boot.map`:

```
VCRUNTIME140.dll  (memcpy)
kofxi_boot.exe    Presenter::upload+0x100      <- retorno de HostBuffer::write
kofxi_boot.exe    Live::present+...            <- boot_main.cpp, lambda de main
```

Desensamblado de `Presenter::upload` (`present.cpp.obj`, `+0xFB`):

```
call ?write@HostBuffer@vk@render@dream@@...    ; memcpy(mapped_+off, data, bytes)
```

`HostBuffer::write` hace `std::memcpy(dest, data, bytes)`. En el fallo, los
registros dan los argumentos exactos: `bytes = r8 = 0x12C000` (640·480·4),
fuente `r15 = 0x21FC2743060`, y la lectura muere en `rsi = 0x21FC286E000`, es
decir en `fuente + 0x12AFA0` (≈1 224 608 bytes), unos 5 KB antes del final de la
copia. La fuente no tiene los 640·480 píxeles que el tamaño pide.

La traza `DREAM_PRESENT_TRACE` (frame que precede al fallo) lo muestra:

```
present: frame=109 ... from_renderer=1 shown=640x480 source=...(offscreen) pixels=305920
present: frame=110 described=1 fb=2x1 from_renderer=0 shown=640x480 source=... pixels=305920
```

`pixels` vale 305920 = 640·478 (el último frame decodificado). En `Live::present`
(`boot_main.cpp`), `shown` —el tamaño que se pasa al presentador— solo se
actualiza en las dos ramas que describen/decodifican un frame:

```cpp
from_renderer = described && fb.enabled && rendered_into(fb.address);
if (from_renderer) { shown = fb; shown.width = offscreen.width(); ... }
else if (... decode_framebuffer(..., pixels)) { shown = fb; ... }
if (!have_frame) return true;          // have_frame es pegajoso: no se presenta nada nuevo
...
const std::uint32_t* source = from_renderer ? offscreen.pixels() : pixels.data();
```

Cuando el framebuffer del guest pasa a `2x1` y ninguna rama entra, `shown`
conserva `640x480` (de un frame anterior mostrado desde el renderer) mientras
`source` se recalcula con el `from_renderer` **de este** frame y pasa a ser
`pixels.data()`, un vector de 305920 elementos. El tamaño y el búfer dejan de
ser del mismo frame y la copia lee fuera del vector. El mismo par
`shown`/`from_renderer` se usa en la captura F12 (`screenshot_to`) y en la línea
`source:` del informe de captura.

## Corrección

`recomp/patches/0060-windows-present-source.patch` (sobre `boot_main.cpp`):
añade `shown_from_renderer`, que se fija en cada rama junto a `shown`, y elige
el búfer con esa marca en los tres puntos que emparejan tamaño y fuente
(presentación, captura F12 y etiqueta del informe). Es solo presentación: en
todo frame que antes funcionaba se muestran los mismos píxeles, y no cambia
cronología, orden, ciclos, polls/IRQ, lecturas/escrituras, acceso a dispositivos,
audio ni condición de fallo observable.

Diagnóstico reutilizable, env-gated e inerte:

- `recomp/patches/0058-windows-crash-report.patch` (`DREAM_CRASH_REPORT`):
  instala un filtro de excepción solo si la variable está definida, escribe un
  minidump y además imprime código, módulo/RVA, dirección de acceso, registros y
  cima de pila del hilo que falla, y la pila en RVAs.
- `recomp/patches/0059-windows-present-trace.patch` (`DREAM_PRESENT_TRACE`):
  una línea por frame de presentación con `described`, framebuffer guest,
  `from_renderer`, `shown`, puntero de fuente, tamaño offscreen y tamaño de
  `pixels`. La comprobación de la variable se cachea en un `static`.

Ambos se aplican a `boot_tree` vía `recomp/patches` (`boot_main.cpp` ya está en
`_patched_files`); no se editó `third_party/dream-recomp`.

## Verificación

Binario corregido `fa59e1ab67ecff0663deb70dc28393abc74bc189cbce6cc72bfd8c058c0bcc93`.

- **Sin crash**: tres corridas limpias llegan a 120 frames, `returncode 0`,
  `status complete`, sin ninguna línea `crash:`.
- **Equivalencia guest**: los eventos de las tres corridas son idénticos entre sí
  y, en los 108 frames que el build previo sobrevivió
  (`ff08b8aabfe9ce0e7140f3cbb33a8bae70a4a5d3489b3338f67f0ff9c76a10e4`), idénticos
  a los de la captura del usuario (`20261027T130416.163781Z`): 0 campos
  diferentes sobre 25 campos × 108 frames. Las escenas siguen siendo
  `0 → 0x7 → 0x70201`.
- **Regresiones**: `kofxi.devices` y `kofxi.resume` en verde (ctest, 2/2).
- **Patch limpio**: `git diff --check` sin salida; los 0058/0059/0060 aplican en
  cadena sobre la base prístina y reproducen exactamente el archivo editado.

Artefactos en `artifacts/crash-test-menu/` (`replay1`–`replay4` con el fallo;
`replay5`–`replay8` corregidos), datos locales ignorados por Git.

## Límites

- Se corrige el fallo nativo de presentación. **No** se acredita que el Test Menu
  guest navegue, muestre sus páginas ni que la entrada F3 haga algo distinto: la
  reproducción no aplicó TEST y el menú no se ejercitó.
- Persisten los límites del informe del 27-oct: el recorrido natural del Test
  Menu y del modo Evento siguen sin evidencia capturada y comparada.
- No cambia nada de R04 (referencia CPU independiente), R05 (fullspeed sostenido
  y aceptación de audio físico) ni el resto del plan.
- Las flash modificadas por las pruebas son copias desechables; la persistente
  del usuario no se usó.
