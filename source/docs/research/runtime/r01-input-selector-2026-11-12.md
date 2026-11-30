# R01 — selector de acción de input y el negativo de 207/210 (12-nov-2026)

**Alcance.** Continuación del estudio principal de R01 después de la
[puerta de cambio 207→208](r01-action-change-gate-2026-11-12.md). Se atacó la
pregunta que quedó abierta: ¿por qué la IA y los barridos de pad nunca eligen
207/210? **Resultado principal:** se identificó la cadena de selección de
acción (`0x8C075A2C → 0x8C0A4410`) y se añadió una traza opt-in que atribuye
cada acción elegida a su candidato. Con qcf/qcb/dp/hcf/hcb, con comandos
cargados y con la barra llena, Tizoc sigue sin elegir 207/210; el candidato
especial sí produce 191/193/197. El negativo es acotado: no prueba que
207/210 sean inalcanzables, pero descarta el metro y varias familias de
comando. R01 sigue abierto.

## 1. Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `d811462` |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `24433a32…5d9917` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…5cc9657` |
| Semilla | `1` |
| Escenarios | `/tmp/opencode/action-select/{tizoc-motions,tizoc-charge,tizoc-meter}.toml` |
| Traza | `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` + `--uni-probe fs_extracted/0032_000E.UNI` |
| Resumen | `scripts/summarize_action_selector_trace.py` |

## 2. La cadena de selección

El actualizador del actor (`0x8C075A2C`, lift en `uni.c`) llama a
`0x8C0A4410` y aplica el resultado:

```text
selected = 0x8C0A4410(actor)
if selected != -1:
    if flags & 0x2020:  u16[actor+0xF4] = selected
    else:               u16[actor+0xF0] = selected; 0x8C06E3A8(actor)
```

`0x8C0A4410` elige una de tres tablas de candidatos según dos flags del actor:

| Condición | Tabla | Entradas |
|---|---|---:|
| `u32[actor+0x494] & 1` | `0x8C12B450` | 6 |
| si no, `u32[actor+0x48C] & 0x00020000` | `0x8C12B430` | 8 |
| si no | `0x8C12B3DC` | 21 |

Escribe el índice en `0x8C3599C0`, llama `tabla[i](actor)` y se detiene en el
primer retorno distinto de `-1` (`0xFFFF` como u16). Las tablas se leyeron de
una captura RAM (`capture-200-mid.ram`) y contienen punteros al programa:

| Índice | Tabla de 21 (`0x8C12B3DC`) |
|---:|---|
| 0 | `0x8C0AE4EE` |
| 1 | `0x8C0B8F4E` |
| 2 | `0x8C077A44` |
| 3 | `0x8C077A9C` |
| 4 | `0x8C07CC98` |
| 5 | `0x8C09DF02` |
| 6 | `0x8C0779EC` |
| 7 | `0x8C077AF4` |
| 8 | `0x8C077BFC` |
| 9 | `0x8C077C4E` |
| 10 | `0x8C077CB6` |
| 11 | `0x8C077D82` |
| 12 | `0x8C077D12` |
| 13 | `0x8C077DE4` |
| 14 | `0x8C078768` |
| 15 | `0x8C07822E` |
| 16 | `0x8C077FDC` |
| 17 | `0x8C078556` |
| 18 | `0x8C078868` |
| 19 | `0x8C07794C` |
| 20 | `0x8C07799C` |

Las tablas de 6 y 8 son subconjuntos de la de 21. La traza confirma que el
selector se ejecuta **cada frame** para cada actor y que el índice se escribe
antes de llamar al candidato.

## 3. Traza y atribución

Con `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` y un `--uni-probe`, el observador
escribe en `uni-probe/events.ndjson`:

- `action_selector_entry`: frame, actor, flags, tamaño de tabla, índice;
- `action_candidate_result`: frame, actor, índice y `status` (retorno del
  candidato).

El script nuevo `scripts/summarize_action_selector_trace.py` agrupa por
(frame, actor), toma el primer `status != 0xFFFF` y lo cruza con el sampler:

```bash
python3 scripts/summarize_action_selector_trace.py \
  --events /tmp/opencode/action-select/tizoc-motions/uni-probe/events.ndjson \
  --samples /tmp/opencode/action-select/tizoc-motions/events.ndjson \
  --json /tmp/opencode/action-select/selector-summary.json
```

Atribución observada en Tizoc (tabla de 21):

| Candidato | Función | Acciones observadas |
|---:|---|---|
| 0 | `0x8C0AE4EE` | 193, 470 |
| 4 | `0x8C07CC98` | **191, 197** |
| 5 | `0x8C09DF02` | 23 (observado) |
| 12 | `0x8C077D12` | 8, 89, 95, 100, 106 |
| 14 | `0x8C078768` | 37 |
| 18 | `0x8C078868` | 1, 2, 4, 6 |
| 19 | `0x8C07794C` | 0, 5 |

La correspondencia es por tabla: el índice 4 de la tabla de 6 (Kula) es
`0x8C07794C` y devolvió 368/298, no 191. Por eso el resumen debe mirar el
tamaño de tabla además del índice.

## 4. La ruta especial

Para Tizoc, el candidato 4 (`0x8C07CC98`) es la ruta de comandos especiales:

```text
0x8C07CC98(actor)
  0x8C07CD44(actor, flag)
    lista = 0x8C07D494(char_id, flag)        ; tablas 0..3 del bloque
    entrada = 0x8C07D114(char_id, code>>8, out)
    0x8C07DD38(actor, out)                   ; prueba el input
```

`0x8C0BD30E(char, table, index)` devuelve `base + index*12` y
`0x8C0BCF20(char, table)` resuelve el bloque por personaje con
`0x8C0BCEE8(char)`. Para Tizoc (`char 0x0E`) la captura da:

| Dato | Valor |
|---|---|
| fila en `0x8C35B058` | 2 |
| base del bloque | `0x8CD630E0` |
| tabla 4 (offset) | `+0x4E8` |
| tabla 0 (offset) | `+0x1A` |
| lista de comandos (tabla 0) | 576 u16 |
| entradas de 22 bytes (tabla 4) | 288, desde `base+2` |

La lista de comandos y las entradas de 22 bytes **no están decodificadas**
todavía; el bloque contiene además una copia de las secciones UNI (scripts y
animaciones), así que buscar ids de acción en el bloque no identifica por sí
solo la tabla de comandos.

## 5. Negativos medidos

### 5.1 Motion estándar

`tizoc-motions.toml` (qcf/qcb/dp/hcf/hcb con HP y LP, no todas las
combinaciones, 420 frames) produjo:

| Entrada | Acción | Candidato |
|---|---:|---:|
| qcf + HP | 95 | 12 |
| qcb + HP | 95 | 12 |
| dp + HP | **191** | 4 |
| hcf + HP | **193** | 0 |
| qcf + LP | 89 | 12 |
| qcb + LP | 95 | 12 |
| hcb + HP | 95 | 12 |

**207 y 210 no aparecen.** El candidato 4 sí se ejercita (191) y el 0 devuelve
193, así que la traza no está ciega a especiales.

### 5.2 Comandos cargados

`tizoc-charge.toml` ([4]6 y [2]8 × HP/LP, 42 frames de carga) produjo 95, 89,
106 y 100; tampoco 207/210. El candidato 12 (cadena de botones) manejó
95/89/8/106/100 y el candidato 5 devolvió 23.

### 5.3 Barra llena

`tizoc-meter.toml` escribe `0xFFFF` en la barra de P1 (`0x8C27CBDC`) antes de
los motions. El juego la recorta a **336** (`0x150`) en el frame siguiente. Con
la barra llena se repitieron las mismas familias y aparecieron **191, 193 y
197**, pero **no 207/210**. La barra no es el bloqueo, o 336 ya es suficiente.

### 5.4 Ralf: salto + ataque

`ralf-jump.toml` (salto + HP, 220 frames) produjo 8 (salto), 11 (ataque
aéreo), 106 (especial aéreo) y 23 (aterrizaje); **no 219/223**. La traza
atribuye 11 al candidato 16 (`0x8C077FDC`) y 106 al 12 (`0x8C077D12`). La
puerta 219/223→220 tampoco se ejercitó por esta vía natural.

## 6. Qué cambia

- **La selección de acción ya tiene traza reproducible.** El par
  `0x8C0A4410` + tablas de candidatos queda medido, y el script de resumen
  convierte la traza en una tabla candidato→acción.
- **207/210 no son el candidato 4 con los comandos probados.** El candidato 4
  sí produce 191/197; si 207/210 fueran de la misma tabla, haría falta un
  comando distinto, no un flag de metro.
- **El negativo del metro queda descartado** para estos comandos: la barra
  llena no los desbloquea.
- **La ruta de comando especial está localizada** (`0x8C07CC98` →
  `0x8C07CD44` → `0x8C07D114`/`0x8C07D494`), con las tablas por personaje en
  `0x8C0BD30E`; falta decodificar la lista y las entradas.

## 7. Límites

- **Input de host.** Los motions y la carga son `[[actions]]` del escenario;
  no son input humano ni replay.
- **Una semilla y un personaje.** Tizoc/Kula, seed 1. La atribución por tabla
  se midió en Tizoc y Kula, no en todo el roster.
- **La traza es instrumentación opt-in.** Genera eventos grandes
  (`uni-probe/events.ndjson`, ~166 MB por 420 frames) y no forma parte de una
  corrida normal.
- **La barra se escribe por host** y el juego la recorta; no es una medida de
  la economía real de metro.
- **La lista de comandos no está decodificada.** No se puede afirmar todavía
  qué comando corresponde a 207/210 ni que no exista.
- **Sin Mac/Flycast.** Sigue faltando el replay completo con overrides C.
- **No cierra R01.**

## 8. Siguiente paso

1. **Decodificar la lista de comandos** de Tizoc en `base+0x1A` (576 u16) y las
   entradas de 22 bytes de `base+2`; cruzar el código que devuelve 191/197 con
   el que debería devolver 207/210.
2. **Probar comandos de la misma familia** que 191/197 con la traza activa
   (por ejemplo, variantes de botón y de dirección que aún no se probaron),
   mirando el candidato 4 y no sólo la acción final.
3. **Si el candidato 4 nunca devuelve 207/210**, investigar la ruta de sistema
   o de reacción: 207/210 podrían no ser movimientos de input directo.
4. **Mantener R01 abierto** hasta el replay completo con overrides C.

## 9. Evidencia

- Traza y resumen:
  `/tmp/opencode/action-select/tizoc-motions/uni-probe/events.ndjson`,
  `/tmp/opencode/action-select/selector-summary.json`.
- Carga: `/tmp/opencode/action-select/tizoc-charge/uni-probe/events.ndjson` y
  `/tmp/opencode/action-select/charge-summary.json`.
- Metro: `/tmp/opencode/action-select/tizoc-meter/uni-probe/events.ndjson` y
  `/tmp/opencode/action-select/meter-summary.json`.
- Captura RAM del bloque por personaje:
  `/tmp/opencode/action-select/tizoc-motions-cap/capture-200-mid.ram`.
- Script: `scripts/summarize_action_selector_trace.py`.
- Selector: `decomp/kofxi/src/uni.c` (`uni_8c0a4410`, `uni_8c075a2c`).
- Puerta de cambio previa:
  [`r01-action-change-gate-2026-11-12.md`](r01-action-change-gate-2026-11-12.md).

## 10. Addendum (misma fecha, lote siguiente)

El bloque `0x8CD630E0` y su «tabla 4 en `+0x4E8`» que se citan en §4 **no son
la tabla de comandos**: son el bloque de registros de cuerpo de
`0x8C0BD30E`/`0x8C0BCF20`. La tabla de comandos está en el puntero `+0x00`
del descriptor (`0x8CD62D40` para Tizoc), con cuatro listas de indices en
`block+0x0A/0x38/0x3E/0x42` y los metadatos en `block+0x44`. El censo de los
seis personajes de la partida muestra que 207/210 **sí** son comandos de
Ash, Terry y Shen Woo, y **no** de Tizoc (que tiene 209/211). También se
observaron en runtime 195, 207, 208 y 209 de Ash con la mejora
Sans-Culottes. Detalle y corrección completa:
[`r01-command-tables-207-210-2026-11-12.md`](r01-command-tables-207-210-2026-11-12.md).
