# Alineación temporal de hashes P1/P2 (15-nov-2026)

## Hallazgo

La ruta P1 registra entradas y eventos en el callback `sys.spg.on_vblank_out`: `recomp/patches/0064-direct-entry-vblank.patch:14-20` llama ahí a `kofxi_versus_tick`, y `recomp/devices/versus.cpp:468-485, 638-639` etiqueta las muestras como `guest-vblank-out` y lee `sys.spg.frames()`.

El hash `KOFXI_STATE_HASH` no usa ese callback. En `recomp/devices/register_devices.cpp:1550-1592`, el hook programa un callback de scheduler con demora de 200,000 ciclos, consulta `sys.spg.frames()` al ejecutarse y calcula el hash solo si el contador cambió; después vuelve a programarse con la misma demora. Por tanto, la fila lleva el número de frame observado, pero el código no garantiza que RAM se lea en el instante de `vblank_out`. Una fila etiquetada `frame 0` no demuestra por sí sola que sea un hash tomado en el límite de frame.

La ruta P2 prevista toma el hash de `mem_b` desde el VBlank de Flycast: `core/hw/pvr/spg.cpp:126-129` llama a `maple_vblank()` antes de elevar `SCANINT2`. Además, `scripts/compare_state_hash.py:76-86` empareja muestras solo por el mismo entero de frame; no representa desfase temporal o subframe. Comparar directamente esos hashes con el log P1 podría mezclar divergencia de estado con diferencia de fase de muestreo. Esto es un riesgo de interpretación estático; no se ha medido el desfase ni se afirma que invalide la reproducción lógica o el registro de inputs.

## Recomendación

Antes de aceptar una divergencia P2 de RAM, hacer explícito y común el punto de muestreo. Opción preferida: mover la toma P1 al callback existente `on_vblank_out` y usar el mismo límite documentado en Flycast; alternativa: reproducir y documentar en Flycast el desfase exacto del sondeo P1. No cambiar el número de frame ni ignorar diferencias de RAM como solución. Tras el cambio, verificar con una compilación acotada y una muestra que confirme una fila por frame en el callback esperado.

La captura Mac sigue siendo útil para entradas, eventos y replay P1. Puede incluir el hash actual como dato diagnóstico, pero no debe presentarse como una muestra de RAM sincronizada exactamente al VBlank hasta verificar el punto de lectura. No se cambió código ni se lanzó compilación o emulador en este host.

## Evidencia y límites

- Lectura estática de `recomp/devices/register_devices.cpp`, `recomp/devices/versus.cpp` y `recomp/patches/0064-direct-entry-vblank.patch`.
- Lectura estática del checkout Flycast fijado en P2, en `core/hw/pvr/spg.cpp` y `core/hw/maple/maple_if.cpp`, y del emparejamiento por frame en `scripts/compare_state_hash.py`.
- No hay evidencia dinámica sobre el desfase del sondeo, ni un build que confirme el cambio recomendado. La compilación local sigue bloqueada por espacio/toolchain; ver [seguridad del host](host-health-and-build-safety-2026-11-15.md).
