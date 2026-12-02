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

## 2026-12-01 · H2: ¿un cuadro adelantado sin DSP ni mezcla deja el mismo estado de jugabilidad?

**Resultado: sí, en el escenario probado.** 0 diferencias en CPU, RAM (16 MB) y VRAM (8 MB) al final de
6280 ráfagas, con niveles livianos 1 y 2 y con k = 1, 2, 3 y 4 cuadros adelantados.

**Cómo (estudio, solo con variables de entorno; no cambia el juego normal):**
- `KOFXI_RA_LITE=1` apaga el DSP de efectos en los cuadros adelantados; `=2` además hace que los canales
  avancen sin calcular la muestra (`g_mixer_skip_dsp` y `g_mixer_quiet`, que ya existían para la prueba
  de rollback). El ARM7 sigue corriendo en ambos niveles.
- `KOFXI_RA_DUAL=1` repite cada ráfaga dos veces desde el mismo estado guardado (primero liviana, luego
  completa) y compara CPU, RAM, VRAM y memoria de sonido en memoria. `KOFXI_RA_N=k` fuerza k (máx 4).
  `KOFXI_RA_HASH=archivo` anota la huella (CPU, RAM, VRAM) del último cuadro de cada ráfaga.
- Escenario: ventana, sin límite de velocidad, `--rtc-seed 1`, `--press` con un guion del jugador 1 que
  llega desde el título hasta una pelea contra la CPU (cuadros ~4300 a ~6500 de pelea; el resto es
  advertencia, título y selección). Se restaura el guion de botones entre pasadas.

| Prueba | Ráfagas | CPU | RAM | VRAM | Memoria de sonido |
|---|---:|---:|---:|---:|---:|
| Control: completo contra completo (k=1) | 6284 | 0 | 0 | 0 | (no medida) |
| Liviano 1 contra completo (k=1) | 6284 | 0 | 0 | 0 | (no medida) |
| Liviano 2 contra completo (k=1) | 6284 | 0 | 0 | 0 | distinta en 2635 ráfagas |
| Liviano 2, k=2 / 3 / 4 | 6283 / 6282 / 6281 | 0 | 0 | 0 | distinta en 2635 ráfagas |

El control positivo importa: el modo liviano sí cambia la memoria de sonido (2635 ráfagas), así que
la igualdad de RAM y VRAM no es porque la bandera no se aplique.

**Velocidad (indicativa, ruidosa).** Las corridas salen en dos modos, ~55 s (2.0x tiempo real) o ~107 s
(1.0x), sin relación con el modo liviano (parece el ritmo de pantalla de macOS). Entre las corridas
rápidas, k = 3: ráfaga completa 5.2 ms, liviana 4.1–4.3 ms, unos 20–25% menos. Menos que el 44% esperado:
el ARM7 sigue corriendo y ese perfil era del modo attract.
**Hallazgo aparte:** guardar y cargar el estado cuesta ~0.6 ms cada vez (~1.2 ms por ráfaga) y copia
~6656 páginas por guardado, o sea toda la RAM y la VRAM; ese costo fijo no depende de k.

**Límites**
- Una sola partida con botones simulados del jugador 1 y un rival de la CPU: no hay dos jugadores humanos
  (ver el plan: los efectos del run-ahead y la predicción dependen de entradas de ambos lados).
- Se compara el estado de CPU, RAM y VRAM al final de la ráfaga, no la imagen final ni el audio.
- Una máquina (M2 Pro). No se probó el ARM7 apagado (nivel 3), solo DSP y mezcla.
- Con run-ahead ya activo, la huella de la línea de tiempo real no se escribe (la re-entrada no pasa por
  `frame_hash`); no se comprobó con huella que el modo liviano no filtre estado a la línea real, aunque
  cada ráfaga se descarta cargando el estado guardado.
- **Hallazgo sin explicar:** dos ejecuciones idénticas con ventana difieren en 8 bytes de RAM
  (`0x8c38c510` y `0x8c38db78`, parecen contadores) desde el cuadro 5. Dentro de un mismo proceso no hay
  ruido (el control da 0). Conviene entender de dónde sale antes de fiarse de comparaciones entre procesos.
