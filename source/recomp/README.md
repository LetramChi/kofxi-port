# recomp/ — KOF XI AW sobre dream-recomp

Mapa actual de componentes, contratos y relación con el C propio:
[especificación DreamRecomp](../docs/specs/dream-recomp.md).

> **Fuente de verdad a seguir y actualizar:**
> [plan maestro](../docs/plans/plan-maestro-decomp-port.md). Define estado,
> prioridades, lotes y aceptación. Este README contiene recetas de integración;
> sus cifras/cortes históricos no fijan el siguiente trabajo. Al cerrar un lote
> o cambiar prioridades, actualizar el maestro con evidencia y límites.

Plan: [`../docs/plans/plan_dream_recomp.md`](../docs/plans/plan_dream_recomp.md).
Evidencia: [`../docs/research/2026-09-29-spike-dream-recomp.md`](../docs/research/2026-09-29-spike-dream-recomp.md).

El motor es `../engine`: DreamRecomp con los cambios de KOF XI ya integrados (desde la 9.8; antes
era un submódulo intacto más una serie de parches, ver `../engine/UPSTREAM.md`). Los cambios al
motor se hacen directamente ahí. Lo nuestro:

| Ruta | Qué |
|---|---|
| `games/kofxi/` | `kofxi.toml` (relocaciones, semillas, exclusiones), `symbols.tsv`, `CMakeLists.txt` |
| `devices/` | dispositivos de Atomiswave que dream-recomp no tiene: `AwCart` (registros `0x5F70xx`), `G1Dma` (GD-DMA `0x5F74xx` con origen `DmaSource`), `RomImage` (las `.dec`); Fase 2: `AmdFlash`/`AwFlashDevice` (flash AMD de la BIOS con persistencia), `AwBoard` (`0x600280` monedas...), `AwPad` (mando maple AW), `ButtonScript` (guion P2) |
| `../docs/historial/parches/` | historial (ya no se aplican: están integrados en `../engine`). Eran parches a upstream, `-p1`, que hasta la 9.8 se aplicaban en orden a copias de las fuentes al configurar. `0001` compila sin renderer; `0002` añade el gancho `kofxi_register_devices(sys)`; `0003` deja a un manejador MMIO tapar la ventana de la BIOS (`0x0..0x1FFFF`, la flash); `0004` añade `kofxi_attach_input()` (mandos AW, placa) y los nombres `coin`/`service`/`test` (más alias canónicos) a `--press`; `0005` traduce store queues mediante UTLB; `0006` conserva el PC de continuación al consultar interrupciones; `0007` invalida texturas cuando el guest cambia VRAM sin hacer esperas globales redundantes de GPU; `0008` añade C al input y recompila `window.cpp` contra el layout ampliado; `0009` añade Coin/Service/Test al menú y a los controles en vivo; `0010` reconoce `KYONEX` al escribir el registro AICA con 32 bits; `0011` conserva en caché las texturas de color directo cuando cambia la paleta; `0012` muestra tiempos de render, preparación, espera de GPU y presentación; `0013` desglosa la preparación entre accesos/decodificación de texturas y seguimiento de páginas VRAM; `0014` evita el despacho completo del mapa de memoria para accesos ordinarios a RAM principal; `0015` invalida solo texturas cuyos bytes de origen cambiaron |
| `tests/` | tests unitarios de `devices/` (doctest del submódulo, imágenes sintéticas, sin datos del juego) |
| `scripts/extract_payload.py` | saca el payload de `decrypted/ax3201p01.fmem1.dec` |

## Atajos desde la raíz del repo

```sh
make recomp-play       # build incremental + ventana, sin límite de tiempo
make recomp-build      # solo compilar
make recomp-versus     # launcher offline 2P con equipos configurables
make recomp-report     # 75 s headless, guion de selección, report.txt
make recomp-test       # pruebas sintéticas
make recomp-video-test # regresión Vulkan de texturas (admite Lavapipe)
make recomp-help       # variables y controles
```

`recomp-play` inyecta monedas en frames 600/1800/3600. Enter es Start;
flechas y Z(lp)/A(lk)/X(hp)/S(hk)/C(blowback) controlan dirección y botones;
F2 abre el menú de Controllers, System y Cheats en el kit de Windows.
La ventana habilita el audio del host por defecto. El driver de KOF XI todavía
activa canales AICA tras el arreglo de `KYONEX`; para medir sin abrir el
dispositivo, se puede pasar `--no-audio`. Si existe
`recomp/saves/kofxi_console_flash.bin`, se carga al arrancar; al cerrar
normalmente la ventana, la flash se vuelca a ese archivo. En la primera
ejecución, Makefile copia `recomp/defaults/kofxi_unlocked_console_flash.bin`
como save inicial. Este seed conserva los ajustes SYSTEM SETTINGS actuales y
los flags desbloqueados que verificamos visualmente en Player Select. El save
activo se sigue escribiendo en `recomp/saves/kofxi_console_flash.bin`; si lo
borras, el próximo `make recomp-play` vuelve a instalar el seed. Para aislar una
sesión se puede pasar `RECOMP_CONSOLE_FLASH=/ruta/al/save.bin`.
Requiere `decrypted/*.dec` y el submódulo inicializado; para ventana, SDL3,
Vulkan y glslc disponibles al configurar.

### Filtrado de texturas (opt-in)

`SYSTEM → TEXTURES` elige `BILINEAR` (el TSP del juego, por defecto) o `POINT`
(nearest-neighbour en el sampler del host). La elección se guarda como
`textures=point|bilinear` en `settings.txt` y se puede forzar en una corrida con
`KOFXI_TEXTURES=point` o `KOFXI_POINT_TEXTURES=1`. **No toca el binario ni el
estado del guest**: el TSP sigue diciendo lo mismo y sólo cambia el sampler del
renderer, así que no puede afectar cancelaciones, comandos, medidor ni input.
Es la alternativa segura al parche "bilinear" del port de Dreamcast y al mod de
la comunidad; el análisis de los tres offsets, el desfase de 0x100 entre el
port y el recomp y el verificador `recomp/scripts/verify_bilinear_sites.py`
están en el
[informe del bilinear](../docs/research/runtime/bilinear-dc-port-2026-11-13.md).

### ROM de origen (obligatorio)

El manifiesto, el decomp y el runtime corresponden al **ROM original**:
`roms/kofxi_original.zip` (`ax3201p01.fmem1` SHA-256 `4131ec97…`) y su imagen
descifrada `decrypted/ax3201p01.fmem1.dec` (`6374d8cf…`). El zip "bilinear" de
la comunidad (`kofxi_mod.zip` y el `atomiswave/kofxi.zip` de Flycast) **anula
dos funciones y fuerza una constante**; con él el runtime no corresponde al
decomp y el gameplay se rompe. `recomp/scripts/extract_payload.py` rechaza
cualquier imagen que no sea la original; `KOFXI_ALLOW_OTHER_ROM=1` permite una
prueba aislada a sabiendas.

El set se prepara desde el zip original:
`make romset ROMSET_ZIP=roms/kofxi_original.zip`. Antes de compilar, comprueba
tu copia con CRC32/SHA-1/SHA-256:

```sh
make verify-rom ROMSET_ZIP=/ruta/kofxi.zip   # los 8 ficheros del zip
make verify-decrypted                        # los .dec y el payload
```

La tabla publica de hashes, el comando y que hacer si falla estan en
[docs/rom-checksums.md](../docs/rom-checksums.md). Detalle del incidente:
[informe del ROM modificado](../docs/research/runtime/rom-mod-incident-2026-11-05.md).

### macOS (arm64)

Verificado el 5-nov-2026 con Apple clang 21, Ninja y Homebrew en
`/opt/homebrew`. Hay dos presets: headless (sin renderer) y ventana
(Vulkan/MoltenVK + SDL3).

Dependencias para ventana:

```sh
brew install sdl3 shaderc vulkan-loader vulkan-headers vulkan-tools molten-vk
```

Headless, sin Vulkan:

```sh
python3 recomp/scripts/extract_payload.py
cd recomp
cmake --preset darwin-arm64-clang-release
cmake --build --preset darwin-arm64-clang-release --target kofxi_boot --parallel 8
ctest --test-dir ../build/recomp-macos -R '^kofxi\.(devices|resume)$' --output-on-failure
../build/recomp-macos/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 600
```

Ventana y captura offscreen:

```sh
cd recomp
cmake --preset darwin-arm64-vulkan-release
cmake --build --preset darwin-arm64-vulkan-release --target kofxi_boot kofxi_render_capture --parallel 8
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --window --no-audio --rtc-seed 1 \
  --max-frames 130 --screenshot-at 100
```

El foto del frame 100 se escribe como `screenshot-000.ppm` (640×480). Para
renderizar un display list sin ventana:

```sh
../build/recomp-vk/games/kofxi/kofxi_boot \
  --config games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-frames 130 \
  --dump-ta ../artifacts/macos-vk/frame.bin --dump-ta-at-frame 100 \
  --dump-vram ../artifacts/macos-vk/frame.vram
../build/recomp-vk/kofxi_render_capture \
  ../artifacts/macos-vk/frame.bin ../artifacts/macos-vk/frame.ppm
```

Los parches de `patches/` se normalizan a LF al aplicarse, así que el `patch`
de macOS ya no rechaza la serie. Configurar sin preset también compila: el
submódulo omite el backend Vulkan cuando falta y avisa `Vulkan FALSE SDL3 1`.
Los resultados, hashes y límites están en el
[informe macOS headless](../docs/research/runtime/f7-macos-headless-2026-11-05.md)
y el [informe macOS ventana](../docs/research/runtime/f7-macos-window-2026-11-05.md).
El [informe de rendimiento macOS](../docs/research/runtime/f7-macos-performance-2026-11-05.md)
recoge la medición del 5-nov con el ROM original (59,94 fps con vsync en
combate, 2,5× sin límite de presentación y 4,1× headless) con las recetas y el
desglose de render; el 1,0× con vsync es pacing y no el techo. La misma corrida
con audio de dispositivo mantiene el ritmo y descarta ≈0,1 % de las muestras.
El [informe de flash](../docs/research/runtime/f7-macos-flash-2026-11-05.md)
confirma que una imagen de 128 KB se carga y que un archivo inválido se rechaza;
la escritura todavía no se ejercitó. La
[comparación con Flycast](../docs/research/runtime/bench-flycast-vs-recomp-2026-11-05.md)
mide RAM y CPU en la misma escena con el ROM original: 158 frente a 582 MiB y
0,461 frente a 0,329 núcleos.

### Linux headless (Docker)

No hace falta ventana ni GPU. El preset Linux usa `Unix Makefiles` y compila sin
Vulkan/SDL; el binario se puede ejecutar nativamente en el host x86-64 después de
compilarlo en un contenedor Debian con gcc/cmake. Receta verificada el 8-nov-2026
con gcc 12.2/cmake 3.25 (imagen local `kof02um-build:bookworm`) y el ROM
original:

`make recomp-docker-build`, `recomp-docker-test`, `recomp-docker-run` y
`recomp-docker-shell` envuelven los comandos de abajo; `run` ejecuta el binario dentro del
contenedor (por ejemplo `make recomp-docker-run MODE=versus FRAMES=9000
CHEATS=judge1,time10 TRACE=1`).

**Ojo:** el binario compilado en Docker lleva la ruta de ROMs del contenedor
(`/work/recomp/../decrypted`). Al ejecutarlo en el host sin cartucho el juego no pasa del
arranque; usa `KOFXI_DECRYPTED_DIR=<repo>/decrypted`.

La imagen propia del repo está en `recomp/docker/` y no depende de imágenes
de otros proyectos:

```sh
recomp/scripts/docker-build.sh
build/recomp-docker/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --no-audio --rtc-seed 1 --max-frames 600
```

El script construye `recomp/docker/Dockerfile` (Debian bookworm +
build-essential/cmake/python3), extrae el payload si falta y compila con el
preset `linux-x86_64-docker` en `build/recomp-docker` para no pisar el build
nativo. Para una shell interactiva:

```sh
docker compose -f recomp/docker/compose.yaml build
docker compose -f recomp/docker/compose.yaml run --rm build bash
```

La receta histórica verificada el 8-nov con la imagen local
`kof02um-build:bookworm` se conserva en el historial; el camino recomendado
ahora es el Dockerfile del repo. También se puede compilar nativamente si
hay `cmake`/`g++`/`make`.

El `kofxi.zip` local de esta máquina tiene la fmem1 del mod "bilinear"; para el
runtime hay que restaurar `decrypted/ax3201p01.fmem1.dec` desde
`rom_samples/ejecutable/ax3201p01.fmem1.dec_original` (SHA-256 `6374d8cf…`)
después de descifrar. Los mrom del zip sí son los originales. Resultado de la
regresión: `kofxi.devices`/`kofxi.resume` PASS y 600 frames con 0 destinos sin
traducir/0 accesos sin mapear. Para trazas R01 sin ventana, la ruta calls-only
(`KOFXI_UNI_TRACE_CALLS`, `KOFXI_UNI_CALLS_ONLY=1`) funciona; el intento con
`--uni-probe` completo no llegó a versus listo en 12000 frames. Detalle y
límites en el
[informe Linux headless](../docs/research/runtime/r01-linux-headless-2026-11-08.md).

El **lanzador** abre antes de ejecutar el guest en sesiones de ventana sin
límites de frames/segundos ni escenario. `--launch-menu --window` lo abre
explícitamente; `--mode arcade|versus|training` elige perfil sin mostrarlo.
Ofrece los seis slots de equipo (roster normal, sin duplicados; orden ABC y
primer slot líder), opciones y salida. Versus/Training usan perfiles internos:
ya no requieren `KOFXI_VERSUS_SPEC`. Todavía atraviesan selección mediante el
driver: **no hay salto directo al combate ni rematch implementado**. Arcade
conserva su selección normal; los equipos del lanzador son para Versus/Training.

El **menú de sistema** abre con `F2` o `P` (en Mac, F2 es multimedia salvo Fn).
Filtro de presentación, presentación y FPS se aplican en vivo; modo, equipo y
escala al siguiente arranque. Se guardan en `settings.txt` (`--settings FILE`).
`FILTER` (SHARP/SMOOTH) sólo cambia la presentación; el muestreo de las texturas
del guest se elige en `TEXTURES` (`BILINEAR` por defecto, `POINT` para el look
del parche del port). Training es un perfil básico del port: salud 112, recursos
224 y reloj 99 tras readiness, sin dummy programable ni garantía de impedir todo
KO entre polls.

El menú tiene seis páginas: `SYSTEM`, `CHEATS` y `DEBUG 1` a `DEBUG 4`. La fila `PAGE` es **siempre la
primera** y cambiar de página deja el cursor en ella (izquierda/derecha o Enter la cambia); arriba/abajo mueve
y Enter/Start activa. `CHEATS`, todo off por defecto y opt-in, en este orden: `P1 LIFE` y `P2 LIFE`
(`NORMAL` / `INFINITE` / `1 HIT`; infinita rellena el punto activo a 112 en cada vblank y al apagarla lo deja
en 112; `1 HIT` lo deja en 1), `P1/P2 SUPER 224`, `P1/P2 TAG 224`, `LDM ANY CHAR` (el LDM sale con cualquier
personaje del equipo; flag `L CMD FREE`), `CPU STOP` (la CPU no hace nada; flag `Seq Stop`, medido en
training/arcade, sin comprobar en un versus de dos humanos), `A/B+START REMATCH` (revancha de ATG:
en la pantalla de victoria, A+Start entra al combate con el mismo equipo/orden/líder y B+Start pasa
por líder/orden con el mismo equipo; ver más abajo), `ROUND TIME` (OFF / 10 / 20 / 30 / 60 s: tope del
reloj), `TIME STOP` (congela el reloj; flag de debug) y `JUDGEMENT` (`OFF` / `P1 WIN` / `DRAW` / `P2 WIN`: judgement a +90
para que P1 gane por tiempo, a 0 para forzar empate o a -90 para que gane P2; con `time10` en un versus el estado de fin de
partida cambia entre `P1 WIN` y `P2 WIN`, lo que confirma que el juego lee el signo). Pensado para recorrer el arcade solo con la CPU: P1 con vida/super/tag infinitos, tiempo corto y
judgement a favor, CPU en 2P. En `SYSTEM`: `MASTER VOLUME` (volumen general del host, `MUTE` a 100 %, curva cuadrática, se guarda como `volume=` en los
ajustes y solo afecta a lo que suena por el dispositivo; el `BGM`/`SE VOLUME` del test menu sigue aparte). **F9** en la ventana silencia y reactiva el sonido del host sin tocar el volumen guardado (parche `0072`; solo teclado), `MODE`, `ALL BOSSES`, `SAME CHARS` (repetir personaje en el
equipo; flag `PS SAME`) y `VS LIMIT` (límite de victorias del versus: `AUTO`, `NONE`, 10/20/30 o `EVENT (1)`, el código 4 de `VS MODE`; ver
[test-menu-vsmode-network-2026-11-11](../docs/research/runtime/test-menu-vsmode-network-2026-11-11.md)) y `STAGE` (`AUTO` o una de las 9 etapas, `00_CAMBODIA` a `08_BOSS2`; escribe el byte
`0x8C2179A0`, que en un versus de dos humanos el juego elige al azar); los selectores `P1/P2 A/B/C` **solo aparecen en training**: en versus los dos
jugadores eligen libremente (el driver mete crédito y Start hasta la selección y no escoge equipos ni
orden). Se guardan en `settings.txt` como `cheat_p1_health`, `cheat_p2_health`, `cheat_p1_ko`, `cheat_p2_ko`,
`cheat_p1_super`, `cheat_p2_super`, `cheat_p1_tag`, `cheat_p2_tag`, `cheat_ldm_any`, `cheat_cpu_stop`,
`cheat_rematch`, `cheat_round_time`, `cheat_time_stop`, `cheat_judge` (0 a 3; la clave antigua `cheat_judge_p1` equivale a `P1 WIN`), `cheat_stage`, `cheat_vs_limit` y `same_chars`. Para pruebas headless:
`KOFXI_CHEATS=health1,super1,tag1,ko2` (`health1/2` infinita; `ko1`, `ko2` y `ko` = 1 vida; `damage1` amplifica x8 la pérdida de vida observada del punto activo de P2, `damage1xN` permite x2..x32; si un lado tiene
ambas gana `ko`; `judge1`; `draw`; `p2win`; `time10` = tope de N segundos, N de 1 a 98; `same`; `timestop`; `ldm`; `cpustop`; `rematch`; `stage0` a `stage8`; `vsmode`, `vslimit0` a `vslimit3`);
`KOFXI_CHEAT_TRACE=archivo.csv` escribe `frame,h1,super1,tag1,h2,super2,tag2,clock,judgement,timeover`.
El boost de daño es intervención de entrenamiento del host (PC 0): tras cada frame detecta pérdidas de vida del P2 y descuenta daño extra; las escrituras de vida instrumentales del host se excluyen del delta. No cambia el cálculo retail ni demuestra equivalencia. Los cheats son intervenciones del host, no aceptación de gameplay. Detalle y límites
en el [informe de menús extra](../docs/research/runtime/menus-extra-cheats-2026-11-08.md).

**`A/B+START REMATCH` (rama ATG-01).** Enciende la puerta del parche v10 de
[`scripts/make_astart_rematch_patch.py`](../scripts/make_astart_rematch_patch.py)
sin tocar el payload: el traductor AOT incrusta los literales del juego, así que
el host sustituye dos funciones con overrides (`0x8C06625C`, callback "new
challenger", y `0x8C07A118`, donde se guarda orden/posiciones al registrar el
callback de combate) y reproduce la misma decisión `wipe_pending` + escena
`0x0308` + A/B que el wrapper v10. Con el toggle apagado los overrides reenvían
a la función traducida. A+Start restaura el orden/líder guardado y salta a
combate; además aplica el reset del parche v6 (vida/sombra, stun/guard, punto,
medidor y reloj). **Aviso:** el A+Start directo está roto en el propio parche v10
(probado traduciendo el ROM que pasó ATG: los personajes no existen hasta ~650
frames y luego quedan estáticos); el toggle lo reproduce fielmente y
`KOFXI_REMATCH_A_SELECT=1` prueba el flujo select como alternativa. B+Start
limpia el flag de líder y pasa por líder/orden, y es el camino verificado.
`KOFXI_REMATCH_TRACE=1` imprime cada entrada del wrapper con `wipe`, escena y
words crudos de 1P/2P. `KOFXI_REMATCH_SCENE=N[,M...]` restringe las escenas
aceptadas (por defecto `8,3`). Límite: esto verifica la *decisión* del parche
en el host, no recompila el ROM parcheado; una corrida con tokens de cheat no es
control de gameplay.

**Revancha en la entrada de `0x0308` (prototipo, 12-nov-2026).** El cheat
`rematch` (fila `A/B+START REMATCH` del menú o `KOFXI_CHEATS=rematch`) abre el
menú en la entrada real de `0x0308` del KO (`fn_8c0d1e14`) y en la variante
`fn_8c0d1d60`, antes de `0x030A`. Toma un snapshot de los dos bloques de equipo
al entrar al combate natural y lo restaura en esa entrada; deja correr la
secuencia de entrada y reinicia la pelea en el sitio, sin salir de
`0x03020303`. El prompt aparece arriba a la izquierda durante la declaración
del ganador (unos 6 s) y no en training/selección. `KOFXI_REMATCH_KO_TRACE=1`
imprime escena, `wipe`, estado y words crudos; `KOFXI_REMATCH_SKIP_ENTRY=1`
reproduce el fault de saltarse la secuencia y
`KOFXI_REMATCH_LEGACY_030A=1` conserva la vía v10 de `0x030A`. Es un prototipo
headless; la segunda revancha seguida aún no se midió (el segundo KO no se
alcanzó en la ventana). No es ROM ni aceptación de gameplay. Informe y receta:
[revancha en 0x0308](../docs/research/runtime/rematch-ko-entry-2026-11-12.md).

La base ya es **loser-only** y la **lógica del menú de 3 opciones está implementada**
en headless: A revancha, B order select, C continuar, votos P1/P2 por flanco,
timeout 6 s/360 frames y prioridad order > rematch > continue. La ejecución se
hace en la tarea de `0x0308`/router; si solo vota uno o nadie, el default se
resuelve en el router natural (~8,9 s). El **menú gráfico** centrado queda aparte
(M-GUI); durante M1 solo hay un prompt de diagnóstico de una línea. El curso
normal posterior a `0x0308` va a `0x0302` (order select), no a character select.
Fichas: los u16 `0x8C369660`/`0x8C369662` (y el slot `0x8C369664`) son copias
del gestor de créditos; la fuente que `fn_8c0f6f24` copia cada frame está en
`0x8C38C542`/`0x8C38C544`/`0x8C38C546`. El continue del juego decrementa ambas
copias y la fuente (medido: 2→1 con dos monedas y START). Al aceptar rematch u
order select el menú hace lo mismo, así que la ficha se gasta y el display no
se repone. Con 0 fichas el menú solo permite C; una moneda 0→1 con el menú
abierto reinicia la ventana de 6 s y habilita A/B (el router se retiene mientras
tanto). `KOFXI_REMATCH_FREE_PLAY=1` (o el flag de debug `QUICK FREE`) salta la
regla; `KOFXI_REMATCH_CREDIT_OVERRIDE=0` fuerza 0 fichas y
`KOFXI_REMATCH_CREDIT_BASE=1` resta la moneda que inserta el driver para probar
0→1. La revancha conserva además los contadores de progreso que el juego
actualiza al cerrar el combate: victorias `team+0x64` (versus) y puntuación
`team+0x9C` (arcade), en vez de restaurar el snapshot previo y borrarlos. El
menú es **solo para dos jugadores**: en arcade 1P el lado 2 es CPU (`human=2`) y
no se abre, así que el ganador sigue su recorrido normal sin `CONTINUE?` añadido.
Con dos jugadores, si el perdedor no vota, a los 6 s se aplica C por defecto, que
llama al router original (el recorrido del juego, no un `CONTINUE?`/`GAME OVER`
forzado). Si el menú ya se ofreció en `0x0308`, tampoco se repite en
`0x0304`/`0x0306`. Los personajes aleatorios quedan fijados en la revancha: A/B
restauran el equipo ya resuelto y no vuelven a tirar el random.
Plan y estado:
[`plan-menu-revancha-3-opciones.md`](../docs/plans/plan-menu-revancha-3-opciones.md).
Comportamiento actual congelado (y sus límites) en
[`rematch-cheat-estado-actual-2026-11-13.md`](../docs/research/runtime/rematch-cheat-estado-actual-2026-11-13.md).
El overlay de ventana (`0074-rematch-overlay.patch`) dibuja una línea con el sink
del host; no usa RAM del guest. El overlay se aplica con
[`scripts/apply_rematch_overlay.py`](scripts/apply_rematch_overlay.py) (CMake
detecta `0074` por nombre y ejecuta el script; BSD patch en macOS rechazaba los
hunks del `.patch`).

La página `SYSTEM` tiene además `ALL BOSSES` (debajo de `MODE`), opt-in y off por
defecto, clave `unlock_bosses` en `settings.txt` y token `unlock` en
`KOFXI_CHEATS` (`all` no lo incluye). Reproduce el único byte que separa los
ports NAOMI de Darksoft `gdrom_KOFXI_v5` y `v5_AllFighters` (`fmem1+0x5675A`,
`mov #0,r2` -> `mov #-1,r2`): el host escribe `0xFF` en la máscara de liberación
`0x8C18F09A` cada vblank. Es una intervención del host (PC 0), no aceptación de
gameplay. Informe y límites en
[unlock-bosses-2026-11-10](../docs/research/runtime/unlock-bosses-2026-11-10.md).

**Páginas DEBUG y exclusiones.** `DEBUG 1` (pantalla y visuales), `DEBUG 2` (herramientas, flujo y bits sin
nombre), `DEBUG 3` (grupo 0: `MUTEKI`, tiempo, CPU, `SOFT RESET`, `VS RESET`...) y `DEBUG 4` (grupos 1 y 2) encienden banderas del menú de
debug retail; `DEBUG 1` y `2` son las que tienen algún lector en el código y `3` y `4` las que no (la mayoría puede
no hacer nada; resultados en
[debug-flags-search-2026-11-10](../docs/research/runtime/debug-flags-search-2026-11-10.md)); el resto se
enciende con `dbg0=0x..`, `dbg1=0x..` y `dbg2=0x..` en `settings.txt` o en `KOFXI_CHEATS` (`SOFT RESET` y `VS RESET` son banderas del juego sin lector en el código: encendidas en pelea no
hicieron nada medible). El menú impide las
combinaciones que se anulan: la vida de un lado es una sola fila de tres estados, y `TIME STOP` apaga
`ROUND TIME` y al revés (la opción que activas gana).

**Guardado del test menu y reinicio que pide el juego.** SYSTEM SETTINGS → SAVE&EXIT escribe la flash de consola, pero
solo en memoria: `--dump-flash FILE` la vuelca al terminar y **`--flash-persist`** (o `KOFXI_FLASH_PERSIST=1`) la devuelve
al archivo de `--flash` al terminar y antes de cada reinicio. `scripts/run_recomp_freeplay_windows.py` (los `JUGAR-*.cmd`) usa
ahora una flash persistente en `artifacts/freeplay-windows/persistent/` (consola y AW) y acepta `--fresh` para empezar de cero.
Además el juego pide un reinicio del sistema escribiendo la clave `0x7611` en `SB_SFRES` (`0xA05F6890`) al salir del test
menu o tras BACKUP CLEAR; antes esa escritura se ignoraba y la pantalla se quedaba colgada. Ahora se guarda la flash y el
juego se **reinicia** (mismo mecanismo que `RESET GAME`, ver más abajo). Prueba sin
ventana: `KOFXI_SFRES_AT=N` escribe la clave en el frame N.

**Probar con switches de debug (Make).** `make freeplay` lanza el juego con flash persistente y un archivo de cheats en
caliente (`artifacts/freeplay-windows/cheats.txt`, creado desde `recomp/defaults/cheats-template.txt`, con la tabla de bits de
las banderas de debug en comentarios `#`): lo editas con el juego corriendo y se aplica. `make freeplay-fresh` empieza con
flash nueva, `make freeplay FREEPLAY_CHEATS="stage5"` fija cheats de arranque, `make freeplay-cheats` solo crea el archivo,
`make debug-flags-scan` lista qué función lee cada bit y `make recomp-play RECOMP_CHEATS_FILE=ruta` hace lo mismo en el
flujo Linux/macOS. En Windows sin `make`: `python scripts/run_recomp_freeplay_windows.py --cheats-file artifacts/freeplay-windows/cheats.txt`.

**Reset del ROM.** La fila `RESET GAME` de `SYSTEM` (pide pulsar dos veces para confirmar) reinicia el programa
completo dentro del mismo proceso y de la **misma ventana**: guarda los ajustes y la flash, desmonta el sistema
(RAM, CPU, dispositivos y audio) y monta uno nuevo desde cero; la ventana, el renderizador y los menús se conservan y el
juego arranca otra vez desde el logo. Se rechaza tras 10 reinicios seguidos con sesiones de menos de 600 frames. Con
`KOFXI_RESTART_EXEC=1` se vuelve al método anterior (relanzar el ejecutable: `exec` en POSIX, proceso nuevo en Windows).
Para probarlo sin ventana: `KOFXI_RESTART_AT=1000` reinicia al llegar al frame 1000 de guest (una sola vez); en una
prueba de 3000 frames llega a la misma escena que un arranque limpio (la ruta de la ventana no se pudo ejercitar en
este entorno sin GPU: se verificó la lógica del menú y la sesión headless).

**Cambios en caliente.** Los cambios del menú (`F2` o `P`) se publican al instante, y cada cambio
imprime `kofxi cheats: cambio aplicado: ...` en la consola. Además `KOFXI_CHEATS_FILE=ruta.txt` vigila un
texto con los mismos tokens que `KOFXI_CHEATS` (coma, espacio o salto de línea) y lo recarga cuando
cambia (se mira cada 20 frames), con o sin ventana: editas el archivo con el juego corriendo, y un
token que quitas se apaga. Modo, equipos y escala siguen necesitando reiniciar. `ALL BOSSES` y `SAME
CHARS` actúan cuando el juego consulta la selección de personajes y `ROUND TIME` solo baja el reloj,
nunca lo repone.

Para diagnóstico de RAM guest sin ventana: `KOFXI_RAM_TRACE=lo:hi:archivo` guarda
un registro binario por frame (`frame,u32 lo,u32 len,bytes`);
`KOFXI_RAM_WATCH=addr[:1|2|4]` registra escrituras con PC exacto
(`KOFXI_RAM_WATCH_FROM=N` omite las escrituras de arranque hasta el frame N); y
`KOFXI_RAM_POKE=addr:value[:8|16|32][@frame[+]]` escribe una vez en `@frame`, o
cada frame desde `@frame+` / sin `@`. Son herramientas de investigación: las
escrituras de `POKE` usan PC 0 y no son aceptación de gameplay.
`KOFXI_STATE_HASH=archivo` escribe una línea por vblank con hashes FNV de RAM,
VRAM, `Ctx` y ARAM (2 MiB de audio); `KOFXI_STATE_HASH_EVERY=N` muestrea cada N frames (1 por defecto) y
`KOFXI_STATE_HASH_FROM/_TO` limitan la ventana de frames.
Para comparar dos logs y localizar la primera divergencia:
`python3 scripts/compare_state_hash.py A B [--json]`.

Cada perfil interactivo escribe una sesión nueva bajo `KOFXI_SAVE_DIR/sessions/`
(defecto `recomp/saves/sessions/`), con receta y una muestra cada 60 frames.
Termina al cerrar ventana/salir, no tras 600 frames. No mezclar `--mode` o
`--launch-menu` con escenarios/replays diagnósticos: se rechaza la combinación.
El [informe inicial del menú](../docs/research/runtime/f7-macos-system-menu-2026-11-05.md)
es histórico; estado y límites del incremento en el
[informe de ejecución](../docs/research/runtime/modos-quickshift-ejecucion-2026-11-05.md).

Para medir Quick Shift con saves/inputs aislados y comparar el decoder previo:

```sh
python3 scripts/bench_recomp_quick_shift.py --out artifacts/modes-perf/mi-ac
python3 scripts/bench_recomp_quick_shift.py \
  --scenario recomp/scenarios/f4-teams-quick-shift-shen-window.toml \
  --out artifacts/modes-perf/mi-bd
```

El `--out` debe ser nuevo. Por defecto es ventana inmediata, sin audio y sin
pacing; `--paced --audio` mide otra condición. `comparison.json` conserva
percentiles, plazos y paridad por render/estado; no es aceptación global.

Para repetir el Quick Shift en la condición real (vsync, audio, tres
repeticiones, cada una en directorio nuevo, sin input manual):

```sh
python3 scripts/repeat_quick_shift.py --present vsync --audio --repeat 3 \
  --out artifacts/modes-perf/mi-vsync
```

El resumen marca el frame del cambio detectado en las muestras, los frames
>20 ms y si hubo renders lentos cerca del shift. `scripts/analyze_texture_trace.py`
cruza una traza de texturas con el log de frames y separa **primeros usos** de
re-decodificaciones. Para
diagnóstico manual, `KOFXI_HOST_FRAME_TIMES=archivo.csv` guarda tiempos host,
`KOFXI_SLOW_FRAME_MS=20` detalla renders lentos y `KOFXI_TEXTURE_TRACE=archivo.csv`
registra claves/rangos y costes por textura (añade I/O). `KOFXI_LAUNCH_TRACE=1`
captura fronteras de escena y primeras entradas de siete funciones candidatas
con RAM/CPU; es diagnóstico local, **no savestate**, y ocupa cientos de MiB.
`KOFXI_TEXT_PROBE=1` registra hasta 16 entradas al manejador de texto del
attract con el índice y el puntero `+0x208`; no escribe RAM. El arranque imprime
`launch: effective mode …` para que una corrida no herede un modo por sorpresa
del `settings.txt`. Para capturar el lanzador con su overlay usa
`--screenshot-presented` (el `--screenshot-at` normal lee los píxeles del juego y
sale sin la tarjeta). Para probar la navegación sin teclado,
`KOFXI_MENU_SCRIPT="down@2,right@3,enter@10"` aplica pasos al menú real (un paso
por frame presentado); ENTER guarda los ajustes y arranca el modo elegido.

Prueba de resistencia (12 000 frames de combate, ~200 s) y traza de la cola de
audio:

```sh
python3 scripts/run_recomp_versus.py --scenario recomp/scenarios/f4-soak-12000.toml \
  --headless --dry-run --binary build/recomp-vk/games/kofxi/kofxi_boot --out /tmp/soak

KOFXI_VERSUS_SPEC=/tmp/soak/scenario.native KOFXI_VERSUS_OUT=/tmp/soak \
KOFXI_SAVE_DIR=/tmp/soak/save KOFXI_HOST_FRAME_TIMES=/tmp/soak/frames.csv \
KOFXI_SLOW_FRAME_MS=20 KOFXI_AUDIO_QUEUE_TRACE=/tmp/soak/queue.csv \
build/recomp-vk/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames 24202 --window --present-mode vsync \
  --flash /tmp/soak/console-flash.bin --settings /tmp/soak/settings.txt

python3 scripts/summarize_soak.py /tmp/soak
```

`KOFXI_AUDIO_QUEUE_TRACE` es diagnóstico: un CSV por bloque con cola, empujadas
y descartadas. El bucle de ritmo reajusta el origen tras un parón de host de más
de 100 ms para no producir audio en ráfaga al recuperar el tiempo.

Flujo Arcade: `KOFXI_ARCADE_FLOW_TRACE=archivo.ndjson` escribe una línea por
cambio de escena o resultado y una cada 60 frames, con reloj, tiempo agotado y
salud de los puntos activos (sólo lectura). Con un replay de inputs por frame
(`KOFXI_ARCADE_REPLAY_INPUTS`) se puede medir el ciclo combate → ganador →
siguiente etapa; el replay no salta escenas, vuelve a arrancar desde el inicio.
Entrada directa (experimental, `KOFXI_DIRECT_ENTRY=<frame>`):
`0x8C081CE0` es la entrada de escena, no una tarea; se invoca con
`r4=0x8C18F444` y `r5=0x8C213C54` (`KOFXI_DIRECT_SCENE_ENTRY=1`) antes de la
progresión `0300→0301→0302`, con `human` por lado (P1=1, P2=2). Así se llega a
`0x03020303` con reloj corriendo y P1 recibiendo daño, pero con paleta por
defecto (la tabla `0x8C21768C` sigue a cero). `KOFXI_DIRECT_SCENE_ENTRY=2` hace
una segunda llamada que rellena la tabla pero rompe el render. Diagnóstico: `KOFXI_ENTRY_TRACE`,
`KOFXI_TASK_TRACE`, `KOFXI_SCENE_DUMP_VALUE/_MASK/_DIR`,
`KOFXI_FRAME_DUMP_VALUE/_DIR`, `KOFXI_READ_WATCH` (primeras lecturas de un
rango) y `KOFXI_PALETTE_DUMP_DIR/_FRAMES` (RAM de paleta del PVR) y
`KOFXI_MMIO_WRITE_WATCH` (escrituras a la paleta con PC; parche
`0065-mmio-write-watch`); ninguno se activa por defecto. `KOFXI_DIRECT_TASK=1`
(o `2` para la ventana de combate) conduce la tarea de escena
`0x8C081CE0` con un nodo sintético para estudiar la subida de paleta; hoy
dispara la paleta pero reinicia la ronda, así que es sólo diagnóstico.
`KOFXI_DIRECT_TASK_REG=1` registra la tarea por el scheduler del juego con un
bloque de datos; también es diagnóstico (3 escrituras de paleta, reloj 0).
`KOFXI_VRAM_DUMP_DIR` / `_FRAMES` vuelca 8 MiB de VRAM para mapear Sec22 con
`scripts/map_sec22_vram.py` (búsqueda por contenido, lineal y twiddled).
`KOFXI_ENTRY_TRACE` incluye la llamada de upload `0x8C040EC0` con `r4` (offset
VRAM), `r5` (origen) y `r6` (longitud) para trazar la copia RAM→VRAM.
`KOFXI_UPLOAD_DUMP=archivo` captura el origen en el instante del upload;
`scripts/map_sec22_uploads.py` lo convierte en el registro tile→VRAM.
`KOFXI_MODE_SEED_EARLY=1` adelanta esa siembra a `at-10` (antes de la
transición); cambia escenario/cámara pero no carga el HUD.
`KOFXI_MODE_SEED=1` siembra la cabecera de modo de partida Arcade
(`0x8C27CB5C=0x100`) tras la transición; cambia el HUD de CHALLENGER a
SCORE/STAGE 01.
`KOFXI_DIRECT_SELECT=1` entra en la selección con su constructor real
(`0x8C0668E4`), en vez de fijar la escena a mano. No acredita la paleta: la
captura actual de P1 es una silueta monocroma roja.
`KOFXI_DIRECT_NO_STEPS=1` no fuerza las escenas `0300/0301/0302`; no garantiza
por sí solo recursos ni render completos.
`KOFXI_DIRECT_TEXTURE_RESET=1` llama al destructor guest del pool `0242C4`
entre la retirada de tareas y la entrada al combate. Elimina el sentinel en
el A/B de etapa 2, pero sigue **sólo diagnóstico**, apagado por defecto: no
está aceptado para escenas arbitrarias, personajes ni revancha.
`KOFXI_DIRECT_PREPARE_TEAMS=1` prueba los campos confirmados ID/color/variante;
**candidato fallido**, no habilitar como reparación: una carga RAM posterior
devuelve cero y no crea combate válido. `KOFXI_TA_LIST_RESOLVE=1` también
registra retornos de reserva RAM (`ram_alloc_return`). Véase el
[diagnóstico de personajes/RAM](../docs/research/runtime/b-character-init-2026-11-06.md).
`KOFXI_DIRECT_FILE_ARENA_RESET=1` prueba desactivar el override de arena del
cargador mediante `0E9028`: **también falla**, no libera el respaldo ni reemplaza
la salida de escena. Bajo `KOFXI_TA_LIST_RESOLVE=1`, `ram_alloc_entry` captura
la lista libre de la implementación `02365C`; se analiza con
`scripts/analyze_ram_arena_trace.py`. [Fragmentación y límites](../docs/research/runtime/b-ram-arena-2026-11-06.md).
`KOFXI_DIRECT_SCENE_CLEANUP=1` solicita la cancelación natural completa antes
de selección; el destructor corre por scheduler, no se libera el respaldo a
mano. Con `KOFXI_DIRECT_ENTRY=2000` y preparación de equipos crea seis actores
y recupera colores/retratos **sin los dos resets anteriores**. Sigue opt-in y
dependiente de horarios de diagnóstico; no es ruta de producto ni aceptación
de B/D. [A/B, receta y pendientes](../docs/research/runtime/b-scene-cleanup-2026-11-06.md).
`KOFXI_TA_LIST_TRACE=archivo.ndjson KOFXI_TA_LIST_FRAMES=7400:7402` registra
bindings, stores sentinel y headers SQ. `_WATCH=0x8C13D6B8` restringe stores
a una palabra; `KOFXI_TA_LIST_RESOLVE=1` añade intentos/retornos de resolución
y liberaciones. `scripts/analyze_ta_list_trace.py` resume la traza y señala
truncaciones. Evidencia y bloqueos en el
[lote de liberación guest](../docs/research/runtime/b-guest-texture-release-2026-11-06.md).
`KOFXI_RESOURCE_SEED=archivo` + `_AT/_OFFSET/_SIZE` siembra esa región desde un
volcado (diagnóstico; los punteros no reproducen la paleta).
`KOFXI_PRELOAD_FROM` / `KOFXI_PRELOAD_WINDOW` acotan qué registros reaplica el
precargador (por defecto, desde `_AT` y 600 frames).
`KOFXI_PRELOAD_UPLOADS=registro KOFXI_PRELOAD_AT=frame` reaplica esos registros
en VRAM con presupuesto (`KOFXI_PRELOAD_BUDGET`); hoy da paridad total y ahorro
0 porque el guest vuelve a subir los mismos bytes. `KOFXI_PALETTE_LOAD=/ruta/palette.bin` inyecta una paleta en
un frame (`KOFXI_PALETTE_LOAD_FRAME`) para diagnóstico.

El informe con la receta y sus límites está en
[docs/research/runtime/arcade-full-match-2026-11-06.md](../docs/research/runtime/arcade-full-match-2026-11-06.md).

Guardado en flash del guest: el menú de servicio del BIOS se abre con `TEST` y
se navega/entra con `TEST`/`SERVICE`. SYSTEM SETTINGS → SAVE&EXIT escribe la
flash de consola; para conservarla hace falta `--dump-flash`. La flash AMD del
cartucho (`KOFXI_FLASH_TRACE`, `aw_bios_flash.bin`) no interviene en esa ruta.
Receta y evidencia en
[docs/research/runtime/flash-write-2026-11-06.md](../docs/research/runtime/flash-write-2026-11-06.md).

Transparencias: `KOFXI_TRANSLUCENT_OVERLAP=1` cuenta pares de polígonos
translúcidos solapados con rangos de profundidad intercalados (diagnóstico, coste
cuadrático). `KOFXI_TRANSLUCENT_SPLIT=N` (N 2–16) subdivide los quads
translúcidos en N×N celdas y ordena las celdas; apagado por defecto, +~0,8 ms de
mediana con N=8. La prueba `kofxi.translucency` compara el orden por polígono y
por celdas contra una referencia por píxel. `KOFXI_TRANSLUCENT_PEEL=N` (N 1–16) activa depth peeling
experimental; KOF XI necesita ~8 capas porque casi todo su dibujo está en la
lista translúcida. No se activa por defecto. `KOFXI_TRANSLUCENT_PEEL=-1` dibuja
sólo las listas opacas (diagnóstico). Estado y límites en
[docs/research/runtime/translucency-per-pixel-2026-11-06.md](../docs/research/runtime/translucency-per-pixel-2026-11-06.md).
Para depurar entrada, `KOFXI_INPUT_TRACE=1` imprime cada lectura no nula del
`AwPad` (botones AW traducidos) y `KOFXI_NO_INPUT=1` deja el `Controller` DC
estándar en el puerto A para comparar el contador `pad polls`; el informe de
[input macOS](../docs/research/runtime/f7-macos-input-2026-11-05.md) explica por
qué la ruta AW muestra cero en ese contador aunque el juego sí sondee.

Ejemplos:

```sh
make recomp-play RECOMP_PRESS=coin@900
make recomp-play RECOMP_ARGS='--max-seconds 120'
make recomp-report RECOMP_SECONDS=120 RECOMP_REPORT_DIR=artifacts/recomp/corrida2
make recomp-report RECOMP_REPORT_PRESS='' RECOMP_REPORT_DIR=artifacts/recomp/attract
make recomp-configure RECOMP_CMAKE_ARGS='-DCMAKE_BUILD_TYPE=Release'
```

Los reportes van por defecto a `artifacts/recomp/manual/report.txt`, y la flash
de diagnóstico a `artifacts/recomp/manual/save/`, separada de la partida manual.
Repetir el directorio reutiliza la flash y sobrescribe el reporte; usar otro
directorio para conservar evidencia o medir un arranque con flash nueva.
`RECOMP_JOBS` controla la concurrencia nativa (1 por defecto), pero no limita
la RAM. El servicio Docker de compilación/pruebas usa un job, 1 CPU y un tope
agregado de 3 GiB RAM+swap (`RECOMP_DOCKER_MEMORY_LIMIT`); la creación de la
imagen y el runtime no están limitados por este servicio.
Las recetas manuales con `--parallel 8` no heredan ese valor; en equipos con
poco margen de memoria o temperatura, bajarlas explícitamente a `--parallel 1`.

### Cómo reducir el fallback

1. Registrar destinos con `make recomp-report`, variando attract, selección,
   personajes y versus. El reporte enumera direcciones y frecuencias.
2. Cruzarlos con el código generado, el desensamblado y `kofxi.toml`:
   una entrada no descubierta puede necesitar una semilla; un bloque interior
   requiere revisar el flujo y sus etiquetas de reanudación; una copia de código
   necesita una relocación; una función excluida requiere arreglar el emisor.
3. Regenerar y comparar contra el intérprete con el mismo estado inicial.
   El objetivo es conservar el comportamiento, además de bajar el contador.
4. Medir instrucciones interpretadas/tiempo: contar entradas a fallback no
   determina cuánto trabajo ejecuta el intérprete.
5. Con cobertura suficiente, comprobar un build independiente con
   `DREAM_DEV_INTERPRETER=OFF`; cualquier destino pendiente debe quedar visible.

Ya hay blancos conocidos: la función excluida `0x8C0A9D9C` (arreglada el 11 de octubre: el
emisor ya no cuelga, ver `docs/research/2026-09-29-spike-dream-recomp.md`; el parche es
`patches/0027`) y bloques interiores `0x8C0645xx..0x8C0647xx`. Añadir todas las direcciones como
funciones sin estudiar su flujo puede producir traducciones incorrectas.

**Limitación de `--suggest-config` upstream:** `suggest_entries()` normaliza
los destinos a `0x0C...`, pero compara con `image_base` sin normalizar. Nuestra
imagen usa `0x8C010000`, así que puede omitir entradas pendientes. Por ahora
usar las direcciones del reporte como evidencia; una sugerencia vacía no prueba
que se haya eliminado el fallback.

## A029 de registros (opt-in)

`KOFXI_C_FUNCS=uni_a029_context_regs` activa el caller0991BE con frame guest
y cadena082616/082664/0829AC C, ampliada con colas de registros0824B8/0B1804
y hoja079230 existente. También compone0844FC/084142 con FPU viva y el cuerpo
de0840FA ya existente.08258C también usa su bucle de registros,pero llama
explícitamente al dispatcher original0A2060 en esta selección (hay cuerpo C y
composición opt-in separada, descrita abajo; no se cuenta como dependencia retirada).
No entra por defecto ni por `all`;0C6338,0A3806 y otros
callees pendientes y el resume interno emitido siguen originales explícitos.
Los overrides propios del dispatcher/handler no se activan automáticamente.
Aceptación acotada en [cola de eventos](../docs/research/runtime/a029-event-queue-composition-2026-10-25.md),
[movimiento/FPU](../docs/research/runtime/a029-motion-register-composition-2026-10-25.md),
[composición de colas](../docs/research/runtime/a029-queue-register-composition-2026-10-25.md)
y [pruebas de contexto previas](../docs/research/runtime/a029-context-integration-2026-10-25.md),
no cierre de A029/R01 ni retirada de sus cinco bridges semánticos.

El cuerpo `uni_a029_0a2060_regs` tiene el verificador
`kofxi_verify_uni_a029_event_dispatch` (`--irq`/`--ops`). Además existe la
selección explícita `KOFXI_C_FUNCS=uni_a029_event_dispatch` / `0x8c08258c`, que
compone cola C y dispatcher C. No entra por defecto ni por `all`. Desde el
10-nov existe además el override directo opt-in `KOFXI_C_FUNCS=uni_a029_0a2060_regs`
(`0x8c0a2060`), separado de la composición; conserva sus 38 callees directos,
transformación tipo5 y resume original. Los callees `0C62D6`, `0939B0` y
`BF808` tienen C y override opt-in por nombre; `0939B0` ejecutó 6/6 y los tres
juntos dieron 670 muestras EQUAL en el escenario Oswald, sin cierre de R01. En el escenario
`a029-resource-oswald-active-input-600` ejecutó 189/189 entradas y el diferencial
base/override dio 670 muestras EQUAL (RAM/VRAM/`Ctx`/ARAM); el candidato combinado con
`uni_a029_0c6200_regs` también dio 670 EQUAL. Sin cierre de R01. Véanse el [informe aislado](../docs/research/runtime/a029-event-dispatch-register-body-2026-10-25.md),
el [replay de integración](../docs/research/runtime/a029-event-dispatch-replay-2026-10-25.md)
y la [auditoría Saving Shift](../docs/research/runtime/a029-saving-shift-dispatch-replay-audit-2026-10-26.md).
La aceptación temporal/independiente, cobertura restante y R01 siguen abiertas.

## Construir

```
python3 recomp/scripts/extract_payload.py
cmake -S recomp -B build/recomp -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF
cmake --build build/recomp --target kofxi_boot --parallel 8     # ~1,5 min
```

## Tests

### Captura de UNI para decompilación

`scripts/capture_recomp_uni.py` prepara secciones originales en un directorio
local nuevo, aísla los saves y registra muestras del actor y lecturas RAM.
`scripts/analyze_recomp_uni.py` cruza los eventos con el UNI y el sidecar.
Los parches `0016` y `0017` añaden observación de lecturas, incluido el fast path
de RAM, y PCs exactos en los consumidores traducidos seleccionados. La captura
se activa con `KOFXI_UNI_PROBE_DIR`; los tags no cambian el contexto guest.
Para el registro Sec10, `KOFXI_UNI_SEC10_INDEX_TRACE=1` (alias
`KOFXI_UNI_EXTRA_INDEX_TRACE`), junto con
`KOFXI_UNI_ACTION_SELECTOR_TRACE=1` para activar la sonda, registra cada
escritura de `record+24` en `0x8C083028` con frame, índice Sec10, registro,
cursor del stream, `r5`, byte activo, flags de estado y tabla elegida, sin
volcar imágenes de 16 MiB. El selector de los **extras** es distinto: son los
nibbles de `state+16` que se leen en `0x8C083402`/`0x8C08341E`. En ese modo,
`KOFXI_UNI_READ_RANGE=lo:hi` registra lecturas concretas (por ejemplo, el byte
activo o las tablas).

```sh
python3 scripts/capture_recomp_uni.py --out artifacts/uni-decomp/ash-normal/nueva
python3 scripts/analyze_recomp_uni.py artifacts/uni-decomp/ash-normal/nueva
cmake --build build/recomp --target kofxi_verify_uni_resolvers --parallel 8
build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec
```

Los comparadores también están registrados en CTest, pero las pruebas con datos
solo se crean si se proporcionan rutas locales explícitas al configurar CMake:

```sh
cmake -S recomp -B build/recomp \
  -DDREAM_DEV_INTERPRETER=ON \
  -DKOFXI_VERIFY_ROM=/ruta/ax3201p01.fmem1.dec \
  -DKOFXI_VERIFY_FIXTURE=/ruta/uni-probe \
  -DKOFXI_VERIFY_ANIMATION_RAM=/ruta/capture.ram \
  -DKOFXI_VERIFY_PROBE_DIR=/ruta/uni-probe \
  -DKOFXI_VERIFY_RUN_FAULT_TESTS=ON
cmake --build build/recomp --target kofxi_verify_uni_resolvers kofxi_verify_uni_animation
ctest --test-dir build/recomp -R '^kofxi\.uni_' --output-on-failure
```

`kofxi.uni_resolvers.synthetic` necesita la ROM y usa estado sintético;
`kofxi.uni_resolvers.captured` y `kofxi.uni_animation.captured` exigen los
artefactos indicados. La validación de fixtures corruptos y la autoprueba de
divergencias también aparecen como tests separados. Las rutas y hashes de la
captura se conservan en `fixture.txt`/`metadata.json`; el CTest no descarga ni
elige assets implícitamente.

La prueba de animación incluye por defecto los ocho offsets del recorrido piloto
de Ash (`KOFXI_VERIFY_ANIMATION_RECORDS`) y los compara en los cinco modos del
decoder, además de la matriz sintética de los 16 opcodes Sec10. Al usar otra
captura se puede reemplazar la lista, por ejemplo
`-DKOFXI_VERIFY_ANIMATION_RECORDS="11232;11272"`, o dejarla vacía si no
corresponde a ese UNI.

`pc_context` puede ser el último callsite/poll. Solo `read_pc != 0` identifica
una instrucción de lectura exacta. El sampler sigue actores desde la tabla,
compara secciones completas y limita lecturas a 200.000 eventos. Las funciones
C del primer lote se verifican en un ejecutable separado; todavía no sustituyen
la ejecución original. Ver [evidencia y receta completa](../docs/research/animation/uni-native-first-chain-2026-09-30.md).

```
cmake --build build/recomp --target kofxi_devices_tests kofxi_resume_tests
ctest --test-dir build/recomp -R kofxi
```

## Correr (headless)

```
cd recomp/games/kofxi
../../../build/recomp/games/kofxi/kofxi_boot --config kofxi.toml --no-audio \
  --max-seconds 60 --rtc-seed 1 --report /ruta/r.txt
```

Variables de entorno (ninguna ruta va embebida):

| Variable | Efecto |
|---|---|
| `KOFXI_DECRYPTED_DIR` | directorio con las `.dec` (`ax3201p01.fmem1.dec`, `ax320Nm01.mromN.dec`); defecto `<repo>/decrypted` |
| `KOFXI_CART_TRACE` | archivo (o `-` = stderr) con la traza del cartucho y un resumen al salir (cada DMA mapeado a `mromN.dec+offset`) |
| `KOFXI_NO_CART=1` | no registrar el cartucho (comportamiento previo, sirve de línea base) |
| `KOFXI_SAVE_DIR` | directorio de persistencia (`aw_bios_flash.bin`, 128 KB); defecto `<repo>/recomp/saves/` (en `.gitignore`). **Usa uno temporal en pruebas**; nunca se toca la save de Flycast |
| `recomp/saves/kofxi_console_flash.bin` | flash sintética Dreamcast usada por el BIOS HLE para los datos de sistema; `make recomp-play` la carga/guarda con `--flash`/`--dump-flash` |
| `KOFXI_FLASH_TRACE` | archivo (o `-`) con los comandos de la flash AMD (borrados, escrituras anchas, secuencias erróneas), con el PC del guest |
| `KOFXI_AW_BIOS` | (opcional) volcado de la BIOS AW que siembra la flash la primera vez; sin él nace en `0xFF` |
| `KOFXI_PRESS_P2` | guion del jugador 2, sintaxis de `--press` (`blowback@120,start@300`) |
| `KOFXI_NO_FLASH=1` / `KOFXI_NO_INPUT=1` / `KOFXI_NO_PAD=1` | desactivan la flash / placa+mandos AW / solo los mandos AW (medición por piezas) |

En la ventana, F1 abre las asignaciones y muestra `LP (A)`, `HP (C)`, `LK (B)`,
`HK (D)` y `BLOWBACK (E)`; L/R trigger y stick no se muestran y no se reescriben
en el archivo. Las claves guardadas no cambian. Por defecto `blowback` usa
`C`/`rightshoulder` en teclado/gamepad. Coin, Service y Test usan
`5`/`F2`/`F3` y `leftshoulder`/`leftstick`/`rightstick`. Todos se pueden
reasignar desde F1. Q/W siguen siendo los gatillos analógicos L/R. La captura
del KO y los candidatos de funciones están documentados en
`docs/research/runtime/ko-capture-recomp-2026-09-29.md`.

Entrada: `--press` mueve el mando del P1 (8 frames por pulsación): `lp hp blowback lk hk coin start up down left right`, `service`, `test`. Ejemplo: `--press coin@200,start@300`.
El modo traducido ya supera el fallo de arranque: **título, selección y llegada a pelea
comprobados visualmente**, 4246 renders en una corrida de 75 s. La traducción UTLB de las
store queues elimina la espera gráfica de la fase 2; el parche del emisor evita guardar
el inicio de función cuando se interrumpe una continuación.

La corrida de 75 s con el guion de selección y pelea completó a 1,0× en 76,03 s
de host, con 68 key-ons y 2 803 916 muestras no nulas. Sigue siendo un build de
desarrollo: hay fallback al intérprete en algunos caminos y falta validar una
partida completa manual en ventana.
Hallazgos, límites, métricas y comandos:
[nota de arranque gráfico](../docs/research/2026-09-29-fase3-4-arranque-grafico.md).

## Ver el juego y capturar gráficos

En una sesión gráfica, desde la raíz del repo:

```sh
build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --window --rtc-seed 1 --press coin@600 --max-seconds 120
```

La moneda se inyecta alrededor de los 10 s; Enter es Start, flechas y Z/X/A/S son
los controles upstream. Ventana y teclado pendientes de validación aquí.

En Windows, `scripts/run_recomp_freeplay_windows.py` inicia ahora en presentación
`immediate` y con filtrado lineal de la imagen final, opciones que en el replay
medido mejoraron los plazos/tiempo sin cambiar los eventos guest ni el WAV. Puede
haber tearing y el filtrado suaviza los píxeles; para comparar/restaurar el aspecto
crisp usa `--present-mode vsync --no-smooth-present`. `--scale 2` sobremuestrea la
geometría antes de presentar, pero no añade detalle a texturas guest originalmente
de baja resolución. La presentación no cambia el modo de filtrado que el guest
elige para cada textura.

```powershell
python scripts/run_recomp_freeplay_windows.py
python scripts/run_recomp_freeplay_windows.py --present-mode vsync --no-smooth-present
python scripts/run_recomp_freeplay_windows.py --scale 2
```

Para obtener una imagen sin ventana (requiere Vulkan, admite Lavapipe por CPU):

```sh
cmake --build build/recomp --target kofxi_render_capture --parallel 8
mkdir -p /tmp/kofxi-capture/save
KOFXI_SAVE_DIR=/tmp/kofxi-capture/save build/recomp/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 --max-seconds 21 \
  --press coin@600,start@660 --dump-ta /tmp/kofxi-capture/frame.bin \
  --dump-ta-at-frame 1200 --dump-vram /tmp/kofxi-capture/end.vram
build/recomp/kofxi_render_capture /tmp/kofxi-capture/frame.bin /tmp/kofxi-capture/frame.ppm
```

El capturador usa `frame.bin.vram` y `frame.bin.vram.regs`, guardados junto a la lista
TA en el mismo instante; el archivo `end.vram` corresponde al final de la corrida.
Los dumps contienen datos del juego: mantenerlos fuera de git.

## Actualizar DreamRecomp

`engine/` ya no es una copia intacta de DreamRecomp. Para incorporar una versión nueva: reconstruir
el original aplicando al revés `docs/historial/motor-vs-dreamrecomp-original.diff` sobre `engine/`,
comparar ese original con la versión nueva y llevar las diferencias a `engine/` (fusión de tres vías).

Nada del juego se versiona: `games/kofxi/extracted/` y `cache/` están en `.gitignore`.

## Sprites corruptos y capturas F11

El parche `0007` detecta páginas de VRAM modificadas por el juego antes de cada
render y descarta las texturas almacenadas que las usan. Corrige el caso de
sprites partidos por reutilización de la misma dirección de textura sin cambiar
la paleta. Conserva las texturas de páginas sin cambios; los formatos con mipmaps
o stride se invalidan conservadoramente cuando cambia VRAM.

```sh
make recomp-play
make recomp-render-capture INPUT=capture-000.ta OUTPUT=artifacts/recomp/replay.ppm
```

F11 guarda `.ta`, `.vram`, `.vram.regs`, `.ppm` y `.txt` bajo el mismo nombre.
El capturador ahora acepta directamente `.ta` y busca sus acompañantes. No mover
solo la lista: necesita la memoria correspondiente. Las nuevas capturas incluyen
el contador `textures refreshed after guest VRAM writes`.

Revisión y evidencia: [sprites y caché de VRAM](../docs/research/2026-09-29-recomp-sprites-cache-vram.md).

## Offline 2P versus

Uso, controles, escenarios TOML y evidencia de navegación: [offline-versus.md](../docs/recomp/offline-versus.md).
