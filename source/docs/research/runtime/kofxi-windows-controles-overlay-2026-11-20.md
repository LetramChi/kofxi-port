# KOF XI Windows · Verificación del 20 de noviembre de 2026

Ejecutable probado y distribuido, SHA-256 `0999e16c2e556389198e84e83e43c1f1db499b0a5f2f1887630690aa1e1528ed`. PE32+ x86-64 compilado en Release. Las DLL importadas coinciden con las de Fase 6.

| Prueba | Resultado medido |
|---|---|
| Ventana y pantalla completa | El programa de prueba para Windows entró en 1280 × 720 con F11 y volvió a ventana con Alt+Enter. F11 ordinario y Ctrl+F11 generaron acciones distintas. |
| PNG | Dos laterales independientes, centro con alfa 0 y marca con alfa 128. La lectura real de la imagen presentada conservó el color RGB 24, 96, 168 en el centro y mezcló la marca. F8 permitió volver a los laterales negros. |
| Entrada | Dos mandos SDL virtuales. Select al soltar generó un pulso en la ranura correcta. Select + RB y Select + Start dispararon sus respectivos menús sin ficha. También se comprobó RB solo, la combinación entre mandos distintos y la desconexión con Select pulsado. |
| Arranque de Arcade con la interfaz real | El EXE de KOF XI completó 75 fotogramas en pantalla completa sin audio. La captura presentada n.º 38 a 1280 × 720 contenía ambos laterales del PNG. El runtime informó cero destinos sin traducir en este recorrido. |
| Personajes desbloqueados | El mismo EXE completó 300 cuadros de combate en Versus con una copia del perfil importado y confirmación de los dos equipos de tres. P1 usó Gai, Hayate y Silber. P2 usó Adelheid, Jyazu y Kyo. La vida de Adelheid pasó de 112 a 53. |
| Lectura de opciones | La prueba Windows leyó un CFG con BOM, CRLF, comillas y espacios en la ruta. La prueba adicional del lector comprobó el comportamiento con CFG ausente, PNG ausente y PNG inválido. |

La ejecución del EXE y del programa de mandos usó Wine x64 con un escritorio virtual y Vulkan por software. La prueba de combate corrió sin ventana. También se repitió el combate en la compilación auxiliar de Linux. La frecuencia obtenida en esta máquina virtual carece de valor como medida de rendimiento del PC de juego. Quedan por comprobar el mando XInput físico y el controlador gráfico de un PC con Windows 11.

## Salida de la prueba de mandos y vídeo

```text
fullscreen=1280x720 centro=24,96,168
PASS ventana, fullscreen, alfa 0/128/255, F8, Ctrl+F11 y Alt+Enter
PASS dos mandos SDL, ficha individual, combos, desconexion y RB
```

## Repetición del combate

Desde la carpeta de tu kit de Fase 6 actualizado, abre PowerShell y ejecuta la siguiente prueba. El propio diagnóstico trabaja con una copia de las dos memorias.

```powershell
py -3 .\diagnostico\probar_desbloqueados.py --con-golpes --sin-ventana
```
