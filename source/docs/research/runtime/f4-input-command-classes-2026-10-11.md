# Clases de comando de input y su reparto por el roster (11 y 12 octubre 2026)

> Documento de sólo lectura sobre código y artefactos, más el volcado de tablas añadido el 12 de
> octubre. No se modificó ningún fuente, ROM, UNI ni base de la webapp. Herramientas: `read`/`grep`/
> `glob` sobre `decomp/kofxi/src/uni.c`, `docs/research/**`, `recomp/**`, `artifacts/versus/**`, y
> `scripts/dump_command_tables.py` (nuevo).
>
> Motivo: el lote *Input de combate* de F4 exige «Mismos comandos aceptados/rechazados y en el mismo
> momento lógico» (`docs/plans/plan-maestro-decomp-port.md:230`) y el lote *Personajes* exige
> «Inventario completo y pruebas de cada clase y excepción» (`:234`). Al escribirse este documento
> sólo **3 medidas de ventana** (Ash cargado, Iori y Kyo cuarto de círculo) y **2 personajes**
> sostenían la equivalencia de comandos.

---

## 0. Resultado en una línea

Todo el *input de combate* transcrito desemboca en **un único emparejador compartido**,
`0x8C07F724`, invocado con una **tabla de comandos** y una **cuenta** distintas por cada cuerpo
decodificador. Las medidas existentes cubren **dos familias** de comando (cargado, cuarto de
círculo); los cuerpos y tablas de las demás familias (semicírculo, dragon punch, doble toque,
pulsación-soltar, supers) están **transcritos o alcanzables pero sin atribución tabla↔notación ni
carácter medido**. La partición de *personajes* que el repositorio sí puede sostener sigue siendo la
de clases R1–R4 de `f4-roster-class-tests-2026-10-11.md`, no una por comando.

**Corrección del 12 de octubre**: las tablas **sí están en el repositorio** -viven en la ROM de datos
descifrada- y ya están volcadas en `f4-input-command-tables-dump-2026-10-12.md`. Además **no son
listas de punteros** sino arrays de **descriptores de comando empaquetados** (detalle en §6.1, ya
resuelto en su primera mitad).

---

## 1. Maquinaria compartida (direcciones guest)

| Pieza | Dirección(es) | Papel | Evidencia |
|---|---|---|---|
| Selector de acción de input | `0x8C0A4410` | elige 1 de 3 tablas de candidatos por flags del actor y llama `tabla[i](actor)`; `-1` continúa, agota→`0xFFFFFFFF` | `uni.c:921-947` (`uni_8c0a4410`), `uni.c:3640` (`uni_select_input_action`) |
| Tablas de candidatos | `0x8C12B450` (6), `0x8C12B430` (8), `0x8C12B3DC` (21) | listas de punteros a cuerpos decodificadores (volcadas) | `uni.c:925-937`; `f4-input-command-tables-dump-2026-10-12.md` |
| Cadena de botones / dirección+botón | `0x8C080034` | despacha por bits de estado del actor a un cuerpo por botón | `uni.c:7820-8001` |
| Emparejador de comando | `0x8C07F724` | recibe `(actor, tabla, cuenta, flag)`; categoría de dirección vía `0x8C07A3E2`; itera `cuenta` entradas | `uni.c:11387-11603` |
| Categoría de dirección | `0x8C07A3E2` | `categoría = (descriptor+220) & 3` (2 bits bajos) | `plan-uni-secciones-abiertas.md:1114-1118`; `uni.c:13580` |
| Probador de entrada | `0x8C07A920` | prueba una entrada de comando contra el buffer de movimiento; **culpable de divergencia de ciclos** | `f4-timing-tag-route-2026-10-11.md:110-131` |
| Segundo probador / índice | `0x8C07A210` | buffer `0x8C21408C + id*558 (0x22E)`, campos `+28`, `+286`, `+548` | `uni.c:9864-9960` |
| Escritor de par pendiente | `0x8C07914E` | escribe un par de words en `actor+1270` y `actor+1272` | `uni.c:9737-9770` |
| Consumidor de bit de dirección | `0x8C080828` | limpia bits `0..4` de `actor+1184` (`and -32`) | `uni.c:15617-15640` |
| Escritor de byte de dirección | `0x8C0A3CAC` | escribe un byte en `actor+1287` según categoría de dirección | `uni.c:8320-8460` |
| Helpers de clase de pulsación | `0x8C07F67E`, `0x8C07FEDA`, `0x8C07FE74` | derivan la "clase" de pulsación/sostén desde el buffer; **no transcritos** | llamados desde `0x8C080120`, `0x8C08026C`, `0x8C0803D8`, `0x8C080488`, `0x8C0805E0`, `0x8C080688`, `0x8C080764` |

**Tablas de comandos** (todas son argumento `r5` de `0x8C07F724`; el conteo es `r6` del llamante).
Direcciones tomadas de los literales de los cuerpos transcritos en `uni.c`; el contenido está en
`f4-input-command-tables-dump-2026-10-12.md`:

| Tabla | Conteo | La usa | Cómo se llama | Forma |
|---|---|---|---|---|
| `0x8C12A1E8` | 8 | `0x8C080842` | `uni.c:8186` | descriptores |
| `0x8C12A128` | 8 | `0x8C080842` | `uni.c:8229` | descriptores |
| `0x8C12A080` | 7 | `0x8C080842` | `uni.c:8272` | descriptores |
| `0x8C12A2A8` | 8 | `0x8C07FFD8` | `uni.c:7780` | descriptores |
| `0x8C12A2F0` | 1 | `0x8C080DD0` | `uni.c:9650` | una orden: `0x2000010E` |
| `0x8C12A338` | 2 | `0x8C080CD0` | `uni.c:9401` | descriptores |
| `0x8C12A368` | 5 | `0x8C080D10` | `uni.c:9475` | descriptores |
| `0x8C12A3E0` | 4 | `0x8C080D84` | `uni.c:9589` | descriptores |
| `0x8C12A4E8` (punteros) / `0x8C12A524` (conteos) | 24 | `0x8C080120`, `0x8C08026C` | `uni.c:13839…14280` | punteros al programa (5/10) |
| `0x8C12A470` (punteros) / `0x8C12A4AC` (conteos) | 24 | `0x8C0803D8`, `0x8C080488`, `0x8C080534`, `0x8C080688`, `0x8C080764` | `uni.c:14469…15510` | punteros; los huecos valen 5 |
| `0x8C12A494` (punteros) / `0x8C12A4D0` (conteos) | 24 | `0x8C0805E0` | `uni.c:15066,15078` | punteros; los huecos valen 5 |
| `0x8C129888` | 5 | todos los cuerpos de botón (fallback) | p.ej. `uni.c:14476` | descriptores |
| `0x8C129798` | 10 | todos los cuerpos de botón (fallback) | p.ej. `uni.c:14482` | descriptores |

Las tablas `0x8C12A4E8/0x8C12A470/0x8C12A494` se indexan por **clase de dirección × clase de
pulsación** (`dirclass*12 + pressclass*4`); su gemela `…A524/…A4AC/…A4D0` da el **conteo**.

---

## 2. Tablas por clase de comando

Notación: `medidos` = personajes con la clase **ejercitada y observada**; `declarados` =
personajes/notación que sólo aparecen en la guía teórica `docs/guides/runtime-capture-inputs.md:87-95`
(que el propio documento marca «⚠ hay que verificar»), **sin** confirmación.

### C1 — Comando de botón simple y combinaciones de botón (normales de dirección, `6A/6B/6C/6D`, `AB/x+y`)

| Campo | Valor |
|---|---|
| Cuerpos | `0x8C080034` (cadena por bit: `+1168` bit `0x2000`→`0x8C080120`; `+1164` bit `0x20`→`0x8C08026C`; `0x1000`→`0x8C0803D8`; `0x10`→`0x8C080488`; `0x8`→`0x8C080534`; `0x4`→`0x8C0805E0`; `0x00380000`→`0x8C080688`; fallback `0x8C080764`) (`uni.c:7820-8001`) |
| Tablas | `0x8C12A4E8/A524`, `0x8C12A470/A4AC`, `0x8C12A494/A4D0`; fallback `0x8C129888` (5), `0x8C129798` (10) |
| Medidos | **Ash** (acciones `89`(A), `95`(B), `160`(C), `186`(x), `187`(y), `66`(a+b y x+y)) — `f4-input-priority-2026-10-11.md` |
| Declarados | todos los del roster (los normales son universales), **no medidos** fuera de Ash/Kim |
| Excepción | el tag `x+y` **no** lo decide el candidato que consume `+F2` sino el **candidato 8** (`0x8C077BFC`→helper `0x8C080CD0`) |
| Ruta | `recomp/scenarios/f4-input-sweep-ash-oswald.toml` y `f4-input-window-controls-ash-oswald.toml`; observable O1 (`actionID`) + O6 |

### C2 — Comando cargado (carga de dirección + botón)

| Campo | Valor |
|---|---|
| Cuerpos candidatos | `0x8C080D10` (tabla `0x8C12A368`, cuenta 5), `0x8C080D84` (`0x8C12A3E0`, 4), `0x8C080CD0` (`0x8C12A338`, 2), `0x8C080DD0` (`0x8C12A2F0`, 1) |
| Tablas | `0x8C12A368`, `0x8C12A3E0`, `0x8C12A338`, `0x8C12A2F0` (volcadas) |
| Medidos | **Ash** (`0x00`): umbral **40 frames** de `down+left`, retención **17 frames**; acción especial **188** vs control **184** |
| Declarados | ninguno otro confirmado; la guía atribuye `41236`/"charge" a S4 genérico sin nombre |
| Excepción | Ash es **la única clase medida con dos cifras propias** (17 ≠ 10) y es excepción R2 (proyectil 188/189) |
| Ruta | `f4-input-charge-threshold.toml` (1573 frames) y `f4-input-charge-retention.toml` (3874). Observable O2: acción del objeto de P1 188 vs 184. Trampa: intentos espaciados **60 frames** |

### C3 — Cuarto de círculo (`236` / `214`, incluye el espejo)

| Campo | Valor |
|---|---|
| Cuerpos | la familia de "bloques de dirección" `0x8C080842` (tablas `0x8C12A1E8`/`0x8C12A128`/`0x8C12A080` según los bytes `actor+1265/1266/1267`) y el candidato 9 (`0x8C077C4E`) que la invoca |
| Tablas | `0x8C12A1E8` (8), `0x8C12A128` (8), `0x8C12A080` (7) — volcadas |
| Medidos | **Iori** (`0x1F`, especial **191** vs control **184**) y **Kyo** (`0x1E`, acción **198** vs control **89**); ambos 236/214 en espejo según jugador |
| Declarados | Ash (`236A/C`), Shen (`236`, `214`), Oswald (`236`) — **contradicho al menos en Ash** (su proyectil medido es cargado) ⇒ la guía no es fuente fiable de notación |
| Excepción | ninguna específica de esta clase |
| Ruta | `f4-input-command-window-iori.toml` (1100) y `f4-input-command-window-kyo.toml` (1850). **Trampa crítica**: intentos separados **~200 frames** |

### C4 — Dragon punch (`623`) y su espejo

| Campo | Valor |
|---|---|
| Cuerpos | no atribuido. Candidatos por forma de tabla: los mismos cuerpos de dirección (`0x8C080842` y familia `0x8C080CD0/D10/D84/DD0`, `0x8C07FFD8`) |
| Tablas | no atribuida |
| Medidos | **ninguno** |
| Declarados | Shen (`623A/C`), Oswald (`623A/C`) — con «⚠» |
| Ruta | ningún escenario existe. Plantilla: copiar `f4-input-command-window-iori.toml` con `623` y **accionID de especial confirmado**; hoy no hay ⇒ **clase sin carácter medible** |

### C5 — Semicírculo (`41236` / `63214`)

| Campo | Valor |
|---|---|
| Cuerpos / tablas | no atribuidos; misma familia secuencial que C3/C4 |
| Medidos | **ninguno** |
| Declarados | S4 genérico «`41236` o charge», sin personaje |
| Ruta | sin escenario; misma plantilla que C4. **Clase sin carácter medible** |

### C6 — Supers (`236236` / `214214`)

| Campo | Valor |
|---|---|
| Cuerpos / tablas | no atribuidos; familia secuencial (buffer `0x8C21408C + id*0x22E`) |
| Medidos | **ninguno** |
| Declarados | Ash (`236236A/C/B/D/E` → acts 206/207/208, «IDs locales»), Shen, Oswald |
| Excepción | Ash marca sus supers como **IDs locales del UNI**, no universales |
| Ruta | sin escenario; requiere movimiento doble + espaciado 200 frames + `actionID` local confirmado |

### C7 — Doble toque / pulsación-soltar (dash `66`/`44`, tag, guard-cancel)

| Campo | Valor |
|---|---|
| Cuerpos | los que derivan la "clase de pulsación" (`0x8C07F67E`/`0x8C07FEDA`/`0x8C07FE74`) y eligen tabla por `(dirclass, pressclass)`: `0x8C080120`, `0x8C08026C`. El tag `x+y` medido lo resuelve el candidato 8 (`0x8C077BFC`→`0x8C080CD0`) |
| Tablas | `0x8C12A4E8/A524`; conteos 5/10 (`0x8C129888/0x8C129798`) |
| Medidos | **Ash** parcialmente: `a+b`/`x+y`→`66`; la "clase de pulsación" no se ha medido por separado |
| Declarados | universal (`66` run, `44` backdash, `E` tag, `CD` blowback) |
| Excepción | el cambio de actor tras `x+y` en secuencia (control pasa a `char_id 2`), **sin atribuir** |
| Ruta | `f4-input-priority-isolated-ab.toml` / `-isolated-abc.toml` + `f4-input-priority-controls-ash-oswald.toml`. Trampa: `a+b` y `a+b+c` contaminan |

---

## 3. Partición de *personajes* (lo que el repositorio sí sostiene)

Estas clases son las que un observable del arnés puede separar hoy; **no** son clases de comando.
Fuente: `docs/research/f4-roster-class-tests-2026-10-11.md:66-101,232-300`.

| Clase | Definición | Observable | Miembros (medidos) | Representante | Excepción |
|---|---|---|---|---|---|
| **R1** | cuerpo compartido sin objeto ni gate | O1/O6 | ~35 de 40 con nombre | Kyo `0x1E` (medido, PASS) | Clark `0x10` (Sec1[0] fuera de rango) |
| **R2** | emite objeto de proyectil propio | O2/O4 | Ash `0x00`, Iori `0x1F` (medidos, PASS) | Iori `0x1F` | Ash `0x00` (dos contactos recíprocos 188/189) |
| **R3** | agarre por comando + gate de recursos | O4/O5 | Shen `0x02` (no cerrado como celda) | Shen `0x02` | receptores Benimaru `0x05` / Adelheid `0x23` |
| **R4** | UNI reducida | O7 (offline) | `0083_0028`, `0087_0030`, `0089_0031` | `0083_0028` | `0087_0030`/`0089_0031` (sin Sec4 ni Sec2) |

---

## 4. Excepciones documentadas (decodificación no compartida)

| Excepción | Personaje(s) | Qué la hace especial | Evidencia |
|---|---|---|---|
| Tag `x+y`/`a+b` | universal | no lo decide el consumidor de `+F2` (índice 19) sino el **candidato 8** `0x8C077BFC`; medido | `f4-teams-action66-candidate-2026-10-11.md` |
| Proyectil fuerte | Ash `0x00` | dos contactos recíprocos tipo `0x10`; acción 188/189 | `projectile-clash-ash-iori-2026-10-10.md` |
| Proyectil | Iori `0x1F` | acción 191, objeto propio | `:15` |
| Command grab + SC | Shen `0x02` | 206→207→216 con gate de recursos ≥112 | `f4-shen-command-grab`, `f4-shen-warmup-supercancel` |
| Sec1[0] fuera de rango | Clark `0x10` | dos entradas con byte alto ≥ conteo de Sec1[4] | `plan-uni-secciones-abiertas.md:875-880` |
| Sec4 anómalo | Shion `0x26`, Magaki `0x27` | extremos de entradas Sec4 y sin-enlace | `uni-sec4-action-links.md:79-80` |
| Índices sin nombre | `0083_0028`, `0087_0030`, `0089_0031` | rompen `UNI_idx = 2*charID+4`; `unavailable()` rechaza `id>=40` | `corpus-index.json` |
| Roster ausente en el corpus | `0x29–0x2F` | en `roster.lua` pero sin `.UNI` (exclusivos PS2) | `roster.lua:36-45` |

---

## 5. Verificación más barata por clase (método de barrido de ventana)

Reglas comunes: línea base **`KOFXI_C_FUNCS=none`**; muestrear desde los `at`/`frames` del propio
escenario; esperar a que el `events.ndjson` termine; **separar intentos**.

| Clase | Escenario (forma) | Observable | Trampa que invalida |
|---|---|---|---|
| C1 botón/combinación | `f4-input-sweep-ash-oswald.toml` / `f4-input-window-controls-*` | `actionID` por frame (O1) | pulsaciones dentro de una acción se rechazan |
| C2 cargado | `f4-input-charge-{threshold,retention}.toml` | acción del objeto (O2): 188 vs 184 | espaciar **60 f** basta; muestrear desde la pulsación |
| C3 cuarto de círculo | `f4-input-command-window-{iori,kyo}.toml` | `actionID` de P1/P2: 191/198 vs 184/89 | espaciar **~200 f** |
| C4 DP / C5 semicírculo / C6 supers | **sin escenario**; plantilla = C3 con la secuencia | requeriría `actionID` de especial confirmado (hoy no existe) | movimiento → 200 f |
| C7 doble toque / pulsación-soltar | `f4-input-priority-isolated-*.toml` | `actionID` (O1) | `a+b`, `a+b+c` contaminan |

---

## 6. Huecos del repositorio

### 6.1 Contenido de las tablas - **RESUELTO** (12 de octubre)

**Ya no es un hueco.** Las tablas viven en la ROM de datos descifrada
(`decrypted/ax3201p01.fmem1.dec`), con `offset de archivo = direccion guest - 0x8C000000 - 0xFF00`.
El desplazamiento está verificado contra `0x8C12B3DC` (entrada 8 = `0x8C077BFC`, entrada 19 =
`0x8C07794C`, medidos antes por otra vía). El volcado de las 19 tablas está en
`f4-input-command-tables-dump-2026-10-12.md` y se regenera con `scripts/dump_command_tables.py`.

Lo que el volcado **corrige**: las tablas de comando (`0x8C12A080`..`0x8C12A3E0`, `0x8C129888`,
`0x8C129798`) **no son listas de punteros** sino arrays de **descriptores de comando empaquetados**;
la de una sola orden, `0x8C12A2F0`, vale `0x2000010E` (una dirección/máscara más los bits de la
orden). Las de candidatos de acción y las indexadas por `(clase dir × clase pulsación)` sí contienen
punteros al programa.

Queda **abierto** sólo la **atribución notación↔tabla**: deducir qué descriptor es un cuarto de
círculo, cuál un cargado, etc. La vía es el observable que el lote de input ya reporta como columna
«cuerpos C entrados» (`f4-input-batch-2026-10-11.md:88`), cruzado con las ventanas ya medidas
(Ash cargado, Iori/Kyo cuarto de círculo), no un volcado que ya existe.

### 6.2 Atribución cuerpo↔clase para C2/C3

Las celdas de matriz de cargado y de ventana instrumentan **sólo** `uni_8c07a920`
(`f4-mechanic-matrix-spec.toml:347-505`); ningún artefacto de matriz registra **qué cuerpo
decodificador** entró en la corrida. La columna de cuerpos entrados existe en el lote, no en la
matriz: esa es la pieza a reutilizar para cerrar 6.1.

### 6.3 Notación real por personaje

La única tabla de entrada por personaje (`runtime-capture-inputs.md:99-124`) es **teórica, marcada
«⚠»**, se autodescribe como «confirmar con la movelist» y ya está **contradicha** para Ash (la guía
dice `236` para su proyectil; la medida dice **cargado**).

### 6.4 Personajes con cargado que no sea Ash

La clase C2 sólo tiene un carácter medido; el repositorio no enumera qué personajes tienen comandos
cargados.

### 6.5 Ruta runtime para la UNI reducida (R4)

`0x28/0x30/0x31` no están en `ROSTER` y `unavailable()` rechaza `id>=40` ⇒ **clase de personaje sin
carácter alcanzable**; sólo medible offline (parser), que no es observable del arnés.

### 6.6 Helpers de pulsación no transcritos

`0x8C07F67E`, `0x8C07FEDA`, `0x8C07FE74`, `0x8C080E40`, `0x8C0801D0`: sin cuerpo C, no hay
verificación de la "clase de pulsación" que indexa las tablas `0x8C12A4xx`.

### 6.7 Descriptor/clase de tabla por personaje

Sólo 3 observados (Ash=2, Oswald=3, Shen=4); la categoría de dirección (`0x8C07A3E2`) depende de esa
clase, no observada para el resto.

---

## 7. Límites y procedencia

- §1 y §2 son lectura de `decomp/kofxi/src/uni.c` (cuerpos transcritos) y de los literales de tabla
  de cada cuerpo; **ninguna dirección está inventada**.
- Las cifras de ventana (40/17 de Ash; 10/10 de Iori/Kyo) y los pares de acción son **medidos**.
- El **hueco central que este documento declaraba** (contenido de las tablas) quedó **resuelto** el 12
  de octubre con el volcado; sigue abierta la **atribución notación↔tabla** de 6.1.
- **No cierra** por sí solo el lote *Input de combate* (línea 230) ni el lote *Personajes* (línea 234):
  aporta el inventario de decodificadores y tablas compartidas, la partición real (R1–R4) y la ruta
  de verificación por clase; las clases C4–C6 siguen sin carácter medible porque no hay `actionID` de
  especial confirmado en el repositorio.

---

## 8. Atribución: qué se estableció el 12 de octubre (y su límite)

### 8.1 Mapa candidato -> cuerpo -> cuerpo conducido (medido en el runtime)

El log del runtime nombra los cuerpos C que entran. Los 21 candidatos de la tabla `0x8C12B3DC`
(volcada) se reparten así; el nombre incluye el cuerpo que conducen, que es el que lleva la tabla:

| # | candidato | nombre en el runtime | conduce |
|---|---|---|---|
| 2 | `0x8C077A44` | `uni_action_candidate_input_08000100` | `0x8C08000100` |
| 3 | `0x8C077A9C` | `uni_action_candidate_input_080d10` | `0x8C080D10` |
| 6 | `0x8C0779EC` | `uni_action_candidate_input_080a6c` | `0x8C080A6C` |
| 7 | `0x8C077AF4` | `uni_action_candidate_input_state_94` | estado `0x94` |
| 8 | `0x8C077BFC` | `uni_action_candidate_input_080cd0` | `0x8C080CD0` (tabla `0x8C12A338`, 2) |
| 9 | `0x8C077C4E` | `uni_action_candidate_input_080842` | `0x8C080842` (bloques de dirección) |
| 10 | `0x8C077CB6` | `uni_action_candidate_input_07ffd8` | `0x8C07FFD8` |
| 11 | `0x8C077D82` | `uni_action_candidate_input_080dd0` | `0x8C080DD0` (tabla `0x8C12A2F0`, 1) |
| 12 | `0x8C077D12` | `uni_action_candidate_input_080034` | `0x8C080034` (cadena de botones) |
| 14 | `0x8C078768` | `uni_action_candidate_input_078768` | `0x8C078768` |
| 19 | `0x8C07794C` | `uni_action_candidate_consume_pending_f2` | consume el par pendiente en `+0xF2` |
| 20 | `0x8C07799C` | `uni_action_candidate_consume_pending_f4` | consume el par pendiente en `+0xF4` |

Los índices 0, 1, 4, 5, 13, 15, 16, 17 y 18 no entraron en las dos corridas medidas.

### 8.2 Hallazgo negativo y método que invalida

Se corrieron el cargado de Ash (`attr-charge-retention`) y el cuarto de círculo de Iori
(`attr-command-window-iori`) con `KOFXI_C_FUNCS=all` y **los decodificadores que entran son los
mismos 17** (y del mismo orden de magnitud: ~7761 entradas en 3874 frames y ~2479 en 1100). Es
decir: **los candidatos se sondean todos cada frame** y la clase de comando **no** se distingue por
qué cuerpo entró. Esto **invalida** la vía propuesta en §6.2 (usar la columna de cuerpos entrados):
lo que discrimina es **qué candidato devuelve la acción** (`stored_index` de la traza del selector),
no qué cuerpo se ejecutó.

### 8.3 Lo que queda de la atribución (preciso)

1. Correr el cargado de Ash y el cuarto de círculo de Iori con la traza del selector y leer su
   `stored_index` (la traza que usó el estudio del tag lo daba; la de estas dos corridas sale en
   formato `tramo_callee` y no lo lleva, así que hay que fijar el modo de traza del selector).
2. Con ese índice, el nombre del candidato (§8.1) da el cuerpo conducido y con él la tabla.
3. Decodificar el descriptor empaquetado de esa tabla (p. ej. `0x8C12A2F0 = 0x2000010E`) ya es
   posible: el contenido está volcado.

Nota de alcance: esta sección **no cierra** la atribución, pero deja el mapa de candidatos medido en
el runtime, el contenido de las tablas volcado y el método equivocado descartado con evidencia.

### 8.4 Estado de la sonda del selector (13 de octubre)

La via para la atribucion es el `stored_index` del selector, que emite el dispositivo de sonda
(`uni_probe.cpp:541`, `action_candidate_result`) cuando ve un store de 2 bytes en `0x8C0A4470`, con el
actor en `sp+16` y el indice en `sp+8`. Montaje que funciona: `KOFXI_UNI_PROBE_DIR` con un
directorio preparado (`sec4/5/10/11/19.bin` + `window.txt`), la sonda arma y lo anuncia por stderr
(«UNI probe: frames 0..4000, output ...»).

Dos intentos, ningun `stored_index`:

1. con `KOFXI_C_FUNCS=all` el selector corre por el **cuerpo C**, asi que el store con PC de invitado
   no ocurre: el hook del sondeo solo ve escrituras con el PC original.
2. con `KOFXI_C_FUNCS=none` (linea base) **tampoco** aparece, y eso ya es informacion: o el selector no
   llega a ejecutarse en el escenario del cargado de Ash, o el store que se busca no es el que produce
   ese camino. Falta comprobarlo con el escenario cuya accion especial si depende del selector (el del
   tag, `f4-teams-tag-order-abc`, donde la traza del tag si vio `stored_index`) y comprobar en el log
   de la sonda que `override_entry` cubre `0x8C0A4410`.

Con eso la atribucion notacion<->tabla sigue abierta, y el tercer intento la acota a un detalle
concreto:

3. Con el escenario del **tag** (`f4-teams-tag-order-abc`, el que si vio `stored_index` en su traza) y
   la sonda armada -se anuncia en stderr en los dos modos, `none` y `all`- **tampoco** aparece: el
   registro de la sonda tiene `tramo_callee`, `sample`, `override_entry` y `combat_counter_write`, pero
   ningun `action_selector_entry` ni `action_candidate_result`.

**Causa real, medida despues** (ver 8.5): no era el store gemelo, era la **ventana**. Con la sonda
completa la ventana es absoluta (0..4000 en el montaje probado) y el `ready` de esas corridas llega en
el frame 5957, asi que el sondeo descarta todos los stores. La hipotesis del gemelo `0x8C0A43C0` queda
**descartada**: se probaron los dos ganchos gemelos y se retiraron, porque usaban la ABI de
`0x8C0A4410` (`sp+8`/`sp+16` y sus literales) sobre otra funcion y podian emitir indices y actores
falsos. El modo correcto es sin sonda, como explica 8.5.

### 8.5 Atribucion notacion<->tabla: cerrada para el cargado (13 de octubre)

**Modo que funciona** para el `stored_index`: `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` **sin**
`KOFXI_UNI_PROBE_DIR`. Con la sonda completa la ventana es absoluta (0..4000 en el montaje probado) y
el `ready` de la corrida llega en el frame 5957, asi que el sondeo descarta todos los stores; sin
directorio de sonda el modo es solo-selector y usa ventana relativa ilimitada.

**Segundo detalle, medido**: con `KOFXI_C_FUNCS=all` el selector corre por el cuerpo C y los stores con
PC de invitado (`0x8C0A4460` indice, `0x8C0A4470` resultado) no ocurren, asi que no hay traza. Hay que
correr con la linea base (`KOFXI_C_FUNCS=none`).

**Resultado** (escenario `f4-input-charge-retention`, Ash, actor `0x8c19711c` = P1), en la corrida
limpia:

| candidato | accion devuelta | veces |
|---|---|---|
| **4** | **188 (el cargado de Ash)** | 10 |
| 18 | 4 / 6 | 14 / 13 |
| 19 | 5 / 0 | 14 / 13 |
| 0 | 305 (actor de P2) | 10 |

Es decir: **el comando cargado de Ash lo decide el candidato indice 4**, que en la tabla volcada
`0x8C12B3DC` es **`0x8C07CC98`**. La atribucion notacion<->tabla deja de ser indeterminada para C2: la
cadena entera queda `comando cargado -> candidato 4 (0x8C07CC98) -> su tabla de comandos`.

El mismo metodo cierra las demas clases con accion conocida: correr su escenario con
`KOFXI_C_FUNCS=none` y `KOFXI_UNI_ACTION_SELECTOR_TRACE=1` sin sonda, y leer el par
`(stored_index, status)` de `action_candidate_result` filtrando los que no devuelven -1.

### 8.6 Cuarto de circulo atribuido, y las dos clases comparten candidato (13 de octubre)

Mismo metodo (selector-only, `KOFXI_C_FUNCS=none`), escenario `f4-input-command-window-iori`:

| candidato | accion devuelta | veces |
|---|---|---|
| **4** | **191 (la especial de Iori)** | 2 |
| 4 | 184 (el control) | 3 |
| 18 | 4 | 4 |
| 19 | 0 | 5 |
| 0 | 308 (actor de P2) | 2 |

**El cuarto de circulo de Iori lo decide el candidato indice 4, el mismo que el cargado de Ash.** Es
decir: `0x8C07CC98` -indice 4 de la tabla `0x8C12B3DC`- es **la puerta comun de los comandos
especiales**, y la distincion entre notaciones (cargado contra cuarto de circulo) no ocurre en el
selector sino **dentro** de ese cuerpo o en la tabla que elija por personaje. La cadena queda:
`comando (cargado o cuarto de circulo) -> candidato 4 (0x8C07CC98) -> su reparto interno`.

Con esto las dos clases con accion medida (C2 cargado y C3 cuarto de circulo) quedan atribuidas al
candidato que las decide, que es lo que pedia la linea 230 del plan para poder comparar comandos
aceptados y rechazados en el mismo momento logico. El interior de `0x8C07CC98` es el siguiente paso: dice que tabla por personaje elige para separar 188 de
191. Primer vistazo al cuerpo generado (`fn_8c07cc98`, 0x8C07CC98..0x8C07CD30, 152 bytes): lee el
actor, hace `read32(actor)` y luego `read32(r1 + r0)` -un salto por tabla-, asi que **es un despachador
por personaje**, no el codigo de la notacion. Eso explica que cargado y cuarto de circulo compartan
candidato: la notacion se resuelve dentro, con la tabla de cada personaje.

### 8.7 La cadena completa del input y el formato del descriptor (13 de octubre)

Siguiendo el salto que faltaba:

1. **candidato 4 = `0x8C07CC98`** (152 bytes): lee el actor, `read32(actor)`, `read8(r1+r0)` (un byte de
   clase del personaje) y llama a **`0x8C07CD44`** con ese byte **+2** en `r5`, devolviendo su
   resultado. Es un despachador por personaje, no el codigo de la notacion.
2. **`0x8C07CD44` es el despachador de comandos** (1306 lineas en el codigo generado): llama a la
   **categoria de direccion `0x8C07A3E2`**, al **emparejador `0x8C07A920`** -el candidato ya transcrito
   en C-, al segundo probador `0x8C07A210`, y a un bloque de cuerpos por notacion (`0x8C07D114`,
   `0x8C07D494`, `0x8C07D51A`, `0x8C07D548`, `0x8C07D750`, `0x8C07DD12`, `0x8C07DD38`, `0x8C07EFAA`...).
3. **El emparejador `0x8C07A920`** (transcrito, `uni.c:10384`): lee la tabla que le pasa el despachador
   con `mov.w @(r0,r3)` + `extu.w`, y **recorta cada campo con `and #63`**, ocho veces.

**El formato del descriptor queda SIN RESOLVER, y esto es lo que se puede afirmar**: contar ocho
`and #63` en el matcher **no** cuenta campos. `uni.c:10425-10507` carga el buffer
`0x8C21408C + jugador*558`, toma su cursor `+284`, le resta el valor guardado en `sp+68` y aplica `&63`
con ramas de signo, y luego vuelve a hacer modulo tras `+63`: es **aritmetica de un buffer circular**,
un indice, no ocho campos de un descriptor. Ademas `0x8C07A990` es la direccion del **literal cuyo
valor es `0x8C21408C`** -la base de ese buffer-, no una tabla de comandos.

Lo que si esta establecido de la cadena: los saltos entre cuerpos
(`0x8C0A4410 -> 0x8C07CC98 -> 0x8C07CD44 -> 0x8C07A920`) y que las dos clases con accion medida pasan
por el candidato 4. El **formato** exige seguir los argumentos y los accesos concretos de `0x8C07CD44`
y `0x8C07A920`, que es donde se vera que tabla recibe cada uno y como la recorre.

**Cadena de saltos, establecida**: `input -> selector 0x8C0A4410 -> candidato 4 (0x8C07CC98, despacho
por personaje) -> despachador 0x8C07CD44 -> emparejador 0x8C07A920`. El **formato** del descriptor que
recorre ese matcher queda sin resolver, como se corrige arriba.

Lo que sigue abierto: el formato, la tabla concreta por personaje (la elige el despachador) y las clases
C4-C7, que siguen sin caracter medible.

### 8.8 Tamano de tabla del selector: los tres tamanos, medidos

El punto sin marcar del plan pide generalizar el selector a las ramas no recorridas por F3,
"incluidos los otros tamanos de tabla" (`plan-maestro-decomp-port.md:237-238`). Eso si esta medido:

- La eleccion es `(action_flags & 1) ? 6 : ((state_flags & selector_mask) ? 8 : 21)`, leida en el
  codigo del sondeo (`uni_probe.cpp`, emision de `action_selector_entry`), que calcula el tamano con
  los flags del actor (`+0x494`), el offset `0x8C0A449A` y la mascara `0x8C0A449C`.
- Las tres tablas estan **volcadas** de la ROM: `0x8C12B450` (6 entradas), `0x8C12B430` (8) y
  `0x8C12B3DC` (21).
- **Lo unico ejercitado es el tamano 21**: en las corridas del cargado y del cuarto de circulo la traza
  del selector reporta `candidate_table_size` por frame y es 21. Las ramas de 6 y 8 **no** estan
  ejercitadas: de ellas solo se tiene la formula que las elige (leida en el codigo) y las tablas
  volcadas, que es evidencia estatica. El plan pide generalizacion **ejercitada** (`plan:237-240`), asi
  que 6 y 8 siguen pendientes hasta que haya escenarios con `candidate_table_size` 6 y 8 y su
  equivalencia diferencial.

**Correccion (15 de octubre de 2026).** La primera afirmacion de ese punto vale para las corridas del
cargado y del cuarto de circulo, no para el lote entero: en el escenario del barrido de input
(`recomp/scenarios/f4-input-sweep-ash-oswald.toml`, el de la celda aceptada `f4-input-sweep-ash-oswald`)
la traza del selector registra **226 selecciones de la tabla de 6** en 300 frames, recorriendo **los seis
indices (0..5)**, con `action_flags_494 = 0x1`. Las constantes de la eleccion salen ademas leidas de la
RAM en esa corrida: `selector_mask_449c = 0x20000` y `state_offset_449a = 0x48C`. El tamano 8 sigue sin
ejercitarse de forma natural: 0 selecciones y ni una vez el bit `0x20000` de `actor+0x48C` en doce
escenarios (movimiento, agarres en los dos sentidos, KO, guardia, golpe al aire, carga, cambios,
partida de CPU, super y 30 golpes seguidos); su unica cobertura hoy es la forzada del verificador
(`forced table8 state94 ... PASS`). Medicion, cobertura de hojas por tabla y limites:
`f4-selector-table-sizes-2026-10-15.md` y su JSON.

La parte del mismo punto que **sigue abierta** es la equivalencia temporal/contexto CPU del selector,
que es la que el registro de la matriz deja cuantificada pero sin contrato verificado.

### 8.9 Verificador de metadatos de accion: PASS con 262144 casos

Existe y corre otro verificador util para este lote, que **no** habiamos usado:
`recomp/tools/verify_uni_action_metadata.cpp`, objetivo `kofxi_verify_uni_action_metadata`. Necesita la ROM
de datos, no un snapshot:

```sh
cmake --build build/recomp --target kofxi_verify_uni_action_metadata --parallel 8
build/recomp/kofxi_verify_uni_action_metadata decrypted/ax3201p01.fmem1.dec
# PASS: 262144 cases; action metadata r0, ordered reads, no external writes
```

Cubre **262144 casos** y comprueba tres cosas por caso: el **valor de retorno en `r0`** de la metadata de
accion, que **las lecturas se hacen en orden** y que **no hay escrituras externas**. Es una verificacion
masiva del comportamiento de la metadata -la que el matcher y los candidatos consultan- sobre la ROM real.

**Alcance exacto, para no sobrevalorarlo**: `verify_uni_action_metadata.cpp:45-53` compara **solo**
`0x8C0BD116` / `uni_8c0bd116`, y lo hace sobre **tablas sinteticas** en `0x8C900000`, verificando el
retorno en `r0` y que las lecturas van en orden. Es decir, el PASS de 262144 casos es valido para **esa
consulta de metadatos de accion**, y **no** cubre el despachador `0x8C07CD44` ni el emparejador
`0x8C07A920`, ni sus descriptores de comando ni las tablas por personaje.

**Que aporta y que no**: aporta una base amplia de que ese camino de metadata lee en orden y no escribe
fuera. **No** decodifica el formato del descriptor ni dice que tabla recibe cada candidato, que es lo que
sigue abierto en 8.5-8.7 y sigue **pendiente de seguimiento** (argumentos y accesos concretos de
`0x8C07CD44` y `0x8C07A920`); lo unico que acota es por donde **no** esta ese problema.

## 8.10 Lo que el recorrido de tablas es de verdad (15 de octubre)

§8.7 dejo el formato del descriptor sin resolver y con una lectura ya retirada (los ocho `and #63`).
Siguiendo el camino desde el cuerpo hasta el consumidor compartido, lo medido es esto:

1. **El emparejador de las tablas de notacion no es `0x8C07A920`, es `0x8C07F724`** (transcrito,
   `uni.c:11387`). Los cuerpos lo llaman asi: `fn_8c080dd0` (el cuerpo del candidato 11) pone
   `r5 = 0x8C12A2F0` (su tabla), `r6 = 1`, `r7 = 1`, un `0x0000FFFF` en pila y `r4` = el actor, y
   llama a `0x8C07F724`. Ese es el consumidor unico que el volcado de tablas describia.
2. **`0x8C07A920` es una consulta sobre el historial de entrada del jugador**, no un emparejador:
   `(indice, selector 0..8, referencia) -> u16`. Lo llaman doce sitios con selectores **constantes**
   1, 2, 3, 5 y 8 (medido en el codigo generado), y su primer argumento es el resultado de la
   categoria de direccion `0x8C07A3E2`, no el actor. Dentro: `cursor = read16(base + 284)`, las dos
   posiciones del anillo `(cursor - referencia + 64) mod 64` y `(... + 63) mod 64`, y lee
   `read16(base + 286 + ranura*4 + 2)` con `base = 0x8C21408C + jugador*558`. Es decir: **`&63` y
   `+63` son el rebote de un anillo de 64 ranuras**, y el bufer por jugador queda descrito por su
   aritmetica: 558 bytes de paso, cursor u16 en `+0x11C` y 64 registros de 4 bytes de `+0x11E` a
   `+0x21E`.
3. **El paso de tabla son 24 bytes y su palabra en `+20` es una mascara de gates.** La forma de cada
   gate en `uni_8c07f724`, leida en el codigo (para los bits 0 a 7 aparece como `tst #inmediato`, para
   los bits 8 a 14 la mascara llega en un registro cargado de un literal, que es lo que hizo que una
   primera pasada solo viera ocho):

   ```
   r0 = read32(entry + 20)
   tst <mascara>, r0      ; bit k del paso
   bt  <siguiente gate>   ; bit APAGADO -> pasa al siguiente gate, sin llamar a nada
   ...                    ; bit ENCENDIDO -> llama a su helper (p.ej. 0x8C0A3D98(actor, k))
   cmp/eq #255, retorno   ; el helper devuelve un byte; 0xFF = fallo
   bf  <siguiente gate>   ; si NO fallo -> siguiente gate
   entry += 24            ; si fallo -> el paso se RECHAZA: se avanza al paso siguiente
   bra L_8C07FE26
   ```

   Y `L_8C07FE26` es la continuacion del recorrido: incrementa un contador y lo compara con el conteo
   que le pasa el llamante (`r6`: 1 en el cuerpo de una sola orden), y mientras queden pasos vuelve a
   `0x8C07F850` —la cadena de gates— con el puntero ya avanzado; si se agotan, sigue por `0x8C07FE40`.

   **Mapa de roles de la palabra `+20` (leido sitio por sitio, no por extractor).** Recorriendo las
   dieciseis lecturas de `entry+20` de la funcion, la palabra no hace una sola cosa: hay al menos
   **tres cadenas** sobre ella y dos selectores de valor. `—` = sin selector.

   | mascara | bit | sitio | rol medido (leido en el codigo generado) |
   |---|---|---|---|
   | `0x0001` | 0 | `0x8C07F8AA` | **veto**: `0x8C0A4158(actor)` debe devolver ≠ 0 |
   | `0x0002` | 1 | `0x8C07F8D8` | **veto**: idem (misma condición que el bit 0) |
   | `0x0004` | 2 | `0x8C07F8F8` | **veto**: `0x8C0A3D98(actor, 0)` ≠ `0xFF` |
   | `0x0008` | 3 | `0x8C07F922` | **veto**: `0x8C0A3D98(actor, 1)` ≠ `0xFF` |
   | `0x0010` | 4 | `0x8C07F958` | **veto**: `0x8C0A3E64(actor, 0)` ≠ `0xFF` |
   | `0x0020` | 5 | `0x8C07F982` | **veto**: `0x8C0A3E64(actor, 1)` ≠ `0xFF` |
   | `0x0040` | 6 | `0x8C07F9AC` | **veto**: `0x8C0A3F50(actor, 0)` ≠ `0xFF` |
   | `0x0080` | 7 | `0x8C07F9E0` | **veto**: `0x8C0A3F50(actor, 1)` ≠ `0xFF` |
   | `0x0100` | 8 | `0x8C07FA0C` | **veto** (`0x8C0A4070(actor, 0)` ≠ `0xFF`) y, en la cadena de commit, `actor+0x4A0 \|= 8` |
   | `0x0200` | 9 | `0x8C07FA38` | **veto** (`0x8C0A4070(actor, 1)`) y, en commit, `actor+0x4A0 \|= 16` |
   | `0x0400` | 10 | `0x8C07FA72` | **veto**: `0x8C07FF10` (`uni_normal_attack_is_far`, ya en C) |
   | `0x0800` | 11 | `0x8C07FA98` | **veto**: `0x8C07FF10` |
   | `0x1000` | 12 | `0x8C07FC44` | **calculo**, no veto: `0x8C0BD39E(1, descriptor, read16(actor+234))` → byte a `sp+16` |
   | `0x2000` | 13 | `0x8C07FABE` / `0x8C07FCCA` | **veto** (`0x8C0A41A2(actor, 0)`, falla con **0**) y **commit** (`actor+0x4A0 \|= 1`) |
   | `0x4000` | 14 | `0x8C07FAEA` / `0x8C07FD0A` | **veto** (idem) y **commit** (`\|= 2`) |
   | `0x8000` | 15 | `0x8C07FB0C` / `0x8C07FD54` | **veto** (idem, leido) y **commit** (`\|= 4`) |
   | `0x10000` | 16 | `0x8C07F854` | **selector de valor**: copia `sp+44` o `sp+42` a `sp+46` (sin helper ni rechazo) |
   | `0x40000` | 18 | `0x8C07FBE0` | **selector de valor**: `sp+4 = 1` o el retorno de `0x8C07F6C0(actor, read16(entry))` |
   | — | — | `0x8C07F89C` | **test de palabra completa**: si `entry+20 == 0` salta a la cadena de commit (`0x8C07FB34`) |

   Es decir: los **vetos** (bits 0 a 11, y los 13 a 15 en la primera cadena) son los que pueden
   rechazar el paso (avanzando 24 bytes), el **calculo** del bit 12 y los dos **selectores** alimentan
   valores, y los **commit** (bits 8, 9, 13, 14 y 15) escriben en el actor y saltan al camino de
   aceptacion `0x8C07FE20`. La misma palabra sirve a las tres cosas segun la cadena que la lea, y por
   eso una tabla de «gate → helper» se queda corta: esto es un mapa de roles, y esta leido sitio por
   sitio.

   **Lo que sigue sin mapear**: el *significado* de los bits (no hay nombre para ellos en el
   repositorio), el camino de aceptacion (`0x8C07FE20`/`0x8C07FE40`), los **cuerpos** de los helpers
   de los bits 10, 12 y 13 a 15 (`0x8C07FF10` esta en C; `0x8C0BD39E` y `0x8C0A41A2` no se han leido)
   y si otras funciones leen el mismo `+20` con mascaras distintas. Las dieciseis lecturas de
   `entry+20` **de esta funcion** si quedan clasificadas arriba.

   Los primeros 24 bytes de tres tablas encajan con ese paso de seis palabras:

   | tabla | 24 bytes (6 palabras) | `+20` |
   |---|---|---|
   | `0x8C12A2F0` (cuerpo `0x8C080DD0`) | `0x2000010E 0x00002000 0x00000004 0 0 0x00001000` | `0x00001000` |
   | `0x8C12A338` (cuerpo `0x8C080CD0`) | `0x05000042 0x00000500 0x00000004 0 0 0x00010004` | `0x00010004` |
   | `0x8C12A368` (cuerpo `0x8C080D10`) | `0x030000AC 0x00000300 0x00000004 0x00700000 0x00000070 0` | 0 |

   Nota de metodo: el `bt` del gate salta cuando el bit esta **apagado** (en el codigo emitido,
   `c.t = (r0 & mask) == 0`), asi que un bit claro **no** rechaza el paso; lo que rechaza es un gate
   activo cuyo helper devuelve `0xFF`.

   **Contraste mecanico, para saber cuanto falta**: `scripts/audit_uni_f724_gates.py` enumera las
   lecturas de `entry+20` de la funcion sin omitir ninguna. Su salida actual: **27 lecturas**, de las
   que resuelve la mascara en **15** y marca **12 como `SIN RESOLVER`** (el literal se carga mas atras
   de su ventana) y no alcanza a ver el rechazo (`add #24`) por distancia. O sea: la tabla de arriba
   es la lectura a mano de 16 sitios y **no** el mapa completo; el script dice exactamente que falta y
   se puede volver a correr. Esta sucesion de extractores ya perdio hechos una vez, asi que a partir de
   aqui la tabla y el script se cotejan entre si: cuando discrepen, gana el cotejo.

**Lo que corrige**: el «formato del descriptor» no se resuelve contando `and #63` (eso es el anillo de
entrada) ni contando cuantos `tst` hay: el paso es de 24 bytes y su palabra `+20` es una **mascara de
gates** (al menos 16 medidos, bits 0 a 15, y con lecturas del mismo word todavia sin resolver) que el
recorrido evalua en orden, rechazando el paso solo cuando un gate activo falla. Ademas, el conteo que
publica `f4-input-command-tables-dump-2026-10-12.md` es de **palabras**, no de registros: la tabla de
«1 entrada» son 6 palabras (un paso) y las de «24 entradas» hay que releerlas con ese paso de 24
bytes, no con un puntero por entrada.

**Que evalua cada helper (medido).** El «fallo» de un gate depende del helper: `0x8C0A4158` (bits 0 y
1) devuelve 0/1 y falla con 0; la familia `0x8C0A3D98`/`3E64`/`3F50`/`4070` (bits 2 a 9) devuelve un
byte que falla con `0xFF`; los gates de los bits 10 a 14 llaman a `0x8C07FF10`, `0x8C0BD39E` y
`0x8C0A41A2`, que **no** se han leido.

`0x8C0A4158(actor)` (60 bytes) es una **conjuncion de cuatro pruebas** que devuelve 1
solo si todas pasan: `(read32(actor + 0x498) & 0x2000) != 0`, `(read32(actor + 0x490) & 0x2000) != 0`,
`read32(actor + 0x1C) < 0` y `read16(actor + 2) >= 544`. El campo `+2` es la Y del actor, asi que la
ultima es «en el suelo».

**La familia `0x8C0A3D98` / `3E64` / `3F50` / `4070`, leida entera.** Las cuatro tienen la misma
forma: sacan `clase = (read32(actor + 0xDC) & 12) >> 2`, encadenan vetos que devuelven **255** y, si
ninguno aplica, delegan con `bsr 0x8C0A3CAC` pasando `(clase, selector)` y devuelven su resultado. Los
vetos **comunes** a las cuatro, en orden:

1. `(read32(0x8C35BF24) & 0x00010100) != 0` → 255. Es el **word global de flags** que ya aparece en el
   fin de ronda y en el time-out (allí el bit era `0x00040000`).
2. `read8(0x8C27CBA9 + clase * 504) == 1` → 255, con el paso por jugador (`504 = 0x1F8`).
3. `(read32(actor + 0x490) & 0x2000) != 0` → 255.
4. `(read32(actor + 0x48C) & 0x00076000) != 0` → 255.

Y el veto **propio** de cada una, que es lo que distingue a los pares de bits:

| helper | bits del gate | veto propio (sobre `actor + 0x49C`) | byte propio |
|---|---|---|---|
| `0x8C0A3D98` | 2 y 3 | `& 0x00400000` | — |
| `0x8C0A3E64` | 4 y 5 | `& 0x01000000` y `& 0x10000000` | — |
| `0x8C0A3F50` | 6 y 7 | `& 0x02000000` y `& 0x20000000` | `read8(actor + 0x4F0) & 192` |
| `0x8C0A4070` | 8 y 9 | `& 0x00800000` | `read8(actor + 0x4A0) & 31` |

Es decir: las cuatro condiciones del paso se eligen por bits de `actor+0x49C` (y dos de ellas añaden un
byte del actor), y todas comparten los mismos cuatro vetos de status/global.

**Sigue abierto**: los helpers de los bits 10 a 14 (`0x8C07FF10`, `0x8C0BD39E`, `0x8C0A41A2`), qué
significan los bits y bytes que sí se leen (no hay nombre para ellos en el repositorio), qué hace
`0x8C0A3CAC(clase, selector)`, el camino de aceptación (`0x8C07FE40`) y cómo entran las tablas por
(clase de dirección × clase de pulsación) (`0x8C12A470/A494/A4E8`).
