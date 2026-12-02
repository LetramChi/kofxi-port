# R03 — selector de extras UNI desde `xflags` (10-nov-2026)

**Corrección:** la primera versión de este informe interpretó `0x80xx` como
“slot 8”. Es falso: el parser extrae `(xflags & 0xF0) >> 4` y `xflags & 0x0F`;
`0x8064` despacha **6 y 4**. El censo real de los 43 sidecars (174.015
registros) no tiene ningún nibble alto/bajo mayor que 7, así que **8–F no son
alcanzables desde ningún UNI original**. El “slot 8 (282 registros de Ash)” era
el bucket por byte alto; esos registros se reparten en pares como `(6,4)`.

## Cadena y selector

Sec4 `A029` → `0x8C082616` → `0x8C0829AC` → parser `0x8C082D78`. `state` es
`object+0x268`. El parser:

1. limpia `state+0x10`;
2. copia 12 B del registro a `state+0x15..0x1F`;
3. escribe el u16 del stream en `0x8C08304E` (`state+0x10`);
4. extrae alto `(xflags & 0xF0)>>4` y bajo `xflags & 0x0F`;
5. gate de modo: si `state+8 & 0x4800 == 0`, alto `r6=1` y bajo `r6=2`; si no,
   ambos `r6=0` (en la práctica manda `state+8 & 0x4000`, porque `0x8000` hace
   que `0x8C0829AC` salte el parser);
6. lee `0x8C12A7E0 + idx*4` (alto y luego bajo);
7. colas independientes: `xflags & 0x4000` → unidades de 4 B por `0x8C082408`;
   `xflags & 0x8000` → `0x8C082528`.

Orden: alto, bajo, cola `0x4000`, cola `0x8000`.

## Censo real

| Nibble | Valores usados (43 UNI, 174.015 registros) |
|---|---|
| alto | `{0,1,2,3,4,5,6,7}` |
| bajo | `{0,1,2,3,4,5,6,7}` |

No hay ningún `8–F`; por tanto el slot 8 y los siguientes solo se alcanzan
forzando el u16. `0x8064` aparece 61 veces en Ash y **siempre** despacha 6/4.
El `0x5750` citado antes es un `tile_ref` de Sec11; el registro real de
`anim40/seq0` está en offset Sec10 `0x1E5E` y su `xflags` en `0x1E70`.

## Runtime

- Natural, backdash de Ash: frame absoluto 6062, `read_pc=0x8C083402`,
  `address=0x8C12A7F8` (slot 6), handler `0x8C083C20`; y
  `0x8C08341E`/`0x8C12A7F0` (slot 4), handler `0x8C083AFC`.
- Forzado `xflags=0x0080` en la copia RAM (`0x8CD35490`):
  `read_pc=0x8C083402`, `address=0x8C12A800`, `value=0x8C083D80`,
  `guest_call 0x8C083D80` desde `0x8C08340A`.
- Forzado A (`0x000A`): `0x8C08341E`, `0x8C12A808`, `0x8C083EA4`.
- Forzado E (`0x000E`): `0x8C08341E`, `0x8C12A818`, `0x8C084C86`; el helper
  `0x8C095110` se ejecutó desde `0x8C084CA6`.

El forzado demuestra despacho/entrada al handler, no semántica: al cambiar solo
el u16, el payload de 12 B conserva su frontera original y el estado diverge
(`anim_ptr=0x8CDC345A`, `frame_word=0`).

## Consumidores

- Destino de todos los handlers: el actor (`0x8C082D78` recibe `r7=actor` y lo
  pasa como `r5`).
- Slot 8 (`+0x40/+0x44`, flag 8): leído por `0x8C08E75E` (cadena A029 →
  `0x8C08D898` → `0x8C08D900`), aplica `trunc(valor * actor[0x90/0x94])` a
  `x/y`; segundo lector `0x8C090758` sin alcance probado.
- A/B: lectores en `0x8C084142`; `+0x58/+0x5A/+0x5C/+0x60` sí tienen lector.
- E/F: sin lector identificado; sus offsets colisionan con words del actor y
  fuerzan un registro de 3 dwords distinto.
- C no-op; D solo tiene contrato FPU dirigido.
- Modo 0 (`state+8 & 0x4800 != 0`): los handlers no escriben destino; E sí
  ejecuta su helper FPU.

## Límites

- Censo estático de sidecars; variantes/jefe/corrupción no representadas.
- 8/A/E son intervenciones `KOFXI_RAM_POKE`; no son juego natural.
- Una semilla, equipo y 160 frames; no cubre 9/B/F ni el resto del roster.
- Un `read_range` positivo prueba despacho, no efecto observable.
- El observer comparte contador de lecturas; las corridas válidas usan un
  probe mínimo para no agotarlo.

## Evidencia

- [Runtime de slots](r03-slot8-runtime-2026-11-10.md) y
  [consumidores](r03-extras-consumers-2026-11-10.md).
- `build/recomp-docker/games/kofxi/gen/kofxi.cpp:603108-603116` (store
  `state+0x10`), `:604031-604057` (nibbles), `:607900-608024` (ruta
  `0x8C084038`).
- `decomp/kofxi/src/uni.c:4457-4569`, `:4707-4903`.
- `docs/research/uni-mapped/*.UNI.mapped.json` (43 sidecars).
