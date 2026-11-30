# Comparación offline de animaciones UNI

- A: `rom_samples/personajes/0004_0000.UNI` · anim 4 · 5 registros · 20 ticks
- B: `rom_samples/personajes/0004_0000.UNI` · anim 12 · 5 registros · 12 ticks

Alineación por frame_id; sustituciones emparejadas por orden.
Compara datos almacenados: los ticks son la suma de duraciones, no frame data del movimiento.
No ejecuta scripts ni resuelve herencia de cajas entre animaciones.

Cambios: 5.

## changed: seq 0 / tick 0 / sprite 32 → seq 0 / tick 0 / sprite 32

- `duration`: `4` → `3`

## changed: seq 1 / tick 4 / sprite 33 → seq 1 / tick 3 / sprite 33

- `duration`: `4` → `2`

## changed: seq 2 / tick 8 / sprite 34 → seq 2 / tick 5 / sprite 34

- `duration`: `4` → `2`

## changed: seq 3 / tick 12 / sprite 35 → seq 3 / tick 7 / sprite 35

- `duration`: `4` → `2`

## changed: seq 4 / tick 16 / sprite 36 → seq 4 / tick 9 / sprite 36

- `duration`: `4` → `3`
