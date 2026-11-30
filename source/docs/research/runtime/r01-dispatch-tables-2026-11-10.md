# R01 — volcado de las tablas de dispatch de 0C6338 (10-nov-2026)

**Alcance:** leer de los cuatro fixtures R01 las tres tablas que usa
`0x8C0C6338` y comprobar si el conjunto de 40 destinos del verificador es
completo. **Resultado:** las tablas resuelven **76 valores únicos**; **12 son
direcciones de código que no estaban en el verificador** y ya se añadieron a su
lista de wrappers, pero **10 siguen sin entrada en el manifiesto** y 2 tienen
tamaño subestimado. No se ejecutó el juego: es evidencia estática sobre RAM
capturada.

## Método

`0C6338` despacha por:

| Tabla | Uso | Entradas leídas |
|---|---|---|
| `0x8C12CA70` | rama con bit `0x0100` | `index*4`, 256 |
| `0x8C12CAE8` | `low < 96` | `index*4`, 96 |
| `0x8C12EC94` | `low >= 224` | `carácter*4` → tabla por personaje, 32 entradas |

Script: `scripts/kofxi/dump_r01_dispatch_tables.py`. Lee los 16 MiB de cada
`call-8c0c6338-*.ram`, resuelve las tablas por personaje y compara cada valor
con:

- la lista de wrappers del verificador (ya incluye los 12 desde esta
  revisión);
- el manifiesto (`docs/decomp/kofxi/function_manifest.json`);
- los rangos de función del unit generado
  (`build/recomp-docker/games/kofxi/gen/kofxi.cpp`).

## Resultado

Los cuatro fixtures producen **la misma unión de destinos** y las mismas bases
EC94 (`same_target_union=True`, `same_ec94_bases=True`). El conjunto tiene 76
valores; 39 estaban en la lista inicial de wrappers, 12 son código EC94 que se
añadió al verificador y 25 son valores que no son direcciones de código (datos
leídos después del final de alguna tabla por personaje; no se cuentan como
destinos).

### Destinos EC94 añadidos al verificador

**Corrección 10-nov:** las 12 filas ya están en `function_manifest.json`; la
columna «Manifiesto» conserva el estado previo a esa edición.

| Carácter | Índices | Dirección | Manifiesto | Rango generado | Tamaño |
|---|---:|---|---|---|---:|
| 12 | 0 | `0x8C0C4ACE` | **falta** | `0x8C0C4ACE..0x8C0C4C28` | 346 |
| 12 | 1 | `0x8C0C4C32` | **falta** | `0x8C0C4C32..0x8C0C4D8C` | 346 |
| 14 | 0–1 | `0x8C0C4D9C` | **falta** | `0x8C0C4D9C..0x8C0C4F90` | 500 |
| 14 | 2–3 | `0x8C0C4F9C` | **falta** | `0x8C0C4F9C..0x8C0C521E` | 642 |
| 14 | 4–5 | `0x8C0C5238` | **falta** | `0x8C0C5238..0x8C0C53C6` | 398 |
| 14 | 6–7 | `0x8C0C53E0` | **falta** | `0x8C0C53E0..0x8C0C556E` | 398 |
| 20 | 0–1 | `0x8C0C5588` | **falta** | `0x8C0C5588..0x8C0C56E2` | 346 |
| 21 | 0 | `0x8C0C56F4` | **falta** | `0x8C0C56F4..0x8C0C584A` | 342 |
| 24 | 0–2 | `0x8C0C5854` | sí, 340 B | `0x8C0C5854..0x8C0C59CE` | **378** |
| 28 | 0 | `0x8C0C59E0` | **falta** | `0x8C0C59E0..0x8C0C5B14` | 308 |
| 28 | 1 | `0x8C0C5B42` | sí, 210 B | `0x8C0C5B42..0x8C0C5C30` | **238** |
| 38 | 0 | `0x8C0C5C38` | **falta** | `0x8C0C5C38..0x8C0C5D9A` | 354 |

Interpretación: la tabla EC94 no es un vector plano de 32 punteros por
personaje; solo las primeras entradas de cada personaje son código y el resto
es dato. Los índices 0–7 observados son los que el dispatcher usa para
`low >= 224`; no se demostró qué selector produce cada índice.

### Consecuencias

1. El conjunto inicial de **40 destinos no era completo** para EC94. Los 12
   ya están en `callee()`/`ENTRY` como originales (no como C) y el diferencial
   natural/IRQ sigue 3/3 + 6/6; antes, `callee()` habría lanzado
   `unlisted dispatcher callee` si un fixture los alcanzaba.
2. El manifiesto omite **10 funciones** que el unit generado sí tiene como
   cuerpos, y subestima el tamaño de 2 existentes. Es una brecha de inventario,
   no una función muerta: la tabla puede resolver a esas direcciones.
3. Los 12 son candidatos de recuperación de alto valor: son handlers
   específicos de personaje, no hojas genéricas, y el dispatcher ya los tiene
   mapeados. Añadirlos al verificador **no** los recupera en C.

## Límites

- No se ejecutó el juego ni se atribuyó un selector concreto a un índice.
  Que la tabla contenga una dirección no prueba que esta sesión la haya
  alcanzado.
- El escaneo de 32 entradas por personaje puede leer datos después del final
  de la tabla; solo se cuentan valores en `0x8C000000..0x8CFFFFFF` como
  candidatos y se contrastan con el unit generado.
- Los 25 valores fuera de rango no son destinos; no se interpretan.
- Los cuerpos no están recuperados en C; su tamaño procede del unit generado y
  no se revisó instrucción a instrucción.
- Una tabla poblada no demuestra que todas las entradas sean alcanzables por
  un selector válido.

## Evidencia

- JSON completo: [`r01-dispatch-tables-2026-11-10.json`](r01-dispatch-tables-2026-11-10.json).
- Script: `scripts/kofxi/dump_r01_dispatch_tables.py`.
- Auditoría de cierre: [`r01-transitive-closure-2026-11-10.md`](r01-transitive-closure-2026-11-10.md).
- Manifiesto: [`function_manifest.json`](../../decomp/kofxi/function_manifest.json).
