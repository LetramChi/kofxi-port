# Planificador: medición y caché de vencimientos

## Qué se midió

Replay Duck/Gato, seed 1, 3651 frames, 60,914 segundos guest, sin ventana,
sin reproducción por dispositivo de audio, con simulación ARM7/AICA y WAV.
Misma flash inicial y `KOFXI_C_FUNCS=none`. Las sesiones guardan hashes del
ejecutable y ROM; el origen manual antiguo no tenía hashes de ROM propios.

Datos: [observaciones de tiempo y ejecutables](host-profile-windows-2026-10-22.json).

La captura cuesta 698,488 ms en la primera medición y 675,952 ms en la segunda.
Los snapshots anidados cuestan 117,240 y 121,068 ms respectivamente: no se suman
otra vez al total de captura. La captura explica menos del 1 % de estas
ejecuciones headless, sin extrapolarlo a video ni a otros tipos de sondas.

Con medición por evento, el planificador recibe **76663988 avances exteriores**
y acumula 23,607 s. AICA ocupa 16,596 s dentro de ese total, SPG 0,831 s
(incluye captura), G1 DMA 0,231 s y watchdog 0,081 s. Las cifras son inclusivas,
pueden solaparse en reentrada y contienen el costo de instrumentación.
El total host sube de 73,16 s sin medición a 79,93 s con ella; no usar la
ejecución instrumentada como benchmark de velocidad del producto.

Las dos capas diagnósticas conservan los 3651 frames y sus 23 campos comunes,
sin campos omitidos; también los 14 archivos RAM/CPU y el WAV. Comparaciones
locales: `artifacts/audit-20261022/*frame-comparison.json` y
`capture-scheduler-binary-comparisons.json`. No son una referencia externa
de fidelidad SH-4.

## Cambio de ejecución

`recomp/patches/0034-scheduler-deadline-cache.patch` guarda el próximo
vencimiento. Un avance anterior a él actualiza el reloj virtual del planificador
sin recorrer todos los eventos. Cancelación, cambio a un vencimiento posterior
y consumo invalidan la caché; una solicitud anterior actualiza el mínimo.
El recorrido original sigue resolviendo eventos vencidos y empates.

No se eliminan eventos, ARM7, DSP, ciclos guest ni dispositivos. El submódulo
permanece sin editar: CMake aplica parches a copias en `boot_tree`. Se fuerza
la recompilación de consumidores por el cambio de tamaño de `Scheduler`.

## Validación diferencial

`kofxi_verify_scheduler_cache` enlaza dos implementaciones: la original del
submódulo fijado, bajo otro namespace, y la candidata. Pasa **1000000
operaciones más límites de desbordamiento**, comparando reloj, deadlines,
flags de armado y callbacks ordenados con sus tiempos y retrasos. Incluye
reprogramación inmediata, cancelación del mínimo, empates, reentrada,
excepción y continuación. Es un corpus determinista, no una prueba exhaustiva.

Resultado: `artifacts/audit-20261022/scheduler-cache-verification.txt`.
Compilar el target `kofxi_verify_scheduler_cache` y ejecutar su `.exe`.

## Replay y velocidad sin instrumentación

Secuencia serial candidato → referencia → candidato, todos con el mismo
replay, sin compilaciones ni otros experimentos de CPU simultáneos:

| Ejecutable | Tiempo host | Velocidad guest/host |
|---|---:|---:|
| Caché, repetición 1 | 69,59 s | 0,875× |
| Referencia sin caché | 72,34 s | 0,842× |
| Caché, repetición 2 | 68,38 s | 0,891× |

Reducción observada de tiempo: 3,8–5,5 %. Es una serie exploratoria en un
equipo de escritorio activo, sin fijar temperatura ni política de energía;
no estima un intervalo estadístico ni prueba velocidad con ventana.
Todavía no alcanza fullspeed.

Ambos candidatos coinciden con la referencia en los 3651 frames y los 23
campos registrados, sin campos exclusivos. Cada candidato conserva 14/14
archivos RAM/CPU, WAV y flash final: **32/32 comparaciones binarias iguales**.
Los snapshots son los puntos antiguos de selección, no snapshots completos
del combate. Los hashes y resultados quedan en el JSON enlazado arriba.

Se conserva la caché en el ejecutable habitual. SHA-256 candidato:
`44642c6b2dfd68cbad3c1f407b04ccb67423a62a5fb9f07b17c7616de857bbd2`.
Referencia conservada en `build/recomp-win-before-scheduler-cache/kofxi_boot.exe`.

## Próximo diagnóstico

Con el replay de la caché validado, separar el tiempo exterior al
planificador entre código traducido, accesos a memoria y despacho. También
faltan intervalos de combate separados de arranque/menús y una referencia
independiente de CPU/IRQ/RAM. El rendimiento con ventana se mide después;
la equivalencia en este corpus no acepta globalmente todo SH-4.
