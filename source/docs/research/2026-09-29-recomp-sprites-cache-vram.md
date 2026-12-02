# KOF XI recompilado: sprites partidos por caché de VRAM

2026-09-29. Revisión de `capture-000` y `capture-001`, capturadas por el usuario
con F11. **[M]** medido; **[L]** lectura de código; **[P]** pendiente.

## Hallazgo

**[M]** `capture-000.ppm` (frame 10210, Stage 02) muestra a Oswald y Ralf
partidos en franjas verticales y con fragmentos desplazados. Al renderizar su
misma lista TA con su VRAM y registros en una caché nueva, ambos sprites aparecen
completos. No se modificaron la geometría, UV, paletas ni bytes de la captura.
El resultado está en `artifacts/recomp/video-review/replay-000.png`.

**[M]** `capture-001` (frame 10566, Ash y Ralf) no presenta ese defecto en la
imagen fija: el replay coincide visualmente con el original. Al comparar con
tolerancia de 8 niveles por canal hay cero píxeles distintos; para `capture-000`
hay 40 284, delimitados por `(72,191)..(521,479)`, zona de personajes/reflejos.
Esto no descarta defectos durante el movimiento o diferencias frente a Flycast.

| Captura | Texturas del replay | Fallos del replay | Fallos acumulados de la sesión F11 |
|---|---:|---:|---:|
| 000 | 29 | 0 | 6586 |
| 001 | 35 | 0 | 7295 |

Los contadores de F11 son acumulados desde el arranque, no la cantidad de
texturas erróneas en ese frame. No basta esa cifra para atribuir todos los
fallos a una misma causa. **[P]** Si sigue creciendo tras este arreglo, separar
fallos de formato, decodificación, upload y asignación de descriptors.

## Causa y corrección

**[L]** `TextureCache::get()` reutiliza la textura por sus palabras TCW/TSP.
No comparaba su contenido con la VRAM. La caché solo se invalidaba por cambios
de paleta, reemplazo explícito de memoria o framebuffer-writeback; las escrituras
del guest por DMA, CPU o store queues no estaban conectadas a esa invalidación.
Una nueva celda de animación en la misma dirección podía seguir mostrando
píxeles de una celda anterior. Que una paleta cambie ocasionalmente explica que
el defecto sea intermitente; esta última relación es una inferencia.

`recomp/patches/0007-render-invalidate-guest-vram.patch` añade:

- snapshot de VRAM y comparación exacta por páginas de 4 KiB antes de preparar
  los descriptors de cada render;
- invalidación de texturas que intersectan páginas modificadas; una textura
  situada en una página inalterada sigue en caché;
- invalidación conservadora de mipmaps/stride ante cambios, porque sus tamaños
  de invalidación upstream son aproximados, y reintento de entradas fallidas;
- espera de GPU antes de liberar recursos, una vez por lote;
- contador separado `guest_updates`, incluido en las capturas F11. El contador
  anterior `overwritten` sigue reservado al framebuffer-writeback.

CMake aplica el parche a copias en el build. No se edita el submódulo.
La comparación es en memoria física y cubre todos sus productores, incluidas
escrituras a través de las distintas vistas de VRAM. No añade hooks al SH-4.

Costo: snapshot de 8 MiB y recorrido de VRAM por render; copia solamente páginas
modificadas. La invalidación por páginas puede volver a subir alguna textura
vecina sin cambios. **[P]** Medir rendimiento en una partida real; una mejora
posterior es registrar páginas sucias directamente en los productores de VRAM.

## Regresión comprobada

**[M]** `kofxi_texture_cache_tests` dibuja dos quads con texturas RGB565 sintéticas
ubicadas en páginas diferentes. Dibuja otra vez sin cambios y exige reutilizar
ambas. Luego cambia de rojo a azul los bytes de la primera, conservando
exactamente dirección, TCW, TSP y paleta, y exige:

1. que los píxeles leídos de Vulkan pasen a azul;
2. que la otra textura permanezca verde y no vuelva a subirse;
3. que el siguiente frame reutilice las dos texturas actualizadas.

La prueba pasa con Lavapipe. Al quitar solo la llamada a invalidación de la copia
de build, falla en `guest rewrite must show blue, preserving green`. Se restauró
la corrección y volvió a pasar. No usa ROM ni depende de las capturas del usuario.
Si no hay dispositivo Vulkan, CTest marca esta prueba como omitida, no como éxito.

## Reproducir y volver a jugar

```sh
make recomp-play
make recomp-video-test
make recomp-render-capture INPUT=capture-000.ta OUTPUT=artifacts/recomp/replay.ppm
```

En este host se puede forzar CPU para las dos últimas órdenes:

```sh
VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.aarch64.json make recomp-video-test
```

**Límite de la validación:** las capturas permiten reproducir un frame con caché
vacía, pero no contienen el historial de la caché GPU de la sesión original.
El defecto temporal se verifica con el caso sintético; la desaparición sostenida
en una nueva partida manual debe comprobarse con el ejecutable actualizado.
No se afirma que todo defecto visual del juego esté resuelto.
