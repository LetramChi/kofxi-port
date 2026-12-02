# Pruebas de clase del roster para F4 (2026-10-11)

> Destino previsto: `docs/research/f4-roster-class-tests-2026-10-11.md`. Documento de sólo lectura sobre
> código y artefactos ya existentes para las secciones §1–§6. No cierra el lote
> *Personajes*: convierte el inventario en un plan de pruebas ejecutable.
>
> **Actualización (2026-10-11):** las clases R1 (representante Kyo) y R2 (representante Iori y
> excepción Ash) se implementaron y ejecutaron; §7 registra el resultado con su evidencia y §8 los
> huecos de esta tanda. Los escenarios y las celdas citados en §4 para R1/R2 ya **existen**; los de R3
> y R4 siguen sin construir.
>
> Complementa `docs/research/f4-roster-inventory-2026-10-11.md` (inventario de los 43 `.UNI`,
> clases estructurales y excepciones). El inventario cubre el «inventario completo» del plan
> (`docs/plans/plan-maestro-decomp-port.md:234`); este documento cubre su otra mitad, «pruebas de
> cada clase y excepción», agrupando el roster en el menor conjunto de clases que un observable del
> arnés actual puede separar, y da **un plan por clase** con su ruta, sus direcciones, su observable
> y su criterio de fallo.

---

## 1. Resultado en una línea

El roster de 43 `.UNI` se reduce a **4 clases separables por un observable**, una por canal de
medida: **R1** cuerpo compartido sin objeto ni gate (muestra por frame), **R2** cuerpo que emite
objeto de proyectil (muestra de objetos + flujo de sonda), **R3** cuerpo con agarre por comando y
gate de recursos (flujo de sonda + diagnósticos `resources`/`health`), **R4** UNI reducida (parser
estructural *offline*, todavía sin ruta de versus). Cada clase lleva un representante y una
excepción, y una ruta concreta del repositorio.

Las variantes estructurales del inventario que **no** son clases de prueba (sub-clases de familia
Sec6/7/8/9/20 y clase de descriptor runtime) quedan como huecos (§6), no como clases, porque hoy
ningún observable del arnés las distingue.

---

## 2. Observables disponibles (lo que puede separar una clase)

Un test de clase sólo vale si su observable existe ya en el arnés. Éstos son los canales
instalados y sus direcciones.

| Canal | Cómo se arma | Campos / direcciones | Fuente |
|---|---|---|---|
| **O1** muestra de jugador por frame | cualquier escenario de `scripts/run_recomp_versus.py` | `char_id` (+0xEA), `actionID` (+0xEC), `x/y` (+0/+2), `point` (**team+0x53**, corregido el 19-oct-2026), `leader` (bit `0x80` de las flags del miembro), `health/stun/guard` (team+0x150+point*0x20 +4/+8/+10), `held` | `recomp/devices/versus.cpp`; `kTeam=0x27CB54`, `kStride=0x1F8`; corrección en [ord01-cierre-point-2026-10-19.md](../runtime/ord01-cierre-point-2026-10-19.md) |
| **O2** muestra de objetos | `KOFXI_VERSUS_SAMPLE_OBJECTS=1` | tabla `0x8C217FD0` (12 entradas), `descriptor` (+0xDC), `char_id` (+0xEA), `actionID` (+0xEC), `active_box_mask` (+0x39E), `ram_hex` | `recomp/devices/versus.cpp:245-261` |
| **O3** banderas de selector | `KOFXI_VERSUS_SELECTOR_FLAGS=1` | `action_flags` (+0x494), `state_flags` (+0x48C), `state_mask 0x0A449C`, `state_offset 0x0A449A`, `candidate_table_size` | `recomp/devices/versus.cpp:286-296` |
| **O4** flujo de sonda UNI | `--uni-probe <UNI>` + `--uni-first/--uni-last` (en la celda de matriz, campo `uni_probe`); o `KOFXI_UNI_PROBE_DIR` + `KOFXI_UNI_RELATIVE=1` | eventos de contacto/`action_write`; callback de pares `0x8C0B476C`, cola `0x8C0B4D10`, `uni_record_contact_pair` `0x8C0B4C86` (+86/+87/+88) | `scripts/run_recomp_versus.py:150-171`; `projectile-clash-ash-iori-2026-10-10.md:85-96` |
| **O5** diagnósticos de anfitrión | `resource_controls` / `health` / `cpu` en el TOML del escenario | recursos `0x8C27CBDC + side*0x1F8` (+0 y +4 = los dos medidores); salud `team+0x150+point*0x20+4`; CPU = bits `0x100/0x200` del descriptor (`+0xDC`) | `recomp/devices/versus_resource_control.h`; `scripts/run_recomp_versus.py:120-145` |
| **O6** diferencial por cuerpo (entradas y ciclos) | `KOFXI_UNI_ENTRY_SNAPSHOT_PC=<pc del store>`(+`KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=N`), luego `python3 scripts/uni_verify_probe.py <probe_dir> <0xADDR> --entry <tallo>` | comparador `build/recomp/kofxi_verify_uni_scene_transition` con `--state-driver`; compara retorno, accesos ordenados, RAM y ciclos | `scripts/uni_verify_probe.py:1-14`; `f4-movement-perframe-2026-10-11.md:1-10` |
| **O7** estructura *offline* | `scripts/uni_coverage.py`, parser `UNIFile.parse` | secciones presentes, longitud de Sec2, capacidad de Sec10 | `uni-sec2-corpus.md:66-68`; `uni-experiment-findings.md:32-37` |

Recordatorio de eje de medida: la línea base es **`KOFXI_C_FUNCS=none`** y el candidato es el
mismo binario (`f4-mechanic-matrix-spec.toml:15`); la comparación la hace
`scripts/compare_recomp_manual_c.py`, invocado por `scripts/run_f4_matrix.py`
(`run_f4_matrix.py:150-175`).

---

## 3. Por qué este corte

Cortes considerados y **descartados**:

1. **Un test por `.UNI` (43).** No hay observable que distinga los archivos entre sí: la mayoría de
   personajes comparten el mismo cuerpo de combate y la misma familia de guion; el test sería el
   mismo repetido 43 veces.
2. **Corte estructural puro `Completa`/`Reducida` (2).** Es correcto para el parser, pero deja
   fuera distinciones que sí son observables en runtime: un proyectil y un agarre por comando
   producen eventos distintos bajo el mismo cuerpo compartido.
3. **Sub-clases de familia {Sec6:30, Sec7:31, Sec8:31, Sec9:32, Sec20:30}.** No son clases de
   comportamiento: la alineación Sec6/Sec8 con la gramática Sec4 es «candidata, no semántica
   ejecutada» y no hay dispatch ni lectura runtime demostrados (`uni-auxiliary-opcodes.md:12-15`,
   `uni-ghidra-mapping-2026-09-21.md:105-107`). No hay observable ⇒ no hay clase (§6.4).
4. **Clase de descriptor runtime (`0x8C35B058`, base `0x8C35B1FC`, stride `0x98`).** Sólo está
   observada para 3 personajes (Ash=2, Oswald=3, Shen=4); sin captura por personaje no se puede
   etiquetar al resto (`uni-ram.md:247-278`) ⇒ hueco, no clase (§6.3).

**Corte elegido (4 clases).** Cada clase exige un canal de observable distinto, y basta ese canal
para separarla de las otras tres: R1 se mide con la muestra por frame (O1/O6), R2 necesita además la
muestra de objetos (O2/O4), R3 necesita el flujo de sonda de contacto con diagnóstico de recursos
(O4/O5), y R4 no tiene muestra runtime en absoluto y se mide estructuralmente (O7). Ninguna clase se
distingue por nombre de personaje sino por **qué canal hace falta para verla**, que es lo que
`roster: clases compartidas y excepciones del resto de personajes` pide
(`f4-mechanic-matrix-spec.toml:29`).

| Clase | Definición | Observable | Miembros (medidos) | Representante | Excepción |
|---|---|---|---|---|---|
| **R1** | Cuerpo compartido: combate sin emitir objeto ni consumir gate de recursos | O1/O6 | ~35 de los 40 con nombre (todo lo no clasificado en R2/R3) | **Kyo Kusanagi** (0x1E, `0064_001E.UNI`) | **Clark Still** (0x10, `0036_0010.UNI`) — Sec1[0] fuera de rango |
| **R2** | Cuerpo que emite un objeto de proyectil propio | O2/O4 | Ash (0x00), Iori (0x1F) — únicos medidos | **Iori Yagami** (0x1F, `0066_001F.UNI`, acción 191) | **Ash Crimson** (0x00, `0004_0000.UNI`, 188/189 fuerte) |
| **R3** | Cuerpo con agarre por comando + gate de recursos (supercancel) | O4/O5 | Shen (0x02) — único medido | **Shen Woo** (0x02, `0008_0002.UNI`, 206→207→216) | **Receptor**: Benimaru (0x05, `0014_0005.UNI`) / Adelheid (0x23, `0074_0023.UNI`) |
| **R4** | `.UNI` reducida: sin configuración, sin Sec1/13-16/18-20 | O7 (y O1 cuando sea alcanzable) | 0083_0028, 0087_0030, 0089_0031 | **0083_0028** (Sec2 de 320 B, 43 entradas Sec4) | **0087_0030 / 0089_0031** (sin Sec4 ni Sec2) |

---

## 4. Plan por clase

### R1 — Cuerpo compartido (combate sin objeto ni gate)

**Hipótesis.** Los personajes de R1 comparten el mismo camino de status/combate: bajo el mismo
guion, la serie de `actionID`, posición y vida por frame de Kyo debe coincidir entre la línea base
traducida (`KOFXI_C_FUNCS=none`) y el candidato, y cada cuerpo transcrito debe dar el mismo retorno,
accesos, RAM y **ciclos** en el diferencial por entrada.

**Ruta.**
- Escenario de versus: copia de `recomp/scenarios/f4-movement-ash-oswald.toml` con
  `p1.team=["kyo","terry","ryo"]` (Kyo en P1), ~240–600 frames. Se selecciona por nombre, que ya
  existe en `ROSTER` (`scripts/run_recomp_versus.py:14-17`).
- Celda nueva en `docs/research/runtime/f4-mechanic-matrix-spec.toml` (mismo patrón que
  `f4-movement-ash-oswald`: `base_env=KOFXI_C_FUNCS none`, `candidate_env` con el lote transcrito,
  `boot_activated` y `callees_still_original` **declarados**, o la fila se rechaza:
  `run_f4_matrix.py:52-58`).
- Diferencial por cuerpo: armar la sonda con `KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C075A2C` (driver) y
  `0x8C06E3A8` (commit) más `KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=10`, y correr
  `python3 scripts/uni_verify_probe.py <probe_dir> 0x8C075A2C --entry entry-8c075a2a` (y el de
  `0x8C06E3A8` con `--entry entry-8c06e3a6`: el tallo es el primer store PC menos dos).

**Direcciones.** Driver/estado `0x8C075A2C`, `0x8C06E3A8` (sitio de commit `0x8C06E538`),
`0x8C076870`, `0x8C0DC6B4`; selector cercano/lejano `0x8C07FF10`; despacho de acción de input
`0x8C0A4410`; campos del actor `+0xEA`, `+0xEC`, `+0x8C`, `+0x29C`, `+0x2A4`, `+0x29E`; salud/stun/
guard en `0x8C27CB54 + side*0x1F8 + 0x150 + point*0x20 (+4/+8/+10)`; descriptor/clase
`0x8C35B058` / base `0x8C35B1FC + class*0x98` (inventario §1, Tabla C).

**Observable.** Serie por frame de `sample.players[].{actionID,x,y,health,stun,guard}` de Kyo y del
rival, y flujo de eventos de la sonda; más el resultado de `uni_verify_probe` (N/N entradas y
ciclos).

**Fallo.** Cualquier frame con `actionID`/posición/vida distintos entre base y candidato; recuento
de muestras o de eventos distinto; cualquier entrada del diferencial que dé `< N/N` o reviente por
ciclos; o que el snapshot de descriptor de Kyo no coincida con la fila `0x8C35B1FC + class*0x98`
(esto último hoy sólo aplicable a los 3 personajes con clase observada).

### R2 — Cuerpo con proyectil (objeto propio)

**Hipótesis.** El personaje instala un objeto transitorio en la tabla `0x8C217FD0` con su propio
`char_id`/`actionID` y una máscara de caja activa, y en el choque los dos objetos se neutralizan.

**Ruta.**
- Escenarios existentes: `recomp/scenarios/projectile-control-iori.toml` (Iori dispara) y
  `recomp/scenarios/projectile-clash-ash-iori.toml` (choque 188/189 vs 191).
- Celda de matriz con `KOFXI_VERSUS_SAMPLE_OBJECTS=1` y `uni_probe = fs_extracted/0066_001F.UNI`
  (Iori) y `fs_extracted/0004_0000.UNI` (Ash); `uni_first/uni_last` cubriendo el disparo
  y el choque (patrón de `f4-contact-projectile-clash-far-whiff`).

**Direcciones.** Tabla de objetos `0x8C217FD0` (12); campos `descriptor +0xDC`, `char_id +0xEA`,
`actionID +0xEC`, `active_box_mask +0x39E`, `facing +0x8C`, `x/y +0/+2`; callback de pares
`0x8C0B476C`, cola `0x8C0B4D10`, `uni_record_contact_pair 0x8C0B4C86`; efecto de daño `0x8C0A5378`.
Fixture Iori `0066_001F.UNI`, Ash `0004_0000.UNI`.

**Observable.** Entrada del array `objects[]` con `char_id` 191 (Iori) o 188/189 (Ash), su
`active_box_mask` y su `actionID`; en el choque, la neutralización recíproca (Ash pasa su proyectil
de acción 0→1 y máscara `0x03`→0, Iori desaparece de la tabla) y la ausencia de daño a personajes
(`projectile-clash-ash-iori-2026-10-10.md:82-96`).

**Fallo.** El objeto no aparece en `objects[]`; su `active_box_mask` no se activa en el frame
esperado; su `ram_hex` diverge; o en el choque uno de los dos objetos sobrevive / se aplica daño a
un luchador. Para la excepción de Ash, además: que no se vean los **dos** contactos recíprocos tipo
`0x10` en +88 o que no se neutralicen ambos.

### R3 — Agarre por comando + gate de recursos

**Hipótesis.** El personaje encadena el agarre por comando (206→207) y, con ambos medidores ≥ coste,
el supercancel 216; el receptor recibe un daño dependiente de su propia tabla. La clase se prueba
forzando el estado que la ruta natural no alcanza.

**Ruta.**
- Escenarios existentes: `recomp/scenarios/shen-warmup-supercancel-adelheid.toml` (2500 frames, la
  ruta **sí** llega a 216 en el frame 2326) como base; `shen-recorded-grab-supercancel-adelheid.toml`
  (360 frames, sólo llega a 206/207) como control negativo; `shen-supercancel-resources-111-112.toml`
  para el gate por los dos medidores.
- Diagnóstico de anfitrión: `resource_controls` escribe los dos medidores en
  `0x8C27CBDC + side*0x1F8` (+0 y +4) para forzar 111/112 sin jugar la ronda; `health` fuerza la
  vida del punto activo (`team+0x150+point*0x20+4`) para alcanzar KO/retirada; `cpu` marca un lado
  como CPU si se necesita la ruta de decisión.

**Direcciones.** Despacho de input `0x8C0A4410`; clasificación de acción `0x8C0B6388` (+resolver
`0x8C0BCA26`); clasificación de transición `0x8C07EE94`; gate de recursos `0x8C07E94C`; tabla de
validadores `0x8C12A440` (índice 5); lector de recursos `0x8C0A5A50`; recursos
`0x8C27CBDC + 0x1F8*side + 4*index`; costes pendientes `actor+0x4A6+52+6*i+2*j`; contacto
`0x8C0B4C86`; daño `0x8C0A500C`, `0x8C0A522C`, `0x8C0A52CA`, `0x8C0A5378`.

**Observable.** Cadena de `actionID` 206→207→216 en `sample.players[]` y en el flujo de la sonda
(`action_write`), junto al evento `resource_override` del anfitrión en el frame forzado
(`versus_resource_control.h`, `resource_override`); y, para la excepción, los componentes de daño
del receptor (Benimaru termina en 68, Adelheid en 66).

**Fallo.** Con ambos medidores ≥112 (el gate exige ≥112 en los dos: `0x8C07E94C` devuelve 1 sólo si
las dos comparaciones pasan, `f4-shen-warmup-supercancel-2026-10-10.md:309-311`) la acción 216 no
aparece; el `resource_override` nunca se aplica (el runner aborta con «requested resource control
was not applied», `versus.cpp:716-717`); o los componentes de daño del receptor divergen del
baseline capturado. Control negativo: el escenario grabado de 360 frames **no** debe alcanzar 216.

### R4 — UNI reducida

**Hipótesis.** Los tres sidecars sin entrada de configuración no siguen el layout de la clase
Completa y el parser actual, que lo asume, no los lee bien; y no son seleccionables en versus.

**Ruta.**
- Hoy **no hay ruta runtime**: los índices `0x28/0x30/0x31` no están en `ROSTER`
  (`scripts/run_recomp_versus.py:14-17`) y `unavailable()` rechaza `id >= 40` («Atomiswave roster,
  not the PS2 additions»), que es exactamente el `0x28` (`recomp/devices/versus.cpp:~107`).
- Offline: `scripts/uni_coverage.py` y `UNIFile.parse` sobre los sidecars para medir secciones,
  longitud de Sec2 y capacidad de Sec10.
- Para llegar a runtime hay que cerrar antes el hueco G1 (§6).

**Direcciones.** Config opcional en el encabezado; Sec2 de 320 B (cola de 104 B); capacidad de Sec10;
secciones `{10,11,12,22}` en 0087/0089; clasificador de descriptor `0x8C35B058` / base
`0x8C35B1FC + class*0x98`.

**Observable.** Resultado estructural del parser (secciones presentes/ausentes, `0083_0028` con Sec2
de 320 B y 43 entradas Sec4; `0087_0030`/`0089_0031` con 38 y 12 animaciones recuperables de Sec10)
y, una vez exista ruta, la muestra por frame de O1.

**Fallo.** El parser devuelve el layout Completa (lee configuración en +4 y dimensiona Sec10 a
~1024) para un archivo reducido — que es el defecto declarado (`uni-experiment-findings.md:29-37`);
o que `0087_0030`/`0089_0031` se clasifiquen como portadores de Sec4/Sec2; o que el runner siga
rechazando la selección (no es un fallo del test sino el hueco G1 sin cerrar).

---

## 5. Qué falta cerrar primero (huecos que bloquean clases o excepciones)

1. **G1 — Ruta de versus para la UNI reducida.** `0x28/0x30/0x31` no están en `ROSTER` y
   `unavailable()` rechaza `id>=40`; además su identidad es desconocida (`roster.lua:31,45`). Sin
   esto, R4 sólo se prueba offline y no tiene observable runtime.
2. **G2 — Captura por personaje.** Sólo hay ruta de captura real para Ash, Oswald, Shen, Kim, Iori,
   Benimaru, Adelheid y Gato. R1/R2/R3 con cualquier otro representante (Kyo, Clark, Terry…) exigen
   capturar el cuerpo transcrito con `KOFXI_UNI_PROBE_DIR`/`KOFXI_UNI_ENTRY_SNAPSHOT_PC` para ese
   personaje antes de poder armar la celda.
3. **G3 — Clase de descriptor por personaje (G2 del inventario).** `0x8C35B058` / `+0x9C` sólo se ha
   observado para 3 personajes; sin la captura por personaje la clase de tabla no es un observable y
   no puede ser clase de prueba.
4. **G4 — Rutas auxiliares Sec6/Sec8.** No hay dispatch Sec7→Sec6 / Sec9→Sec8 ni lectura runtime de
   una animación de Sec6/Sec8, así que las sub-clases de familia no son separables por un observable
   (`uni-auxiliary-opcodes.md:12-15,190-191`).
5. **G5 — Excepciones sin arnés dedicado.** Sec1[0] de Clark (2 entradas fuera de rango,
   `plan-uni-secciones-abiertas.md:875-880`); las entradas Sec4 sin enlace de Shion (146) y Magaki
   (0) nunca ejecutadas; la cola de 104 B de Sec2 de `0083_0028` sin consumidor demostrado; el Sec12
   de Malin/Benimaru sin ruta de prueba.
6. **G6 — Celdas de roster en la matriz.** La condición `roster: clases compartidas y excepciones del
   resto de personajes` sigue en `uncovered_conditions` (`f4-mechanic-matrix-spec.toml:29`); las 15
   filas aceptadas no son filas de roster (`f4-matrix-accepted-2026-10-11.md`). Cada celda nueva debe
   declarar `boot_activated` y `callees_still_original` o el runner la rechaza
   (`run_f4_matrix.py:52-58`).

---

## 6. Límites y procedencia

- §1–§6 son un plan; sus rutas existen hoy (`scripts/run_recomp_versus.py`,
  `scripts/run_f4_matrix.py`, `scripts/uni_verify_probe.py`, `recomp/scenarios/*.toml`). Las celdas y
  escenarios de §4 que §7 ejecutó ya **existen**; los de R3 y R4 siguen **propuestos**, no creados.
- La línea base de toda celda es `KOFXI_C_FUNCS=none`, nunca `env -u`
  (`f4-mechanic-matrix-spec.toml:15`).
- Los representantes R2/R3 (Iori/Ash, Shen) y sus escenarios ya existen; R1 (Kyo) y R4 (0083_0028)
  son propuestas a partir del inventario. Clark (0x10) y Benimaru/Adelheid (0x05/0x23) fueron
  elegidos por ser las excepciones con evidencia en el repositorio, no por conveniencia de ruta.
- Fuentes principales: `docs/research/f4-roster-inventory-2026-10-11.md` (clases, excepciones,
  huecos); `docs/research/runtime/f4-mechanic-matrix-spec.toml` y `f4-matrix-accepted-2026-10-11.md`
  (matriz y su alcance); `f4-movement-perframe-2026-10-11.md` (ruta O6);
  `f4-shen-warmup-supercancel-2026-10-10.md` (gate y diagnósticos);
  `projectile-clash-ash-iori-2026-10-10.md` (ruta O2/O4); `recomp/devices/versus.cpp` y
  `recomp/devices/versus_resource_control.h` (observables y diagnósticos).

---

## 7. Pruebas de clase ejecutadas (2026-10-11)

Se ejecutaron las clases que la ruta existente ya cubre: **R1** (representante Kyo) y **R2**
(representante Iori y excepción Ash). Cada una se corrió con

```
python3 scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml --only <celda>
```

La base de cada celda es `KOFXI_C_FUNCS=none` sobre el mismo binario
(`build/recomp/games/kofxi/kofxi_boot`); el candidato es la configuración que declara la celda. Las
tres celdas dieron `status=pass` y quedaron aceptadas (`status=pass` **y** `boot_activated`); no se
ajustó ninguna celda para que pasara.

| celda | clase | personajes | frames | observable medido | estado |
|---|---|---|---|---|---|
| `f4-roster-r1-kyo-shared-body` | R1 | Kyo (P1) vs Oswald (P2) | 240 | muestra por frame (O1) | pass, aceptada |
| `f4-roster-r2-iori-projectile` | R2 | Ash (P1) vs Iori (P2) | 180 | objetos (O2) + sonda (O4) | pass, aceptada |
| `f4-roster-r2-ash-strong` | R2 excepción | Ash (P1) vs Iori (P2) | 180 | objetos (O2) + sonda (O4) | pass, aceptada |

### 7.1 R1 — cuerpo compartido, representante Kyo (0x1E)

- **Ruta construida.** Escenario nuevo `recomp/scenarios/f4-roster-r1-kyo-shared-body.toml`: el mismo
  guion de acciones que `f4-movement-ash-oswald.toml` (caminar 10–50, agacharse 60–100, salto
  110–120, volver 130–160) con `p1.team = ["kyo","terry","ryo"]`. La celda de matriz no arma la sonda
  UNI: la clase R1 se separa por la muestra por frame (O1), no por el flujo de la sonda; la sonda se
  usa aparte para el diferencial por cuerpo de la captura (más abajo).
- **Observable y resultado.** 240/240 frames con la serie de `actionID`/`x`/`y`/vida de Kyo y del
  rival **idéntica** entre base y candidato (`sample_state_first_divergence = null`,
  `observable_event_first_divergence = null`); RAM de luchador completa igual en los 240 frames;
  **0 frames con diferencia de ciclos** (`frame_cycle_difference_count = 0`). Entran los **once**
  cuerpos C declarados (`uni_8c06e3a8`, `uni_8c076870`, `uni_8c0dc6b4`, `uni_8c076eac`, `uni_8c076ede`,
  `uni_8c0773f8`, `uni_8c07cbd8`, `uni_8c09eb60`, `uni_8c0a4a78`, `uni_8c0cf610`, `uni_8c0bca26`, con
  `kofxi C override entered: <dirección> <nombre>` en el stderr del candidato).
- **Lectura.** Kyo recorre el mismo cuerpo de movimiento/estado que Ash bajo el lote transcrito: la
  hipótesis de clase R1 («el mismo camino de status/combate») se sostiene para el representante.
- **Diferencial por cuerpo (O6).** Captura nueva de las entradas de Kyo
  (`KOFXI_C_FUNCS=none`, `KOFXI_UNI_ENTRY_SNAPSHOT_PC=0x8C075A2C,0x8C06E3A8`,
  `KOFXI_UNI_ENTRY_SNAPSHOT_COUNT=10` sobre este escenario, sonda armada con el UNI del personaje):
  `scripts/uni_verify_probe.py` da **10/10** entradas PASS para el driver `0x8C075A2C`
  (`r4` = `0x8c19066c`/`0x8c1908dc`, los dos actores) y **10/10** para el commit `0x8C06E3A8`
  (`r4` = `0x8c19711c`/`0x8c199b6c`), comparando retorno, accesos ordenados, RAM y ciclos. La
  captura está en `artifacts/versus/f4-roster-r1-kyo-entries/uni-probe`.
- **Evidencia.** `artifacts/versus/f4-roster-r1-kyo-shared-body-20261011T225445Z-{base,cand}` y
  `.../f4-roster-r1-kyo-shared-body-20261011T225445Z-compare.json`.

### 7.2 R2 — cuerpo con proyectil: representante Iori (0x1F) y excepción Ash (0x00)

- **Representante Iori.** Escenario existente `recomp/scenarios/projectile-control-iori.toml`, con la
  sonda armada sobre el UNI del propio personaje (`fs_extracted/0066_001F.UNI`, no el de Shen de las
  celdas de contacto aceptadas) y `KOFXI_VERSUS_SAMPLE_OBJECTS=1`. En la tabla `0x8C217FD0` aparece la
  entrada con `char_id = 31`, `actionID = 191` y `active_box_mask = 6`; 180/180 frames idénticos entre
  base y candidato y 0 frames con diferencia de ciclos. Entran `uni_record_contact_pair` (`0x8c0b4c86`)
  y `uni_combat_compute_damage_effect` (`0x8c0a5378`). Evidencia:
  `artifacts/versus/f4-roster-r2-iori-projectile-20261011T225703Z-{base,cand,compare.json}`.
- **Excepción Ash.** Escenario existente `recomp/scenarios/projectile-clash-ash-iori.toml`, con la
  sonda sobre `fs_extracted/0004_0000.UNI`. La corrida reproduce el observable de la excepción: en
  `fight_frame` 88 hay **dos** registros `manual_c_contact_pair` recíprocos (la misma pareja de cajas
  intercambiada, `box1_bytes`/`box2_bytes` = `0000380010403f101eff` / `00001c0010003f141cff`); en +87
  conviven los objetos transitorios de choque (descriptor 1024, `char_id` 0, máscara 3; descriptor
  1029, `char_id` 31, máscara 5); en +89 el proyectil de Ash pasa de `actionID` 0 a 1 con máscara 0 y
  el de Iori (descriptor 1029) deja de figurar en la tabla. Todo coincide entre base y candidato
  (`observable_event_first_divergence = null`), 0 frames con diferencia de ciclos. Entran
  `uni_normal_attack_is_far`, `uni_record_contact_pair` y `uni_combat_compute_damage_effect`. Evidencia:
  `artifacts/versus/f4-roster-r2-ash-strong-20261011T230016Z-{base,cand,compare.json}`.
- **Lectura.** La clase R2 se separa de R1 por un canal distinto (la tabla de objetos y la sonda de
  contacto) y el mismo cuerpo compartido produce los dos comportamientos: un proyectil simple (Iori
  191) y la excepción de dos contactos recíprocos con neutralización (Ash 188).

---

## 8. Huecos de esta tanda

Lo que **no** se hizo, y por qué:

1. **R3 (agarre por comando + gate de recursos) no se implementó.** Su ruta existe
   (`shen-warmup-grab-supercancel-adelheid.toml`, 2500 frames, y `shen-supercancel-resources-111-112.toml`),
   pero la clase se prueba forzando estado que la ruta natural no alcanza y este lote se acotó a las
   celdas cortas de R1/R2; queda como siguiente celda de roster (§4 R3), no como bloqueo.
2. **R4 (UNI reducida) sigue sin ruta runtime**: los índices `0x28/0x30/0x31` no están en `ROSTER` y
   `unavailable()` rechaza `id >= 40` (hueco G1); sólo es medible offline por el parser, que no es un
   observable del arnés.
3. **Excepción de R1 (Clark, Sec1[0] fuera de rango):** no hay arnés dedicado para las dos entradas
   fuera de rango (hueco G5); no se convirtió en celda de roster. Clark tampoco entra en la captura
   de R1, que se hizo sólo con el representante.
4. **La condición de matriz `roster: clases compartidas y excepciones del resto de personajes` sigue
   en `uncovered_conditions`.** Con R1 y R2 cubiertos sólo quedan cubiertos dos canales de los cuatro
   (falta R3/R4) y el resto de excepciones sin ruta; retirarla ahora sobre-declararía la cobertura.
