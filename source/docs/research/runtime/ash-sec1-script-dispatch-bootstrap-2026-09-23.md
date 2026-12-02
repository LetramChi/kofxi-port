# Sec1 → intérprete: intento de captura runtime (2026-09-23)

## Configuración

- Flycast: `/home/tortita/flycast-debugger/flycast-gdb`
- ROM: `kofxi.zip`
- Estado: `kofxi_2.state`
- Breakpoint lógico: `0x8C0BA950` (`uni_script_interpret_entry`)
- Sonda: `scripts/capture_sec1_script_dispatch.py`
- Timeout de captura: 600 s

## Resultado

La ROM y el estado cargaron correctamente en Flycast, pero el bootstrap quedó
ocupado durante varios minutos en la secuencia de accesos MPR/DMA. El log llegó
a más de 41.000 eventos `KOFXI_MPR_FILE` sin alcanzar una parada en
`0x8C0BA950`; el NDJSON quedó vacío. La sonda permaneció conectada durante la
espera y fue retirada junto con Flycast mediante interrupción limpia.

## Interpretación

Este experimento es **inconcluso**, no un control negativo del intérprete. No
demuestra que Sec1 no se use ni que el breakpoint sea incorrecto: el emulador
no llegó a la ventana de juego dentro del tiempo disponible. La causa
observada está en el coste del bootstrap del savestate y su replay de MPR/DMA.
La evidencia estática de Ghidra y la sonda reproducible siguen siendo válidas;
la próxima captura debe usar un estado ya detenido en la pelea o un arranque
con el CPU pausado después de cargar el estado.
