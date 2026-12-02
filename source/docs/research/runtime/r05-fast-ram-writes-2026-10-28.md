# R05 E — store directo a RAM desde el código emitido (fast-writes) — 28-oct-2026

## Resultado

Se midió **un solo lever de memoria**: hacer que el store de RAM común del código
emitido escriba directo en RAM (parche
[`0061-fast-main-ram-writes.patch`](../../../recomp/patches/0061-fast-main-ram-writes.patch))
en lugar de pasar por la llamada virtual a `DcMemory::write32`. Con una **pareja
antes/después intercalada en la misma sesión** (B-A-B-A, mismos binarios congelados
y única diferencia el parche):

| Bloque | Binario | Host (s) | ms/frame | Guest/Host | p50 (ms) | p95 (ms) |
|---|---|---:|---:|---:|---:|---:|
| antes | `cb72489b…` (sin 0061) | 107,54 / 108,20 | 20,68 / 20,81 | 0,804 | 20,25 / 20,33 | 23,48 / 23,72 |
| después | `07f631a9…` (con 0061) | **99,19 / 99,47** | **19,08 / 19,13** | **0,873** | **18,71 / 18,74** | **21,89 / 21,80** |
| mediana | — | 107,87 → 99,33 | 20,74 → 19,10 | 0,804 → 0,873 | — | — |

**Efecto: −7,9 % de tiempo host (−8,54 s en 5 200 frames; −1,64 ms/frame; +8,6 %
de rendimiento guest/host).** La dispersión de la propia pareja intercalada es
0,62 % (antes) y 0,28 % (después), y la del control histórico de la receta es
3,40 % en `--headless` y 1,45 % en la pareja con ventana del 27-oct. El efecto se
separa de todas.

**Equivalencia guest intacta:** las 9 corridas de hoy (2 antes +3 después de los
bloques iniciales, más los 4 del intercalado) dieron `returncode 0` y salidas
**byte-idénticas** (`events.ndjson`, `replay-audio.wav`, `console-flash-final.bin`
y los 7 keyframes), idénticas a su vez a las del 27-oct. `kofxi.devices` y
`kofxi.resume` 2/2 PASS; `git diff --check` limpio.

**Decisión: palanca aceptada y conservada** (parche `0061`). **R05 permanece
abierto**: esto no es fullspeed (la corrida queda en 0,87× real) ni sustituye la
aceptación de plazos/audio del maestro, y no cambia el inventario de funciones.

## Receta e identidad

| Elemento | Valor |
|---|---|
| Binario antes del intercalado | `kofxi_boot_before.exe` SHA-256 `cb72489b96443f15e7f97382601d4e802d629f4c6eeaf11e8c6c6b7a69840161` |
| Binario después del intercalado | `kofxi_boot_after.exe` SHA-256 `07f631a9317244ddcd2846237267fb37159e22584ffededa801d26a37304f0bc` |
| Binario del bloque inicial “antes” | `a933275afeac1b7403c50a209f425c59655a06dc4cd196d9a50916d9e6198b99` (mismo código que el anterior; ver límites) |
| Parche | `recomp/patches/0061-fast-main-ram-writes.patch`, SHA-256 `744728e650876f15d2beaa53df09d62d52518fc1a8ae98f7c1efe3dbaae6f2b2`, 4 301 B |
| Compilador | MSVC 14.44.35207 (`cl` 19.44), `Release`, `/O2 /Ob2 /DNDEBUG`, `-std:c++20`, Ninja |
| Build | `build/recomp-win-window` (Immediate + linear, `scale=1`, audio habilitado) |
| Input | replay `artifacts/freeplay-windows/20261027T040623.410322Z` (65 739 frames de input), RTC seed 1, ventana de 5 200 frames |
| ROMs / flash | las `.dec` de `decrypted/`; flash inicial consola `7dff873d…`, AW BIOS `b5a41c37…` (idénticos en todas las corridas) |
| Environment | `KOFXI_C_FUNCS=none`, sin variables de instrumentación |
| Equipo | Windows, Intel Core i7-9750H (6C/12T), NVIDIA GeForce RTX 2070 Max-Q |

Comando por corrida (idéntico para todos los bloques, cambiando sólo `--binary` y
`--out`):

```
python scripts/run_recomp_arcade.py \
  --replay artifacts/freeplay-windows/20261027T040623.410322Z \
  --max-frames 5200 --binary <kofxi_boot_*.exe> --allow-binary-mismatch \
  --present-mode immediate --scale 1 --smooth-present --host-frame-times \
  --out artifacts/performance/r05-fastwrite-20261028-<bloque>
```

Directorios: intercalado `r05-fastwrite-20261028-ab-{B1,A1,B2,A2}`; bloques
iniciales `…-before-run{1,2}` y `…-after-run{1,2,3}`.

## Qué cambia el parche

El emisor etiqueta **todos** los stores con su PC (`m.writeN_at(pc, …)`, parche
`0019`): en el código emitido de KOF XI hay 39 321 `write32_at`, 7 316 `write8_at`,
6 799 `write16_at` y 3 056 `write_pair`, y **cero** `m.write32(`. Hasta ahora
`write32_at` hacía `WritePcScope` + llamada virtual a `DcMemory::write32`, que entra
en la hoja RAM de `store<T>()`. El parche añade, dentro de `write32_at`, un camino
directo cuando el store cae en RAM principal:

```cpp
if (fast_write_ram_ && is_main_ram(addr)) {
    std::memcpy(fast_write_ram_ + (addr & 0x00FFFFFFu), &value, sizeof value);
    return;
}
```

`DcMemory::enable_fast_writes()` arma `fast_write_ram_` a `ram_.get()` **sólo si**
no hay observación de stores activa (`!on_ram_write && !journaling &&
!tracing_writes()`), y se llama en `boot_main` una vez configurados todos los
observadores. Con cualquier observador armado, el puntero queda en `nullptr` y
`write32_at` ejecuta exactamente la ruta original.

## Auditoría de seguridad (por qué no altera la fidelidad)

1. **Región idéntica a la hoja existente.** `is_main_ram(addr)` es
   `(addr & 0xE0000000) != 0xE0000000 && (addr & 0x1C000000) == 0x0C000000`, el
   mismo predicado que ya usan la hoja de store de `DcMemory::store<T>()`
   (`dc_memory.cpp:273`) y la de load (`:242`). VRAM, OCRAM, flash, AROM, store
   queues y MMIO quedan fuera y conservan la ruta con todos sus efectos.
2. **Observadores.** `store<T>()` llama a `on_ram_write` aparte y toma su hoja
   rápida exactamente cuando `!journaling && !tracing_writes()`. El guardián de
   `enable_fast_writes()` es el complemento exacto, así que `--write-hash`,
   `--write-log`, `DREAM_WATCH_WRITE`, el journal y la sonda UNI
   (`on_ram_write`) siguen viendo todos los stores.
3. **PC de store.** El único consumidor de `write_instruction_pc` en producción es
   el observador `on_ram_write` de `uni_probe` (y herramientas que nunca llaman a
   `enable_fast_writes()`), todos bajo los mismos flags. Saltar el `WritePcScope`
   en el camino rápido no deja ningún PC rancio observable.
4. **Orden.** `kofxi_register_devices()` (que arma `on_ram_write` de la sonda)
   corre en `boot_main.cpp:1746`; el hash y el watch en 2060–2184; y
   `enable_fast_writes()` en 2217, después de todos.
5. **Ámbito mínimo.** Sólo se acelera `write32_at` (39 321 sitios). `write8_at`,
   `write16_at` y `write_pair` conservan la ruta virtual: quedan como candidatos
   futuros, no incluidos aquí para mantener el cambio local y reversible.

## Medición

### Pareja intercalada (evidencia primaria)

Cuatro corridas en la misma sesión, alternando binario (`scripts/analyze_host_frame_times.py`):

| Corrida | Binario | Host (s) | ms/frame | Guest/Host | p50 | p90 | p95 | p99 | máx | > plazo guest |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| B1 | sin 0061 | 107,5395 | 20,681 | 0,8066 | 20,2539 | 22,2742 | 23,4761 | 36,7365 | 92,46 | 4 920 |
| A1 | con 0061 | **99,1909** | 19,075 | 0,8744 | 18,7079 | 20,8125 | 21,8906 | 35,2702 | 91,92 | 4 548 |
| B2 | sin 0061 | 108,2035 | 20,808 | 0,8016 | 20,3306 | 22,4990 | 23,7161 | 37,5829 | 91,19 | 4 930 |
| A2 | con 0061 | **99,4734** | 19,130 | 0,8720 | 18,7387 | 20,7059 | 21,7990 | 35,4617 | 87,79 | 4 657 |

La mejora es **uniforme en toda la distribución** (no sólo en la cola): p50 baja
~7,8 %, p95 ~7,3 %, p99 ~5,5 %. El primer corrida de cada bloque no es más lenta
que la segunda, así que no hay sesgo de calentamiento.

### Bloques secuenciales iniciales (no usados para el efecto)

| Bloque | Binario | Corridas (s) | Mediana (s) | Guest/Host |
|---|---|---:|---:|---:|
| `…-before-run{1,2}` | `a933275a…` | 122,60 / 122,52 | 122,56 | 0,708 |
| `…-after-run{1,2,3}` | `07f631a9…` | 105,03 / 104,84 / 106,59 | 105,03 | 0,826 |

Estos dos bloques se midieron antes de descubrir que **el ambiente no es
estacionario entre bloques**: el mismo binario “después” (`07f631a9…`) midió
105,0 s en el bloque inicial y 99,3 s en el intercalado (**+5,7 %**), y el código
“antes” midió 122,6 s en el bloque inicial frente a 107,9 s ya reconstruido
(**+13,6 %**). El bloque “antes” inicial coincide con la pareja con ventana del
27-oct (109,94 / 111,54 s; mediana 110,74 s), lo que confirma que el valor fiable
“antes” es ~108–111 s y que el 122,6 s inicial estaba inflado por el ambiente. Por
eso **el efecto se calcula sólo con la pareja intercalada**, y los bloques
iniciales quedan registrados sólo como advertencia metodológica.

El intercalado no elimina la deriva: la controla, porque cualquier deriva lenta
afecta por igual a las corridas vecinas de ambos binarios. (El build de 8 hilos
usado para preparar los binarios terminó a las 10:00:52; el bloque “después”
inicial arrancó 34 s más tarde y el intercalado ~15 min después, sin builds en
curso — coherente con una perturbación térmica/ambiental que se disipa.)

## Equivalencia guest, audio, flash y pruebas

| Artefacto | SHA-256 (primeros 16) |
|---|---|
| `events.ndjson` | `5bbbb58037edef13` |
| `replay-audio.wav` | `2f71a8df5a5a57ba` |
| `console-flash-final.bin` | `4f3d39563cc3eb1e` |
| keyframe 0 / 1378 (`.ram`) | `41e3be22953b1500` / `ad1baa93514546db` |

Idénticos en las 9 corridas de hoy y en las del 27-oct: **el parche no cambia el
estado guest, los eventos, el audio ni la flash**, como predice la auditoría de
seguridad.

Regresiones y limpieza (mismo preset/toolchain):

- `ctest -R '^kofxi\.(devices|resume)$'` → **2/2** PASS.
- `git diff --check` → limpio.
- `boot_tree` reproducido **byte a byte** contra el staging canónico del submódulo
  + todos los parches (29/29 ficheros idénticos) tras reconfigurar: `0061` es la
  única fuente de verdad y no se editó el submódulo. Las cuatro rutas tocadas ya
  estaban en `_patched_files`.
- Estado final del árbol: con `0061` restaurado y reconstruido, `kofxi_boot.exe`
  enlaza a `02c1f5b37903c7449cfa1ad246f1ba9515efe367473c3b76d81fea1f75129ebb`
  —**mismo estado de fuentes que el `07f631a9…` medido, hash de enlace distinto**
  (ver «Límites»)—, staging 29/29 y `ctest` 2/2 en verde. `git status` sólo muestra
  el parche `0061` y el presente informe sin commitear.

## Decisión

**Palanca aceptada y conservada.** Un cambio local, reversible, de un solo parche,
cuyo efecto aislado (−7,9 %) supera con holgura la dispersión (≤3,40 %) sin tocar
fidelidad, ciclos, orden guest, audio ni MMIO. `--write-hash`, `--write-log`,
`DREAM_WATCH_WRITE` y la sonda UNI conservan su comportamiento por construcción.

No cierra R05: la corrida queda en 0,87× real (5 052 de 5 199 intervalos siguen
sobre el plazo guest), no es aceptación fullspeed ni equivalencia SH-4
independiente, y **no se cambia ningún estado del inventario de funciones** por una
medición de rendimiento.

## Límites

- Dominio: un tramo libre de 5 200 frames (menú y pelea temprana) de un replay, en
  el equipo declarado; no cubre combate largo, sesión completa ni hardware físico.
- El host se mide con `--host-frame-times` sobre ventana Immediate + linear
  `scale=1`; los intervalos de VBlank no son tiempos exclusivos por función.
- La mejora no se descompone por símbolo (requiere perfilador, prohibido en las
  corridas de tiempo); la expectativa algorítmica (≈10 % de `write32` + overhead de
  llamada) es coherente con lo medido, pero eso es un argumento, no una medición.
- **El enlazado no es reproducible bit a bit**: el mismo código enlazado dos veces
  produce SHA-256 distintos (timestamp/GUID del PE). El hash identifica un enlace,
  no un estado de fuentes; por eso la identidad A/B se da como par de binarios
  congelados y la diferencia de código se documenta, no se infiere del hash.
- La deriva ambiental entre bloques (hasta ~13,6 % aquí) obliga a comparar con
  pareja intercalada, no con bloques secuenciales; el control de dispersión
  histórico (3,40 % / 1,45 %) no la acota.
- No se ensayaron las extensiones obvias (`write8_at`/`write16_at`/`write_pair`),
  ni un store de 64 bits, ni el área de store queue: quedan como candidatos
  medidos pendientes, no como parte de este cambio.

## Referencias

- [Subplan de hotspots R05](../../plans/plan-r05-hotspots-windows-2026-10-27.md)
- [Desglose diagnóstico de `write32` (frente A)](r05-write32-split-stats-2026-10-27.md)
- [Baseline de rendimiento Windows (R05)](r05-windows-performance-baseline-2026-10-27.md)
- [Costo de excepciones C++/SEH y control de dispersión](cpp-seh-exception-cost-measurement-2026-10-27.md)
- [Historia del fastpath y de los parches 0022/0023/0036](../../recomp/performance.md)
