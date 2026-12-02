# R01 lateral — getters de estado `0BC6D4/0BC714/0BC734` (09-nov-2026)

**Alcance:** recuperar y comparar tres destinos pequeños del dispatcher que
faltaban en C (`0x8C0BC6D4`, `0x8C0BC714`, `0x8C0BC734`). **No cierra R01** ni
retira los cuatro callsites resource-table.

## Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `eefb719` (lote anterior) + cambios de este lote |
| Build | `linux-x86_64-release`, gcc 12.2, Docker `kof02um-build:bookworm` |
| Intérprete | `DREAM_DEV_INTERPRETER=ON` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657` |

## Cuerpos

Los tres son idénticos salvo el global:

```text
0x8C0BC6D4: r0 = u32[0x8C35BD38]; rts
0x8C0BC714: r0 = u32[0x8C35BD48]; rts
0x8C0BC734: r0 = u32[0x8C35BD50]; rts
```

Coste original: **4 ciclos** (1 lectura + `rts`/delay slot). No tienen
argumentos, no escriben memoria y no entregan IRQ.

Se implementaron en `decomp/kofxi/src/uni.c` como `uni_8c0bc6d4`,
`uni_8c0bc714` y `uni_8c0bc734`, declaradas en `decomp/kofxi/include/uni.h`.

## Verificación

`recomp/tools/verify_uni_state_globals.cpp` ejecuta el cuerpo emitido para cinco
valores (`0`, `1`, `0xFFFFFFFF`, `0x8C19711C`, `0xDEADBEEF`) en cada dirección:

- compara `r0` con la función C;
- compara la traza ordenada de la única lectura;
- comprueba el coste de 4 ciclos;
- falla si aparece una escritura externa.

```text
PASS: 0x8C0BC6D4 5 values; word read, ordered access and cost 4.
PASS: 0x8C0BC714 5 values; word read, ordered access and cost 4.
PASS: 0x8C0BC734 5 values; word read, ordered access and cost 4.
PASS: 15 cases across three state globals; no external writes.
```

Registrado en CTest como `kofxi.uni_state_globals.contract` cuando
`KOFXI_VERIFY_ROM` está definido.

## Callers y límites

Los tres aparecen como destinos llamados desde cuerpos del dispatcher:

| Getter | Callers observados en el código emitido |
|---|---|
| `0BC6D4` | `0A19E0`, `0A1F0E`, y al menos otro sitio |
| `0BC714` | `0A22AE` |
| `0BC734` | `0A2E66` |

- Tener el callee en C no convierte a esos callers en C ni demuestra su ruta.
- No hay activación runtime ni aceptación de escenario en este lote.
- El manifiesto pasa las tres direcciones a `c_written` y `compared`; no se
  marcan como integradas ni aceptadas.
- No se tocan los cuatro pendientes `0A23FE/0A24C8/0A24EE/0A24F8`.

## Reproducción

```sh
docker run --rm -v "$PWD":/work -w /work/recomp kof02um-build:bookworm \
  bash -lc 'cmake --preset linux-x86_64-release \
              -DKOFXI_VERIFY_ROM=/work/decrypted/ax3201p01.fmem1.dec && \
            cmake --build ../build/recomp --parallel 8 \
              --target kofxi_verify_uni_state_globals'

./build/recomp/kofxi_verify_uni_state_globals decrypted/ax3201p01.fmem1.dec
```
