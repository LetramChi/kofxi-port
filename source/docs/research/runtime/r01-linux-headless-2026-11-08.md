# R01 — build Linux headless y repetición de las rutas resource-table (08-nov-2026)

**Alcance:** preparar un set válido, compilar `kofxi_boot` sin ventana/renderer,
ejecutar la regresión mínima y repetir con traza de llamadas los escenarios A029
que contienen las fronteras resource-table. **No cierra R01**, no retira puentes,
no acredita aceptación natural ni crea fixtures.

## Identidad

| Dato | Valor |
|---|---|
| Repo | `c19a3c5` + cambios locales de este lote (sin commit) |
| Submódulo dream-recomp | `51a148c7bf9191fa8593e707c4996cf887076b33` |
| Compilador | gcc 12.2.0 (Debian 12.2.0-14+deb12u1) |
| CMake / glibc | 3.25.1 / 2.36 |
| Imagen de build | `kof02um-build:bookworm` (Docker; no es una imagen pinneada por el proyecto) |
| Preset | `linux-x86_64-release` (`Unix Makefiles`, `DREAM_DEV_INTERPRETER=ON`, `DREAM_WERROR=OFF`) |
| Renderer | Vulkan `FALSE`, SDL3 no disponible; el build queda headless |
| fmem1 del runtime | `rom_samples/ejecutable/ax3201p01.fmem1.dec_original` — SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| Payload | SHA-256 `fba042d39067c9b267d0c93f708022e07935d8f1191e1fa6fb1171eca602d738` |
| `kofxi.zip` local | mrom1..7 originales; **fmem1 es el mod bilinear** (`716736fa…`). No se usó para el runtime |

Los ocho `.dec` se comprobaron contra `KOFXI_ROM_FILES[*].decrypted_sha256`:
8/8 OK. El zip local no pasa `setup_romset.py` porque su fmem1 no es el original;
por eso el set se construyó descifrando el zip y sustituyendo **solo** el
`fmem1.dec` por la muestra original del repo. No se modificó ningún mrom.

## Preparación reproducible

```sh
cd /media/sda1/Games/kofxi_aw_modding

# 1. Extraer el zip local (mrom originales + fmem1 bilinear) a roms/
python3 - <<'PY'
import pathlib, zipfile
z = zipfile.ZipFile('kofxi.zip'); out = pathlib.Path('roms'); out.mkdir(exist_ok=True)
for i in z.infolist():
    (out / pathlib.Path(i.filename).name).write_bytes(z.read(i))
PY

# 2. Descifrar y restaurar la fmem1 original
python3 src/main.py -d roms decrypt -o decrypted
cp rom_samples/ejecutable/ax3201p01.fmem1.dec_original decrypted/ax3201p01.fmem1.dec
python3 recomp/scripts/extract_payload.py      # valida el SHA del payload

# 3. Submódulo (el .gitmodules usa SSH; se resolvió por HTTPS)
git -c url."https://github.com/".insteadOf="git@github.com:" \
  submodule update --init --recursive

# 4. Configurar y compilar dentro de Docker
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --preset linux-x86_64-release && \
            cmake --build --preset linux-x86_64-release --target kofxi_boot --parallel 8'
```

El binario resultante (`build/recomp/games/kofxi/kofxi_boot`) se ejecutó
**nativamente** en el host x86-64 después de compilarlo en el contenedor; no hizo
falta GPU, X11 ni Wayland.

## Regresión mínima

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --build --preset linux-x86_64-release \
              --target kofxi_devices_tests kofxi_resume_tests --parallel 8 && \
            ctest --test-dir ../build/recomp -R "^kofxi\.(devices|resume)$" --output-on-failure'
```

Resultado: `kofxi.devices` PASS (0,45 s) y `kofxi.resume` PASS (0,03 s), 2/2.

Corrida headless de 600 frames (`--no-audio --rtc-seed 1`):

```text
stop: frame limit
guest: 10.018 s (2003507832 cycles), 600 frames, pc 0x8c027622
host: 9.25 s (1.1x real time)
interrupts delivered: 4604 (max nesting 1), traps: 0
PVR: 223980 TA chunks, 1117 list inits, 558 renders (557 done), 557 frame swaps
untranslated call targets: 0
unmapped memory accesses: 0
```

Esto es una regresión headless de arranque, no una sesión completa ni una
aceptación de F7.

## R01: repetición de las fronteras resource-table

### Método

Se usó la sonda `uni_probe` en modo **calls-only**, que engancha las llamadas
guest y escribe una línea `guest_call` por destino observado con `caller`, `pr`,
`r4..r7` y `sp`. Para armarla sin preparar los ficheros de sección se usó
`KOFXI_UNI_ACTION_SELECTOR_TRACE=1`, que activa la ruta `trace_only`; el fichero
resultante se llama `action-selector-trace.ndjson`, pero contiene registros
`guest_call` normales y no se activó ningún observador de escritura/lectura.

```sh
KOFXI_VERSUS_SPEC=<out>/scenario.native \
KOFXI_VERSUS_OUT=<out> KOFXI_SAVE_DIR=<out>/save \
KOFXI_UNI_CALLS_ONLY=1 \
KOFXI_UNI_TRACE_CALLS=8c0a2060,8c0c6338,8c0a377a \
KOFXI_UNI_ACTION_SELECTOR_TRACE=1 \
build/recomp/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --rtc-seed 1 --max-frames 15000 --no-audio \
  --flash <out>/console-flash.bin --dump-flash <out>/console-flash-final.bin \
  --report <out>/report-trace.txt
```

Los escenarios se generaron antes con
`scripts/run_recomp_versus.py --scenario … --headless --dry-run --out <out>`.
Los tres runs terminaron con `0` destinos sin traducir y `0` accesos sin mapear.

### Destinos estáticos de los cuatro sitios

Desensamblado del payload original en `0x8C0A2060` (mismo binario del manifiesto):

| Sitio | Instrucción | Destino | `r4` inmediato | Contexto estático |
|---|---|---|---|---|
| `0A23FE` | `jsr @r3` | `0C6338` | `4356` (`0x1104`) | rama `[r5+1500] != 0` de la ruta abierta por el bit `0x08000000` |
| `0A24C8` | `jsr @r3` | `0C6338` | `4359` (`0x1107`) | rama `[r5+1500] != 0` tras abrir `0x01000000` y luego `0x02000000` |
| `0A24EE` | `jsr @r3` | `0A377A` | — | rama `[r5+1500] == 0` tras abrir `0x01000000` y luego `0x02000000` |
| `0A24F8` | `jsr @r2` | `0C6338` | `4359` (`0x1107`) | continuación de `0A24EE` |

Las fronteras ya conocidas son los otros dos sitios de la misma familia:
`0A2424 → 0A377A` y `0A242E → 0C6338` (rama `[r5+1500] == 0` de la ruta
`0x08000000`).

### Resultados

| Escenario | frames guest | `guest_call` | entradas a `0A2060` | `0A2424→0A377A` | `0A242E→0C6338` | sitios pendientes |
|---|---:|---:|---:|---:|---:|---:|
| `a029-resource-oswald-active-input-600` | 6692 | 28 534 | 189 | 0 | 0 | 0 |
| `a029-resource-oswald-quick-shift-shen-window-2000` | 8030 | 60 722 | 156 | 0 | 0 | 0 |
| `a029-resource-oswald-saving-shift-2000` | 9030 | 84 438 | 203 | **9** | **9** | 0 |

En `a029-resource-oswald-saving-shift-2000` las dos fronteras conocidas se
reprodujeron desde el frame 8453 (ciclos `28204669048`/`28204669077`) hasta el
8487, nueve llamadas de cada una. Los cuatro sitios pendientes
`0A23FE`, `0A24C8`, `0A24EE` y `0A24F8` no aparecen como caller en ninguno de
los tres runs. La repetición de las fronteras conocidas valida que el método
observa exactamente la familia de llamadas que el plan vigila.

### Evidencia

Los artefactos locales están en
`artifacts/r01-linux-headless-2026-11-08/` (ignorado por git):

| Fichero | SHA-256 | Bytes |
|---|---|---:|
| `boot600-report.txt` | `e0e10c0fe7850dd4093c6fc88ca1f96585ab27d823499370eb424f307eeee146` | 2 686 |
| `boot600-run.log` | `4519138d65844785f4cf37d21cb8dd7f2541137136c42f04d6343e59657f861f` | 8 129 |
| `summary.json` | `3b4c9fcf9d2ccd406fc1f7ce0da31b22c4f999cccbeedaa6c2511cb62d0ac282` | — |
| `a029-resource-oswald-active-input-600.ndjson.gz` | `6d3d7ae38bd5c797662c5b745f34ae0ff187a1f2ec6be3df0ba18ca39b5699ce` | — |
| `a029-resource-oswald-quick-shift-shen-window-2000.ndjson.gz` | `8e0b879840c8fdf99400eb0f403b4ee1453e9ee91bcc1d6d10ccfda520bd0876` | — |
| `a029-resource-oswald-saving-shift-2000.ndjson.gz` | `e6b6ff5456abd6bd2258b0c931fb715ebc20c238d07ddbd931d45c4bf9fe3931` | — |

Hashes de las trazas sin comprimir: `4cbf5e62…` (active-input),
`3b4736ca…` (quick-shift) y `402589e2…` (saving-shift), según `summary.json`.

### Ampliación a 23 escenarios (08-nov)

Se repitió el mismo método calls-only sobre 23 escenarios de tag, quick shift,
saving shift y resource, con el binario final y `KOFXI_DECRYPTED_DIR` fijado
para la ruta compilada en Docker. Todos terminaron con **0 destinos sin
traducir** y **0 accesos sin mapear**.

| Agregado | Valor |
|---|---:|
| Escenarios | 23 |
| Frames de invitado sumados | 164 512 |
| `guest_call` registradas | 868 946 |
| Entradas a `0A2060` | 3 263 |
| Fronteras conocidas `0A2424` / `0A242E` | 18 / 18 |
| Sitios pendientes `0A23FE/0A24C8/0A24EE/0A24F8` | **0** |

Las únicas dos corridas que reproducen las fronteras conocidas son
`a029-resource-oswald-saving-shift-2000` y su variante `f4-teams-saving-shift`
(9 llamadas de cada sitio en cada una). Las otras 21 no alcanzan esa rama.
La ausencia de los cuatro sitios sigue siendo un resultado del corpus, no una
prueba de inalcanzabilidad. Las trazas comprimidas y su resumen con SHA-256
están en `artifacts/r01-linux-headless-2026-11-08/batch/` y
`batch-summary.json` (6,4 MB).

## Límites

- `calls-only` observa **fronteras de llamada**, no una traza de instrucciones.
  Que los cuatro sitios no aparezcan en estos tres escenarios **no demuestra
  inalcanzabilidad** ni que no se ejecutaran fuera de la secuencia instrumentada.
- No se capturó RAM completa ni `Ctx` de esos sitios; no se sintetizaron
  fixtures, no se sembraron estados y no se intervinieron callees.
- La condición que falta no es simplemente un bit de `r4`: auditorías previas
  muestran que `SP+24` se forma durante el flujo/retorno de callbacks. Este lote
  no resuelve esa derivación.
- El build Linux headless no acredita F7: faltan ventana/presentación, input
  físico, audio de dispositivo, sesión completa, matriz de compiladores y
  rendimiento aceptado por plataforma. Tampoco es R05 (Windows).
- Un intento con el probe completo (`--uni-probe`, secciones + ventana) no llegó
  a versus listo en 12 000 frames y registró 58 accesos sin mapear; por eso la
  evidencia de este informe usa la ruta calls-only. Investigar esa diferencia
  antes de usar el probe completo para aceptación.

## Siguiente paso

1. Buscar una entrada/evento natural que abra la ruta `0x01000000` y luego
   `0x02000000` de `0A2060` (o, para `0A23FE`, `[r5+1500] != 0` en la ruta
   `0x08000000`) y capturar RAM+Ctx **post-retorno** del callback, sin fabricar
   estado.
2. Ampliar el corpus calls-only a más escenarios de tag/saving shift y comparar
   callers/frames; el lote actual solo acredita repetición, no cobertura.
3. Mantener R01 bloqueado hasta que exista esa captura y el diferencial
   correspondiente.
