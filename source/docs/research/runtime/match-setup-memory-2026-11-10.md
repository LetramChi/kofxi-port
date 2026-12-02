# Dónde vive la configuración de un combate en RAM (10-nov-2026)

**Alcance:** qué hay cerca de la variable de etapa y dónde están equipos, paletas, orden y líder. Medido con el recomp
headless (`KOFXI_RAM_TRACE`, `--dump`), sin aceptación de gameplay. Complementa
[`debug-flags-search-2026-11-10.md`](debug-flags-search-2026-11-10.md) y el
[plan de rematch](../../plans/plan-rematch-rapido.md).

## Resumen

La hipótesis «los equipos y paletas están cerca de la etapa» **no se cumple en RAM**: son dos bloques distintos.

| Bloque | Dirección | Contenido |
|---|---|---|
| **Etapa** | `0x8C2179A0..0x8C217C20` | etapa activa, tablas y parámetros de cámara/escenario |
| **Estado del combate** | `0x8C27CA00..0x8C27D400` | escena, reloj, judgement, resultado, contador de etapas, equipos de P1 y P2 |

La etapa decide lo que se carga (fondo, datos, música) y el bloque de combate decide quién pelea y con qué paleta. Por eso al
cambiar la etapa cambia el *loading* y la pelea, pero los personajes no están junto a ella: es el flujo (`0x8C0857F4`,
`0x8C0950CC`) el que los enlaza.

## Región de la etapa (`0x8C2179A0` y vecinos)

Estado a los 6000 frames de un versus con la etapa 6 (`06_SPAIN`); los cambios se anotan con su frame.

| Dirección | Valor / forma | Cuándo | Lectura |
|---|---|---|---|
| `0x8C2179A0` | byte `6` | frame 4995 (justo antes de la pelea) | **etapa activa** (0..8); la escribe `0x8C0857F4` |
| `0x8C2179A1` | byte | | elección de la pantalla `STAGE SELECT` (flag `Stage Select`) |
| `0x8C2179A4..0x8C2179B5` | `0x2C0`, `0x160`, `0x1D0`, `0x600`... | frame 5057 (carga de etapa) | tamaños de la etapa (704, 352, 464, 1536): **parece** límites de cámara/escenario |
| `0x8C2179B8..0x8C2179C3` | punteros `0x8CF4xxxx` | frame 5016 | buffers de la etapa |
| `0x8C2179D8..0x8C2179E0` | `01` x 9 | frame 664 (arranque) | **[HIPÓTESIS]** una marca por etapa |
| **`0x8C2179E1..0x8C2179E8`** | **`04 03 05 02 06 00 07 08`** | frame 664 (constante) | **orden de etapas del arcade**: 04_SOUTH, 03_RUSSIAN, 05_ITALY, 02_AMERICA, 06_SPAIN, 00_CAMBODIA, 07_BOSS1, 08_BOSS2 (índice = `0x8C27CA9D`) |
| `0x8C2179EC..0x8C217A33` | punteros `0x8C..` | frames 5042 y 5046 | recursos de la etapa |
| `0x8C217B8E..0x8C217C20` | **floats** (`1.0`, `0.975`, `0.12`...) en filas de 24 bytes (`0x8C217B9C`, paso `0x18`) | frame 5057 | **parámetros de la etapa** (probablemente cámara/zoom/escala): cargados con la etapa |

Todo lo de esta región cambia en bloque en el frame **5057**, el mismo en que carga la etapa. Los ids de los personajes `(0,1,2)`
y `(7,6,9)` **no aparecen** en los 4 KB de `0x8C217000..0x8C218000`.

## Estado del combate: equipos, paleta, orden y líder

Cabecera (`0x8C27CA00..0x8C27CB54`): escena `0x8C27CB64` (u16), reloj real `0x8C27CB78`, banderas humanas `0x8C27CB5D` (`& 3`),
leader/stage `0x8C27CBA5` (`team+0x51`), contador de etapa del arcade `0x8C27CA9D`, resultado `0x8C27CA8A/9C`.

Equipo de P1 en `0x8C27CB54` y de P2 en `0x8C27CD4C` (`+0x1F8`). Dentro de cada equipo, **registro de miembro** de 32 bytes en
`team + 0x14C + slot*0x20` (`0x8C27CCA0`, `0x8C27CCC0`, `0x8C27CCE0` para P1):

| Offset | Valor medido | Campo |
|---|---|---|
| `+0x02`, `+0x03` | `0` con `lp`, **`3` con `hk`** | **paleta** (copia 1) |
| `+0x04` | id del personaje | personaje (el byte de siempre, `team+0x150`) |
| `+0x05`, `+0x06` | `0` con `lp`, **`3` con `hk`** | **paleta** (copia 2) |
| `+0x07` | `0xFF` | sin determinar |
| `+0x08..` | `0x3F/0x70` en el activo | vida y barras |
| `+0x10` | índice de orden; bit `0x80` = líder | orden y líder (`team+0x15C + slot*0x20`) |

La paleta se midió comparando dos corridas idénticas que solo difieren en el botón de selección (`lp` frente a `hk`): los 12 bytes
que cambian en el equipo son esas paletas (el resto son contadores de tiempo). `lp` es la paleta 0 y `hk` la 3; **los valores 1 y 2
(`lk`, `hp`) no se midieron**. Las diferencias de la cabecera (`0x8C27CA7C`) son un contador de tiempo.

## Qué implica

- **Rematch:** el equipo completo con su paleta y su orden está en el registro de miembro, que persiste hasta el borrado de equipos
  (frame 14632 en el set medido). Guardar esos `3 x 32` bytes por equipo (y `team+0x51`) permitiría reconstruir un equipo idéntico.
- **Etapa:** para repetir la misma etapa basta `0x8C2179A0`; el host ya la fuerza con `STAGE`.
- **Cheat de paleta:** los dos campos por miembro serían un cheat directo (elegir color de cada personaje); no está implementado.
- **Límites:** una sola pareja de botones comparada; sin comprobar visualmente que el color sea el esperado.
