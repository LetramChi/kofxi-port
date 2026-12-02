# R01 — la puerta 207→208 / 210→212 no es un comando (12-nov-2026)

**Alcance.** Continuación del estudio principal de R01 después de la
[atribución EC94](r01-ec94-attribution-2026-11-12.md). La hipótesis de trabajo
era que los operandos de `A022` (`00D0`/`00D4` + `00 94`) codificaban el
comando que dispara las acciones 207/210. **Resultado principal:** la hipótesis
es falsa. `A022` no codifica un comando: escribe una **petición de cambio de
acción** en `object+0x43C` y el invitado la consume en `0x8C09DF02` sólo si se
cumple una condición de status/altura. Eso explica por qué la petición forzada
`+0xF4` deja la acción 207 clavada y por qué `53E0` no se observó: el
diagnóstico forzado no ejecuta el consumidor, no que la rama sea inalcanzable.
Nada de esto cierra R01 ni sustituye el replay completo en Mac.

## 1. Identidad

| Dato | Valor |
|---|---|
| Commit de partida | `93e3688` (sin commit ni push en el lote anterior) |
| Binario | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `24433a32…5d9917` |
| ROM | `decrypted/ax3201p01.fmem1.dec`, SHA-256 `6374d8cf…5cc9657` |
| Semilla | `1` |
| Escenarios nuevos | `/tmp/opencode/r01probe/{tizoc-207-close,tizoc-208-close,tizoc-208-close2,tizoc-212-close,tizoc-212-close2}.toml` |
| Overrides | `uni_a029_0c4d9c_regs`, `0c4f9c_regs`, `0c5238_regs`, `0c53e0_regs`, `0c59e0_regs`, `0c62d6_regs`, `0bf808_regs` |

## 2. Qué escribe realmente `A022`

El contrato levantado en `decomp/kofxi/src/uni.c` (`uni_script_a022`) es:

```text
u16[object+0x43C] = op0
u16[object+0x43E] = op1
u16[object+0x440] = (u16)(float(op2) * float[object+0x94])
u16[object+0x46C] |= 0x0001
```

Los cuatro opcodes de esta familia escriben bloques paralelos de tres palabras
y encienden un bit de `object+0x46C`:

| Opcode | Bloque | Bit | Consumidor (invitado) |
|---|---|---|---|
| `0xA022` | `+0x43C/+0x43E/+0x440` | `0x01` | `0x8C097B00` |
| `0xA01C` | `+0x442/+0x444/+0x446` | `0x02` | `0x8C097924` |
| `0xA01E` | `+0x44E/+0x450/+0x452` | `0x08` | `0x8C09798E` |
| `0xA021` | `+0x460/+0x462/+0x464` | `0x40` | rama `0x8C09E844` |

En Tizoc, las dos únicas puertas `A022` del corpus son:

| Acción | Anim | Siguiente acción | word1 | word2 |
|---:|---:|---:|---:|---:|
| 207 | 175 | **208** | 0 | 148 |
| 210 | 181 | **212** | 0 | 148 |

`0x00D0` y `0x00D4` son, por tanto, **208 y 212**, no comandos. El tercer
operando se escala con `float[object+0x94]`, que en la corrida vale `2.0`
(`0x40000000`), así que la puerta queda en `148 × 2 = 296` (`0x128`), el valor
que se leyó en RAM.

Censo estático del corpus con `scripts/attribute_action_change_gates.py`:
**3728 puertas** en 41 archivos, de las que `A022` aporta 12 (Tizoc 2 y Ralf
10). Sólo Tizoc usa la base `0x8C27CA80`; las diez de Ralf usan
`0x8C217998` con umbral 0. El resto son `A01C` (3708), `A01E` (6) y `A021`
(2), muchas con el centinela `0xFFFF` («sin cambio»).

## 3. El consumidor: `0x8C09DF02` → `0x8C097B00`

El camino está en el invitado recompilado
(`build/recomp-docker/games/kofxi/gen/kofxi_part_09.cpp`, función
`fn_8c09df02`):

```text
0x8C09E43C  if (u16[obj+0x470] & 0x01) -> ruta con puntero obj+0x478
0x8C09E4A8  if (u16[obj+0x470] & 0x02) -> ruta con puntero obj+0x47C
0x8C09E514  if (u16[obj+0x46C] & 0x01) -> bloque +0x43C
0x8C09E520      r5 = s16[obj+0x43E]
0x8C09E536      r6 = s16[obj+0x440]
0x8C09E544      call 0x8C097B00(obj, r5, r6)
```

`0x8C097B00` devuelve 1 sólo si se cumplen dos condiciones:

```text
s32[obj+0x1C] > 0
s16[obj+0x02] <= s16[base] + (u16)word2
```

donde `base` es `0x8C27CA80` si `word1 == 0`, y `0x8C217998` si `word1 != 0`.
Cuando devuelve 1, `0x8C09DF02` retorna `word0` (la acción siguiente) y el
llamador la aplica; `word0 == 0xFFFF` es el centinela de «sin cambio».

Valores observados en las capturas RAM:

| Global | Valor | Interpretación propuesta |
|---|---:|---|
| `0x8C27CA80` | 224 (0 cuando la cámara sube) | línea/offset de cámara |
| `0x8C27CA82` | 672 (448 con la cámara subida) | suelo en coordenadas de pantalla |
| `0x8C217998` | 0 | base de la puerta estricta |

La comparación usa `obj+0x02`, que es la coordenada **Y** (el suelo está en
672), no la X. Por eso la puerta de Tizoc es una condición de **altura
relativa a la cámara** (`Y <= 224 + 296 = 520`), no una condición de distancia
horizontal. Ralf usa `base = 0`, es decir `Y <= 0`: una puerta de aire estricta.

## 4. Runtime: 207 forzada con el rival en rango

Para descartar que la separación horizontal fuera el problema se caminó a P1
hacia P2 antes de pedir 207 (`tizoc-207-close.toml`):

```toml
[[actions]]
player = 1
at = 20
frames = 40
buttons = "right"

[[resource_controls]]
player = 1
at = 60
first = 207
second = 0
address = 0x8C197210
```

Resultado:

| Frame | Acción | X | Y | `+0x43C` | `+0x440` | `+0x46C` | `+0xDC` |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 50 | 1 | 782 | 672 | 0 | 0 | 0 | — |
| 61 | **207** | 830 | 672 | `0x00D0` | `0x0128` | `0x0001` | `0x00000100` |
| 75 | 207 | 830 | 672 | `0x00D0` | `0x0128` | `0x0001` | — |
| 110 | 207 | 830 | 672 | `0x00D0` | `0x0128` | `0x0001` | — |
| 200 | 207 | 1056 | 231 | `0x00D0` | `0x0128` | `0x0001` | — |
| 390 | 207 | 1056 | −1461 | `0x00D0` | `0x0128` | `0x0001` | `0x00000100` |

La petición queda armada 329 frames observados, incluso cuando la condición
vertical ya se cumpliría (en el frame 200, `Y = 231 <= 520` y
`s32[+0x1C] = 0x48000 > 0`). No se consume: el modo `+0xDC = 0x100` no tiene
ninguno de los bits `0x01803000` que hacen que `uni_interpret_sec4` llame a
`0x8C09DF02`, y no se observó ningún otro consumidor (la petición siguió armada
hasta el final). La acción
207 sigue su propio script: a partir del frame 149 se desplaza a X=958 y sube
9 px/frame hasta salir de pantalla. **No es una prueba de que 207 no pueda
cambiar a 208; es una limitación del diagnóstico `+0xF4`.**

## 5. Runtime: 208/212 a distancia de cuerpo

Se repitió con 208 y 212 y el mismo acercamiento (`tizoc-208-close2.toml`,
`tizoc-212-close2.toml`, 52 frames de caminata). P1 se detiene en X=830: la
separación mínima de los cuerpos es 98 px y no baja de ahí. El box de 176/182
es `box_id 111`, `x_center 16`, `half_w 64`, es decir un alcance de ~80 px
desde el centro; **no llega a 98**. P2 conserva 112 de vida y el script no
pasa de la primera animación:

| Corrida | Acción | Anim inicial | `4F9C` | `5238` | `0C62D6` | `53E0` |
|---|---:|---:|---:|---:|---:|---:|
| `tizoc-208-close2` | 208 | 176 | 1 | 1 | 3 | **0** |
| `tizoc-212-close2` | 212 | 182 | 1 | 1 | 3 | **0** |

El patrón es idéntico al de las corridas lejanas: `53E0` sigue sin observarse
porque la rama 177/183 no se alcanza, no porque el selector 230/231 sea
inalcanzable.

## 6. Qué cambia respecto del lote anterior

- **La hipótesis «`A022` codifica el comando» queda refutada.** `00D0`/`00D4`
  son las acciones siguientes (208/212); el tercer operando es un umbral
  escalado, no una entrada.
- **La petición `+0xF4` no sirve para movimientos encadenados.** Fija la
  acción, pero no el modo que ejecuta `0x8C09DF02`; la petición queda armada y
  sin consumir. Cualquier sonda forzada de una acción con `A022` debe reportar
  esta limitación.
- **El negativo natural de EC94 no cambia:** 207/210 siguen sin aparecer con
  la IA ni con los barridos de pad. Lo que cambia es la explicación de por qué
  `53E0` no se vio en las corridas forzadas.
- **La atribución estática sigue siendo válida:** 207→`4D9C`, 208→`4F9C`+
  `5238`, 210→`4D9C`, 212→`4F9C`+`5238`; lo nuevo es que 207/210 no son el
  comienzo de un movimiento normal sino la fase de subida de una puerta de
  cambio.

## 7. Límites

- **Diagnósticos de host.** La caminata, la petición `+0xF4` y las capturas RAM
  son intervenciones de host; no son input humano ni replay.
- **Una semilla y un emparejamiento.** Tizoc/Kula, seed 1. No se probaron
  otras distancias ni otros personajes.
- **La puerta estática sólo se verificó para `A022`.** El censo de `A01C`,
  `A01E` y `A021` es un enlace de datos; sus ayudantes no se auditaron con el
  mismo detalle.
- **La lectura de `0x8C27CA80` como offset de cámara es una hipótesis** basada
  en dos capturas (224 normal, 0 con la cámara subida). No se forzó el modo
  para ejecutar el consumidor.
- **Sin Mac/Flycast.** Sigue faltando el replay completo con overrides C y la
  aceptación runtime fuera de Linux headless.
- **No cierra R01.** La ejecución natural de los handlers EC94, la composición
  completa y el replay del mismo binario siguen abiertos.

## 8. Siguiente paso

1. **Encontrar la tabla de comandos de entrada** (no está en `A022`). El
   código de selección de acción sigue sin identificarse; la pista es el
   `slot` 67 de `Section 5`, compartido por 60 acciones, que no puede ser el
   comando.
2. **Para llegar a `53E0`:** forzar el modo para que `0x8C09DF02` se ejecute
   (por ejemplo, escribir `+0xDC` con los bits `0x01803000`) o encontrar un
   207 natural; después dejar que la puerta vertical pase.
3. **Validar la puerta genérica con Ralf** 219/223→220 (`word1=1`, umbral 0):
   si el mismo recetario cambia a 220 en el aire, la lectura de `0x8C097B00`
   queda confirmada en un segundo personaje.
4. **Mantener R01 abierto** hasta el replay completo con overrides C.

## 9. Evidencia

- Script nuevo: `scripts/attribute_action_change_gates.py`; salida de corpus en
  `/tmp/opencode/r01probe/action-change-gates.json` y
  `action-change-gates.md`.
- Corridas: `/tmp/opencode/r01probe/{tizoc-207-close,tizoc-208-close,
  tizoc-208-close2,tizoc-212-close,tizoc-212-close2}/` con `stderr.txt`,
  `events.ndjson` y capturas RAM.
- Contrato de `A022`: `decomp/kofxi/src/uni.c` (`uni_script_a022`, ~línea 730).
- Consumidor: `build/recomp-docker/games/kofxi/gen/kofxi_part_09.cpp`
  (`fn_8c09df02`, ~línea 13856) y `kofxi_part_08.cpp`
  (`fn_8c097b00`, ~línea 54597).
- Atribución EC94 previa:
  [`r01-ec94-attribution-2026-11-12.md`](r01-ec94-attribution-2026-11-12.md).
- Contratos de handlers:
  [`r01-ec94-handlers-2026-11-10.md`](r01-ec94-handlers-2026-11-10.md).

## 10. Intentos de consumir la puerta (headless, mismo día)

Se intentó forzar el consumidor por dos vías, ambas de host y ambas negativas:

1. **Modo del intérprete.** Escribir `+0xDC` con los bits `0x01803000` para que
   `uni_interpret_sec4` llame a `0x8C09DF02`. Con `0x00003000` y `0x01800000`
   la corrida se corta antes de la siguiente captura; con `0x01000000` el actor
   sobrevive, pero el sampler lo pierde durante un frame y la petición sigue
   armada (`+0x43C=0xD0`, `+0x46C=1`) sin cambiar a 208. Un pulso de un frame
   (encender en f200 y restaurar `0x100` en f201) tampoco la consume, aunque en
   f199 se cumplían las dos condiciones (`Y=231 <= 114+296`, `+0x1C=0x48000`).
   Conclusión: forzar `+0xDC` no es una vía viable para ejecutar el consumidor.
2. **Ralf 219.** La misma `A022` de Ralf usa `word1=1` (base `0x8C217998=0`) y
   umbral 0. Al forzar 219 por `+0xF4`, la acción queda en 219 pero `anim=0` y
   `+0x43C=0`: el script no ejecutó `A022`, así que la puerta genérica tampoco
   se ejercitó. Es otra limitación del diagnóstico forzado, no una prueba
   contra la puerta.

Estos negativos no cambian la lectura estática ni el negativo de 207/210; sólo
acotan lo que el diagnóstico `+0xF4` puede demostrar. Para llegar a `53E0`
sigue haciendo falta un 207 natural o una instrumentación que llame a
`0x8C09DF02` sin sacar al actor del actualizador.
