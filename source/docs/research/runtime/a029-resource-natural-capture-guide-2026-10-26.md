# Guion de captura natural para R01 — rutas de recursos A029

## Objetivo

Grabar una pelea local real con dos jugadores para buscar estados naturales que
alcancen las rutas de recursos aún pendientes de `0A2060`. La captura es para
investigación: no hace falta conseguir una ruta concreta ni modificar el estado
del juego. Una ausencia en la grabación no demostraría que una ruta sea
inalcanzable.

## Preparación

- Usar Versus local con dos jugadores. Al inicio, comprobar que ambos pueden
  mover y atacar; más tarde verificaremos en `events.ndjson` que hay input para
  P1 y P2.
- Elegir equipos de tres si es cómodo. Incluir a Oswald en uno de ellos, de
  preferencia como personaje que pueda entrar mediante tag o Quick Shift.
- Jugar sin controles de recursos, vida fijada, estados preparados ni edición de
  memoria. Mantener la configuración normal del juego.
- Si el segundo mando no responde, probar los controles de teclado P2 que están
  configurados localmente: **I/J/K/L** para direcciones, **U/O/N/M** para
  botones y **2** para Start.

## Guion de pelea

No es una secuencia rígida. Jueguen con ritmo normal e intenten cubrir varios
tipos de interacción:

1. **Verificar los dos jugadores.** Cada jugador mueve a su personaje y hace
   algunos ataques al principio de la pelea.
2. **Alternar ataque y defensa.** Intercambien quién ataca y quién defiende.
   Prueben golpes normales y especiales a corta distancia; incluyan intentos que
   conecten, sean bloqueados o fallen.
3. **Probar distintas condiciones del rival.** Cuando salga naturalmente,
   intenten ataques contra el rival en pie y también durante recuperación o
   hitstun. No hace falta coordinar una combinación exacta.
4. **Hacer cambios de equipo.** Prueben tags y Quick Shifts en ambos sentidos,
   incluido alguno después de recibir un golpe si el juego lo permite. Si Oswald
   está de reserva, intenten hacerlo entrar.
5. **Probar recursos cuando se obtengan jugando.** Si hay medidor suficiente,
   intenten un Saving Shift y algunos especiales o supers. No rellenen ni fijen
   el medidor artificialmente.
6. **Terminar la ronda normalmente.** Si llega a time over, sigan el resultado
   que salga; si ocurre un draw o doble KO, déjenlo registrado, pero no hace falta
   provocarlo. El objetivo principal son las acciones, los golpes y los cambios
   durante el combate, no el resultado de la ronda.

Una pelea completa con actividad de ambos jugadores y varios intercambios/tag es
útil aunque no aparezca ninguna condición especial.

## Qué conservar

Guardar juntos, sin renombrar ni editar los originales, todos los archivos de la
sesión:

- `inputs.csv`
- `events.ndjson`
- `launch.json`
- `console-flash.bin` (flash inicial)
- `report.txt`

Si el directorio de grabación contiene también `aw-bios-flash-initial.bin`,
conservarlo. No hace falta ejecutar replay ni probes durante la grabación; con
los artefactos originales se podrá preparar después una repetición instrumentada.

## Qué buscaremos en la captura

Las rutas pendientes dependen de guardas guest concretas, que comprobaremos a
partir de una captura real de la ejecución:

- `0A23FE`: bit `0x08000000` presente en el word de `SP+24` y campo guest
  `+1500` no nulo.
- `0A24C8`: bit `0x08000000` ausente; se cumplen las condiciones de
  `0x01000000` y `0x02000000`; el byte `+1436` tiene el bit `8`; y el campo
  `+1500` es no nulo.
- `0A24EE`: bit `0x08000000` ausente, bit `0x02000000` presente y campo
  `+1500` igual a cero. `0A24F8` es la continuación posterior a `0A377A`.

No necesitas leer ni buscar estas direcciones mientras juegas. Solo sirven para
explicar por qué una captura con llamadas/interacciones útiles puede ayudar y
por qué una pelea que no las produzca no convierte las rutas en inalcanzables.
