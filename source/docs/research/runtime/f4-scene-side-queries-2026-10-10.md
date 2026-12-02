# F4: consultas de actividad y coincidencia de registros por lado

## C recuperado

`uni_8c0a3af0` relee byte **8C27CB70** en cada condición del loop. Para cada índice menor que ese límite lee byte **8C27CBAA+i*1F8**, toma bit0, aplica el shift SHAD de índice positivo (low5) y acumula en un byte. Devuelve ese byte extendido con signo. Esto conserva límites hasta255, wrap del shift a partir32 y retornoFFFFFFxx si bit7 está activo; no introduce un límite artificial de cuatro lados.

`uni_8c0a3b50` primero ejecuta la consulta exact-value2 de cuatro registros **0A39C8** y conserva low2; después ejecuta **0A3AF0** y conserva low2. Devuelve:

| Condición | Retorno |
|---|---:|
| actividad low2=0 | 2 |
| intersección de máscara exact-value2 y actividad low2 distinta de0 | 1 |
| resto | 0 |

El orden de ambas consultas se conserva. No se interpreta este resultado como ganador o derrota, ni se atribuye al byte un tipo humano/CPU sin escritores demostrados.

## Diferencial

Pasan **8.192 casos**: todos los256 límites byte ×16 patrones periódicos de actividad ×dos funciones. Los registros de actividad usanFF/80 para comprobar que sólo importa bit0; los de exact-value usan2/3. Coinciden r0 y lecturas externas ordenadas, incluidas las relecturas del límite y consulta exact-value antes de actividad. Los patterns recorren todas las ramas de retorno0/1/2 pero no todas las combinaciones posibles de255 registros. ABI/ciclos/private stack/IRQ excluidos.

También pasan las regresiones de **8.192** casos de0A39C8 y **524.288** de0950CC.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec
```

Manifiesto: `f4-scene-side-queries-2026-10-10.json`. Código C: `decomp/kofxi/src/uni.c`. Original: unidad generada09, SH-4 del payload, callees reales interpretados en la comparación de0A3B50.

## Evaluación en RAM de las capturas

Se añadieron las consultas derivadas de los44 keyframes a `f4-scene-selector-keyframes-2026-10-10.json`. En los seis keyframes0308 (5870/12792/19570/26992 de la primera captura y7385/13318 de la segunda), todos muestran límite2, exact-value mask2, actividad mask1 y resultado combinado0. Esta evaluación de RAM inmutable fija condiciones candidatas para el dispatcher; no prueba que éste ejecutara la consulta en ese frame ni qué callback registró antes.

Próximo paso: recuperar las decisiones completas0CD84C con las demás hojas0CECEC/0CED80 y verificar su selección de continuación sobre estas condiciones. Faltan todavía política de ganador/progresión, temporizador, IA y otros lotes de F4. Sin activación boot por este cambio.
