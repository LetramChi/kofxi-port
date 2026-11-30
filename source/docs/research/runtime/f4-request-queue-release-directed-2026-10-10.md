# F4: retornos y límites dirigidos de cola/liberador

Se añadieron modos `--request-queue` y `--resource-release-directed` al
verificador. No se modificó ni activó el comportamiento del juego.

## Matrices

Cada matriz contiene **1.200 casos**: dos estados del sistema, cinco counts,
seis cursores, cinco capacidades y cuatro configuraciones de origen/recurso.

| Campo | Valores |
|---|---|
| Sistema | Deshabilitado / puntero RAM válido |
| Count | 0, 255, 256, 257, `FFFFFFFF` |
| Cursor | 0, 1, 2, 255, `FFFFFFFF`, `80000000` |
| Capacity | 0, 1, 3, 256, `FFFFFFFF` |
| Origen de solicitud, cola | Independiente / entrada-8 / entrada / entrada+8 |
| Recurso, liberador | Nulo / modo largo 0 / modo largo 1 / modo largo `FFFFFFFF` |

La cola tiene entradas de 32 bytes y aritmética modulo32, lo que permite
comprobar overflow de índices sin asumir saturación. Los buffers del fixture
son RAM controlada y el callback de error del sistema está a cero.

## Resultado

Ambas matrices pasan: **2.400 casos en total**. Se comparan retorno r0,
orden/ancho/valor de accesos RAM observados `>=0x8C130000` y los 16 MiB de RAM
completos salvo pila privada (`0x8C00D000..0x8C00E000`). No se cuentan como
comparación de todo el espacio de memoria ni de la CPU completa.

La candidata cola ejecutó **480 consultas de tick y 720 llamadas de error**.
La candidata liberador ejecutó **360 consultas de tick y 930 llamadas de error**.
Todas usan el código original interpretado de `021DFE` y `0336A8`; no son
respuestas prefijadas. Los counts miden llamadas, no necesariamente casos únicos:
un error de cola puede ser notificado por la cola y de nuevo por el liberador.

Se verifica la prioridad de sistema deshabilitado sobre recurso nulo, los
estados `0D000001`, `07000103`, `0A000001` y el retorno cero en las rutas
aceptadas de estos fixtures. Count 257 no se trata como full: el original
comprueba igualdad exacta con 256. El wrap del cursor ocurre solamente cuando
el valor incrementado coincide con capacity.

## Reproducción

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --request-queue
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --resource-release-directed
```

El JSON conserva matrices, hashes de fuentes/binario/payload y salidas completas.

## Límites

La protección nativa de SR/máscara de interrupciones sigue excluida de C y de
la comparación. El handler de error con callback dinámico no se cubre aquí.
No se comprueba el consumidor de solicitud18, ejecución temporal de la candidata
ni el callback de progresión completo. Quedan las dependencias originales y el
alcance general de F4; estas matrices cierran solo los retornos y límites listados.
