# F7 — Input físico de teclado en macOS (5 noviembre 2026)

> **Origen del ROM (corregido el mismo día):** esta corrida usó el payload
> construido desde el zip modificado de la comunidad. El decomp, el manifiesto
> y el runtime canónico corresponden al ROM original (`6374d8cf…`); véase
> [incidente del ROM modificado](rom-mod-incident-2026-11-05.md).

Cuarto paso de macOS: se validó el **teclado físico** (eventos reales de macOS
hacia SDL3, no `--press`) en la ventana Vulkan/MoltenVK. La partida avanzó de
título → moneda → Start → tutorial → selección de personajes → VS → combate.

## Resultado

- Moneda insertada con tecla física: `coin_pulses=1` y `CREDITS 1`.
- Start físico: consume el crédito y entra en la secuencia de juego.
- El tutorial de sistema dura unos 47 s (unos 2800 frames); después aparece la
  selección de personajes.
- `A` (tecla `Z` por defecto) elige personaje y el cursor avanza solo.
- Equipo elegido: Ash, Oswald y Shen, visible en la pantalla VS con la selección
  de líder/orden.
- Combate renderizado: `STAGE 04`, `TIME COUNT 99`, 162 polígonos y 29
  texturas en el frame 9000 del render offscreen.

## Método

La ventana se lanzó con `--window` y se enviaron teclas con System Events de
macOS. Para ver qué recibe SDL se usó `SDL_EVENT_LOGGING=2`; para ver qué
traduce el mando AW, la traza opt-in `KOFXI_INPUT_TRACE=1` añadida a `AwPad`.

Tres detalles del entorno de prueba, no del juego, costaron varias vueltas:

1. **AppleScript manda keypad 5.** `key down "5"` produce el scancode 93
   (`Keypad 5`), no el 34 (`5` de la fila superior). El binding por defecto
   `coin = key:5` no coincide con esa tecla. La prueba usó un `bindings.txt`
   temporal con `coin = key:Keypad 5`. El fichero se retiró al terminar, así que
   el juego vuelve al binding por defecto para una persona.
2. **Las teclas de carácter necesitan comillas.** `key down z` no es AppleScript
   válido y se ignora en silencio; hay que enviar `key down "z"`. Start
   (`key down return`) sí funciona sin comillas porque es una palabra clave.
3. **La activación de la app tarda.** Hay que esperar unos 0,7 s después de
   `set frontmost` antes de mandar la tecla, o el evento se queda en la terminal
   que tenía el foco.

Con esas correcciones, `KOFXI_INPUT_TRACE=1` muestra la traducción esperada:

| Tecla física | Botones DC | Botones AW | Lecturas |
|---|---|---|---|
| `5` (keypad) | D (moneda) | — (va por `AwBoard`) | `coin_pulses=1` |
| `Return` | Start | `0xFFF7` (bit 3) | 37 |
| `Z` | A | `0xFFFB` (bit 2) | 55 |

## Evidencia

| Artefacto | Contenido | SHA-256 |
|---|---|---|
| `phys-nav5/01-credit.png` | Título `PRESS START`, `CREDITS 1` | `711d2642beec5594ff5354c4b7242726ce036e905e711ba499bdf3b8b903f3a5` |
| `phys-nav5/02-charselect.png` | Selección de personajes, `timecount 14` | `fe447efa996e2bae47979aa16e62f2fb470bbea1c527d0ca97789e2387dc49c3` |
| `phys-nav5/04-pick2.png` | Ash y Oswald elegidos, cursor en Shen | `374bd1349e7854a6823130c25af8b8b22393da385e825f16e7b7403ac4a1e346` |
| `phys-nav5/05-pick3.png` | Transición tras la tercera elección | `b548aa97778c10604db853b6a7e3df60fb978919ea2539430bd6034f5187f5fd` |
| `phys-nav5/06-vs.png` | Equipo completo (Ash, Oswald, Shen), `Select Team Leader` | `595c3451f07ffbb8746e6a9d24c4cdf6cb19631bec3560263ec600fc8b2cae24` |
| `phys-nav5/07-fight.png` | VS pidiendo el orden (`Select 1st Character`) | `5dda84531e53f5bfe42d2f39307be0a70c9ab209379c8de36495235811c22587` |
| `phys-nav5/report.txt` | `coin_pulses=1`, 8671 frames, 0 traps, 0 destinos sin traducir, 0 accesos sin mapear | `3ff02ec0f90146bdc86538333e5a2e3cf103690de67ff1ef85213c68ce6c0a50` |
| `fight9000.ppm` | Combate offscreen, frame 9000 | `2e4255d44f5d4fafeb67671a234b847745937f9df52e3ce802680a2c1d8c9fc1` |
| `fight9000.txt` | Reporte del combate | `918e028af557be5346f8a9a998eaed2af4d2509c402d6d8710cea68371ef8bb4` |
| `phys-trace/run.log` | Traza AW del `Z` físico (`0xFFFB`) | `977f06364feaab9f5581e4bdce45bb081010760e9c3fbe9d3d63795692206490` |

Los artefactos viven en `artifacts/macos-input/` (ignorado por Git). El combate
offscreen se generó con:

```sh
./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --max-frames 9100 \
  --press "coin@2600,start@2700,lp@5600,lp@5900,lp@6200,start@6500" \
  --dump-ta /tmp/fight.bin --dump-ta-at-frame 9000 --dump-vram /tmp/fight.vram
./build/recomp-vk/kofxi_render_capture /tmp/fight.bin /tmp/fight.ppm
```

## Receta de la prueba física

```sh
# Binding temporal solo para la automatización: AppleScript emite "Keypad 5".
# (retirar el fichero después para volver al binding por defecto)
cat > "$HOME/Library/Application Support/dream-recomp/dream-recomp/bindings.txt" <<'EOF'
version = 1
[keyboard]
coin = key:Keypad 5
EOF

# Ventana y teclas mantenidas > 0,2 s: SDL muestrea el teclado una vez por frame.
KOFXI_INPUT_TRACE=1 ./build/recomp-vk/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --window --no-audio --rtc-seed 1 \
  --max-frames 30000

# Con la ventana al frente (esperar ~0,7 s tras activarla):
#   5      -> moneda
#   Return -> Start (consume el crédito)
#   Z      -> A (elige personaje; el cursor avanza solo)
```

## Límites

- Se usaron **eventos sintéticos** de System Events, no un teclado humano ni un
  mando físico. La ruta SDL3 → `AwPad` → juego sí es la real.
- Sesión única de unos 145 s; no se jugó un combate completo, no se probó
  pausa, remapeo en la UI, desconexión ni pérdida de foco deliberada.
- `--no-audio` en todas las corridas.
- El tutorial dura ~47 s y no se comprobó si se puede saltar.
- El combate se verificó con captura offscreen del frame 9000 (162 polígonos,
  29 texturas, 0 fallos); no se midió rendimiento con ventana.
- No cambia R01–R05, no acepta PVR y no cierra F7.

## Archivos

- `recomp/devices/aw_pad.cpp` y `aw_pad.h`: contador `nonzero_buttons` y traza
  `KOFXI_INPUT_TRACE` (sin cambios de mapeo).
- `docs/research/runtime/f7-macos-physical-input-2026-11-05.md`: este informe.
- Artefactos locales en `artifacts/macos-input/` (ignorados por Git).
