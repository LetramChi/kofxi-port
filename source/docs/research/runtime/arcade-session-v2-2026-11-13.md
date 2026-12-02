# Sesión de Arcade formato v2 (13-nov-2026)

**Alcance.** Tareas 2 y 4 de [P1](../../plans/packages/P1-hermetic-sessions.md):
`session.json` en versión 2, con mapa de botones, rutas relativas, estado
inicial, entorno e identidad; y el conversor de la sesión v1 versionada.
**No** cierra P1: faltan la causa de `scene=0` en Linux (tarea 1), `expected.json`
(tarea 3), el aislamiento de replay (tarea 5), el test de corpus (tarea 6) y la
corrida cruzada (tarea 7). Nada de eso se puede hacer sin un build.

## Receta

```bash
# grabar (necesita build y ventana; fuera de esta máquina)
python3 scripts/run_recomp_arcade.py --record --out artifacts/arcade-runs/<nombre>

# convertir una sesión v1 en el sitio; --force solo para reescribir una v2
python3 scripts/run_recomp_arcade.py --upgrade artifacts/arcade-runs/<nombre>

python3 -m unittest tests.test_arcade_session
```

## Qué añade la versión 2

| Bloque | Contenido | Fuente |
|---|---|---|
| `button_map` | 17 nombres → bit DC (`lp`=4, `hp`=2, `blowback`=1, `lk`=1024, `hk`=512, `start`=8, `coin`=2048, `service`=4096, `test`=8192, más 4 alias) | tabla `bit_for` de `recomp/devices/aw_input.h`, leída en tiempo de grabación |
| `paths` | `binary`, `config`, `decrypted`, `inputs` relativos al repo; `paths_outside_repository` lista los que no se pueden relativizar | el grabador |
| `identity` | commit del repo, commit del submódulo, SHA-256 de la serie de parches (nombre+contenido en orden), SHA-256 del binario, `worktree_dirty` | `git` y `recomp/patches/` |
| `initial_state` | `console_flash` y `aw_bios_flash` como `repo-default:<ruta>` o `erased:<bytes>` o `file` + SHA-256; `rtc_seed`, `launcher_mode`, `audio`, `keyframe_every`, `present_mode`, `unthrottled` | grabador |
| `environment` | toda variable `KOFXI_*` con valor, salvo las que solo apuntan al directorio de la sesión (`KOFXI_SAVE_DIR`, `KOFXI_ARCADE_CAPTURE_DIR`, `KOFXI_ARCADE_REPLAY_INPUTS`) y `KOFXI_DECRYPTED_DIR` (lo cubren `paths.decrypted` y `rom_sha256`) | entorno efectivo |

El lector rechaza una sesión v2 cuyo `button_map` no coincida con el build
actual, cuyo `rtc_seed`/`audio` contradiga los campos de primer nivel, o que
tenga una ruta absoluta en `paths`. `validate_session_v2()` es la misma función
en grabación, conversión y tests.

## Conversión de la sesión existente

`artifacts/arcade-runs/r01-manual-20261109-02` (grabada en macOS, 24.000 frames)
pasa a v2 sin reescribir su evidencia:

- rutas relativas derivadas del prefijo del `--config` registrado; `command`,
  `binary`, `rom_directory` e `instrumentation_environment` también se
  relativizan, y el archivo ya no contiene rutas `/Users/`;
- `input_frames` se completa desde `inputs.csv` (24.000);
- `console_flash`: `repo-default:recomp/defaults/kofxi_unlocked_console_flash.bin`
  (el SHA coincide: `7dff873d…`), `aw_bios_flash`: `erased:131072`;
- `identity`: `repository_commit`, `submodule_commit` y `patch_series_sha256`
  quedan en `null` y se declaran en `identity.unrecorded`; el SHA-256 del binario
  grabado se conserva. Rellenarlos con el checkout de la conversión sería
  inventar procedencia;
- `button_map` se añade desde la cabecera actual y se marca con
  `button_map_source`: una sesión v1 no lo declaraba;
- se conservan todas las claves v1 y `source_format: arcade-session-v1`.

## Verificación

126 tests OK (16 nuevos en `tests/test_arcade_session.py`): bits canónicos y
alias, rutas dentro/fuera del repo, descriptores de flash, rechazo de rutas
absolutas POSIX y Windows, botón ausente, identidad sin declarar, entorno no
`KOFXI_*`, conversión completa de una v1 sintética, segundo `--upgrade` sin
`--force`, y la sesión versionada convertida.

## Límites

- **La grabación y el replay no se ejercitaron aquí**: esta máquina no tiene
  `cmake`, compilador ni binario. El código de `--record`/`--replay` queda
  probado por sus funciones puras (mapa, rutas, descriptores, identidad,
  validación), no de punta a punta.
- `identity.worktree_dirty` dirá `true` en cualquier grabación hecha con cambios
  sin commitear; no invalida la sesión, pero el informe de replay debe citarlo.
- `expected.json` sigue sin existir: sus anclas son frames reales y requieren la
  corrida. Hasta entonces la tarea 6 no puede pasar.
