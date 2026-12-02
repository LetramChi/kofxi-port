# Lote de equipos: el cambio (tag) y el orden del equipo (11 octubre 2026)

## Diseno

Escenarios `recomp/scenarios/f4-teams-tag-order-{abc,acb}.toml`: el jugador 1 pulsa el cambio
(`x+y`) en el frame 20 y despues pulsa `a` en el 100 y `b` en el 160. El personaje que ejecuta esas
dos pulsaciones es **quien controla** tras el cambio, asi que la prueba no depende del selector
`players[]` (que se queda obsoleto tras un cambio de equipo: ver `f4-input-priority-2026-10-11.md`).
El jugador 2 no actua.

## Resultado

| orden del equipo 1 | tercer miembro | ejecuta las pulsaciones tras el tag (`char_id`) | accion |
|---|---|---|---|
| `ABC` (Ash, Oswald, Shen-woo) | Shen-woo (`char_id 2`) | **2** | 89 y 95 |
| `ACB` (Ash, Shen-woo, Oswald) | Oswald (`char_id 1`) | **1** | 89 y 95 |

El cambio (`x+y`, accion 66) mete al **tercer miembro del equipo** en los dos ordenes: con `ABC` el
tercero es Shen-woo y con `ACB` es Oswald, y en cada caso el que responde es ese tercero. No es "el
segundo de la formacion" ni "un personaje fijo".

## Observaciones

- **Antes del cambio** el estado del jugador 1 pasa por la accion 66 (una accion larga, >=32 frames)
  y el objeto de la tabla viva muestra entradas nuevas (indice 48) durante la transicion.
- Un tercer orden, `CAB` (con Shen-woo primero), **no arranca** en el conductor de versus: el boot
  expira antes de que la pelea este lista, con `leader = 1` y con `leader = 3`. Queda como observacion
  del conductor, no perseguida aqui.
- La ruta del tag tiene **divergencia temporal** con los modulos C activados (conducta igual, reloj
  distinto): ver `f4-timing-tag-route-2026-10-11.md`.

## Estado en la matriz

Dos celdas nuevas, `f4-teams-tag-order-abc` y `f4-teams-tag-order-acb`, ambas `pass | aceptado=True`
(la matriz queda en 15 filas, 15 aceptadas). Las dos arrastran la divergencia temporal de la ruta
(55 y 86 frames con diferencia de ciclos), que queda declarada en la fila y registrada en
`f4-timing-tag-route-2026-10-11.md`.

## Limites

- Dos ordenes medidos, un equipo, un guion de pulsaciones. No cubre cambios por KO, por fin de ronda
  ni la interaccion con el lider mas alla de lo declarado en el escenario.
