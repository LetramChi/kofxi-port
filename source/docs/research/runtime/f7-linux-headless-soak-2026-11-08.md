# F7 — soak headless Linux x86-64 (08-nov-2026)

**Alcance:** medición lateral de una corrida larga del runtime Linux headless.
No es R05 (Windows), no es aceptación de F7 y no incluye ventana ni audio de
dispositivo.

## Identidad

| Dato | Valor |
|---|---|
| Binario | `kofxi_boot`, gcc 12.2, preset `linux-x86_64-release`, SHA-256 `f4278189…` |
| Escenario | `f4-soak-12000.toml` (12000 frames de combate idle, reloj a 99) |
| Invocación | `scripts/run_recomp_versus.py --headless` |
| Frames guest | 18030 (12000 de escenario + arranque) |
| Tiempo guest | 300,783 s (60.156.650.214 ciclos) |
| Tiempo host | 310,70 s |
| Relación | **1,03× tiempo real** |
| Destinos sin traducir | **0** |
| Accesos sin mapear | **0** |
| Audio | `--no-audio` |

El tiempo de host incluye el runner de Python; la relación guest/host del
reporte del binario es 1,03×. La corrida no presentó errores ni fallos de
memoria.

## Lectura

En esta máquina Linux x86-64, sin GPU ni ventana, el runtime sostiene el ritmo
de un combate idle de 18030 frames con un margen de ~3 % sobre el reloj guest.
No mide presentación, vsync, audio, p99 por frame ni una partida completa.

## Límites

- No acredita R05: R05 es Windows con presentación/audio y plazos por frame.
- No acredita F7: falta ventana, pipeline Vulkan, audio de dispositivo, sesión
  completa y corpus por plataforma/compilador.
- Una sola corrida; no hay percentiles ni comparación controlada con otra
  build.
- El escenario no tiene inputs de combate: mide el bucle idle, no una pelea
  jugada.
