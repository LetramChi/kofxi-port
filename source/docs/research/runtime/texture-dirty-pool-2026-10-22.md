# Reciclaje de imágenes Vulkan entre claves — 22-oct-2026

## Cambio y límites

El parche `0044-texture-dirty-image-pool.patch` recicla una imagen dirty cuando
se solicita una clave nueva con las mismas dimensiones. Todas las imágenes
subidas usan RGBA8, aunque cambie la codificación guest. Se sustituye la
descripción de origen y se reutiliza la ruta de subida y actualización de
sampler ya comprobada. No se toma una entrada limpia: podría estar referenciada
por el comando del frame actual. Las fuentes inválidas o fuera de rango siguen
el camino anterior de fallo de decodificación.

El pool conserva el límite de descriptores y añade un presupuesto blando de
64 MiB para asignaciones de imágenes. Antes de una nueva asignación retira
entradas dirty si hace falta; nunca rechaza una imagen necesaria por superar
ese presupuesto. No es un límite estricto de VRAM total: no incluye staging,
otros recursos ni memoria privada del driver. El tamaño se obtiene del requisito
real de asignación de cada imagen y se descuenta al liberarla.

## Verificación

La prueba Vulkan pasa con la capa de validación forzada y stderr vacío:

- Reescritura, invalidación explícita, cambio de paleta y de sampler conservados.
- 2060 claves nuevas compatibles atendidas sin nuevas asignaciones de imagen.
- Presupuesto de un byte fuerza retirada de recursos dirty; una imagen necesaria
  de tamaño distinto sigue dibujándose correctamente.
- Destruir el renderer deja el contador de imágenes asignadas en cero.

El conjunto termina con 7 asignaciones acumuladas y 2065 subidas reutilizadas.
Su digest de los primeros siete renders sigue siendo `be62796e0ef34b25`.
Son pruebas sintéticas, no cobertura de todos los formatos o drivers.

El replay completo conserva las huellas de los **3360 renders offscreen**
frente a la referencia anterior. Coinciden también los 23 campos de los 3651
frames de estado guest comparados. Las huellas no son una exportación completa
de imágenes ni una referencia independiente del PVR original.

Las cinco comparaciones completas suman 80 comparaciones binarias de snapshots
RAM/CPU, WAV y flash final, todas iguales. Los snapshots completos siguen siendo
siete anclas tempranas; no prueban igualdad de toda la RAM durante combate.

## Rendimiento con ventana y audio

Para los mismos 60,914 s guest, sin huellas gráficas:

| Orden | Ejecutable | Tiempo host | Velocidad guest/host |
|---|---|---:|---:|
| 1 | Pool | 96,64 s | 0,63× |
| 2 | Referencia anterior al pool | 139,43 s | 0,44× |
| 3 | Pool | 92,61 s | 0,66× |

Reducción observada de tiempo host: aproximadamente 31–34 % respecto al control
intermedio. Son ejecuciones seriales en el escritorio Windows, no una garantía
para todos los equipos o escenas. No se alcanza fullspeed.

Las asignaciones bajan de 48480 a 1062 y hay 66234 cambios de clave reciclados.
En la repetición, preparar cuesta 2,85 ms por render frente a 14,67 ms del
control. La presentación sigue costando 5,64 ms por llamada. Las imágenes del
pool alcanzan 20775424 bytes de asignación (19,8 MiB); no hubo retiradas por
presupuesto en este corpus. Los marcados dirty repetidos no se interpretan
como subidas efectivas.

La corrida con huellas tarda 105,99 s: se conserva como prueba gráfica y no
se mezcla con los controles de velocidad.

## Presentación inmediata: experimento negativo

Con `--unthrottled --present-mode immediate`, sin huellas gráficas, el replay
tarda 106,31 s y presentar sigue costando 6,21 ms por llamada. No aparece aviso
de fallback a vsync y se conservan los 23 campos en los 3651 frames, WAV, flash
y snapshots. Este experimento no mejora el control con vsync; no se atribuye
el costo restante solamente a esperar el refresco. Falta separar lectura/copia
de píxeles, subida de presentación, adquisición y envío del swapchain.

Evidencia: [ejecutables, métricas y comparaciones](texture-dirty-pool-2026-10-22.json).
CPU/MMU/FPU/IRQ, referencia externa y fullspeed sostenido siguen abiertos.
