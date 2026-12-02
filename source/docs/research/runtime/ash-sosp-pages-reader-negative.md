# Sonda runtime de páginas SOSP en Ash

Fecha: 2026-09-21.

La sonda calcula la dirección de la página desde el `rel_offset` del contenedor
SOSB, comprueba la copia en RAM y arma el watchpoint sobre el encabezado
`SOSP`, no sobre la tabla de offsets `SOSB`.

| Sección | Página | Dirección RAM | Bytes iniciales archivo/RAM | Hits CPU |
|---|---:|---:|---|---:|
| Sec13 | 0 | `0x8CD6CCB0` | `53 4f 53 50 00 01` / igual | 0 |
| Sec15 | 0 | `0x8CDA3BB8` | `53 4f 53 50 00 01` / igual | 0 |

Cada ejecución duró ocho segundos y envió `BTN_NORTH` una vez. El resultado es
un control negativo para la primera página de cada contenedor en ese estado y
esa acción. No descarta otras páginas, DMA/render ni otras acciones.
