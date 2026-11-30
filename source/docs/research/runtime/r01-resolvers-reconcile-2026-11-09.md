# Reconciliación de comparadas — `kofxi_verify_uni_resolvers` (09-nov-2026)

**Alcance:** reconciliar el manifiesto con evidencia ya existente. 41 cuerpos
tenían C escrito y aparecían ejercitados por el verificador de resolvers, pero
seguían sin `compared`. **No cambia C, no retira puentes, no cierra R01** ni
declara aceptación runtime.

## Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `fb4667d` + cambios de este lote |
| Build | `linux-x86_64-release`, gcc 12.2, Docker `kof02um-build:bookworm` |
| Intérprete | `DREAM_DEV_INTERPRETER=ON` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |

## Método

`recomp/tools/verify_uni_resolvers.cpp` ya mapeaba estas funciones en su
despacho, pero no imprimía cuáles se ejecutaban. Se añadió un contador opt-in:

```sh
KOFXI_VERIFY_TRACE_FUNCTIONS=1 \
  ./build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec
```

Al terminar imprime `FUNCTION <dirección> <casos>`. La corrida completa terminó
con el resultado ya conocido:

```text
PASS: 24451366 comparisons of returns, interleaved external accesses, written RAM state and object state against original SH-4.
RESULT PASS comparisons=24451366 skipped=1
```

Se observaron **81 funciones** ejecutadas. De ellas, **41** tenían
`c_written` y no tenían `compared` en el manifiesto.

## Contrato del comparador

Para cada caso, el verificador compara contra el SH-4 original:

- retorno `r0` cuando está definido (los casos con retorno no especificado se
  excluyen y se declaran);
- accesos externos intercalados (orden, ancho, dirección y valor);
- ventana de estado del actor y RAM externa escrita;
- efectos de las llamadas originales mediante journal y rollback.

No compara:

- los 16 MiB completos de RAM (solo la ventana configurada y los bytes
  esperados);
- ciclos, salvo A031/A03A;
- IRQ real, `FPSCR!=0`, reanudación ni partida natural.

## Funciones reconciliadas

| Dirección | Nombre | Casos ejecutados |
|---|---|---:|
| `0x8c084ef0` | `uni_sec10_record_type1_w0` | 108 |
| `0x8c084f4a` | `uni_sec10_record_type2_w0` | 108 |
| `0x8c084fa4` | `uni_sec10_record_type3_w0` | 108 |
| `0x8c085000` | `uni_sec10_record_type1_w2` | 108 |
| `0x8c08506c` | `uni_sec10_record_type2_w2` | 108 |
| `0x8c0850d0` | `uni_sec10_record_type3_w4` | 108 |
| `0x8c085160` | `uni_sec10_record_type1_w4` | 108 |
| `0x8c085234` | `uni_sec10_record_type2_w4` | 108 |
| `0x8c0852a2` | `uni_sec10_record_type1_w6` | 108 |
| `0x8c0853d6` | `uni_sec10_record_type2_w6` | 108 |
| `0x8c08544c` | `uni_sec10_record_type3_w6` | 108 |
| `0x8c0965a4` | `uni_8c0965a4` | 225 |
| `0x8c09660a` | `uni_8c09660a` | 225 |
| `0x8c0966b2` | `uni_8c0966b2` | 75 |
| `0x8c096722` | `uni_8c096722` | 75 |
| `0x8c098094` | `uni_script_a006` | 1048576 |
| `0x8c0980ce` | `uni_script_a007` | 262144 |
| `0x8c09811a` | `uni_script_a009` | 262144 |
| `0x8c098160` | `uni_script_a00a` | 262144 |
| `0x8c098510` | `uni_script_a00d` | 4 |
| `0x8c09879c` | `uni_script_a010` | 256 |
| `0x8c0987cc` | `uni_script_a011` | 65536 |
| `0x8c098912` | `uni_script_a015` | 16777216 |
| `0x8c0989de` | `uni_script_a01a` | 60 |
| `0x8c098b8a` | `uni_script_a01e` | 197376 |
| `0x8c098cd6` | `uni_script_a021` | 197376 |
| `0x8c098d44` | `uni_script_a022` | 197376 |
| `0x8c0995ee` | `uni_script_a02f` | 37 |
| `0x8c0997cc` | `uni_script_a033` | 983280 |
| `0x8c099846` | `uni_script_a034` | 196608 |
| `0x8c099886` | `uni_script_a035` | 393216 |
| `0x8c099e34` | `uni_script_a03f` | 4 |
| `0x8c09a126` | `uni_script_a042` | 256 |
| `0x8c09a92c` | `uni_script_a04d` | 131072 |
| `0x8c09b6fc` | `uni_script_a05c` | 768 |
| `0x8c09b860` | `uni_script_a060` | 6 |
| `0x8c09b892` | `uni_script_a061` | 6 |
| `0x8c09c6b8` | `uni_script_a075` | 784 |
| `0x8c09c8f8` | `uni_script_a078` | 12 |
| `0x8c09d8e8` | `uni_script_a093` | 20 |
| `0x8c0b1370` | `uni_place_object_from_source` | 100 |

`0x8C0B1370` conserva sus casos de retorno no definido (destino/fuente nulos),
excluidos del retorno pero no de accesos y RAM.

## Efecto en el inventario

- Comparadas: **240 → 281**.
- C escrito: **332** (sin cambios).
- Integradas en runtime: **24** (sin cambios).
- Aceptadas por escenario: **22** (sin cambios).

## Límites

- Es una reconciliación de estado, no una nueva verificación independiente: la
  evidencia es el mismo runtime y el mismo intérprete.
- No se marcan como `integrated_runtime` ni `accepted_scenario`.
- Otras funciones que el verificador ejecuta ya estaban comparadas por otras
  vías o tienen estados de aceptación opt-in (`0x8c0991be`, `0x8c0b1804`);
  no se reabren en este lote. La reconciliación se limita a las 41 que tenían
  `c_written` y no tenían `compared`.
- R01 sigue bloqueado por los cuatro callsites resource-table.

## Reproducción

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --build ../build/recomp --parallel 8 \
              --target kofxi_verify_uni_resolvers'

KOFXI_VERIFY_TRACE_FUNCTIONS=1 \
  ./build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec
```
