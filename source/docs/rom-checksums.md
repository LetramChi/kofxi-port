# Checksums del ROM de KOF XI (Atomiswave)

Para que cualquiera pueda comprobar que su copia es la que este proyecto espera
**antes** de compilar. El proyecto no distribuye ROMs: solo publica hashes.

El decomp, el manifiesto y el runtime corresponden al **set original**. El zip
"bilinear" que circula en la comunidad anula dos funciones y fuerza una
constante; con él el juego arranca, pero no es el mismo binario. El incidente
está en
[`research/runtime/rom-mod-incident-2026-11-05.md`](research/runtime/rom-mod-incident-2026-11-05.md).

## Comprobar

```sh
# El zip que tengas (los 8 ficheros sueltos dentro)
python3 scripts/verify_rom.py --zip kofxi.zip
make verify-rom ROMSET_ZIP=/ruta/kofxi.zip

# Los .dec ya preparados y el payload del recomp
python3 scripts/verify_rom.py --decrypted decrypted
make verify-decrypted

# Todo lo que exista, con salida para máquinas
python3 scripts/verify_rom.py --all --json
```

Sale con `0` si todo coincide, `1` si algo no coincide (incluido el mod) y `2`
si la ruta o el uso son inválidos. No descarga ni escribe nada.

`make romset ROMSET_ZIP=roms/kofxi_original.zip` aplica las mismas
comprobaciones y además rechaza el zip antes de extraer 243 MB, verifica el
SHA-256 de lo extraído, el del descifrado y el del payload.

## Set original (zip: 8 ficheros sueltos)

Zip de referencia: `233 064 957` bytes, SHA-256
`8fbafb8615986981e17e49e49a80ac4806b3e758a36a1880f7b528d1bff19d44`.
Reempaquetar el zip cambia ese hash aunque los ficheros sean los mismos: manda
la tabla de abajo.

| Fichero | Tamaño | CRC32 | SHA-1 | SHA-256 |
|---|---:|---|---|---|
| `ax3201p01.fmem1` | 8 388 608 | `6dbdd71b` | `cce3897b104f5d923d8136485fc80eb9717ff4b5` | `4131ec97f94f5311f40888342436b8aec59ee98e9359d971cf0f8a4a2543db39` |
| `ax3201m01.mrom1` | 33 554 432 | `7f9d6af9` | `001064ad1b8c3408efe799dc766c2728dc6512a9` | `2dffe80f337b51ddc1e7fde402e05415a4f840f1ccf785a293fbb176edcc0c59` |
| `ax3202m01.mrom2` | 33 554 432 | `1ae40afa` | `9ee7957c86cc3a71e6971ddcd906a82c5b1e16f1` | `85c262d9d531f54c8bbd9b22057c0e3cd1a3911ad6b60546021be154344d0f53` |
| `ax3203m01.mrom3` | 33 554 432 | `8c5e3bfd` | `b5443e2a1b88642cc57c5287a3122376c2d48de9` | `cc3547f1001f87858069ccf4f37ec1909feaf5d29cdc6d645fec57250253120a` |
| `ax3204m01.mrom4` | 33 554 432 | `ba97f80c` | `36f672fe833e13f0bab036b02c39123066327e20` | `9359c6af59ae5b0bbecc0d63f37934baa9d1eb29c4cd59792809c571708477b8` |
| `ax3205m01.mrom5` | 33 554 432 | `3c747067` | `54b7ff73d618e2e4e40c125c6cfe99016e69ad1a` | `e7c6289c9c0f19dc31479b97a023eb6f2ab51b8201dbb81d619ee64ca4dd8749` |
| `ax3206m01.mrom6` | 33 554 432 | `cb81e5f5` | `07faee02a58ac9c600ab3cdd525d22c16b35222d` | `dcef894f4de4728bcda786a28af72326d3b619cb804e9643bae055f92a091862` |
| `ax3207m01.mrom7` | 33 554 432 | `164f6329` | `a72c8cbe4ac7b98edda3d4434f6c81a370b8c39b` | `9fdb926d069b7d13b1e82a3e0ea1a11a2000a65c4bb0b2792f3c4e65444be702` |

El CRC32 es el que usan MAME y las herramientas de sets; el SHA-256 es el que
manda aquí. Los ocho ficheros tienen que coincidir.

## Imagen descifrada y payload

`make romset` produce estos ficheros. Se comprueban con `--decrypted`; el
payload solo si existe (es derivado).

| Fichero | SHA-256 |
|---|---|
| `ax3201p01.fmem1.dec` | `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |
| `ax3201m01.mrom1.dec` | `b01f6c9aa008857e8ec61d3946e3381f6d061d76f5981b202daff834f531abbc` |
| `ax3202m01.mrom2.dec` | `e35fa0be1be86bae932d8c97e035e27b9940dd9e7305284666e167d1f1ad7abd` |
| `ax3203m01.mrom3.dec` | `a757f2673f36da7ee1b5a9ab5437d4e998b6b4108811df5f7cf958bd29a11696` |
| `ax3204m01.mrom4.dec` | `0e0d7dd02d1582faf277f9446197b9f748145aec3f783d061d3d65a4e41dc03f` |
| `ax3205m01.mrom5.dec` | `aea526fb086e863674908e6a2cc16d61b537f71395f8203ebd5ef210584b698e` |
| `ax3206m01.mrom6.dec` | `8564eefe87826b31fb5c683daeadca9664f356e9ea21bfd3c2cec34d026d7497` |
| `ax3207m01.mrom7.dec` | `12f4d36453fb73acb80bdc9dedf8a7bdb113ec449c8605d50c786ed09e1e1f92` |
| `kofxi_payload.bin` (1 189 920 B) | `fba042d39067c9b267d0c93f708022e07935d8f1191e1fa6fb1171eca602d738` |

El `.dec` de `fmem1` es el que fija el manifiesto
(`docs/decomp/kofxi/function_manifest.json`, campo `binary_sha256`). Si no
coincide, el decomp no corresponde a la imagen.

## El mod conocido (no usar)

| Dato | Valor |
|---|---|
| `ax3201p01.fmem1` CRC32 | `4c8ab03c` |
| `ax3201p01.fmem1` SHA-256 | `716736faf936a680df4ce493fcff0f87f326039e0793249250e84f8a36c89d9e` |
| zip completo (2026-06) | `1454d942e99d9752586bc620221f9363e95f1edaf458bdb6a7b95f823e140cb4` |

Solo cambia `fmem1`; los siete `mrom` son idénticos. El verificador lo reconoce
y avisa aunque el resto del set esté bien.

## El set "mad gear" (mod de escenario, 2026-11-14)

Verificado contra la referencia prístina (`4131ec97…`) subida a la raíz. Detalle
completo, método y límites en
[`research/rom/cifrado-firmas-verificacion-2026-11-14.md`](research/rom/cifrado-firmas-verificacion-2026-11-14.md).

| Dato | Valor |
|---|---|
| zip completo, tamaño | `232 886 696` B |
| zip completo, SHA-256 | `da83a6295b7e3ee310c1782086d6e9d30e507866c9f1697970d41d84723e912f` |
| `ax3201p01.fmem1` CRC32 | `8f942ae7` |
| `ax3201p01.fmem1` SHA-256 | `5d2e2054d270f49ec1e90ce3bdf530375a3e146138958c6728b6df89ebb39d14` |
| `fmem1` descifrado (SHA-256) | `37a1ee7f7d3230a0d5fa104de37b0fa823e8aa0a4d6da66c0e4d1db238c77fd3` |

Solo cambia `fmem1` (139 palabras en 16 grupos, todas en el primer MB); los
siete `mrom` siguen byte-idénticos. El zip añade `kofxi.key` (4 B) y
`kofxi.bmp` (978 B), que Flycast/MAME ignoran: son el par clave/banner del
Atomiswave Multi. `kofxi.key` **no** es la clave `0xd3` ni una firma. El EPR
parcheado cambia el checksum que exige el ASIC de `0xD3` a `0x61`; en hardware
real la clave debe corresponder a `0x61` (ver el informe enlazado).

## Dónde vive el manifiesto

Una sola fuente de verdad: `src/kofxi_tool.py` (`KOFXI_ROM_FILES` y las
constantes `KOFXI_PAYLOAD_SHA256` / `KOFXI_MODDED_FMEM1_*`). De ahí leen el
pipeline (`scripts/setup_romset.py`), el verificador
(`scripts/verify_rom.py`) y este documento. Si algún día cambia la revisión
soportada, se actualizan los tres a la vez.
