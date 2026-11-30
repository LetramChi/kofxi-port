# Lectura de imagen y sincronización Vulkan en Windows

Los parches 0045–0048 compilan en el recomp y el visor. La lectura de imagen
prefiere memoria HOST_CACHED y HOST_COHERENT, con fallback a la política anterior,
y añade una barrera de transferencia a lectura host. Los semáforos de presentación
se asocian a la imagen del swapchain. Las capturas se hacen antes de presentar,
mientras la aplicación posee la imagen.

## Rendimiento

Bloque serial: 60,914 segundos guest, 3651 frames, ventana y audio.

| Ejecución | Tiempo host | Copia para presentación | Espera GPU |
| --- | ---: | ---: | ---: |
| Candidato 1 | 115,08 s | 0,121 ms | 11,90 ms |
| Referencia anterior | 116,00 s | 5,464 ms | 5,56 ms |
| Candidato 2 | 115,45 s | 0,130 ms | 10,78 ms |
| Candidato con FPS | 115,63 s | 0,704 ms | 10,29 ms |

La copia consume menos CPU, pero el tiempo total no mejora materialmente:
aproximadamente 0,53× de velocidad real. La espera GPU crece. Las medidas host
no distinguen ejecución GPU de espera en cola, ni prueban que vsync sea la causa.
El control inmediato posterior se detalla abajo. El resultado anterior de modo
inmediato corresponde a otro build.

## Regresión

- Coinciden las 3360 huellas de render con la referencia previa.
- Cuatro pares conservan los 23 campos de los 3651 frames.
- Cada par conserva 16 archivos RAM/CPU, WAV, flash final e inicial AMD: 19
  comparaciones binarias. Incluye RAM/CPU al frame 3650, después del combate.
- La captura presentada de 960×720 coincide byte por byte con la referencia.
- La captura candidata con validación produce cero mensajes `vulkan:`. El visor
  captura cuatro frames con stderr vacío. La prueba sintética de texturas pasa
  con validación.

Los snapshots finales comparan replays entre builds. La grabación manual original
solo tenía snapshots completos tempranos. No se le atribuye RAM completa durante
combate. Las huellas tampoco prueban equivalencia PVR independiente ni CPU universal.

[Datos y hashes](cached-readback-windows-2026-10-23.json). Los artefactos conservan
el directorio de la sesión iniciada el 22 de octubre.

## Control inmediato posterior

El mismo binario con `--present-mode immediate --unthrottled` completa el replay
en **80,80 s** (0,754×), frente a unos 115 s con presentación habitual. Espera GPU
medida: 0,47 ms; copia: 0,129 ms. Conserva los 23 campos en 3651 frames y los 19
archivos binarios, incluido RAM/CPU final. Esta observación cambia la prioridad:
la espera de presentación sí afecta al camino nuevo, aunque el control anterior
al caché no mejorara. La repetición tarda **86,56 s** (0,704×), con espera GPU
de 0,49 ms, conservando otra vez los 3651 frames y 19 archivos binarios.
La mejora se reproduce con variación; no se declara fullspeed. Cambiar modo y
limitador juntos no aísla cuál de los dos produce la ganancia. Quedan controles
de una sola variable y perfil de CPU bajo el nuevo camino. El modo inmediato
puede producir tearing; no se cambia por ahora la configuración del lanzador.

Los intervalos del primer control tienen mediana 21,34 ms y p99 70,86 ms;
3444 de 3650 exceden su presupuesto guest. No son una cuenta de frames perdidos.

### Controles de una variable

| Modo | Limitador guest | Tiempo host |
| --- | --- | ---: |
| vsync | activo | 115,08–115,45 s |
| vsync | desactivado | 115,70 s |
| inmediato | activo | 85,25 s |
| inmediato | desactivado | 80,80–86,56 s |

El control inmediato con limitador y el control vsync sin limitador conservan
23 campos en 3651 frames y 19 archivos binarios cada uno. El resultado apoya
priorizar el modo de presentación: quitar solo el limitador no mejora esta carga.
No es una caracterización de todos los drivers o monitores. Evidencia:
[controles](presentation-factor-controls-2026-10-23.json).

### Perfil del camino inmediato

Con el muestreador Windows activo tarda 83,05 s; conserva también 3651 frames,
23 campos y los 19 binarios. Las 25050 muestras se resuelven con el mapa exacto
del binario. Principales símbolos: write32 10,06%, ARM7 step 8,90%, rutina guest
`8c03c6e4` 8,87%, DSP step 7,51%, decode_texture 6,21% y rutina guest `8c022ee8`
5,06%. Son muestras de posición de ejecución, sin stack; incluyen helpers
inlineados y no son tiempos exclusivos. Las categorías ARM7 y mixer/DSP suman
21,23% de muestras. No se propone quitar audio ni omitir ejecución guest.

Siguiente optimización: revisar las dos rutinas guest calientes y la ruta write32
antes de elegir un cambio; contrastar cualquier sustitución con accesos, ciclos,
IRQ y estado completo. La decodificación de texturas también sigue siendo un
costo visible pese al reciclaje de recursos. [Perfil completo](cached-immediate-host-samples-2026-10-23.json).

El lanzador Python de juego libre admite ahora `--present-mode` y `--unthrottled`,
conservando vsync por defecto. Para experimentar sin tocar la configuración:

```powershell
tools/window-sdk/python312/python.exe scripts/run_recomp_freeplay_windows.py --present-mode immediate
```

El comparador de frames se corrigió para rechazar también una cola sobrante en
la captura candidata cuando no se solicita `--max-frames`. Los controles sintéticos
de igualdad, truncamiento, cola sobrante y comparación limitada pasan; resultado
local `artifacts/audit-20261022/frame-comparator-guards/result.json`. Las nuevas
comparaciones completas verifican explícitamente 3651 frames en ambos lados.
[Comparación](cached-readback-immediate-2026-10-23.json).

## Procedencia de flash y estado inicial

El runner y el lanzador conservan ahora `aw-bios-flash-initial.bin` y su SHA256,
además de la flash de consola: son dispositivos distintos. Un registro nuevo de
120 frames y su replay conservan los 23 campos, RAM/CPU y flash. Las grabaciones
antiguas sin hash inicial AMD declaran esa ausencia. El `.nvmem` postpartida de
Flycast no constituye un estado inicial alineado.
Ver [auditoría de flash](eq01-flash-state-audit-2026-10-22.json).

## Referencias

- [Memoria Vulkan](https://docs.vulkan.org/refpages/latest/refpages/source/VkMemoryPropertyFlagBits.html).
- [Sincronización y lectura CPU](https://docs.vulkan.org/guide/latest/synchronization_examples.html).
- [Semáforos de swapchain](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html).
