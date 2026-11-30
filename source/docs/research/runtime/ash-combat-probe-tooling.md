# Instrumentación para daño, stun y cancelamientos de Ash

Fecha: 2026-09-21

Se añadió `scripts/capture_combat_probe.py` para capturar una corrida
controlada de combate a razón de un registro por VBlank. Cada registro incluye
los dos jugadores activos, `actionID`, `prevActionID`, `frame_id`, cursores
`+0x3F8/+0x3FC`, `hitboxesActive`, posición, ventana cruda de hitboxes y una
ventana cruda de estado aún sin nombre.

La captura también lee el `playerExtra` del personaje activo. El layout usado
está documentado en `player-memory-map.md`: `+0x004` es vida, `+0x006` vida
visible, `+0x008` contador de stun y `+0x00A` contador de guardia. El script
los registra como contadores observados; no los convierte en daño o stun de
movimiento sin una comparación controlada.

La herramienta `scripts/capture_damage_trial.py` acepta `--distance` para
controlar la posición inicial de Ash (`opponent_x - distance`). El valor por
defecto sigue siendo 48, compatible con las capturas históricas; las pruebas
exploratorias con distancia 16 no produjeron contacto y quedan sólo como
controles geométricos.

`scripts/analyze_combat_probe.py` genera tres evidencias: deltas de vida,
stun y guardia; ventanas donde el slot de ataque está activo; y transiciones
rápidas de `actionID`. Una transición rápida es solo candidata a cancelamiento.
Un delta de vida solo puede promoverse a daño confirmado cuando el mismo
actionID se repite en tres condiciones: whiff, hit y block. Para hitstun y
blockstun se necesita además comprobar la duración del estado del defensor.

## Protocolo de captura

Para cada movimiento, guardar tres archivos etiquetados, manteniendo la misma
posición y recursos:

1. `ash-<move>-whiff`: el defensor queda fuera de alcance.
2. `ash-<move>-hit`: el ataque conecta.
3. `ash-<move>-block`: el defensor mantiene guardia.

Usar al menos 20 muestras antes y después del contacto. El punto de contacto
se obtiene comparando el delta de recursos con la ventana de ataque y el
`frame_id`; `hitboxesActive` por sí solo no demuestra que hubo impacto.

Ejemplo:

```text
python scripts/capture_combat_probe.py --frames 240 --label ash-5a-hit
python scripts/analyze_combat_probe.py memorysnapshots/sessions/combat_ash-5a-hit_<timestamp>/capture.ndjson --json result.json --report result.md
```

## Hallazgo actual

Las capturas de golpe contra Oswald, Benimaru y Gato ya enlazan `actionID 91`
con deltas de vida reproducibles. La primera corrida con `--block` queda como
control negativo: P2 recibió `HAT:RIGHT`, entró en `actionID 2` y se alejó, por
lo que no hubo contacto ni cambio de vida/guardia. No se promueve como
`block_damage` ni `blockstun`; hace falta una secuencia que mantenga al
defensor dentro del alcance mientras entra al modo guardado.
