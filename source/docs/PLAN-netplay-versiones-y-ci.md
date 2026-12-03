# Netplay entre plataformas, versiones y compilación en GitHub Actions

Escrito el 2026-12-03, tras el primer intento fallido de jugar Mac contra Windows.

## Qué pasó y por qué

| Síntoma | Causa |
|---|---|
| "The host has another version of the game" | La compatibilidad se medía con los bytes del `.exe`. El Mac tenía que presentar la huella de una copia del `.exe` del rival, la copia no estaba, y `jugar.sh` solo avisaba con una línea |
| Actions terminaba sin nada que descargar | El workflow compilaba pero no subía artefactos |
| Artefacto con 4 `.exe` y ninguno era el juego | Se publicaron programas de prueba. El juego necesita el payload de la ROM, que no está en GitHub |
| El artefacto seguía en "-" tras el arreglo | El cambio no se había subido, y `macos-netplay` no disparaba el workflow |
| Comandos del README imposibles de seguir | `jugar_red.ps1` y `repetir_sesion.ps1` se habían borrado. `tools/prepare.py` no existe |
| Varias vueltas antes de acertar la solución | Se implementó y propuso sin acordar antes los requisitos (sin ROM en GitHub, sin el Mac como servidor de builds, release automático) |

## Requisitos acordados

1. Cada push publica un release sin intervención.
2. La ROM y todo lo derivado de ella nunca salen del PC de cada jugador.
3. El Mac no actúa como máquina de compilación para otros.
4. Windows: extraer, copiar `kofxi.zip`, preparar con PowerShell y jugar.
5. Dos builds de las mismas fuentes se reconocen en cualquier plataforma.

## Solución actual (commit ad93c07)

- **Versión de compatibilidad** (`9.9.1+xxxxxxxx`): huella de las fuentes, calculada al compilar (`source/recomp/cmake_compat_id.py`). Además deben coincidir los datos de la ROM.
- **Release**: el job `kit` publica un pre-release con fuentes, herramientas y preparador. `Preparar.cmd` compila `kofxi_boot.exe` en el PC del jugador.
- **Pre-release a propósito**: el actualizador del juego mira el release "latest" de este repositorio.

## Estado: qué falta comprobar

- [ ] El job `kit` termina bien en GitHub.
- [ ] `Preparar.cmd` completa en un Windows real con ROM.
- [ ] El kit y el build de Mac muestran la misma versión.
- [ ] Una partida Mac contra Windows conecta.
- [ ] La partida no da `DESYNC DETECTED` (la misma versión no lo garantiza).

## Pendiente de mejorar

| Problema | Posible solución |
|---|---|
| **UPDATE GAME** (F2) reemplazaría el build propio por el oficial | Desactivarlo en los builds del kit |
| `./preparar.sh` llama a `tools/prepare.py`, que falta | Usar `kofxi_preparar` |
| Cada push crea un release | Publicar solo con etiquetas, o borrar los antiguos |
| No se ve la versión propia en el menú F2 | Mostrar `KOFXI_COMPAT_ID` junto al número y, al rechazar, la del rival |
| Un cambio que no afecta la partida también cambia la versión | Reducir las fuentes que entran en la huella |
| La primera preparación es lenta y el kit es grande | Precompilar en CI lo que no depende de la ROM |
| `scripts/ci/windows-cross.sh` y el kit configuran la compilación por separado | Unificar versiones de herramientas y opciones |

Alternativas descartadas: copiar el `.exe` del rival (frágil), runner propio en el Mac (no se quiere) y subir el payload a GitHub (es parte del juego).

## Para que no vuelva a pasar

1. **Antes de implementar**, anotar los requisitos y confirmar qué se va a entregar y qué no.
2. **"Hecho" significa comprobado**: workflow en verde, archivo descargado y abierto. Si no se pudo comprobar, se dice.
3. **El CI debe probar lo que se entrega**: el job `kit` compila con las herramientas del propio paquete.
4. **El README se verifica contra el repositorio**: todo archivo que menciona debe existir. Conviene que el CI lo revise.
5. **Probar el netplay entre plataformas** antes de dar por buena una versión que cambie red, estado o simulación.
6. **Los errores deben decir qué difiere**: versión o datos, la propia y la del rival.
7. **Los dos jugadores usan el mismo release.** Se compara `VERSION.txt` antes de jugar.
