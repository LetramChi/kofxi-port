# F7. Segundo compilador: build del juego, comparador y estado logico por frame

Fecha: 2026-10-15. Continua `docs/research/runtime/f7-desktop-matrix-2026-10-13.md`, cuyo punto
abierto 3 dejaba pendiente comparar el estado logico por frame entre builds «por presupuesto de
disco». Lo que hay ahora: `kofxi_boot` compila con clang, un comparador tambien, y la misma corrida
de arcade da el mismo estado por frame en los dos compiladores, con controles que demuestran que el
comparador no da verde por construccion. Convencion: rutas y comandos; lo no observado se marca.

## 1. Alcance de esta pieza

El plan pide (F7) «construir pronto nucleo y comparadores en cada arquitectura» y «comparar el estado
logico por frame entre arquitecturas». Como la unica arquitectura disponible es x86-64 (aarch64 sin
toolchain; Windows y macOS sin equipo, segun la matriz del 13 de octubre), lo que se puede hacer hoy es
su forma mas cercana: **dos compiladores sobre la misma arquitectura**, que es la que ejercita
supuestos de tamano, signo, FPU y orden de evaluacion. No sustituye a la comparacion entre
arquitecturas y asi queda declarado.

## 2. El juego compila con clang

```sh
cmake --preset linux-x86_64-clang-release -S recomp
cmake --build build/recomp-clang --target kofxi_boot --parallel 8
```

- `build/recomp-clang/games/kofxi/kofxi_boot` (19.250.216 B) enlaza; el de gcc mide 40.736.056 B.
- Las banderas relevantes son las mismas en los dos arboles
  (`build/<build>/games/kofxi/CMakeFiles/kofxi_boot.dir/flags.make`):
  `-O3 -DNDEBUG -std=gnu++20 ... -ffp-contract=off -frounding-math`. Es decir, la contraccion y el
  redondeo de coma flotante los fija el sistema de build, no el compilador: sin eso la comparacion de
  estado por frame no significaria lo mismo.

**Nota de metodo medida**: dos `cmake --build` simultaneos sobre el mismo arbol **rompen el enlazado**.
Ocurrio aqui: el segundo build rehizo `gen/kofxi_part_00.cpp.o` mientras el primero enlazaba, y el
enlace fallo con `clang++: error: no such file or directory: 'CMakeFiles/kofxi_boot.dir/gen/kofxi_part_00.cpp.o'`.
Con un unico build el enlazado termina en 18 s (los objetos ya estaban). Un build por arbol a la vez.

## 3. Un comparador compila y pasa con el segundo compilador

```sh
cmake --build build/recomp-clang --target kofxi_verify_uni_action_metadata --parallel 8
./build/recomp-clang/kofxi_verify_uni_action_metadata decrypted/ax3201p01.fmem1.dec
# PASS: 262144 cases; action metadata r0, ordered reads, no external writes
```

Es el mismo PASS (262144 casos) que da el build de gcc, con el mismo alcance declarado en
`f4-input-command-classes-2026-10-11.md` §8.9 (esa consulta de metadatos sobre tablas sinteticas, no
el despachador ni el emparejador).

## 4. Estado logico por frame: gcc contra clang

| paso | valor |
|---|---|
| escenario | `artifacts/arcade-runs/20261010T020041.480546Z` (replay con su `inputs.csv`, seed 1) |
| frames | 6000, `--keyframe-every 0`, headless |
| binario de referencia | `build/recomp/games/kofxi/kofxi_boot` sha256 `563d6b319bc82259…` |
| binario candidato | `build/recomp-clang/games/kofxi/kofxi_boot` sha256 `3c5950ff49a9ad47…` |
| sesiones | ambas `status=complete`, 6000 frames capturados |
| campos comparados | `input_p1`, `input_p2`, `pad1`, `scene`, `scene_counter`, `clock_real`, `timeover`, `result`, `fighters`, `actors` |
| resultado | **6000 frames comparados, campos identicos** |

Evidencia: `docs/research/runtime/f7-gcc-versus-clang-2026-10-15.json` (incluye las dos cadenas de
transiciones de escena, los hashes de las capturas y los dos `binary_sha256`).

### Controles que prueban que el comparador no da verde por construccion

`scripts/compare_recomp_builds.py` es nuevo y nace con tres controles ejecutados sobre las mismas
capturas:

| control | construccion | resultado |
|---|---|---|
| campo ausente | copia de la candidata sin el campo `actors` en cada frame | **falla**: `faltan campos pedidos: {'reference': [], 'candidate': ['actors']}` |
| candidata truncada | copia cortada en 3000 frames | **falla**: `la captura candidata se agota tras 3000 frames comparados y la referencia sigue` |
| diferencia sembrada | copia con la escena del frame 3999 alterada (`xor 0xFFFF`) | **1 diferencia**, campo `scene`, frame 3999 (referencia `50463491` contra candidata `50527484`) |

El comparador ademas exige `status=complete` en las dos sesiones, que los campos pedidos existan, que
la candidata no se agote antes y que la comparacion alcance `--max-frames` cuando se pide.

### 4.bis El corpus de aceptacion completo con clang

```sh
python3 scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml \
  --binary build/recomp-clang/games/kofxi/kofxi_boot --out-root <scratch> \
  --matrix docs/research/runtime/f7-corpus-clang-2026-10-15.json
```

**26 casos, 26 aceptados** (`accepted` en el JSON; 3545 s de pared; las capturas quedaron fuera del
repositorio). Es la misma matriz de 26 celdas del corpus, con sus dos mitades (base
`KOFXI_C_FUNCS=none` y candidata) corridas **dentro del binario de clang**: mide el diferencial de ese
build, no entre builds. Acredita que el corpus de aceptacion no depende del compilador; **no** acredita
por si solo la equivalencia entre los dos builds (eso lo cubre §4), ni la equivalencia de contexto CPU,
**RAM global** ni **IRQ** (cada celda declara su `scope`: estado de jugadores muestreado y eventos de
versus, sin RAM fuera de los objetos de jugador ni estado de dispositivos), ni el resto de los criterios
de F7 (otras arquitecturas, graficos/audio/entrada por sistema, presupuestos de rendimiento).

Artefactos versionados: `f7-corpus-clang-2026-10-15.json` (resultado por celda) y
`f7-corpus-clang-2026-10-15-manifest.json` (procedencia, generado con
`scripts/make_matrix_manifest.py`). **Su procedencia es `reconstructed_after_capture_cleanup`**: el
manifiesto lleva los hashes de los ficheros **de hoy** (binario `3c5950ff…`, spec `df57d7e3…`, flash
`7dff873d…`) y el `mtime` del binario (14:46) es anterior a la corrida (15:02-15:58), pero **no** hay
identidad observada en el momento de la corrida porque las capturas por celda se limpiaron; lo unico
observado *dentro* de la corrida es el chequeo del comparador
(`source_identity: matched_binary_and_initial_flash_no_uni_probe`). Para las proximas corridas el
manifiesto se genera **antes** de limpiar, leyendo `binary_sha256`, `initial_console_flash_sha256` y los
hashes de instrumentacion de cada `scenario.json`, que el runner si registra.

## 5. Coste del host y contadores del invitado

De los informes de las dos capturas comparadas (6000 frames, headless, sin audio) y de una segunda
pasada del mismo comando y el mismo entorno de replay bajo `/usr/bin/time -v`:

| medida | gcc | clang |
|---|---|---|
| tiempo de host (informe de la captura) | 69,74 s (1,4x tiempo real) | 63,58 s (1,6x) |
| tiempo de pared (`time -v`, misma carga) | 68,85 s | 63,94 s |
| RSS máximo (`time -v`) | 128.052 KB (125 MiB) | 115.396 KB (113 MiB) |
| tiempo de invitado emulado | 100,100 s / **20.019.926.710 ciclos** | **idéntico** |
| pc final | `0x8C059DAA` | idéntico |
| interrupciones entregadas / RTEs de cambio de tarea | 57.828 / 5.845 | idéntico |
| PVR | 5.943.766 chunks de TA, 5627 renders, 5626 swaps | idéntico |
| ch2 DMA | 28.200 transferencias (189.708.608 B de TA) | idéntico |

Dos lecturas:

1. **El invitado es el mismo en los dos compiladores**, y no solo en los campos muestreados: el
   `diff` de los dos `report.txt` **sin la línea `host:`** esta **vacio**, es decir coinciden el
   numero de ciclos, el pc final, las interrupciones, los RTEs con sus PCs, los contadores de PVR y
   los de DMA. Es la corroboracion mas fuerte que se puede dar en esta maquina de que la traduccion
   no depende del compilador.
2. **El host cambia**: clang tarda un ~8% menos de pared y usa un ~10% menos de RSS en esta corrida.
   De paso queda medida la frecuencia del emulador headless: **1,4-1,6x** el tiempo real de la
   consola.

Los presupuestos de rendimiento «para hardware concreto» que pide F7 siguen **sin definir**: lo de
arriba es una medida en una maquina, un escenario y sin GPU ni dispositivo de audio, no un presupuesto.

## 6. Limites

- Es la misma arquitectura y la misma maquina: **dos compiladores, no dos arquitecturas**. aarch64,
  Windows y macOS siguen sin toolchain o equipo (matriz del 13 de octubre) y no cuentan como hechos.
- Solo se comparan los campos que el evento `frame` muestrea. **No** se declara equivalencia de
  contexto CPU, RAM global, IRQ ni ciclos: dos builds del mismo codigo no tienen por que emitir la
  misma secuencia de instrucciones. (En esta corrida los ciclos *coinciden*, y eso es lo que se
  reporta; no es un teorema sobre pares de compiladores.)
- El corpus de aceptacion de F7 (las 26 celdas de la matriz sin interprete) **no** se ha repetido con
  clang: lo comparado es una corrida de 6000 frames. Repetir el corpus con el segundo compilador queda
  pendiente y es el siguiente paso natural de esta fase.

## 7. Reproduccion

```sh
cmake --preset linux-x86_64-clang-release -S recomp
cmake --build build/recomp-clang --target kofxi_boot kofxi_verify_uni_action_metadata --parallel 8
python3 scripts/make_arcade_replay_variant.py \
  --source artifacts/arcade-runs/20261010T020041.480546Z --out /tmp/f7-a
for b in recomp recomp-clang; do
  python3 scripts/run_recomp_arcade.py --replay /tmp/f7-a --out /tmp/f7-$b \
    --binary build/$b/games/kofxi/kofxi_boot --max-frames 6000 --headless \
    --keyframe-every 0 --allow-binary-mismatch
done
python3 scripts/compare_recomp_builds.py --reference /tmp/f7-recomp --candidate /tmp/f7-recomp-clang \
  --out /tmp/f7.json --max-frames 6000
```
