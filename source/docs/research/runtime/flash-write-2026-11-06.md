# Escritura de flash del guest: SYSTEM SETTINGS (6-nov-2026)

## Qué se pidió y qué se hizo

Ejercitar la ruta de escritura de flash desde el guest: entrar al menú de
servicio, cambiar un ajuste, guardarlo y comprobar que el volcado recargado
conserva el cambio.

Se condujo el SYSTEM MENU del BIOS Atomiswave con los botones TEST (mover) y
SERVICE (entrar), sin tocar el juego ni el host más allá de los inputs:

1. `TEST` abre **SYSTEM MENU**.
2. TEST ×2 y SERVICE → **CONFIGURATION**.
3. SERVICE → **SYSTEM SETTINGS** (AREA, LANGUAGE, ADVERTISE SOUND, AUDIO MODE,
   SOUND VOLUME, SAVE&EXIT).
4. TEST baja a LANGUAGE; SERVICE cambia el valor (SPANISH → JAPANESE).
5. TEST ×4 hasta SAVE&EXIT; SERVICE guarda y vuelve a CONFIGURATION.

Capturas (ventana, sin límite de presentación):

- `artifacts/modes-perf/20261106-flash-write/config-menu.png`
- `artifacts/modes-perf/20261106-flash-write/system-settings.png` (antes: LANGUAGE **SPANISH**)
- `artifacts/modes-perf/20261106-flash-write/settings-reloaded.png` (después: LANGUAGE **JAPANESE**)

## Evidencia de escritura

La corrida usó `--flash console-flash-before.bin --dump-flash
console-flash-after.bin`. El volcado al terminar difiere del cargado:

```
sha256 antes: 7dff873dd7c67ee1bbd18d49a4f30d6fdd59337ae2352d15c1df54508db20958
sha256 después: bcb5e4de26ea03e873b1b609379e020169144e91af83789c3f45a9ee2a503b94
23 bytes distintos en 0x0E0..0x26B
```

La segunda corrida cargó `console-flash-after.bin` y volvió a abrir SYSTEM
SETTINGS sin guardar: LANGUAGE seguía en **JAPANESE**. Es decir, el ajuste
persiste en el volcado y se relee.

## Las dos flashes y qué escribe cada una

| Dispositivo | Archivo | Escritura observada |
|---|---|---|
| Flash de consola (BIOS, 128 KB) | `--flash` / `--dump-flash` | **Sí**: 23 bytes al guardar SYSTEM SETTINGS |
| Flash AMD Atomiswave (`0xA0000000`) | `save/aw_bios_flash.bin` | **No** en esta ruta |

`KOFXI_FLASH_TRACE` quedó vacío y el resumen del chip AMD siguió en
`programs=0 sector_erases=0`, con el SHA-256 de `aw_bios_flash.bin` idéntico
antes y después. Conclusión: los SYSTEM SETTINGS del BIOS van a la flash de
consola; no pasan por el backup GAME/USER del cartucho.

## Límites

- Se ha ejercitado el guardado del **BIOS** (menú de servicio), no el guardado
  propio del juego (récords/bookkeeping en la flash AMD GAME/USER), que en estas
  corridas no escribió.
- No se prueba corte de energía ni escritura parcial; el volcado se hace al
  terminar normalmente.
- El cambio de idioma se hizo sobre la flash de artefacto, no sobre
  `recomp/defaults/` ni sobre el ROM.
- La navegación depende de pulsaciones de 8 frames; no se probó con mando
  físico.
- No cierra F7/R05: es una ruta de persistencia, no aceptación global.

## Recetas

```sh
# Guardar un ajuste y volcar la flash de consola
KOFXI_SAVE_DIR=<dir>/save build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --mode arcade \
  --window --unthrottled --present-mode immediate --max-frames 4200 \
  --press "test@900,test@1100,test@1300,service@1500,service@1800,\
test@2500,service@2700,test@2900,test@3000,test@3100,test@3200,service@3400" \
  --flash <dir>/console-flash-before.bin --dump-flash <dir>/console-flash-after.bin \
  --settings <dir>/settings.txt

# Recargar y comprobar (misma secuencia hasta SYSTEM SETTINGS, sin guardar)
```

La traza de comandos del chip AMD se activa con `KOFXI_FLASH_TRACE=archivo`
(vacía aquí, porque el BIOS no lo toca).

## Persistencia y reinicio del sistema (11-nov-2026)

Síntomas del usuario: al guardar en el test menu «nunca guarda y se queda pegado».

- **No guardaba:** el guardado sí escribía la flash de consola (23 bytes), pero solo en memoria; el lanzador de Windows copiaba la
  flash por defecto en una carpeta nueva en cada sesión y no pasaba `--dump-flash`, así que el cambio se perdía al cerrar.
  Ahora `--flash-persist` devuelve la flash al archivo y el lanzador usa una flash persistente (`--fresh` para empezar de cero).
- **Se quedaba pegado:** el juego sale del test menu (y tras BACKUP CLEAR, que avisa «AND SYSTEM REBOOT») pidiendo un reinicio del
  sistema: la función `0x8C0F65E8` escribe `0x7611` en `SB_SFRES` (`0xA05F6890`), con tres llamadores (`0x8C0F5E94`,
  `0x8C0F8A52`, `0x8C0FBBA4`). El runtime tiene el gancho `SysBlock::on_soft_reset` pero ningún dispositivo lo conectaba, así
  que la escritura se ignoraba y el juego esperaba un reinicio que no llegaba. Con las secuencias de botones probadas
  (`test`/`service` tras guardar) la escena no cambió en 7500 frames.
- **Arreglo:** el gancho guarda la flash y relanza el programa. Verificado headless con `KOFXI_SFRES_AT=4200`: tras el guardado
  del test menu, la clave de reset guarda la flash (23 bytes distintos del original), relanza, el proceso nuevo carga la flash
  guardada y completa su corrida. **No se probó con la opción real del menú** (no se identificó qué entrada llama a la rutina) ni
  en una ventana, ni en Windows.
- **Límite:** el reinicio relanza el programa (la ventana se cierra y se abre). Un reinicio solo del juego, dentro de la misma
  ventana, no existe todavía: `System::reset()` no reinicia el reloj del planificador ni los dispositivos y el arranque está en
  variables locales de `main`.
