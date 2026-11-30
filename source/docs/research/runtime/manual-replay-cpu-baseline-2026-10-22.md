# Replay manual: referencia determinista para CPU y rendimiento

## Resultado observado

La sesión manual `freeplay-windows/20261022T225839.946421Z` se reprodujo sin
ventana en `artifacts/arcade-runs/manual-duck-gato-replay-01`. Ambas usan el
mismo ejecutable SHA-256
`40240118508ecb81465d29050e0a79170f925530c06b5637ec2475d2b1ec4381`, seed 1,
flash inicial y `KOFXI_C_FUNCS=none`.

- **3651/3651 frames coinciden en todos los campos comparados**: ciclos, PC,
  PR, SR, registros generales/bancados, registros especiales, FR/XF en bits,
  inputs, escena, equipos, actores y otros observables del frame.
- **7/7 snapshots RAM de 16 MiB y 7/7 snapshots CPU son idénticos**.
  Los frames son 0, 43, 48, 73, 137, 421 y 981: estos snapshots pertenecen al
  arranque/selección. No son dumps completos durante los movimientos de combate;
  en combate sí se compararon los registros y campos publicados por frame.
- La referencia y el replay reportan cero destinos de llamada sin traducir y
  cero accesos no mapeados dentro de esta ejecución.
- El final de referencia es cierre de ventana; el de replay es límite de frames.
  Sus reportes finales no se comparan como si fueran el mismo instante CPU:
  el dominio exacto es el muestreo por frame y los snapshots enumerados.

Receta:

```powershell
$env:KOFXI_C_FUNCS = 'none'
& .\tools\window-sdk\python312\python.exe scripts/run_recomp_arcade.py --replay artifacts/freeplay-windows/20261022T225839.946421Z --headless --binary build/recomp-win-window/games/kofxi/kofxi_boot.exe --keyframe-every 0 --out artifacts/arcade-runs/manual-duck-gato-replay-NUEVO
```

`run_recomp_arcade.py` ahora acepta también la procedencia `launch.json` de
las primeras grabaciones Windows. La lee sin modificar la sesión original y
verifica hash de binario, seed y flash inicial. Aquella grabación no guardó
hashes de ROM: el replay registra los actuales y declara explícitamente
`source_rom_hashes_available=false`; no se inventa una comprobación retrospectiva.

Los informes completos están en `full-comparison.json`, `snapshot-comparison.json`
y `session.json` del directorio de replay. La comparación de frames utiliza
`scripts/compare_arcade_frames.py`.

## Qué permite afirmar sobre CPU

La ejecución manual es reproducible en headless dentro de este build. Esto
proporciona un corpus para localizar la primera divergencia al cambiar código,
compilador o plataforma. No prueba una implementación SH-4 universalmente exacta:
ambas ejecuciones comparten el mismo runtime y podrían compartir defectos.
Tampoco sustituye la comparación de C recuperado contra el SH-4 ni una referencia
independiente del ROM original en Flycast/hardware.

Para avanzar la aceptación de CPU, mantener explícitos registros/FPU,
redondeos y excepciones, ciclos, delay slots, alias/MMU, interrupciones y estados
de dispositivos. Un PASS lógico de acciones no acepta automáticamente esos
contratos. Cero destinos sin traducir en esta sesión es una observación del
corpus, no cobertura universal ni recuperación completa de la lógica en C.

## Rendimiento y prioridad acordada

El reporte del replay registra 60,914 segundos guest y 87,85 segundos host;
la grabación con ventana registra 60,915 y 158,82 segundos respectivamente.
Estos tiempos contextualizan la lentitud, pero no constituyen un benchmark
controlado: durante parte del replay hubo otro experimento headless concurrente.
No atribuir la diferencia completa a un solo subsistema ni extrapolarla a Asahi.

Prioridad solicitada: fidelidad CPU y ejecución a velocidad original antes de
suavizado/resolución del renderer. No omitir el ARM7, el mixer/DSP AICA ni ciclos
del SH-4 para ganar velocidad: pueden cambiar el estado que ve el programa.
Primero medir tiempo host por subsistema con instrumentación separada, conservar
el replay sin instrumentación como control y aceptar optimizaciones solo si
mantienen el status/ciclos comparables dentro del dominio declarado.

No hacen falta nuevas pruebas manuales con ventana para este bloque. La captura
ya permite buscar comandos y repetir entradas. Las opciones existentes de escala
y el filtrado del presenter quedan como trabajo visual posterior; aumentar escala
no reconstruye detalle que no esté en los sprites originales.
