# R01 — auditoría post-retorno de `0A2060` (26-oct-2026)

Se añadió una observación opt-in después del retorno de llamadas guest para
capturar RAM+Ctx en las fronteras internas de `0A2060`, sin modificar el estado
guest ni sustituir callees. El replay A029 completó 3651 frames y produjo diez
parejas completas de snapshot. La captura posterior a `0A2342→0A0B28` confirma
que el local `SP+24` ya fue escrito y permite explicar por qué las rutas
`0A23FE/0A24C8/0A24EE/0A24F8` no se toman en ese estado. Ninguno de los cuatro
callsites fue observado en este replay. Esto no demuestra inalcanzabilidad, no
desbloquea sus fixtures y no es aceptación runtime ni comparación
control/candidato.

## Identidad y receta

El input fuente es
`artifacts/freeplay-windows/20261022T225839.946421Z/`, de 3651 frames;
SHA-256 de `inputs.csv`:
`d698ac4e59126be7a009c831486b1ccf6949deaff5c5f701a6a3878cbe6e022c`.
Es una repetición de la misma sesión A029, no una entrada independiente. La
sesión guardada en
`artifacts/arcade-runs/a029-resource-postcall-capture-20261026-01/session.json`
terminó `complete`, return code 0, con los 3651 frames. Usó el binario
instrumentado SHA-256
`6a7bd5f2731e5b8b2637beda177e72d0ec3e912ea8bb217f40ee82842505934d`,
`KOFXI_C_FUNCS=none`, `--allow-binary-mismatch` y el UNI
`rom_samples/personajes/0004_0000.UNI` (SHA-256
`79bb085b888a68a717b277e00d786bd6ae62211950313fc59a8852c91cd3f3a9`). La
captura es diagnóstica: no tiene un replay control/candidato comparable.

Receta reproducible desde la raíz (MSVC build ya configurado):

```powershell
$env:KOFXI_C_FUNCS = 'none'
$env:KOFXI_UNI_TRACE_CALLS = '8c0a0a84,8c0a0b28,8c0bc688,8c0bc694,8c0a3806,8c0bca98,8c0a3a18,8c0bc6d4,8c0bc714,8c0a377a,8c0c6338'
$env:KOFXI_UNI_TRACE_CALL_SNAPSHOT_COUNT = '0'
$env:KOFXI_UNI_TRACE_CALL_RETURN_SNAPSHOT_COUNT = '1'
$env:KOFXI_UNI_TRACE_CALL_RETURN_CALLER = '0x8c0a2086,0x8c0a2144,0x8c0a2154,0x8c0a2198,0x8c0a21c2,0x8c0a21fe,0x8c0a2264,0x8c0a228e,0x8c0a229e,0x8c0a22ae,0x8c0a2342,0x8c0a23fe,0x8c0a2424,0x8c0a242e,0x8c0a24c8,0x8c0a24ee,0x8c0a24f8'
tools/window-sdk/python312/python.exe scripts/run_recomp_arcade.py `
  --replay artifacts/freeplay-windows/20261022T225839.946421Z `
  --allow-binary-mismatch --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe `
  --keyframe-every 0 --headless --no-audio `
  --uni-probe rom_samples/personajes/0004_0000.UNI --uni-first 0 --uni-last 3650 `
  --out artifacts/arcade-runs/a029-resource-postcall-capture-20261026-01
```

El SHA-256 de `uni-probe/events.ndjson` es
`38966100510a5a50d8bd007a4aab4855288efa195c9b7c8c95d611e43caa340d`
(63,272,732 bytes). El log contiene 250,615 `guest_call`, 808
`guest_call_return` que superan el filtro caller/target, 3,651 samples y cero
errores de sesión. No hubo eventos `guest_call` desde `0A23FE`, `0A24C8`,
`0A24EE` o `0A24F8` a los targets observados `0C6338/0A377A`.

## Contrato y validación del snapshot

El gancho `guest_call_return_hook` se invoca solo al retornar normalmente de
`call_guest_direct/indirect`, después de `GuestCallFrame::finish`; el caller y el
PR de entrada se copian antes de ejecutar el callee. Si el callee abandona el
marco por retorno no local, no se afirma una captura de retorno. La instrumentación
solo copia RAM+Ctx a disco y escribe un evento; no altera la dispatch, registros,
RAM ni callees. El filtro de retorno es independiente del filtro de snapshots de
entrada. Con hooks vacíos el dispatch conserva el comportamiento previo.

Se comprobó el layout de `Ctx` contra
`third_party/dream-recomp/runtime/include/dream/runtime/sh4/ctx.h`: los 16
registros generales empiezan en offset 0, `pc` está en 96, `pr` en 100,
`cycles` en 280 y `next_event` en 288; el tamaño es 296 bytes. Cada una de las
diez capturas tiene RAM de 16 MiB y Ctx de 296 bytes. `PC` se reporta como el
valor que conserva el callee al terminar y no se usa como sustituto del caller
registrado explícitamente. Para las diez parejas, el `PR` guardado coincide con
el PR de entrada y el `SP` post-retorno coincide con el SP del evento de entrada
del mismo frame/caller/target.

Conteo de retornos por frontera (target ← caller):

| Target ← caller | Retornos |
|---|---:|
| `0A0A84 ← 0A2086` | 340 |
| `0A0B28 ← 0A2342` | 46 |
| `0A377A ← 0A2424` | 24 |
| `0A3A18 ← 0A21FE` | 98 |
| `0BC688 ← 0A2144` | 2 |
| `0BC694 ← 0A2154` | 125 |
| `0BC6D4 ← 0A229E` | 3 |
| `0BC714 ← 0A22AE` | 46 |
| `0BCA98 ← 0A21C2` | 100 |
| `0C6338 ← 0A242E` | 24 |

Cada fila produjo una captura post-retorno. Para distinguirlas sin depender de
un offset supuesto del contexto, se incluyen los hashes completos de RAM y Ctx:

| Captura | Frame | RAM SHA-256 | Ctx SHA-256 |
|---|---:|---|---|
| `return-8c0a0a84-8c0a2086-0` | 115 | `32570f0cb33c373a4ebe46322093e894c81c24b08ee2dde1ef100b2bf9e8e3c8` | `b36ea4908cfd6c6c6494ac5880574d90f95f30fdd1f8fae71e2ca45985ff90af` |
| `return-8c0a0b28-8c0a2342-0` | 1040 | `a46fedf71597f19fc381dedafbd925584886b7eb1a7b685eee249e34e1534c38` | `8de8bb9e895e77935ad317f7993855b632299d08163c3284b164d8225f0a1f4d` |
| `return-8c0a377a-8c0a2424-0` | 1659 | `9e58b5ae6a13445a247cd3fd960a849697210c02654ef7e0592f318524d3b832` | `b9b546023b7b7977ee390e1ba6412f782c94803f0910e1434c2af69353d71451` |
| `return-8c0a3a18-8c0a21fe-0` | 1655 | `543e244a3c97f04a101bf453fe8a40316ee5f6dacb2fc23299d947c89e6f3e7f` | `de202c845b8ee2b438e093d8b2af3ebd1913cfc7fc8ce92dd45e60566b7ffc5d` |
| `return-8c0bc688-8c0a2144-0` | 2645 | `64e820b71cc431587f63a27475b959f331b7571a600b12675d0150a623b427eb` | `7837e7af37b69a54a23bb7bdff1ea07e94e9b3c93a120e6db34b8887d075c92` |
| `return-8c0bc694-8c0a2154-0` | 204 | `113b0e6cb512b45ae4ecb8dd5a6291a5e45f5063f2d605a2b00b7fe7bc5a39de` | `fdc97868518f4b4f3ec7603fa5a6001794bc46149d56906d24c5bb4322ee2e62` |
| `return-8c0bc6d4-8c0a229e-0` | 115 | `5f62a9429323598c648d059ea9c6e2888270dd567a9b578b960dcdfca8f0774b` | `2c098e7c87cc31a8a54c7b04142794ca5fced0b27db518cd4b8d09d53f6b8400` |
| `return-8c0bc714-8c0a22ae-0` | 1040 | `6721df26ee3293b7dada329d44f25774989d61be0413b76ee8dfd890027e21c9` | `903d9639dd4e1f5728b296a5f1c80a54199e0b94d14bcc1ed5851c2bfb203532` |
| `return-8c0bca98-8c0a21c2-0` | 1655 | `4993692966ba0ae89600da88385658d474f64c7485c621bfc5394a312cd7eb3` | `5391a96ee910b57ebeb174cddb98f2d74681dcc3241effb208fd4e87ff2fcb68` |
| `return-8c0c6338-8c0a242e-0` | 1659 | `6fd3ea1d9350663812e5841823dd0b2da73d618e0554c218ea8b0e3ced2c8046` | `aab00d0309e2d6c5c51e71950271dbcfba0955f6561ffe8fdf6908b479891ecd` |

## Estado de las guardas y resultado

La captura relevante para el estado generado antes del callback de recursos es
`return-8c0a0b28-8c0a2342-0.ram/.cpu.bin` (frame 1040). Al volver, el contexto
conserva `SP=0x8C00EDFC`, `PR=0x8C0A2346`; `PC=0x8C0A0BB0` sigue siendo el PC
que dejó el callee y no altera la identificación caller/continuación. En la RAM
asociada se leen, usando el SP post-retorno:

| Local/lectura guest | Valor |
|---|---:|
| `SP+24` | `0x10000605` |
| `SP+124` | `0x00000000` |
| `SP+132` | `0x8C196ED4` |
| `SP+140` | `0x8C196ED4` |
| `SP+144` | `0x10000605` |
| `u8(SP+132+1436)` | `0x02` |
| `u32(SP+132+1500)` | `0x44A10880` |

El valor de `SP+24` tiene `0x01000000`, pero no `0x08000000` ni
`0x02000000`. Siguiendo el flujo emitido, `SP+124=0` y `SP+132!=0` llevan a
`0A2398`; la ausencia de `0x08000000` desvía de `0A23FE/0A2424` hacia
`0A2464`. Aunque `0x01000000` está activo, el byte `0x02` no tiene el bit `8`,
por lo que no se continúa a `0A2488`. Además falta `0x02000000`, gate previo de
`0A24C8/0A24EE`; no se llega a `0A24F8`, que es posterior a `0A24EE`. Esta
captura real explica el desvío de ese estado concreto. No generaliza a otros
estados ni reconstruye por sí sola el origen semántico del descriptor.

El log contiene 24 retornos `0A2424→0A377A` y 24 `0A242E→0C6338`, reproduciendo
los sitios ya conocidos en frame 1659. En el conjunto del log no aparece una
llamada desde ninguno de los cuatro callsites pendientes; las capturas de esta
ejecución no satisfacen sus guardas y no se añadió un fixture/diferencial para
ellos.

## Verificación del gancho y límites

Compilación MSVC de `kofxi_boot` y `kofxi_verify_guest_call_hook.exe` completada.
El verificador imprime:

```text
PASS: direct, indirect and overridden indirect calls observed before/after callee; disabled hooks retain dispatch
```

Comprueba llamadas directas, indirectas y override antes/después del callee, y
que dejar ambos hooks vacíos conserva el dispatch. `py_compile` de
`scripts/run_recomp_arcade.py` y `git diff --check` también pasaron. El verificador
es una prueba dirigida del contrato del hook, no aceptación runtime del juego.

El input deriva de A029 y el ejecutable difiere del declarado por la sesión
fuente; por eso el resultado solo es diagnóstico. Los eventos describen las
llamadas observadas a los targets configurados y el límite del corpus/replay. No
prueban inalcanzabilidad de los sitios omitidos, no demuestran equivalencia
independiente ni cierran R01. Los cuatro fixtures siguen bloqueados hasta obtener
estado guest válido que satisfaga sus guardas, sin sintetizar RAM/Ctx ni
reemplazar callees.
