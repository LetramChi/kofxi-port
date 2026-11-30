# MUGEN Ash/Shen/Oswald vs UNI: inventario cruzado (09-nov-2026)

**Alcance:** usar tres ports MUGEN de Ash, Shen Woo y Oswald como **checklist
semántico** para localizar categorías que aún no estén mapeadas en los sidecars
UNI. No son datos originales de KOF XI, no se importan valores y no acreditan
gameplay. El resumen reproducible está en
[`uni-mugen-crosscheck-2026-11-09.json`](uni-mugen-crosscheck-2026-11-09.json),
generado con `scripts/analyze_mugen_characters.py`.

## Fuentes

| Personaje | Port | Autor / fecha | Archivos |
|---|---|---|---|
| Ash | `mugen/Ash-KOFXI` | ikaruga, 2014 | `.cmd`, `.cns` (Const/Ash/N/S/H/2-3/helper/config/common), `.air`, `.sff`, `.snd` |
| Shen | `mugen/Shen` | jin, 2009 | `.cmd`, `.cns` (Shen/N/S/H/2-3/common1), `.air`, `.sff`, `.snd` |
| Oswald | `mugen/oswald_ai` | ahuron, 2000 | `.cmd`, `.cns` (XI/XI2/common1), `.air`, `.sff`, `.snd` |

Son conversiones MUGEN (1.0 y 2002) con sistemas propios (AI, helpers, estados
extra). Se leen solo como estructura: nombres, comandos, estados, controladores,
HitDefs, animaciones y cajas.

Los 63 archivos (20,8 MB) no se commitean: son contenido de terceros y no
hacen falta para reproducir el análisis. Su identidad queda en
[`mugen-files-provenance-2026-11-09.json`](mugen-files-provenance-2026-11-09.json)
(ruta, tamaño y SHA-256).

## Volumen MUGEN

| Dato | Ash | Shen | Oswald |
|---|---:|---:|---:|
| Definiciones `[Command]` | 66 | 95 | 51 |
| Bloques `ChangeState` en `Statedef -1` | 132 | 126 | 42 |
| Comandos únicos referenciados | 22 | 25 | 27 |
| `Statedef` | 89 | 88 | 107 |
| Controladores `HitDef` | 47 | 56 | 48 |
| Líneas `trigger*` | 1 923 | 1 496 | 499 |
| Acciones AIR | 265 | 171 | 231 |
| Frames AIR | 1 893 | 1 395 | 1 675 |
| Acciones con `Clsn1` (ataque) | 39 | 45 | 45 |
| Acciones con `Clsn2` (daño) | 118 | 138 | 151 |
| Cajas `Clsn1` | 53 | 173 | 94 |
| Cajas `Clsn2` | 1 083 | 1 580 | 1 644 |
| Sprites SFF | 159 | 106 | no parseado¹ |
| Sonidos SND | 140 | 57 | 81 |

¹ `Oswald_XI.sff` usa una variante de cabecera que el lector mínimo no
interpreta; no afecta al resto del inventario.

### Patrones de comando

| Clase | Ash | Shen | Oswald |
|---|---:|---:|---:|
| QCF | 5 | 8 | 5 |
| QCB | 0 | 6 | 6 |
| DP | 3 | 3 | 1 |
| RDP | 0 | 0 | 1 |
| Mantener (`/`) | 38 | 19 | 20 |
| Soltar (`~`) | 9 | 14 | 13 |
| Cualquier inicio (`$`) | 48 | 19 | 21 |
| Simultáneo (`+`) | 3 | 0 | 1 |
| Multi-botón | 4 | 7 | 9 |

Los tres usan la misma gramática MUGEN: secuencias con `,`, ventanas `time`,
`~` para soltar, `/` para mantener, `$` para aceptar cualquier inicio y `+`
para pulsaciones simultáneas. Ash concentra comandos de doble QCF
(`~D,DF,F,D,DF,F,…`); Shen alterna QCF/QCB/DP y cargas; Oswald tiene comandos
largos con carga (`~40$B,F,B,F,c`) y nombres propios (`JOKER`, `SHDC`, `Q`, `K`).

## Volumen UNI (sidecars)

| Dato | Ash `0004_0000` | Oswald `0006_0001` | Shen `0008_0002` |
|---|---:|---:|---:|
| Entradas Sec4 | 213 | 212 | 213 |
| Acciones `action_dispatch` | 642 | 642 | 642 |
| Animaciones Sec10 | 580 | 636 | 573 |
| Registros Sec10 | 4 316 | 5 234 | 4 051 |
| Cajas Sec10 | 1 251 | 1 152 | 1 284 |
| Descriptores Sec11 | 893 | 833 | 590 |
| Tiles Sec22 | 40 421 | 33 316 | 31 067 |
| Filas `combat_frame_data` | 642 | sin analizar | sin analizar |

Tipos de caja UNI en los tres: `vulnerable`, `guard`, `attack`,
`counterVuln`, `projVuln`, `dummy`. MUGEN solo aporta `Clsn1`/`Clsn2`, así que
**no puede validar** las cajas de guarda, contraataque o proyectil; sí puede
contrastar frames de ataque y de vulnerabilidad.

## Comunalidades de comportamiento

1. **Máquina de estados estándar MUGEN.** Los tres usan los estados base
   (`0` idle, `5/6` salto, `10/11` aire, `20/21/22` caminar, `40/41/42`
   agachado, `100/101/105` carrera/backdash, `700/710` daño/guardia) y estados
   propios en `1000+` para especiales y supers.
2. **Despacho por `Statedef -1`.** El comando se evalúa en orden y dispara un
   `ChangeState`; después el estado usa `ChangeAnim`, `VelSet`, `HitDef`,
   `PlaySnd`, `Explod`/`Helper` y transiciones. Es el mismo patrón en los tres.
3. **Vocabulario HitDef común.** `attr`, `damage`, `guardflag`, `hitflag`,
   `pausetime`, `ground.velocity`, `air.velocity`, `ground.hittime`,
   `air.hittime`, `guard.velocity`, `priority`, `sparkno`, `hitsound`,
   `guardsound`, `fall`, `fall.recover`, `juggle`, `p1stateno`, `p2stateno`,
   `p1facing`, `p2facing`. Las diferencias son de énfasis: Shen añade
   `envshake` y `superpause`; Oswald añade `down.velocity`, `down.hittime` y
   `nochainid`; Ash añade `palfx`.
4. **Animación por cajas.** Las acciones de ataque tienen `Clsn1`; las de
   recibir daño, `Clsn2`; muchas tienen ambas. Ash/Shen/Oswald tienen 39/45/45
   acciones con caja de ataque, pero UNI tiene 260/307/252 cajas de ataque en
   Sec10: el detalle por frame y los proyectiles/efectos no son comparables
   uno a uno.
5. **Constantes de movimiento.** Ash: walk 2.8, run 6.0, jump −9.5, yaccel .60;
   Shen: walk 2.2, run 6.6, jump −9, yaccel .55; Oswald: walk 2.4, run 5.61,
   jump −11.6, yaccel .60, altura 102 y `attack.dist` 320. Son valores del port,
   no del original, pero dan órdenes de magnitud para buscar en UNI.

## Qué puede faltar en UNI: checklist

### 1. Gramática de entrada y prioridad
MUGEN separa **nombre de comando**, **patrón**, **ventana `time`** y **orden de
evaluación** de los `Statedef -1`. En UNI, Sec4/Sec5 tienen tablas de acciones y
despacho, pero el sidecar no expone un mapa `comando → acción` con la ventana y
la prioridad. Los `.cmd` son un corpus concreto para probar el parser de
entrada y etiquetar `action_dispatch` (642 acciones). **No** hay que importar
los comandos: sirven para verificar qué campos de Sec5/Sec4 faltan.

### 2. Propiedades de golpe
`combat_frame_data` de Ash tiene 642 filas, pero solo **2** con `hit_damage`,
**0** con `block_damage`, **0** con `hitstun`, **0** con `blockstun` y **1** con
`cancel_flags`. Los HitDefs MUGEN enumeran las categorías que habría que buscar
en Sec4/Sec18: `guardflag`, `hitflag`, `attr`, `priority`, `pausetime`,
`guard.pausetime`, `ground/air hittime`, `guard.hittime`, `fall`, `juggle`,
`hitonce`, `kill`, `p1/p2 stateno`, `p1/p2 facing`, `forcestand`, `yaccel`,
`sparkno`, `hitsound`, `guardsound`, `envshake`, `palfx`, `numhits`,
`nochainid`, `down.velocity`, `down.hittime`, `cornerpush`.

### 3. Constantes de personaje
MUGEN expone `[Data]`, `[Size]`, `[Velocity]` y `[Movement]` con vida, ataque,
defensa, tamaños, walk/run/jump/airjump, fricción y `yaccel`. Los sidecars UNI
tienen Sec2/Sec3/Sec17/Sec18 con estructura, pero no una semántica confirmada
para esas constantes. Es un buen lugar para buscar los valores flotantes/fijos
de velocidad y altura.

### 4. Condiciones de cancelación y transición
MUGEN tiene 1 923/1 496/499 triggers y 32/31/10 `ChangeState` en estados. UNI
tiene Sec1 (30/57/32 registros) y Sec4 (212–213 entradas), pero el sidecar no
declara todas las condiciones de cancelación ni los destinos. Los triggers
MUGEN sirven para enumerar clases de condición (estado, distancia, contacto,
tiempo, recursos) que habría que localizar en Sec1/Sec4.

### 5. Efectos, helpers y proyectiles
Controladores MUGEN observados: `Explod` (32/40/6), `Helper` (23/0/0),
`AfterImage` (16/9/12), `SuperPause` (0/7/0), `EnvShake`, `Palfx`, `Projectile`
y `TargetBind`. Hay que cruzar el censo de opcodes Sec4 (`A0xx`) y Sec6–Sec9 con
esas categorías para ver qué creación/efecto falta en el mapeo semántico. No se
puede concluir que UNI no los tenga: solo que el sidecar no los nombra.

### 6. Sonidos
`PlaySnd` aparece 104/145/104 veces. UNI no tiene todavía una correlación
acción→clip ADX; los IDs MUGEN por estado son una hipótesis para ordenar la
búsqueda, no una prueba.

### 7. Cajas
MUGEN solo tiene `Clsn1` (ataque) y `Clsn2` (daño). UNI tiene seis tipos. MUGEN
puede validar frames de ataque/vulnerabilidad, pero no guarda, contraataque ni
proyectil. No sirve para reducir el modelo de cajas de UNI.

## Límites

- Los ports son fan-made y pueden tener valores, estados y sistemas inventados;
  no son el ROM original ni una referencia de aceptación.
- El parser es estructural y byte-oriented; los nombres japoneses se leen como
  mojibake y no se usan para afirmar semántica.
- No se ejecutó ningún MUGEN ni se modificó ningún `.UNI`; no hay prueba runtime.
- Los conteos no son porcentajes de juego terminado.

### Intersección y diferencias

- **HitDef:** 30 atributos comunes de 62 vistos; Ash aporta `palfx` y
  `guard.*`; Shen `envshake`/`fall.animtype`; Oswald `down.*` y `nochainid`.
- **Controladores comunes:** `afterimage`, `assertspecial`, `changeanim`,
  `changestate`, `explod`, `hitdef`, `nothitby`, `playsnd`, `varset`,
  `velset`.
- **Específicos:** Ash `helper`, `lifeadd`, `parentvarset`, `poweradd`,
  `statetypeset`, `turn`, `varadd`; Shen `ctrlset`, `posadd`, `posset`,
  `superpause`, `width`; Oswald `bgpalfx`, `envcolor`, `screenbound`,
  `varrandom`.

## Crosswalk comando → estado → animación → HitDef

Se resolvió la cadena de cada bloque `Statedef -1` contra su `Statedef`, el
primer `ChangeAnim`/`anim`, la acción AIR y el primer `HitDef` del estado. La
cobertura es un **límite inferior**: algunos estados tienen el HitDef en otro
controlador o en un estado auxiliar.

| Cobertura | Ash | Shen | Oswald |
|---|---:|---:|---:|
| `ChangeState` en `Statedef -1` | 132 | 126 | 42 |
| Resuelven a `Statedef` | 117 | 113 | 42 |
| Con animación | 111 | 107 | 42 |
| Con `HitDef` en el estado | 77 | 26 | 13 |
| Con acción AIR | 111 | 107 | 42 |
| Con caja de ataque (`Clsn1`) | 76 | 73 | 29 |

Ejemplos de cadenas completas (el daño es una fórmula MUGEN, no el valor
original):

| Personaje | Comando | Estado | Anim | Frames | Tiempo | `Clsn1` | Daño / `attr` |
|---|---|---:|---:|---:|---:|---:|---|
| Ash | `x` + abajo | 200 | 200 | 8 | 15 | 1 | `~8/7`, `S,NA` |
| Ash | `x` | 300 | 300 | 12 | 51 | 1 | `~13/11`, `S,NA` |
| Ash | `x` en aire | 600 | 600 | 5 | 14 | 1 | `~8/7`, `A,NA` |
| Ash | QCB→DP + `x` | 1200 | 1200 | 29 | 59 | 3 | `6`, `S,SA` |
| Ash | doble QCF + `y` | 3100 | 3100 | 35 | 115 | 6 | `~9/7`, `S,HA` |
| Shen | `x` + abajo | 200 | 200 | 5 | 13 | 1 | `23`, `S,NA` |
| Shen | `b` + abajo | 240 | 240 | 12 | 27 | 19 | `80`, `A,NA` |
| Shen | `y` en aire | 610 | 610 | 10 | 32 | 2 | `72`, `A,NA` |
| Oswald | `x` + abajo | 200 | 200 | 6 | 16 | 2 | `36+var(8)*18`, `S,NA` |
| Oswald | `b` + abajo | 440 | 440 | 14 | 55 | 4 | `45+var(8)*18`, `C,NA` |
| Oswald | `y` en aire | 610 | 610 | 11 | 39 | 3 | `89+var(8)*36`, `A,NA` |

### Los IDs no son los de UNI

Se comparó cada acción AIR MUGEN con la animación UNI del **mismo `anim_id`**:

| Personaje | Acciones MUGEN | Mismo ID en UNI | Frames exactos | Frames ±2 |
|---|---:|---:|---:|---:|
| Ash | 265 | 45 | 6 | 4 |
| Shen | 171 | 43 | 7 | 5 |
| Oswald | 231 | 68 | 7 | 1 |

Conclusión: los puertos **no conservan los IDs de animación de UNI** más allá
de una minoría de acciones base. Por tanto, el crosswalk no puede ser
`anim_id ↔ anim_id`; tiene que ser semántico (comando/status/HitDef) y, como
mucho, por huella (frames, duración, patrón de cajas). Los estados estándar
(200/300/600/…) sí son útiles para ordenar las acciones, pero no para asignar
`action_id` de UNI.

### Huella de duración: las animaciones base sí aguantan

Se comparó la **secuencia exacta de duraciones por frame** de cada acción AIR
con la de cada animación Sec10:

| Personaje | Secuencias exactas | Única | Ambiguas | Anclas únicas |
|---|---:|---:|---:|---|
| Ash | 32 | 8 | 24 | `0→0`, `20→1`, `21→2`, `11→21`, `160→366`, `5300→56` |
| Shen | 32 | 1 | 31 | `3005→671` |
| Oswald | 49 | 2 | 47 | `1400→128`, `1410→478` |

Las coincidencias fuertes son las **acciones base** (idle, walk, jump), donde
el port y UNI comparten ritmo; los especiales casi siempre quedan ambiguos o
sin candidato. Es la primera evidencia de un puente parcial: no sirve para
mapear todo el moveset, pero sí para anclar las animaciones base y validar el
modelo de duración de Sec10.

## Patrones de timing y daño

El sidecar de Ash tiene 90 filas con timing `candidate-static-hitbox` y nombres
de normales. Estas 11 son las que tienen nombre y cadena `action_id → Sec4 →
Sec10`:

| Normal | Startup | Active | Recovery | Daño |
|---|---:|---:|---:|---:|
| 5A (far) | 4 | 4 | 6 | — |
| 2A (crouch A) | 4 | 2 | 5 | — |
| 5B (close) | 8 | 3 | 14 | **6** |
| 5B (far) | 9 | 7 | 5 | — |
| 2B (crouch B) | 4 | 2 | 8 | — |
| 5C (close) | 5 | 2 | 16 | — |
| 5C (far) | 9 | 2 | 16 | — |
| 2C (crouch C) | 8 | 4 | 19 | — |
| 5D (close) | 5 | 3 | 19 | — |
| 5D (far) | 15 | 6 | 12 | — |
| 2D (crouch D) | 11 | 4 | 16 | — |

Hay una curva coherente: las ligeras arrancan en 4 y recuperan en 5–6; las
pesadas suben a 8–15 de startup y 12–19 de recovery; las activas van de 2 a 7.
El único daño confirmado es 5B close = 6 (golpe controlado 112→106). El resto
sigue en `unknown`.

Frente a eso, los ports MUGEN dan:

- normales: startup mediano 2–3, activas 1–2, recovery 2–5;
- especiales: activas 1–17;
- supers: activas hasta 26.

Los valores absolutos **no son comparables**: el port está re-timingado y sus
normales son bastante más rápidas que las de UNI (startup mediano 2–3 frente a
8; recovery 2–5 frente a 14). Por tanto, MUGEN no sirve para rellenar el timing
de UNI. Lo que sí aporta es el **orden relativo** (ligeras < pesadas; supers
multi-hit con más frames activos) y la lista de atributos que acompañan al
golpe.

El daño MUGEN tampoco es una tabla limpia: Ash usa `var(6)`/`fvar(7)`, Shen y
Oswald usan `var(8)` y fórmulas de poder/EX. No hay un valor bruto que copiar.

### Candidatos recomp que el sidecar no promueve

`scripts/build_ash_frame_data_matrix.py` conserva ensayos recomp con
`hit_damage`/`hitstun`/`blockstun`. El sidecar los deja en `unknown` porque no
son originales, pero ya dibujan una escalera coherente:

| Normal | Startup/Active/Recovery | Hit | Hitstun | Block | Estado |
|---|---|---:|---:|---:|---|
| 5A close (88) | 6/3/5 | 3 | 5 | 3 | candidate-recomp |
| 5A far (89) | 4/4/6 | 6 | 8 | 5 | candidate-recomp |
| 5B close (91) | 8/3/14 | **6** | **8** | — | hit/stun confirmed; block unknown |
| 5B far (92) | 9/7/5 | 8 | 8 | 5 | candidate-recomp |
| 5C close (94) | 5/2/16 | 11 | 13 | 9 | candidate-recomp |
| 5C far (95) | 9/2/16 | — | — | 10 | solo bloqueo, candidate |
| 5D close (97) | 5/3/19 | 11 | 13 | 9 | candidate-recomp |
| 5D far (98) | 15/6/12 | — | — | 10 | solo bloqueo, candidate |

La escalera es clara: **daño 3 → 6 → 8 → 11**, **hitstun 5 → 8 → 13**,
**blockstun 3 → 5 → 9/10**; las pesadas añaden recovery (16–19) sin disparar
las activas (2–7). El único tramo **confirmed** es 5B close (6/8); el resto es
recomp y no debe promoverse a original sin un golpe controlado en el binario
original.

Nota de calidad: `RUNTIME_EVIDENCE` definía la clave `88` dos veces; Python se
quedaba con la última. Los valores 3/5/3 coinciden, pero se perdía la entrada
`confirmed-runtime`. Se eliminó el duplicado en el script; el sidecar aún no se
regeneró, así que 88 sigue en `unknown` hasta la próxima exportación.

**Conclusión:** el timing debe salir de las 90 filas UNI; el daño ya tiene una
escalera recomp utilizable como hipótesis, pero hay que (a) exportarla con
estado `candidate-recomp` en el sidecar y (b) confirmar los tramos que importen
con golpes controlados. MUGEN sirve para saber qué campos buscar, no para
sustituir la medición.

## Timing estático de los tres

El mismo auditor, sin evidencia runtime, aplicado a los tres UNI:

| Personaje | Acciones | Candidatas | Startup (mediana/min–max) | Active | Recovery |
|---|---:|---:|---|---|---|
| Ash | 642 | 90 | 8 / 0–38 | 5 | 11 / 0–64 |
| Oswald | 642 | 113 | 7 / 0–31 | 3 | **24 / 0–123** |
| Shen | 642 | 95 | 6 / 0–70 | 4 | 13 / 0–33 |

Se ve una diferencia real de cola: **Oswald** tiene más acciones con caja de
ataque y una recovery mucho más larga (hasta 123 frames), probablemente por
animaciones multiparte o de castigo. **Shen** tiene el startup más extremo
(70 frames en `actionID 220`), y Ash concentra sus outliers en throws y supers.

Outliers que conviene etiquetar primero:

| Personaje | actionID | Nombre / estado | Startup | Active | Recovery |
|---|---:|---|---:|---:|---:|
| Ash | 176 | throw C (hit) | 37 | 1 | 39 |
| Ash | 208 | 236236E (Germinal) | 38 | 2 | 64 |
| Oswald | 203 | sin clasificar | 13 | 5 | **123** |
| Oswald | 234 | sin clasificar | 13 | 5 | **123** |
| Oswald | 214 | sin clasificar | 3 | 15 | 49 |
| Shen | 220 | sin clasificar | **70** | 2 | 22 |

Son candidatos estáticos, no runtime. En Oswald y Shen los nombres están sin
clasificar, así que la prioridad es ponerles nombre (Sec4/Sec5 + traza) antes
de sacar conclusiones de gameplay. Aun así, la forma ya es informativa: las
colas largas no son ruido, se concentran en supers, throws, installs y
animaciones multiparte.

El JSON reproducible está en
[`uni-frame-data-timing-2026-11-09.json`](uni-frame-data-timing-2026-11-09.json).

## Estudios siguientes

1. **Emparejamiento por huella.** Ya existe la cadena MUGEN; falta cruzar
   frames/duración/patrón `Clsn1` con Sec10 y puntuar candidatos. No usar IDs
   como verdad: la coincidencia directa es minoritaria.
2. **Huella temporal de animaciones.** Frames, duración total, `Loopstart` y
   patrón `Clsn1/Clsn2` por acción; comparar con duraciones de Sec10 y con
   Sec17 para validar el modelo de timing.
3. **Tabla normalizada de HitDef.** Daño, pausas, hitstun/blockstun,
   velocidades, `fall/juggle`, `p1/p2stateno`; buscar patrones
   light/medium/heavy y contrastarlos con Sec4/Sec18. Los valores MUGEN son
   hipótesis, no verdad.
4. **Corpus para el parser de entrada.** Generar casos desde `.cmd` con ventana
   `time`, `~`, `/`, `$` y `+`; probar el parser de `uni.c` y ver si Sec5
   conserva la prioridad y el orden.
5. **Grafo de estados y cancelaciones.** Extraer `ChangeState`, `SelfState`,
   `TargetState` y triggers; comparar con Sec1/Sec4 y enumerar condiciones de
   cancelación que el sidecar no declara.
6. **Constantes de movimiento.** Buscar `walk/run/jump/airjump`, `yaccel`,
   fricción y alturas en Sec2/3/17/18 (float/fixed); confirmar dónde viven.
7. **Matriz de efectos.** `Explod`/`Helper`/`AfterImage`/`SuperPause`/
   `EnvShake` por personaje contra el censo de opcodes `A0xx` y Sec6–9.
8. **Sonidos.** `PlaySnd` por estado y categoría (hit/guard/voz) contra la tabla
   ADX; ordenar candidatos, sin afirmar correspondencia.
9. **Sprites y cajas.** Ejes/dimensiones del SFF contra descriptores Sec11 y
   tiles Sec22; validar el mapa de sprites y el sistema de coordenadas.
10. **Equivalentes entre personajes.** Agrupar QCF/QCB/DP/carga por personaje y
    comparar daño/tiempo; ver si UNI comparte categorías o plantillas.

## Siguiente paso recomendado

1. Usar los patrones de `.cmd` como corpus para etiquetar `action_dispatch` y
   comprobar si Sec5 conserva ventana/prioridad.
2. Auditar el vocabulario HitDef contra Sec4/Sec18, empezando por `guardflag`,
   `hitflag`, `pausetime`, `hittime` y `stateno`.
3. Buscar las constantes de `[Velocity]` en Sec2/3/17/18 para confirmar el mapa
   de movimiento.
4. Cruzar `PlaySnd` y `Explod/Helper` con el censo de opcodes y la tabla ADX.
