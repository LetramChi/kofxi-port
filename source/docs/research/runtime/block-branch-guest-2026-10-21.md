# La rama de bloqueo del guest, mapeada (21-oct-2026)

> Complementa [`damage-formula-runtime-2026-10-21.md`](damage-formula-runtime-2026-10-21.md),
> que corrige la lectura de la nota de bloqueo. Aquí se deja **mapeada la
> rama que el guest usa para bloquear**, que hasta ahora no se había
> alcanzado ni una sola vez en el arnés.

## 1. Dónde está la rama

El resolvedor de combate es `0x8C0A55A4` y el **modo va en `r5`**:

| modo | rama | qué hace |
|---:|---|---|
| 0 | `0x8C0A5636` | golpe: lee el campo 11 del registro del atacante y lo acumula |
| 1 | `0x8C0A57A4` | **bloqueo**: lee el campo 11 y lo acumula **dividido por 4** |
| 2 | `0x8C0A58CA` | otro caso |
| otro | `0x8C0A5996` | el resto |

El modo 1 se llama desde `0x8C0ADD6C` (`mov #1,r5` justo antes del `jsr`), y
esa llamada sólo se alcanza si se cumplen **dos** condiciones:

```text
0x8c0add0c: r4 = actor
0x8c0add0e: jsr 0x8C0A4A78      ; comprobación de estado
0x8c0add14: r4 = actor
0x8c0add16: jsr 0x8C0A4B16      ; -> 1 si (actor[1176] & 1) != 0
0x8c0add1c: exts.b r0,r0
0x8c0add1e: tst r0,r0
0x8c0add20: bt 0x8c0add64        ; si no -> camino de golpe (modo 0)

0x8c0add22: r0 = actor
0x8c0add24: r1 = 140
0x8c0add26: r0 = byte(actor+140) ; el byte de flags
0x8c0add2a: tst #128,r0          ; bit 7
0x8c0add2c: bt 0x8c0add58        ; bit 7 puesto -> camino de bloqueo (modo 1)
0x8c0add2e: ... actor[140] &= 0x7F   ; si no, se limpia el bit
```

O sea: **para bloquear hacen falta `actor[1176] & 1` y el bit 7 de
`actor[140]`**, que es la marca de "el defensor está en guarda". El bit 7 lo
pone el propio camino de bloqueo (`0x8C0ADD58`: `actor[140] |= 0x80`) y lo
limpia el camino de golpe (`0x8C0ADD2E`).

## 2. Qué calcula el modo 1

La rama de bloqueo (`0x8C0A57A4`) lee el **campo 11** (byte 10, el
"campo 0x0B") del registro del atacante y lo divide por 4 con redondeo:

```text
0x8c0a57a4: mov #11,r6
0x8c0a57ae: jsr 0x8C0BCFEE        ; leer el campo 11 del registro
0x8c0a57b4: mov.w r0,@(30,r15)    ; frame+30 = el valor
0x8c0a57c2: add #3,r0
0x8c0a57c4: shar r0
0x8c0a57c6: shar r0              ; (v + 3) >> 2
0x8c0a57c8: mov.w r0,@(30,r15)
```

y lo suma al mismo acumulador que usa el modo 0
(`[frame+44+1244] += valor`).

El modo 0, en cambio, suma el campo 11 **sin dividir**
(`0x8c0a564c: r2 = word(r8); r2 += r0; word(r8) = r2`, con `r0` = el valor
leído).

**Predicción para el blockstun**: el bloqueo acumula `(campo 0x0B + 3) >> 2`.
No se ha podido comprobar en runtime porque la rama no se alcanza (§3).

## 3. Por qué el arnés no llega

Con `KOFXI_UNI_OBJECT_TRACE_OFFSET=140` (traza de escrituras a `actor+140`)
y con el observador de lecturas sobre el mismo byte:

| escenario | escrituras de `actor[140]` | alguna con bit 7 | resultado |
|---|---:|---|---|
| libre | 6 (siempre `0 → 0`) | no | golpe, modo 0 |
| defensor con `left` | 6 | no | golpe, modo 0 |
| defensor con `right` | 5 | no | golpe, modo 0 |
| IA apagada + 8 direcciones | 6 | no | golpe, modo 0 |

Las escrituras de ese byte salen de `0x8C0AB16C`, `0x8C0AAF54`,
`0x8C0AD9DC`, `0x8C0AF37A` y `0x8C0AFBC6`, y **todas escriben 0**: la marca de
guarda no la pone nadie en estos escenarios.

Los lectores del byte sí son varios y se leen cada frame (`0x8C084716`,
`0x8C084808`, `0x8C08E87C`, `0x8C08E8D4`, `0x8C08EFDC`, `0x8C09926A`), así que
el byte es un byte de estado general del actor, no un campo exclusivo del
bloqueo.

Además, con el defensor manteniendo atrás, la reacción sigue siendo la de
golpe (acción 305) y el medidor de guardia no se mueve.

## 4. Lo que falta

- **Qué pone el bit 7** de `actor[140]`: ningún escritor del byte lo hace en
  los escenarios probados. La ruta que lo pone (el estado de guarda del
  personaje) no se ha identificado, y con el actor del defensor en el lado
  derecho de la pantalla, mantener atrás lo hace *caminar* hacia el rincón.
- **El otro precondition**, `actor[1176] & 1`: no se ha medido su valor en
  los escenarios de golpe.
- La **predicción del blockstun** (`(campo 0x0B + 3) >> 2`) queda sin
  comprobar, y el **daño de bloqueo** (el modo 1 no pasa por
  `uni_combat_compute_damage_effect`) sigue sin medir.

## Nota de método

La estructura de la rama es una lectura del SH-4 descompilado
(`build/recomp/games/kofxi/gen/kofxi_part_*.cpp`); el hecho de que el modo
sea 0 y que la marca de guarda no se ponga es una medida de runtime del
recomp, no del original.
