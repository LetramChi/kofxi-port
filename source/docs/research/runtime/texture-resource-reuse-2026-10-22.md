# Reutilización de recursos de texturas — 22-oct-2026

## Cambio

El parche `0041` conserva imagen, memoria Vulkan, vista, descriptor y staging
cuando una textura ya decodificada cambia. La próxima consulta decodifica de
nuevo y actualiza la imagen existente. Las dimensiones pertenecen a la clave
de esa entrada. Las transiciones ordenan lectura de fragmentos y escritura de
transferencia; la llamada anterior del renderer ya terminó su fence.

Se aplica a escrituras guest, invalidación explícita y cambios de paleta de
texturas indexadas. Las entradas fallidas mantienen la retirada anterior. Una
entrada dirty que ya no se solicita se puede liberar al alcanzar el límite
del pool; no se libera una entrada limpia usada por el comando actual.

El parche `0042` actualiza también el sampler del descriptor cuando cambia
durante un refresco. Los bits de sampler no forman parte de la clave de imagen.
Conservar el sampler anterior cambiaba el comportamiento respecto a destruir y
recrear la textura. No se cambió el filtrado pedido por el juego.

## Fallo encontrado y corregido

El primer candidato sin `0042` produjo **466 renders con huella distinta**, el
primero en el render 335. No se aceptó. La prueba sintética inicial conservaba
colores uniformes y no detectaba un cambio de sampler. Se añadió una textura
con franjas, cambio point → bilinear durante invalidación y comparación directa
de todos sus píxeles contra una reconstrucción desde cero.

## Evidencia gráfica y guest

El candidato corregido conserva las huellas de **3360/3360 renders** respecto
al ejecutable anterior a la reutilización. También coinciden los 23 campos
registrados en los 3651 frames guest. Los renders offscreen no son el mismo
conjunto que todos los frames presentados: algunos proceden del framebuffer
VRAM. Este control no afirma equivalencia global de PVR con hardware original.

`0040` añade captura opcional con `DREAM_RENDER_DIGEST=RUTA`. El runner la
gestiona con `--render-digests`, verifica cantidad contra el contador del
renderer y guarda SHA-256 en `session.json`. Cada línea guarda
índice de render, dimensiones y FNV-1a aplicado a palabras RGBA u32. El script
`scripts/compare_render_digests.py` verifica secuencia, dimensiones, cantidad
esperada e identidad de los archivos. Son huellas de regresión, no volcados
completos ni una garantía matemática contra colisiones.

`0043` copia el readback a RAM host normal antes del hash: el acceso dependiente
por píxel a la memoria mapeada añadía mucho costo. Las huellas permanecen
idénticas. La captura está desactivada por defecto y sus tiempos no se usan
como medición normal de velocidad.

Las cuatro comparaciones completas de replay conservan los 23 campos en los
3651 frames. Las 64 comparaciones binarias de snapshots RAM/CPU, WAV y flash
final coinciden. Los snapshots completos siguen limitados a siete anclas
tempranas: no equivalen a comparar toda la RAM durante combate.

## Pruebas de recursos y sincronización

La prueba gráfica cubre reescritura, límites de bytes, invalidación explícita,
paleta, cambio de sampler y 2060 claves nuevas. Pasa con la capa
`VK_LAYER_KHRONOS_validation` forzada desde el SDK local, sin mensajes en stderr.
Se declaró la dependencia de instancia `VK_KHR_surface` en el test, porque el
contexto actual solicita swapchain incluso al crear un destino sin ventana.

En los primeros siete renders: digest `be62796e0ef34b25`, 3 asignaciones de
imagen incluyendo fallback y 2 subidas reutilizadas. El conjunto extendido
termina con 2066 asignaciones acumuladas, 5 subidas reutilizadas y cero fallos.
No cubre todos los formatos, controladores ni fallos de asignación posibles.

La opción del runner pasó un replay acotado a 120 frames guest: 48 renders
capturados de 48 esperados, con estado `complete`. Para separar esperas de
presentación en experimentos posteriores, el runner expone además la opción
ya existente del ejecutable `--present-mode vsync|mailbox|immediate`. El modo
por defecto sigue siendo vsync; una medición de capacidad debe declarar tanto
este modo como `--unthrottled`.

## Velocidad observada y trabajo restante

Tres ejecuciones seriales sin huellas gráficas, para 60,914 s guest:

| Orden | Ejecutable | Tiempo host |
|---|---|---:|
| 1 | Reutilización corregida | 145,57 s |
| 2 | Referencia anterior a reutilización | 245,74 s |
| 3 | Reutilización corregida | 149,40 s |

En ese bloque el candidato tarda menos que el control intermedio. Sin embargo,
los controles previos del mismo corpus con ventana tardaban 142–147 s. No se
atribuye una mejora estable de ese tamaño a este parche ni se afirma fullspeed.
El candidato continúa cerca de 0,41×; la variación del escritorio/driver exige
seguir controlando condiciones y repetir mediciones.

El candidato registra 48480 asignaciones de imagen y 34887 subidas reutilizadas
para 83366 decodificaciones. Se evita reconstruir parte de los recursos, pero
persisten muchas claves nuevas. En la repetición, preparar cuesta 15,65 ms y
presentar 6,34 ms por llamada, además del trabajo guest. El contador antiguo
`refreshes` ahora cuenta marcas dirty, incluidas repetidas sobre entradas aún
sin solicitar: no se compara directamente con las retiradas del control.

Siguientes experimentos: reciclar recursos dirty entre claves con dimensiones
compatibles y presupuesto de memoria explícito; separar presentación vsync de
capacidad de ejecución. Ambos necesitan conservar la comparación gráfica y el
estado guest antes de aceptación. La CPU/MMU/FPU/IRQ y EQ-01 siguen abiertos.

Evidencia: [identidades, tiempos, fallo inicial y comparaciones](texture-resource-reuse-2026-10-22.json).
