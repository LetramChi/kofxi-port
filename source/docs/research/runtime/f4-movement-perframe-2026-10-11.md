# Lote de movimiento: diferencial por frame y por jugador (11 octubre 2026)

Escenario `recomp/scenarios/f4-movement-ash-oswald.toml` (240 frames: caminar en ambos sentidos,
agacharse, levantarse, saltar y aterrizar, con los dos jugadores actuando). La sonda captura la
primera escritura de cada cuerpo con `KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=10`, y el diferencial
`--state-driver` compara, para cada instantánea, el retorno, los accesos ordenados y la RAM
completa salvo la ventana de pila privada.

| cuerpo | rol | entradas | frames cubiertos | actores |
|---|---|---|---|---|
| `0x8C075A2C` | driver de estado del actor | 10/10 PASS | 5958, 5959, 5960, 5961, 5962 | `0x8C19066C` y `0x8C1908DC` (los dos jugadores) |
| `0x8C06E3A8` | update de estado con el commit `0x8C06E538` | 10/10 PASS | 5969, 6009, 6019, 6022, 6023, 6059 | `0x8C19711C` y `0x8C199B6C` (los dos jugadores) |

Cada actor aparece en frames consecutivos (driver) y repartidos en el arranque (commit), así que la
cobertura ya no es una muestra de un solo frame: son los dos jugadores.

**Alcance real, sin exceso**: la ventana muestreada (`window.txt` 1..240 con `COUNT=10`) sólo alcanza
los primeros frames del driver (5958-5962) y las primeras ocurrencias del commit (5969-6059). Las
acciones del escenario son relativas: caminar en 10-50, agacharse en 60-100, **salto en 110-120**
(sólo P1) y caminar de vuelta en 130-160. Por tanto esta evidencia cubre el camino de estado en el
arranque para los dos jugadores, **no** las ramas de salto y aterrizaje: eso exige muestrear la
ventana relativa 100-170, con P2 cubierto por su propia rama, y etiquetar el estado viejo→nuevo por
jugador. Queda anotado como paso pendiente del lote.

Los ciclos también son exactos: el cuerpo acumula las cargas explícitas de la unidad generada y el
harness las compara contra la corrida nativa (`UniSec4Regs.cycles`), así que la equivalencia no es
sólo de retorno, accesos y RAM.

## Cobertura del grafo

`scripts/uni_coverage.py` con semillas `0x8C075A2C`, `0x8C06E3A8`, `0x8C0A4410`, `0x8C075952`,
`0x8C076870`, `0x8C0DC6B4` y tres niveles: 36 funciones alcanzables, 12 sin cuerpo C; diez de ellas
ya están transcritas y verificadas con entradas del mismo escenario (ver `transcode.md`), y dos
(`0x8C0DCAA8`, `0x8C0DCB04`) quedan escritas sin verificar porque este escenario no las ejecuta.

## Límites declarados

- Esto es el diferencial por función sobre entradas reales, no todavía una comparación de
  posiciones por frame con los cuerpos **activos en el runtime**: eso exige los adaptadores de
  override (mismo patrón que el tramo de solicitudes) y la fila de matriz con línea base traducida.
- Los cuerpos transcritos no modelan ciclos ni entrega de IRQ; el adaptador de runtime es quien
  los declara y los paga.

## Ventanas de transicion con las entradas propias del driver

Ademas de las muestras del arranque, el driver `0x8C075A2C` se capturo en sus **propias** entradas
(primer store 0x8C075A2C) dentro de las ventanas de transicion, y pasa 10/10 en cada una:

| ventana relativa | entradas | resultado |
|---|---|---|
| 60-100 (agacharse) | 10 | 10/10 PASS |
| 100-170 (salto y aterrizaje) | 10 | 10/10 PASS |

Nota de contrato: cada cuerpo se verifica con **sus** instantaneas. Pasar el driver contra
instantaneas del commit (o al reves) mezcla dos contratos de argumento; con la herramienta
corrigiendo el prefijo, esa mezcla falla ruidosamente (y eso fue lo que expuso un 9/10 falso).
