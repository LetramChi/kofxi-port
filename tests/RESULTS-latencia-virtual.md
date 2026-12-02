# Mediciones de latencia virtual (Fase A de `source/docs/plans/plan-latencia-virtual-netplay.md`)

## 2026-12-01 · Mac M2 Pro (macOS, build `macos-netplay`) · costo por componente

**Cómo:** `kofxi_boot --window --unthrottled --present-mode immediate --no-audio --max-frames 9000`
(modo attract, sin jugar; `KOFXI_MATCH_SERVER=off`). Perfil con `sample <pid> 8` de macOS, 8 s tomados
a los 6 s de arrancar. Se cuentan solo las muestras "self time" de los hilos que no esperan.

**Velocidad:** 9000 cuadros en 32.18 s de pared = 3.58 ms por cuadro con dibujo y presentación
incluidos (4.7x tiempo real). Con `--audio` o `--no-audio` el tiempo es el mismo: el AICA se emula igual.

| Componente | Muestras | % del trabajo no ocioso |
|---|---:|---:|
| AICA (ARM7 + mezcla + DSP) | 1459 | 44.4% |
| · `Mixer::dsp_step` | 612 | 18.6% |
| · `Arm7::step` | 424 | 12.9% |
| · mezcla de canales | 290 | 8.8% |
| Memoria / bus (incluye `memcmp` del escaneo de VRAM del renderizador, 190) | 639 | 19.5% |
| Juego traducido (SH-4) | 559 | 17.0% |
| Planificador / runtime de CPU | 283 | 8.6% |
| Sistema, GPU y otros | ~345 | ~10% |

Total no ocioso: 3285 muestras (35 000 más son hilos esperando).

**Lectura (H1 de la Fase B):** el AICA es el componente más caro, ~44% del trabajo, y en el modo attract
casi no suena nada: un log previo mostró 0 canales activos y 0 de 59 254 muestras con sonido, y aun así el
DSP corre en cada muestra. El juego traducido en sí es solo ~17%.

**Proyección (no medida):** si un cuadro especulativo se salta el AICA, cuesta ~56% de uno completo
(≈ 2.0 ms de 3.58). Con k = 3 serían ≈ 3.58 + 3 × 2.0 ≈ 9.6 ms en esta Mac, dentro de 16.7 ms.
En los PC de prueba el cuadro cuesta 4.6–5.7 ms sin run-ahead (README), así que k = 3 quedaría en 11–14 ms
si la proporción se mantiene; falta medirlo.

**Límites de esta medición**
- Es modo attract, no una pelea: el dibujo y el juego pesan más en pelea; el AICA, probablemente, no.
- Una sola corrida de 8 s en una sola máquina; no hay repetición ni varianza.
- `sample` muestrea cada 1 ms y mezcla hilos: sirve para proporciones, no para milisegundos exactos.
- No se midió la latencia de control a pantalla (necesita cámara o fotodiodo).
- No se probó H2: que saltarse el AICA en cuadros especulativos no cambie el estado de jugabilidad.
- El modo sin ventana (`--config ... sin --window`) reporta `0 TA chunks`: no ejecuta la ruta gráfica del
  juego y no sirve para medir.

## Siguiente

- Repetir en pelea real (CPU vs CPU o repetición `.kxr`) y en los PC Windows.
- H2: comparar hash de estado con y sin AICA en cuadros especulativos.
- Posible mejora aparte, también para cuadros normales: no correr el DSP cuando no hay canales activos
  (cuidando que no cambie el audio ni el estado de forma distinta en cada PC).
