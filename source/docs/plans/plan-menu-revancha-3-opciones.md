# Menú de revancha de 3 opciones (13-nov-2026)

**Origen:** la revancha de [`plan-rematch-rapido.md`](plan-rematch-rapido.md) y el prototipo
de [`rematch-ko-entry-2026-11-12.md`](../research/runtime/rematch-ko-entry-2026-11-12.md).
El usuario quiere un menú **minimalista** en la determinación del ganador, con **ambos
jugadores** decidiendo entre **tres** opciones (A rematch, B order select, C continuar),
timeout de **6 s** y default a continuar. Este documento fija el diseño y las fases; no es
una implementación completa todavía.

**Snapshot del prototipo (13-nov-2026):** el comportamiento **tal como funciona
hoy**, con sus límites y puntos no cerrados, está congelado en
[`rematch-cheat-estado-actual-2026-11-13.md`](../research/runtime/rematch-cheat-estado-actual-2026-11-13.md).
La lógica actual no es la especificación final; el usuario hará una
especificación desde cero.

**Corrección de alcance (13-nov):** el curso normal **no es** el character select en lo
medido. En versus, tras `0x0308` se va a `0x0302` (order select) y luego a `0x0303`; en
arcade, `0x0308 → 0x030A` (new challenger) `→ 0x0302 → 0x0303`. El character select
(`0x0301`) es una escena aparte y no se ha confirmado dentro de ese curso normal. Por eso
la opción C es «seguir el curso normal del juego», no «character select». Si en el flujo
real de una partida de dos humanos el curso normal pasa por `0x0301`, C lo hará; hay que
medirlo (§3.7).

**Estado del prototipo actual (host, headless):**

| Pieza | Estado |
|---|---|
| Disparo en la entrada de `0x0308` con snapshot inicial | **Funciona**; revancha en el sitio, escena `0x03020303` |
| Loser-only: A+Start = revancha | **Funciona**; P1 (ganador) solo no dispara |
| Loser-only: B+Start = order select | **Funciona**; va a `0x0302` y vuelve a `0x0303` |
| Draw/derrota por `0x0304`/`0x0306` con A+Start | **Funciona**; el draw por tiempo se reinicia en el sitio |
| Prompt de una línea dibujado por el host | Código añadido; **no validado visualmente** aquí (build sin ventana) |
| Votación P1/P2, 3 opciones, timeout 6 s, créditos | **Hecho (M1, lógica, headless)**; ver §2.6 |
| Hold del router y extensión por moneda | **Hecho (M1.1)**; el default sin votos aún sale en el router; ver §2.7 |
| Consumo de ficha y contadores de victoria/puntuación | **Hecho (M1.2, 13-nov)**; ficha 1→0 persistente y `team+0x64`/`0x9C` conservados; ver §2.8 |
| Menú solo en 2P | **Hecho (M1.2)**; en arcade 1P el lado 2 es CPU (`human=2`) y no se abre; el ganador sigue el run normal; ver §2.8 |
| C por defecto en 2P | **Aclarado**; C llama al router original, sin forzar `CONTINUE?` ni `GAME OVER`; es el recorrido normal del juego; ver §2.8 |
| Random select en revancha | **Limitación declarada**; A/B fijan los personajes ya resueltos y no re-tiran el random; ver §2.8 |
| Menú gráfico centrado (3 líneas) | **Aparte** (M-GUI), para hacerlo más simpático después |
| Parche Atomiswave | **Diseño** (M4/M5), sin ROM ni hardware |

## 1. Experiencia y mapeo de botones

El menú aparece en la pantalla de determinación del ganador **solo si los dos
lados son humanos** (2P). En arcade de un jugador el lado 2 es CPU y el menú no
se abre: el juego sigue su recorrido normal. En un KO normal la ventana natural
está en `0x0308`; en un draw/derrota 2P que el router manda directo a `0x0304`/
`0x0306`, se muestra en la entrada de esa escena. En ambos casos:

- Se ve durante **6 s (360 frames)**, con cuenta atrás.
- **Ambos jugadores** ven el menú y pueden votar.
- Cada jugador ve su voto actual y el del otro.
- Si nadie vota en 6 s, se sigue el curso normal.
- Un jugador puede cambiar su voto mientras el menú siga abierto.

Mapeo propuesto (minimalista, sin combinaciones):

| Botón | Opción | Prioridad |
|---|---|---:|
| **A** | Revancha: mismo equipo, mismo orden, mismo líder, mismos colores | 1 |
| **B** | Order select: mismo equipo, cambiar orden/líder | 2 |
| **C** | Seguir el curso normal del juego (winquote/new challenger/etapa) | 0 |

No se usan D/E. El mapeo de la base actual todavía es A+Start/B+Start; el menú completo
pasa a botones simples para que ambos jugadores puedan votar sin ambigüedad. Es una
decisión a confirmar (§7).

**Sobre cambiar personajes:** el order select medido (`0x0302`) reordena el mismo equipo;
no cambia personajes. El cambio de personajes vive en el character select (`0x0301`), que
es una escena distinta. Si existe un «random select», estará en esa escena, no en order
select. Por eso B no promete cambiar personajes; C sí puede hacerlo si el curso normal del
juego pasa por `0x0301`. Hay que verificarlo (§3.7) antes de prometerlo.

## 2. Votación y resolución

### 2.1 Votos por jugador

- Cada jugador tiene un voto: `none`, `rematch`, `order`, `continue`.
- Solo cuenta una **pulsación nueva** (flanco de bajada del pad activo a nivel bajo)
  después de abrir el menú; mantener un botón desde antes no vota.
- Si un jugador pulsa varias opciones, vale la **última** pulsación.
- `none` es abstención, no un voto a favor de continuar.

### 2.2 Regla de conflicto

El usuario dio el caso: «si el perdedor elige rematch pero el ganador elige order
select, se iría al order select». Se aplica la regla de **máximo nivel de reinicio**:

```text
order select (2) > rematch (1) > continue (0)
```

| P1 | P2 | Resultado |
|---|---|---|
| rematch | order | order |
| rematch | continue | rematch |
| order | continue | order |
| rematch | none | rematch (al vencer el tiempo) |
| order | none | order (al vencer el tiempo) |
| continue | continue | continue |
| none | none | continue (timeout) |

Consecuencias:

- El ganador puede **escalar** a order select aunque el perdedor pida revancha.
- El ganador **no puede negarse** a una revancha votando continue: el máximo da
  rematch. Si se quiere que el ganador pueda rechazar, hay que cambiar la regla
  (§7); la propuesta actual prioriza que el perdedor siempre pueda pedir revancha.
- Si los dos votan lo mismo, se resuelve en cuanto ambos han votado.

### 2.3 Resolución y timeout

- **Resolución temprana:** cuando ambos jugadores ya tienen un voto, se aplica la
  regla de máximo y se ejecuta sin esperar los 6 s.
- **Un solo voto:** si solo un jugador votó, se espera al timeout para dar tiempo
  al otro; al vencer, se aplica el voto existente (p. ej. rematch).
- **Timeout sin votos:** se sigue el curso normal.
- **Timeout con un voto:** se aplica el voto (no se descarta).
- La cuenta atrás se muestra en el overlay; el default es siempre «seguir».

### 2.4 Draw

En un draw no hay un único perdedor. El menú se ofrece a los dos y la regla de máximo
se aplica igual. Si el draw llega por `0x0304`/`0x0306`, la entrada de esa escena es el
punto de menú; si llega por `0x0308`, se usa el punto normal. El estado de equipo puede
estar ya borrado en `0x0306`, así que la revancha/order select reponen el **snapshot
inicial** guardado al entrar al combate, no el bloque de equipo actual.

### 2.5 Créditos / fichas

En arcade, el perdedor necesita una ficha para seguir jugando. Hay que comprobarlo antes
de ofrecer A/B y consumir una ficha al elegir rematch u order select; C (continuar) no
consume nada.

**Medido y resuelto (13-nov, M1.2):** con una ficha insertada, los u16 de
`0x8C369660`, `0x8C369662` y `0x8C369664` suben 1; con dos fichas, 2. El continue
del juego (moneda + START en `CONTINUE?`) los decrementa **junto con su fuente**
`0x8C38C542`/`0x8C38C544`/`0x8C38C546` y los bytes `0x8C369657..0x8C36965A`.
Si solo se decrementan los u16, el gestor `fn_8c0d4784` los repone desde la fuente
en el frame siguiente. El menú ahora decrementa ambas capas al aceptar A/B; C no
consume ficha. Ver §2.8 y la evidencia
[`rematch-menu-observaciones-2026-11-13.md`](../research/runtime/rematch-menu-observaciones-2026-11-13.md).

Sigue sin localizarse el **flag real de free play** (`COIN SETTINGS → GAME MODE
FREE PLAY`). El gate `0x8C369E19` vale `0x7F` por defecto, así que su bit
`CONT.SERVICE` no sirve como señal directa; por ahora se usan
`KOFXI_REMATCH_FREE_PLAY` y el flag de debug `QUICK FREE`. En versus de dos
humanos los tres contadores se comportan como un crédito compartido: la moneda
los sube a los tres y el continue los baja a los tres.

La puerta **lee y muestra** el crédito del perdedor y no ofrece A/B si es 0. En
training/versus sin monedas se puede optar por no exigir ficha, pero debe quedar
explícito en el modo.

Propuesta de UI: si el perdedor no tiene ficha, el menú muestra
`P2 NO CREDIT  C CONTINUE` y A/B no responden. En un draw se muestra el crédito de cada
lado y solo puede elegir A/B el lado que tenga ficha; C sigue disponible.

#### 2.5.1 Moneda con el menú abierto, freeplay y créditos

Estados del menú:

| Estado | A/B | C | Texto |
|---|---|---|---|
| Free play | sí | sí | `FREE PLAY` |
| Créditos > 0 | sí | sí | `CREDIT N` |
| Créditos = 0 | no | sí | `NO CREDIT - INSERT COIN` |

Comportamiento propuesto:

- Al abrir el menú se lee el contador del perdedor (o el de cada lado en un draw).
- Si el contador es 0, A/B se ignoran; C sigue disponible.
- Si entra una moneda y el contador pasa de **0 a >0** con el menú abierto:
  - se **reinicia la ventana a 6 s** (no se acumula),
  - se habilitan A/B para ese lado,
  - el prompt pasa a `CREDIT 1`,
  - se registra el cambio en la traza.
- Solo la transición 0→positivo reinicia; una moneda con crédito ya >0 no alarga
  (decisión a confirmar).
- **Free play**: si el ajuste `COIN SETTINGS → GAME MODE FREE PLAY` está activo,
  A/B están siempre disponibles; no se exige moneda ni se reinicia la ventana.
- **Draw**: cada lado necesita su ficha para votar A/B. Una moneda en el lado que
  estaba a 0 reinicia la ventana y habilita a ese lado.
- **Requisito técnico:** para reiniciar la ventana después de los ~532 frames del
  router, el menú debe **retener** el router. Eso depende de **M1.1** (callback por
  frame/hold). Sin M1.1, la extensión solo funciona si la moneda entra antes del
  router; si entra después, el juego ya siguió el curso normal.

**Puntos débiles a verificar antes de darlo por bueno:**

1. **¿Los contadores son créditos restantes o monedas acumuladas?** Resuelto:
   son créditos restantes; el continue los decrementa junto con su fuente
   (§2.5/§2.8). El gate ya no depende de una hipótesis.
2. **¿Dónde está el flag de free play?** Pendiente; la flash guarda
   `SXA_CREDIT_CONF`/`SXA_CREDIT`/`SXA_COIN_NUM`. Hay que localizar la variable
   que lee el juego y confirmar que salta la regla de ficha.
3. **¿El juego acepta monedas durante la pantalla de ganador?** Medido: sí; una
   moneda con el menú abierto pasa el contador 0→1 y reinicia la ventana (M1.1).
4. **¿Qué pasa si la moneda entra después de los 6 s?** Solo es viable si M1.1
   retiene el router; si no, el default ya se ejecutó.
5. **¿La moneda del ganador también alarga?** En un KO normal, solo debería contar
   la del perdedor. En un draw, la del lado que la necesita. Confirmar con pruebas
   de chute 1P/2P.
6. **¿Múltiples monedas?** Solo la primera 0→positivo reinicia; las siguientes no
   alargan (propuesta). Si se quiere acumular tiempo, hay que decidir el tope.

**Pruebas propuestas (M2):**

| # | Prueba | Criterio |
|---|---|---|
| T1 | Abrir con 0 fichas, meter moneda a los 3 s | contador 0→1, ventana reiniciada, A/B habilitados |
| T2 | Abrir con 1 ficha | A/B disponibles desde el inicio |
| T3 | Free play activo | A/B sin moneda; el prompt dice `FREE PLAY` |
| T4 | Elegir rematch/order con ficha | confirmar si el contador decrementa |
| T5 | Meter moneda a los 7 s | solo funciona con M1.1/hold del router |
| T6 | Moneda en el chute del ganador y en draw | no alarga al perdedor; en draw solo al lado correspondiente |

### 2.6 Estado M1 (lógica, 13-nov-2026)

Implementado en `recomp/devices/kofxi_rematch.cpp` y probado en headless con el
escenario de KO rápido y `recomp/scenarios/rematch-menu-votes.toml`. El tick de
`kofxi::rematch_menu_vblank` lee los pads una vez por vblank,
detecta flancos y actualiza votos/timeout; la ejecución se hace en la tarea de
`0x0308` (`0x8C0D1F20`) o en el router (`0x8C0CDB98`).

| Caso | Entrada | Resultado |
|---|---|---|
| P2 A (rematch) + P1 C (continuar) | `menu task-0308 p1=CON p2=REM final=REM creditos=1/1` | revancha en el sitio (`0x0303`, reloj 99) |
| P2 B (order) + P1 C | `menu task-0308 p1=CON p2=ORD final=ORD` | `0x0302` (order select) |
| P1 C + P2 C | `menu task-0308 p1=CON p2=CON final=CON` | sigue el curso normal (`0x0308 → 0x0302`) |
| Sin votos | `menu router-0308 p1=--- p2=--- final=---` | sigue el curso normal |
| Créditos 0 (override de diagnóstico) | `menu router-0308 p1=CON p2=--- final=CON creditos=0/0` | A/B ignorados; solo continuar |

**Timing:** cuando ambos votan, la tarea ejecuta la elección en el acto (~20 frames
tras la apertura). Si solo vota uno o nadie vota, el timeout de 360 frames marca la
decisión, pero la ejecución **cae en el router natural** (~532 frames, ≈8,9 s) porque
la tarea de winpose deja de llamarse antes. El default es correcto; la transición
del default no ocurre exactamente a los 6 s. Para cerrar esa diferencia hace falta
un callback por frame que viva hasta los 360 (M1.1/M-GUI).

**Fichas:** el gate usa `0x8C369660`/`0x8C369662`; el override
`KOFXI_REMATCH_CREDIT_OVERRIDE=0` permitió probar el caso sin ficha sin tocar los
contadores del juego. El decremento real se confirmó y se implementó en M1.2
(§2.8).

**Prompt:** durante M1 se usa una línea de diagnóstico con votos/cuenta atrás; el
menú gráfico centrado es M-GUI y no se ha hecho.

### 2.7 Estado M1.1: hold del router y moneda (13-nov-2026)

El router `0x8C0CDB98` **se vuelve a llamar cada frame**. Si el menú está activo
y no está resuelto, el override lo retiene (`router hold`) y la escena se queda en
`0x0308`; esto es lo que permite esperar a una moneda después del timeout. Cuando
se resuelve, se ejecuta la opción o se llama al router original.

| Caso | Traza | Resultado |
|---|---|---|
| Sin votos, sin moneda | `menu router-0308 p1=--- p2=--- final=---` | curso normal (transición en el router ~532) |
| Moneda 0→1 después del timeout (frame 1400) | `moneda 0->positivo, ventana reiniciada (1/1)` | ventana reiniciada; P2 A + P1 C → rematch |
| Sin votos + moneda a los 1400 | `router hold 1..120` y luego `menu router-0308 ... final=---` | espera hasta el timeout extendido y sigue el curso normal |
| Free play (`KOFXI_REMATCH_FREE_PLAY=1` o `QUICK FREE`) | `menu open ... freeplay=1` | A/B sin ficha → rematch |
| Fichas 0 (`KOFXI_REMATCH_CREDIT_BASE=1`) | `creditos=0/0`, P2 A ignorado | solo C → curso normal |

Escenario de la moneda después del timeout:
`recomp/scenarios/rematch-menu-coin-extend.toml` (usar
`KOFXI_REMATCH_CREDIT_BASE=1` porque el driver inserta una moneda al arrancar).

**Límites:**

- El **default sin votos** se decide a los 360 frames, pero la transición sigue
  ocurriendo en el router (~532 frames), porque el router es el primer callback
  guest seguro y no hay otro que viva hasta 360. La extensión por moneda sí se
  respeta porque el router se retiene.
- Los votos se congelan a los 360 (si no hay extensión); un voto posterior no
  cambia la decisión.
- `COIN SETTINGS → GAME MODE FREE PLAY` real todavía no está localizado; el gate
  usa `KOFXI_REMATCH_FREE_PLAY` y el flag de debug `QUICK FREE` como candidatos.
- El decremento real de fichas al elegir rematch/order se confirmó en M1.2
  (§2.8): se descuentan las copias y la fuente, y el valor no se repone.

### 2.8 Observaciones de la prueba en ventana (13-nov-2026, M1.2)

El usuario probó la build de macOS y reportó cuatro cosas: (1) las fichas no se
gastaban; (2) los wins no se contaban; (3) si ambos elegían C se iba a
`GAME OVER`; (4) con personajes random la revancha no los recalculaba. Medido en
headless y corregido:

**Fichas.** Los u16 `0x8C369660`/`0x8C369662`/`0x8C369664` no son la fuente: el
gestor `fn_8c0d4784` los reescribe cada frame desde `0x8C38C542`/`0x8C38C544`/
`0x8C38C546` (copiados por `fn_8c0f6f24`). El continue del juego, con una moneda
insertada, decrementa **las dos copias y la fuente** (medido 1→0; con dos monedas
2→1) y además limpia los bytes `0x8C369657..0x8C36965A`. El menú ahora hace lo
mismo al aceptar A/B. Sin tocar la fuente, el gestor reponía la ficha en el frame
siguiente; con el cambio, la traza muestra `ficha consumida (1/1 -> 0/0)` y el
valor sigue en 0. C no consume ficha: el continue del juego la consume cuando el
jugador pulsa START en `CONTINUE?`.

**Wins y puntuación.** El cierre de combate actualiza `team+0x64` (contador de
victorias, medido en versus: 0→1 en `0x0308`) y `team+0x9C` (puntuación de
arcade: 157 400→309 000). El snapshot previo al combate los restauraba a 0 al
hacer rematch. `restore_team_snapshot` ahora copia esos campos del bloque vivo
antes de restaurar y los repone después; verificado: wins 1 se mantiene tras la
revancha y la puntuación 309 000 tras el order select.

**C, 2P y `GAME OVER`.** El menú es **solo para dos jugadores**. En arcade de un
jugador el lado 2 tiene `team+0x5A == 2` (CPU); el menú no se abre (`handler-0308
sin menu (1P/CPU) human=1/2`) y el recorrido del ganador sigue exactamente como
sin el hack. Si el menú ya se ofreció en `0x0308`, tampoco se repite el prompt en
`0x0304`/`0x0306` (`menu_seen=1`).

Con dos jugadores, si el perdedor no vota, a los 6 s se aplica **C por defecto**.
C no fuerza `CONTINUE?` ni `GAME OVER`: llama al router original, que es el
recorrido normal del juego (en versus medido, `0x0308 → 0x0302`; en una partida
de arcade de dos jugadores, el ganador sigue su run como sin el hack). El
`CONTINUE?` de 1P sigue existiendo en el juego original, pero ya no lo provoca
nuestro menú porque en 1P el menú no aparece.

**Random select.** A/B restauran el equipo ya resuelto en el snapshot; no se
vuelve a tirar el random. Es coherente con «mismos personajes» de A y con «mismo
equipo» de B, pero se documenta como limitación: si se quiere re-tirar, hay que
guardar la marca de random de `0x0301` y localizar su tirada, que sigue sin
medirse. C solo se aplica en 2P y sigue el router original; en versus va a
`0x0302`, y en arcade 1P el menú ni siquiera aparece.

Evidencia y comandos:
[`rematch-menu-observaciones-2026-11-13.md`](../research/runtime/rematch-menu-observaciones-2026-11-13.md).

## 3. Implementación en el recomp (host)

### 3.1 Estado

En `recomp/devices/kofxi_rematch.cpp`:

```text
struct RematchMenu {
  bool active;
  bool resolved;
  std::uint64_t start_frame;
  std::uint16_t prev_raw[2];
  unsigned votes[2];      // none/rematch/order/continue
  unsigned credits[2];    // copia para la UI
};
```

- `start_frame` sale del contador de vblank (`sys.spg.frames()`), no de `Ctx.cycles`.
- El estado vive en el host; no toca RAM del guest, salvo leer los contadores de fichas.

### 3.2 Puntos de gancho

| Punto | Uso |
|---|---|
| `0x8C0CA038` (entrada natural al combate) | snapshot de los dos bloques de equipo + `rematch_save_order` |
| `0x8C0D1E14` (entrada real de `0x0308` del KO) | abrir menú, llamar al handler original para mostrar la pantalla de ganador |
| `0x8C0CDB98` (router de resultado) | retener la transición mientras el menú está activo; al resolver, ejecutar la opción o dejar pasar el router original |
| `0x8C0D3754` / `0x8C0D73F8` (`0x0304`/`0x0306`) | menú para draw/derrota que no pasa por `0x0308` |
| `0x8C0950CC` (escritor de escena) | limpiar el overlay al salir de las escenas de menú |
| `0x8C369660` / `0x8C369662` / `0x8C369664` | lectura de créditos; fuente en `0x8C38C54x` (ver §2.8) |

La vía segura para ejecutar una opción es un callback del guest (router, handler o tarea
de la escena), no el vblank. La base actual ya llama a `begin_same_order`/`begin_reselect`
desde esos callbacks y funciona.

### 3.3 Tick del menú

`kofxi::rematch_menu_vblank(frame, memory)` se llama desde el vblank de
`boot_main` (no desde `apply_cheats`, para no arrastrar los símbolos guest al
binario de tests). Allí se puede:

1. Leer los dos words crudos.
2. Detectar flancos nuevos de A/B/C por jugador.
3. Actualizar votos.
4. Actualizar el overlay (cuenta atrás, votos y fichas).
5. Marcar `resolved` si ambos votaron o venció el timeout de 360 frames.

La **ejecución** de la opción se hace en el siguiente callback seguro. El router natural
de `0x0308` llega a ~532 frames (≈8,9 s), más tarde que los 6 s pedidos. Para resolver a
los 360 hace falta un callback por frame de la escena:

- tarea de `0x0308` (`0x8C0D1F20` / `0x8C0D7498` en la traza);
- tarea de `0x0304` (`0x8C0D3AA8`);
- otra función de frame de la escena de resultado.

Si no se encuentra un callback seguro, la primera versión puede resolver en el router
natural y documentar que la ventana es ~8,9 s, no 6 s; o extender el timer de `0x0308`
(`0x8C3695D2`, valor 150) para acercarlo. La meta es 360 frames.

### 3.4 Overlay (M-GUI, aparte)

**M1 implementa solo la lógica**: votos, timeout, prioridad y fichas. El menú
gráfico centrado de 3 líneas queda como fase aparte **M-GUI** para hacerlo más
simpático; durante M1 basta un prompt de diagnóstico de una línea o solo la traza.

El host ya tiene `dream::render::draw_text` y el sink `set_rematch_overlay_sink`.
En M-GUI se amplía el sink a un texto con `\n` y `draw_rematch_overlay` dibuja una
línea por `\n`. Diseño mínimo, centrado:

```text
REMATCH MENU   6
P1: REMATCH   P2: ORDER
A REMATCH  B ORDER  C CONTINUE
```

- `6` es la cuenta atrás en segundos.
- Si un jugador no votó: `P1: ---`.
- Si no hay ficha: `P1: NO CREDIT`.
- Si el estado es draw: `DRAW` en la primera línea.
- No usa RAM del guest ni espacio del ejecutable; solo la build con ventana.

**Coste de usar la fuente del test menu en ROM:** en el host es gratis. En ROM hay que
localizar la rutina de texto/fuente del test menu y medir cuánto código arrastra; un menú
centrado de tres líneas puede costar ~500–1000 bytes entre fuente, posicionamiento y
dibujo. Es aceptable si la cueva de debug tiene ~6 KB y no se toca la lógica del juego,
pero hay que medirlo antes de prometerlo. Alternativa mínima: texto con sprites/tiles
existentes o, en la primera versión ROM, solo lógica con hold-to-choose y sin dibujo.

### 3.5 Ejecución de cada opción

- **A rematch:** `begin_same_order` (snapshot, reset v6, escena `0x0302`, `0x8C0CA038`).
  Consumir ficha del perdedor (copias y fuente, §2.8).
- **B order select:** `begin_reselect` (snapshot, reset, `0x8C0699BC` → `0x0302`).
  Consumir ficha si corresponde (copias y fuente, §2.8). No cambia personajes por sí solo.
- **C continuar (solo 2P):** liberar la transición y ejecutar el handler/router
  original (`0x8C0CDB98` en `0x0308`, o el handler de `0x0304`/`0x0306`). No
  consume ficha y no fuerza `CONTINUE?`/`GAME OVER`: es el recorrido del juego.
- **Draw:** mismas opciones; el crédito se exige al lado que vota A/B.

### 3.6 Character select / curso normal

No es una opción del menú. C deja que el juego siga su curso. Antes de prometer que C
permite cambiar personajes hay que medir si el flujo normal de una partida de dos humanos
pasa por `0x0301` y si allí existe random select. En lo medido, el curso normal va a
`0x0302` (order select), no a `0x0301`.

### 3.7 Verificación pendiente del flujo normal

- Repetir una partida de dos humanos/arcade y anotar la cadena exacta tras `0x0308`.
- Confirmar si el nuevo jugador elige personajes en `0x0301` antes de `0x030A`/`0x0302`.
- Confirmar si el order select permite random select o cambio de personajes (hipótesis:
  no; solo orden/líder).
- ~~Confirmar el contador de fichas y su decremento en continue.~~ Hecho en §2.8.

## 4. Implementación en el parche Atomiswave

### 4.1 Ganchos y flujo

```text
entrada natural 0x8C0CA038
  -> copia snapshot (2 * 0x1F8 bytes) a RAM reservada
  -> sigue el combate

0x8C0D1E14 (0x0308) / 0x8C0D3754 / 0x8C0D73F8 (draw/derrota)
  -> abre menú (estado + timer 360)
  -> llama al handler original para que se vea la pantalla
  -> el stub de frame lee pads/fichas y actualiza votos

0x8C0CDB98 (router) o tarea de la escena
  -> si el menú está activo, no deja pasar la transición
  -> al resolver:
       rematch  -> restaurar snapshot, reset vida/reloj/medidor, escena 0x0302,
                   llamar 0x8C0CA038
       order    -> restaurar snapshot, limpiar líder, llamar 0x8C0699BC
       continue -> ejecutar el handler/router original
```

El snapshot se toma **al entrar al combate natural**, no en el order select ni en el KO.
El SAVE del parche v10 en `0x8C069A22` mide `00FFFFFF` y no sirve para esto.

### 4.2 Memoria y espacio

| Dato | Bytes | Dónde |
|---|---:|---|
| Snapshot de equipos | 1008 (2 × 0x1F8) | RAM libre/BSS; se puede comprimir a ~100 si hace falta |
| Estado del menú (votos, timer, pads, flags, fichas) | ~40 | RAM libre/BSS |
| Copy/restore snapshot | ~100 B de código | cueva |
| Gate + edge detection + votos + fichas | ~200 B | cueva |
| Transiciones rematch/order | ~200 B | cueva |
| Menú dibujado | ~500–1000 B | cueva, según el método |
| **Total estimado** | **~1–1,5 KB de código + ~1 KB de datos** | cueva de debug (~6 KB candidatos) |

La cueva no está aceptada: hay que verificar que las superposiciones de debug
(`SEQ DISP`, pantalla de herramientas, etc.) no tengan referencias vivas. El snapshot
puede vivir en BSS si el CRT la pone a cero; el estado del menú también.

### 4.3 Dibujo del menú en ROM

Tres opciones, de menos a más código:

1. **Sin dibujo (hold-to-choose):** el menú existe como lógica y el jugador mantiene
   A/B/C antes de la transición. Es lo mínimo, pero no cumple «menú visible».
2. **Texto con la fuente del juego:** localizar la rutina de texto del test menu o del
   HUD y dibujar tres líneas. Es la opción preferida si la rutina es reutilizable y la
   cueva alcanza.
3. **Overlay de sprites/tiles:** etiquetas o barras de color con sprites existentes.

La primera versión ROM debería ser (1) para validar lógica; (2) es el objetivo del menú
visible. El host ya valida la lógica y el overlay; no gasta ROM.

### 4.4 Timer de 6 s

- 360 frames a 60 Hz.
- En ROM, un `u16` en RAM libre que decrece por frame; al llegar a 0 se aplica el
  default (continuar).
- El router natural de `0x0308` llega a ~532 frames. Para 360 hace falta el callback
  por frame de la tarea de la escena; si no se encuentra, se documenta la ventana
  natural o se extiende/ajusta el timer de `0x0308`.

## 5. Fases

| Fase | Qué | Salida / aceptación |
|---|---|---|
| **M0 (hecho)** | Loser-only A/B en `0x0308`, draw A en `0x0304`/`0x0306`, snapshot, overlay base | Revancha y order select probados en headless; draw probado |
| **M1 (hecho)** | **Solo lógica**: 3 opciones, votos P1/P2, edge detection, timeout 360, lectura/gate de fichas | Revancha/order/continue y prioridad probados en headless; gate de ficha con override |
| **M1.1 (hecho para hold/extensión)** | Router retenido; moneda 0→1 reinicia la ventana; el default sin votos sigue saliendo en el router (~532) | Hold probado; T5 con moneda después del timeout probado |
| **M1.2 (hecho)** | Menú solo con dos jugadores; consumo de ficha persistente (copias + fuente); wins `team+0x64` y puntuación `team+0x9C` conservados; sin prompt duplicado en `0x0304`/`0x0306` | 1P arcade sin menú (`human=1/2`, `handler-0308 sin menu`); ficha 1→0; wins 1; puntuación 309 000; `menu_seen=1` |
| **M-GUI (bloqueado en este entorno)** | Menú gráfico centrado de 3 líneas; este host no tiene sesión gráfica ni herramientas de compilación C++ ([informe de prerrequisitos](../research/runtime/rematch-menu-mgui-prereq-2026-11-14.md)) | Menú legible y simpático; no cambia la lógica de M1 |
| **M2** | Curso normal (`0x0301`/random select, re-tirada de random), flag real de free play y T1–T6 restantes | C documentado; free play confirmado; decisión sobre re-tirar random |
| **M3** | Menú de 6 s en draw/derrota (`0x0304`/`0x0306`) | Draw con ambos jugadores, timeout y opciones |
| **M4** | ROM: snapshot, gate, transiciones, sin dibujo | Arranca y cambia de escena en recomp/Flycast; sin faults |
| **M5** | ROM: menú visible con fuente/sprites | Menú legible, inputs, sin corrupción; hardware |

## 6. Referencias

- Prototipo y evidencia: [`rematch-ko-entry-2026-11-12.md`](../research/runtime/rematch-ko-entry-2026-11-12.md).
- Observaciones de la prueba en ventana y M1.2:
  [`rematch-menu-observaciones-2026-11-13.md`](../research/runtime/rematch-menu-observaciones-2026-11-13.md).
- Plan general: [`plan-rematch-rapido.md`](plan-rematch-rapido.md).
- Flujo de escenas/resultado: [`f4-ai-match-remaining-2026-10-11.md`](../research/f4-ai-match-remaining-2026-10-11.md)
  §2.3–2.6; pantallas finales: [`f5-final-screens-2026-10-11.md`](../research/runtime/f5-final-screens-2026-10-11.md).
- Secuencia/entrada: `fn_8c0ca038`, `fn_8c0ca0c8`, `fn_8c0cca80`, `fn_8c0ccaa0`,
  `fn_8c0ca158`; snapshot: `combat_start_snapshot` en `recomp/devices/kofxi_rematch.cpp`.
- Fichas: copias `0x8C369660`/`0x8C369662`/`0x8C369664`, fuente
  `0x8C38C542`/`0x8C38C544`/`0x8C38C546`; decremento y continue medidos (§2.8).

## 7. Decisiones pendientes

1. **Regla de conflicto:** ¿máximo nivel (propuesta) o el ganador puede rechazar la
   revancha con continue? La propuesta da al perdedor derecho a revancha.
2. **Botones:** A/B/C simples (propuesta) o mantener combinaciones tipo A+Start/B+Start.
3. **Resolución temprana:** resolver al segundo voto (propuesta) o esperar siempre los
   6 s.
4. **Fichas:** ¿se exige ficha solo en arcade o también en versus? El decremento ya
   está confirmado y el menú consume al elegir rematch/order; queda decidir el modo.
5. **Moneda con el menú abierto:** ¿solo la primera moneda 0→positivo reinicia la
   ventana, o cada moneda acumula tiempo? Propuesta: solo 0→positivo, sin acumular.
6. **Free play:** ¿el flag `GAME MODE FREE PLAY` salta toda la regla? Hay que localizar
   la variable y confirmarlo.
7. **Curso normal:** ¿el flujo real de dos humanos pasa por character select? En lo
   medido no; si se confirma que sí, C cubre el cambio de personajes.
8. **Menú ROM:** fuente del juego, sprites o hold-to-choose en la primera versión.
9. **Draw:** ¿mismo menú y mismas prioridades que en un KO? Propuesta: sí, sin perdedor
   único y con ficha por lado.
