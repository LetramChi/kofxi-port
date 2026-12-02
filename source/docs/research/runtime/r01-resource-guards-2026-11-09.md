# R01 — guardas de los cuatro callsites resource-table (09-nov-2026)

**Alcance:** análisis estático de las condiciones que separan los dos sitios
observados (`0A2424/0A242E`) de los cuatro pendientes
(`0A23FE/0A24C8/0A24EE/0A24F8`) en `0A2060`. No hay captura nueva ni
aceptación runtime; sirve para dirigir el corpus.

## Cadena de guardas

En el código emitido de `0A2060`:

```text
0A2398: SP+132 == 0            -> retorno (0A2552)
0A23A4: SP+24 & 0x08000000 == 0 -> 0A2464
0A23AC: SP+144 &= 0xF7FFFFFF    (limpia el bit ya usado)
0A23D6: u32[SP+132+1500] == 0  -> 0A2408 -> 0A2424 -> 0A242E
                                  != 0  -> 0A23DE -> 0A23FE -> 0A2434
```

`SP+24` se copia de `SP+144` en `0A231C`. `SP+144` empieza siendo el
descriptor de entrada `r4` (`0A206C`) y se transforma con máscaras/ORs
(`0A21DC`, `0A21E2`, `0A21EE`).

## Consecuencia

- `0A2424` y `0A242E` son la rama **con** `0x08000000` y
  `u32[SP+132+1500] == 0`. Es la rama observada en el replay A029.
- `0A23FE` es la misma guarda con `u32[SP+132+1500] != 0`. No observada.
- `0A2464` es la rama sin `0x08000000`; desde ahí salen
  `0A24C8/0A24EE/0A24F8`, con su propia condición `0x02000000`.
  No observadas.

La captura de frame 1040 tenía `SP+24 = 0x10000605`, sin `0x08000000`, así que
tomó `0A2464`. Eso explica ese estado, no los demás.

## Corpus CPU: negativo acotado

Se ejecutaron 7 escenas CPU-vs-CPU de 480 frames con seis personajes cada una,
calls-only sobre `0A23FE`, `0A24C8`, `0A24EE`, `0A24F8` y los controles
`0A2424/0A242E/0A2060`. Cinco completaron; dos fallaron con «requested
character has no available selection path» (los tríos con Silber/Magaki).

Las cinco completadas solo registran llamadas a `0A2060` (100, 96, 425, 111 y
108) y **ninguna** a `0A2424`, `0A242E` ni a los cuatro sitios pendientes. El
corpus CPU no reproduce la ruta resource-table; los escenarios A029
saving-shift siguen siendo el corpus válido. Es un control negativo de estas
escenas, no inalcanzabilidad.

## Saving-shift: guarda confirmada

El escenario `a029-resource-oswald-saving-shift-2000` reprodujo las dos
fronteras conocidas: **9** llamadas `0A2424→0A377A` y **9**
`0A242E→0C6338`; ninguna desde los cuatro sitios pendientes.

Se capturó el retorno `0A2424→0A377A` (frame 8453). Con el `post_sp` del
snapshot (`0x8C00EDF8`) y el marco de `0A2060` en `0x8C00EE00`:

| Campo | Valor |
|---|---:|
| `SP+24` | `0x08000109` (bit `0x08000000` presente) |
| `SP+132` | `0x8C19711C` (actor) |
| `u32[SP+132+1500]` | **0** |
| `u8[SP+132+1436]` | `2` (sin bit 8) |

Por tanto el saving-shift pasa la guarda `0x08000000` y toma
`0A2424/0A242E` porque `SP+1500 == 0`. Para `0A23FE` hace falta el mismo
estado con `SP+1500 != 0`. Los tres sitios `0A24C8/0A24EE/0A24F8` están en la
rama `0A2464` (guarda sin `0x08000000`) y dependen de `0x02000000`.

El snapshot de **entrada** a `0A2424` no servía para leer estos locales porque
la llamada empuja argumentos y desplaza `SP`; el de **retorno** restaura el
marco del caller y es el ancla correcta.

## Hit vs block: diferencia medida

El saving-shift de **hit** funciona y pasa por la ruta resource-table:

```text
2412  action 305 (hitstun), health 104
2420  AC (game A+C, adaptador a+b)
2422  action 74
2423  action 72
      y 9 llamadas 0A2424→0A377A + 9 0A242E→0C6338
```

El de **block** (P1 guarda con left, P2 golpea, AC en 2420):

```text
2411  action 49 (blockstun), health 112, guard 100
2420  AC -> action 49 sigue; no hay 74/72
      ninguna llamada 0A2424/0A242E
```

Los guard cancels a 2420 (`left+a+x`, `right+a+x`, `c`) tampoco cambian la
acción: `action 49` persiste aunque el `held` refleje la pulsación. La ventana
parece anterior, o el blockstun 49 no acepta el cancel en ese frame. Es una
diferencia real entre hit y block: el hit entra al dispatcher de recursos; el
block medido hasta ahora no.

Con tag meter forzado a 224, el block **sí** dispara el saving shift si el AC
se pulsa en **2412/2415**, no en 2420:

| Frame AC | Secuencia | Ruta resource-table |
|---|---|---|
| 2412 | `49 → 70 → 64` | ninguna `0A2424/0A242E` ni pendiente |
| 2415 | `49 → 70 → 64` | ninguna `0A2424/0A242E` ni pendiente |
| 2420 | `49` persiste | ninguna |

La secuencia de block (`49→70→64`) es distinta de la de hit
(`305→74→72`). El hit entra al dispatcher de recursos; el block medido no.
Las llamadas extra del block son de otros callers (`0A0824EC`, `0A0ADDFA`,
`0A0B8ED0`, …), no de los cuatro sitios pendientes.

### Guard cancels a 2412

| Entrada | Secuencia | Llamadas `0A2424/0A242E` |
|---|---|---:|
| Roll atrás (`left+a+x`) | `49 → 62` | 0 |
| Roll adelante (`right+a+x`) | `49 → 61` | 0 |
| Blowback (`c`) | `49 → 167` | **1 + 1** |

El **guard cancel blowback** sí entra al dispatcher de recursos, pero solo en
la rama conocida (`0A2424/0A242E`); los cuatro sitios pendientes siguen en
cero. Los rolls usan otras acciones (61/62) y no pasan por el dispatcher.

Resumen de rutas medidas:

```text
hit saving shift      305 -> 74 -> 72   9 + 9 llamadas resource
block saving shift     49 -> 70 -> 64   0
guard cancel roll      49 -> 61/62      0
guard cancel blowback  49 -> 167        1 + 1
```

## Watch de `actor+1500`

Se vigiló `0x8C1976F8` (P1 `actor+1500`) en active-input, saving-shift y
quick-shift. Los tres escriben valores pequeños (`19`/`24`) desde
`0x8C06585C` en los frames 1708–1717, pero en el frame de la guarda (8453) el
valor es **0**. Esas escrituras tempranas no son el disparador de `0A23FE`.

## Arcade con flash unlocked

Se ejecutó `kofxi_boot --mode arcade` con la flash unlocked copiada, coin/start
y 5000 frames. La pelea arranca en el frame ~4901 con equipos built-in
`[0,1,2]` vs `[3,4,5]`. Resultado: **16** llamadas a `0A2060`, ninguna a
`0A2424/0A242E` y ninguna a los cuatro pendientes.

El modo arcade built-in probablemente **omite la selección manual** donde el
replay A029 original tenía el puntero `actor+1500` no nulo (frame 1040). Para
reproducir ese estado hace falta la entrada/flash freeplay original o una
selección manual, no el arranque built-in.

## Búsqueda en curso

El siguiente paso es encontrar una acción/estado natural con `SP+1500 != 0` y
la guarda `0x08000000` activa, o localizar el productor de `0x02000000` para
la rama `0A2464`. El corpus versus ya está agotado para este estado; la vía
pendiente es el replay/flash freeplay original o una sesión manual.

## Siguiente

1. Si el corpus encuentra `0A23FE`: capturar RAM+Ctx en esa llamada y comparar.
2. Si no: buscar una acción/estado que deje `u32[SP+132+1500] != 0` con la
   guarda `0x08000000` activa.
3. Para `0A24C8/0A24EE`: localizar el productor de `0x02000000` y capturar la
   rama `0A2464`.
