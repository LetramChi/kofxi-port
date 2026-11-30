# Tablas runtime de daño de Ash — 2026-09-21

La sonda `scripts/probe_damage_tables.py` cargó `kofxi_2.state` y leyó la ruta
de parámetros que usa el consumidor estático `0x8C0A784E`. El estado contiene
Ash (`0x00`), Oswald (`0x01`), Shen Woo (`0x02`) y Terry (`0x06`). Los objetos
activos conservaron:

| lado | `object+0xDC` | `object+0xEA` |
|---|---:|---:|
| P1 Ash | `0x0100` | `0x00` |
| P2 Oswald | `0x0105` | `0x01` |

La captura guarda el bloque literal usado por el mapper (`0x8C11151C`), el
registro de descriptores, el mapa de estado del receptor, el clasificador y los
directorios seleccionados. La fórmula confirmada por Ghidra es:

```text
table = 0x8C35B21C + 0x98 * classifier[charID]
record = table + u16(table + record_index * 2)
```

En este estado, el clasificador reconoce `0x00 → clase 2`, `0x01 → clase 3`,
`0x02 → clase 4` y `0x06 → clase 5`; los demás IDs del catálogo quedan en
`0xFF` y no se interpretan. Los registros de Ash y Oswald se conservan con
sus 18 bytes y los campos 0–15 reordenados según `0x8C0BCFEE`.

Se conservaron además dos estados independientes: el slot 3 resolvió
`0x00/0x01/0x05/0x18/0x19/0x1A` y el slot 4 resolvió
`0x0D/0x0E/0x0F`. Esto amplía la evidencia del clasificador, aunque todavía
no equivale a una medición de daño: los archivos registran parámetros, no un
golpe controlado asociado a una acción de Ash.

Esto refuerza el patrón observado `7 → 6` y `10 → 9`: la salida no sale de un
valor fijo del `.UNI`, sino de la cadena `acción → colisión → bucket → tabla
dependiente del receptor`. Tres capturas nuevas del mismo `actionID 91`
confirmaron `Oswald (0x01)=6`, `Benimaru (0x05)=4` y `Gato (0x0D)=5`; la
medición histórica de `actionID 184` sigue siendo `Oswald=9`. El valor de la
wiki funciona como referencia/base del ataque, mientras que el daño aplicado
es una salida dependiente del receptor. La matriz completa por personaje aún
requiere capturas adicionales.
