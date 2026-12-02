# Sec1 → intérprete: captura integrada del slot 2 (2026-09-23)

## Configuración

- Flycast: `/home/tortita/flycast-debugger/flycast-gdb`
- ROM: `kofxi.zip`
- Estado: slot 2 (`kofxi_2.state`)
- Sonda: `scripts/probe_sec3_context_entries.py --watch-interpreter`
- GDB: puerto `3291`
- Breakpoint observado: `0x8C0BA950` (`uni_script_interpret_entry`)
- Breakpoints de control: `0x8C0B6388`, `0x8C0B6440` y `0x8C0BCA26`

## Resultado

La ejecución arrancó y terminó limpiamente con una sola instancia de Flycast.
La sonda registró 43 eventos de contexto:

| Breakpoint | Eventos |
|---|---:|
| `0x8C0B6388` — classify | 6 |
| `0x8C0B6440` — resolve | 16 |
| `0x8C0BCA26` — getter Sec3 | 21 |
| `0x8C0BA950` — intérprete Sec1 | 0 |

Los contextos cambiaron entre P1/P2, subíndices `0`, `1`, `2` y acciones de
menú, movimiento y botones. Por lo tanto, la instrumentación sí estuvo viva y
la secuencia sí ejecutó la ruta de descriptores/Sec3; simplemente no produjo
una entrada observable del intérprete dentro de las ventanas de 0,5 s.

## Interpretación

Esto es un control negativo acotado, no una refutación de la ruta Sec1→script.
Las hipótesis que siguen abiertas son:

1. el slot 2 no estaba detenido en una pelea suficientemente activa para
   consumir la agenda Sec1;
2. el intérprete se ejecuta en otra rama de transición, intro, victoria o
   actualización sostenida;
3. `0x8C0BA950` recibe trabajo desde una cola que no se alcanza con pulsos
   aislados y requiere varios frames continuos de combate.

La sonda integrada conserva ahora `r4..r7` como `interpreter_args` cuando haya
un hit. El siguiente experimento debe usar un estado detenido durante la pelea
o una secuencia larga de frames, con acciones controladas y sin lanzar una
segunda instancia de Flycast.

## Artefactos reproducibles

- JSON bruto: `/tmp/sec1_interpreter_slot2.json` durante la corrida; no se
  versiona como artefacto permanente.
- Sonda: `scripts/probe_sec3_context_entries.py --watch-interpreter`
- Test: `scripts/test_probe_sec3_context_entries.py`
