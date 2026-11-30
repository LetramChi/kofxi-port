# Cómo reproducir la decompilación de la BIOS y sus experimentos

Guía para rehacer todo desde un clon limpio del repo, en esta máquina o en otra.
Cada paso indica el resultado esperado; si no coincide, algo del entorno difiere.

## 1. Entradas que no están en git

| Archivo | Uso | Cómo se obtiene |
|---|---|---|
| `roms/bios0.ic23` | BIOS (128 KB, CRC 0x719b2b0b) | set `awbios` |
| `roms/ax3201p01.fmem1` … `ax320*m01.mrom*` | cart de KOF XI | set de MAME/flycast |
| `decrypted/ax3201p01.fmem1.dec` | ejecutable descifrado; los primeros 256 bytes son el header `SYSTEM_X_APP` que usa `trace_boot` | se descifra fuera del repo (motor en `src/aw_crypto.py`, flujo en `src/unpack.py`) |
| `~/Documents/Flycast CDI/kofxi.zip` + `awbios.zip` | juego y BIOS para flycast | mismos sets, zipeados. **Este `kofxi.zip` trae adentro `bios0.ic23`, `bios1.ic23` y `fpr-24363.ic48`**, y flycast busca la BIOS por CRC primero en el zip del juego (ver §8) |

## 2. Herramientas

- **Ghidra 12.1.2** en `~/ghidra_12.1.2_PUBLIC`. En aarch64 (Asahi) no trae
  decompilador nativo: compilarlo como dice `decomp/CONVENTIONS.md`
  § Herramientas de Ghidra.
- **PyGhidra**: venv con Python 3.11 en `~/.config/ghidra/ghidra_12.1.2_PUBLIC/venv`
  (receta en `scripts/ghidra/ghidra_common.py`). Abajo, `$PYG` es su `python`.
- **flycast parcheado**: `tools/flycast/README.md` (parche, commit base y build).
- **Host**: `cmake` ≥ 3.16, `gcc` (C99), `python3` con `capstone`, `zip`/`unzip`.
- **Ensamblador SH** (reconstrucción de la ROM, §8): `sudo dnf install binutils-sh-linux-gnu`
  (probado con GNU as 2.46.1).

## 3. Proyecto de Ghidra desde cero

```sh
$PYG scripts/ghidra/import_annotations.py bios --project ~/ghidra/kofxi_atomis.gpr --create
$PYG scripts/ghidra/export_annotations.py bios --project ~/ghidra/kofxi_atomis.gpr --no-snapshot --out /tmp/check
diff -r /tmp/check docs/decomp/bios/ | grep -v '^Only in'   # esperado: sin diferencias en ghidra_symbols.json/types.h
```

`import_annotations.py` importa la BIOS con base 0x00000000, recrea los bloques
de RAM y aplica nombres, firmas, tipos, labels y comentarios. El ciclo
export → import → export se prueba con `scripts/ghidra/test_roundtrip.sh bios`
(y con `--seed`, que ejercita todas las clases de anotación). Esperado:
`OK: roundtrip bios idéntico`.

Listados por función para grep (no se versionan):
`$PYG scripts/ghidra/export_decomp.py bios` → `decomp/_ghidra_export/bios/`.

## 4. Build y tests del C (Fase 3)

```sh
cmake -S decomp/bios -B build/bios \
  -DATOMISWAVE_BIOS_ROM=$PWD/roms/bios0.ic23 \
  -DATOMISWAVE_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/bios
(cd build/bios && ctest --timeout 120 --output-on-failure)
```

Esperado: 19/19 tests pasan, y `bios_trace_vs_flycast` imprime
`OK: 1072 transiciones idénticas`. Los `bios_path_*` comparan los caminos no
normales contra sus capturas de flycast (§9). Sin la ROM o el cart, los tests que los
necesitan se saltan (código 77) o no se registran.

### KOF XI

```sh
cmake -S decomp/kofxi -B build/kofxi \
  -DKOFXI_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/kofxi
(cd build/kofxi && ctest --timeout 300 --output-on-failure)
```

Esperado: `kofxi_startup` pasa e imprime
`startup: todas las comprobaciones pasaron`. Sin la imagen descifrada el test
sólo corre las hojas de `libc` y sale con 77 (salto). Qué fija ese test y su
cobertura por mutación: `docs/decomp/kofxi/progress.md`.

Los dos targets comparten `decomp/hal/`, así que un cambio ahí obliga a correr
las dos suites.

## 5. Experimento: traza MMIO del boot real (referencia de la Fase 3)

Captura con flycast parcheado (modo intérprete, sin GDB ni savestate; abre una
ventana de flycast y la cierra sola cuando la BIOS llega al salto al juego).
El script le da a flycast un **directorio de datos temporal** (`XDG_DATA_HOME`):
el camino NOTICE de la BIOS borra la SRAM del cart y flycast la guarda al salir
en `~/.local/share/flycast/kofxi.zip.nvmem`, así que sin ese aislamiento cada
captura borra los saves del juego (pasó el 2026-09-19 antes de agregarlo).

```sh
python3 scripts/capture_bios_mmio_trace.py --raw /tmp/bios_raw.jsonl --out /tmp/bios_rle.jsonl
python3 scripts/compare_bios_mmio_trace.py \
  decomp/bios/tests/fixtures/kofxi_boot_mmio_rle.jsonl /tmp/bios_rle.jsonl
```

Esperado: `2028 input records -> 1072 transitions` y
`OK: 1072 transiciones idénticas`. Replicado el 2026-09-19. El `raw_sha256`
de la traza cruda **no** se repite entre corridas (número de secuencia y
duración de los polls dependen del timing del host); lo que se compara son las
transiciones normalizadas (`scripts/normalize_bios_mmio_trace.py`).

Condiciones de esa corrida que la HAL stub replica en `trace_boot`: la flash de
backup de la BIOS está borrada, así que toma el camino NOTICE. (flycast sí
persiste la mitad alta de la flash en `<juego>.nvmem2`, pero con el directorio de
datos temporal arranca siempre desde la ROM, borrada en 0x18000.) flycast devuelve 0 en la primera lectura
de las monedas (salta el test de RAM) y 0xF después (muestra el logo), cable = 0
(PDTRA bits 9:8), RFCR se lee como 0x11.

## 6. Experimento: el Bloque X no se ejecuta en el boot normal

```sh
python3 scripts/probe_bios_block_x.py --duration 60 --entry-timeout 120 --log /tmp/block-x.jsonl
```

Esperado: código de salida 0 (el control positivo en 0x5C dispara, el juego
corre desde RAM y ninguna de las 24 entradas conocidas de `0x9E34–0xA640` se
ejecuta). Detalle del método y de la corrida corregida en
`docs/decomp/bios/block_x_runtime.md`.

## 7. Verificación estática de una función

Los agentes `decomp-verifier` comparan cada función C contra el asm
(`decomp/_ghidra_export/bios/*.asm` y la ROM con capstone). El estado y las
notas de cada función están en `docs/decomp/bios/progress.md`; el método, en
`decomp/CONVENTIONS.md` y `.claude/agents/`.

## 8. Reconstrucción de la ROM desde asm

`decomp/bios/asm/bootrom.s` es la fuente asm del bootrom (0x0000–0x09FF), con
etiquetas simbólicas para saltos, literal pools y punteros a datos. El resto de
la ROM se toma de la original con `.incbin` (no se versiona).

```sh
make -C decomp/bios/asm check      # esperado: build/bios0.ic23: OK (SHA1 b4c1a26b…)
```

El .s se generó una vez con `scripts/bios/gen_bootrom_asm.py` (no volver a
generarlo encima de cambios hechos a mano: se niega sin `--force`).

**Relocalización** (el bootrom sigue siendo correcto si cambia de tamaño):

```sh
scripts/bios/test_relocation.sh              # esperado: OK: 1072 transiciones idénticas
NEGATIVE=1 scripts/bios/test_relocation.sh   # esperado: DIVERGENCIA en la transición 24
                                             #           y "OK: el control negativo diverge"
```

La prueba inserta 16 bytes al final del bootrom (todos los datos se corren
+0x10), arranca esa BIOS en flycast y compara su traza con el fixture. El
control negativo deja fijo un puntero a tabla y tiene que divergir: eso prueba
que flycast está usando la BIOS construida. Para lograr eso hay dos detalles de
flycast: no busca la BIOS en la carpeta del juego (orden: `Dreamcast.BiosPath`,
directorio de datos, `ContentPath`) y busca por CRC antes que por nombre, empezando
por el zip del juego. Por eso la prueba usa una copia de `kofxi.zip` sin los
archivos de BIOS y pone su `awbios.zip` en el directorio de datos temporal
(`capture_bios_mmio_trace.py --bios-zip`). Pasar `Dreamcast.BiosPath` por
`-config` no funciona (es una opción de lista).

## 9. Validación de los caminos no normales contra flycast

```sh
scripts/bios/validate_paths.sh build/bios            # ~2 min, abre flycast varias veces
scripts/bios/validate_paths.sh build/bios --update-fixtures   # además regenera los fixtures
```

Esperado: `OK` en los 7 escenarios (cable1–3, idmatch, ramtest, error00,
error01). Cada uno captura la traza en flycast y la compara con `trace_boot`
en las mismas condiciones:

| Escenario | flycast | `trace_boot` |
|---|---|---|
| cable N | `--cable N` (`Dreamcast.Cable`) | `--pdtra N` |
| idmatch | segundo arranque sobre el mismo directorio de datos | `--flash-id-match` |
| ramtest | `KOFXI_AW_NO_RAMTEST_SKIP=1` | `--coins 0xF,0xF` |
| error00 | además `KOFXI_FAULT_SDRAM_ADDR=0x0C001000`, parada por inactividad | `--ram-fault 0x0C001000` |
| error01 | `KOFXI_FAULT_CART_HEADER_XOR=0`, parada a las 12000 líneas | `--header-xor 0 --event-limit …` |

ERROR 01 no termina (bucle de parpadeo) y se compara por prefijo con
`--vsync-edges`: cada ráfaga de lecturas de SPG_STATUS cuenta por los flancos
de VSYNC que esperó, porque la fase en que empieza (dentro o fuera del
blanking) depende del tiempo que tomó rellenar la VRAM, que la HAL stub no
modela. Los controles negativos del modo (quitar un vsync; comparar
"ID coincide" con la referencia) divergen.

La captura fija siempre `Dreamcast.Cable` (por defecto 0): sin eso flycast toma
el valor de `emu.cfg` y la referencia depende de la configuración local.
