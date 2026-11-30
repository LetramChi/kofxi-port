# Victoria y `next_stage` — estado de investigación 2026-09-23

## Evidencia disponible

La ruta desde el slot 6 alcanza visualmente `NEXT STAGE / Aqueduct` antes de la
primera pelea (`/tmp/flycast-final-next-stage-2.png`). Esto es la transición
de entrada al primer combate, no una prueba de victoria posterior.

La primera prueba escribió por error `CP` (`0x8C35AB38 |= 0x400`), que sólo
dibuja Center Point; no fue una prueba CPU-vs-CPU. Con el flag CPU correcto
(`Cpu Select`, `0x8C35AB38 |= 0x80000`) todavía falta repetir la pelea. La
prueba errónea avanzó y terminó, pero
la captura posterior volvió a mostrar una pantalla de `ORDER SELECT` con
`INSERT COIN(S)`. Por tanto, esa captura no demuestra todavía:

- el callback de resultado de ronda;
- la selección del siguiente oponente;
- una segunda transición de stage;
- la solicitud de `0614_next_stage.lz`.

## Correlación estática conocida

`0614_next_stage.lz` está identificado en el corpus ROM como el record G1ROM
614. El loader común y el dispatcher comprimido están documentados en
`docs/research/rom/pk-lz-pal.md`; la captura de una ventana DMA debe ocurrir en
una victoria arcade real y no en el opening demo.

La ruta de entrada ya tiene estos puntos estáticos/runtime confirmados:

```text
Order Select
  → 0x8C0EA3AC / 0x8C0EA44C / 0x8C0EA498
  → 0x8C0EAB7C
  → 0x8C0A5EC8 (ruta normal)
  → bootstrap de pelea
```

La investigación debe añadir breakpoints de resultado y conservar el log de
DMA de la misma sesión antes de concluir que una carga corresponde a
`next_stage.lz`.

## Próxima prueba válida

Repetir la entrada desde el slot 6 con breakpoints en el bootstrap de pelea,
el callback de resultado y el dispatcher de recursos; activar CPU después de
la transición, no antes. Registrar estado `0x8C27CB64`, contador, roster y
stage en cada stop, y conservar el log crudo fuera del repositorio.
