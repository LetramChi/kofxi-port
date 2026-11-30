# Shen Woo — LDM: OTG, buff y versión cancelada (09-nov-2026)

**Alcance:** comprobar qué se puede afirmar sobre el LDM de Shen a partir de
los datos UNI y del port MUGEN, sin inventar runtime. **No cierra** ninguna
aceptación; separa lo confirmado, lo que solo dice el port y lo que exige un
trial controlado.

## Identificación

- **UNI:** `actionID 220` es la versión **raw** que motivó el startup extremo
  de 70 frames. Sec4 entrada 145, animación 176, 28 registros; la primera caja
  de ataque está en el registro 16 (suma de duraciones previas = 70). Timing
  estático: 70 startup / 2 active / 22 recovery.
- **MUGEN:** el LDM es `Statedef 3000` ("BAKU"), comando `~D,D,D,c`, coste
  2000 de power. Las versiones canceladas son `3050` (si `prevstateno` está en
  `[1000,1999]`) y `3051` (si está en `[2000,2999]`). El `SuperPause` del raw
  ocurre en `AnimElem 12`; en las canceladas, en `AnimElem 1`. Eso explica que
  la cancelada sea más instantánea y deje antes a Shen libre.

## OTG

El port MUGEN **no implementa OTG** en este ataque:

- raw (`3000`): proyectil con `hitflag = MAF` (mid/air/fall);
- canceladas (`3050/3051`): `hitflag = AP` (air/projectile);
- en ningún caso hay `D` (down), que es la marca de golpear a un rival en el
  suelo.

Por tanto, el port no sirve para confirmar la característica que describes.
En UNI, la acción 220 usa la Sec4 `A072` (`0x8C09C2F8`, 152 bytes, **sin C
recuperada**) y operaciones `A01A/A010/A028/A029`. La caja de ataque del
registro 16 está marcada como `attack`, pero el sidecar no expone un flag
`down`/OTG. **No hay confirmación estática** de OTG en UNI con el mapeo actual.

**Confirmado en runtime el 09-nov-2026.** En la corrida manual del escenario
`shen-otg-charged-qcf.toml`, el LDM golpeó dos veces a P2 mientras seguía en
la acción 351 (down) y en el suelo: frame 1941 (KO desde 11 de vida) y frame
2797 (−58, 93 → 35). En ambos, P2 pasó de 351 a 371 (nuevo knockdown) y no a
297 (levantarse). Detalle:
[`shen-otg-confirmed-2026-11-09.md`](shen-otg-confirmed-2026-11-09.md).

## A072/0A3A60 no son la ruta OTG/buff

Se desensamblaron los dos handlers de la Sec4 145:

- `0A3A60` (`0x8C0A3A60`, 132 B) recorre
  `u16[0x8C27CCA0 + bank*504 + i*32 + 8]` para
  `i < u8[0x8C27CBA9 + bank*504]`; suma los valores `> -1` y resta uno por
  cada `-1` (centinela). Devuelve la suma. **No escribe RAM externa**; solo lee
  la tabla del equipo/lado.
- `A072` (`0x8C09C2F8`, 152 B) lee tres operandos (`op0,op1,op2`), resuelve el
  contexto rival con `0A3836`, obtiene `bank = (u32[rival+220] & 12) >> 2` y
  llama a `0A3A60(bank)`. Después compara la suma con `op1` usando el modo
  `op2` (`0` = igualdad) y, si coincide, llama a `097D08(object, op0)`, que
  escribe `u16[object+0xF2] = op0` (o activa el bit 2 de `+0x438` si
  `op0=0xFFFF`). Devuelve 3.

En el LDM, `A072(0,1280,0)` significa **“si la suma de la tabla rival es
exactamente 1280, escribe 0 en `object+0xF2`”**. No es un flag de OTG, ni un
timer, ni un modificador de daño/stun. `1280` es un **umbral de suma**, no una
duración. Por tanto, recuperar A072 no responde a la pregunta del OTG/buff; la
ruta debe estar en el hit/actor update o en otro consumidor.

## Control positivo: Malin `236236+E`

La tabla que diste para Malin (5 startup, 2 active, KD −38, overhead, puede
pegar OTG, invulnerable F1–4, piernas invulnerables F5–10, aérea desde F11,
9F de landing) encaja con **`actionID 167`** de `0052_0018.UNI`:

- timing estático: **5 startup / 2 active / 31 recovery**;
- animación 62, un solo registro de ataque en el índice 4 (frame 5);
- los registros 0–3 no tienen cajas vulnerables (invulnerable F1–4); después
  aparecen cajas vulnerables (piernas/landing);
- Sec4 103 = `A001(62), A029, A01A(0,1), A028, A05C`.

El registro de ataque tiene una diferencia interesante frente a Shen 220:

| Dato | Malin 167 | Shen 220 |
|---|---|---|
| `xflags` | `0x8000` | `0` |
| `extra_hex` | `09 01 00 08` | vacío |
| `hitbox_flags` | 1 | 3 |
| cajas | 1 ataque | ataque + `projVuln` |

La familia `0x8000` es la cola que drena `0x8C08258C → 0x8C0A2060`; era el
candidato principal para el tipo de golpe/OTG, pero **la comparación con los
saltos E lo descarta como marcador de OTG**:

- Malin 161–166 son `j.E` (neutral, forward, back, short hop) y también llevan
  `xflags=0x8000` + `09 01 00 08`.
- El mismo payload aparece en Ash/Shen 161–166 (sus `j.E`) y en Ash/Shen 167.
- Shen 220 (LDM con input C,A,B,C) **no** lleva ese payload.

Por tanto, `09 01 00 08` parece un **flag de movimiento con E** (o de la
familia de golpes E), no el OTG. Tu intuición era correcta: el payload tiene
que ver con E, y por eso no sirve para separar OTG de no-OTG.

La diferencia que queda entre Malin 167 (LDM) y Malin `j.E` es:

| Dato | LDM 167 | j.E 161–166 |
|---|---|---|
| `flags2` | `0x4007` | `0x0007` |
| `hitbox_flags` | `1` | `13` (0x0D) |
| caja de ataque | y=20, half_h=40 | y=34, half_h=12 |
| timing | 5/2 | 8/4 |

El bit `0x4000` de `flags2` aparece también en otras acciones/efectos de
Malin (212, 227, 184–191, 586), así que **no es un marcador único de OTG**.
`hitbox_flags=1` frente a `13` y la geometría son las diferencias restantes,
pero tampoco tienen semántica confirmada.

`actionID 194` (6/2/47, anim 156, con `counterVuln`) sigue como candidato
secundario; 167 encaja mejor con el 5/2 que diste.

## Kim `22D` (Haki Kyaku): la pista es la geometría

Para Kim (`0018_0007.UNI`) el candidato que mejor encaja con “22 startup,
6 active, niega proyectiles” es **`actionID 194`** (21/6/34, anim 158),
no 224 (22/5): el registro de ataque de 194 trae **`projVuln`** y
`counterVuln`, que explican la negación de proyectiles y la invulnerabilidad
de piernas. 224 solo tiene una caja de ataque y no tiene `projVuln`.

Comparación de las cajas de ataque:

| Movimiento | `y_center` | `half_h` | **Fondo (y−h)** | Otras cajas |
|---|---:|---:|---:|---|
| Malin LDM 167 | 20 | 40 | **−20** | solo ataque |
| Kim 194 (22D) | 8 | 16 | **−8** | ataque + `projVuln` + `counterVuln` |
| Kim 224 (candidato por timing) | 32 | 32 | **0** | solo ataque |
| Shen LDM 220 | 28 | 56 | **−28** | ataque + `projVuln` |
| Malin `j.E` 161–166 | 34 | 12 | **+22** | solo ataque |

El patrón que sí comparten los OTG conocidos es **geométrico**: la caja de
ataque **llega al suelo** (`y_center − half_h <= 0`), mientras que el `j.E`
se queda 22 px por encima. Eso permite solaparse con un rival caído. No es una
prueba por sí solo (muchos golpes bajos también llegan al suelo), pero es un
filtro mucho mejor que el payload E.

Además:

- El payload `09 01 00 08` **no** está en Kim 194 (su extra es
  `0800001e1d200000160001030040`) y sí está en Kim 224 y en `j.E`. Confirma
  que el payload E no es el OTG.
- `projVuln` explica la negación de proyectiles de Kim; Malin 167 no lo tiene.
- `counterVuln`/ausencia de cajas vulnerables explican la invulnerabilidad de
  piernas; la ventana exacta F7–27 sigue pendiente de runtime.
- **Predicción:** Shen 220 tiene fondo −28, así que por geometría **debería**
  poder conectar OTG. Si el setup existe, esta es la prueba que falta.

## Kensou `2141236E`: LDM de creación, no de caja directa

Kensou (`0042_0013.UNI`) tiene su LDM en **`actionID 204`** (Sec4 129). La
secuencia es distinta a Malin/Kim:

- `A034(3,0)`, `A001(182)`, **`A093(1)`**, `A010`, `A029`, `A01B(65535,4)`,
  `A028`, `A029`, **`A003(3,0,4,0,0,1)`**, **`A037(210,3,1,4)`**, `A01A`,
  `A028`, `A001(183)`, `A029`, `A01A(0,1)`, `A028`, `A05C`.
- Las animaciones propias 182/183 **no tienen caja de ataque** (solo
  `counterVuln`/`vulnerable`). El golpe no está ahí: `A003` crea un objeto y
  `A037(210,…)` dispara el proyectil; la acción 210 encadena **cinco `A003`**
  (los proyectiles en línea).
- `A093(1)` está recuperado en C: hace `u16[target+0x488] |= 1`. Es el
  **flag de absorb/invulnerabilidad** tras conectar; encaja con tu “invul
  durante la animación de absorb + 9F de recovery”.
- `A037` (`0x8C09C844`, 218 líneas emitidas) sigue **sin C**; es la pieza que
  decidiría la animación/caja del proyectil y, por tanto, el OTG.

Por eso Kensou **no comparte** la geometría directa de Malin/Kim: su OTG
depende de un objeto creado, no de una caja en la animación del LDM. Tampoco
comparte el payload `09 01 00 08` (sus extras son `0x11`/`0x0`).

### Raw vs cancelada

En el sidecar, 204 es la entrada del LDM; 205/206 son continuaciones y 210 es
la creadora de proyectiles. No aparece una segunda entrada Sec4 con `A093` ni
con la misma secuencia, así que **la diferencia raw/cancelada no se puede
separar solo con el sidecar**: puede ser la misma acción 204 con distinto
`prevstateno`/estado de absorb, o una entrada que aún no está identificada.
Si sabes si la versión cancelada usa otro `actionID`, lo cruzo; si no, hay que
trazar la entrada en runtime.

## Whip `421P`: tercera confirmación de la geometría

Whip (`0038_0011.UNI`) tiene el candidato **`actionID 199`** (Sec4 123,
anim 144/145), que encaja con 23 startup / 7 active / low hit / OTG:

- Sec4 123 = `A001(144), A029, A01C(65535,1,0), A028, A001(145), A029,
  A01A(0,1), A028, A05C`.
- El ataque está en el registro 5 de la animación 144: caja
  `y=14, half_h=28` → **fondo −14** (llega al suelo).
- `A01C(65535,1,0)` es el candidato para la **negación de proyectiles**
  F23–37; Whip y Kim 194 lo tienen, Malin 167 no.
- El payload E `09 01 00 08` **no** está; su extra es
  `0001000062f607010048` y `xflags=0x8034`.

## Silber `236236B/D`: control interno de dos golpes

Silber (`0076_0024.UNI`) tiene el super en el par **204/205**
(Sec4 130/131, anims 170/172/174 y 171/173/175). El par encaja con B/D:
204 tiene 9 frames activos (2+3+4) y 205 tiene 11 (2+3+6); la diferencia
relativa es la que diste (6+4 vs 6+6). El startup estático es 47/50 porque
incluye el superpause; el “24*/28*” de la tabla es el arranque útil.

Lo importante es que **el mismo super contiene el control positivo y el
negativo**:

- **Primer golpe (overhead):** caja `y=24, half_h=18` → fondo **+6**; no llega
  al suelo. Lleva `xflags=0x8000` + extra `28010008`.
- **Segundo golpe (falling/impacto):** caja `y=12/8, half_h=18/16` → fondo
  **−6/−8**; sí llega al suelo. No lleva el extra del primero.
- El primer golpe tiene `counterVuln`; el segundo solo ataque.
- `A01C` aparece en el par (invalidez F1-23/F1-27), igual que en Kim/Whip.

Es la mejor evidencia hasta ahora: **dentro del mismo movimiento**, el golpe
que no llega al suelo no es OTG y el que sí llega es el que permite okizeme.
El payload `0x8000`/`28010008` está en el primer golpe (overhead, no OTG), así
que tampoco es el marcador.

## Duck King `OTG 2C` (Shocking Ball)

Duck (`0020_0008.UNI`) no tiene una acción con 5/30 exactos. Las dos que mejor
encajan con “especial que avanza mientras pega” son el par **208/209**
(Sec4 134/135), y hay una tercera candidata, **234** (Sec4 161), con la huella
de caja más parecida a Malin.

| Acción | Anims | Arranque/activo estático | Primer golpe | Fondo | Ops |
|---|---|---:|---|---:|---|
| **208** | 183/184 | 30 / 25 | anim 183 r3, t=30, 4F | **−6** | `A014(2,3,10,5)` (avance) + multi-hit |
| **209** | 186/187/188 | 31 / 34 | anim 186 r2, t=31 y anim 187 r1, t=4 | **−6** | `A014`/`A015`; 5 golpes en 187 (t=4,10,18,23,33) |
| **234** | 208/209 | 21 / 7 | anim 208 r3, t=21, 4F | **−20** | `A01C(65535,1,0)`, sin `A014` |

- **208/209** es lo que describe la tabla: dos versiones del mismo especial
  (par B/D), multi-hit, con desplazamiento (`A014(2,3,10,5)` y `A015`) y un
  primer golpe bajo que llega al suelo. La anim 187 vuelve a golpear a los
  4 ticks de empezar, lo que explica que se pueda encadenar/crossup.
- **234** tiene una caja de `(x=20, y=20, half_w=60, half_h=40)` → fondo
  **−20**, `flags2=16391` y `box_id=0x6F`, es decir, **la misma firma de flags
  que Malin 167** (que también es `flags2=16391`, fondo −20). Es la huella OTG
  más fuerte de Duck, pero es una acción distinta y de un solo golpe; podría
  ser otra versión/super.
- La numeración de la wiki (5/30) no coincide con el arranque estático; el
  auditor mide 30/25 y 31/34. Sin el input exacto o el primer frame no se puede
  fijar el `actionID` solo con el sidecar. Si me dices si es un command normal
  (2C) o un especial con motion, lo cierro.

Ninguna de las tres lleva el payload E `09 01 00 08` en el golpe bajo
(208/209 no tienen extra; 234 lleva `8005000000f700003300`). Otra vez, el
payload no marca OTG.

### Síntesis de los OTG directos

| Movimiento | Startup/Active | Fondo de la caja | `A01C` | Payload E | OTG |
|---|---|---:|---|---|---|
| Malin LDM 167 | 5 / 2 | **−20** | no | sí | sí |
| Kim 22D 194 | 21 / 6 | **−8** | sí | no | sí |
| Whip 421P 199 | 23 / 7 | **−14** | sí | no | sí |
| Malin `j.E` 161–166 | 8 / 4 | **+22** | no | sí | no |
| Shen LDM 220 | 70 / 2 | **−28** | no | no | **sí (confirmado 09-nov)** |
| Silber 204/205, 1.er golpe | 24*/28* | **+6** | sí | no | no (overhead) |
| Silber 204/205, 2.º golpe | 24*/28* | **−6/−8** | sí | no | sí (okizeme) |
| Duck 208/209, 1.er golpe | 30/31 | **−6** | no | no | sí (candidato) |
| Duck 234 | 21 | **−20** | sí | no | sí (candidato) |
| Kensou LDM 204 | creación | (proyectil) | no | no | sí, vía objeto creado |

Los OTG directos comparten **fondo <= 0**; el no-OTG `j.E` queda **+22**. El
payload E no correlaciona con OTG (está en `j.E` y no en Kim/Whip). `A01C`
separa la negación de proyectiles (Kim/Whip) de Malin. Kensou queda fuera de
la tabla directa porque su OTG vive en un proyectil creado.

## Por qué el 2B (`actionID 93`) no hace OTG

La predicción geométrica es **necesaria pero no suficiente**, y el 2B es el
contraejemplo que lo demuestra. Sus cajas también llegan al suelo:

| Personaje (acción 93) | Caja | Fondo | `flags2` | `hbf` | `xflags` | `state` |
|---|---|---:|---:|---:|---|---:|
| Ash | y=4, h=8 | **−4** | 143 | 13 | 0 | 1 |
| Malin | y=4, h=8 | **−4** | 143 | 13 | 0 | 1 |
| Kim | y=4, h=8 | **−4** | 143 | 13 | `0x8000` | 1 |
| Whip | y=6, h=12 | **−6** | 143 | 7 | 0 | 17 |
| Duck | y=4, h=8 | **−4** | 143 | 13 | 0 | 1 |

Ningún campo del registro Sec10 es común a Malin 167, Kim 194, Whip 199,
Silber y Duck y esté ausente en el 2B: `flags2` (16391/132/7/135/68/0 vs 143),
`hitbox_flags` (1/15/1/13/3 vs 13), `xflags` (`0x8000`/`0xc020`/`0x8034`/
`0`/`0x11` vs `0`), `flags3` (272/512/256/768/256 vs 512) y `state`
(16/0/0/0/2/0 vs 1/17) no separan. Por tanto el OTG **no está en la caja**:
la caja que llega al suelo es la condición de alcance, y falta una segunda
condición de **permiso de golpear a un rival caído** (down-hit/juggle) que se
resuelve en la ruta de colisión/estado, no en Sec10.

Consecuencia para el modelo:

- **Condición A (necesaria):** la caja de ataque alcanza la hurtbox del rival
  caído (`y_center − half_h <= 0` y solape en x). Descarta el `j.E` (+22).
- **Condición B (necesaria):** el golpe tiene permiso para conectar con el
  estado down. El 2B tiene A pero no B.
- **OTG = A ∧ B.** Malin/Kim/Whip/Silber/Duck tienen ambas; Shen 220 tiene A
  y B sigue pendiente de runtime.

## `visual_param` es el índice de ataque, no un parámetro visual

Al buscar B apareció un enlace que faltaba: el byte +0 de cada caja
(`visual_param` en el sidecar) **es el índice del registro de ataque** en la
Sec3 del personaje, no un parámetro de dibujo. Se verifica con la traza de
daño ya documentada:

- Ash `actionID 91` (5B) tiene `visual_param = 6`.
- La traza imprime `record_index=6 category=0`.
- La Sec3 secuencia 0, registro 6, byte +3 = `07`; y `base = 7` es justo el
  daño base medido. La ruta `uni_combat_scaled_parameter` lee ese byte.

Los índices de los OTG quedan así: Malin 167 → **31**, Kim 194 → **37**,
Whip 199 → **42**, Silber 204/205 → **47/48**, Shen 220 → **55**, Duck
208/209 → **58**, Duck 234 → **54**. El 2B es **11** en todos los personajes
(por eso todas las ligeras comparten el mismo registro de daño/stun).

Esto da el sitio correcto donde seguir buscando B, pero los 18 bytes visibles
de ese registro son daño/stun (base, escalados, campos con signo), no un flag
de down-hit. El permiso sigue en la ruta de colisión/estado (Sec17 / tabla
externa por `actionID`), que no está volcada en el sidecar.

## Setup manual para probar el OTG (09-nov)

Setup listo para que lo pruebes en ventana:

```bash
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/shen-otg-charged-qcf.toml
```

- P1 = Shen Woo (punto y líder). P2 = Malin (punto, quieta: no CPU).
- Ambos lados humanos; reloj sostenido en 99 y 3 minutos de sesión para
  repetir el setup.
- **Todas las barras**: 336 en el stock de DM/LDM (3 barras) y 224 en el
  skill/tag bar, repuestos cada 10 s. Es una intervención de host explícita
  (`resource_controls`), no una partida limpia.
- Controles P1: flechas + `Z`=A, `A`=B, `X`=C, `S`=D, `C`=E.
  P2: `I/K/J/L` + `U`=A, `O`=B, `P`=C, `N`=D, `M`=E.
- Secuencia a probar: `236+P` **mantenido hasta el final** (knockdown grande),
  y después el LDM raw. Si P2 sigue en el suelo y su vida/stun cambia con el
  LDM, hay OTG.
- Resultado en `artifacts/versus/<marca>/events.ndjson`: cada frame trae
  `fighters[].action`, `health`, `stun` y `y`. Buscar una bajada de `health`
  de P2 mientras su `action` sigue siendo de caída/suelo.

Nota de tiempo: la caja del LDM aparece en el frame 70 de la acción 220
(1,17 s). Si el superpause congela también el contador de knockdown, el tiempo
efectivo consumido es menor y el setup puede entrar; si no, el LDM llegará
tarde. Esa es exactamente la duda que resuelve la prueba.

Verificación del 09-nov: el escenario llega a `ready` en el frame 5878, corre
300/300 frames y aplica los dos `resource_override` (`before [0,10]` →
`after [336,224]` en P1 y P2). El `boot timeout` anterior era el cartucho sin
cargar por `KOFXI_DECRYPTED_DIR`; ver
[offline-versus.md](../../recomp/offline-versus.md). Las muestras del versus
salen como eventos `sample` (no `frame`); `scripts/analyze_otg_run.py` acepta
ambos.

## Buff de daño y nerf de resistencia

El port MUGEN deja `var(30)=200` al terminar el raw (y `205/200` en las
canceladas), pero `var(30)` se usa para **selección de IA/movimiento**, no para
daño ni defensa. El port **no implementa** el buff de daño ni el nerf de
resistencia al stun; por tanto no es evidencia de esas mecánicas.

En UNI no hay un campo mapeado para “buff de daño durante N frames” ni para
“stun resistance”. `A072` sigue sin recuperar y sus operandos
`(0, 1280, 0)` son un candidato a timer/flag, pero **no está demostrado** que
1280 sea una duración (1280 frames ≈ 21 s; también podría ser una máscara o un
índice). No se promueve.

## Lo que sí podemos afirmar

1. La diferencia raw vs cancelada **existe en el port** y encaja con tu
   descripción: el raw tiene 12 elementos de animación antes del pause; las
   canceladas, 1.
2. La acción UNI 220 es la versión raw de 70 frames; su caja de ataque está en
   el registro 16.
3. El port no modela OTG ni el buff/nerf; no se puede usar como oráculo para
   esas tres características.
4. **El OTG de la acción 220 está confirmado en runtime el 09-nov** con el
   escenario manual: dos golpes con P2 en la acción 351 (down) y en el suelo
   (frames 1941 y 2797). Ver
   [`shen-otg-confirmed-2026-11-09.md`](shen-otg-confirmed-2026-11-09.md).

## Trial controlado que falta

Para responder de verdad hacen falta estas mediciones en runtime:

1. **OTG: hecho el 09-nov.** P2 en 351 (down) y en el suelo; el LDM conectó y
   lo pasó a 371 (nuevo knockdown) en dos intentos. Ver
   [`shen-otg-confirmed-2026-11-09.md`](shen-otg-confirmed-2026-11-09.md).
2. **Buff:** medir el daño de un normal antes y después del LDM durante la
   ventana del buff; repetir a distintos tiempos para estimar N.
3. **Nerf de stun:** medir el stun que recibe Shen antes y después del LDM con
   el mismo golpe; comparar la diferencia.

La entrada exacta del LDM en KOF XI no está confirmada; el comando MUGEN
`~D,D,D,c` es solo una pista del port. El trial debe usar la entrada real o
forzar la acción 220 de forma explícita y registrar que fue una intervención.

## Continuidad del hilo OTG

Este informe es el ancla del hilo. La cadena de commits es:

| Commit | Aporte |
|---|---|
| `6944c38` | Kim 22D (`194`) y la geometría de caja frente a Malin |
| `e1f0cf6` | Kensou LDM (`204`): OTG por proyectil creado |
| `16f99d1` | Whip 421P (`199`): tercera confirmación de la geometría |
| `58fdcbd` | Silber 236236B/D (`204/205`): control interno de dos golpes |
| `7da893e` | Duck 2C (`208/209`, `234`), el 2B como contraejemplo y `visual_param` como índice de ataque |
| `bb53d3b` | Escenario manual `shen-otg-charged-qcf.toml` y `scripts/analyze_otg_run.py` |
| `c046005` | Confirmación runtime de Shen 220 + evidencia extraída + analizador de KO |

Estado del modelo: **OTG = caja que llega al suelo ∧ permiso de golpear
caído**. La condición A está confirmada; la B sigue sin localizar en el
sidecar (no está en `flags2`, `hbf`, `xflags`, `flags3`, `state` ni en el
payload E). El candidato para B es la ruta de colisión/estado (Sec17 o la
tabla externa por `actionID`).

Protocolo para cuando hagas el experimento:

1. Ejecutar el escenario y guardar `events.ndjson`, `scenario.json`, una
   captura de pantalla y los números de frame.
2. Si P2 pierde vida mientras sigue en la acción de caída/suelo, **OTG
   confirmado**: anotar el frame exacto, la acción de P2 y el frame de P1;
   promover la fila de Shen 220 en la síntesis y actualizar el plan maestro.
3. Si no conecta, distinguir tres causas antes de descartar: (a) P2 ya se
   estaba levantando (comparar su `action` a los 70 frames del LDM), (b) el
   LDM pasó de largo por distancia, (c) el superpause no congeló el contador
   de knockdown.
4. Si el arranque vuelve a dar `boot timeout`, mirar `stderr.txt`: un
   `kofxi cart: ... no se puede abrir ...; sin cartucho` significa que falta
   `KOFXI_DECRYPTED_DIR` (el binario de Docker hornea `/work/...`). El launcher
   ya lo defecta a `<repo>/decrypted`; en un binario viejo, exportarlo a mano.
   Si el cartucho sí carga, registrar el frame y la escena y probar el mismo
   TOML en modo ventana. El escenario y el modelo no cambian.

El puerto MUGEN sigue siendo solo checklist semántico; `mugen/` queda sin
versionar a propósito y su procedencia está en
`docs/research/mugen-files-provenance-2026-11-09.json`.

## Artefactos

- UNI Shen: `docs/research/uni-mapped/0008_0002.UNI.mapped.json`
  (acción 220, Sec4 145, anim 176).
- MUGEN Shen: `mugen/Shen/Shen.cmd` (`BAKU`), `Shen-H.cns`
  (`Statedef 3000/3050/3051`), `Shen.air` (acciones 3000/3050/3051).
- Handler `A072`: `0x8C09C2F8` / `uni_script_a072`; sin implementación C.
