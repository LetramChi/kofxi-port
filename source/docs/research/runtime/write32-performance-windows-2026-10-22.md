# Memoria: muestreo nativo y ruta común de write32

## Evidencia del cuello de botella

El control de 3651 frames con caché del planificador tarda 67,89 s host para
60,914 s guest. La ejecución con sonda tarda 71,32 s y recoge **21647 muestras,
cero errores**, con temporizador de alta resolución. Son muestras de RIP por
tiempo de pared, sin stack walk; no son tiempos exclusivos de CPU.

El 34,03 % se resuelve en funciones de memoria fuera de línea, incluido
`DcMemory::write32` (21,01 %) y `sq_flush` (7,62 %). Código traducido y helpers
inlined suman 29,46 %, ARM7 11,43 %, mixer/DSP 9,88 % y despacho ABI 3,68 %.
No separar el costo de helpers inlined como si se hubiese medido por sí solo.

[Muestras resueltas y símbolos](host-rip-samples-windows-2026-10-22.json).
El mapa corresponde al ejecutable muestreado y se conserva con su hash en la
sesión. Se ajusta ASLR con la base real de cada módulo. El analizador conserva
aliases plegados, descarta etiquetas internas `$LN` y declara resolución al
símbolo de función anterior, sin afirmar límites exactos ni atribución de inlining.

REA 6.7.0 no ofrece la captura de procesos Windows requerida en este entorno.
La sonda propia es evidencia local del runtime; no se presenta como Evidence
producida por REA. Suspende brevemente el hilo principal, obtiene RIP y lo
reanuda antes de reservar memoria o escribir archivos. Solo lee el contexto
host y un marcador de frame atómico; no lee ni escribe CPU/RAM guest.

## Implementación y reproducción

- `recomp/devices/host_sampler.cpp`: sonda Windows x64 optativa.
- `recomp/patches/0035-windows-host-sampler.patch`: inicio/parada y marcador de
  frame; CMake produce el `.map` de MSVC junto al ejecutable.
- `scripts/run_recomp_arcade.py --host-samples`: activa la sonda, guarda mapa,
  hashes y conteo; falla si se solicitó muestreo y no se produjo evidencia.
- `scripts/analyze_host_samples.py SESSION --out INFORME.json`: resuelve muestras
  sin PDB ni red; permite acotar por frame. Los bloques de 1000 frames son
  intervalos numéricos, no fases del juego ya identificadas.

La sonda se desactiva por defecto. El costo observado con sonda no se resta
automáticamente para fabricar una cifra de rendimiento sin instrumentación.

## Cambio medido

`recomp/patches/0036-write32-ram-leaf.patch` separa el caso común de escritura
en RAM sin observadores ni journal/hash/watch. Conserva exactamente los filtros
de alias y exclusión P4 existentes. Esa ruta escribe y retorna; la compilación
MSVC confirma que no necesita marco de pila ni recorrido CCN/UTLB.

El resto entra al cuerpo anterior, conservado en `write32_slow`, incluyendo
MMIO, registros CCN/UTLB, observadores, journal, hashes y watchpoints.
No cambia el tamaño de `DcMemory`, sus campos ni sus métodos virtuales.
Se conserva la implementación anterior en el ejecutable de referencia:
`build/recomp-win-before-write32/kofxi_boot.exe`.

## Validación

Antes del parche se compiló y ejecutó `kofxi_verify_write32_paths` contra el
runtime anterior. Luego se repitió contra la candidata. Coinciden las ocho
sumas de estado de **131072 escrituras RAM**, incluyendo aliases/mirrors,
accesos sin alinear que el runtime admite sin cruzar su asignación, extremos
válidos de RAM, callbacks antes de la escritura, journal undo/redo, hash/watch,
MMIO, P4, UTLB y CCN. Esto conserva contratos del runtime anterior; no demuestra
que su tratamiento de alineación o MMU sea una reproducción global de SH-4.

Ambas salidas tienen SHA-256
`0e6a74c0ffabfb2d47fbce51f946ae8f3957e9f567082c930489cccea9b297af`.
Las pruebas existentes `dream_runtime_tests --test-case="memory:*"` pasan:
**8 casos, 90 aserciones**, sin fallos. Los otros 64 casos no se ejecutaron.

Replay serial, sin sonda ni compilaciones simultáneas:

| Ejecución | Tiempo host | Guest/host |
|---|---:|---:|
| Candidata 1 | 60,59 s | 1,005× |
| Referencia | 67,83 s | 0,898× |
| Candidata 2 | 64,38 s | 0,946× |

Reducción observada de tiempo frente a esa referencia: **5,1–10,7 %**. La
variación entre candidatas impide declarar fullspeed sostenido. No se fijaron
temperatura ni política de energía; no es un intervalo estadístico.

Los dos candidatos coinciden en los 3651 frames y sus 23 campos comunes.
También coinciden 14 archivos RAM/CPU, WAV y flash final por candidato:
**32/32 comparaciones binarias iguales**. Los snapshots completos son puntos
de selección del corpus anterior; no prueban toda la RAM durante el combate.
La propia sonda también pasó los controles de frames, snapshots, WAV y flash.

[Resultados, hashes y comparaciones](write32-performance-windows-2026-10-22.json).
Ejecutable aceptado en este corpus: SHA-256
`07408f9264a32e9c3ec696e8f53e7cd57c5c33a6ca4dc84c8817babddfdd4e89`.
Los logs de compilación/verificación y capturas locales están en
`artifacts/audit-20261022/` y `artifacts/arcade-runs/write32-leaf-*`.

## Qué sigue abierto

Medir intervalos y plazos por frame, separando carga, menús y combate; revisar
la traducción UTLB de `sq_flush`, que vuelve a recorrer 64 entradas; después
medir la ruta con ventana/audio. Cualquier caché debe conservar misses,
matches múltiples, ASID, cambios CCN/UTLB y orden de dispositivos.
Sigue pendiente la referencia independiente de CPU/FPU/IRQ/RAM (EQ-01).
La proximidad a tiempo real no cierra la fidelidad global ni la decompilación.
