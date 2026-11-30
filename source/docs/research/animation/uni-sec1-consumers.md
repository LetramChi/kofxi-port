# Auditoría de consumidores de Sec1

Cruce reproducible de la ruta estática `Sec1 → Sec3 → Sec2`.

Archivos con rutas seleccionadas: **40**; registros: **173**.
Estados: `{'within_block1': 173}`. Tipos: `{'1': 166, '3': 7}`.

## Campos observados

| Campo Sec1 | Uso que queda demostrado |
|---|---|
| `word[0]` | selector que se cruza con el registro candidato de Sec3[4] |
| `word[2] & 3` | rama estática que conserva tipos 1/3 |
| `word[2] >> 8` | selector usado por la clasificación secundaria |
| `word[5] & 0x3F00` | máscara extraída por la clasificación secundaria |

## Ash

| Registro Sec1 | Tipo | Sec3 | word0 | word2 | word5 | máscara |
|---:|---:|---:|---:|---:|---:|---:|
| 19 | 1 | 0 | `0x0000` | `0x0401` | `0x0404` | `0x0400` |
| 20 | 1 | 0 | `0x0000` | `0x0801` | `0x0404` | `0x0400` |
| 21 | 1 | 1 | `0x0001` | `0x0401` | `0x0808` | `0x0800` |
| 22 | 1 | 1 | `0x0001` | `0x0801` | `0x0808` | `0x0800` |

## Consumidor `0x8C07D114`

La rutina usa stride de 22 bytes y transforma los primeros diez `u16` del registro. El último (`record + 0x14`, `word[10]`) no aparece leído en esta rutina; queda abierto para otros callers.

| Word | Offset | Destino observado | Operación | PC |
|---:|---:|---|---|---|
| 0 | `0x00` | `+0x00/+0x02` | u16; destino elegido por word[2]&3 | `0x8C07D13A/0x8C07D400` |
| 1 | `0x02` | `+0x04` | byte bajo | `0x8C07D176/0x8C07D17C` |
| 2 | `0x04` | `+0x0A,+0x0C,+0x0E,+0x21,+0x22,+0x23,+0x24,+0x25` | campos de bits, selectores y flags | `0x8C07D1DA–0x8C07D276` |
| 3 | `0x06` | `+0x0E,+0x1E` | byte alto y byte bajo combinados | `0x8C07D286–0x8C07D29E` |
| 4 | `0x08` | `+0x06,+0x08` | word&0x3F00; (word&0x003F)<<8 | `0x8C07D2AA–0x8C07D2C8` |
| 5 | `0x0A` | `+0x12,+0x20` | word&0x1FFF; (word>>13)&7 | `0x8C07D2D4–0x8C07D2FC` |
| 6 | `0x0C` | `+0x14,+0x26,+0x27` | byte bajo desplazado, nibble y byte alto | `0x8C07D308–0x8C07D334` |
| 7 | `0x0E` | `+0x16,+0x18` | bytes bajo/alto desplazados | `0x8C07D33E–0x8C07D358` |
| 8 | `0x10` | `+0x1C,+0x29` | word&0x0FFF; (word>>12)&0xF | `0x8C07D36A–0x8C07D38A` |
| 9 | `0x12` | `+0x1F,+0x25` | byte alto, low 5 bits y flags | `0x8C07D394–0x8C07D3E2` |
| 10 | `0x14` | `+0x1F,+0x25,out.u16[7]` | byte alto; low 5 bits y extensión de flag; bit 0x0080 en out.u16[7] | `0x8C07D418–0x8C07D46E` |

## Índice del wrapper

El caller `0x8C07CE38` pasa a `0x8C07D494` el byte de `stack+75`, producido por `0x8C07CD44`. Hay dos formas estáticas: `byte(stack+3)+2` en `0x8C07CD04` (índices 2–3) y `byte(stack+3)` en `0x8C07CD16` (índices 0–1); el guard de `0x8C07CD7A` limita el byte fuente a 0–1. Esto mantiene abiertas las cuatro subtablas 0–3 aunque Ash tenga vacías las 1–3.
La misma ruta lee `player+0xEA` en `0x8C07CE34` para el selector de slot y `player+0xF7` en `0x8C07CE5C`; el segundo valor se convierte en `0x80 >> value` y se prueba contra el byte bajo de cada entrada Sec1[0]. Los offsets y operaciones están confirmados; el nombre funcional de ambos campos sigue abierto.


Ash aporta cuatro filas a esta ruta: los registros Sec1 19–22 apuntan a Sec3[0–1] y todos quedan dentro del primer bloque de Sec2.

## Corpus

La ruta produce `173` filas en `40` archivos. La distribución de Sec3 es `{'0': 80, '1': 80, '2': 6, '4': 2, '5': 2, '6': 2, '7': 1}`.

## Límite

La unión es estática y conserva el alcance del desensamblado; no demuestra que cada fila sea alcanzada durante una pelea ni asigna semántica física a los demás words.

La evidencia de callers estática se conserva separada de una captura runtime. Que un word sea leído y transformado no determina todavía si representa una coordenada, máscara, selector o parámetro de gameplay.

## Corrección del argumento del clasificador — 2026-09-23

`uni_sec1_event_builder` pasa a `uni_descriptor_context_classify` la llamada
`(selector, 0, decoded_record.word[0])`. Por tanto, el tercer argumento que la
sonda histórica llamó `r6_record_index` es en realidad el primer `u16` del
registro Sec1 decodificado. El clasificador calcula la dirección final como:

```text
descriptor_base = table[selector]
subtable = descriptor_base + u16(descriptor_base + 2 * subindex)
record = subtable + u16(subtable)
context_byte = byte[record + 0x50 + decoded_record.word[0]]
```

Esto corrige únicamente la etiqueta y la fórmula de lectura; no asigna aún un
significado de gameplay a `word[0]` ni al byte de contexto.
