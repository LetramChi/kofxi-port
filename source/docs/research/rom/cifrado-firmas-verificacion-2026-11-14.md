# Cifrado, firmas y verificación de romsets (KOF XI Atomiswave)

Fecha: 2026-11-14
Alcance: KOF XI (Atomiswave, Type 2). Los valores de otros juegos solo se
mencionan para contraste.

## 1. Resumen

- **No existe firma digital** en Atomiswave. No hay PKI, ni manifiesto firmado,
  ni hash autenticado. Solo hay cifrado simétrico con una clave fija por juego
  y un header de arranque.
- La clave **no es universal**: KOF XI usa `0xd3`; KOF NeoWave `0x99`; NGBC
  `0xa0`. La aplica el emulador o el hardware, no el `.zip`.
- **Que un romset funcione en Flycast no demuestra que sea el original ni que
  esté íntegro.** Flycast usa el CRC32 como identificador para localizar cada
  blob y, si no coincide, cae al nombre. No autentica el contenido.
- La verificación correcta se hace por capas: contenido (CRC/SHA), llave y
  header, estructura del filesystem, y equivalencia runtime. Ninguna capa
  sustituye a las demás.
- Caso `kofxi mad gear.zip` (2026-11-14): **descifra bien con `0xd3`**, los 7
  MROM coinciden con el original (CRC32/SHA-1/SHA-256), la estructura G1ROM
  parsea, y el único cambio es un parche de 139 palabras en `fmem1`. No hay
  firma que verificar.
- El EPR parcheado cambia el checksum que exige el ASIC: de `0xD3` a `0x61`.
  `kofxi.key` no es la clave `0xd3`; es un archivo de 4 B del AW Multi/dumper.
  Falta confirmar que ese `.key` codifique `0x61`.
- El parche también se portó a la GDI de Dreamcast (`track04.iso`): 135 palabras
  aplicadas, 4 ya presentes, 0 conflictos. La GDI ya va descifrada y no usa el
  checksum del ASIC.

## 2. Qué existe y qué no

| Elemento | ¿Existe? | Para qué sirve |
|---|---|---|
| Cifrado Atomiswave | Sí, clave de 8 bits | Ofuscar el cartucho; el emulador descifra al vuelo |
| Checksum del ASIC | Sí | Exige que el checksum de 8 bits del código descifrado sea igual a la clave; si no, bloquea el acceso a MPR |
| Header de boot | Sí (`AtomiswaveBootID`) | Board, vendor, título, fecha, entry points, `mpr_offset` |
| CRC32 por archivo | Sí | Identificador para localizar blobs y detectar corrupción |
| Firma digital | **No** | Nada |
| Hash autenticado / manifiesto firmado | **No** | Nada |

La clave de KOF XI se descompone así (`docs/research/rom/kofxi-rom.md`):

| Bits | Campo | Valor para `0xd3` |
|---|---|---|
| 0-3 | índice XOR | `xor_table[3] = 0x4BE3` |
| 4-5 | set de S-boxes | set 1 |
| 6-7 | permutación | permutación 3 |

El cifrado depende de la dirección (periodo de 128 KB). Por eso un mod que mueve
datos debe re-cifrarlos en su dirección nueva; `make pack` ya lo hace con
`base_word_addr = spec.offset // 2`.

Además del cifrado, el ASIC comprueba un **checksum de 8 bits** del código ya
descifrado: suma de cada byte con sus nibbles intercambiados, sobre el rango
`[0x100, 0x100 + u32@0x68)`. Ese valor debe ser igual a la clave del cartucho;
si no coincide, el ASIC no permite acceder a los MPR-ROM. En el KOF XI original
da exactamente `0xD3`. Esto es lo que hace que un EPR parcheado necesite una
clave distinta de `0xD3` en hardware real.

## 3. Qué demuestra Flycast y qué no

| Afirmación | ¿La demuestra Flycast? |
|---|---|
| El zip se abre y los blobs se encuentran | Sí |
| `0xd3` descifra header y código suficiente para arrancar | Sí |
| La ruta probada no explota | Sí, solo esa ruta |
| Es el dump original / íntegro | **No** |
| Todos los MROM están bien | **No** |
| No tiene parches silenciosos | **No** |
| Todo el juego funciona | **No** |
| Funciona en hardware real | **No** |
| Está "firmado" | **No existe tal cosa** |

Contraejemplo documentado: el zip "bilinear" de la comunidad arrancaba en
Flycast y aun así anulaba dos funciones y forzaba una constante
(`docs/research/runtime/rom-mod-incident-2026-11-05.md`). Flycast también
ejecutó ese set.

Matiz importante: `docs/research/rom/kofxi-rom.md` §8 decía que Flycast
"verifica la integridad" con CRC32. La evidencia del incidente muestra que no es
una compuerta de integridad: es un identificador. Si el CRC no coincide, Flycast
carga por nombre. Un CRC distinto no es un fallo de descifrado.

## 4. Protocolo de verificación

### Capa 1 — Contenido

```sh
python3 scripts/verify_rom.py --zip "kofxi mad gear.zip"
python3 scripts/verify_rom.py --decrypted          # .dec y payload
```

Sale `1` si algún fichero no coincide con el set esperado. En un mod **siempre**
saldrá `1` en `fmem1`; eso no significa que el cifrado esté mal.

### Capa 2 — Llave y header

Descifrar los primeros 112 B con `0xd3`; deben salir `SYSTEM_X_APP`, vendor,
título y entry points plausibles:

```sh
python3 - <<'EOF'
import sys, zipfile; sys.path.insert(0, 'src')
from aw_crypto import AWCrypto
c = AWCrypto(0xd3)
z = zipfile.ZipFile('kofxi mad gear.zip')
d = c.decrypt_buffer(z.read('ax3201p01.fmem1')[:112], 0)
print(d[:16], d[16:48].rstrip(b'\0'), d[48:80].rstrip(b'\0'), d[80:88])
EOF
```

Si con `0xd3` sale basura, el set no es KOF XI o está corrupto. Otros valores
(`0x99`, `0xa0`, `0x00`) también deben dar basura.

### Capa 3 — Estructura

- `ZipFile.testzip()` debe devolver `None` (CRC internos del zip correctos).
- Descifrar los 8 blobs y parsear el G1ROM: el buffer MPR debe dar un
  filesystem válido.
- Tamaños exactos: `fmem1` 8 388 608 B; cada MROM 33 554 432 B.

### Capa 4 — Equivalencia runtime

Comparar contra Flycast como oráculo (capturas, guiones, EQ-01). Un arranque no
es aceptación runtime. El runtime recompilado tiene además la guarda
`KOFXI_ALLOW_OTHER_ROM=1` para no compilar por accidente un `fmem1` que no sea
el del manifiesto.

## 5. Caso: `kofxi mad gear.zip`

### 5.1 Identificación

| Dato | Valor |
|---|---|
| Tamaño | 232 886 696 B |
| SHA-256 del zip | `da83a6295b7e3ee310c1782086d6e9d30e507866c9f1697970d41d84723e912f` |
| Entradas | 10 (8 ROM + `kofxi.key` + `kofxi.bmp`) |
| `fmem1` CRC32 | `8f942ae7` |
| `fmem1` SHA-256 | `5d2e2054d270f49ec1e90ce3bdf530375a3e146138958c6728b6df89ebb39d14` |

El `.zip` está reempaquetado (`fmem1` con fecha 2026-11-13), así que su hash
global no tiene por qué coincidir con el de referencia. Mandan los ficheros.

Referencia prístina subida a la raíz (`ax3201p01.fmem1`, 2026-11-14):

| Dato | Valor |
|---|---|
| CRC32 | `6dbdd71b` |
| SHA-1 | `cce3897b104f5d923d8136485fc80eb9717ff4b5` |
| SHA-256 | `4131ec97f94f5311f40888342436b8aec59ee98e9359d971cf0f8a4a2543db39` |
| Imagen descifrada | `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |

Ese último hash es exactamente el `binary_sha256` del manifiesto
(`docs/decomp/kofxi/function_manifest.json`). La referencia es genuina.

### 5.2 Descifrado: PASS

Los 8 ficheros descifran con `0xd3` y conservan su tamaño. Header resultante:

| Campo | Valor |
|---|---|
| Board | `SYSTEM_X_APP` |
| Vendor | `SNK-PLAYMORE` |
| Título | `THE KING OF FIGHTERS XI` |
| Fecha | `20051025` |
| `gamePC` / `testPC` | `0x8C010000` / `0x8C010000` |
| `mpr_offset` | `0x02000000` |

Con `0x99`, `0xa0` y `0x00` el header sale basura, como corresponde. Además,
`encrypt(decrypt(fmem1))` reproduce el `fmem1` del zip byte a byte: el parche
está re-cifrado de forma consistente con `0xd3`, no solo "descifrable".

### 5.3 Integridad: MROM intactos, `fmem1` modificado

| Fichero | CRC32 | Estado vs original |
|---|---|---|
| `ax3201p01.fmem1` | `8f942ae7` | **distinto** (mod) |
| `ax3201m01.mrom1` | `7f9d6af9` | OK |
| `ax3202m01.mrom2` | `1ae40afa` | OK |
| `ax3203m01.mrom3` | `8c5e3bfd` | OK |
| `ax3204m01.mrom4` | `ba97f80c` | OK |
| `ax3205m01.mrom5` | `3c747067` | OK |
| `ax3206m01.mrom6` | `cb81e5f5` | OK |
| `ax3207m01.mrom7` | `164f6329` | OK |

Es decir: gráficos, sonido y datos del filesystem no cambian. El mod es
exclusivamente de código en `fmem1`.

### 5.4 Estructura: PASS

| Comprobación | Resultado |
|---|---|
| `ZipFile.testzip()` | `None` (sin errores de CRC internos) |
| Descifrado de los 8 blobs | OK, tamaños exactos |
| Buffer MPR | 234 881 024 B |
| Entradas G1ROM | 1 060 |
| Archivos G1ROM | 1 057 |

La estructura coincide con el set original. Un `fmem1` corrupto no habría
llegado hasta aquí con header válido y entry points coherentes.

### 5.5 Diff del parche

Comparado contra la referencia prístina, el `fmem1` del mod tiene **139 palabras
distintas en 16 grupos**, todas dentro del primer MB de los 8 MB del EPR. No hay
cambios en el header, en los entry points, en `mpr_offset` ni en el resto del
EPR.

| Offsets (EPR) | Guest | Span | Qué hace |
|---|---:|---:|---|
| `0x000622` | `0x8C000622` | 2 | `or r4,r0` → `nop` en un helper de inicialización |
| `0x0562BC` | `0x8C0562BC` | 128 | reescribe una función y su literal pool; añade un segundo cuerpo en `0x8C0562EC` |
| `0x05675A` | `0x8C05675A` | 2 | `mov #0,r2` → `mov #-1,r2` |
| `0x0579E4` | `0x8C0579E4` | 2 | `bf` → `bra` (salto incondicional) |
| `0x059B74` | `0x8C059B74` | 4 | puntero de literal pool |
| `0x0A9184` | `0x8C0A9184` | 2 | `or r1,r0` → `nop` |
| `0x0A9208` | `0x8C0A9208` | 2 | `or r2,r1` → `nop` |
| `0x0BE1E0` | `0x8C0BE1E0` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0BE4E4` | `0x8C0BE4E4` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0CA83C` | `0x8C0CA83C` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0CA8E4` | `0x8C0CA8E4` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0CAA24` | `0x8C0CAA24` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0CAAC0` | `0x8C0CAAC0` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0CAB94` | `0x8C0CAB94` | 4 | puntero `0x8C06625C` → `0x8C0F8790` |
| `0x0E8890` | `0x8C0E8890` | 52 | reescribe un selector; comprueba `byte == 8`, lee dos globals y salta indirectamente |
| `0x0E88E2` | `0x8C0E88E2` | 60 | continuación del selector anterior |

El *span* incluye palabras sin cambio dentro del grupo; el total real de
palabras modificadas es 139.

Coherencia observada:

- Los **7 punteros** que antes apuntaban a `0x8C06625C` ahora apuntan todos a
  `0x8C0F8790` (7/7). En la imagen original `0x8C0F8790` no tenía referencias
  como puntero de 32 bits; el mod lo convierte en el destino común.
- El bloque de `0x0E8890` decodifica como SH-4 coherente (`mov.l`, `tst`,
  `bt`, `jmp @r1`), no como basura aleatoria.
- El bloque de `0x0562BC` copia 3 registros de 8 bytes con stride `0x1F8` y
  salta a `0x8C0CA038`; encaja con una rutina de carga de datos de escenario.
- La referencia **no es** el mod "bilinear": en los tres puntos que el bilinear
  cambia (`0x06C954`, `0x06EF94`, `0x07119C`), este set mantiene el original.

Interpretación probable: parche de habilitación/selección de escenario ("Mad
Gear") sobre el `fmem1` prístino. Es un cambio de comportamiento deliberado, no
corrupción.

### 5.6 `kofxi.key` y `kofxi.bmp`: archivos del AW Multi

No son blobs del cartucho ni una firma. Son el par que usa el **Atomiswave
Multi de aje_fr**: `kofxi.bmp` es el banner monocromo 128×52 de su menú (aquí
"THE KING OF FIGHTERS XI / MAD GEAR / 256") y `kofxi.key` es el fichero de
clave de 4 bytes que el multi espera en su formato de SD para configurar la
emulación del CPLD del cartucho. Flycast y MAME no los leen; para ellos el zip
sigue teniendo 8 blobs.

| Fichero | Tamaño | Contenido | Quién lo usa |
|---|---:|---|---|
| `kofxi.key` | 4 B | `5B D1 00 00` | AW Multi (clave cruda del CPLD) |
| `kofxi.bmp` | 978 B | banner 128×52×1 | Menú del AW Multi |
| `ax3201f01.bin` (set MAME completo) | 4 B | `00 0A 4B E3` | Referencia del cartucho original; MAME lo cita junto a `key = d3` |
| `sprtshot.key` (dumper oficial) | 4 B | `6D E9 00 00` | Ejemplo del mismo formato |

Evidencia de que es un formato del multi/dumper:

- Mismo tamaño y formato que `sprtshot.key` del dumper oficial (`awdumper`),
  acompañado de un BMP de 128×52×1.
- `kofxi.key` y `sprtshot.key` comparten fecha `2023-05-01 15:25:42`; el BMP de
  KOF XI se retocó después (2026-11-12) para el banner "MAD GEAR".
- No coincide con la clave de 8 bits (`0xd3`) ni con el fichero de clave del
  set MAME completo (`ax3201f01.bin` = `00 0A 4B E3`).

La clave de 8 bits no es lo mismo que el archivo `.key`. En el set MAME
completo de referencia, el fichero asociado al cartucho es `ax3201f01.bin`
(4 bytes, `00 0A 4B E3`); MAME lo cita al lado de
`ROM_PARAMETER(":rom_board:key", "d3")`. Es decir: `0xd3` es la representación
canónica que usan MAME/Flycast; el fichero de 4 bytes es el dato crudo del
cartucho. Que `kofxi.key` no sea `0xd3` es normal.

Lo que sí es crítico es el checksum del ASIC:

| Imagen | Checksum `[0x100, 0x100+u32@0x68)` | Clave que exige el ASIC |
|---|---:|---|
| KOF XI original | `0xD3` | `0xD3` |
| KOF XI "mad gear" | `0x61` | `0x61` |

El parche cambia 139 palabras, así que el checksum pasa de `0xD3` a `0x61`.
En hardware real, el EPR parcheado **no puede usar `0xD3`**: el ASIC bloquearía
el acceso a los MPR. Necesita una clave/CPLD que produzca `0x61`. El AW Multi
existe precisamente para eso (su autor documentó la ingeniería inversa del
checksum), y por eso el paquete incluye un `.key`.

Reproducible:

```sh
python3 - <<'EOF'
import sys, struct, zipfile; sys.path.insert(0, 'src')
from aw_crypto import AWCrypto
c = AWCrypto(0xd3)
dec = c.decrypt_buffer(zipfile.ZipFile('kofxi mad gear.zip').read('ax3201p01.fmem1'), 0)
n = struct.unpack_from('<I', dec, 0x68)[0]          # 0x00122820
sw = lambda b: ((b << 4) | (b >> 4)) & 0xff
print(hex(sum(sw(b) for b in dec[0x100:0x100+n]) & 0xff))   # 0x61
EOF
```

¿`5B D1 00 00` es la clave correcta para `0x61`? No se puede saber solo con
esos 4 bytes: el formato del `.key` no es la clave de 8 bits, parece ser el
dato crudo del CPLD/key chip, y la relación no es una transformación simple
(probamos sumas, XOR, CRC8 y CRC16 y no encaja). Hay dos posibilidades:

1. El `.key` fue regenerado para el EPR parcheado y codifica `0x61` → debería
   funcionar en el AW Multi.
2. El `.key` es un dump del cartucho original (codifica `0xD3`) → en hardware
   real el EPR parcheado fallaría el checksum al acceder a MPR.

La fecha de 2023 y el parecido con `sprtshot.key` apuntan a un dump de dumper,
pero no es concluyente. La prueba definitiva es arrancarlo en el AW Multi: si
entra al juego y carga escenario/personajes, la clave es válida; si da error de
cartucho o se queda sin acceso a MPR, hay que regenerar el `.key` para `0x61`
con la herramienta del multi o pedírselo a quien hizo el parche.

### 5.7 Límites de esta verificación

- No se ejecutó el set en Flycast ni en hardware real: no hay prueba runtime de
  que el escenario funcione ni de que no rompa otras rutas.
- La seguridad semántica de un parche de código no se demuestra solo con
  bytes. El análisis estático muestra contención y coherencia, no equivalencia
  funcional.
- El manifiesto tiene funciones sin nombre y tamaños de cuerpo parciales; el
  escaneo de referencias a literales cubre lo declarado, no el 100 % del binario.
- No hay firma que verificar. Cualquiera puede re-cifrar con `0xd3`.

### 5.8 Port a la GDI de Dreamcast (2026-11-14)

Se portó el mismo parche a `King of Fighters XI GDI/`. La GDI guarda el código
EPR **ya descifrado** en `track04.iso`, con el mapeo:

```
track04[off] = fmem1[off + 0x100]
```

Resultado:

| Dato | Valor |
|---|---|
| Palabras del parche | 139 |
| Aplicadas en `track04` | 135 |
| Ya presentes en la GDI | 4 (dos NOPs de filtrado, `mov #-1,r2`) |
| Conflictos | 0 |
| `track04.iso` original | `93c36dae…` |
| `track04.iso` parcheado | `12cdc315…` |
| IPS (`madgear_track04.ips`) | 355 B, `3858b9f4…` |

Las 28 diferencias propias de la conversión Dreamcast se conservan; no se toca
`track01`, `track02` ni `track03` (MPR/G1ROM ya descifrado). El artefacto vive en
`build/kofxi_madgear_gdi/` (ignorado por git) con README e IPS.

Método versionado y reproducible:

```sh
python3 scripts/kofxi/port_madgear_to_gdi.py \
    --gdi "King of Fighters XI GDI" \
    --fmem ax3201p01.fmem1 \
    --mad "kofxi mad gear.zip" \
    --out build/kofxi_madgear_gdi
```

La prueba está en `tests/test_port_madgear_to_gdi.py` (6 casos: diff, aplicar,
ya aplicado, conflicto, track equivocado y round-trip del IPS).

Notas de rendimiento y decodificación:

- La GDI **no decodifica Atomiswave en runtime**: código y MPR ya están
  descifrados. El cifrado `0xd3` solo existe en el set Atomiswave/AW Multi.
- El parche añade ~250 B de código y una copia única de 24 B; impacto en
  CPU/memoria despreciable.
- El cuello de botella de la GDI es el streaming de 224 MB de MPR por GD-ROM y
  la caché en 16 MB de RAM, no el parche.
- El checksum del código de la GDI es `0xF0` (original) / `0xFC` (parcheado),
  no `0xD3`/`0x61`: la conversión Dreamcast no tiene el ASIC Atomiswave.
- No se pudo probar en emulador/hardware desde este entorno (sin GPU/BIOS de
  Dreamcast). La verificación es estática, byte a byte.

## 6. Veredicto

| Aspecto | Resultado |
|---|---|
| Cifrado / llave `0xd3` | **PASS** |
| Header y entry points | **PASS** |
| CRC internos del zip | **PASS** |
| Estructura G1ROM | **PASS** |
| 7 MROM idénticos al original | **PASS** |
| Contenido idéntico al original | **NO** (es un mod, esperado) |
| Checksum ASIC del EPR parcheado | **`0x61`** (el original es `0xD3`) |
| Clave AW Multi para el parche | **No confirmada** (el `.key` es de formato crudo) |
| Firma digital | **N/A** (no existe) |
| Seguridad semántica del parche | **No demostrada**; requiere runtime |
| Hardware real | **No probado** |

Conclusión: el set **descifra correctamente con `0xd3`** y no toca los datos.
El `fmem1` contiene un parche de código acotado a 139 palabras, coherente con
un mod de escenario. Pero el checksum del ASIC cambia a `0x61`: en
Flycast/MAME da igual, en AW Multi/hardware real la clave debe corresponder a
`0x61`. El `.key` incluido es un archivo del multi/dumper, no la clave de 8
bits; no se puede validar sin probarlo. No está "firmado" porque ese concepto
no existe en Atomiswave. Para afirmar que "no rompe nada" falta la prueba
runtime.

## 7. Reproducibilidad

```sh
# 1. Contenido (saldrá 1 por el fmem1 modificado; es esperado)
python3 scripts/verify_rom.py --zip "kofxi mad gear.zip"

# 2. Referencia prístina
sha256sum ax3201p01.fmem1
# 4131ec97f94f5311f40888342436b8aec59ee98e9359d971cf0f8a4a2543db39

# 3. Header con 0xd3 (ver §4)
# 4. Estructura: descifrar los 8 blobs y parsear con g1rom_fs
```

## 8. Referencias

- [`docs/rom-checksums.md`](../../rom-checksums.md) — hashes del set original y
  del mod bilinear.
- [`docs/research/rom/kofxi-rom.md`](kofxi-rom.md) — carga, `SetKey(0xd3)`,
  header y CRC32.
- [`docs/research/runtime/rom-mod-incident-2026-11-05.md`](../runtime/rom-mod-incident-2026-11-05.md)
  — el mod que arrancaba en Flycast y no era el original.
- [`docs/reports/roundtrip.md`](../../reports/roundtrip.md) — re-cifrado
  byte-idéntico con `0xd3`.
- [`docs/architecture/formats/atomiswave-comparison.md`](../../architecture/formats/atomiswave-comparison.md)
  — claves por juego.
- `src/aw_crypto.py`, `src/kofxi_tool.py` — implementación y constante
  `KOFXI_KEY = 0xd3`.
- MAME `src/mame/sega/awboard.cpp` — comentario del checksum del ASIC y
  `ROM_PARAMETER(":rom_board:key", ...)` por juego.
- [`Atomiswave Multi`](https://www.arcade-projects.com/threads/atomiswave-multi.25656/)
  (aje_fr) y [`awdumper`](https://archive.org/details/awdumper) — formato del
  `.key`/`.bmp` del multi y ejemplo `sprtshot`.
