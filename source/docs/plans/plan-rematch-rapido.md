# Plan de factibilidad: rematch rápido y menú post-pelea (10-nov-2026)

**Origen:** la idea de [`prompt_menu_rematch.md`](../../prompt_menu_rematch.md) (el perdedor mantiene A + Start y
se repite el combate con el mismo equipo, orden y líder; con B + Start se vuelve al order select). **Estado:**
plan con análisis dinámico preliminar (10-nov-2026) y **prototipo host-side de revancha en `0x0308`**
(12-nov-2026, opt-in, solo headless; ver la actualización segunda vía) más una **base loser-only A/B**
y el diseño del menú de 3 opciones. No entra en el orden del
[plan maestro](plan-maestro-decomp-port.md): es una mejora de producto del recomp y, más adelante, del ejecutable
Atomiswave; hay que decidir si se registra allí. Lo no medido va marcado **[HIPÓTESIS]**.

**Actualización 12-nov-2026:** la rama `ATG-01` aporta el parche ROM v10
(`scripts/make_astart_rematch_patch.py`) y el recomp expone su puerta como toggle
host-side (`A/B+START REMATCH`, token `rematch`) para probarla sin regenerar el
payload traducido. B+Start está verificado en headless y es el camino fiable.
A+Start arranca el combate mientras corre la secuencia de entrada y necesitó el
reset del parche v6; además se tradujo el ROM parcheado real de ATG y reproduce
el mismo fallo (personajes ausentes ~650 frames, luego estáticos), así que el
defecto es del parche v10, no del save ni del host. Se probó con console/board
flash borradas (0xFF) y el fallo no cambia. Sigue sin ser aceptación de gameplay
ni cierre de esta revancha. Detalle y límites:
[toggle de revancha](../research/runtime/rematch-toggle-2026-11-12.md).

**Actualización 12-nov-2026 (segunda vía, KO/0x0308):** se probó la idea de
revancha **en la entrada de `0x0308`** (declaración del ganador), antes de
`0x030A`, con snapshot del bloque de equipo inicial y disparo por `A+Start`
leyendo los words crudos del pad. El prototipo host-side **funciona**: la escena
no sale de `0x03020303`, ambos equipos vuelven con su orden/punto/líder/vida
iniciales y el combate nuevo responde (actores, daño, reloj). Hallazgos clave:
el input `A+Start` **sí** está en RAM en esa pantalla (`p1=FF73`, `p2=FFF3`),
aunque el juego no lo procese; la entrada real del KO es `fn_8c0d1e14` (no solo
`fn_8c0d1d60`); el SAVE del v10 en `pc 0x8C069A22` guarda `00FFFFFF` (el orden
real se copia más tarde) y al restaurarlo deja `point=255` y actores sin control;
saltarse la secuencia de 12 pasos (`0x8C27CB98=2`) termina en fault `0x400`, así
que la entrada se deja correr (~550–600 frames). Límites: la segunda revancha
seguida no se llegó a medir (el segundo KO no se alcanzó en la ventana),
versus de producto (no dos humanos), solo headless y sin ROM/hardware. Informe,
receta y evidencia: [revancha en 0x0308](../research/runtime/rematch-ko-entry-2026-11-12.md).

**Actualización 13-nov-2026 (menú de 3 opciones):** la base host ya distingue
**loser-only** (A+Start = revancha; B+Start = order select; el ganador solo no
dispara) y ofrece el menú a ambos en un draw/derrota que el router manda directo a
`0x0304`/`0x0306`. El draw por tiempo se midió: versus `draw+time10` va
`0x0303 → 0x0306`, sin pasar por `0x0308`; enganchar la entrada de `0x8C0D73F8`
permite reiniciar en el sitio (escena `0x03020303`, probado). **M1 (lógica) está
hecho y probado en headless:** ambos jugadores votan **A rematch / B order select /
C continuar**, timeout **6 s/360 frames**, prioridad order > rematch > continue y
gate de ficha con override; con ambos votos la elección se ejecuta en el acto, pero
el default/timeout cae en el router natural (~532 frames). El **menú gráfico
centrado queda aparte (M-GUI)**. Se midió que el curso normal posterior a `0x0308`
va a `0x0302` (order select), no a character select; `0x0301` y random select siguen
sin confirmarse. Fichas candidatas: `0x8C369660`/`0x8C369662` (+1 por moneda en
versus; falta confirmar decremento/continue). También queda documentada e
implementada la política de moneda con el menú abierto (0 fichas → solo
continuar; moneda 0→positivo reinicia la ventana y habilita A/B; free play salta
la regla). M1.1 retiene el router y una moneda después del timeout reinicia la
ventana; el default sin votos sigue saliendo en el router (~532). Faltan el
decremento real y el flag de free play del test menu. Plan, fases y presupuesto:
[`plan-menu-revancha-3-opciones.md`](plan-menu-revancha-3-opciones.md). M2
verificación del curso normal/fichas; M-GUI menú gráfico; M3 draw con 6 s; M4/M5
ROM. Character select y el dibujo del menú en ROM siguen siendo los mayores
riesgos.

## 1. Veredicto

| Componente | Factibilidad | Por qué |
|---|---|---|
| Medir el flujo de escenas y los datos que sobreviven (dream recomp) | **Alta** | Ya se hizo en parte; hay un único escritor de escena y herramientas de traza |
| Rematch completo en el **host** del recomp (mismo equipo/orden/líder) | **Media-alta** | Los equipos siguen en RAM entre combates, pero se borran en un instante concreto; hay que entrar antes y reiniciar la escena de pelea de forma limpia |
| Volver al **order select** conservando el equipo | **Media** | La escena existe (`0x302`) y se visita una vez por combate; falta ver qué estado de selección exige |
| Ir al **character select** sin la pantalla de «new challenger» | **Media-baja** | Los datos de selección se descartan al final; hay que saber qué reconstruye esa escena |
| Menú de rematch dibujado por el **host** (overlay) | **Alta** | No toca el código del juego; el recomp ya dibuja menús propios |
| Menú de rematch **dentro del juego** (UI del juego) | **Media-baja** | Exige entender el sistema de tareas y objetos de texto |
| Contador de victorias | **Alta** (host) / **Media** (ROM) | Es un contador por lado que se incrementa al decidir el combate; en ROM hace falta una variable libre y dibujarla |
| Versión en **ROM Atomiswave** (el `fmem1`) | **Media-baja** | Espacio muy limitado, riesgo de romper el juego y sin banco de pruebas de hardware aquí (ver §6) |
| Modo evento | **Desconocida** | No se ha analizado |

Resumen: se puede validar la idea entera **primero en el host del dream recomp** con poco riesgo, y solo después
decidir si compensa bajarla a ROM. Recomendación: etapas A (medir), B (prototipo en host con overlay) y, si funciona,
C (ROM) con un alcance mínimo.

## 2. Qué dice el análisis dinámico de hoy

Condiciones: recomp Linux headless, `--mode versus` (sesión de producto), `KOFXI_CHEATS=judge1,time10,health1`
(reloj en 10 s y judgement a favor de P1 para que los combates terminen solos), semilla `--rtc-seed 1`,
`KOFXI_RAM_WATCH=8C27CB64:4` (escrituras a la palabra de escena con su PC) y `KOFXI_RAM_TRACE` sobre los dos
equipos (`8C27CB54:8C27CF44`). Los frames son frames de guest (≈60 por segundo).

### 2.1 Un único escritor de escena

Todas las transiciones de escena se escriben desde **`0x8C0950E0`** (con `0x8C0950DA` guardando el valor anterior),
dentro de la rutina `0x8C0950CC` (`uni_8c0950cc`, ya documentada en
[`f5-final-screens-2026-10-11.md`](../research/runtime/f5-final-screens-2026-10-11.md)). La palabra actual está en `0x8C27CB64`
(u16) y la anterior en `0x8C27CB66`.

### 2.2 Línea de tiempo medida (primer set, frames absolutos)

| Frame | Escena (`0x8C27CB64`) | Intervalo | Qué parece ser |
|---:|---:|---:|---|
| 42 / 660 / 664 | 7, 513 (`0x201`), 768 (`0x300`) | | arranque, logos, menús |
| 2990 | 769 (`0x301`) | | selección de personaje |
| 3509 | 770 (`0x302`) | +519 | selección de orden y líder |
| 4992 | 771 (`0x303`) | +1483 | escena de combate (el match queda «listo» en el frame ~5924) |
| 7258 | 776 (`0x308`) | +2266 | fin de un combate individual |
| 7830 | 770 | +572 | vuelve a la escena `0x302` y se carga el siguiente rival |
| 8979 | 771 | +1149 | siguiente combate |
| 11063 | 776 | | fin del último combate |
| 11634 | 780 (`0x30C`) | +571 | **[HIPÓTESIS]** pose de victoria del set |
| 13020 | 772 (`0x304`) | +1386 | **[HIPÓTESIS]** citas de victoria |
| 14343 | 774 (`0x306`) | +1323 | **[HIPÓTESIS]** pantalla de resultado |
| **14631** | **5** | +288 | **los equipos se borran** (ver 2.3) |
| 14634–16046 | 259, 8, 2, 4, 256 | | vuelve a menús y demo |
| 17955–18483 | 8, 260, 258 | | nueva demo con equipos cargados por el juego |

Entre el final del último combate (`776`) y el borrado de equipos pasan **3568 frames (~59 s)**; entre el fin de un
combate y el siguiente (`776` -> `771`) pasan **1721 frames (~29 s)**. Esos tiempos mezclan animaciones con duración fija
y cargas reales: **no se ha separado cuánto es carga de cartucho** (ver 2.4).

### 2.3 Qué sobrevive entre combates y cuándo se borra

En los equipos (`0x8C27CB54` para P1, `+0x1F8` para P2; ids en `+0x150 + slot*0x20`, punto activo en `+0x53`):

- Los ids de P1 `(0,1,2)` **permanecen** durante todos los combates del set (30 000 y 19 000 frames de traza); solo
  cambian las vidas y el punto activo.
- Los de P2 **cambian** tras el primer combate: `(7,6,9)` pasa a `(9,10,11)` en el frame 7831. El «versus» de producto
  del recomp sigue la **escalera del arcade** (rival nuevo por etapa); no es un versus de dos humanos. **[Pregunta
  abierta importante: ver §7.]**
- En el frame **14632**, a los 3 frames de escribirse la escena `5`, **los dos equipos pasan a `(255,255,255)`**. Hasta ahí
  los datos están intactos. Un rematch debe actuar **antes** de ese borrado.
- En el frame 17959 el juego carga equipos nuevos `(12,13,14)` y `(21,22,23)` para una demo, no los del jugador.

### 2.4 Cuánto se carga del cartucho (con un límite claro)

`KOFXI_CART_TRACE` solo lista cada DMA la **primera vez** que lo ve, así que **no** mide la carga repetida. Con ese
límite, el volumen de DMAs nuevos por tramo (misma semilla, cortando la corrida en distintos frames):

| Tramo (frames) | DMAs nuevos | Datos nuevos |
|---|---:|---:|
| 0 – 3500 | 211 | 5,3 MB |
| 3500 – 4990 | 39 | 1,4 MB |
| 4990 – 7250 (primer combate) | 549 | 13,0 MB |
| 7250 – 7830 | 23 | 1,2 MB |
| 7830 – 9000 (carga del siguiente combate) | 35 | 1,3 MB |

El primer combate carga mucho (personajes, escenario, sonido); el siguiente, poco **de lo que no se había leído antes**.
Lo que se vuelve a leer no aparece. Para decidir si «reiniciar» ahorra tiempo real hace falta un contador de DMA por frame (§5, E2).

### 2.5 Lo que NO sirve

- El **muestreo de PC** (`--sample`) no distingue las escenas: lo domina el código común (`0x8C022EE8`,
  `0x8C03C5B8`, `0x8C022330`) en todas. Para saber qué función hace qué hay que usar la **traza de escrituras con PC**
  (`KOFXI_RAM_WATCH`), la ruta calls-only o `--trace-scene-dispatches` (ver
  [`f4-scene-dispatch-trace-2026-10-10.md`](../research/runtime/f4-scene-dispatch-trace-2026-10-10.md)).
- Los cheats de «un golpe» fijan la vida a 1 en cada vblank y **pueden impedir** que el KO llegue a registrarse en el
  lado marcado; para terminar combates rápido es más fiable `judge1` + `time10` (el combate termina por tiempo con
  resultado conocido) o golpes reales del otro lado.

## 3. Datos que un rematch debe conservar (y dónde están)

| Dato | Dónde | Estado |
|---|---|---|
| Ids de personajes por equipo | `team + 0x150 + slot*0x20` (byte 0) | **medido**: persiste hasta el borrado |
| Orden y punto activo | `team + 0x53` y el orden de slots | punto medido; orden **[HIPÓTESIS]** codificado por posición de slot |
| Líder | bit `0x80` de `team + 0x15C + slot*0x20` y `team + 0x51` | `0x15C` cambia por fase; `0x51` es el que consulta el chequeo de LDM; falta saber cuál manda |
| Color (paleta) | bytes `+0x02/+0x03` y `+0x05/+0x06` del registro de miembro (`team+0x14C+slot*0x20`) | **medido** (`lp` = 0, `hk` = 3); ver [`match-setup-memory-2026-11-10.md`](../research/runtime/match-setup-memory-2026-11-10.md) |
| Quién perdió | `0x8C27CA8A` (`side_bits`), `0x8C27CA9C`, `0x8C369E19` | `side_bits` sigue en 0 en todo el versus medido: **sin resolver** |
| Contador de victorias | no existe | variable nueva (host: trivial; ROM: ver §6) |

## 4. Estrategia (etapas)

**Etapa A, medir (recomp, headless).** Cerrar los puntos de §2 con experimentos pequeños (§5). Salida: tabla
escena -> función -> datos que exige, y el momento exacto del borrado de equipos.

**Etapa B, prototipo en el host.** Interceptar `0x8C0950CC` (o su llamador) en el flujo de fin de combate, mostrar un
menú de rematch dibujado por el host y escribir la escena y los datos para reentrar. Sin tocar código SH-4. Se prueba
headless con los cheats rápidos (`judge1`, `time10`) y en ventana. Aquí se valida si «rematch yes» es viable y cuánto
tiempo ahorra de verdad.

**Etapa C, ROM (solo si B funciona y el ahorro lo justifica).** Portar el mínimo a un parche del `fmem1`: gancho en el
punto de decisión de escena, un stub que lea los botones del perdedor y reescriba escena y datos, y reutilizar espacio
de código muerto (§6). Probar en recomp primero y después en un emulador de Atomiswave.

## 5. Experimentos concretos (con herramientas que ya existen)

| # | Pregunta | Cómo | Resultado esperado / criterio |
|---|---|---|---|
| E1 | ¿Qué escena sigue a cada fin de combate y de set? | Repetir 2.2 con 3 semillas y con un KO **real** (P2 pega, sin `ko1`): `KOFXI_RAM_WATCH=8C27CB64:4` | Misma secuencia y tiempos; mapa de valores de escena a pantallas con capturas (`--dump-ta-at-frame`, `scripts/capture_arcade_frames.py`) |
| E2 | ¿Cuánta carga real hay entre combates? | Añadir al dispositivo de cartucho un contador de bytes DMA **por frame** (hoy solo hay «visto por primera vez») | Tabla bytes/frame por escena; con ella, qué parte del ~29 s es carga y qué parte animación |
| E3 | ¿Quién decide la escena siguiente? | `KOFXI_RAM_WATCH` ampliado para registrar también PR/r4/r5 del escritor `0x8C0950E0`; o sonda de entrada en `0x8C0950CC` (`KOFXI_UNI_ENTRY_SNAPSHOT_PC`) | PC y llamador de cada transición; candidatos a punto de gancho |
| E4 | ¿Qué borra los equipos y cuándo? | `KOFXI_RAM_WATCH` sobre `0x8C27CCA4` (id del slot 0) con PC | Función que escribe `255` en el frame 14632; ventana exacta para actuar antes |
| E5 | ¿Basta con reescribir la escena a `0x302`/`0x303` y conservar los equipos? | Prototipo de host: al llegar a `776` reponer vidas, escribir la escena de combate y observar | Combate nuevo con el mismo equipo sin pasar por citas; si falla, anotar qué recurso falta (referencias de arena/texturas, ver [`b-scene-cleanup-2026-11-06.md`](../research/runtime/b-scene-cleanup-2026-11-06.md)) |
| E6 | ¿Dónde está el color elegido? | **Hecho (10-nov):** dos corridas con `lp` y con `hk`, volcado de los equipos | Bytes de paleta del registro de miembro; faltan los botones `lk` y `hp` |
| E7 | ¿Quién es el perdedor para el menú? | Trazar `0x27CA8A`, `0x27CA9C`, `0x369E19` y los bits de ganador en combates con ganador conocido (judgement a favor de P1 y a favor de P2) | Cómo leer ganador/perdedor sin ambigüedad |
| E8 | ¿Hay un versus de dos humanos distinto de la escalera? | Revisar qué decide que P2 sea CPU (`team + 0x5A`, flags de modo) y si se puede entrar en el flujo de dos humanos en el recomp | Camino reproducible de «versus real» o descarte |
| E9 | Modo evento | Localizar la escena y los flags de evento | Solo si el usuario lo prioriza |

Reproducción base (headless, desde `recomp/games/kofxi`):

```sh
KOFXI_DECRYPTED_DIR=<repo>/decrypted KOFXI_CHEATS=judge1,time10,health1 \
KOFXI_RAM_WATCH=8C27CB64:4 KOFXI_RAM_TRACE=8C27CB54:8C27CF44:/tmp/equipos.bin \
build/recomp-docker/games/kofxi/kofxi_boot --config kofxi.toml --no-audio --rtc-seed 1 \
  --mode versus --max-frames 19000 --unthrottled
```

(o `make recomp-docker-run MODE=versus FRAMES=19000 CHEATS=judge1,time10,health1`). El combate individual dura
~10 s del reloj con `time10`; un set completo cabe en ~15 000 frames, ~3 minutos de ejecución headless.

## 6. Memoria y espacio en el ejecutable (para la etapa C)

- La imagen del programa cargada son **0x480000 bytes** (4,5 MB) desde `0x8C00FF00`; no hay huecos de ceros de 16 KB o
  más dentro de ella. El resto del `fmem1` (hasta 8 MB) es relleno cifrado que el cargador de Darksoft **no copia**; no
  se sabe si el cargador de un Atomiswave real lo carga: **no contar con él**.
- Código que **parece muerto** en retail, por estar detrás de banderas de debug (ver
  [`debug-flags-search-2026-11-10.md`](../research/runtime/debug-flags-search-2026-11-10.md)): la superposición `SEQ DISP`
  (~2,5 KB), la pantalla de herramientas (~2,8 KB), `LEADER SEL DEBUG`, `DEBUG RANKING` y `STAGE DEBUG` (~1 KB entre
  todas). Son ~6 KB candidatos a **cueva de código**, a verificar que nada las referencie desde código vivo. Un stub de
  rematch pequeño (leer botones, escribir escena, restaurar vidas) cabe; un menú dibujado con la UI del juego, dudoso.
- Las variables nuevas (contador de victorias, banderas) pueden ir en la BSS (que el CRT pone a cero en cada
  arranque); `0x8C18F09C` en adelante es una tabla de punteros y **no** es libre.
- Alternativa a código en ROM: **leer datos de otro archivo** del cartucho (el sistema de ficheros G1ROM del juego y
  `src/main.py fs-repack`), pero el código seguiría necesitando un hueco.
- Riesgo principal: cualquier parche de ROM hay que validarlo en un emulador de Atomiswave y, idealmente, en hardware; aquí
  solo se puede ejecutar el recomp.

## 7. Riesgos y preguntas abiertas

1. **¿Versus de dos humanos o escalera del arcade?** El «versus» de producto del recomp cambia el equipo de P2 tras el
   primer combate, lo que sugiere escalera. La idea original es de partidas de dos humanos; hay que localizar su flujo
   (E8) antes de diseñar el menú. Si solo existe en el arcade real con dos jugadores, el prototipo debe poder simularlo.
2. **Reentrar a una escena de combate sin reiniciar el juego** puede dejar recursos colgados (arena, texturas, tareas); el
   trabajo previo de limpieza de escena (b-scene-cleanup) muestra que no es trivial. Mitigar con E5 y comparando
   hashes de estado (`KOFXI_STATE_HASH`) contra un combate natural.
3. **Quién perdió:** `side_bits` no se mueve en el versus medido; sin E7 el menú no sabe a quién dar el control.
4. **Colores y orden:** sin localizar completamente (E6); si no se conservan, el rematch «idéntico» no lo será.
5. **Ahorro real:** si la mayor parte de los ~29 s son animaciones fijas y no carga, saltarlas con un rematch inmediato ya
   es la ganancia; si es carga, depende de qué recursos se pueden reutilizar. E2 lo decide.
6. **ROM:** poco espacio y sin banco de pruebas de hardware.

## 8. Decisiones que necesito del usuario

- ¿El objetivo es el **versus de dos humanos** de una máquina (no la escalera)? Cambia el flujo a estudiar.
- ¿Priorizas el prototipo en el host (menú de overlay) antes de la ROM? Es lo recomendado.
- ¿Entra el **modo evento** y el contador de victorias en la primera versión, o van después?
- Tras el borrado de equipos, ¿te sirve un rematch que **reconstruye** los equipos desde un registro guardado por el host,
  aunque no sea «sin recarga»? Es mucho más seguro que intentar frenar el borrado.

## 9. Siguiente paso propuesto

Ejecutar E3 y E4 (qué decide la escena y qué borra los equipos), E7 (ganador/perdedor) y E8 (versus real), que son
baratos, no requieren código nuevo salvo ampliar la traza de PR, y deciden si el prototipo B es viable. Con eso se
actualiza este plan con tabla escena -> función y se abre el prototipo.
