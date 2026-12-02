# R01 — atribución estática y ejecución EC94 / `0C62D6` (12-nov-2026)

**Alcance.** Continuar el estudio principal de R01 después de la sonda natural
negativa del mismo día. Se ataca la causa de aquel negativo: no se adivinaron
motions, se atribuyó el selector EC94 desde los extras `0x4000` de `Section 10`
y se comprobó la cadena con peticiones de acción dirigidas. **Resultado
principal:** la atribución estática acierta en las cuatro acciones de Tizoc
probadas y en la acción 203 de Kula; además, `0C62D6` se ejecutó **280 veces de
forma natural** en cuatro peleas CPU vs CPU. Ninguno de estos resultados cierra
R01 ni sustituye el replay completo en Mac.

## 1. Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `93e3688` (sin commit ni push en este lote) |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `24433a32…5d9917` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…5cc9657` |
| Semilla | `1` |
| Escenarios | `/tmp/opencode/r01probe/{tizoc-207,tizoc-208,tizoc-210,tizoc-212,kula-202,kula-203,cpu-tizoc}.toml` |
| Overrides | `uni_a029_0c4d9c_regs`, `0c4f9c_regs`, `0c5238_regs`, `0c53e0_regs`, `0c59e0_regs`, `0c62d6_regs`, `0bf808_regs` (más `0c5b42_regs` en la repetición de Kula) |

## 2. Método

### 2.1 Atribución estática

`scripts/attribute_ec94_selectors.py` (nuevo) recorre los `.UNI` y hace tres
enlaces, todos estáticos:

1. `Section 5` da `action_id → entrada de Section 4`;
2. en esa entrada, el opcode `0xA001` lleva el `animID`;
3. en `Section 10`, un registro con `xflags & 0x4000` lleva unidades de 4 bytes
   `u16 x/y bits | u16 selector`; el segundo `u16` es el selector que
   `uni_queue_extended_position` (`0x8C082408`) encola.

Con `low = selector & 0xFF >= 224`, el índice EC94 es `low - 224`. La tabla de
handlers recuperada permite nombrar el destino (`4D9C`, `4F9C`, …).

### 2.2 Petición de acción dirigida

Las acciones atribuidas no se alcanzaron con los motions probados el 12-nov,
así que se pidió la acción por el campo `+0xF4` del objeto P1 con
`[[resource_controls]]` (`address = 0x8C197210`, escritura de host, no input).
Esto **valida el enlace selector → handler**, pero no es ejecución natural. La
corrida muestrea `players[].actionID` para confirmar que la acción pedida fue
la que se ejecutó.

### 2.3 Ejecución natural de `0C62D6`

Se usó una pelea **CPU vs CPU** (`[[cpu]]` en ambos lados) de 3600 frames. Marcar
un lado como CPU es una intervención de host, pero sólo cambia el descriptor
del luchador al modo que ya usa el arcade; no siembra acciones, selectores ni
estado de EC94. Los golpes y especiales los decide la IA del juego.

## 3. Atribución estática — Tizoc y Kula

Tizoc (char `0x0E`), unidades `0x4000` con selector EC94:

| Anim | Frame | Selector | Índice | Handler | Acción |
|---:|---:|---:|---:|---|---:|
| 175 | 10 | 224 | 0 | `4D9C` | 207 |
| 176 | 0 | 228 | 4 | `5238` | 208 |
| 176 | 11 | 226 | 2 | `4F9C` | 208 |
| 177 | 0 | 230 | 6 | `53E0` | 208 |
| 181 | 10 | 225 | 1 | `4D9C` | 210 |
| 182 | 0 | 229 | 5 | `5238` | 212 |
| 182 | 14 | 227 | 3 | `4F9C` | 212 |
| 183 | 0 | 231 | 7 | `53E0` | 212 |

Kula (char `0x1C`):

| Anim | Frame | Selector | Índice | Handler | Acción |
|---:|---:|---:|---:|---|---:|
| 167 | 0 | 224 | 0 | `59E0` | 203 |
| 168 | 0 | 225 | 1 | `5B42` | 202, 203 |

Las unidades de los anims 177 y 183 (índices 6/7, `53E0`) y la de Kula 168
(índice 1, `5B42`) **no se observaron** en las corridas dirigidas (ver §4). No
se declaran inalcanzables: sus animaciones no llegaron a ejecutarse en la
petición forzada.

Censo del corpus con el script (sólo enlace de datos, no ejecución): **119
unidades** con `low >= 224` en **10 archivos**. Por personaje: Tizoc 8, Momoko
75, Malin 11, Vanessa 6, Benimaru 5, Oswald 6, B. Jenet 3, Kula 2, Mary 2 y
Maxima 1. Sólo los personajes con tabla EC94 recuperada (12, 14, 20, 21, 24,
28 y 38) tienen handler atribuido; las unidades de Oswald (1), Benimaru (5),
Mary (0x16) y Maxima (0x1D) **no** se atribuyen a un cuerpo C conocido. El
censo toca 31 acciones distintas; una unidad estática no demuestra que la
acción se ejecute ni que el selector se despache.

## 4. Petición dirigida — resultados

Cada corrida dura 220 frames (300 la de 207) y pide la acción en el frame 60.
Los contadores son entradas al cuerpo C opt-in; `players[].actionID` confirma
la acción.

| Acción | `4D9C` | `4F9C` | `5238` | `53E0` | `59E0` | `0C62D6` | `BF808` | ¿Acción jugada? |
|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 207 | **1** | 0 | 0 | 0 | — | **1** | **5** | sí (f61) |
| 208 | 0 | **1** | **1** | 0 | — | **3** | 0 | sí (f61) |
| 210 | **1** | 0 | 0 | 0 | — | **1** | **5** | sí (f61) |
| 212 | 0 | **1** | **1** | 0 | — | **3** | 0 | sí (f61) |
| Kula 203 | — | — | — | — | **1** | 0 | 0 | sí (f61) |
| Kula 202 | — | — | — | — | 0 | 2 | 1 | sí (f61) |

Lectura:

- **207 y 210** despachan `4D9C`, cuyo contrato recuperado llama `BF808` y
  `0C62D6`. La corrida ve exactamente `4D9C=1`, `BF808=5`, `0C62D6=1`.
- **208 y 212** despachan `4F9C` y `5238`; ninguna de las dos llama `BF808`
  (por eso 0) y `5238` sí llama `0C62D6` (por eso 3). El patrón de llamadas
  coincide con la tabla de handlers, no sólo con el índice.
- **Kula 203** despacha `59E0`, como predice el selector 224 de su anim 167.
- **Kula 202** no despacha `5B42`: el selector 225 pertenece a `5B42`, que
  libera un efecto existente y puede no tener nada que liberar en una petición
  forzada. El `BF808=1`/`0C62D6=2` de esa corrida no se atribuye a EC94 con la
  evidencia actual.
- Los índices 6/7 (`53E0`) no aparecen porque las animaciones 177/183 no se
  ejecutaron: la petición forzada de 208/212 permanece en el mismo `actionID`
  desde f61 hasta el final de la corrida (f219), de modo que la rama que avanza
  a 177/183 no se alcanza. Queda abierto si `53E0` se alcanza en la rama
  completa del move.

La coincidencia es de **cinco de cinco** acciones con handler observado (207,
208, 210, 212 y 203): el índice EC94 predicho por el selector estático es el
que ejecuta el cuerpo C. El caso de Kula 202 no cuenta como acierto: su
selector 225 apunta a `5B42`, que no se ejecutó.

## 5. Ejecución natural de `0C62D6`

La pelea CPU vs CPU (Tizoc + Ash + Shen vs Kula + Terry + Ryo, 3600 frames)
terminó con daño real en ambos lados y produjo:

```sh
KOFXI_VERSUS_SAMPLE_OBJECTS=1 \
KOFXI_C_FUNCS=uni_a029_0c4d9c_regs,uni_a029_0c4f9c_regs,uni_a029_0c5238_regs,\
uni_a029_0c53e0_regs,uni_a029_0c59e0_regs,uni_a029_0c62d6_regs,uni_a029_0bf808_regs \
python3 scripts/run_recomp_versus.py --headless \
  --scenario /tmp/opencode/r01probe/cpu-tizoc.toml \
  --binary build/recomp-docker/games/kofxi/kofxi_boot \
  --out /tmp/opencode/r01probe/cpu-tizoc
```

```text
kofxi C a029_0c62d6: entries=39 returns=39
kofxi C a029_0c4d9c: entries=0 returns=0
kofxi C a029_0c4f9c: entries=0 returns=0
kofxi C a029_0c5238: entries=0 returns=0
kofxi C a029_0c53e0: entries=0 returns=0
kofxi C a029_0c59e0: entries=0 returns=0
kofxi C a029_0bf808: entries=0 returns=0
```

Esto **cierra el «0 ejecuciones» de `0C62D6`** que dejó abierto la sonda
natural del mismo día: el callee se ejecuta en combate normal, sin forzar
acciones ni estado. `origin_0c3b34=0` porque el llamador es el `0C3B34`
original del guest, no el cuerpo C opt-in; no se habilitó `0C3B34`.

No se alcanzó ningún handler EC94 en esta corrida. Las acciones de Tizoc que
la IA usó (184, 189, 191, 196, 198, 90, 93, 95, 98, 99, …) no son las
atribuidas a selectores EC94 (207–212). El negativo sobre EC94 natural sigue
abierto y es coherente: la IA no eligió esos moves en 3600 frames.

### 5.1 Repetición larga (3 × 12000 frames)

Para descartar que 3600 frames fueran pocos, se repitió con tres
emparejamientos CPU vs CPU de 12000 frames y los doce handlers EC94 en opt-in:

| Corrida | P1 / P2 | `0C62D6` | `BF808` | Handlers EC94 |
|---|---|---:|---:|---|
| `cpu-long-a` | Tizoc / Kula | 95 | 2 | todos 0 |
| `cpu-long-b` | B. Jenet / Momoko | 99 | 2 | todos 0 |
| `cpu-long-c` | Vanessa / Malin | 47 | 1 | todos 0 |

Total natural: **280 accesos a `0C62D6`** (39 + 95 + 99 + 47) y **5 a
`BF808`**. En 36 000 frames de combate la IA no eligió ninguna de las acciones
con selector EC94 de esos personajes (207–212 de Tizoc, 202/203 de Kula,
30/35 de Jenet, 184–198 de Momoko, 160 de Malin, etc.). El negativo natural es
más sólido que con una sola corrida, pero sigue siendo un negativo de la IA,
no de la ruta.

### 5.2 Barridos de input con pad (Tizoc)

Se probaron dos barridos con pad normal:

- **Barrido 1:** 25 intentos con qcf, qcb, dp, hcf y hcb × LP/LK/HP/HK
  (1400 frames). Registró normales (88/89/92/95/98) y especiales (186, 187,
  189, 194, 196, 197); **ninguno de los 207–212**. `0C62D6=8`.
- **Barrido 2:** 42 intentos con dobles motions (qcf×2, qcb×2, hcb×2,
  qcf→hcb, hcf×2, círculo) × LP/LK/HP/HK/LP+LK/HP+HK/blowback (3400 frames).
  Registró 186–196, 203, 205, 160, 144, 147, 163, etc.; **tampoco 207–212**.
  `0C62D6=43`.

En conjunto, 67 intentos de input no alcanzaron las acciones con selector
EC94. El negativo no es de EC94 sino del comando: con estos motions Tizoc no
entra en 207–212. Que el barrido 2 ejecute 203 (cuyo selector es 58, no EC94)
refuerza que el registro de acciones funciona y que la ausencia de EC94 es
específica de esas acciones.

**Límite de muestreo.** Al marcar ambos lados como CPU, el resolvedor de
`players[]` del sampler deja de seguir a los luchadores (`actionID` 65535,
`x=0`), aunque la pelea continúa (la salud baja). Las acciones se leyeron de
`objects[]`, que recorre la tabla de actores por puntero y conserva
`char_id`/`actionID`. No se usó `players[]` para atribuir acciones en esta
corrida.

## 6. Límites

- **La petición de acción es diagnóstico de host.** Prueba el enlace
  selector → handler y el contrato de llamadas, no que un movimiento natural
  produzca ese selector.
- **La marca CPU es diagnóstico de host.** No siembra ataques, pero tampoco es
  un replay de input humano; la IA puede cambiar de move entre versiones.
- **Una semilla y un emparejamiento.** 3600 frames, seed 1, Tizoc/Kula. Otras
  semillas o personajes pueden elegir otros moves.
- **`0C62D6` natural no está atribuido individualmente.** Los 280 accesos no
  llevan traza por frame en estas corridas; se sabe que ocurrieron en combate,
  no qué golpe concreto los originó.
- **Sin Mac/Flycast.** Sigue faltando el replay completo con overrides C y la
  aceptación runtime fuera de Linux headless.
- **No cierra R01.** La ejecución natural de los handlers EC94, la composición
  completa y el replay del mismo binario siguen abiertos.

## 7. Siguiente paso

1. Repetir la pelea CPU vs CPU con más frames y con los personajes que tienen
   tabla EC94 (Tizoc, Kula, B. Jenet, Momoko, Vanessa, Malin, Shion) para
   buscar un despacho EC94 natural; usar `objects[]`, no `players[]`.
2. Si la IA sigue sin elegir 207–212, atacar el input: decodificar el comando
   del script `Section 4` de la acción 207 y probarlo con pad normal, en vez de
   forzar `+0xF4`.
3. Medir la rama completa de 208/212 que ejecuta los anims 177/183 para
   comprobar `53E0` (índices 6/7).
4. Mantener R01 abierto hasta el replay completo con overrides C.

## 8. Evidencia

- Script nuevo: `scripts/attribute_ec94_selectors.py`; salida Tizoc en
  `/tmp/opencode/r01probe/tizoc-selectors.json`.
- Corridas dirigidas: `/tmp/opencode/r01probe/{tizoc-207,tizoc-208,tizoc-210,tizoc-212,kula-202,kula-202b,kula-203}/stderr.txt` y `events.ndjson`.
- Corrida CPU vs CPU: `/tmp/opencode/r01probe/cpu-tizoc/stderr.txt` y
  `events.ndjson`.
- Contratos de handlers: [`r01-ec94-handlers-2026-11-10.md`](r01-ec94-handlers-2026-11-10.md).
- Sonda negativa previa: [`r01-ec94-natural-probe-2026-11-12.md`](r01-ec94-natural-probe-2026-11-12.md).
