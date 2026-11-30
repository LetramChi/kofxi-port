# F4 · Qué cierra una ronda: reloj real, flag de Time Over, retirada de lado y política de resultado

Fecha: 2026-10-11. Continuación de `f4-ai-match-remaining-2026-10-11.md` (§1.bis) y `f4-ai-match-plan-2026-10-11.md` (§4-§5). El problema: **ni el reloj visible (`0x8C131E2C`, sostenido a cero) ni el contador de salud del punto activo** cierran la ronda; el KO sólo avanza el miembro si además **entra el golpe**. Este documento rastrea en el material ya presente en el repositorio qué decide cada final, y deja el experimento decisivo más barato para cada candidato.

Convención: direcciones guest y rutas `archivo:línea`. Lo no observado va marcado `[INFERENCE]`. Todas las direcciones citadas existen ya en el repo (código generado, C recuperado o docs); no se inventa ninguna.

---

## 0. Resumen en una tabla

| Pieza | Dirección / campo | Papel | Evidencia |
|---|---|---|---|
| Reloj real de ronda | `0x8C27CB78` (u16 segundos) | contador **verdadero**; el visible es una copia | `kofxi_part_09.cpp:64431-64572` |
| Sub-contador / recarga | `0x8C27CB7A` (u16), `0x8C27CB7C` (u16), `0x8C27CB80` (u16) | marca la cadencia; `0x8C27CB7C` sale del ajuste `0x8C369E10` | `kofxi_part_11.cpp:76380-76500` |
| Espejo visible | `0x8C131E2C` y `0x8C27CB7E` | copias **derivadas**, reescritas cada frame | `kofxi_part_09.cpp:64431,64504-64570` |
| Flag de fin por tiempo | bit `0x00040000` de `0x8C35BF24` | se activa al desbordar el reloj por debajo de 0 | `kofxi_part_09.cpp:64544-64550` |
| Tarea “TimeOver” | `0x8C0CB596` | consume el flag; encadena la transición de escena | `kofxi_part_11.cpp:81589-81923`; `ps2_pairs.json` (0x8C0CB596, `TimeOver`) |
| Retirada de lado | `0x8C0CEC4A` (+`0CEC3C`,`0CEE14`,`0CEEC4`,`0x095732`) | saca al luchador caído y mueve los bits de resultado | `f4-side-retirement-2026-10-10.md`; `kofxi_part_12.cpp:20391-20524` |
| Bloque de decisión de resultado | dentro de `fn_8c0cdb98`, `0x8C0CE8A0–0x8C0CE904` | compara `0x8C27CA96` con `0x27CBB8+side*0x1F8`, retira el lado y registra `0x8C0699BC` | `kofxi_part_12.cpp:19300-19483` |
| Selector de escena | `0x8C0CD84C` | convierte bits de resultado en retorno 1/2/4/6/7 | `f4-scene-continuation-selector-2026-10-10.md` |
| Dispatcher | `0x8C0CD9C4` | reparte el retorno a callbacks; **también llama a `0x8C0CEC4A`** | `f4-scene-dispatcher-c-2026-10-10.md`; `kofxi_part_12.cpp:14660-14670` |
| Escena fin de combate | `0x27CB64` `0x0303` → `0x0308` | observable del cierre real (5 veces en la captura) | `f5-arcade-flow-2026-10-11.md` |

---

## 1. El reloj de ronda: dónde está de verdad

### 1.1 Qué ya descartó el repositorio

- `0x8C131E2C` (el visible) y `0x8C27CB7E`/`0x8C27CB78` se tratan como “timer” en `scripts/kofxi/sweep_dbgmenu_flags.py:52-54`, `docs/plans/plan_debugging_runtime.md:1655` y `docs/research/kofxi_debug_menu.md:212-214`, pero vienen del cheat de training.
- La sonda de versus **sólo** lee el espejo visible (`recomp/devices/versus.cpp:268-276`, campo `clock` = `read(ram, 0x131E2C, 1)`), y el control de host `clock` **sólo** escribe ese espejo (`recomp/devices/versus_resource_control.h:106-136`, `memory.write8(0x8C131E2Cu, ...)`).
- El `scene_counter` `0x27CB90` **no** es el reloj: es el contador de transición que decrementa `0x8C0CB596` (`scene-scheduler-2026-09-23.md:19-22`).

Esto explica la medición: forzar `0x8C131E2C` **no puede** cerrar la ronda, porque el juego lo reescribe desde el reloj real dentro del mismo frame.

### 1.2 El reloj real y su actualización por frame

Dentro de `fn_8c0a7964` (`0x8C0A7964..0x8C0A8070`; `kofxi.functions.json:3991`), bloque `0x8C0A7C28–0x8C0A7C92` (`kofxi_part_09.cpp:64431-64572`):

1. `0x8C0A7C2C` lee `0x8C27CB78` y lo copia a `0x8C27CB7E` (`0x8C0A7C2E`).
2. `0x8C0A7C34` comprueba el bit 2 (`4`) de `0x8C35BF24` (gate de “partida activa”, `[INFERENCE]`).
3. `0x8C0A7C40` incrementa `0x8C27CB80` (contador de tics).
4. `0x8C0A7C48` comprueba el bit `0x10` (`Time Stop`) de `0x8C35AB38` (menú de debug, `kofxi_debug_menu.md:76-78`): si está, **salta** el decremento.
5. `0x8C0A7C50` decrementa `0x8C27CB7A`; si llega por debajo de 0 (`0x8C0A7C5C`) recarga desde `0x8C27CB7C` (`0x8C0A7C5E-60`) y decrementa `0x8C27CB78` (`0x8C0A7C64-6A`).
6. `0x8C0A7C6C-7A`: si `0x8C131E2C` (u16) es `> 99`, lo fuerza a 99.
7. **`0x8C0A7C7C`: si `0x8C27CB78 < 0`** → `0x8C0A7C84` pone el bit `0x00040000` en `0x8C35BF24` (`0x8C0A7C88-8C`) y escribe 0 en `0x8C27CB78` (`0x8C0A7C90-92`).
8. `0x8C0A7C9A`: copia `0x8C27CB78` → `0x8C131E2C` (el espejo que ve el HUD).

El resto de `fn_8c0a7964` (`0x8C0A7CF6` en adelante) es una máquina de estados de **presentación** del reloj (byte en `objeto+184` con valores 1/16/17/32/33 y llamadas a `0x8C06154C`, `0x8C06DF92`) que dibuja/parpadea el reloj. No decide el resultado.

**Conclusión:** el “reloj mostrado” es un derivado; el disparador de fin por tiempo es la **desactivación del bit `0x00040000` de `0x8C35BF24` al desbordar `0x8C27CB78`**.

### 1.3 Inicialización de la ronda

Dentro de `fn_8c0ca158` (`0x8C0CA158..0x8C0CAEE0`; `kofxi.functions.json:4548`), en `0x8C0CA18A–0x8C0CA1A0` (`kofxi_part_11.cpp:76380-76500`):

- `0x8C27D394 = 3`;
- `0x8C27CB78 = 99`;
- `0x8C27CB7E = 0`;
- `0x8C27CB80 = 0`;
- según el byte `0x8C369E10` (valores 0..4) fija `0x8C27CB7A` y `0x8C27CB7C` (caso 0 → `126` en ambos; las ramas 1..4 van a `0x8C0CA1CE/1DC/1EA/1F8`, **no leídas aquí**). Ese byte es el ajuste de duración/config de ronda.

Dentro de la misma función, en `0x8C0CB556` (`kofxi_part_11.cpp:81491-81494`), se registra `0x8C0CB596` como continuación vía `0x8C079B32`: la tarea “TimeOver” queda encadenada al director de pelea `fn_8c0caee0` (`0x8C0CAEE0..0x8C0CB596`), cuyas cadenas PS2 incluyen `HPBAR`/`POWBAR`/`TIMER`/`1P INFO` (`ps2_pairs.json`, entrada `0x8C0CAEE0`).

### 1.4 La tarea “TimeOver” `0x8C0CB596`

Cuerpo traducido en `kofxi_part_11.cpp:81589-81923`. Rasgos decisivos:

- `0x8C0CB65E-670`: lee el word de escena `0x8C27CB64`; si **no** es `0x0102`, salta al bloque de flags (no decrementa `0x8C27CB90`). Si es `0x0102`: `0x8C0CB672-67C` decrementa `0x8C27CB90` y, si ya no es `> 0`, llama `0x8C095800` y registra `0x8C0CB790` (`0x8C0CB67E-690`).
- `0x8C0CB5BC-5CA`: si `0x8C35BF24 & 0x80` → OR `0x100`.
- `0x8C0CB5EC-5FA`: si `0x8C35BF24 & 0x00040000` → OR `0x00010000` y llama `0x8C0A2060(295, 0)`.
- `0x8C0CB606-65C`: según `0x8C35BF24 & 0x100`, obtiene una tarea vía `0x8C079918` (claves `0x8C111C84`/`0x8C0A84D8` o `0x8C111C88`/`0x8C0A8430`) y pone 0 en `objeto+16`+1.

Es decir: **`0x8C0CB596` es el consumidor del flag de Time Over**; tiene la cadena PS2 `TimeOver` (`docs/decomp/kofxi/ps2_pairs.json`, entrada `addr_sh4 0x8C0CB596`, `strings:["TimeOver"]`, confianza M) y `docs/decomp/README.md:187-188` lo rotula así. El repo lo trata como “transición común de escena” porque su cuerpo C no está levantado; este documento aporta la lectura estática que lo conecta con el reloj.

### 1.5 Advertencia de cadencia

El repo no tiene conciliada la cadencia: la observación medida en `artifacts/versus/clock-test/` es ~1 decremento visible cada **91 frames** de pelea (`f4-ai-match-remaining-2026-10-11.md`, §1.bis), mientras que la recarga leída aquí para el caso 0 es **126**. Candidato de explicación: el gate `0x8C35BF24 & 4` desactiva el decremento algunos frames, o el ajuste `0x8C369E10` en las capturas no era el caso 0. **No resuelto.**

---

## 2. Fin de ronda por KO: retirada de lado

### 2.1 Lo medido

`f4-teams-rules-2026-10-11.md:§6` y `recomp/scenarios/f4-teams-tag-ko.toml`: forzar la salud del punto activo a 0 **no** basta (`point` no avanza); un golpe que aterriza con la salud en 0 **sí** dispara el avance de `point` y la entrada del siguiente miembro (medido en `artifacts/versus/ko-test2/`). Por tanto el disparador del KO **no** es el valor de la palabra de salud, sino el evento de golpe después de que el daño la deja a 0.

### 2.2 La primitiva que saca al luchador

`0x8C0CEC4A` (“retirada de un registro de lado”, `f4-side-retirement-2026-10-10.md`), cuerpo C en `decomp/kofxi/src/uni.c`, traducido en `kofxi_part_12.cpp:20391-20524`:

- limpia `27CBAE + lado*504`; mueve su bit de `27CB5D` a `27CB5E`;
- llama `0x0CEE14` y `0x0CEEC4`;
- escribe las palabras `0` y `59` en `27CA92`/`27CA94`;
- llama `0x095732` (escribe `27CB6C+lado = 3`);
- pone el bit `lado+2` en `27CA8C`.

Los bits que mueve (`27CB5D`/`27CB5E`/`27CA8C`/`27CA8A`) son exactamente los que consume el **selector de escena** (`f4-scene-continuation-selector-2026-10-10.md`, §selector: recorre bits de `27CB5D`; devuelve 7 si `27CA8A` tiene bits 0/1). Es decir, la retirada de lado es el puente entre “un luchador cayó” y “la escena transiciona”.

### 2.3 Quién llama a la retirada

Dos callers estáticos en el código generado:

- **`0x8C0CDAA0`** dentro del **dispatcher de escena** `0x8C0CD9C4` (`kofxi_part_12.cpp:14660-14670`).
- **`0x8C0CE8F6`** dentro de `fn_8c0cdb98` (`0x8C0CDB98..0x8C0CEBFA`; `kofxi.functions.json:4576`), bloque `0x8C0CE8A0–0x8C0CE904` (`kofxi_part_12.cpp:19300-19483`).

### 2.4 El bloque de decisión de resultado (`0x8C0CE8A0`)

Secuencia observada en `kofxi_part_12.cpp:19300-19483`:

1. `0x8C0CE8A0` llama `0x8C0A3AF0` (consulta de actividad por lado, `f4-scene-side-queries-2026-10-10.md`) y guarda su byte.
2. Según el bit 0 de esa actividad, elige `side` = 0 o 1 y un flag de 0/1 (`0x8C0CE8B0-8BE`).
3. `0x8C0CE8C0-8DE`: lee el **umbral global `0x8C27CA96`** (u16). Si no es `-1`, toma `word = 0x27CBB8 + side*0x1F8` (= **team + 0x64**) y lo compara con el umbral; si `word >= umbral` toma una rama alternativa (`0x8C0CE90C`, no leída).
4. `0x8C0CE8E0-8E8`: compara el flag de actividad con el byte `0x8C27CB5F`.
5. `0x8C0CE8EE` llama `0x8C0CEC3C(side)`, `0x8C0CE8F6` llama **`0x8C0CEC4A`** con el otro índice, y `0x8C0CE900` registra **`0x8C0699BC`** (LEADER SELECT, `plan` §5.2) vía `0x8C079B32`.

Es el candidato más fuerte a **“decidir qué lado cae y encadenar la siguiente escena”**, apoyado en `0x8C27CA96` (umbral, presumiblemente salud/ tiempo) y en la palabra `team+0x64`. **No** hay cuerpo C de `fn_8c0cdb98` ni mapa de `0x8C27CA96`, así que la semántica exacta queda `[INFERENCE]`.

---

## 3. Cadena de escena y política de resultado

- Transición word: `0x8C0950CC` copia `0x27CB64`→`+0x66`, instala el low16 nuevo y limpia `0x27CAA4`; **no** cambia el contador ni decide resultado (`f4-scene-transition-word-2026-10-10.md`).
- Selector `0x8C0CD84C` (`f4-scene-continuation-selector-2026-10-10.md`): consulta `0x0A39C8`, `0x0A3B50` (lee `0x8C35BF24`), `0x0A3AF0`, y ejecuta `0x0CECEC`/`0x0CED80`; devuelve `1/2/4/6/7`. Los bits de `27CA8A` deciden 7 vs 4.
- Dispatcher `0x8C0CD9C4` (`f4-scene-dispatcher-c-2026-10-10.md`): reparte `0..7` a los pools `0x8C0CDAD8`/`0x8C0CDB7C`; además llama a `0x8C0CEC4A` (`0x8C0CDAA0`) y registra `0x8C0D1D60`/`0x8C0D2EF4`.
- Updates `0x0CECEC`/`0x0CED80` y lookups `0x0EB008`/`0x0EB054` (`f4-scene-continuation-selector-2026-10-10.md`): comparan `27CBE8+i*504` (= team+0x94) y `27CBB8+i*504` (= team+0x64) contra tablas de 10 entradas y escriben índices/contadores en `36A464/36A468`, `36A348`. Son los “medidores por lado” que el selector lee; el repo prohíbe nombrarlos ganador/ranking sin semántica (`f4-scene-dispatcher-c`, §Verificación).
- Observable del cierre real: en la captura arcade el combate es escena `0x0303` y el **paso a `0x0308`** ocurre 5 veces en los bordes `5870/12792/19570/26992` (`f5-arcade-flow-2026-10-11.md` §1-2; `f4-arcade-progression-boundaries-2026-10-10.md`). Ambas capturas **mueren en `0x0308`**, sin llegar a la escena de resultado.

---

## 4. Candidatos (rankeados por coste del experimento decisivo)

### C1 — Reloj real `0x8C27CB78` (+`0x7A`/`0x7C`/`0x80`)
- **A favor:** es el único contador que decrementa y desborda por debajo de 0 (`kofxi_part_09.cpp:64431-64572`); se inicializa a 99 al entrar (`kofxi_part_11.cpp:76380-76500`); el visible se deriva de él.
- **En contra:** la cadencia medida (91 frames) no cuadra con la recarga leída (126); no hay control de host que lo escriba.
- **Experimento decisivo (coste mínimo, sin emulador):** leer los keyframes ya en disco `artifacts/arcade-runs/20261010T020041.480546Z/keyframe-000000{1044,5870,6786,12792,13702,19570,20653,26992,28290}.ram` en los offsets `0x131E2C`, `0x27CB78`, `0x27CB7A`, `0x27CB7C`, `0x27CB7E`, `0x27CB80` (`offset = addr & 0xFFFFFF`). **Observable:** si `0x27CB78` arranca en 99 al entrar a combate y llega a −1/0 (con `0x131E2C` pegado a `27CB78`) en los bordes 5870/12792, C1 queda confirmado; si no se mueve, mueren las direcciones del cheat.

### C2 — Flag de Time Over, bit `0x00040000` de `0x8C35BF24`
- **A favor:** lo pone la actualización del reloj al desbordar (`kofxi_part_09.cpp:64544-64550`); lo lee la tarea `TimeOver` `0x8C0CB596` (`kofxi_part_11.cpp:81680`); `0x8C35BF24` es el mismo registro que consumen el selector (`0x0A3B50`) y muchas rutas de escena.
- **En contra:** el repo **no** documenta el mapa de bits de `0x8C35BF24` (sólo se observan bits `0x80`, `0x100`, `0x10000`, `0x00040000`); el `Time Over` del menú de debug es otro registro (`0x8C35AB38` bit `0x40`).
- **Experimento:** misma lectura estática que C1, offset `0x35BF24`, en los keyframes de borde. **Observable:** ver `0x40000` activo justo antes/de entrada a `0x0308` (5870/7385) y ausente en combate.

### C3 — Retirada de lado `0x8C0CEC4A` (KO)
- **A favor:** cuerpo C verificado en aislamiento (`f4-side-retirement-2026-10-10.md`); mueve exactamente los bits que el selector lee; es llamada por el dispatcher y por el bloque de decisión.
- **En contra:** no se ha observado ejecutarse en un KO real; no se sabe si el índice es “lado” (2) o “miembro del equipo” (3).
- **Experimento:** re-ejecutar `recomp/scenarios/f4-teams-tag-ko.toml` con sonda de entrada sobre `0x8C0CEC4A` (`KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C0CEC4A` + `scripts/uni_verify_probe.py`) o con `--trace-scene-dispatches`. **Observable:** entrada a `0x0CEC4A` en el frame del golpe (≈84–125) y avance de `players[2].point`.

### C4 — Bloque de decisión `0x8C0CE8A0–0x8C0CE904` (dentro de `fn_8c0cdb98`)
- **A favor:** lee umbral `0x8C27CA96` + `team+0x64` y llama retirada + registra `0x8C0699BC`; es el único sitio estático que combina medida por lado y retirada.
- **En contra:** sin C recuperado; `0x8C27CA96` y `team+0x64` sin semántica; podría ser también la ruta de selección de líder.
- **Experimento:** instrumentar lecturas de `0x8C27CA96` y `0x27CBB8+side*0x1F8` con `KOFXI_UNI_READ_RANGE` durante el KO forzado y compararlas con el escenario de tiempo agotado. **Observable:** el valor del umbral y la palabra por lado en el frame del cierre.

### C5 — Selector `0x8C0CD84C` + dispatcher `0x8C0CD9C4`
- **A favor:** C verificado en aislamiento; devuelve 1/2/4/6/7 y reparte callbacks; el dispatcher retira lado.
- **En contra:** “sin política de ganador” declarada repetidamente; no se ha observado ejecutarse en una transición real (`f4-scene-dispatch-trace-2026-10-10.md`: 0 entradas a `0CD9C4` en la ventana 1..1399).
- **Experimento:** extender `--trace-scene-dispatches` al tramo del borde (el propio doc pide cubrir ~frame 7385). **Observable:** entrada a `0CD9C4`, store del selector en `0x8C0CDA06`, callback registrado.

### C6 — Escena `0x0303` → `0x0308`
- **A favor:** es el observable inequívoco de cierre de combate (5 veces).
- **En contra:** no distingue victoria/derrota/tiempo; `0x0308` no es la pantalla de resultado.
- **Experimento:** añadir al `sample` de versus el word de escena (hoy sólo lo lleva la sonda arcade) y cerrar una ronda por KO hasta agotar los 3 miembros. **Observable:** el word `0x27CB64` resultante.

### C7 — Candidatos de KO sin recuperar: `0x8C0BD39E`, `0x8C07FC16`
- **A favor:** `0x8C0BD39E` se llama desde `0x8C07FC16` (`kofxi_part_07.cpp:19326-19407`) y desde `0x8C0AFEBE`/`0x8C0B05C6`/`0x8C0B0620`; `0x8C07FC16` fue el candidato de la prueba de KO preparado (`ko-capture-recomp-2026-09-29.md`).
- **En contra:** ninguna llamada vinculada a un KO observado; `0x8C0BD39E` es un getter grande sin C.
- **Experimento:** breakpoint/entrada sobre `0x8C0BD39E` durante `f4-teams-tag-ko.toml`. **Observable:** si se ejecuta en el golpe final.

---

## 5. Experimentos, ordenados de más barato a más caro

1. **Lectura estática de keyframes (0 coste, sin emulador).** `keyframe-*.ram` de `20261010T020041.480546Z` existen ya. Leer `0x131E2C`, `0x27CB78`, `0x27CB7A`, `0x27CB7C`, `0x27CB7E`, `0x27CB80`, `0x35BF24` en los bordes. Cierra C1/C2 o los tumba. Ningún escenario, ningún build.
2. **Sonda de ejecución sobre `0x0CEC4A`.** Re-run de `f4-teams-tag-ko.toml` con snapshot de entrada; observable = `point` del P2. Confirma C3.
3. **`--trace-scene-dispatches` extendido al borde 7385** (arcade replay `20261010T140935.195789Z`, `--uni-probe`, ventana ~7300-7400). Confirma C5.
4. **Nuevo control de host que escriba el reloj real** (`0x8C27CB78` o `0x27CB7A`) en `recomp/devices/versus_resource_control.h` + `run_recomp_versus.py` (hoy `clock` sólo toca `0x8C131E2C`), sobre `f4-ai-round-timeout.toml`; observable = `clock` a 0 y nuevo campo `0x8C35BF24` bit `0x40000` (requiere añadirlo al `sample`). Confirma C1/C2 de forma causal. Coste: cambio de código.
5. **Lecturas dirigidas `KOFXI_UNI_READ_RANGE` sobre `0x8C27CA96`/`0x27CBB8`** en el KO forzado. Confirma C4. Coste: instrumentación.

---

## 6. Lo que el repositorio NO contiene (y por tanto no se puede usar)

- **Ninguna captura de un fin de ronda real.** Las dos capturas arcade (`20261010T020041`, `20261010T140935`) terminan por tiempo y **mueren en `0x0308`**; `positive_to_zero_health = 0` en la primera. No existe el valor de escena de victoria/derrota/continue/final.
- **No hay `scene`/`scene_counter` en el `sample` de versus** (`f4-ai-match-remaining-2026-10-11.md:37`); sólo la sonda arcade los lleva.
- **No hay control de host que escriba el reloj real** (`0x8C27CB78`/`0x27CB7A`/`0x27CB7C`) ni `0x8C35BF24`; `clock`, `health`, `resource_controls` y `cpu` son los únicos diagnósticos (`versus_resource_control.h:12-136`).
- **No hay cuerpo C** de: `fn_8c0ca158` (bootstrap/ronda), `fn_8c0a7964` (actualización del reloj + flag), `0x8C0CB596` (TimeOver), `0x8C0CB790`/`0x8C0CB978`/`0x8C0CBA64`, `fn_8c0cdb98` (bloque de decisión, `0x8C0CE8A0`), `0x8C0BD39E`, `0x8C07FC16`, ni de los branches completos de `0x8C0CD84C`/`0x8C0CD9C4`.
- **No hay mapa de bits de `0x8C35BF24`** ni del byte de ajuste `0x8C369E10`; sólo se observan bits sueltos (`0x80`, `0x100`, `0x10000`, `0x40000`).
- **No hay semántica** de `0x8C27CA96`, `team+0x64`, `team+0x94`, `0x8C27D392`/`0x27D394`, ni de los contadores `36A464`/`36A468`/`36DE4`/`36DE5`.
- **No está conciliada la cadencia** del reloj (91 frames observados vs 126 de recarga leída en caso 0).
- **No está verificado** que `fn_8c0a7964` corra en versus (se infiere de que el espejo se reescribe).
- Los `name` de `ghidra_symbols.json` para `0x8C0CB596`, `0x8C0CD84C`, `0x8C0CAEE0` etc. son `null`: no hay nombres canónicos que usar.

---

## 7. Reproducción de las referencias

```sh
# índice de progresión (bordes de escena y cruces de salud)
python3 scripts/study_recomp_arcade_progression.py \
  artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson \
  artifacts/arcade-runs/20261010T140935.195789Z/events.ndjson \
  --out docs/research/runtime/f4-arcade-progression-2026-10-11.json

# lectura estática de keyframes (offset = addr & 0xFFFFFF)
python3 - <<'PY'
import pathlib, struct
for f in sorted(pathlib.Path('artifacts/arcade-runs/20261010T020041.480546Z').glob('keyframe-*.ram')):
    b = f.read_bytes()
    g = lambda a: struct.unpack_from('<H', b, a & 0xFFFFFF)[0]
    d = lambda a: struct.unpack_from('<I', b, a & 0xFFFFFF)[0]
    print(f.name, g(0x8C131E2C), g(0x8C27CB78), g(0x8C27CB7A), g(0x8C27CB7C), g(0x8C27CB7E), g(0x8C27CB80), hex(d(0x8C35BF24)))
PY

# KO forzado con sonda de entrada sobre la retirada de lado
KOFXI_C_FUNCS=none KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C0CEC4A python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-teams-tag-ko.toml --seed 1 --out artifacts/versus/<base>
```

---

### Nota de alcance

Aporta direcciones y candidatos con la evidencia ya presente; **no** establece la política de ganador ni la equivalencia de ninguna de estas rutas (no hay C levantado ni captura de un cierre real). No se ejecutó emulador ni build para este documento.

---

## Cierre medido (12 octubre 2026): la cadena completa, en versus

Lo que el documento anterior deducia, ya esta medido con el conductor de versus. El control `clock`
se corrigio para escribir el **reloj real** (`0x8C27CB78`, u16) en vez del espejo, y el muestreo
gano tres campos: `clock_real`, `timeover` (bit `0x00040000` de `0x8C35BF24`) y `scene` (el long de
`0x27CB64`, el mismo que registra la sonda de arcade).

Escenario `recomp/scenarios/f4-ai-round-timeout-long.toml` (reloj real a 0 en el frame 60, sin
`hold`, 900 frames), corrida en `artifacts/versus/clock-long/`:

| frame | `clock_real` | `timeover` | `scene` | lectura |
|---|---|---|---|---|
| 0..59 | 99 -> 98 | 0 | 50463491 | combate, reloj corriendo |
| 60 | **0** (forzado) | 0 | 50463491 | el espejo de la HUD sigue al real en el frame 61 |
| 137 | 0 | **1** | 50463491 | el reloj desborda y el juego pone el flag de fin por tiempo |
| **433** | 0 | 1 | **50529030** | **la ronda se cierra**: la escena cambia a la de transicion |
| 721 / 724 | 0 | 1 | 50724869 / 328193 | el juego sigue (ronda siguiente / siguiente escena) |

Tres cosas quedan probadas:

1. **El disparador del fin por tiempo es el flag `0x00040000` de `0x8C35BF24`**, que el juego pone
   cuando `0x8C27CB78` desborda. Ni el reloj visible ni el contador de salud lo disparan.
2. **`0x8C131E2C` es una copia derivada**: al forzar el reloj real a 0, el visible paso a 0 en el
   frame siguiente y no al reves, que es lo que explica la medicion anterior en que forzar el espejo
   no hacia nada.
3. **La transicion tarda**: poner el flag en el frame 137 no cambia la escena hasta el 433, unos 300
   frames despues. La corrida de 420 frames del primer intento terminaba antes de verlo, y de ahi la
   conclusion equivocada de que el flag no bastaba.

La ronda siguiente arranca con el mismo `point` en los dos lados: un final por tiempo no cambia de
miembro, que es la diferencia con el KO (alli el primero sale y entra el segundo). Con esto el
camino del fin por tiempo y su observable quedan cerrados para F4 (temporizador de ronda) y F5
(final de ronda y arranque de la siguiente).
