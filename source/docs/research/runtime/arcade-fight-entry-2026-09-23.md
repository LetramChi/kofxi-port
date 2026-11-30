# Entrada a pelea arcade desde `kofxi_6.state` — 2026-09-23

## Corrida visual controlada

Se mantuvo una sola instancia de `flycast-gdb`, cargando el slot 6. Después
de que terminó la carga del savestate se usó una ficha y se siguió esta ruta:

```text
INSERT COIN(S) / CREDITS 1
  → START
  → HOW TO PLAY
  → START
  → Player Select
  → confirmaciones de equipo
  → Order Select
  → confirmación del orden
  → NEXT STAGE / Aqueduct
  → pelea
```

Capturas sólo de la ventana de Flycast:

| etapa | captura |
|---|---|
| Player Select | `/tmp/flycast-final-select-ready.png` |
| selección de segundo personaje | `/tmp/flycast-final-second-select.png` |
| Order Select (`Select 1st Character`) | `/tmp/flycast-final-after-third.png` |
| transición `NEXT STAGE / Aqueduct` | `/tmp/flycast-final-next-stage-2.png` |
| pelea Aqueduct, `ready?` | `/tmp/flycast-fixed-load-60.png` |
| pelea en curso después de CPU | `/tmp/flycast-fixed2-after-cp.png` |

La pantalla de Order Select es evidencia visual directa de que la rama normal
no necesita mostrar Leader Select. La rama `0x8C0698A8` sigue reservada para el
caso `scene_submode != 0`, identificado estáticamente por `LeaderDirector` y
`LEADER_SEL_DEBUG`.

## Corrección: `CP` no es CPU-vs-CPU

En la primera repetición se escribió por error:

```text
0x8C35AB38 |= 0x00000400  /* CP */
```

`CP` es la opción debug **Center Point**: dibuja cruces magenta sobre el
escenario. No prueba control CPU. Por ello `/tmp/flycast-fixed2-after-cp.png`
queda como evidencia de combate arcade con el marcador activo, no como
CPU-vs-CPU.

El flag correcto para la siguiente corrida es `Cpu Select`,
`0x8C35AB38 |= 0x00080000`. El probe ya fue corregido para usar ese bit y
para interrumpir explícitamente antes de leer/escribir RAM y reanudar después.

### Prueba del bit correcto durante la pelea

En una repetición limpia desde la ficha, la ruta llegó a `Order Select`,
`NEXT STAGE / Aqueduct` y la pelea `Ash vs. Kensou`. Durante la pelea se
ejecutó la orden `CPU`; el probe confirmó:

```text
address: 0x8C35AB38
before:  0x00000000
after:   0x00080000
option:  Cpu Select
```

La ventana quedó visualmente congelada inmediatamente después de la escritura,
aunque el proceso de Flycast continuó consumiendo CPU. Esto valida la escritura
del flag, pero no todavía el comportamiento CPU-vs-CPU ni la transición a
victoria. El siguiente intento debe activar `Cpu Select` antes de entrar al
estado de combate y comprobar que el emulador continúa ejecutando frames.

## Límite actual

La pelea terminó naturalmente, pero la ventana volvió a una pantalla
`ORDER SELECT` de attract en la observación posterior. Eso no se promueve aún
como victoria arcade seguida de `next_stage`: falta capturar el callback de
resultado, el roster/stage posterior y la solicitud DMA de `0614_next_stage.lz`.
La ruta visual hasta la primera pelea sí queda reproducible desde el warning;
la clasificación de la rama posterior a la victoria permanece abierta.
