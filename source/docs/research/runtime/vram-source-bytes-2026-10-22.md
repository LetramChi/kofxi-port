# Invalidación por bytes de textura: 22-oct-2026

El parche `0039-texture-source-byte-invalidation.patch` compara los bytes de
origen de cada entrada que toca una página modificada. Antes se retiraban
todas las texturas que compartían esa página de 4 KiB. La copia anterior de
VRAM se conserva hasta comprobar todas las entradas; las comparaciones se
limitan a la intersección con la memoria disponible.

## Verificación

`kofxi_texture_cache_tests` coloca dos texturas distintas en la misma página,
reescribe una, escribe inmediatamente fuera de su rango, modifica después la
segunda y toca el último byte de la memoria. Se comprueban colores y el digest
de todos los píxeles de siete renders. Referencia conservada con `--allow-coarse`
y candidata producen `be62796e0ef34b25`; decodificaciones 8 → 4 y retiros 6 → 2.
Esta prueba usa RGB565 lineal sintético; no es comparación visual del juego
completo ni de todos los formatos PVR.

El replay con ventana/audio conserva los 23 campos en 3651 frames. Coinciden
los 14 archivos de snapshots RAM/CPU, WAV y flash final. Siguen vigentes los
límites temporales de los snapshots y del modelo SH-4 documentados previamente.

## Rendimiento: no hay ganancia demostrada

La candidata tarda 144,61 s y el control serial posterior 142,35 s, para
60,914 s guest. El control anterior de otra ejecución tardó 147,18 s: la
variación impide atribuir una mejora de velocidad a este cambio. No se acepta
como solución de fullspeed.

Se reducen refrescos 73789 → 72225 y decodificaciones 83436 → 83366 en el
corpus, pero persisten decenas de miles de asignaciones y reconstrucciones de
recursos. Preparación: candidata 16,66 ms, control 16,82 ms por frame del
renderer. Próximo experimento: reutilizar imagen/memoria/descriptores al cambiar
los píxeles de una textura, con sincronización y equivalencia visual verificadas.

Evidencia estructurada: [ejecutables, tiempos y comparaciones](vram-source-bytes-2026-10-22.json).
