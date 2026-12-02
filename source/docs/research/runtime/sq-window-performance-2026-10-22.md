# Caché SQ y rendimiento con ventana: 22 de octubre de 2026

## Resultado observado

El replay conservado de 3651 frames representa 60,914 s guest. La caché de
traducción SQ del parche `0037` reduce el tiempo host de 63,12 s a 55,55 y
55,44 s en dos ejecuciones seriales. Es una reducción observada cercana al
12 %, con variación propia del escritorio Windows.

El verificador compara 542060 flushes contra un ejecutable conservado anterior
al cambio: páginas de cuatro tamaños, ambas colas, solapamientos, ASID/SV,
mutaciones UTLB, errores y callbacks de remapeo. Ambos producen el digest
`0ec385de42ac569b`. Los controles de memoria pasan 8 pruebas y 90 aserciones.

La caché usa bloques de 1 KiB para no ocultar páginas menores solapadas. Las
escrituras relevantes de UTLB, PTEH y MMUCR invalidan el resultado. Solo guarda
traducciones exitosas. Conserva el modelo existente, limitado a SQ: los errores
siguen siendo excepciones host y las escrituras UTLB asociativas no están
implementadas. Esto no valida globalmente la MMU ni el SH-4.

## Plazos por frame y ventana

El parche `0038` añade timestamps host opcionales en la misma ancla de vblank.
El analizador comprueba todos los ciclos guest contra el registro por frame.

| Medida | Sin ventana | Ventana y audio |
|---|---:|---:|
| Tiempo host | 56,90 s | 147,18 s |
| Velocidad media guest/host | 1,07× | 0,414× |
| Intervalo mediano | 15,55 ms | 37,88 ms |
| Percentil 95 | 17,26 ms | 75,22 ms |
| Intervalos sobre su presupuesto guest | 438/3650 | 3585/3650 |

El promedio sin ventana supera tiempo real, pero todavía hay intervalos que
exceden su presupuesto. No se declara fullspeed sostenido. Los tiempos incluyen
el escritorio, captura y, con ventana, presentación y esperas de ritmo.

En NVIDIA RTX 2070 Max-Q, a 640×480, el renderer informa 19,56 ms por llamada:
17,47 ms de preparación y 0,76 ms de espera GPU; presentar cuesta otros
5,55 ms. La búsqueda/decodificación de texturas cuesta 8,80 ms y el seguimiento
de VRAM e invalidación 8,64 ms por frame del renderer. Hubo 83436 texturas
decodificadas y 73789 refrescos. El siguiente candidato es reducir invalidaciones
y reconstrucciones de recursos, con comparación de imágenes antes de aceptarlo.
No se ha cambiado filtrado ni calidad visual.

## Equivalencia y límites

Las cuatro comparaciones de replay conservan los 23 campos registrados en los
3651 frames. Las 64 comparaciones binarias de snapshots RAM/CPU, WAV y flash
coinciden. Los snapshots completos son siete anclas tempranas: no prueban toda
la RAM durante combate. El contador de audio sin bloques descartados tampoco
demuestra ausencia de cortes audibles a velocidad reducida.

Resultados: [ejecuciones y comparaciones](sq-frame-performance-windows-2026-10-22.json),
[intervalos sin ventana](frame-times-headless-2026-10-22.json) e
[intervalos con ventana](frame-times-window-2026-10-22.json).

## Referencia independiente localizada

Instalación proporcionada por el usuario:
`C:\Users\Tortita\Documents\Fightcade\emulator\flycast`.
Se confirmó por lectura Flycast Dojo `6.46`, SHA-256 del ejecutable
`23a164cf2096e82ad49ba748d3c90d06f0aad6dd6a9e5f34c4682b6592a6aa64`,
`ROMs/kofxi.zip` y `ROMs/awbios.zip`, además de estados guardados en `data`.
No se modificó ni ejecutó la instalación. Los scripts Lua de training presentes
son para CVS2 y MVC2; no establecen soporte de captura determinista de KOF XI.

EQ-01 sigue abierto: preparar ejecución aislada y establecer entrada por frame,
estado inicial y anclas CPU/IRQ/RAM comparables. Los estados guardados existentes
no deben asumirse compatibles con el recompilado ni con los inputs grabados.
