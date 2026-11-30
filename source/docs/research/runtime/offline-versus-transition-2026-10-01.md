# Corrección de las transiciones del launcher offline versus

## Problema observado

La corrida del usuario llegó al menú de orden, pero terminó con código 2 y
`selected team/order/leader differs from requested scenario`. El registro
mostraba pulsaciones repetidas del tercer botón hasta que el temporizador
completó la selección. La salida fue una detención de la comprobación nativa;
no se observó un crash del runtime en esa evidencia.

Esperar 90 frames por transición permitió separar las elecciones, pero por sí
solo reprodujo el fallo. En `artifacts/versus/20261001-fix-followup/` los
valores finales fueron:

| Slot original | Orden observado | Flag de líder | Esperado |
|---|---|---|---|
| 0 | 0 | ausente | primero y líder |
| 1 | 2 | ausente | segundo |
| 2 | 1 | ausente | tercero |

Eso acotó una segunda causa: la correspondencia de botones del adaptador con
los botones lógicos del juego.

## Cambios

1. Al aparecer la tarea de orden o cambiar su contador, se sueltan los botones
   y se esperan 90 frames estables. La tarea existe durante las animaciones;
   su mera presencia no indica que la transición haya terminado.
2. Para elegir los slots A/B/C se usan los botones del adaptador `a/x/b`.
   Para marcar líder se mantiene `c`, que corresponde a E del juego.
   La correspondencia histórica A/B/C/D/E es `a/x/b/y/c`; los nombres actuales son `lp/hp/blowback/lk/hk` ([spec](../../specs/botones.md)).
   Se mantiene el transporte de botones existente; se corrigen las elecciones
   del launcher y la explicación de los controles.
3. Los valores de la selección final se conservan antes de que el guest quite
   la tarea o reorganice los miembros para el combate. La comprobación espera
   la transición y usa esa observación conservada.
4. `order_transition`, `order_state`, `order_mismatch` y `failure.ram`
   permiten distinguir una transición, una selección equivocada y un fallo
   del runtime.
5. El comienzo del escenario requiere ahora 180 frames consecutivos con ambos
   actores neutrales. Con la condición anterior de ocho frames, una captura
   mostraba todavía `ready?` y se perdía un ataque programado al frame 30.
   El margen nuevo se comprobó con acciones que sí produjeron cambios de estado.

El código original `0x8C06CE54..06CE96` copia el avance de las tareas visuales
al contador de entrada. `0x8C06D068` despacha estados visuales 0/1, 16/17,
32/33 y 48/49/50. Por eso un contador no sustituye la espera entre animaciones.
Las máscaras lógicas de botones están en la normalización
`0x8C07AFEA..07B04C`; el registro de líder usa `0x1000` en
`0x8C06D966..06D96E` y almacena `0x80` en el miembro seleccionado.

## Corridas y evidencia

Los artefactos se generaron inicialmente en `/tmp` y se conservaron bajo
`artifacts/versus/`. `scenario.json` mantiene el comando y hash originales.

| Evidencia | Configuración | Resultado |
|---|---|---|
| `20261001-fix-followup` | ABC/ABC, líder 1/1; solo espera añadida | Reprodujo la discrepancia; detención en frame 5390 |
| `20261001-fix-button-map` | ABC/ABC, líder 1/1; botones corregidos | `ready` 5797, `complete` 5857, 60 frames, código 0 |
| `20261001-fix-order-variants` | BCA/CAB, líderes originales 2/3 | `ready` 5920, `complete` 6520, 600 frames, código 0; captura efectiva +60 |
| `20261001-fix-combat-start` | ABC/ABC, líder 1/1; margen de 180 frames | `ready` 5969, `complete` 6569, 600 frames, código 0 |

La variante BCA/CAB se ejecutó antes del cambio del margen de comienzo a
180 frames. Verifica la corrección de selección y líder; la última corrida
verifica el margen nuevo y los efectos de las acciones.

Última corrida:

```sh
python3 scripts/run_recomp_versus.py --headless \
  --scenario recomp/scenarios/ash-vs-kim.toml \
  --out /tmp/kofxi-versus-combat-start
```

- Ash, ID 0, y Kim, ID 7, iniciaron como puntos activos, líderes 0 y salud 112.
- P1 recibió `a` en frames relativos 30..37: se observó `actionID 89` desde +33.
- P2 recibió `left` en +120..139: se observó `actionID 1` desde +123 y cambio
  de posición hasta x=811.
- La captura solicitada en +60 se tomó en +60 (frame guest 6029).
- El renderer offline dibujó 123 polígonos, 564 vértices y 27 texturas,
  sin fallos de decodificación. `combat.png` muestra el combate con reloj 98,
  sin el anuncio de inicio.

![Combate capturado](../../../artifacts/versus/20261001-fix-combat-start/combat.png)

## Límites

Estas corridas fueron headless; no verifican los controles manuales de ventana,
todas las combinaciones de personajes ni un segundo gamepad. La espera de
180 frames sigue siendo un margen conservador: no identifica todavía el flag
exacto que desbloquea input después del anuncio del round. Se conserva esa
limitación en la guía del launcher. No se añadieron pruebas unitarias.
