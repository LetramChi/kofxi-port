# Estado por host

Cada host de trabajo escribe **solo** en su archivo de esta carpeta. Así Windows, Mac y Linux pueden avanzar a la vez sin pisarse en git. La lista de la semana y el changelog los cambia el coordinador a partir de estos archivos.

| Archivo | Host | Qué lleva |
|---|---|---|
| [`windows.md`](windows.md) | PC con Windows | Lidera P1: build, grabación y replay |
| [`mac.md`](mac.md) | Mac | Respaldo de P1 y trabajo en paralelo |
| [`linux.md`](linux.md) | Esta máquina Linux | Puntos sin build y revisión |

## Reglas

- **Un archivo por host.** No se edita el de otro.
- **Antes de empezar:** `git pull`, leer la lista de la semana y tu archivo.
- **Al cerrar un punto:** actualizar tu archivo (qué se hizo, dónde está el resumen, bloqueos) y hacer `push`. No hace falta esperar a fin de semana.
- **Subconjunto de tareas:** cada archivo tiene una cola con su parte de la lista. Los puntos marcados *paralelo* no dependen de otros; los marcados *secuencial* esperan al anterior.
- **Qué se sube:** texto y resúmenes pequeños. Las sesiones, builds y datos de juego no van a git.
- **Pedido de otro host:** se anota en tu archivo como «pendiente de X», no se edita el suyo.
