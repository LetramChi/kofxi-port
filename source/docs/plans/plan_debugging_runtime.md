# Plan: Depuración en ejecución para cerrar los eslabones del formato UNI

> Continuación de `plan_estudio_flycast.md`. Aquí se decide **cómo** resolver los
> eslabones perdidos (Objetivos A, B, C, E…) cuando la sola correlación de
> capturas ya no alcanza. La conclusión central: hace falta **depurar la
> ejecución** (watchpoints de memoria), no grabar más peleas.
>
> Este es un **plan**; no se implementa nada todavía.

---

## 🔖 PLAN DE RETOMADO (leer solo esto para continuar, sin cargar el resto del doc)

Última sesión activa: **2026-08-25** (continuación de §18, cerrada en
**§19**) — Germinal quedó **reproducible end-to-end por primera vez**,
confirmado en vivo por el usuario (teletransporte + debuff en el
oponente). Leer **§19 primero** si hace falta más contexto técnico; §18
(mismo día, sub-sesión anterior) tiene el trabajo de desensamblado que
lo precede.

**Lo más nuevo (§19) — ESTADO REAL, leer con atención antes de seguir**:

- **Sans-Culottes se activa de forma confiable con la ola A,B,C,D
  AGACHADA** (mantener abajo, `LP→LK→HP→HK` con solape rodante,
  `overlap=4`) — no de pie como decía §12.7/§12.12. Costo real de
  meter: **224 (2 barras), no 336 (3)** — corrige §12.12.
  `scripts/capture_germinal_sec10.py` ya tiene la técnica correcta en
  `sans_wave()`.
- **Crítico para cualquier motion input durante el buff**: la pose de
  activación (`action=195`, dura 126-135 frames reales de VBlank-hook)
  **bloquea el reconocimiento de motion inputs mientras se reproduce**.
  Hay que esperar a que `action()` vuelva a `0` (Ash ya está de pie,
  el buff amarillo sigue activo aparte — son campos distintos, el buff
  dura bastante más, sin campo de memoria conocido que lo trackee) y
  recién ahí mandar el motion. Confirmado también con un chequeo de
  cordura: la misma técnica sin esperar sí dispara Pluviose limpio
  desde idle normal — el bloqueo es específico de la pose de
  activación, no un problema general del pipeline de inputs.
- **Con eso, Germinal (`QCFx2+E` durante el buff) quedó confirmado**:
  `actionID` 208→209 en vivo, con el usuario viendo el teletransporte y
  el debuff azul en el oponente.
- **§18.3 CERRADO (§19.5)**: el misterio de `half_w=0` en anim186/seq4 NO
  era del parser ni de segmentación — era que `HitboxRect` (en
  `pal_uni_parser.py`) tiene **nombres de campo legacy que no corresponden
  al orden real de bytes** (`half_width`≠half-width real, el half-width
  real es `extra2`/`collision_half_w`). Con el mapeo correcto: anim185/43 y
  anim186/4 son **idénticos** salvo `collision_half_w` de la caja slot1
  (`64` vs `0`). Barrido de todo el roster (133813 registros): `box_id=0`
  tiene `half_w=0` en **77.8%** de sus apariciones (vs 0.5-2.5% en otros
  box_id comunes) — es la codificación normal de "caja inactiva" para ese
  box_id, no corrupción. Cerrado con evidencia dura.
- **Hallazgo del desensamblado que SÍ sigue sin cerrar (§19.4/19.6,
  tangencial al de arriba)**: hay un **segundo lector de Sec10**
  (`0x8C082F3C`, dentro de la misma función que `0x8C08304C`) que se
  dispara durante Germinal — el watch filtrado al PC viejo nunca hitea
  para este registro. Se confirmó que su bucle arranca leyendo el propio
  campo `xflags` como dato (mecanismo hermano al ya documentado para
  nibble `7`/`xflags=0x0077`, ahora visto también para nibble `C`/`0x03CC`)
  pero no se determinó qué hace el motor con ese valor reinterpretado, ni
  si importa para algo observable — no bloqueante, sólo curiosidad de
  ingeniería inversa sin cerrar.
- **Gotcha de proceso nuevo**: el mapeo `pad_seq.py P1/P2` → Ash/Oswald
  **cambia entre boots** de `flycast-gdb` (orden de enumeración SDL) —
  verificar con un probe barato cada vez que se relanza, nunca asumir
  del boot anterior. Y `pkill` + relanzamiento de `flycast-gdb` en
  llamadas de Bash separadas, no encadenadas.
- **Shen Woo, Torahyou Rengeki (§19.7) CERRADO**: whiff=`218`→animID172,
  hit=`218→219`→animID173 (autocombo del FAQ), confirmado en vivo con el
  truco de tag de §3.9. Sin patrón tipo Germinal en las cajas.
- **Shen Woo, Tatsu Geki Ken (§19.8) CERRADO, con la "caja rara"
  encontrada**: A (`216`→animID168) y C (`217`/`187→198→224`→
  animID169/181/144/183) resultaron ser movidas realmente distintas, no
  la misma animación con botones distintos. La caja rara: `animID169`
  (C whiff) tiene un registro extra (`seq16`, `box_id=0 half_w=128`,
  grande y activo) que `animID168` (A) ni siquiera tiene — buen candidato
  a invencibilidad específica de C (el FAQ dice A inmune a bajos, C a
  altos/medios). El `224`→animID183 que en §19.7 se había atribuido por
  error a Torahyou en realidad es de Tatsu Geki Ken C (fase de
  recuperación post-hit). **La caja confirmada en vivo (§19.9)**: watch
  sin filtro de PC dio 10/10 hits en el lector conocido `0x8C08304C`
  (§18.1), leyendo `half_h`+`half_w` como un solo u16 durante la
  reproducción real del whiff — es dato genuino, no artefacto (falta sólo
  la semántica de invencibilidad, no investigada). **Gotcha de infra
  importante**: el teletransporte por memoria necesita escribir los 5
  offsets (`+0x000`+4 espejos) juntos y con AMBOS personajes en
  `action()==0` antes de escribir — si no, el juego lo pisa en 1-2 frames
  o (peor) puede dejar el estado trabado indefinidamente si se escribe a
  mitad de animación.
- **Quick Shift — PAUSADO a pedido del usuario, sin conclusión firme
  (§19.10-19.13)**: probado a fondo en Ash (control original de §12.10),
  Shen (Tatsu Geki Ken C) y Oswald (Four Suits), todos con golpe
  confirmado y mashing `AC`/`BD` sostenido 700-1000 frames sin cortar la
  conexión de GDB — **los 3 dieron la misma secuencia exacta**
  (`85,86,87,64,65,0,66,67,87`), nunca `83`/`84` durante el monitoreo
  activo. Fuerte indicio de que `85`-`87`/`64`-`67` NO son un precursor
  real de Quick Shift (coincidencia exacta entre 3 personajes y 3 supers
  distintos). **Pero queda un cabo suelto sin cerrar**: en un momento Ash
  terminó benched de verdad (`87` permanente, un tercer personaje activo)
  sin que se viera pasar por `83`/`84` — no se pudo confirmar si fue un
  tag real tardío (fuera de la ventana observada) o algo no relacionado.
  **No confiar en lecturas de "se completó tarde" sin ver `83`/`84`
  directamente** — ya pasó dos veces que esa lectura resultó ser falso
  positivo. Si se retoma: hace falta que el usuario mire la pantalla en
  tiempo real mientras se manda el mashing, la lectura por memoria sola
  no alcanzó para resolverlo con certeza en 3 rondas de intentos.

**Resumen de la sesión anterior (2026-08-23, §13-§17)**:

**Lo más nuevo (§14-§17, desensamblado del ejecutable) — ESTADO REAL,
leer con atención antes de seguir**: primera vez que se desensambla el
SH-4 en este proyecto — infra nueva en `scripts/sh4_disasm.py` (offline,
contra `decrypted/ax3201p01.fmem1.dec`, aportado ya descifrado por el
usuario) + `disasm/ax3201p01_full.txt` (desensamblado lineal completo,
595k instrucciones, **gitignored**, regenerar con
`scripts/build_full_disasm.py`, no vive en `/tmp`).

- **Confirmado y sólido**: el código que lee la Character Descriptor
  Table ya conocida (§9.9) — registro de 152 bytes por personaje
  activo/cargado, slot-selector remapeado (`0x8C35B058`), layout
  completo de campos mapeado en vivo (Sec1@+0x00, Sec3@+0x24,
  Sec17@+0x38, y casi todas las demás salvo Sec10/11/12). Sec1 tiene
  al menos 5 sub-tablas internas (índice 0-4). Dos campos nuevos del
  player struct: `+0xEA` (slot-selector) y `+0xF7` (byte de filtro).
- **NO confirmado, revisar antes de asumir nada** (§16 decía "fuerte
  evidencia de hit-properties" — **§17 lo puso en duda**): se
  capturaron valores reales en vivo (Ash-idle, Shen Woo-idle,
  Shen Woo-golpeando-LP-real) y **la secuencia es idéntica en los 3
  casos** — un ciclo repetitivo que no cambia con personaje ni acción.
  No parece ser "propiedades de golpe" después de todo, más bien un
  timer/ciclo genérico de sistema. El mecanismo de acceso sigue siendo
  real; la interpretación semántica de §16 NO se sostuvo con datos.
- **Dato de proceso muy valioso para reusar**: no hay savestate con
  Shen Woo, pero el usuario aportó el truco — Tag Out (`B+D` del lado
  de Ash, `A+C` del lado de Oswald) lo trae directo al campo sin
  character select (§3.9 del doc de formato). Sirve para probar
  cualquier personaje del roster de ahora en más.
- **Pendiente concreto**: buscar TODOS los llamadores de `0x8C0BCE94`
  (sólo se encontró uno), y si se retoma, usar el truco del tag para
  probar directamente el super de Shen Woo con la caja larga (`animID
  711`/`586`) en vez de sólo normales.

Detalle técnico completo en `formato_UNI_animaciones.md` §3.6-§3.9.

**Lo más importante de la sub-sesión anterior (§13)**:

- **Infra nueva grande, la más reusable**: breakpoint real de VBlank
  en Flycast (parche en `/home/tortita/Coding/flycast`, hookeado en
  VBlank-OUT, no VBlank-IN — ver por qué en §13). Con esto,
  `client.cont_and_wait()` avanza **exactamente 1 frame real de
  juego** por llamada, sin importar la velocidad del intérprete —
  validado contra el registro real `SPG_STATUS`. `scripts/frame_wait.py`
  ya usa esto (`wait_frames(client, n)`). **Usar siempre este método
  para timing de motion inputs de ahora en más — reemplaza tanto
  `time.sleep()` como el descartado `+0x29C`.**
- **Bloque 2 (movelist de Ash) quedó 100% cerrado**, incluyendo los 3
  ítems que quedaban pendientes de sesiones anteriores: Quick Shift,
  Sans-Culottes y Germinal.
- **Dato clave para Sans-Culottes/cualquier LDM**: hacen falta **3
  barras de super**, no 2 (`refill.py` sólo llena 2 — escribir
  `0x8C27CBDC` a `336` a mano, después de `refill_all()`). La sospecha
  de "elegibilidad de líder" puede haber sido una pista falsa — no se
  confirmó ni se descartó del todo, pero ya no hace falta perseguirla
  para lo que se necesitaba.
- **`COMMON_ACTION_LABELS` extendido y verificado en vivo** contra
  Benimaru y Oswald (además de Ash): normales, 3 tipos de salto (Hop/
  Normal/High/Fast hop con sus 3 variantes direccionales), dash/
  backstep/roll/backroll, guardia (de pie/agachada, sólo aparece al
  recibir un golpe real, no hay pose "en reposo"), Quick Shift (4
  fases) — todo confirmado universal, no específico de personaje.
- **Dos bugs de infra de pad nuevos, documentados en
  `feedback_flycast_session_degrades.md`**: (1) mezclar una conexión
  `pad_seq.py` abierta con llamadas `pad.py` para el mismo jugador
  cuelga `pad.py` indefinidamente; (2) los daemons de pad (no sólo el
  intérprete) también se degradan tras muchas horas — si recargar el
  savestate no arregla un input que dejó de registrar, reiniciar los
  daemons también.

**Pendientes reales para la próxima** (ninguno bloqueante, todos
opcionales): (1) el flag de "líder de equipo" sigue sin encontrarse
en memoria — búsqueda abandonada a pedido del usuario, probablemente
ya no hace falta dado el hallazgo de las 3 barras; (2) afinar el corte
exacto 12/14 del gap de neutral del dash (menor); (3) Bloque 1 del
visor (escala de velocidad del archivo) sigue sin cerrar, no se tocó
en esta sub-sesión; (4) Bloque 3 (más allá de Ash) y Objetivo C
(buffer de motion inputs) sin retomar, mismo estado de sesiones
anteriores.


### Entorno (apagado a propósito al cierre — hay que relanzar todo)
El usuario pidió cerrar todo explícitamente al final de la sesión del
2026-08-22, y de nuevo al final de la continuación del 2026-08-23 —
`flycast-gdb`, `virtual_pad_daemon.py` P1/P2 y `reporter_service.py`
están matados, confirmar con:
```bash
ps aux | grep -E 'flycast-gdb|virtual_pad_daemon|reporter_service'
```
El webapp del visor (`uni_editor.py`, puerto 8272) sí se dejó corriendo
a propósito — no hace falta relanzarlo salvo que también se haya
caído. Relanzar el resto (checklist completo en §11):
```bash
cd /home/tortita/flycast-debugger
python3 virtual_pad_daemon.py P1 &
python3 virtual_pad_daemon.py P2 &
python3 reporter_service.py &
setsid nohup env DISPLAY=:0 WAYLAND_DISPLAY=wayland-0 XDG_RUNTIME_DIR=/run/user/1000 \
  ./flycast-gdb -config config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot=2 \
  "/home/tortita/Documents/Flycast CDI/kofxi.zip" &
python3 refill.py   # vida/timer/super al maximo — correr de nuevo cada vez que se recargue el savestate
```
Direcciones fijas: `Ash=0x8C196D3C`, `Oswald=0x8C19978C`,
`playerTablePtr=0x8C217FD0` (usar este último para relocalizar si se
carga un savestate distinto — ver §8.12). **Nota (§9.7)**: en el
savestate `kofxi_3.state` (slot 3, Malin/Benimaru) estas mismas dos
direcciones resultaron ser Malin y Benimaru respectivamente — parece ser
por slot de jugador, no por personaje, pero seguir relocalizando con
`find_active_players.py` de todos modos.
**Al cierre de esta sesión el proceso quedó corriendo con
`SavestateSlot=2`** (Ash P1 / Oswald P2, el estándar del Bloque 2) —
recargar el slot que haga falta para lo que sigue (slot 3 = Malin/
Benimaru si hace falta retomar algo de física de salto).
**Gotcha de performance nuevo, sin explicar (§10.11)**: en algún punto
de esta sesión larga el intérprete se puso notablemente más lento (un
hop que antes se resolvía en <1s pasó a tardar 2-4s reales) — si algo
que antes andaba con cierto timing deja de responder, **antes de asumir
que es un bug, probar con delays más largos** (el polling condicional
rápido tampoco ayuda — cada `interrupt()`/`cont()` le resta tiempo real
de ejecución al emulador). También se repitió varias veces un patrón
donde `pad_seq.py` deja de registrar inputs tras mucho uso acumulado
(Sans-Culottes, Brumaire, caminar) — **recargar el savestate lo
resuelve siempre**; no perder tiempo debuggeando el daemon (los logs
confirman que los comandos sí llegan, el problema está del lado del
juego/intérprete).
**Antes de tocar nada**: si pasó más de 1-2 min reales desde la última
carga, recargar el savestate primero (el timer corre siempre en tiempo
real).
**Cuidado**: `GdbClient()` pausa el emulador al conectar — llamar
`.cont()` antes de mandar inputs si se manda algo inmediatamente después
de construirlo (§8.23). Usar `pad_seq.py` (no `pad.py`) para timings
ajustados (cancels/combos), y nunca correr `refill_all()` durante una
ventana de captura de movimiento (rompe la física, §9.6).

**Importante (§9.10)**: `/home/tortita/flycast-debugger/flycast-gdb` es
ahora una **build parcheada** (watchpoints de lectura reales — `Z3`/`z3`
del protocolo GDB, antes stub) compilada desde
`/home/tortita/Coding/flycast` (cambios locales sin commitear, NO
resetear ese checkout sin revisar `git diff` primero). Si hace falta
recompilar: `cmake -DENABLE_GDB_SERVER=ON .` en `build/` (el cache puede
volver a `OFF`), `make -j12 flycast`, copiar a
`flycast-debugger/flycast-gdb`. Uso desde Python:
`client.insert_read_watch(addr, len)` / `.remove_read_watch(...)` (len =
1 dígito decimal, máx 9B por watch), `.wait_stop(timeout)` después de un
`.cont()` ya emitido, `.read_pc()` — todo en `scripts/gdb_client.py`.

### Qué quedó cerrado esta sesión (no repetir)
Objetivo A (offX) 100%, posición Y absoluta, `playerTablePtr` en vivo,
foco de ventana sin alt-tab, recursos infinitos, ~26 actionID de Ash
mapeados (normales, únicos, especiales, supers, LDM, throws, 4 tipos de
salto + física medida para Ash/Oswald), varias correcciones a docs
viejos. Tabla completa en §8.25. Convención de signo de velocidad
resuelta (§9.3/9.4): positivo=adelante, negativo=atrás. **Física de
salto de Malin/Benimaru medida y comparada (§9.7)** — sí flotan más que
Ash/Oswald, confirma la intuición del usuario; refuta parcialmente la
hipótesis de "constante de motor compartida" de §9.6.

**Agregado en la continuación de esta misma sesión (§9.8 en adelante)**:
localización en vivo de Sec1-18 sin direcciones fijas
(`scripts/locate_uni_sections_live.py`, §9.9); **watchpoints de lectura
reales implementados en Flycast** (parche propio, antes stub — §9.10),
con `insert_read_watch`/`wait_stop`/`step`/`read_regs`/
`insert_breakpoint` nuevos en `gdb_client.py`; barrido de Sec12/Sec2
contra los 46 personajes del roster (§9.10); **offX/draw_y conectados
en el visor** (§10.1, Bloque 1 ítems 1-2 cerrados); **Bloque 2 completo
cerrado** (ítems 6-13, movelist de Ash — Pluviose, cancel 2-hit,
Brumaire vs. hitstun, jumping E/Hop/Fast Hop, entre otros); Objetivo C
arrancado por primera vez con avance real, aunque terminó en un
probable callejón sin salida (§10.12/10.13).

### Plan — en orden sugerido

**Bloque 1 — visor/webapp (lo que más impacto directo tiene, pedido original de esta sesión):**
1. ~~Aplicar `offX = tile_ref - 1024` en el frontend~~ — **HECHO (§10.1)**.
2. ~~Exponer `draw_y` (record +14) en el API backend~~ — **HECHO (§10.1)**.
3. Validar la escala de velocidad del archivo — **INTENTADO, NO
   CONCLUYENTE (§10.2)**: medición en vivo con Walk fwd de Malin dio
   ≈0.30 px/frame vs. archivo=1003 (escala≈3354, no confiable — método
   de muestreo por wall-clock, no cuadro a cuadro). De paso se encontró
   que la fila vieja de §9.4 tenía Floreal/Prairial con nombres Y
   velocidades equivocadas (reales: animID131=Prairial vel=+2048,
   animID133=Floreal vel=-2560, no ±262). Repetir con muestreo a máxima
   frecuencia + ajuste lineal X vs. `+0x29C`, no dos sumas con descarte.
4. Con la escala validada, implementar desplazamiento en el visor para
   las movidas confirmadas con velocidad de archivo: Walk fwd/back,
   Floreal, Prairial, Nivose, Brumaire, Standing E (§9.4). Para Ventose,
   separar la velocidad de Ash de la del proyectil antes (misma
   animación tiene varios registros de velocidad, no se distinguió
   cuál es cuál).
5. Cachear en el código del visor las 4 alturas de salto ya medidas
   (§9.6: Hop≈84-90, Normal≈157-160, Fast hop≈83-90, High Jump≈176-181)
   — falta medir también la velocidad horizontal (`dx`) por tipo, no se
   hizo esta sesión, sólo altura/duración.

**Bloque 2 — movelist/mecánicas de Ash sin cerrar:**
6. Quick Shift (AC/BD atacando) — **2 hallazgos reales, test sin
   cerrar (§10.3)**: el FAQ confirma que requiere que el golpe conecte
   (no vale whiff, explica los intentos previos); el "1 skill bar" que
   pide ya se estaba llenando (`refill.py` ya cubre "tag meter" y
   "super meter" de `kofxi.cht`). Intento en vivo con Malin/Benimaru
   quedó sin resolver por un problema de medición de posición con
   varios personajes en escena a la vez (no visto antes).
7. ~~Pluviose (QCFx2+K)~~ — **CERRADO (§10.4)**: 194 confirmado limpio,
   aislado de Thermidor (proceso nuevo, sin Thermidor corrido antes),
   sostenido 4.5s reales.
8. Germinal (QCFx2+E durante Sans-Culottes) — **intentado, sin cerrar
   (§10.5)**: Sans-Culottes activa limpio (195), pero QCFx2+E desde
   neutral no dio Germinal en 2 velocidades de motion probadas (lento
   → sólo Standing E residual; rápido → el buff se apaga solo). FAQ
   nuevo sugiere probar como cancel de un command-normal en curso, no
   input suelto — mismo ajuste pendiente que el ítem 9.
9. Sans-Culottes "sin carga" (Ventose/Nivose sin cargar durante el buff)
   — 2 intentos con la activación correcta, ninguno disparó la especial
   (§8.24). Probar con `pad_seq.py` (no usado todavía para este caso) y
   como cancel desde un command-normal en curso, no input suelto — el
   FAQ (§10.5) confirma que "cancelar command attacks en especiales" es
   el beneficio central descrito, probablemente el mismo motivo por el
   que Germinal (ítem 8) tampoco cerró.
10. ~~Cancel "2 hits" de Standing close LK→Messidor~~ — **CERRADO
    (§10.7)**: con vida real (sin refill durante la ventana), HP de
    Oswald 112→106 (LK, -6)→95 (Messidor, -9) — 2 hits reales
    confirmados. Se resolvió el posicionamiento por teletransporte de
    memoria en vez de caminar (caminar no era confiable esta sesión,
    ver drift de §10.3).
11. ~~Candidato de flag de cancel en `+0x4b2`~~ — **CERRADO (§10.8)**:
    descartado, alineando por `animFrameIndex` resultó ser ruido (cambia
    dentro de la misma corrida). Señal real encontrada en su lugar:
    `+0x314`-`+0x31C` (7 bytes), estable en los 5 frames alineados —
    candidato mucho más fuerte, sin decodificar todavía qué significa.
12. ~~Confirmar si Brumaire también es "no puede combarse desde un
    hit"~~ — **CERRADO (§10.9), resultado opuesto**: forzando el
    hitstun de Oswald por memoria, Brumaire **sí conectó** (`Ash=176`,
    `Oswald=400`) — a diferencia de Vendemiaire, el throw básico sí
    puede agarrar a alguien en hitstun. Salvedad: no se logró un golpe
    de setup real conectando a la distancia usada (35u), sólo el
    hitstun forzado — no 100% equivalente al método de Vendemiaire.
13. ~~Jumping E (los 4 tipos) y jumping normals de Hop/Fast Hop~~ —
    **CERRADO (§10.11)**: Hop LP/LK/HP/HK=112/115/118/121, Fast hop=
    125/128/131/134, jumping E: Hop=164, Fast hop=165, Normal/High
    jump=161 (ambos igual). **Bloque 2 completo cerrado.**

**Bloque 3 — más allá de Ash (nunca tocado esta sesión, o pendiente de larga data):**
14. ~~Física de salto de Malin/Benimaru~~ — **CERRADO (§9.7)**: confirmado
    con datos que sí saltan más alto que Ash/Oswald (Benimaru ~26-47% más,
    Malin ~18-20% más en Normal/High jump). Savestate `kofxi_3.state`
    (slot 3, Malin P1 / Benimaru P2) armado a mano por el usuario, mismo
    método que los otros 3 (§8.4). Hallazgo nuevo abierto: para estos dos,
    High Jump ≈ Normal Jump en altura (a diferencia de Ash/Oswald) —
    falta un tercer personaje para saber si es un patrón de grupo o
    coincidencia de estos dos.
15. Objetivo C (input buffer) — **arrancado, probable callejón sin
    salida (§10.12/10.13)**: `read_input @ 0x8C01BAE0` tiene múltiples
    call sites, todos con el mismo patrón `resultado==2` ya visto en el
    handler de menú viejo — parece un poller genérico de UI (¿chequeo
    de START/pausa?), no el buffer de motion inputs del motor de
    pelea. El sistema real que bufferea walk/jump/ataques/motions
    probablemente es otra función, sin identificar todavía. Método de
    seguimiento de calls (`insert_breakpoint`+`step`+`read_regs`) queda
    reusable para cuando se encuentre el candidato correcto.
16. Semántica de Sección 18 (sub-tablas 1-5), Secciones 1/3/17 (100% sin
    tocar) y registros compactos de 8 bytes de Sección 10 — sin decodificar
    (`formato_UNI_animaciones.md` §9, ampliado en §9.8).
17. (nuevo, de §9.7) Repetir la física de salto con un tercer/cuarto
    personaje para saber si "High Jump ≈ Normal Jump" es un patrón de
    grupo (Malin/Benimaru) o coincidencia — candidato: alguien de
    contextura similar a Ash (ej. Duo Lon) para contrastar.
18. (nuevo, de §9.8) La altura de salto NO está en el campo de velocidad
    conocido de Sec10 para ningún personaje (confirmado con datos reales
    de los 5, no solo Ash/Oswald) — el candidato sin explorar es Sec12
    (32 B fijos, un u16 en +4 varía por personaje pero no correlaciona
    limpio con la altura) y Sec2 (256 B fijos, sin mirar en detalle). Todo
    el roster jugable (46 `.UNI`) está disponible sin extraer nada nuevo
    en `fs_extracted/` (`rom_samples/personajes/` solo tenía 3).
19. (nuevo, de §9.9) `scan_player_ptrs.py` viejo no corre (le falta el
    framecap). Reemplazo en vivo: `scripts/locate_uni_sections_live.py`
    deriva Sec1-18 en RAM sin direcciones fijas (ancla en `+0x200`) —
    verificado 100% byte-exacto para Malin/Benimaru. Con eso, el player
    struct completo (0x000-0xE04) **no tiene ningún puntero** a Sec1/2/3/
    12/17 en 5 estados de juego distintos — sólo `+0x3F8`/`+0x3FC`→Sec4.
    La "Character Descriptor Table" global de `uni_ram_analysis.md` §10
    sí existe y su layout sigue siendo 100% correcto (sólo la dirección
    absoluta cambia por boot, ahora `~0x8C35B308`) — es la única vía
    conocida de acceso a esas secciones, y es global-por-personaje, no
    por-jugador. Para ir más allá hace falta desensamblar el ejecutable
    SH-4 (mismo punto que el ítem 18).

---

## 0. De dónde venimos (estado a 2026-06-12)

Capturas nuevas con `capture_flycast_v3.py` (modo pelea, no moveset guionizado):

| Captura | frames | frame_id únicos | actionIDs |
|---|---|---|---|
| Ash | 967 | 136 | 41 |
| Oswald | 1600 | **201** | 66 |
| Shen #1 | 1248 | 192 | 52 |
| Shen #2 | 1479 | 203 | 55 |

Hallazgos al re-analizar (sin emulador) con estas capturas:

- **Objetivo A (anclaje de sprites) — avanzó.** Con 201 frame_id de Oswald (vs.
  los 67 que bloquearon el análisis previo):
  - **offY (vertical) SÍ está gobernado por la animación:** `offY ≈ -height_units*8 + ~5`
    se mantiene estable en casi todos los frames. Lo que antes parecía "se rompe
    en ataques asimétricos" era ruido de muestra chica.
  - **offX (horizontal) NO se deriva de `width_units`:** tras corregir por `wu*4`
    queda disperso (-20 a +6). El header de 28 B del TileDescriptor (Sec11) **no
    correlaciona** con offX bajo ninguna interpretación (s8/s16, ×factores).
  - → El verdadero desconocido es **un valor por-sprite del anclaje horizontal**,
    guardado en una ubicación aún no localizada del UNI (candidatos: Sec18
    sub-tabla 1, o el bounding box del sprite compuesto).
- **Objetivo B (frame timer) — hallazgo negativo.** El `gapB2` (`+0x18D`, 53 B)
  está **en cero en los 5.300+ frames de las 4 capturas**. El offset candidato
  está **mal** o esa región no se usa. **Grabar más NO lo resuelve.**

Conclusión: seguir grabando peleas tiene rendimiento decreciente. Lo que falta
es **preguntarle al juego en ejecución** quién escribe cada dato.

---

## 1. Las dos formas de depurar y para qué sirve cada una

| Enfoque | Qué responde | Herramienta | Bueno para |
|---|---|---|---|
| **Estático** | *Por qué* el código hace algo | **Ghidra** (decompila SH-4 a pseudo-C) | Objetivo **E** (opcodes Sec4); confirmar lo que el debugger encuentre |
| **Dinámico** | *De dónde sale* un valor / *quién* lo escribe | **Watchpoints de memoria** | Objetivos **A**, **B**, **C** |

Son **complementarios**: el watchpoint te lleva al PC exacto que escribe el dato;
Ghidra te muestra el pseudo-C de ese PC para entender de qué campo del UNI salió.

---

## 2. ¿Podemos depurar la ejecución? Sí — pero ojo con la herramienta

### 2.1 Flycast GDB stub — NO sirve para esto
- Requiere una **build compilada especialmente** (`-DENABLE_GDB_SERVER=ON`); la
  build de Dojo en uso casi seguro no lo trae.
- **Crítico:** en el stub de Flycast los **watchpoints de memoria (read/write) NO
  están implementados** — devuelven respuesta vacía. Sirve para single-step y
  breakpoints en un PC conocido, pero **no** para "¿quién escribe este valor?".
- Config (si alguna vez se usa para breakpoints): `Debug.GDBEnabled = yes`,
  `Debug.GDBPort = 3263` en `emu.cfg`; conectar con `gdb-multiarch`
  (`set arch sh4`, `set endian little`, `target remote IP:3263`).

### 2.2 MAME — SÍ tiene watchpoints completos (herramienta principal)
- MAME corre **KOF XI de Atomiswave** y su debugger trae watchpoints reales:
  `wpset addr, len, type` con `type ∈ {r, w, rw}`, más variables `wpaddr`
  (dirección accedida) y `wpdata` (valor escrito), condiciones y acciones.
- **Ventaja decisiva:** las direcciones SH-4 (`0x8C......`) son **las mismas en
  MAME y en Flycast** (las decide el juego, no el emulador). Todo lo ya mapeado
  (`player+0xEC`, `+0x2A4`, `+0x2A8/+0x2AA`, `+0x314`…) se reutiliza tal cual.
- Nota: los watchpoints de MAME usan **direcciones físicas** del espacio del SH-4
  (aplicar el mismo `& 0x1FFFFFFF` / mirror cacheado-uncacheado que ya se usa).
- **División de trabajo:** Flycast sigue siendo el **lab de captura masiva**;
  MAME es el **bisturí** para 3-4 preguntas puntuales (A, B, C).

#### 2.2.1 Setup de MAME (checklist)
- **El debugger viene en el MAME oficial** — no hay que compilar nada ni buscar
  builds especiales. Se activa con el flag `-debug`. Descargar de **mamedev.org**
  o releases de `mamedev/mame` (no usar forks).
- **ROMs** (en la carpeta `roms/`), ambos obligatorios:
  - `awbios.zip` — BIOS de Atomiswave (sin esto NO bootea).
  - `kofxi.zip` — el juego. Soportado desde MAME **0.226+**.
  - Atomiswave está cifrado, pero MAME moderno trae las claves → con el set
    correcto funciona solo.
- **Error #1 = desajuste de versión:** el romset debe coincidir con la versión
  exacta de MAME. Auditar antes de nada:
  ```
  mame -verifyroms kofxi
  ```
  Debe decir `romset kofxi is good`. Si no, conseguir un set que matchee la versión
  (o auditar con clrmamepro contra el DAT de esa versión).
- **Orden de prueba (no saltar pasos):**
  1. `mame kofxi` — confirmar que bootea y se llega a una pelea.
  2. *Caveat de rendimiento:* Atomiswave en MAME es mucho más pesado que Flycast
     (necesita CPU decente); puede ir lento al **jugar**, pero da igual para
     **depurar** (se trabaja en pausa).
  3. `mame kofxi -debug` — abre pausado con la ventana del debugger.
- **CPU objetivo:** el `maincpu` de Atomiswave **es el SH-4** — la misma CPU cuyas
  direcciones (`0x8C......`) ya están mapeadas. Los watchpoints van sobre su
  espacio de programa.
- **Pendiente de afinar en el momento:** la forma exacta de la dirección del
  watchpoint (mapeo cacheado `0x8C...` → físico `0x0C...`) y **resolver el base del
  player en runtime** (cadena `team → entry → −0x614`) antes de cada `wpset`.

### 2.3 Fallback host-side (solo si no hay MAME)
Ya existe acceso por `ReadProcessMemory` al proceso de Flycast (base RAM por
patrón `MUTEKI`). Se podría poner un **hardware breakpoint de datos** (registros
DR0-3 de Windows, 2 B) sobre la dirección host de `player+0x2A8`. Cuando el código
JIT escribe ahí, dispara la excepción host. Inconveniente: el RIP host cae dentro
del bloque JIT, no es el PC del SH-4 directamente → hay que leer el contexto del
SH-4 desde Flycast. **Complejo; usar solo si MAME no es viable.**

---

## 3. Plan por incógnita

| # | Incógnita | Herramienta | Procedimiento |
|---|-----------|-------------|---------------|
| **A** | Fuente de **offX** (offY ya se entiende: ≈ `-hu*8+5`) | **MAME watchpoint** | `wpset player+0x2A8, 2, w` → al dispararse, anotar **PC** y el **puntero de origen** del valor escrito → cruzar con la sección/campo del UNI en Ghidra. Resuelve A en un disparo. |
| **B** | **Frame timer** (gapB2 era cero → offset errado) | **MAME watchpoint + Ghidra** | `wpset player+0x2A4, 2, w` (animFrameIndex) → hallar la función "anim tick". Ahí mismo están la **comparación de duración** y el **contador real** → ese es el timer. Confirmar en Ghidra. |
| **C** | **Input buffer** | **Ghidra + breakpoint** | Ya tenemos `read_input @ 0x8C01BAE0` (ver `disassembly_analysis.md` §7). Breakpoint ahí → ver dónde guarda el input decodificado → esa es la ubicación del buffer. Alternativa: write-diff con inputs controlados (TAS). |
| **E** | **Opcodes 0xA0xx de Sec4** | **Ghidra puro** | Buscar el switch / jump-table que despacha sobre el byte alto `0xA0` en el intérprete de Sec4. Localizar la función que recorre el cursor `+0x3FC`. Confirmar con un breakpoint en el intérprete. |
| **F** | **Slots de hitbox** (registro → 7 slots runtime) | datos ya capturados | Correlación registro UNI ↔ 7 slots `+0x314` frame a frame. No necesita debugger. |
| **A′/B′** | confirmación desde el código | **Ghidra** | Para el PC hallado en A/B, leer el pseudo-C: qué puntero del descriptor de personaje carga el offset / la duración. |

---

## 4. Secuencia recomendada

1. **Validar el método con algo conocido** (sin riesgo): poner un watchpoint
   sobre `actionID (+0xEC)` o `animFrameIndex (+0x2A4)` y verificar que se dispara
   al cambiar de animación. Si funciona, el toolchain está probado.
2. **Objetivo A:** mismo gesto sobre `+0x2A8` → PC + puntero origen → sección UNI.
   Mejora directa del viewer (anclaje horizontal pixel-perfect).
3. **Objetivo B:** watchpoint sobre `+0x2A4` → función anim-tick → timer real.
4. **En paralelo (independiente):** Ghidra para **E** (opcodes Sec4) y para
   confirmar A/B desde el pseudo-C.
5. **Objetivo C** al final, reusando `read_input @ 0x8C01BAE0`.

Pasos 1-3 dependen de MAME (o del fallback host-side). El paso 4 (Ghidra) no
depende de nada y puede arrancar cuando sea.

---

## 5. Requisitos / decisiones abiertas

- **MAME + romset de KOF XI Atomiswave** (`kofxi`): confirmar disponibilidad. Es
  el habilitador del camino A/B/C por watchpoint. Si no es viable → fallback §2.3.
- **Ghidra** con el ejecutable ya disponible: `rom_samples/ejecutable/ax3201p01.fmem1.dec_original`
  (8 MB, SH-4 big-endian, base `0x8C000000`, entry `0x8C000100`). El disasm lineal
  (`disassembly_analysis.md`) y las funciones ya identificadas (§7 de ese doc) son
  el punto de partida.
- **Resolver el base del player en runtime** para fijar las direcciones de los
  watchpoints (la cadena `team.entries[point] → entry.data − 0x614`); el valor es
  el mismo en MAME y Flycast.

---

## 6. Entregables esperados

- `frame_id → offX` y su **campo de origen en el UNI** (cierra Objetivo A → viewer
  pixel-perfect).
- Offset y semántica del **frame timer** (Objetivo B → simulación de timing).
- Ubicación del **input buffer** (Objetivo C → decodificar motiones 236/214/623…).
- Tabla de **opcodes 0xA0xx** decodificada (Objetivo E → ejecutar scripts de move
  en el simulador).
- Anotaciones de funciones clave del motor de animación → `docs/disasm_animation_engine.md`.

---

## 7. Por qué esto, y no más capturas

`offY` ya quedó explicado con los datos actuales; `offX` y el `frame timer` son
preguntas de **ubicación de dato / semántica de código**, no de cobertura. Más
peleas (o incluso el moveset guionizado completo) no las responden: solo un
watchpoint o el desensamblado señalan *quién escribe* y *de dónde lee*. El moveset
guionizado en training sigue siendo útil —pero para **poblar la DB** (actionID →
nombres/inputs/frame data), no para cerrar A/B/C.

---

## 8. ARRANQUE EJECUTADO (agosto 2026) — infraestructura de debugging en Flycast

> A diferencia de §0-7 (que asumían Flycast sin watchpoints y proponían MAME
> como bisturí), acá se retoma con un dato nuevo: el usuario tiene un build
> propio de Flycast con `GDB_SERVER` habilitado
> (`/home/tortita/flycast-debugger/flycast-gdb`, compilado desde
> `/home/tortita/Coding/flycast`, fork limpio de `flyinghead/flycast@master`
> sin parches). Esto habilita el camino "inyección de memoria" del pedido
> original **ya, sin esperar a resolver watchpoints**.

### 8.1 Qué se confirmó leyendo el código fuente (no solo probando)

- **Lectura/escritura arbitraria de memoria SH-4 — funciona hoy, sin compilar
  nada.** `core/debug/gdb_server.cpp` implementa completo los paquetes GDB
  `m`/`M`/`X`, que llaman directo a `DebugAgent::readMem`/`writeMem` →
  `addrspace::read/write8/16/32/64`. Verificado en vivo con
  `flycast-debugger/memtool.py` (cliente GDB-remote minimalista, sin depender
  de `gdb` porque Fedora lo compila sin soporte SH-4).
- **Watchpoints (break-on-read/write) — confirmado que NO están
  implementados**, no solo "probablemente" como decía §2.1: en
  `gdb_server.cpp::insertMatchpoint()`/`removeMatchpoint()`, los casos
  `BP_TYPE_HARDWARE_BREAK`/`WRITE_WATCHPOINT`/`READ_WATCHPOINT`/
  `ACCESS_WATCHPOINT` están *declarados* en el enum de `debug_agent.h` pero
  cada `case` hace `return ""` (protocolo GDB para "no soportado"). Solo
  `BP_TYPE_SOFTWARE_BREAK` (parche `trapa #0x20` en la instrucción) y
  single-step son reales.
- **Hallazgo nuevo que cambia el cálculo de factibilidad de §2.2 (MAME):**
  `DebugAgent::interrupt()` fuerza `config::DynarecEnabled = false` — o sea,
  en cuanto el debugger se conecta, **todo pasa a correr en el intérprete**
  (no en el JIT dynarec), y el intérprete pasa el 100% de sus accesos a
  memoria por un único punto (`addrspace::read/write*`). Implementar
  watchpoints reales sería entonces un parche acotado a ese accessor + cablear
  los tipos `Z2/Z3/Z4` que ya están declarados — **sin tocar el dynarec para
  nada**. Evaluado como factible pero **no implementado todavía** (queda como
  próximo paso si la correlación por inyección no alcanza para A/B).

### 8.2 Sesión de prueba: booteo + ciclo lectura/escritura

- `flycast-gdb -config config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no "kofxi.zip"`
  bootea, `awbios.zip`/`kofxi.zip` están en `~/Documents/Flycast CDI/`.
  `ForceFreePlay=yes` en `emu.cfg`, no hace falta crédito.
- **Confirmado el ciclo de trabajo del protocolo GDB**: cada conexión nueva
  dispara `GdbServer::clientConnected()` → `agentInterrupt()` → pausa el
  emulador. Hay que mandar `c` (continue) explícito para reanudar. `memtool.py`
  se extendió con un comando `continue` para esto.
- **Costo de performance confirmado empíricamente**: como cada conexión fuerza
  `DynarecEnabled=false` y no hay forma de volver a activarlo sin reiniciar
  Flycast, tras varias conexiones de `memtool.py` el juego se sintió a
  **~10 FPS** (intérprete puro) navegando menús. Implicancia: para sesiones
  largas de inyección/lectura conviene minimizar el número de reconexiones
  (agrupar lecturas), y usar el input driver (§8.3) en vez de timing humano
  para secuencias que necesiten framerate real.
- **Precaución de captura de pantalla**: `spectacle -f` (fullscreen) expone
  el escritorio completo, incluyendo otras ventanas (se vieron previews de
  Telegram/Instagram en una prueba, descartada). Usar siempre
  `spectacle -a` (ventana activa) para verificar visualmente el estado de
  Flycast sin exponer el resto del escritorio.

### 8.3 Control de inputs: gamepads virtuales por jugador (uinput/evdev)

- **Bloqueo encontrado**: este build de Flycast no permite que un mismo
  teclado maneje más de un jugador (P1 y P2 no pueden compartir el device
  "Keyboard"). Hacía falta un segundo dispositivo de input independiente para
  P2 (y luego, por consistencia, también para P1).
- **Solución**: gamepads virtuales por software vía `/dev/uinput`
  (equivalente Linux de `vgamepad`+ViGEmBus que ya usaba `scripts/tas_driver.py`
  en Windows). Requirió un fix de permisos de sistema (una sola vez, con sudo
  del usuario): `/dev/uinput` venía `crw------- root:root`; se agregó
  `KERNEL=="uinput", GROUP="input", MODE="0660"` en
  `/etc/udev/rules.d/99-uinput.rules` + reload. El usuario ya estaba en el
  grupo `input`.
- **Implementación** (`/home/tortita/flycast-debugger/`):
  - `virtual_pad_daemon.py P1|P2` — demonio persistente (Python + `evdev`)
    que crea UN dispositivo joystick (`KOF Virtual Pad P1`/`P2`) y lo
    mantiene abierto (así el mapeo de botones hecho una vez en Flycast no se
    pierde entre comandos). Escucha en un socket Unix
    (`/tmp/kof_pad_p1.sock` / `_p2.sock`).
  - `pad.py P1|P2 press|down|up|hat|neutral <código>` — cliente CLI para
    mandarle comandos al demonio.
  - `test_pad_events.py` — listener standalone que lee directo los event
    nodes del kernel para ambos pads (no depende de Flycast ni de
    `evtest`/`jstest`, que no están instalados en el sistema). Sirvió para
    aislar bugs sin necesidad de probar dentro del juego.
- **Gotcha encontrado y resuelto**: se usó a propósito el VID/PID real del
  **Xbox 360 Controller** (`045e:028e`) para que SDL/KDE lo reconocieran
  "lindo" — pero eso hace que le apliquen automáticamente el perfil de la
  base de datos de controles estándar de Xbox 360, que espera el **dpad como
  hat/POV axis**, no como botones sueltos. Con el dpad implementado como 4
  botones digitales (`BTN_DPAD_*`), los botones de cara (`BTN_SOUTH`, etc.)
  se reconocían bien en el tester de gamepads de KDE pero el dpad no hacía
  nada — a pesar de que los eventos crudos SÍ llegaban al kernel (confirmado
  con `test_pad_events.py`). Fix: dpad reimplementado como `ABS_HAT0X/Y` real
  (min -1, max 1). Confirmado funcionando en el tester de KDE tras el fix.
- **Estado actual**: ambos demonios corriendo (`js0`=P1, `js1`=P2, ambos
  visibles en la lista de controllers de Flycast). Falta completar el wizard
  de mapeo de botones de Flycast para el Puerto 1 (dirigido en vivo: el
  usuario relata qué pide el wizard, se le manda el botón virtual
  correspondiente); el resultado se piensa clonar para el Puerto 2 sin
  repetir el wizard, ya que ambos dispositivos son idénticos en capabilities
  (mismo layout de botones/hat) — solo cambiaría el nombre interno del
  archivo de mapeo.

### 8.4 Savestates de partida (build normal de Flycast, no el de GDB)

Tres slots guardados por el usuario en un Flycast sin GDB (para reproducir
luego dentro del build con debugger):
1. **Character select.**
2. **Leader select** (justo antes de order select).
3. **Pelea en curso, timer en 98**, ambos personajes movibles.

> ⚠️ Pendiente confirmar en esta sesión que el savestate #3 quedó con
> P1=Ash / P2=Oswald (lo acordado, por ser los dos personajes con más terreno
> mapeado en `docs/architecture/runtime/uni-ram.md`) y no con Kula u otro roster de la
> prueba exploratoria previa.

### 8.5 Evaluación honesta: ¿va a funcionar el experimento?

| Objetivo | Estado | Confianza |
|---|---|---|
| Inyección de memoria (leer/escribir cualquier dirección en caliente) | **Funciona ya**, probado en vivo | Alta — es la base más sólida de todo esto |
| Control de inputs reproducible por jugador (para ejecutar movesets a demanda) | Mecánicamente resuelto (eventos confirmados a nivel kernel); falta cerrar el wizard de mapeo en Flycast | Alta, es trabajo de terminar, no de investigar |
| Resolver **A** (offX) y **B** (frame timer) por watchpoint | **No implementado todavía** — factible por arquitectura (§8.1), pero es un parche C++ real a compilar | Media — depende de si la sola inyección/lectura dirigida alcanza antes de necesitar esto |
| Rendimiento para sesiones largas jugando en vivo con el debugger conectado | Degradado (~10 FPS, intérprete forzado) una vez que se conecta el debugger | Riesgo conocido — mitigar con inputs guionizados en vez de juego en tiempo real para capturas largas |

**Conclusión**: la mitad más dura de la pregunta original ("¿se puede
inyectar/cambiar memoria de Flycast?") ya está respondida que sí, sin
ambigüedad. Lo que queda abierto no es si es posible, sino cuánta
automatización (watchpoints reales) hace falta construir antes de que sea
*cómodo* responder preguntas tipo "¿quién escribe este campo?" en vez de
sólo "¿qué pasa si cambio este byte?".

### 8.6 Interfaz web para los pads virtuales (control desde el celular)

Mandar cada botón por CLI (`pad.py`) resultó demasiado lento para completar
el wizard de mapeo de Flycast a mano. Se agregó
`/home/tortita/flycast-debugger/web_pad_server.py`: server HTTP
(`0.0.0.0:8765`, sin dependencias externas) que sirve una página con dpad +
A/B/X/Y + LB/RB/LT/RT + Back/Start para P1 y P2 (toggle arriba para elegir a
cuál se le manda el input), controlable desde el celular por LAN
(`http://192.168.1.42:8765/`) o Tailscale (`http://100.123.150.66:8765/`).
Los botones usan `pointerdown`/`pointerup` (no `click`) para que mantener
apretado funcione de verdad (crouch, block, cargas). Internamente reenvía por
el mismo socket Unix que usa `pad.py`, hablando directo con
`virtual_pad_daemon.py`.

**Dos bugs de identidad de dispositivo encontrados y resueltos en el camino**
(quedan documentados porque si se vuelve a tocar `virtual_pad_daemon.py` es
fácil reintroducirlos):

1. **VID/PID de Xbox 360 real (`045e:028e`) hacía que SDL aplicara su perfil
   de `SDL_GameControllerDB`**, que espera los triggers (LT/RT) como ejes
   analógicos, no botones digitales. Como se declararon como botones en los
   índices crudos 6 y 7, el perfil los reinterpretaba como si fueran
   "Back"/"Start" del layout real (que ocupan esos índices en un Xbox 360
   real). **Fix**: VID/PID inventados (`0x3232`/`0x0001`, no matchean ningún
   perfil) — como beneficio extra, el nombre del dispositivo ahora se ve
   correcto en todos lados ("KOF Virtual Pad P1"/"P2") en vez de genérico
   "Xbox 360 Controller".
2. **Independiente del punto anterior**: `BTN_NORTH` y `BTN_X` son el
   *mismo* código crudo (`0x133`); `BTN_WEST` y `BTN_Y` también
   (`0x134`). Es ambigüedad del propio kernel/evdev (dos alias, un solo
   valor), no de ningún perfil de terceros — por eso sobrevivió al fix del
   punto 1. **Fix**: en la UI web, el botón etiquetado "Y" (arriba) manda
   `BTN_WEST` y el etiquetado "X" (izquierda) manda `BTN_NORTH`, invertido a
   como se esperaría por el nombre, para que se vea correcto en las
   herramientas que muestran el alias `BTN_X`/`BTN_Y` en vez de
   `BTN_NORTH`/`BTN_WEST`.

### 8.7 Mapeo final configurado en Flycast (Puerto 1 y Puerto 2)

Wizard de mapeo completado para ambos puertos vía la interfaz web. Semántica
de KOF XI confirmada por el usuario:

| Botón físico (UI web) | Código crudo | Función en KOF XI |
|---|---|---|
| A | `BTN_SOUTH` | Light Kick |
| B | `BTN_EAST` | Heavy Kick |
| X | `BTN_NORTH` | Light Punch |
| Y | `BTN_WEST` | Heavy Punch |
| RB | `BTN_TR` | Blow Off |
| RT | `BTN_TR2` | Heavy Kick (copia de B) |
| LB | `BTN_TL` | (sin asignar) |
| LT | `BTN_TL2` | (sin asignar) |
| Back | `BTN_SELECT` | (sin asignar) |
| Start | `BTN_START` | Start |
| dpad | `ABS_HAT0X/Y` | Movimiento (8 direcciones) |

Configurado igual en P1 y P2 (mismo layout de dispositivo en ambos pads
virtuales). Con esto ya se puede ejecutar cualquier normal/especial de
Ash/Oswald a demanda desde el celular para las pruebas de inyección de
memoria (§8.5).

### 8.8 Localización de los player structs — la tabla de direcciones fijas NO aplica esta sesión

Al cargar el savestate #3 (§8.4, Ash P1 / Oswald P2, timer 98) sobre el build
con GDB, las direcciones fijas de `uni_ram_analysis.md` §2
(`0x19885C` = P1 slot0, etc.) **leyeron todo cero o basura** — a diferencia
de PS2, Atomiswave asigna los player structs dinámicamente (confirmado:
`camera` @ `0x27CAA8` sí seguía siendo válida esta sesión — problema
específico de los player structs, no de la traducción de direcciones en
general). Seguir la cadena `team → entry → −0x614` a mano tampoco dio un
struct coherente (los punteros encontrados caen en otra región con más
punteros anidados, no en la base real).

**Método que sí funcionó, 100% determinista, sin adivinar offsets:**

1. Volcar la RAM completa (16 MB) en un archivo local. Con reads GDB grandes
   (256 KB por paquete, sin truncar — probado hasta 256 KB sin problema pese
   a que `qSupported` anuncia `PacketSize=4096`, ese límite solo aplica al
   framing de paquetes *entrantes*) el dump completo tarda **~3.6 s**.
   Script: `find_player_base.py`/`dump_ram.py` (scratchpad de la sesión,
   candidatos a moverse a `kof-combo-hitboxes/tools` si se vuelve a necesitar).
2. Buscar los bytes exactos de cada sección del `.UNI` (parseado con
   `src/pal_uni_parser.py::UNIFile.parse`) dentro del dump — exactamente la
   Estrategia 1 del Apéndice A de `uni_ram_analysis.md`, y confirma que sigue
   funcionando perfecto esta sesión: las ~19 secciones de Ash y Oswald
   convergieron en un único block base consistente cada una.
3. Con la Sección 19 ubicada, escanear el dump por punteros de 4 bytes
   alineados que caigan **dentro** del rango de esa sección — eso es
   `animDataPtr` (`player+0x200`), y el offset relativo dentro de Sec19 dice
   qué estado es (`+0x212` = idle, `+0x2BE` = benched/standby, confirmado
   igual que en el doc original). `player_base = dirección_del_puntero - 0x200`.

**Direcciones válidas para el savestate #3, esta sesión** (cambian si se
recarga el juego — no son fijas, hay que re-derivar con este método cada vez):

| Personaje | Player base | animDataPtr (Sec19+0x212, idle) |
|---|---|---|
| Ash (P1, point) | `0x8C196D3C` | `0x8CDC1C12` |
| Oswald (P2, point) | `0x8C19978C` | `0x8CC29B92` |

**Validación cruzada (todos los campos coinciden con el modelo documentado)**:
en ambos, `actionID=0`/`actionCategory=0` (idle), `hitboxesActive=0x0C` (bits
2,3 = vulnBox2+vulnBox3, exactamente el valor que documenta
`uni_ram_analysis.md` §12 para idle), y el contenido crudo de los hitboxes en
`+0x314` calza casi byte a byte con el ejemplo de Oswald idle ya documentado
ahí. `spriteOffsetX/Y` (`+0x2A8/+0x2AA`) ya lee valores chicos y plausibles
(Ash: offX=-37, offY=-111; Oswald: offX=-42, offY=-130) — es el campo
objetivo del Objetivo A, listo para correlacionar contra `animFrameIndex` por
movida.

> **Nota**: estas direcciones NO cambiaron al recargar el mismo savestate en
> una sesión nueva del emulador (probado). No son "fijas" en el sentido de
> estar hardcodeadas en el ejecutable, pero sí son **deterministas para un
> mismo `.state`** — no hace falta re-derivarlas si se recarga el mismo
> archivo, solo si se juega distinto o se carga otro save.

### 8.9 Primera captura real: Objetivo A desbloqueado (offX/offY por movida)

**Bug encontrado en el primer intento de poller** (`poll_offsets.py` v1):
reconectaba por TCP en cada lectura (2-3 conexiones por iteración). Cada
conexión nueva dispara `agentInterrupt()` (pausa), y el overhead de
reconectar constantemente dejaba al emulador corriendo tan poco entre pausas
que `animFrameIndex` avanzaba ~1 cada 10 segundos reales — casi congelado.
Sospecha (no confirmada) de que esto contribuyó a que el emulador se
colgara cuando se intentó hacer un load-state mientras el poller corría en
paralelo.

**Fix (`scripts/gdb_poll_offsets.py`, v2)**: **una sola conexión TCP
persistente** para toda la sesión de polling. Pausa con el byte crudo de
interrupt GDB (`\x03`, sin el framing `$...#`) en vez de reconectar; retoma
con `c` (sin esperar reply, no llega hasta el próximo stop). Con esto el
ciclo idle de Ash volvió a su cadencia normal (10 frames en ~2s, tal como se
ve jugando) y **no volvió a colgarse** en la sesión de prueba.

**Captura de 40s** (Ash P1, movido con `pad.py` — LP/HP/LK/HK de pie, LP/HK
agachado, HP en salto, Blow Off): 151 muestras, **12 actionID distintos**
capturados con su `animFrameIndex` y `(offX, offY)` reales por frame.
Ejemplo (actionID 160, probablemente el Blow Off por orden de ejecución):

```
action=160 animIdx=28  offX=-37 offY=-111
action=160 animIdx=30  offX=-37 offY=-119
action=160 animIdx=31  offX=-69 offY=-95
action=160 animIdx=32  offX=-69 offY=-103
action=160 animIdx=34  offX=-53 offY=-103
action=160 animIdx=35  offX=-49 offY=-95
action=160 animIdx=36  offX=-57 offY=-103
action=160 animIdx=37  offX=-45 offY=-111
```

`offX` varía frame a frame dentro de la misma animación (rango -25 a -101 en
toda la captura) — confirma que es un dato **por-sprite**, no un valor fijo
por acción, tal como sospechaba `plan_estudio_flycast.md` §11.

Datos guardados en el repo:
- `scripts/gdb_poll_offsets.py` — el poller v2, reutilizable.
- `rom_samples/offset_capture_ash_20260820.tsv` — captura cruda (151 filas,
  timestamp/action/animIdx/offX/offY).

**Pendiente para cerrar el Objetivo A del todo**: traducir `animFrameIndex`
al `frame_id` real de la tabla de offsets de Sección 10 (mismo mecanismo que
`uni_ram_analysis.md` §9), y cruzar cada `(offX, offY)` contra el contenido
del frame header/TileDescriptor correspondiente en el `.UNI` de Ash para
encontrar el campo de origen — con esta captura ya hay suficientes pares
frame↔offset para intentar la correlación por primera vez con datos 100%
verificados en runtime (no solo teoría).

#### 8.9.1 Intento de correlación (agosto 2026) — no cerrado, dos hallazgos honestos

**Bug de indexación encontrado y corregido primero**: `UNIFile.parse()`
(`src/pal_uni_parser.py`) filtra entradas inválidas al construir
`uni.frame_offsets`, así que esa lista **no es indexable 1:1 por
`animFrameIndex`** — el motor indexa la tabla cruda de Sección 10 sin
filtrar. Corregido en el script de correlación (`correlate_offx.py`,
scratchpad) leyendo la tabla directo: `struct.unpack_from("<I", sec10.data,
animidx*4)`. Esto es relevante para cualquier trabajo futuro con
`pal_uni_parser.py` y `animFrameIndex` — el helper actual del repo no sirve
para este propósito tal cual está.

**Hallazgo que complica la correlación simple**: para los actionID 90, 95 y
118 (aparentan ser animaciones de hitstun/reacción, compartidas entre
movidas), **el header crudo de 32 bytes de Sección 10 es byte-a-byte
idéntico entre distintos `animFrameIndex`**, pero `offX` sigue variando
frame a frame. Conclusión: en esos estados, `offX` no puede salir
únicamente del header estático — hay una componente dinámica (probablemente
física de knockback/deslizamiento) que se suma encima del offset base. Se
excluyeron esos 3 actionID de la correlación.

**Resultado de la correlación** (58 pares `(actionID, animFrameIndex)`
únicos, excluyendo los 3 de arriba, barrido de cada byte 0-31 del header
como s8 y cada posición como s16, correlación de Pearson contra `offX`):
mejor resultado **`s16@+01`/`s8@+02`, r ≈ -0.48** — una correlación
moderada, no la coincidencia limpia (r cercano a ±1, o match exacto de
valores) que confirmaría el campo. **No se considera resuelto.**

**Confusores identificados, no controlados en esta captura**:
- **Facing (mirando izquierda/derecha) no se registró** — si `offX` cambia
  de signo según hacia dónde mira el personaje (muy probable, es lo típico
  en motores 2D), mezclar frames de ambos facings en una sola correlación
  lineal destruye la señal. Es el sospechoso principal de por qué la
  correlación no cerró limpio.
- Tamaño de muestra modesto (58 pares) para 32 posiciones de byte candidatas
  distintas.
- No se probó todavía si `offX` sale de una combinación de bytes (no un
  único byte/word), ni si viene del TileDescriptor (Sección 11, vía
  `tile_ref`) en vez del header de Sección 10.

**Próximo paso concreto**: recapturar con `facing`/dirección incluida en el
poller (candidato: algún bit de `+0x204` `actionCategory` o un flag cercano
a `+0x2A8`, sin confirmar todavía), separar la correlación por facing, y si
sigue sin cerrar, ampliar el barrido a `tile_ref` → Sección 11
(TileDescriptor) en vez de asumir que todo sale del header de 32 bytes de
Sección 10.

#### 8.9.2 Hipótesis del facing DESCARTADA (agosto 2026)

Se probó directamente: se extendió `scripts/gdb_poll_offsets.py` para leer
también la posición X propia y la del oponente (mismo mecanismo de §8.10.2,
reusando `player_base` de ambos), calculando `facingLeft = selfX > oppX` en
vivo en vez de adivinar un byte de flag. Se recapturó Ash en idle+normales
primero mirando a la derecha, después **forzando un cruce de facing vía el
teletransporte de posición ya validado** (escribir `+0x000` bien pasado la
X del oponente) y repitiendo las mismas movidas mirando a la izquierda.

**Resultado claro: `offX` del idle fue idéntico (-37) en ambos facings.**
No se invierte de signo con el facing — el motor debe aplicar el flip
horizontal a nivel de render (mirroring de la textura), no en el valor
crudo que lee el player struct. **La hipótesis de que mezclar facings
explicaba la correlación débil (r≈-0.48) queda descartada.**

**Efecto secundario documentado** (posible falso positivo a evitar):
`+0x277` (que en un diff puntual anterior había parecido un candidato de
facing, 0x00→0x80) resultó ser **ruido transitorio ligado a la transición
del loop de idle** (pulsa 0x20/0x40/0x80 específicamente en el frame de
wrap-around `animIdx 9→0`, independiente del facing real, confirmado con
167/213 muestras en 0x00 y el resto disperso sin correlación con
`facingLeft`). No usar `+0x277` como flag de facing.

**Estado real del Objetivo A**: sigue abierto. Descartado el confusor de
facing, la explicación de la correlación débil pasa a ser: (a) hace falta
más muestras, (b) el campo real es una combinación de bytes no lineal, o
(c) `offX` sale de otra tabla (Sección 11 vía `tile_ref`, o Sección 18)
en vez del header de 32 bytes de Sección 10. No se investigó todavía cuál.

#### 8.9.3 OBJETIVO A CERRADO (agosto 2026) — ya estaba resuelto, faltaba leerlo

**El motivo de que §8.9.1/8.9.2 no cerraran: se estaba usando el modelo
VIEJO y marcado `DEPRECATED` de `pal_uni_parser.py`** (`parse_frame_table`,
"frame header de 32 bytes" indexado directo por `animFrameIndex`). El
propio código dice explícitamente que ese modelo **malinterpreta la
Sección 10**: la tabla no es de frames sino de animaciones, y cada
animación es una secuencia de *registros de 20 bytes* (`parse_animation_table`,
modelo verificado, ver docstring en el código y
`docs/architecture/formats/uni-animations.md` §2.1). Ese doc **ya tenía offX resuelto
desde julio 2026**, antes de arrancar esta sesión — no se había leído.

**La fórmula ya documentada** (`formato_UNI_animaciones.md` línea ~94):
campo `+12` del registro de 20 bytes (`AnimFrameRecord.tile_ref` en el
parser — el nombre del campo quedó desactualizado, ya no es un índice a
Tile Descriptor sino el offset X con bias):

```
offX = tile_ref_field - 1024
```

> **Corrección (19 octubre 2026).** Esa fórmula con sesgo coincide con el
> runtime sólo mientras el valor crudo caiga en `0x0200..0x05FF` (512..1535).
> `uni_decode_animation` lee el campo como entero de 10 bits con signo
> (`word & 0x3FF`, bit `0x200` = negativo; `uni.c:3943-3955`) y lo mismo hace ya
> el ETL del visor, que antes descartaba 7.750 registros del corpus (4,5%) por
> «fuera de rango». El «`+16`
> bits 0-11 = `frame_id` global» de esta entrada también quedó corregido: son 10
> bits (10-11 = flags, 12-15 = índice de descriptor) y los `frame_id` fuera del
> pool de Sec11 eran registros fantasma del barrido heurístico. Ver
> [sec10-segmentacion-parser-vs-runtime-2026-10-19.md](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

Y crucialmente: `+16` (bits 0-11) del mismo registro es el `frame_id`
**global**, que es exactamente lo que el runtime escribe en
`animFrameIndex` (player+0x2A4) — confirma que ese es el índice correcto
para correlacionar, no un offset dentro de una tabla de headers de 32 bytes.

**Validación independiente contra datos de runtime** (`scripts/validate_offx_resolved.py`,
cruza las 67 muestras `(actionID, animFrameIndex, offX)` de ambas capturas
de esta sesión contra `parse_animation_table()`): **49/67 (73%) coinciden
exacto** — no aproximado, exacto byte a byte tras la fórmula. Los 18
mismatches se concentran íntegramente en 2 actionID (98 y 160) — todos los
demás actionID (0, 4, 5, 8, 14, 23, 89, 90, 92, 95, 118) validan al 100%.
Hipótesis para esos 2: son movidas (probablemente especiales/command
normals de Ash — Ventose/Nivose/Vendemiaire tienen registros con bloques
extra más complejos) cuya animación específica no se está parseando bien
por `parse_animation_table` — **no invalida la fórmula**, es un bug de
cobertura del parser a investigar aparte.

**Conclusión**: Objetivo A **cerrado y confirmado con datos de runtime
verificados**, no solo con la evidencia de silueta/hitbox que ya tenía el
doc de julio. Pendiente menor: por qué 98/160 no parsean — candidato para
cuando se ataque el mapeo de `actionID` → nombre real de movida con el FAQ
de Ash.

### 8.10 Objetivo nuevo (aún no iniciado): posición del personaje en el mundo

Distinto de §8.9 (`spriteOffsetX/Y` = anclaje de *dibujo* del sprite, en
píxeles, relativo al origen del personaje). Lo que falta acá es la posición
**del personaje en el escenario** (su X/Y real de juego), que cambia con
movimiento/dash/empuje de moves — ej. atrás+B de Ash empuja hacia adelante
pese al input "atrás". Campo aún no identificado (no se buscó todavía; todo
lo mapeado hasta ahora es offset de sprite y hitboxes, no posición mundial).

**Cómo atacarlo** (misma infraestructura de §8.1-8.9, sin nada nuevo que
construir): usar `pad.py` para ejecutar 2B (atrás + B) en loop, mientras un
poller como `gdb_poll_offsets.py` —pero apuntando a un campo candidato de
posición en vez de `+0x2A8`— registra frame a frame. Candidatos a probar
primero: campos `s16`/`s32`/float aún no mapeados cerca de `+0x1C2`-`+0x2BA`
("anim_block_6" en la nomenclatura de `investigacion_pendiente.md` §6) o
`+0x228`/`+0x22C` (ya vistos variar en `uni_ram_analysis.md` §14 pero sin
interpretar). Firma esperada: un valor que **crece/decrece monótono** durante
los frames activos de 2B, en la dirección opuesta a lo que uno esperaría del
input crudo.

#### 8.10.1 Primer hallazgo (agosto 2026) — método de diff de struct completo, caso Prairial

El usuario proveyó `kofxi_ash_faq.txt` (guía de Ash de Psychochronic,
Shoryuken.com) con nombres reales de movidas. Identificó **Prairial (atrás +
LK)** como el caso de prueba: el FAQ dice "Ash gira hacia atrás con una
patada", pero visualmente el personaje avanza — justo la clase de desfase
animación-vs-posición que este objetivo busca explicar.

**Método**: en vez de adivinar un offset, se tomaron **5 snapshots del
player struct completo** (0x584 bytes, todo `+0x000`-`+0x584`) en distintos
momentos — baseline en idle, y 4 puntos cada ~150ms durante y después de
ejecutar Prairial — y se diffearon para ver qué bytes cambian de forma
consistente con una posición que se desplaza (script
`diff_prairial.py`, scratchpad de la sesión).

**Dos candidatos fuertes, distinguidos por un control (LP de pie, sin
desplazamiento, mismo método):**

| Offset | Tipo | Comportamiento en Prairial | Comportamiento en LP de pie (control) | Hipótesis |
|---|---|---|---|---|
| `+0x018` | u32 | Baja monótono: ~284,646 → 174,618 → 106,608 → 35,673 a lo largo de la movida | **No cambia en absoluto** (no aparece en el diff) | Contador de "desplazamiento/distancia restante" del *dash* embebido en la movida — específico de moves con avance físico, no genérico |
| `+0x29C` | u16 | Resetea bajo al empezar la acción, sube monótono (126→183→290→494) | También resetea bajo y sube (66→150→...) | **Candidato fuerte para el Objetivo B (frame timer)**, nunca resuelto en `investigacion_pendiente.md`/`plan_debugging_runtime.md` §0 — el offset viejo (Gap B2, `+0x18D`) había dado negativo (siempre cero); este es un candidato nuevo y no probado antes |

**Interpretación honesta — lo que esto NO es todavía**: `+0x018` explica el
*mecanismo* de por qué Prairial avanza (hay un contador de distancia que se
consume), pero **no es la posición absoluta X del personaje en el
escenario** — en ambos baselines (Prairial y LP) arranca en 0, o sea que es
relativo al inicio de la movida, no una coordenada de mundo. Falta un paso
más: encontrar el campo que sí sea la posición absoluta (candidato: debería
tener valores *distintos* en el baseline según dónde esté parado el
personaje en pantalla, cosa que `+0x018` no cumple). Ese campo probablemente
se actualiza usando `+0x018` como delta por frame — cruzarlos frame a frame
debería revelar cuál es cuál.

**Próximo paso concreto**: repetir el mismo diff de Prairial parado en dos
posiciones de pantalla distintas (ej. esquina izquierda vs. centro) — el
campo de posición absoluta es el que difiera en el *baseline* entre esas dos
corridas; `+0x018` debería tener el mismo baseline (≈0) en ambas.

#### 8.10.2 CONFIRMADO: `+0x000` es la posición X absoluta de Ash en el escenario

Hecho el diff de dos posiciones (idle antes/después de caminar a la
derecha, `diff_position.py`, scratchpad): **`+0x000` (u16, espejado en
`+0x00A`, `+0x00E`, `+0x012`, `+0x03C` — el mismo cluster que ya aparecía
duplicado en el diff de Prairial de 8.10.1) subió de 726 a 819** al caminar
a la derecha, con la sesión de idle-a-idle sin ninguna otra movida de por
medio.

**Confirmación definitiva por escritura directa** (no solo correlación):
con el personaje parado, se escribió `0x0BB8` (3000) en los 5 offsets
espejados y se tomó una captura de la ventana activa de Flycast antes y
después. Resultado: **Ash (retrato con borde rojo, pelo blanco-rosado) se
teletransportó visiblemente al otro lado de la pantalla, cruzando a
Oswald** — antes estaba a la izquierda, después el sprite de traje oscuro
(Oswald) quedó a la izquierda y Ash a la derecha. Exactamente lo esperado de
escribir un valor de posición X mucho mayor al que tenía.

```
+0x000 (u16, espejado en +0x00A/+0x00E/+0x012/+0x03C) = posición X absoluta
  - sube caminando a la derecha (confirmado: 726 → 819)
  - sube durante el avance de Prairial (mismo cluster de offsets, §8.10.1)
  - escribirlo directamente reposiciona/teletransporta al personaje (confirmado visualmente)
```

**Por qué está espejado en 5 offsets**: consistente con lo visto en
`uni_ram_analysis.md`/`plan_estudio_flycast.md` para otros punteros (varias
copias del mismo dato para distintos subsistemas — cámara, colisión,
render). No se investigó todavía cuál copia usa cada subsistema
específicamente, ni si escribir menos de las 5 alcanza.

**Nota metodológica importante que costó dos vueltas**: el timer de ronda
corre en tiempo real todo el tiempo que Flycast está corriendo, esté alguien
jugando o no — un savestate cargado **no es un standoff congelado**. Para
sesiones de trabajo largas, recargar el savestate periódicamente (o cada vez
que se retoma tras una pausa) en vez de asumir que el estado sigue siendo el
mismo de cuando se cargó.

**Capacidad nueva desbloqueada**: como esto es una escritura directa (no
solo lectura), ahora se puede **reposicionar personajes a demanda** para
armar escenarios de prueba específicos (esquina, rango exacto de un poke,
etc.) sin depender de caminar manualmente hasta ahí.

**Pendiente**: el objetivo original (2B/Prairial "avanza pese al input de
retroceso") ya tiene explicación mecánica completa: `+0x018` es el
contador de distancia-restante del dash embebido en la movida, que empuja
`+0x000` (posición X) hacia adelante frame a frame mientras se consume. Falta
solamente encontrar el equivalente en Y (si existe, para movidas con arco
vertical) y verificar si las 5 copias del cluster realmente hace falta
escribirlas todas o alcanza con una.

### 8.11 Cómo retomar (checklist rápido) — actualizado 2026-08-21

**Estado dejado corriendo** (puede seguir así, o cerrarse sin perder nada —
todo lo importante está en este doc y en el repo):
- `flycast-gdb` con `kofxi.zip` + savestate slot 2 (Ash/Oswald, timer ~84 al
  cierre de la sesión) cargado, GDB en puerto 3263.
- `virtual_pad_daemon.py P1` y `P2` (gamepads virtuales, sockets
  `/tmp/kof_pad_p1.sock` / `_p2.sock`).
- `web_pad_server.py` en `:8765` (solo hizo falta una vez, para el wizard de
  mapeo de botones de Flycast — el control real es todo vía `pad.py`
  scripteado; no molesta dejarlo).

**Para relanzar todo desde cero** (si se cierra Flycast, se reinicia la
máquina, o simplemente pasó mucho tiempo real — ver advertencia de timer
abajo):
```bash
# 1. Pads virtuales (necesario antes de abrir Flycast para que los detecte)
cd /home/tortita/flycast-debugger
python3 virtual_pad_daemon.py P1 &
python3 virtual_pad_daemon.py P2 &

# 2. Flycast con GDB + savestate de la pelea
#    (usar 'env' explícito antes del binario: el launch directo con
#    variables inline falló varias veces esta sesión sin motivo claro)
setsid nohup env DISPLAY=:0 WAYLAND_DISPLAY=wayland-0 XDG_RUNTIME_DIR=/run/user/1000 \
  ./flycast-gdb -config config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot=2 \
  "/home/tortita/Documents/Flycast CDI/kofxi.zip" &

# 3. Inputs: pad.py P1|P2 press|down|up|hat <codigo>  (ver §8.7 tabla de mapeo)
# 4. Memoria puntual: memtool.py read|write|regs|continue
# 5. Memoria en loop: scripts/gdb_poll_offsets.py <base_hex> <duracion_s> [<base_oponente_hex>]
#    - UNA sola conexion persistente (interrupt \x03 / continue), NO reconectar
#      por lectura — ver §8.9 la razon (casco al emulador la primera vez).
#    - NUNCA correr esto en paralelo con otro cliente GDB (memtool.py, otro
#      poller) — el servidor solo soporta una conexion `attached` a la vez;
#      la segunda pisa a la primera. Parar uno antes de arrancar el otro.
# 6. Direcciones de player struct: siguen siendo las mismas mientras se
#    cargue el MISMO archivo .state (determinista, confirmado dos veces).
#    Si se juega distinto o se guarda un savestate nuevo, re-derivar con el
#    metodo de §8.8 (byte-exact match de las secciones del .UNI en un dump
#    de RAM completo, despues buscar el puntero a Sec19 -> base = ptr-0x200).
#    Los scripts puntuales de ese descubrimiento no sobrevivieron esta
#    sesion (se perdieron entre scratchpads); el metodo completo esta
#    documentado en prosa en §8.8 y es facil de re-escribir.
```

**Direcciones válidas para el savestate #3** (Ash P1 / Oswald P2):
`Ash player base = 0x8C196D3C`, `Oswald player base = 0x8C19978C` (§8.8).
`Ash X position = base+0x000` (u16, espejado en `+0x00A/+0x00E/+0x012/+0x03C`, §8.10.2).

**⚠️ El timer de ronda corre en tiempo real siempre** (no es un standoff
congelado) — recargar el savestate si pasaron más de ~1-2 minutos reales
desde la última carga, antes de confiar en cualquier lectura o intentar un
input.

**⚠️ Los inputs necesitan hold largo** (~800ms sostenidos, confirmado en
vivo): el juego corre en modo intérprete (dynarec forzado a apagado en
cuanto se conecta el debugger, ver §8.1) y va notablemente más lento que
tiempo real. Un `press` corto (80ms, el default de `pad.py`) alcanza para
botones aislados en idle pero **no** para inputs que necesitan que el motor
vea el estado sostenido (agachado + botón, motions). Usar `pad.py <P> down
<código>` + `sleep 0.8` + `pad.py <P> up <código>` en vez de `press` para
esos casos.

**Todo lo cerrado hoy** (agosto 21):
1. **Objetivo A: CERRADO Y VALIDADO** (§8.9.3). La fórmula ya estaba en
   `docs/architecture/formats/uni-animations.md` desde julio (`offX = registro[+12] -
   1024`, modelo `parse_animation_table` verificado) — se validó contra 67
   muestras de runtime de esta sesión: 49/67 exacto. `pal_uni_parser.py`
   tiene un modelo viejo (`parse_frame_table`) marcado DEPRECATED que no
   sirve para esto — usar `parse_animation_table` siempre.
2. **Posición X absoluta de Ash: encontrada y confirmada por teletransporte
   visual** (§8.10.2) — `base+0x000`, espejada en 4 offsets más.
3. **Mecánica de Prairial (atrás+LK) explicada**: `+0x018` es un contador de
   distancia-restante del dash embebido que empuja la posición X (§8.10.1).
4. **Hipótesis de facing como causa de ruido en la correlación: DESCARTADA**
   con prueba directa (§8.9.2) — `offX` no cambia de signo con el facing.
5. Candidato nuevo para el viejo Objetivo B (frame timer): `+0x29C` (§8.10.1),
   sin confirmar todavía a fondo.

**Pendiente concreto para la próxima sesión** (actualizado 2026-08-22, ver §8.12):
1. ~~Los 2 actionID que no validaron en el Objetivo A (98 y 160)~~ →
   **RESUELTO, no era un bug de cobertura del parser**: era un bug de
   `gdb_poll_offsets.py` que truncaba `animFrameIndex` a 1 byte. Corregido;
   ver §8.12.
2. ~~Terminar de confirmar `+0x29C` como frame timer real~~ → **avance
   fuerte**: es un contador de "frames desde que empezó la acción actual"
   (no resetea por sprite-frame ni por loop de animación, sólo al cambiar
   `actionID`). Ver §8.12. Falta: confirmarlo contra el campo `duration` de
   cada registro de Sec10 para ver si predice transiciones de frame.
3. ~~Crossup + knockdown~~ → **RESUELTO 2026-08-22** (§8.15): salto
   cruzado ejecutado y capturado con datos reales de posición/facing de
   ambos personajes, incluyendo el flip de facing simultáneo en el
   instante del cruce.
4. ~~Mapear `actionID` → nombre real de movida con `kofxi_ash_faq.txt`~~ →
   **avance grande 2026-08-22** (§8.14): 11 movidas confirmadas + 4
   actionID de salto (9/12/10/13, §8.15). Sigue pendiente: Floreal,
   Ventose (confirmación limpia), Standing E, specials/supers con motion.
5. ~~Posición Y absoluta~~ → **RESUELTO 2026-08-22** (§8.15): `+0x002`
   (mismo cluster de mirrors que X, 2 bytes después de cada uno).
6. Objetivo C (input buffer) — ni empezado.
7. Semántica fina de Sección 18 (sub-tablas 1-5) y de los bloques extra de
   Sección 10 no decodificados (§9 de `formato_UNI_animaciones.md`).

### 8.12 Sesión 2026-08-22: bug crítico en el poller, Objetivo A 100% cerrado, avance fuerte en Objetivo B, y `playerTablePtr` verificado en vivo

**Contexto**: se retomó la sesión para responder "¿qué falta para mejorar el
visor/simulaciones?" y seguir atacando pendientes en vivo con Flycast+GDB.

**Bug encontrado y corregido en `scripts/gdb_poll_offsets.py`**: la línea
que leía `animFrameIndex` (`player+0x2A4`) lo hacía como **un solo byte**
(`data[0x2A4-0xEC]`), pese a que `formato_UNI_animaciones.md` §5 documenta
explícitamente que ese campo es **u16** y que leerlo como u8 trunca
cualquier frame_id > 255 — exactamente el mismo error que ese doc atribuye
a "los docs viejos". Esto explica retroactivamente el §8.9.3 (actionID 98 y
160 no validaban contra `parse_animation_table`): **no era un problema de
cobertura del parser ni de la fórmula de offX** — el `animFrameIndex`
capturado en 2026-08-20/21 para esas dos movidas estaba mal (sus frame_id
reales son 257-268 y 284-293, muy por encima de 255, así que se leían
truncados y colisionaban con frame_id de otras animaciones tempranas como
el idle). Diagnóstico confirmado offline (sin Flycast corriendo) cruzando
`sec5_entry(actionID) → sec4_script → animID → parse_animation_table` para
reconstruir el `frame_id` real y verificar que coincidía exacto con
`animFrameIndex & 0xFF` de las capturas viejas.

**Fix**: `anim_idx = struct.unpack_from("<H", data, 0x2A4-0xEC)[0]`. Se
aprovechó el mismo cambio para loguear `+0x29C` (candidato de frame timer,
§8.10.1) en cada muestra.

**Re-validación en vivo con el fix**: se relanzó `flycast-gdb` con el
savestate #3 (slot 2), se confirmaron las direcciones ya documentadas
(`Ash=0x8C196D3C`, `Oswald=0x8C19978C` — **siguen siendo deterministas para
este `.state`**, un boot en frío las reprodujo exacto) y se capturó una
secuencia corta (idle → agachado+HK sostenido 800ms → idle) con el poller
corregido. Resultado: **16/16 muestras exactas** contra
`parse_animation_table` (`rom_samples/offset_capture_ash_fixed_20260822.tsv`),
incluyendo las animaciones de frame_id alto (276-283, la misma familia que
el actionID 99/98 que fallaba antes). **Objetivo A: cerrado al 100%, no
solo 73%** — el 27% de mismatches de la sesión anterior era enteramente el
bug del poller, no una limitación real del modelo del UNI.

**Objetivo B — avance fuerte, `+0x29C` caracterizado**: con el frame timer
ahora logueado en cada muestra, se observó su comportamiento a lo largo de
una acción completa: `272 → 314 → 377 → 467 → 579 → 691 → 776 → 913 → 1005`
durante TODA la ejecución de action=99 (con `animFrameIndex` cambiando 8
veces en el medio, 276→283) — **no resetea entre frames de sprite ni entre
vueltas de loop de una animación** (se probó también en idle: sube
`107→212→317→451→566→656` mientras `animFrameIndex` da vueltas 0→1→2→3→4→5
sin reiniciar el timer). Sólo resetea a un valor bajo nuevo cuando cambia
`actionID` (idle→agachado+HK: salta a 314 de entrada porque ya llevaba
tiempo corriendo esa acción antes del primer poll; agachado+HK→idle: cae a
107). **Conclusión**: `+0x29C` es un contador de **"frames transcurridos
desde que empezó la acción/estado actual"**, no un timer de duración
por-sprite-frame como se conjeturaba originalmente en el viejo Objetivo B
(§0, `gapB2`). Útil igual para simulación (frame data, hitstun, punish
windows) pero con semántica distinta a la esperada — falta cruzarlo con el
campo `duration` de cada registro de Sec10 para confirmar si predice
exactamente cuándo cambia `animFrameIndex`.

**`playerTablePtr @ 0x8C217FD0` verificado en vivo por primera vez**
(hallazgo tomado de `kofxi_training_lua/docs/PLAN.md`, pendiente desde la
sesión anterior): es un array fijo de 12 punteros SH-4, **no cambia con el
savestate** (a diferencia del player_base clásico). Confirmado en esta
sesión: coincide exacto con las direcciones ya conocidas del savestate #3
tras un boot en frío, y la regla de facing activo (`+0x8C ∈ {0,2}`, banca
`0x3C/0x3E`) predijo correctamente los 2 luchadores activos, validado
cruzando con un input real (P1 down+HK cambió el actionID exactamente del
slot identificado como Ash). Nuevo script reusable:
`scripts/find_active_players.py` — reemplaza el método de §8.8 (byte-match
de secciones + escaneo de punteros a Sec19), que en esta sesión **falló**:
un dump completo de RAM mostró que las Secciones 10 y 19 ya no están
presentes byte-a-byte en RAM (probablemente el runtime las transforma al
cargar — su tabla de offsets se convierte en punteros absolutos). Las
Secciones 5 y 18 sí seguían intactas en RAM, pero eso no bastó para
localizar el player_base sin `playerTablePtr`.

**Gotcha de proceso, documentado para no repetirlo**: un `alt+tab` a ciegas
(vía `ydotool`, para intentar confirmar visualmente el personaje con
`spectacle -a`) aterrizó en una ventana de GIMP con un proyecto personal
del usuario (tarjeta de contacto con nombre/teléfono/email) — nada se
compartió, la captura se borró al toque, pero confirma que en este entorno
hay más ventanas abiertas de las esperadas. **No usar alt+tab a ciegas para
"encontrar" la ventana de Flycast** — si hace falta identificar visualmente
algo, verificar primero qué ventana está activa, o preferir directamente
métodos de identificación por memoria (como el usado acá: provocar un
input y ver qué slot cambia) en vez de screenshots.

**Scripts nuevos en `scripts/`**: `find_active_players.py` (método
preferido, ver arriba), `find_player_base.py` (fallback documentado,
método viejo de §8.8, con nota de por qué falló esta sesión),
`investigate_action_animid.py` / `dump_sec4_script.py` (decodificación
manual de Sec5→Sec4→animID usada para diagnosticar el bug del poller,
reusable para mapear cualquier actionID a su animID real sin necesidad de
capturar en runtime).

### 8.13 Enfocar la ventana real de Flycast sin alt-tab a ciegas

Pedido del usuario tras el incidente de §8.12 (alt-tab a ciegas exponiendo
una ventana privada): encontrar un método dirigido para traer Flycast al
frente sin tocar ninguna otra ventana. Resuelto vía **scripting de KWin
por D-Bus** (`org.kde.kwin.Scripting`, KWin 6.7 en este KDE Wayland):

1. `Scripting.loadScript(path, name)` carga un script JS que corre en el
   contexto del compositor, con acceso a `workspace.windowList()` (cada
   ventana con `.caption`, `.resourceClass`, `.minimized`) y
   `workspace.activeWindow = w` para enfocar una ventana específica sin
   afectar las demás.
2. **Problema encontrado**: el `print()` de estos scripts no llega a
   `journalctl` (ni por `--user`, ni filtrando por `_PID` del proceso
   `kwin_wayland`) — la categoría de logging parece estar deshabilitada
   por defecto. Sin esto, no había forma de verificar el resultado sin un
   screenshot (justo lo que se quería evitar).
3. **Fix**: un servicio D-Bus propio y minúsculo
   (`reporter_service.py`, `dbus-python` + `GLib.MainLoop`, expone
   `org.tortita.Reporter` en el bus de sesión con un método
   `Report(text)` que escribe a un archivo) al que el script de KWin le
   manda el resultado vía `callDBus(...)`. Con esto se puede confirmar
   `activeWindow.caption`/`.resourceClass` después de cada intento sin
   necesidad de ver la pantalla.
4. Ventana real de Flycast identificada: `resourceClass == "flycast-gdb"`,
   caption `"Flycast - The King of Fighters XI"` (el match por caption
   conteniendo "flycast" en minúsculas también matchea, pero
   `resourceClass` exacto es más robusto).

**Herramienta resultante**: `/home/tortita/flycast-debugger/focus_flycast.py`
(copiada también a `kofxi_training_lua/flycast_gdb/`). Levanta el reporter
si no está corriendo, carga/corre el script de KWin, y confirma por
D-Bus — no requiere `gdb`, no toca otras ventanas, no necesita
screenshot. Uso: `python3 focus_flycast.py` (exit code 0 si encontró y
enfocó Flycast).

**Nota**: el foco de ventana **no afecta la recepción de inputs de los
pads virtuales** — el joystick uinput/evdev funciona a nivel de kernel
independientemente de qué ventana tenga foco (confirmado empíricamente:
los inputs de `pad.py` cambiaron `actionID` en vivo mientras Konsole
tenía el foco, antes de resolver este punto). Enfocar Flycast sólo hace
falta quẽ para que **el usuario** pueda ver la partida, no para que los
scripts funcionen.

### 8.14 Mapeo actionID → nombre de movida real (Ash), primera pasada

Con `kofxi_ash_faq.txt` como referencia de inputs, se escribieron
`scripts/map_actionids_ash.py` / `map_actionids_ash2.py`: ejecutan cada
input vía `pad.py`, esperan a idle, ejecutan la movida, y leen
`player+0xEC` (actionID) en caliente. **Usan una única conexión GDB
persistente para todo el batch** (lección de §8.9 aplicada correctamente
esta vez — la v1 del script creaba una `GdbClient()` nueva por lectura
dentro de `wait_idle()` y eso sí volvió a casi congelar el emulador,
igual que documenta §8.9; se corrigió antes de tomar los datos buenos).

**Confirmado** (input ejecutado tal como se esperaba, resultado estable):

| Movida (FAQ) | Input | actionID |
|---|---|---|
| Standing LP | LP | 89 |
| Standing LK | LK | 92 |
| Standing HP | HP | 95 |
| Standing HK | HK | 98 |
| Crouching LP | D + LP | 90 |
| Crouching LK | D + LK | 93 |
| Crouching HP | D + HP | 96 |
| Crouching HK (sweep) | D + HK | 99 |
| Messidor | F + LP | 184 |
| Prairial | B + LK | 186 |
| Nivose LK (tentativo) | charge D→U + LK | 103 |

**Patrón estructural nuevo**: los normales de pie van **89, 92, 95, 98**
(espaciados de a 3) y los agachados **90, 93, 96, 99** (mismo espaciado,
+1 respecto al de pie) — sugiere que el motor reserva bloques de 3
actionID consecutivos por normal (¿fases startup/active/recovery?, sin
confirmar) y agrupa de a 4 normales por postura. Iterando ese patrón
debería predecir varios actionID más sin necesidad de probarlos en vivo.

**Corrección importante a un hallazgo viejo**: §8.9.1 (sesión anterior)
había etiquetado actionID **90, 95 y 118** como "aparentan ser animaciones
de hitstun/reacción compartidas". Con este mapeo, **90 = Crouching LP** y
**95 = Standing HP** — movidas normales comunes y corrientes, no hitstun.
Esa hipótesis vieja queda **retractada**; probablemente lo que se observó
ahí (header de Sec10 idéntico entre `animFrameIndex` distintos) tenía otra
explicación, a revisar si se retoma el Objetivo A en animaciones
compartidas.

**No confirmado / para retomar**:
- **Floreal (B+HP)**: devolvió actionID=95 (= Standing HP) en dos
  intentos con distinto pre-hold (150ms y 400ms) — el mismo patrón de
  input SÍ funcionó para Prairial (B+LK, dio 186), así que no es un
  problema de dirección/facing (confirmado: Ash facing correcto, back =
  LEFT). Hipótesis: conflicto de prioridad específico con HP, o el input
  buffer necesita el botón *durante* el cambio de dirección en vez de
  después. Sin resolver.
- **Ventose (charge B→F+LP)**: devolvió actionID=184 (= Messidor, el
  command normal simple de F+LP) en vez de un actionID de especial —
  la carga de 1s real probablemente **no alcanzó** los frames de juego
  necesarios: con el debugger conectado el emulador corre en intérprete
  puro y notablemente más lento que tiempo real (§8.1/§8.2), así que 1s
  real puede equivaler a muchos menos frames emulados que los ~45-60
  típicos que piden las cargas en KOF. Probar con cargas de 3-4s reales.
- **Standing E**: probado como LP+HP simultáneo (suposición, no
  confirmada por el FAQ qué botón físico es E) → actionID=87, pero ese
  mismo valor aparece en personajes en banca (§8.12, facing 0x3C/0x3E) —
  sospechoso de ser una lectura de transición/neutral, no la E real. Hace
  falta confirmar qué botón físico dispara "E" en este mapeo de Atomiswave
  antes de reintentar.
- Special/Super motions (Vendemiaire, Thermidor, Pluviose, Germinal): ni
  intentados — requieren cercanía al oponente y/o meter, más elaborado de
  garantizar en un savestate reusado.

**Ronda 4 (direcciones solas, sin botón — lo que faltaba, señalado por el
usuario)**: `Crouch (solo D)` dio actionID=**5** (nuevo, no visto antes).
`Walk back`/`Walk fwd` dieron actionID **2** y **1** respectivamente — y
al repetir la prueba con Ash **teletransportado al otro lado de la
pantalla** (facing invertido de `0x2`→`0x0`, confirmado), el resultado se
mantuvo **relativo al facing, no a la pantalla**: sostener la dirección
que apunta hacia el oponente siempre dio actionID=1, la dirección
contraria siempre dio actionID=2, sin importar de qué lado físico está
parado Ash. **Esto corrige `formato_UNI_animaciones.md` §4**, que tenía
la tabla de Sección 19 al revés (decía `act 1 → walk back, act 2 → walk
fwd`) — es **`act 1 → walk fwd`, `act 2 → walk back`**. Corregido en ese
doc.

**Ronda 3 (retry con carga larga)**: con carga de 4s reales (en vez de
1s), **Ventose LP dio actionID=188** — distinto de Messidor (184), esta
vez sí parece un actionID nuevo y plausible para el especial. Pero el
intento inmediato siguiente (Floreal, B+HP con el botón apretado *durante*
el cambio de dirección) dio el **mismo** 188 — probablemente contaminado:
`wait_idle()` sólo espera 2s a que vuelva a `actionID=0` antes de la
siguiente movida pero no aborta si no lo logra, y la animación completa de
un fireball (startup+viaje+recovery) corriendo en intérprete puede superar
esos 2s fácil, así que el segundo test pudo haber arrancado mientras
Ventose seguía activo. **`Ventose LP=188` queda como tentativo** (un solo
dato, sin repetición limpia); Floreal sigue sin confirmar. Para la próxima
pasada: subir el timeout de `wait_idle` a 4-5s y/o chequear explícitamente
que volvió a 0 antes de continuar (hoy `do_move` ignora el `bool` que
devuelve `wait_idle`).

### 8.15 Posición Y absoluta encontrada, y el crossup confirmado con datos reales

Pedido del usuario: retomar el objetivo del salto cruzado (crossup) con
posición absoluta, y probar los mapeos de movidas desde el otro lado de
la pantalla (lo que dio la corrección de §8.14 sobre `act 1`/`act 2`).

**Método para la posición Y**: en vez de adivinar un offset, se tomó una
serie de snapshots del struct completo (`player+0x000` a `+0x600`) cada
100ms durante un salto neutro repetido (dpad UP sostenido ~3.5s reales,
dos ciclos de salto), y se buscó por código qué campo u16/s16 forma una
"joroba" que arranca y vuelve **exactamente** al mismo valor baseline al
aterrizar (a diferencia de X, que sólo se mueve monótono al caminar, Y
debe volver al piso). Encontrado en un solo intento:

```
+0x002 (u16, mismo cluster de mirrors que X: +0x00C/+0x010/+0x014/+0x03E)
  = posición Y absoluta, convención pantalla (Y menor = más arriba)
  - baseline en el suelo: 672 (igual al de X en este savestate, coincidencia
    de esta escena, no una relación matemática)
  - mínimo en el pico del salto: 491 (altura del salto ~181 unidades)
  - vuelve a 672 EXACTO al aterrizar, dos ciclos seguidos, confirmado
```

Es decir: **el par de posición absoluta es `{X: u16 @ +0x000, Y: u16 @
+0x002}`**, espejado juntos en los mismos 4 offsets extra ya conocidos
para X (`+0x00A/+0x00E/+0x012/+0x03C` para X ↔ `+0x00C/+0x010/+0x014/
+0x03E` para Y — cada mirror de Y vive 2 bytes después del mirror de X
correspondiente, coherente con `{x,y}` empaquetado).

**Bonus, de paso**: `+0x01E` (s16) resultó ser la **velocidad vertical**
(no la posición) — sube a un pico positivo al iniciar el salto, cruza por
cero en el punto más alto del arco, y baja a negativo mientras cae,
reseteando a 0 en cada aterrizaje. Coherente con física de gravedad
constante. Útil aparte para simular el arco de un salto sin tener que
integrar la posición desde cero.

**El crossup, confirmado con datos reales** (`scripts/crossup_capture.py`,
captura en `rom_samples/jump_y_position_capture_20260822.tsv`):
secuencia completa barrida→salto adelante sobre Oswald tumbado/de pie,
trackeando X/Y/facing/actionID de ambos personajes con la conexión GDB
persistente. Resultado, con los timestamps reales:

1. Barrida (Crouching HK, actionID Ash=99) conecta: Oswald pasa por
   actionID 360 (reacción de golpe, con un pequeño rebote en Y:
   672→627→672) y luego 298 (candidato a "caído/knockdown" — encaja con
   el rango "acciones altas ~290+" que documenta `formato_UNI_animaciones.md`
   §4), y se recupera a actionID 0 (de pie) bastante rápido en tiempo real
   (~5s) — probablemente porque el intérprete corre mucho más lento que
   tiempo real, así que esos ~5s reales son pocos frames de juego; para la
   próxima vez, saltar apenas se vea actionID≠0 en vez de esperar a que
   la ventana de "wait" completa termine.
2. Con el dpad en `UPRIGHT` sostenido, Ash pasa por actionID **9**
   (arranque de salto), **12** (aéreo, arco completo de salto adelante),
   **10** (aterrizaje) y **13** (post-aterrizaje) — cuatro actionID
   nuevos, no vistos en el mapeo de movidas de §8.14 (que sólo cubrió
   normales/especiales desde el piso).
3. **El cruce en sí**: Ash arranca en `x=850` (a la izquierda de Oswald,
   que está en `x≈1026`). Durante el arco del salto, `x` de Ash sube
   monótono (850→862→...→1022) mientras `y` baja y luego sube (parábola
   ya caracterizada). Entre el sample `jump20` (Ash x=1022, todavía a la
   izquierda) y `jump21` (Ash x=1062, ya a la derecha), **Ash cruza la
   posición de Oswald**. Oswald es empujado (su x baja de 1026 a 998,
   colisión de pushbox) y pasa a actionID=37 (reacción al empuje/cruce).
   Al aterrizar (`jump25`, Ash x=1093 > Oswald x=998): **el facing de
   Ash cambia de `0x02`→`0x00` y el de Oswald cambia de `0x00`→`0x02`,
   simultáneo, en el mismo sample** — ambos personajes invierten su
   facing en el instante exacto del cruce, exactamente como preguntaba
   el usuario en la sesión original que arrancó todo esto (§0 de este
   documento, la pregunta de por qué Prairial "atrás" avanza hacia
   adelante — la intuición de que el cruce voltea el facing de ambos
   jugadores queda confirmada con datos, no sólo con teoría).

**Corroboración adicional del modelo facing-relativo de §8.14**: el
salto se ejecutó sosteniendo `UPRIGHT` (dirección de pantalla fija) todo
el tiempo, sin cambiarla — y aun así el propio juego reinterpreta
"adelante" según el facing vigente en cada instante (antes del cruce,
`RIGHT` era "hacia el rival"; después del cruce, con el facing ya
invertido, seguir sosteniendo el mismo `RIGHT` de pantalla ya sería
"alejarse" — coherente con que `act 1`/`act 2` sean relativos al facing y
no a la pantalla, tal como se confirmó por separado en §8.14).

**Pendiente**: no se probó todavía qué pasa si se suelta el input justo
en el cruce (mixup real de crossup en juego real) ni se cuantificó cuánto
dura la ventana de facing-ambiguo cerca del punto de cruce (¿hay un frame
donde ninguno de los dos tiene facing definido, o el cambio es atómico?
en esta captura fue un solo sample de diferencia, 0.35s reales — no
alcanza la resolución para afirmar que es atómico a nivel de frame de
juego).

**Qué le pasa a Oswald en el cruce** (pregunta del usuario): se identificó
el archivo UNI de Oswald (`0006_0001.UNI`, confirmado por match exacto de
`offX` en `animFrameIndex=27` contra los 3 candidatos del roster) y se
decodificó actionID=37 (el que toma Oswald al ser cruzado, ver arriba):
categoría Sec19 `[0]` (la misma que idle) pero **animID=22, distinto del
idle (animID=0)** — sólo 2 registros de 3 ticks cada uno (6 frames, ~0.1s
de juego). Es un "snap-turn" casi instantáneo, no una animación de giro
elaborada — el motor lo trata como una variante corta del estado neutral,
no como una acción propia con su categoría dedicada.

### 8.16 Ronda 5 del mapeo: Ventose confirmado, actionID 160 = Standing E (cierra un misterio de la primera sesión)

Pedido del usuario: reintentar Floreal y Ventose, y decirle qué falta
mapear. Con eso se armó una ronda 5 (`scripts/map_actionids_ash5.py`):

- **Ventose LP: CONFIRMADO** — `actionID=188`, reproducido 2 veces con
  cargas de 2.5s y 4s reales (round 3), consistente. La carga de ~1s de
  las rondas 1-2 no alcanzaba (el intérprete corre mucho más lento que
  tiempo real, así que 1s real son pocos frames de carga real).
- **`actionID 160` = Standing E (Blow-Off, RB/`BTN_TR` confirmado por el
  usuario en §8.7)**. Esto **cierra un misterio que venía desde la
  sesión original** (§8.9: "actionID 160, probablemente el Blow Off por
  orden de ejecución" — una conjetura nunca verificada) — ahora
  confirmado con un input real, no una suposición.
- **Jumping normals, 3 de 4 confirmados**: LP=8, HP=106, HK=109. LK dio
  103 — **el mismo valor que se había atribuido a "Nivose LK" en la
  ronda 2**, lo que revela que esa atribución estaba **mal**: la técnica
  de ronda 2 (cargar abajo, tirar arriba, LK) en realidad ejecuta un
  salto normal con LK en el aire (jumping LK), no el especial —
  soltar el input hacia arriba ya es indistinguible de saltar. **Nivose
  sigue sin confirmar**; para la próxima vez hay que apretar K en el
  instante exacto de soltar la carga hacia arriba, con el personaje
  todavía en el piso (ventana de reversal), no después de ya estar en el
  aire.
- **Floreal sigue sin resolverse**, cuarto intento fallido: esta vez se
  confirmó explícitamente que el personaje estaba en `actionID=2` (walk
  back) *antes* de apretar HP, descartando el problema de timing de
  dirección — y aun así dio `95` (Standing HP) de nuevo. Los cuatro
  intentos (150ms, 400ms, simultáneo, y con walk-back confirmado) fallan
  igual. Hipótesis que quedan: (a) el mapeo de botón HP (`BTN_WEST`) no
  es el que realmente dispara Floreal en este build, (b) Floreal
  requiere alguna condición extra no capturada por el FAQ (¿rango,
  alcance, no-cancelable desde cierto estado?), o (c) simplemente no
  existe tal cual en esta versión del juego. No se investigó más a fondo
  — cuatro intentos limpios fallidos amerita parar y pedir ayuda en vez
  de seguir adivinando variantes de timing.

### 8.17 Rondas 6-8: Floreal corregido (B+HK, no B+HP) y Nivose confirmado

El usuario detectó dos errores propios en la lectura del FAQ / técnica de
input:

1. **Floreal es B+HK, no B+HP** — el propio texto del FAQ dice "Ash spins
   forward with a **kick**", inconsistente con el input "B + HP" que
   había copiado; probable error de parseo/OCR del FAQ original.
   Corregido: **Floreal (B+HK) → actionID=187**, confirmado limpio en el
   primer intento con la técnica ya validada (walk-back confirmado antes
   de apretar el botón).
2. **Nivose necesita charge ≥30 frames de juego**, y con el intérprete
   corriendo más lento que tiempo real (§8.1), eso pedía **al menos 2s
   reales de carga**, no el ~1s usado en rondas 1-2. Aun con eso, las
   rondas 6-7 revelaron un problema de **orden de eventos**: soltar
   `hat UP` *antes* que el botón deja un frame de "sólo dirección" que el
   juego resuelve como salto liso antes de que el botón llegue (de ahí
   que rondas 1-2 y el primer intento de la 6 dieran el mismo actionID
   que "jumping LK/HK"). Apretar el botón *mientras todavía se sostenía
   abajo* tampoco sirve (ronda 7, LK): eso ejecuta la Crouching LK normal
   antes de que la dirección cambie. La secuencia que sí funcionó: soltar
   `hat UP` y presionar el botón **en el mismo instante, sin sleep
   intermedio** (dos llamadas a `pad.py` consecutivas sin esperar entre
   ellas), con carga de 3.5-4s:
   - **Nivose HK → actionID=191** (ronda 7, primer intento limpio).
   - **Nivose LK → actionID=190** (ronda 8, repitiendo la misma técnica
     para LK con 4s de carga).

**Tabla final de actionID de Ash mapeados esta sesión** (acumulada,
2026-08-22):

| Movida | Input | actionID | Confianza |
|---|---|---|---|
| Idle | — | 0 | Alta |
| Walk fwd | F | 1 | Alta |
| Walk back | B | 2 | Alta |
| Crouch | D | 5 | Alta |
| Standing LP/LK/HP/HK | botón | 89/92/95/98 | Alta |
| Crouching LP/LK/HP/HK | D+botón | 90/93/96/99 | Alta |
| Standing E (Blow-Off) | RB/`BTN_TR` | 160 | Alta |
| Messidor | F+LP | 184 | Alta |
| Floreal (⚠️ ver §8.19: nombre corregido, antes mal llamado "Prairial") | B+LK | 186 | Alta |
| Prairial (⚠️ ver §8.19: nombre corregido, antes mal llamado "Floreal") | B+HK | 187 | Alta |
| Ventose LP | carga B→F+LP | 188 | Alta |
| **Nivose LK** | carga D→U+LK (simultáneo) | **190** | **Alta** |
| **Nivose HK** | carga D→U+HK (simultáneo) | **191** | **Alta** |
| Jump startup/aéreo/aterrizaje/post | U(+dir) | 9/12/10/13 | Alta |
| Jumping LP/HP/HK | botón en el aire | 8/106/109 | Media-alta |
| Jumping LK | botón en el aire | — | Contaminado, repetir |
| Vendemiaire, Thermidor, Pluviose, Germinal, Sans-Culottes | motions/meter | — (66 tentativo para Sans-Culottes) | No probado en serio |

**Patrón nuevo, útil para predecir sin probar en vivo**: los "unique/
special moves" de Ash caen en un bloque contiguo **184-191** (Messidor
184, ¿185 sin usar o Ventose distinto?, Floreal 186, Prairial 187,
Ventose LP 188, ¿189 = Ventose HP, sin probar?, Nivose LK 190, Nivose HK
191) — un actionID por combinación movida×fuerza, igual que el patrón ya
visto en los normales (bloques de 3) pero acá empaquetado sin huecos.
Sugiere que **189 = Ventose HP** es predecible sin necesidad de probarlo
en vivo, sólo para confirmar el patrón.

**Pendiente para la próxima**: FAQ adicional sobre las variantes de salto
(el usuario ofreció uno — "hay varios tipos de saltos que dependiendo de
si se agrega abajo o no y si se hace tap o se mantiene cambian las
propiedades") — los `Jumping LP/HP/HK` de esta sesión usaron un solo tipo
de salto (tap UP, sin abajo primero); falta diferenciar hop vs jump vs
super jump y sus variantes con el FAQ de saltos antes de mapear las
jumping normals a fondo.

### 8.18 Command grab, overhead, su interacción, y supers con recursos infinitos

Pedido del usuario: mapear Vendemiaire (command grab) y Messidor
(overhead) **conectando de verdad** sobre Oswald (no sólo el whiff),
entender qué pasa si se encadenan, y por fin probar los supers — para lo
cual pidió llenar vida/timer/super al máximo, recordando que
`kofxi_training_lua` ya tenía esas direcciones resueltas.

**Vida/timer/super al máximo — reusando `kofxi_training_lua/kofxi.cht`**:
las direcciones ya estaban verificadas ahí contra el juego real (no hubo
que redescubrirlas). Team struct: P1 base `0x8C27CB54`, P2 = P1+`0x1F8`.
Confirmado en vivo (lectura antes de escribir, valores plausibles no-cero,
luego escritura y relectura exacta):

| Campo | Offset (rel. a team base) | Máx |
|---|---|---|
| timer | fijo `0x8C131E2C` (+ mirrors `0x27CB78`/`0x27CB7E`) | 99 |
| vida char1/2/3 (+ "visible") | `+0x150`/`+0x170`/`+0x190`, stride 2B para valor/visible | 0x70 (112) |
| super meter | `+0x88` | 0xE0 (224) |
| tag meter | `+0x8C` | 0xE0 (224) |

**Restricción importante descubierta**: el servidor GDB de Flycast sólo
acepta **una conexión `attached` a la vez** (ya documentado en §8.11) —
esto descarta dejar un "trainer" en loop de fondo mientras se corre
cualquier otro script de prueba (competirían por la única conexión). En
vez de eso: `flycast-debugger/refill.py` expone `refill_all(client)`,
pensada para **reusarse dentro de la misma conexión persistente** que ya
tenga abierta cada script de prueba (se llama en cada iteración de los
loops de polling) — mantiene vida/timer/super tope durante toda la sesión
de pruebas sin necesitar un proceso separado. `fill_meter.py` (sólo
super/tag) queda como utilidad suelta más chica.

**Vendemiaire (command grab, HCF+HP cerca) — conecta, secuencia clara**:
con Ash teletransportado a `x=880` (cerca de Oswald en `x=928`):
`Ash: 192 (startup/whiff) → 201 (conecta, se sostiene durante el juggle)`.
`Oswald: 0 → 402 → 305 → 308 → 345` — una secuencia de 4 actionID
distintos durante el agarre, coherente con "leads to juggles" del FAQ
(el command grab de Ash tiene una animación de whiff que encadena en
juggle, no es un simple "agarra y tira").

**Messidor (overhead, F+LP) — conecta, aislado y limpio**: con Ash cerca
de Oswald, `Ash: 184` (constante), `Oswald: 0 → 308` (reacción de golpe),
sostenido varios frames, y recupera a `0` mientras Ash sigue en 184
(frames de recovery de Ash). El `308` de Oswald es el **mismo actionID**
que aparece como fase intermedia del juggle de Vendemiaire — sugiere que
es un estado de hitstun genérico/compartido entre distintos tipos de
golpe, no algo específico de Messidor.

**"¿Qué pasa cuando conectan ambas cosas?" — probado directamente**:
Messidor conecta (`Oswald→308`) y, **inmediatamente después**, se
intentó Vendemiaire. Resultado: `Ash queda en 192 todo el tiempo (nunca
sube a 201)`, `Oswald se queda en 0` — **el grab whiffea, no conecta**.
Esto confirma con datos de runtime lo que ya decía el FAQ ("Messidor...
no advantage from it when it connects", "Vendemiaire... cannot be comboed
into"): Oswald se recupera del hitstun del overhead antes de que las
frames activas del grab lleguen. La firma runtime para distinguir
"grab conecta" de "grab whiffea" quedó clara: **si `Ash` llega a
actionID=201, conectó; si se queda sólo en 192, whiffeó.**

**Supers — Thermidor confirmado, Pluviose tentativo**:
- **Thermidor (QCFx2+LP) → actionID=193**, sostenido ~3s reales (una
  animación larga, coherente con un Super Desperation Move), con una
  fase de cola en **194** antes de volver a idle. Motion QCF con 0.28s
  por punto (`DOWN→DOWNRIGHT→RIGHT`) funcionó consistente esta vez — las
  rondas 9-11 fallaban con motion más rápida (0.12s/punto) o timing
  inconsistente entre intentos; no se aisló la causa exacta pero la
  motion más lenta y deliberada resolvió el problema.
- **Pluviose (QCFx2+LK) → dio 194** en el único intento limpio — **el
  mismo valor que la fase de cola de Thermidor**. Ambigüedad sin resolver:
  ¿es coincidencia (194 = pose de recovery genérica compartida entre
  varios supers) o Pluviose no se ejecutó realmente y lo que se capturó
  fue sólo el resto de la cola de Thermidor arrastrada desde el intento
  anterior? **No se puede afirmar con confianza que 194 = Pluviose** —
  pendiente de repetir empezando de un reload limpio (no encadenado
  después de Thermidor) para aislarlo del todo.

**Pendiente**: Germinal (super durante Sans-Culottes) y confirmar 189 =
Ventose HP (predicción del patrón de §8.17, sin probar). Aislar Pluviose
correctamente.

### 8.19 FAQ nuevo (`faq_kofxi_ps2.txt`, guía de sistema completa) — corrige un error propio: Floreal y Prairial estaban con los nombres cambiados

El usuario proveyó un segundo FAQ (`faq_kofxi_ps2.txt`, guía de Tel,
cubre el sistema completo del juego + movelist de todos los personajes,
más riguroso que el FAQ inicial de Ash usado en §8.14). Contradice al
primer FAQ en un punto clave:

```
COMMAND ATTACKS (Ash)
f+A     Messidor    [O]  (A = Light Punch)
b+B     Floreal     [M]  (B = Light Kick)   <- el FAQ original decía B+HP
b+D     Prairial    [M]  (D = Hard Kick)    <- el FAQ original decía B+LK
```

Descripciones: **"FLOREAL: Ash steps forward with a kick"** — esto es
**exactamente** el movimiento que motivó el objetivo de posición
absoluta desde el arranque de toda esta investigación (§0: "atrás + LK
mueve hacia adelante"). **"PRAIRIAL: Ash hops back with a kick"** — el
que sí retrocede.

**Corrección**: los actionID ya capturados en vivo (§8.14/8.17) siguen
siendo correctos como *datos de input*, pero las **etiquetas de nombre
estaban invertidas**:

| Input | actionID | Nombre correcto (antes) | Nombre correcto (ahora, FAQ de Tel) |
|---|---|---|---|
| B+LK | 186 | "Prairial" | **Floreal** |
| B+HK | 187 | "Floreal" | **Prairial** |

El movimiento original de la sesión #1 (el que motivó todo el objetivo
de posición absoluta, `docs/plans/plan_debugging_runtime.md` §8.10-8.10.2, el
contador `+0x018` de distancia-restante) es entonces **Floreal
(actionID 186)**, no Prairial como se venía diciendo. No cambia ningún
hallazgo técnico (offsets, fórmulas, mecánica del dash) — sólo el nombre
correcto de la movida.

**Confirmaciones cruzadas contra lo ya mapeado (todo consistente,
ningún otro cambio de actionID)**:
- `E` es un **botón dedicado** (Blowback/CD attack) — no una combinación
  de botones, confirma que `RB`/`BTN_TR`→actionID 160 (§8.16) era la
  interpretación correcta.
- `P` = A o C (LP o HP), `K` = B o D (LK o HK) — confirma que Ventose LP
  (188), Nivose LK/HK (190/191) y Vendemiaire con HP (192/201) usaron los
  botones correctos.
- Vendemiaire es `hcf+C (near)` = `hcf+HP` cerca — exactamente lo
  probado en §8.18.
- Thermidor `qcf,qcf+P`, Pluviose `qcf,qcf+K` — confirma la motion usada
  en §8.18.

**Hallazgo nuevo, no probado todavía**: hay una movida más, separada de
Vendemiaire — **Brumaire** (`b/f+C/D` cerca, el **agarre básico/normal**,
`[U]` unblockable), distinta del command grab especial. No se testeó en
esta sesión.

**Tipos de salto, por fin documentados** (lo que pidió el usuario para
mapear bien las jumping normals):

```
tap ub/u/uf                      Low jump (hop)
press/hold ub/u/uf                Normal jump
tap df-db, luego lightly ub-uf    Fast hop (más lejos y rápido que el hop, misma altura)
tap db-df, luego ub-uf            High Jump (más alto, "super jump")
```

Los `Jumping LP/HP/HK` capturados en §8.16 usaron un `tap UP` simple sin
abajo antes — corresponde a **Low jump (hop)**, no a un salto normal ni
al high jump usado en el crossup de §8.15 (que sí fue un salto sostenido
con `UPRIGHT`, más cercano a "Normal jump"). Para mapear las jumping
normals a fondo hace falta repetir con las 4 variantes (hop/normal
jump/fast hop/high jump) por separado — cada una puede tener hitboxes y
propiedades de golpe distintas.

**Bonus de sistema, útil para el simulador más adelante** (de la misma
guía, sección `GAME SYSTEM`/`MISCELLANEOUS`, no probado todavía en vivo):
Emergency Evade (`AB`/`b+AB`), Guard Cancel Evade (1 stock), Quick
Emergency Evade, Fallbreaker (`AB`/`f+AB` al despertar), Tag Out/Quick
Shift/Saving Shift (`AC`/`BD`), Throw Escape (mismo botón que el agarre
del rival, o `C+D` juntos). El **cancel chart** de Ash (`Standing near/
far`, `Crouching`, `Vertical/Diagonal jump`, con nivel de golpe M/O/L y
cancelabilidad por botón) también quedó documentado en el FAQ — insumo
directo para el visor cuando se ataque la simulación de combos legales.

### 8.20 Los 4 tipos de salto y Brumaire (agarre básico)

Pedido del usuario: mapear las jumping normals con los 4 tipos de salto
del FAQ de sistema (§8.19), y los throws normales (Brumaire).

**Los 4 tipos de salto dan actionID de vuelo distintos** (probados
solos, sin botón, ángulo casi-vertical excepto donde se indica):

| Tipo | Técnica usada | Secuencia actionID |
|---|---|---|
| Hop (tap U) | `UP` 0.1s, soltar | 8 (arranque) → 14 (aire) → 23 (aterrizaje) |
| Normal jump (hold U) | `UP` 0.5s sostenido | 11 (aire, sin arranque distinto visible) → 23 |
| Fast hop (tap DR,DL,UR) | `DOWNRIGHT`→`DOWNLEFT`→`UPRIGHT`, cada uno ~80ms | 9 (arranque) → 18 (aire) → 24 (aterrizaje) |
| High Jump (tap DL,DR, hold U) | `DOWNLEFT`→`DOWNRIGHT`→`UP` 0.4s | 20 (aire, sin arranque distinto visible) → 23 |

Los aterrizajes se comparten entre varios tipos (23 para Hop/Normal
jump/High Jump; Fast hop tiene el suyo propio, 24) — coherente con el
patrón ya visto de reacciones/poses genéricas compartidas entre estados
distintos. El salto usado en el crossup de §8.15 (sostenido en
`UPRIGHT`, no vertical) dio una familia totalmente distinta (9/12/10/13)
— confirma que el **ángulo** (vertical/adelante/atrás) también separa
familias de actionID, no sólo el tipo. No se exploraron los 3 ángulos ×
4 tipos completos (12 combinaciones) — se priorizó High Jump adelante por
ser el más relevante para combos/crossups.

**Jumping normals durante High Jump — set completo y limpio**:

| Botón | actionID |
|---|---|
| LP | 136 |
| LK | 139 |
| HP | 142 |
| HK | 145 |

Espaciado de 3 entre botones, **el mismo patrón** ya visto en normales de
pie/agachados (§8.16) y en el bloque de especiales (§8.17) — refuerza que
el motor reserva bloques de 3 actionID consecutivos por normal en
cualquier categoría de postura.

**Jumping normals durante Normal jump — sin resolver del todo**: LP y LK
dieron 8 y 103 respectivamente, **los mismos valores del arranque de Hop
(8) y de la vieja contaminación con Nivose/jump (103)** — indica que la
ventana de 0.35s antes de apretar el botón todavía cae en la fase de
arranque del salto, no en pleno aire. HP=106 y HK=109 (de la ronda 5) sí
muestran el espaciado de 3 esperado entre sí, así que esos dos probablemente
sean correctos; LP/LK de Normal jump quedan pendientes de repetir con más
delay antes del botón.

**Brumaire (agarre básico, `b/f+HP` o `b/f+HK` cerca) — confirmado,
distinto de Vendemiaire**: con Ash teletransportado a ~35 unidades de
Oswald, botón sostenido 150ms (no un "press" corto de 80ms — con press
corto el agarre no se distinguía del normal y sólo pegaba un golpe
suelto, ver el intento fallido inicial más abajo):

| Input | actionID Ash | actionID Oswald (agarrado) |
|---|---|---|
| fwd+HP | **176** | **400** |
| fwd+HK | **177** | **401** |

A diferencia de Vendemiaire (que muestra una secuencia de 4 actionID
distintos en Oswald durante el juggle, §8.18), Brumaire da un único
actionID de reacción sostenido — un lanzamiento simple, sin combo
automático, coherente con ser el throw básico y no el command grab
especial. Los números de reacción (400/401) caen justo antes del 402 que
abre la secuencia de Vendemiaire — sugiere que 400-402+ es el rango de
"reacciones a ser agarrado", análogo al 305/308/345 visto para hitstun
normal y al 8-9/14/18/20/23/24 visto para estados de salto: el motor
agrupa actionID por *categoría de evento*, no por personaje ni por
movida individual.

**Intento fallido inicial, documentado para no repetirlo**: la primera
prueba de Brumaire (con Oswald a 46 unidades y un `press` corto de 80ms)
dio `Ash=95` (Standing HP normal) y `Oswald=305` (hitstun normal) — el
agarre no se distinguió del golpe suelto. Hace falta **cerca de verdad**
(~35 unidades) y **sostener el botón ~150ms**, no un tap corto, para que
el juego priorice el throw sobre el normal.

### 8.21 Normal jump LP/LK cerrado, normales cancelados, y primer intento con Sans-Culottes

Pedido del usuario: cerrar Normal jump LP/LK, e investigar dos cosas que
no se habían tocado — normales **cancelados desde otro golpe** (el FAQ
distingue propiedades "standalone" vs "when cancelled into") y qué pasa
**dentro de Sans-Culottes**.

**Normal jump LP/LK: cerrado**. La ronda 18 apretaba el botón a 0.35s de
soltar `UP`, todavía en el arranque del salto (por eso daba 8 y 103, los
mismos valores contaminados de siempre). Subiendo a 0.55s (confirmado
`actionID=11`, en pleno aire, justo antes de apretar) se obtiene el set
limpio: **LP=100, LK=103, HP=106, HK=109** — espaciado de 3, coincide con
`HP`/`HK` ya confirmados en la ronda 5. **Esto también resuelve una duda
vieja**: el `103` que se sospechaba contaminado con Nivose (§8.16-8.17)
era, en realidad, siempre Jumping LK — nunca fue Nivose.

**Normales "cancelados desde otro golpe" — Messidor probado**: el FAQ
dice "MESSIDOR: Overhead punch, unless canceled into" (pierde la
propiedad overhead si se llega a él cancelando desde un normal, en vez de
ejecutarlo suelto). Se probó Crouching LP (90) cancelado inmediatamente a
Messidor (F+LP) vs. Messidor suelto desde idle:

- **El `actionID` no cambia**: ambos dan **184**. La propiedad de
  "cancelado vs suelto" no se codifica como un actionID distinto para
  esta movida.
- **Diff de struct completo entre ambos casos** (mismo actionID=184,
  capturado en el primer frame que lo alcanza cada uno):
  candidato más limpio encontrado: **`+0x4b2`**, `0x01` (suelto) →
  `0x00` (cancelado) — un flip booleano puro, la firma típica de un flag
  de estado. También difieren varios bytes del bloque de hitboxes
  (`+0x314`-`+0x31C`), que podría reflejar el cambio real de nivel de
  golpe (overhead→algo más), pero **sin control de que ambas capturas
  cayeran en el mismo frame exacto de la animación**, así que ese diff
  puede ser ruido de timing en vez de la señal real. **`+0x4b2` queda
  como candidato fuerte, no confirmado** — hace falta repetir con ambos
  casos alineados al mismo `animFrameIndex` antes de afirmarlo.

**Sans-Culottes (LDM, 4 botones simultáneos) — activación confirmada,
mecánica de "sin carga" NO demostrada todavía**:
- Secuencia de activación: **66** (pose, ~1.3s) → **67** (transición
  breve) → **87** (se estabiliza aquí, no vuelve a `0`).

> **⚠️ Corrección 2026-08-22, más tarde en la sesión (§8.24)**: esta
> secuencia (66→67→87) **no era Sans-Culottes** — los 4 botones
> simultáneos disparan **Tag Out**, no la LDM (confirmado luego con la
> técnica correcta, A→B→C→D en secuencia, que da 88→195, ver §8.22 más
> abajo). `87` es simplemente el idle genérico de un personaje **en
> banca** (confirmado con `find_active_players`-style scan: el slot que
> queda en `87` muestra `facing∈{0x3C,0x3E}`, la firma de banca ya
> documentada en §8.8) — no tiene nada que ver con ningún buff activo.
- **Se intentó Ventose sin cargar (F+LP directo) y Nivose con carga
  mínima (0.1s) mientras Ash estaba en `87`: ninguno de los dos disparó
  la movida** — el actionID se quedó en `87` ambas veces, ni siquiera
  ejecutó el command-normal competidor (Messidor, para el caso de F+LP).
  **No se pudo confirmar la mecánica de "cancela specials sin cargar"
  que documenta el FAQ** — candidatos: (a) el buff ya había expirado
  para cuando se probó (el FAQ dice ~5-6s, y entre la activación, el
  primer intento y el segundo pasó bastante tiempo real, aunque no está
  claro cómo se mide esa ventana con el intérprete corriendo más lento),
  (b) el mecanismo de cancelación necesita venir de *dentro* de un
  command-normal ya en curso (tal como dice el FAQ: "cancel his unique
  moves into any of his charged base specials"), no como input suelto
  desde idle — es decir, habría que repetir el experimento como
  Messidor/Floreal/Prairial **cancelado** hacia Ventose/Nivose, igual
  que se hizo arriba con Messidor cancelado desde Crouching LP.

**Pendiente concreto para la próxima**: repetir Sans-Culottes con la
ventana de tiempo más ajustada (probar Nivose/Ventose apenas se llega a
`87`, sin las pausas de `wait_idle`/`go_neutral` entre medio) y, sobre
todo, probarlo como **cancel desde un command-normal en curso** en vez de
como input suelto — es la lectura más fiel del texto del FAQ.

### 8.22 Correcciones del usuario: Sans-Culottes es A→B→C→D en secuencia (no simultáneo), y el cancel debe probarse desde Standing close LK

El usuario corrigió dos cosas de §8.21: (1) presionar los 4 botones
**simultáneos** para Sans-Culottes activó por error un **tag/cambio de
personaje** (`AC`/`BD` = Tag Out, ver la tabla de sistema §8.19) — hay
que presionar **A, luego B, luego C, luego D, en secuencia rápida, no
juntos**; (2) para el normal "cancelado hacia un command normal" hay que
usar un botón débil, preferentemente **close B (Standing close LK)**, no
Crouching LP.

**Incidente y recuperación**: el intento simultáneo de la ronda 22 cambió
el personaje activo de P1 (confirmado con `find_active_players`-style
scan: el slot en `0x8C196D3C` pasó a `facing=0x3E` (banca) y otro slot
`0x8C197B40` pasó a activo). Se recargó el savestate para volver a
Ash/Oswald.

**Standing close LK — actionID nuevo, distinto del "far" ya mapeado**:
con Ash a ~40-45 unidades de Oswald, LK solo da **actionID=91**, distinto
de los 92 ya documentados para el LK "far" (§8.16, probado a 320
unidades de distancia). Esto **confirma en runtime** la distinción
`near`/`far` que ya mostraba la cancel chart del FAQ (§8.19: "Standing
near B = [L]", "Standing far B = [M]" — propiedades de golpe distintas
según el rango) — no es sólo una diferencia de hitbox, es un **actionID
completamente distinto**. Oswald reacciona con `304` al conectar,
coherente con el impacto normal ya visto.

**Cancel Standing close LK → Messidor: NO se logró demostrar**, pese a 5
intentos con variantes de técnica (cancelar sin pausa de lectura
intermedia, con `LK` sostenido en vez de `press`, con distintos delays
entre 0 y 100ms). En casi todos los intentos, Ash se queda en `91`
sosteniendo su propia animación hasta volver a `0`, sin pasar nunca por
`184` — ni siquiera transitoriamente en el muestreo más fino (cada
0.08s). Se sospecha que el problema es de **latencia del pipeline de
input** (cada llamada a `pad.py` es un proceso Python nuevo, con
~50-100ms de overhead de arranque; encadenar dos inputs con una ventana
de cancel de pocos frames de juego puede simplemente no ser viable con
esta arquitectura) más que un error de qué botones usar. **Queda como
limitación conocida, no resuelta esta sesión** — necesitaría un cliente
de input de menor latencia (mandar ambos comandos en un solo mensaje al
daemon, sin dos `subprocess.run` separados) para tener una chance real
de acertarle a la ventana de cancel.

**Sans-Culottes, reintentado bien (A→B→C→D en secuencia)**: secuencia
limpia **88** (pose, breve) → **195** (sostenido, glow activo) — **sin
tag-switch esta vez**, confirmado que Ash sigue activo (`facing=0x2`)
después. `195` encaja justo después del bloque de supers (`193`
Thermidor, `194` cola/Pluviose-ambiguo) — el bloque contiguo de
especiales/únicos ahora es **184-195**.

**Nivose sin cargar durante Sans-Culottes (con el buff correctamente
activo esta vez, confirmado en `195`): sigue sin dispararse.** Se
detectó `195` activo y se probó `U+LK` inmediato (sin ningún `D` antes)
— Ash se quedó en `195` sin transicionar a `190`/`191`. **Dos intentos
limpios (con la activación correcta) y ninguno demostró la mecánica de
"sin carga".** Hipótesis que quedan abiertas: (a) el beneficio de "sin
carga" es específicamente para **cancelar desde un command-normal ya en
curso** (Messidor/Floreal/Prairial), no para ejecutar el especial suelto
desde neutral — el texto del FAQ menciona ambos beneficios juntos mismo
pero no aclara si son independientes; (b) el mismo problema de latencia
de input que afecta el cancel de arriba. **No resuelto, pendiente para
otra sesión con mejor infraestructura de input** (posiblemente extender
`virtual_pad_daemon.py` para aceptar una secuencia de comandos en un solo
mensaje de socket, en vez de un proceso `pad.py` nuevo por comando).

### 8.23 Bug real encontrado: `GdbClient()` pausa el emulador al conectar — y el cancel SÍ se logró demostrar

Investigando por qué el cancel de §8.22 no se lograba ni con cero pausas
intermedias, se encontró la causa real: **conectar un nuevo cliente GDB
pausa el emulador automáticamente** (`agentInterrupt()` en
`clientConnected()`, ya documentado en §8.2) — y varios scripts de esta
sesión (`map_cancels_ash5.py`, `_ash6.py`, el primer intento con
`pad_seq.py`) creaban `client = GdbClient()` al principio y mandaban los
inputs del pad **sin llamar `client.cont()` primero**. Resultado: **todos
esos inputs se mandaron con el juego completamente congelado** — no es
que se perdiera la ventana de cancel, es que el juego no estaba corriendo
en absoluto mientras se mandaban. Esto también pudo afectar intentos
previos de esta sesión que abrían una conexión nueva justo antes de una
secuencia de inputs sin un `cont()` explícito de por medio.

**Fix**: `client.cont()` inmediatamente después de construir
`GdbClient()`, antes de mandar cualquier input.

**Segunda pieza, `pad_seq.py`**: nueva utilidad
(`flycast-debugger/pad_seq.py`) que abre **una sola conexión de socket**
al daemon del pad para toda una secuencia de comandos con delays
controlados (`pad.send(...)`, `pad.sleep(...)`), en vez de un proceso
`pad.py` nuevo por comando (~50-100ms de overhead de arranque de Python
cada vez, que sí rompía timings ajustados).

**Con ambos fixes, el cancel Standing close LK → Messidor se logró
demostrar**: primer intento con el cancel disparado sólo 0.1s después de
la LK falló (todavía muy temprano — la propia LK tardó ~1.3s reales en
conectar, per §8.22 el intérprete corre mucho más lento que tiempo real).
Con el cancel disparado a **~0.9s** después de la LK: `Ash → 184`
(Messidor), `Oswald → 308` (reacción de golpe) — **el cancel conecta**.
No se pudo verificar el detalle específico de "2 hits" que menciona el
FAQ (`overhead se pierde al cancelar, debería dar combo de 2 golpes`):
con `refill_all()` corriendo en cada lectura, la vida de Oswald se
resetea al máximo en cada poll, así que cualquier caída de vida por el
golpe queda enmascarada — haría falta desactivar el refill de vida
temporalmente (dejando sólo timer/meter) para poder leer el daño real y
contar hits.

**Pendiente para la próxima**: repetir con vida real (sin refill) para
contar hits y confirmar el "2-hit combo"; reintentar Sans-Culottes
sin-carga con el mismo fix de latencia (`pad_seq.py`), ya que los
intentos de §8.22 pueden haber sufrido el mismo problema de timing que
el cancel — no se investigó si específicamente estaban afectados por el
bug de `GdbClient()` sin `cont()` (los scripts de Sans-Culottes sí
llamaban `read_action()` — que internamente hace `interrupt()`/`cont()`
— antes de cada input, así que probablemente no tenían el mismo bug, pero
vale la pena descartarlo con `pad_seq.py` de todas formas).

### 8.24 Ventose HP, Thermidor HP, Tag Out (AC/BD) y Saving Shift confirmados; Quick Shift sin resolver

Pedido del usuario: completar Ventose HP y Thermidor HP, después Tag,
después Quick Shift/Saving Shift, en ese orden.

**Ventose HP → actionID=189** — exacto lo que predecía el patrón de
bloque contiguo (§8.17: 188 LP, 189 HP). Carga de 3.0s, misma técnica que
LP.

**Thermidor HP → actionID=193** — **el mismo valor que Thermidor LP**.
A diferencia de los especiales (Ventose/Nivose sí distinguen LP/HP o
LK/HK con actionID distintos), el super **no distingue el botón de golpe
usado** — coherente con que el FAQ liste el input simplemente como
`qcf,qcf+P` (cualquier P sirve) sin variantes de fuerza documentadas
aparte.

**Tag Out (AC = LP+HP, o BD = LK+HK, en el suelo) — confirmado, ambos
pares de botones dan la misma secuencia**: **66 → 67 → 87**. Verificado
con un scan de `playerTablePtr`: el personaje que se tagea queda en
banca (`facing=0x3E`) y otro slot pasa a activo (`facing=0x2`). **Esta es
la secuencia que en §8.21/8.22 se había confirmado por error como
"Sans-Culottes"** (con el intento simultáneo de 4 botones) — corregido
arriba con una nota. La Sans-Culottes real (A→B→C→D en secuencia) sigue
siendo 88→195.

**Quick Shift (AC/BD mientras se ataca) — NO se logró demostrar**, 3
intentos con `pad_seq.py` y variantes de timing (AC disparado a 0.3s,
0.12s, y con un par de botones sin colisión de re-press usando LP como
ataque + BD como shift): todos los intentos sólo mostraron el normal
ejecutándose solo, volviendo a idle sin ninguna transición a 66/67 (o a
cualquier otro valor). Sin resolver esta sesión — candidatos: la ventana
puede requerir el shift simultáneo con el propio botón de ataque (no
como segundo input separado), o puede depender de un recurso extra
("1 skill bar") que el refill actual no está llenando en el offset
correcto.

**Saving Shift (AC/BD al ser golpeado) — confirmado, con una secuencia
DISTINTA de Tag Out**: se controló a Oswald por P2 para pegarle a Ash con
Standing HP (confirmado el impacto: `Ash 0→305`, hitstun), y apenas se
detectó el hitstun se disparó `AC` en P1. Resultado: **`305`
(hitstun) → `74` → `71` → `87`** — llega al mismo estado final de banca
(`87`) que Tag Out, pero por una secuencia de actionID intermedios
totalmente distinta (`74`/`71`, no `66`/`67`), confirmando que el juego
sí trata la Saving Shift como una animación de entrada/salida diferente
a un tag normal (más urgente/evasiva, coherente con la descripción del
FAQ de que sirve para escapar de un combo).

**Tabla de estados de tag/shift, acumulada**:

| Mecánica | Input | Secuencia actionID |
|---|---|---|
| Tag Out (normal) | AC o BD, en el suelo | 66 → 67 → 87 |
| Saving Shift | AC o BD, al ser golpeado | 305 (hitstun) → 74 → 71 → 87 |
| Quick Shift | AC o BD, atacando | Sin confirmar |

**Herramienta usada, reusable**: `PadSeq` (de `pad_seq.py`, §8.23) para
controlar **dos jugadores en simultáneo** (`p1`/`p2`, cada uno su propia
conexión de socket) desde un mismo script — necesario para el test de
Saving Shift, que requiere que el oponente golpee de verdad.

### 8.25 Cierre de la sesión 2026-08-22 — resumen completo y cómo retomar

Sesión larga (§8.12-8.24), arrancada respondiendo "¿qué falta para
mejorar el visor?" y terminada mapeando el movelist completo de Ash a
punta de input real. Resumen de todo lo cerrado hoy:

**Runtime / infraestructura**:
1. **Bug crítico corregido** en `gdb_poll_offsets.py`: `animFrameIndex`
   se leía como 1 byte en vez de u16, truncando cualquier frame_id > 255.
   Con el fix, **Objetivo A queda 100% cerrado** (antes 73%, todos los
   mismatches eran ese bug, no un problema del modelo del UNI).
2. **Objetivo B, caracterizado**: `+0x29C` es un contador de "frames
   desde que empezó la acción actual" (no un timer por-sprite-frame).
3. **Posición Y absoluta encontrada**: `+0x002` (junto a X en `+0x000`,
   mismo cluster de mirrors). `+0x01E` es la velocidad vertical.
4. **`playerTablePtr @ 0x8C217FD0` verificado en vivo** — dirección fija,
   reemplaza el método de byte-matching de secciones (que falló esta
   sesión, Sec10/19 ya no están crudas en RAM).
5. **Foco de ventana sin alt-tab a ciegas** (`focus_flycast.py` +
   `reporter_service.py`, scripting de KWin por D-Bus).
6. **Recursos infinitos** (`refill.py`): vida/timer/super/tag al máximo,
   direcciones reusadas de `kofxi_training_lua/kofxi.cht`.
7. **Input de baja latencia** (`pad_seq.py`): una sola conexión de socket
   para secuencias de comandos, en vez de un proceso `pad.py` nuevo por
   comando — necesario para timings de cancel ajustados.
8. **Bug encontrado y corregido**: `GdbClient()` pausa el emulador
   automáticamente al conectar; varios scripts mandaban inputs sin
   `cont()` primero, con el juego congelado sin darse cuenta.

**Movelist de Ash — actionID confirmados hoy** (tabla completa,
reemplaza las tablas parciales de §8.16/8.17):

| Movida | Input | actionID |
|---|---|---|
| Idle | — | 0 |
| Walk fwd / Walk back | F / B | 1 / 2 |
| Crouch | D | 5 |
| Standing LP/LK/HP/HK (far) | botón | 89/92/95/98 |
| Standing close LK | botón, cerca | 91 |
| Crouching LP/LK/HP/HK | D+botón | 90/93/96/99 |
| Standing E (Blow-Off) | RB/`BTN_TR` | 160 |
| Messidor (overhead) | F+LP | 184 |
| Floreal | B+LK | 186 |
| Prairial | B+HK | 187 |
| Ventose LP / HP | carga B→F+P | 188 / 189 |
| Nivose LK / HK | carga D→U+K (simultáneo) | 190 / 191 |
| Vendemiaire (command grab) | hcf+HP, cerca | 192 (whiff) → 201 (conecta) |
| Thermidor (P cualquiera) | QCFx2+P | 193 |
| Pluviose | QCFx2+K | 194 (ambiguo, sin confirmar limpio) |
| Sans-Culottes | A→B→C→D en secuencia | 88 → 195 |
| Brumaire (throw básico) HP/HK | b/f+HP o HK, cerca | 176 / 177 |
| Jump (hop) | tap U | 8 → 14 → 23 |
| Normal jump | hold U | 11 → 23 |
| Fast hop | tap DR,DL,UR | 9 → 18 → 24 |
| High Jump | tap DL,DR, hold U | 20 → 23 |
| Normal jump LP/LK/HP/HK | botón en el aire | 100/103/106/109 |
| High Jump LP/LK/HP/HK | botón en el aire | 136/139/142/145 |
| Tag Out | AC o BD, en el suelo | 66 → 67 → 87 |
| Saving Shift | AC o BD, al ser golpeado | 74 → 71 → 87 |

**Correcciones a hallazgos viejos**:
- `formato_UNI_animaciones.md` §4: `act 1`/`act 2` de Sección 19 estaban
  invertidos (era walk fwd/back al revés).
- Floreal/Prairial (nombres) estaban cambiados en el FAQ original de
  Ash — corregido con el segundo FAQ (`faq_kofxi_ps2.txt`).
- actionID 90/95 (§8.9.1, sesión anterior) NO son hitstun compartido
  como se pensaba — son Crouching LP / Standing HP, normales comunes.
- La secuencia 66→67→87 que se había atribuido a "Sans-Culottes" era en
  realidad Tag Out (el error vino de presionar los 4 botones juntos en
  vez de A→B→C→D en secuencia).

**Sin resolver / pendiente concreto para la próxima sesión**:
1. **Quick Shift** (AC/BD mientras se ataca) — 3 intentos, ninguno
   disparó la transición.
2. **Pluviose** — actionID ambiguo (194, mismo valor que la cola de
   Thermidor), sin aislar limpio.
3. **Germinal** (QCFx2+E durante Sans-Culottes) — no intentado.
4. **Sans-Culottes "sin carga"** (Ventose/Nivose sin cargar mientras el
   buff está activo) — 2 intentos con la activación correcta, ninguno
   disparó la especial. Reintentar con `pad_seq.py` (no se usó todavía
   para este caso específico) y probando como cancel desde un
   command-normal en curso, no como input suelto.
5. **Cancel "2-hit"**: el cancel Standing close LK→Messidor se demostró
   (§8.23) pero no se pudo contar los hits porque `refill_all()`
   enmascara el daño — repetir sin refill de vida para confirmar.
6. **Candidato de flag de cancel** en `+0x4b2` — un solo diff no
   controlado por frame exacto, necesita repetirse alineado al mismo
   `animFrameIndex`.
7. Vendemiaire vs. Brumaire: confirmar si comparten mecánica de
   "no puede combarse desde un hit" (ya demostrado para
   Messidor→Vendemiaire, §8.18) — no probado para Brumaire.
8. Jumping E (los 4 tipos de salto) y jumping normals de Hop/Fast Hop
   con botón — sólo se hicieron Normal jump y High Jump.
9. `Ventose`/`Thermidor` con botón fuerte HK/LK respectivamente ya
   completos; falta 194→Pluviose limpio (ver punto 2) para cerrar el
   bloque 184-195 del todo.

**Estado dejado corriendo** (todo sigue vivo, se puede seguir sin
relanzar nada): `flycast-gdb` con el savestate slot 2 cargado (Ash quedó
tageado a la banca por el último test de Saving Shift — recargar el
savestate antes de seguir si se necesita a Ash activo), `virtual_pad_daemon.py`
P1/P2, `reporter_service.py` (para `focus_flycast.py`). Direcciones
siguen siendo las de siempre: `Ash player_base=0x8C196D3C`,
`Oswald=0x8C19978C`, `playerTablePtr=0x8C217FD0` (preferir este último
para relocalizar si se recarga un savestate distinto).

**Para relanzar todo desde cero**, mismo checklist de §8.11 más
`reporter_service.py`:
```bash
cd /home/tortita/flycast-debugger
python3 virtual_pad_daemon.py P1 &
python3 virtual_pad_daemon.py P2 &
python3 reporter_service.py &   # nuevo esta sesión, para focus_flycast.py
setsid nohup env DISPLAY=:0 WAYLAND_DISPLAY=wayland-0 XDG_RUNTIME_DIR=/run/user/1000 \
  ./flycast-gdb -config config:Debug.GDBEnabled=yes,config:Debug.GDBWaitForConnection=no,config:Dreamcast.AutoLoadState=yes,config:Dreamcast.SavestateSlot=2 \
  "/home/tortita/Documents/Flycast CDI/kofxi.zip" &
python3 refill.py   # vida/timer/super al maximo, correr de nuevo cada vez que se recargue el savestate
```
**Recordatorio importante**: el timer corre en tiempo real siempre;
recargar el savestate (`pkill -f flycast-gdb` + el comando de arriba) si
pasó más de 1-2 minutos reales desde la última carga, **antes** de
empezar a probar cosas — no al final, como pasó una vez esta sesión.

## 9. Investigación: ¿se puede simular el desplazamiento en el visor sin runtime?

Pedido del usuario (2026-08-22, sesión aparte de la de depuración en
vivo): dado que el visor hoy ancla cada sprite en un punto fijo (sin
mover al personaje por el escenario durante una animación), investigar
si los datos de velocidad de Sección 10 (`formato_UNI_animaciones.md`
§2.3) alcanzan para simular el desplazamiento real de **normales de pie/
agachados** y **jumping normals**, para Ash y Oswald, sin necesitar el
emulador corriendo.

### 9.1 Normales de pie/agachados: NO se mueven — confirmado, nada que simular

Barrido completo (`animID → ¿tiene bloque de velocidad 0x0020?`) para
los 8 normales básicos de Ash (Standing/Crouching LP/LK/HP/HK,
actionID 89/92/95/98/90/93/96/99): **ninguno tiene datos de
velocidad**. Los normales son estáticos — el personaje no se desplaza al
pegar un golpe suelto. **El visor actual (sprite anclado, sin
desplazamiento) ya es correcto para esta categoría; no hace falta ningún
cambio.**

### 9.2 Jumping normals: el ataque tampoco tiene velocidad — pero el salto en sí tampoco la tiene en el archivo

Mismo barrido para los 8 `NormalJump`/`HighJump` LP/LK/HP/HK
(§8.20/8.21): **tampoco tienen velocidad**. Esperable — el ataque en el
aire es una animación superpuesta al salto, no gobierna el movimiento.

Pero al revisar los **estados de salto puros** (sin ataque: Hop
startup/aire/aterrizaje, Normal jump, Fast hop, High Jump —
actionID 8/14/23/11/9/18/24/20, §8.20): **tampoco ninguno tiene datos de
velocidad en Sección 10**. Esto es un hallazgo real, no un hueco de
cobertura: **la física del salto (arco X/Y, velocidad horizontal,
gravedad) no vive en el `.UNI` en absoluto** — es una constante del
motor/ejecutable (probablemente compartida entre todo el roster, ya que
tanto Ash como Oswald muestran la misma ausencia de datos), no
información por-personaje. Coherente con que sea un diseño típico de
motor de lucha: casi todos los personajes de un juego comparten la misma
física de salto, sólo varían normales/especiales.

**Conclusión honesta**: el desplazamiento durante un salto **no se puede
derivar del archivo `.UNI`** — hace falta medirlo empíricamente en
runtime (como ya se hizo una vez para un salto vertical en §8.15: piso
en `672`, pico en `491`, vuelve exacto) y **cachear esas constantes en el
código del visor** (no en el modelo de datos del `.UNI`), una vez por
tipo de salto — probablemente sirve para todo el roster sin repetir por
personaje, dado que no es data-driven.

### 9.3 Convención de signo de velocidad — resuelta de paso

Al hacer el barrido se notó que `formato_UNI_animaciones.md` tenía el
ejemplo de velocidad de Oswald con las etiquetas invertidas (mismo tipo
de error que el de Sección 19, §8.14) — **positivo = adelante (según
facing), negativo = atrás**, confirmado en Ash (`+789`/`−789`) y Oswald
(`+708`/`−708`) en sus respectivos `animID=1`(walk fwd)/`animID=2`(walk
back). Corregido en `formato_UNI_animaciones.md` §2.3/§9.

### 9.4 Lo que SÍ tiene velocidad — mapa completo para Ash

Del mismo barrido (`Movida → ¿velocidad?`):

| Con velocidad (desplaza al personaje) | Sin velocidad (estático) |
|---|---|
| Walk fwd/back (1789/2-789) | Idle, Crouch |
| Standing E (116, velocidad chica ±8-16) | Los 8 normales de pie/agachados |
| Floreal (131, +262), Prairial (133, +262) | Messidor (overhead, sin desplazamiento propio) |
| Ventose LP/HP (proyectil — probablemente la velocidad es del proyectil, no de Ash) | Los 8 jumping normals (ataque) |
| Nivose LK/HK (+771/+1280 aprox, el kick antiaéreo empuja) | Los 8 estados de salto puros (física en el motor, no en el archivo) |
| Brumaire (128, throw básico) | |

Esto **sí es simulable desde el archivo solo**, para las movidas de la
columna izquierda — con la salvedad de que Ventose necesita separar la
velocidad de Ash de la del proyectil que lanza (no investigado todavía
cuál es cuál dentro de los múltiples registros de velocidad de esa
animación), y que el valor exacto en píxeles/frame requiere aplicar
algún factor de escala todavía no cruzado contra una medición en runtime
(ver `+0x018`, el contador de distancia-restante de Floreal en §8.10.1 —
nunca se sumó `velocidad×duración` del archivo y se comparó contra el
rango real de ese contador, `~284,646→35,673`, para confirmar la escala).

### 9.5 Próximo paso concreto recomendado

1. **Validar la escala**: capturar Floreal en vivo con el poller de
   posición X, sumar `velocidad_archivo × duration` a lo largo de la
   animación, y comparar el desplazamiento total contra el delta real de
   `+0x000` observado. Si calzan (con un factor de escala fijo), el
   modelo de "integrar velocidad del archivo" queda validado para
   command-normals con desplazamiento simple.
2. **Medir la física de salto una sola vez por tipo** (Hop, Normal jump,
   Fast hop, High Jump — 4 mediciones, no 4×personajes): capturar
   `+0x000`/`+0x002` cuadro a cuadro durante cada tipo, ajustar una curva
   (velocidad horizontal constante + velocidad vertical con gravedad
   constante, ya visto en `+0x01E`) y cachear esos 4 sets de constantes
   en el código del visor.
3. **Separar Ash de su proyectil en Ventose** antes de aplicar la
   velocidad de esa animación al propio Ash — si no, el personaje se
   desplazaría de más en el visor.

### 9.6 Física de salto medida en vivo — Ash y Oswald dan prácticamente lo mismo (con la duda del usuario sobre Malin/Benimaru sin resolver)

Pedido del usuario: medir los 4 tipos de salto en vivo, con la duda
explícita de si todos los personajes comparten la misma física (mencionó
que Malin y Benimaru "flotan más" en su experiencia jugando).

**Método**: captura de `+0x000`/`+0x002`/`+0xEC` a ~12 Hz reales durante
cada uno de los 4 tipos de salto (§8.20), para Ash (P1) y Oswald (P2) por
separado, usando `pad_seq.py` para el input y sin tocar `refill_all()`
durante la ventana de captura (ver el bug de abajo). Script:
`scripts/capture_jump_physics.py <base_hex> <P1|P2> <tsv> <etiqueta>`.

**Bug encontrado y evitado**: llamar `refill_all()` (con su propio
`interrupt()`/`cont()`) justo antes de disparar el input del salto dejó
el personaje "congelado" en un mismo frame durante toda la ventana de
lectura siguiente (Y constante, ni sube ni baja) — no investigado a
fondo por qué, pero el fix simple es no tocar `refill_all()` para nada
durante una captura de salto (dura pocos segundos reales, no hace falta
para no perder vida/timer en una ventana tan corta).

**Resultado — altura de cada tipo, Ash vs. Oswald**:

| Tipo de salto | Ash (altura, unidades de posición) | Oswald | Diferencia |
|---|---|---|---|
| Hop | 84 | 90 | ~7% |
| Normal jump | 160 | 157 | ~2% |
| Fast hop | 83 | 90 | ~8% |
| High Jump | 181 | 176 | ~3% |

**Con el margen de error de esta medición** (muestreo real a ~0.08s de
separación, que con el intérprete corriendo más lento que tiempo real
puede saltarse el pico exacto por uno o dos frames de juego — no hay
forma de garantizar que se capturó el máximo real, sólo el máximo
*observado*), **Ash y Oswald dan alturas prácticamente iguales por tipo
de salto** — apoya la hipótesis de §9.2 de que la física de salto es una
constante compartida por el motor, no data-driven ni per-character, al
menos para este par. **Bonus**: Hop (84) y Fast Hop (83) dan casi la
misma altura, confirmando textualmente lo que dice el FAQ de sistema
("Fast Hop... has the same height as hop").

**Lo que esto NO responde**: la duda del usuario sobre Malin/Benimaru
sigue abierta. Sólo hay 3 archivos `.UNI` de personaje en
`rom_samples/personajes/` (Ash, Oswald, y un tercero sin identificar
todavía — `0008_0002.UNI`) y **ningún savestate cargado con Malin o
Benimaru** para probarlos en vivo. Si el usuario tiene razón y esos
personajes flotan más, hay dos explicaciones posibles no distinguibles
todavía: (a) tienen una física de salto genuinamente distinta
(contradice la hipótesis de "constante compartida" — habría que buscar
dónde vive esa variación, probablemente un multiplicador por-personaje
en el ejecutable, no en el `.UNI`), o (b) tienen la misma física de
movimiento pero una **animación de salto con más frames/duración**, lo
que da la sensación de "flotar" sin que la altura o velocidad real
cambien — mecanismos completamente distintos, y esta medición no alcanza
para distinguir cuál es. **Pendiente**: conseguir un savestate con
Malin o Benimaru cargados y repetir esta misma captura para saldar la
duda con datos reales en vez de intuición (aunque la intuición del
usuario como jugador es un buen prior).

### 9.7 Malin y Benimaru medidos — la intuición del usuario se confirma, y refuta la hipótesis de "constante compartida" de §9.6

Pendiente de §9.6 cerrado esta sesión. El usuario armó a mano un savestate
nuevo (P1=Malin, P2=Benimaru, en pelea) en un Flycast sin GDB — mismo
método que las 3 slots originales (§8.4) — y lo guardó como
`kofxi_3.state` (`Dreamcast.SavestateSlot=3`). Confirmado visualmente
(`focus_flycast.py` + `spectacle -a`) antes de medir nada: P1 = chica de
pelo rubio/naranja, top rojo, shorts blancos (Malin); P2 = luchador rubio
sin camisa, guantes sin dedos (Benimaru).

**Direcciones**: `find_active_players.py` (vía `playerTablePtr @
0x8C217FD0`) devolvió **exactamente las mismas direcciones que ya se
conocían para Ash/Oswald en el savestate #3 anterior** — `0x8C196D3C`
(slot 0 de la tabla, Malin en este caso, posX=608, el lado izquierdo) y
`0x8C19978C` (Benimaru, posX=928, lado derecho). Dato nuevo: la dirección
parece ser **por slot de jugador (P1/bench-slot-0 vs P2/bench-slot-3),
no por personaje ni por contenido del `.state`** — al menos para estos
dos saves creados en la misma sesión de boot. Sigue siendo prudente
re-derivar con `find_active_players.py` en vez de asumir esto como regla
general (la cautela original de §8.12 sobre direcciones "por savestate"
se mantiene como default).

**Método**: idéntico a §9.6, mismo script sin modificar
(`scripts/capture_jump_physics.py <base_hex> <P1|P2> <tsv> <label>`), sin
tocar `refill_all()` durante la ventana de captura. Corrido una vez para
Malin (`P1`, `0x8C196D3C`) y una vez para Benimaru (`P2`, `0x8C19978C`),
80 muestras × 4 tipos de salto cada uno. Los actionID observados por tipo
de salto coinciden exactamente con los ya documentados para Ash en §8.20
(Hop=8/14/23, Normal jump=11, Fast hop=9/18/24, High jump=20) — el mapeo
actionID→tipo-de-salto sí es compartido entre personajes, aunque la
altura no lo sea (ver abajo).

**Resultado — altura por tipo de salto, los 4 personajes medidos hasta ahora**
(baseline en el suelo confirmado igual para las 4 capturas: Y=672):

| Tipo de salto | Ash | Oswald | Malin | Benimaru |
|---|---|---|---|---|
| Hop | 84 | 90 | 87 | **107** |
| Normal jump | 160 | 157 | **189** | **231** |
| Fast hop | 83 | 90 | 86 | **105** |
| High Jump | 181 | 176 | **189** | **230** |

**Conclusión — refuta parcialmente la hipótesis de §9.6**: la intuición
del usuario ("Malin y Benimaru flotan más") **se confirma con datos**, y
de forma más marcada para Benimaru. Benimaru salta entre ~26% (Hop) y
~47% (Normal jump) más alto que Ash/Oswald; Malin queda en un punto
intermedio (Hop casi igual, Normal/High jump ~18-20% más alto). La
física de salto **no es una constante única del motor** — es, como
mínimo, dependiente del personaje (o de un grupo/arquetipo de
personajes), contra lo que sugería la coincidencia Ash≈Oswald de §9.6.

**Hallazgo secundario, no buscado**: para Malin y Benimaru, **High Jump
alcanza prácticamente la misma altura que Normal Jump** (189≈189,
230≈231 — diferencia de 1 unidad, dentro del margen de muestreo), a
diferencia de Ash/Oswald donde High Jump es consistentemente ~12-13% más
alto que Normal Jump. Verificado que no es un bug de captura: los
actionID de cada tramo difieren (11 vs 20, confirmando que sí se
disparó una animación de High Jump real, no un Normal Jump repetido) y
las curvas Y-vs-tiempo tienen formas parabólicas limpias y coherentes
para ambos tipos (revisadas fila por fila, no solo el mínimo agregado).
Con solo estos dos personajes no se puede saber si "High Jump ≈ Normal
Jump" es otra característica compartida por el grupo Malin/Benimaru o
una coincidencia de estos dos — falta un tercer personaje "que flota
poco" (ej. Duo Lon o alguien de constitución similar a Ash) para
distinguir.

**Nota de reproducibilidad**: `kofxi_3.state` no fue creado por script
(el usuario lo armó a mano en un Flycast sin GDB, mismo método que
`kofxi.state`/`kofxi_1.state`/`kofxi_2.state`, §8.4) — no se intentó
automatizar la navegación de character-select por script en esta sesión.
Un intento inicial de navegar el character-select a ciegas (moviendo el
cursor con `pad.py`/HAT y confirmando por screenshot) se abandonó cuando
quedó claro que el estado guardado en slot 0 tenía el select-timer
congelado en 0 y avanzó solo a un combate no controlado en tiempo real
mientras se iteraba con screenshots — no vale la pena perseguir esto de
nuevo sin entender primero el confirm-button real y el comportamiento
exacto del timer; más rápido pedirle al usuario que arme el savestate a
mano cuando haga falta un personaje nuevo (como ya se hizo acá).

**Gotcha repetido de proceso**: un `spectacle -a` sin `focus_flycast.py`
inmediatamente antes (dentro del mismo intento de navegación a ciegas de
arriba) volvió a aterrizar en una ventana de GIMP del usuario — mismo
tipo de incidente que §8.13, ninguna información personal visible en el
recorte que se llegó a leer (solo la barra de herramientas). Refuerza la
regla: `focus_flycast.py` inmediatamente antes de **cada** `spectacle`,
no solo una vez al principio de una sesión de screenshots.

### 9.8 ¿Vive en el `.UNI` la diferencia de altura de salto? — No en Sec10; candidato sin explorar en Sec12/1/3/17

Pregunta directa del usuario tras §9.7: dado que ahora se sabe que la
física de salto **sí** varía por personaje, ¿hay algún campo del `.UNI`
que la codifique, y qué partes del formato siguen sin decodificar? Se
usaron los `.UNI` reales de los 5 personajes ya medidos — antes no
disponibles en `rom_samples/personajes/` (solo Ash/Oswald/tercero sin
identificar), pero sí están completos en `fs_extracted/` (46 archivos,
todo el roster jugable): Ash=`0004_0000`, Oswald=`0006_0001`,
Shen Woo=`0008_0002` (confirma la identidad del "tercero sin
identificar" de §9.6), Benimaru=`0014_0005`, Malin=`0052_0018`
(convención de nombre: `NNNN_XXXX.UNI` con `NNNN = 4 + 2×charID` decimal,
`XXXX` = charID hex de `lua/game/pcsx2/kof_xi/roster.lua`).

**Prueba directa (nunca hecha antes con datos reales de Malin/Benimaru,
§9.2 solo había mirado Ash/Oswald)**: se resolvió la cadena completa
Sec5→Sec4→Sec10 (`parse_sec5_dispatch`/`parse_sec4_animids` de
`src/uni_editor.py` + `parse_animation_table` de `src/pal_uni_parser.py`)
para los 8 actionID de salto puro (8/9/11/14/18/20/23/24, §8.20/9.2) en
los 5 personajes. **Resultado: ningún registro de esas animaciones tiene
el bit de velocidad `xflags & 0x0020` prendido, en ninguno de los 5
personajes** — los únicos `xflags` vistos son `0x11`/`0x21` (sin payload:
`extra` vacío pese al bit prendido, confirma que esos bits no son un
bloque de datos) y `0x8000` (bloque de 4 bytes `05 05 00 40`, idéntico
entre personajes salvo un caso: el frame de aterrizaje de Malin trae
`06 05 00 00` en vez de `...0040` — un byte distinto, probablemente
irrelevante a la altura ya que es el frame de *aterrizaje*, no de
ascenso). **Conclusión reforzada, ahora con evidencia directa en los
personajes que sí difieren**: la altura de salto no está en el campo de
velocidad conocido de Sec10 para ningún personaje — sigue siendo
consistente con que sea una constante fuera del `.UNI` (ejecutable
SH-4/Atomiswave, nunca inspeccionado estáticamente en este proyecto —
solo se leyó en caliente vía RAM), pero indexada **por personaje**, no
compartida por todo el roster como sugería §9.2.

**Candidato sin explorar, encontrado de paso**: comparando el tamaño de
todas las secciones entre Ash y Benimaru, la mayoría escala con la
cantidad de contenido (Sec10/11/13/15/22, animaciones/sprites) pero
**Sec2 (256 B) y Sec12 (32 B) tienen tamaño fijo idéntico en los 5
personajes** — la forma típica de una tabla de stats fija por personaje,
nunca investigada como tal en este proyecto (el modelo decodificado hoy
es 100% animación/despacho: Sec4/5/10/18/19 + Sec11 sprites). Dentro de
Sec12, el u16 en `+4` varía por personaje y no es ruido (Sec12 es
mayormente constante — bytes en offsets 0,2,6,8,10 idénticos en los 5):
`Ash=40421, Oswald=33316, ShenWoo=31067, Benimaru=25303, Malin=21557`.
**No correlaciona limpiamente con la altura de salto medida** (Malin
tiene el valor más bajo de los 5 pero salta *menos* que Benimaru) — así
que probablemente no es "velocidad de salto" directamente, pero es la
primera señal concreta de un valor numérico por-personaje fuera de Sec10,
y vale la pena investigarlo para otra cosa (¿velocidad de caminata, peso,
dash?) antes de descartarlo. Sec2 no se llegó a analizar en detalle (256
bytes, patrón más irregular — varios campos con pinta de offsets/punteros
más que de escalares, no se profundizó).

**Partes del formato genuinamente desconocidas ahora mismo** (de
`formato_UNI_animaciones.md` §9 + lo encontrado acá):

- **Secciones 1, 3, 17**: 100% sin decodificar, indexadas por `frame_id`
  global según hipótesis de §5 — nunca miradas ni siquiera para buscar
  candidatos de stats/física.
- **Registros compactos de 8 bytes** dentro de Sec10 (§2.3): quedan sin
  parsear en `extra`.
- Semántica fina de varios campos del registro de 20 bytes de Sec10:
  `state` (+2, valores 0/1/2), `unknown14` (+14), byte alto de `flags2`,
  `flags3` completo, y ahora también los bits `0x01`/`0x10` de `xflags`
  (vistos como `0x11`/`0x21` en este barrido — confirmado que no cargan
  payload, pero no está documentado qué marcan).
- Bloques extra `0x77`, `0x13xx` (§2.3) — presentes en otras animaciones
  (proyectiles/spawns en supers), sin decodificar.
- Opcodes de Sec4 `1A A0`/`1C A0`/`2C A0` (condicionales/multi-fase) y
  byte `+3` (slot) de los registros de Sec5.
- Sec18 sub-tablas 1-5 y la semántica fina de los cues de la sub-tabla 6.
- **Sec2 completa** (256 B, tamaño fijo) — mirada solo por encima acá,
  ni un intento serio de decodificarla.

**Recomendación honesta**: si se quiere seguir esta pista específica (de
dónde sale la altura de salto) al nivel de datos en vez de solo cachear
las constantes medidas en el visor (§Plan Bloque 1 ítem 5), el siguiente
paso lógico es Sec2/Sec12 con más personajes (¿el valor de Sec12+4
agrupa a Malin/Benimaru como un cluster distinto de Ash/Oswald/Shen si
se mide un 6to-7mo personaje?) — o, más ambicioso y nunca intentado en
este proyecto, análisis estático del binario SH-4/Atomiswave en vez de
solo lectura de RAM en caliente.

### 9.9 Localizar Sec1-18 en RAM en vivo (sin direcciones fijas) — el modelo de `uni_ram_analysis.md` sigue siendo correcto, pero las direcciones no

> Lógica reusable en `scripts/locate_uni_sections_live.py`
> (`locate_sections(client, uni_path, player_base)` y
> `find_descriptor_table_entry(...)`).

Pedido directo del usuario: correr `scripts/scan_player_ptrs.py` buscando
punteros del player struct a Sec1/3/17. El script tal cual **no se pudo
correr** — depende de `memorysnapshots/sessions/framecap_20260408_201428/`
(`frame_base.bin`/`deltas.bin`), que no existe en este checkout. En vez de
reconstruir ese framecap, se hizo el equivalente en vivo contra el
savestate `kofxi_3.state` (Malin/Benimaru) ya corriendo.

**Paso 1 — localizar Sec1-18 en RAM sin asumir direcciones fijas.**
`docs/architecture/runtime/uni-ram.md` §1 (mapa de secciones) da direcciones
concretas para Ash/Oswald/Shen Woo, pero son de una captura vieja — un
`find` de los bytes exactos de Sec1/Sec2 de Malin en los 16 MB de RAM dio
**cero resultados** con el proceso `flycast-gdb` corriendo desde hace
rato. Antes de concluir que el modelo "carga verbatim" está roto (como ya
se sabía para Sec10/Sec19, `§8.8`), se probó recargar el savestate primero
— **el timer de la pelea guardada corre en tiempo real siempre y ya había
expirado**, dejando `+0x200` en `0x0` (puntero nulo) y el struct en un
estado no-de-pelea. Con el savestate recién recargado (mismo comando del
🔖, `refill.py` corrido de nuevo) `+0x200` volvió a ser un puntero válido.

Con eso, se **derivó** la dirección de Sec1 en vez de buscarla, reusando
la fórmula ya confirmada de `animDataPtr` (§Sec19 en
`formato_UNI_animaciones.md`): `+0x200 = sec19_base_live + 0x10 +
tabla19[actionID]`. Despejando `sec19_base_live`, y restándole la suma de
tamaños (tomados del propio `.UNI` del personaje) de las secciones
1..18 en orden, más una corrección de **+0x10** encontrada empíricamente
(cada sección real empieza 16 bytes después de lo que da la resta cruda
— probablemente un header de 16 bytes entre secciones que el parser de
`pal_uni_parser.py` no cuenta igual para todas), se llega a `Sec1_live`.
Desde ahí, sumando los tamaños de archivo en orden, se ubican Sec2..Sec18
sin necesidad de ninguna dirección hardcodeada. **Verificado byte a byte
(primeros 32 B de cada sección) — 100% match para las 16-18 secciones de
Malin y Benimaru**, incluyendo Sec1/2/3/12/17. Confirma que, salvo
Sec10/Sec19 (que sí se reescriben a punteros absolutos al cargar, ya
documentado), **el resto de las secciones sí siguen viviendo verbatim y
contiguas en RAM** — el problema nunca fue el modelo, fue asumir que la
dirección absoluta es estable entre boots (no lo es; ni siquiera entre
dos arranques del mismo `.state`, aparentemente).

**Paso 2 — el scan de punteros en sí, ya con las direcciones correctas.**
Con `Sec1..Sec18_live` ya ubicadas para Malin y Benimaru, se leyó el
player struct completo (`+0x000` a `+0xE04`, mismo span que usaba el
script viejo) en 5 estados distintos por personaje (idle, walk fwd, jump,
crouch, vuelta a neutral) y se buscó cualquier valor de 4 bytes (con byte
alto `0x8C`) que cayera dentro de esos rangos. **Resultado: cero
punteros nuevos.** Los únicos campos que apuntan a Sec1-18 en cualquiera
de los 5 estados siguen siendo los ya conocidos `+0x3F8`/`+0x3FC` → Sec4
(script de acción). Ningún campo del struct apunta nunca a Sec1, Sec2,
Sec3, Sec12 ni Sec17, en ninguno de los dos personajes ni en ninguno de
los 5 estados probados.

**Interpretación**: si el motor lee estas secciones en algún momento, no
lo hace guardando un puntero persistente en el struct por-jugador — la
búsqueda cubrió todo el struct, no sólo los campos ya mapeados. Esto es
coherente con la otra pieza encontrada de paso (ver abajo): existe una
**tabla global de descriptores por personaje** (no por instancia de
jugador) que sí tiene punteros a las 18 secciones — el motor
probablemente resuelve Sec1/2/3/12/17 por ahí, por charID, en vez de
cachear el puntero en cada jugador activo.

**Bonus — la "Character Descriptor Table" de `uni_ram_analysis.md` §10
existe y su layout es 100% correcto, sólo la dirección cambió.** Se buscó
en toda la RAM (16 MB) el valor exacto de `Sec1_live` de Malin como
patrón de 4 bytes — **un solo hit**, en `0x8C35B328`. Restando 0x20 (el
offset documentado del campo "Sec1" en la tabla vieja) da el inicio de la
entrada: `0x8C35B308` (vs. `~0x8C35B270` de la sesión de abril — drift de
boot, no error de método). Volcados los 0x98 bytes completos de esa
entrada y comparados campo por campo contra el layout documentado en
`uni_ram_analysis.md` §10: **coincide el 100%** — los 18 punteros de
sección (incluidos Sec1/2/3/12/17), y las 4 "constantes" (`0xABE0`,
`0x500`, `8`, `8`) también matchean exacto. Sec8/Sec9 en `0x0` para
Malin: coincide con que su `.UNI` no tiene esas secciones (confirmado por
`UNIFile.parse`, que tampoco las lista para ella).

**Lección para la próxima vez que haga falta ubicar algo "fijo" de este
proyecto**: ninguna dirección absoluta documentada en `uni_ram_analysis.md`
(ni la tabla de descriptores, ni las secciones UNI) es estable entre
boots — sólo el **layout relativo** (offsets dentro de una entrada/
sección) lo es. El método que funciona es siempre el mismo: anclar con
algo ya confirmado en vivo (`playerTablePtr`, o en este caso `+0x200` vía
la fórmula de Sec19) y derivar todo lo demás desde ahí, nunca copiar un
literal hex de una sesión vieja sin re-verificarlo.

**No se avanzó** en la pregunta original de fondo (¿de dónde sale la
altura de salto?) — sólo se descartó con más fuerza que sea vía un
puntero directo del player struct, y se confirmó que la tabla de
descriptores (que si acaso sería la vía de acceso a Sec2/Sec12) es
global-por-personaje, no algo que varíe con el estado del jugador en
tiempo real. Para ir más allá hace falta rastrear quién en el código
del motor lee *a través* de esa tabla de descriptores — lo cual ya
requiere desensamblar el ejecutable SH-4, no más lectura de RAM en
caliente (mismo punto de §9.8).

### 9.10 Sec2/Sec12 contra los 43 personajes, y watchpoints de lectura reales en un Flycast parcheado

Pedido del usuario: (1) correlacionar Sec2/Sec12 contra el roster
completo, y (2) empezar a implementar el watchpoint de lectura real en
`/home/tortita/Coding/flycast` para ver qué código del motor lee esos
campos, en vez de sólo static-disasm.

**Roster completo (43 `.UNI` en `fs_extracted/`, Sec12 presente y de
32B fijos en los 43; Sec2 de 256B fijos en 40/43):**

- **Sec12**: de 16 campos u16, **15 son byte-idénticos en los 43
  personajes** — sólo `+0x04` varía, un valor por personaje. Ordenando
  por ese valor, Ash es el más alto de todo el roster (40421) y Oswald
  está en la mitad-alta (33316) — los dos que menos saltan. Malin
  (21557) y Benimaru (25303) caen entre los 5-14 valores más bajos de
  43 — los dos que más saltan. Dirección consistente con una
  correlación inversa (no perfecta: Malin < Benimaru en el campo pero
  Malin salta *menos* que Benimaru).
- **Sec2**: mucho más ruidosa — 99/128 campos u16 varían, con patrones
  de valores repetidos (`384`, `192`, `0`...) típicos de una tabla de
  offsets/punteros de longitud variable, no de stats planos. Sin
  decodificar, descartada como candidata simple por ahora.

**Watchpoints de lectura reales — implementados y funcionando.**
`scan_player_ptrs.py` (pedido de §9.9) y el desensamblado estático
(recomendación de §9.8) sólo dicen "¿quién *podría* leer esto?" — un
watchpoint real dice "¿quién *lee* esto, ahora, con el PC exacto".
Investigando el protocolo GDB de Flycast (`core/debug/gdb_server.cpp`)
se encontró que los watchpoints de lectura/escritura (`Z2`/`Z3`/`Z4`)
están **declarados pero nunca implementados** —
`DebugAgent::insertMatchpoint()` en `debug_agent.h` tenía un
`// TODO other matchpoint types` y el switch de `gdb_server.cpp`
devolvía `""` (no soportado) para los 3 tipos de watchpoint.

**Implementación** (checkout `/home/tortita/Coding/flycast`, sin tocar
`.git`, cambios locales sin commitear todavía):

- `core/debug/debug_agent.h`: `Breakpoint` ahora guarda `len`;
  `insertMatchpoint`/`removeMatchpoint` manejan `BP_TYPE_READ_WATCHPOINT`
  por separado (sólo registran el rango, **no** tocan memoria — a
  diferencia del breakpoint de software que parchea la instrucción con
  `0xC308`); nuevo `checkReadWatch(addr, len)` hace el chequeo de
  solapamiento de intervalos.
- `core/debug/gdb_server.h`: nueva constante
  `debugger::WATCH_READ_EVENT = 0x2000` (código de excepción sintético,
  no colisiona con los vectores reales de SH4, todos `<0x900`); nueva
  función libre `debugger::checkReadWatch(addr, len)`.
- `core/debug/gdb_server.cpp`: el `case BP_TYPE_READ_WATCHPOINT` de
  `insertMatchpoint`/`removeMatchpoint` ahora sí llama a
  `agent.insertMatchpoint(...)` y devuelve `"OK"`/`"E01"` (antes
  devolvía `""` sin hacer nada).
- `core/hw/sh4/sh4_mem.cpp`: 3 wrappers nuevos
  (`WatchedReadMem8/16/32`) que chequean `checkReadWatch` y, si hay
  match, llaman a `debugger::debugTrap(WATCH_READ_EVENT)` — reusa
  **100% del mecanismo existente** de parar la CPU (`debugTrap()` ya
  arma la excepción, manda el reply `"?"` async, y tira
  `debugger::Stop{}`, que `Sh4Interpreter::Run()` ya captura para
  cortar el loop limpio — no hizo falta inventar nada nuevo ahí).
  Conectados sólo en la rama sin-MMU de `SetMemoryHandlers()` (la que
  usa esta build, `Dynarec.Enabled=no` ya vigente) — `IReadMem16`
  (fetch de instrucciones) queda sin tocar, sólo se instrumentan los
  loads de datos.

**Punto clave de diseño** (por qué no dio falsos positivos con nuestro
propio polling): `DebugAgent::readMem()` (lo que sirve los comandos `m`
de GDB, o sea lo que usan **todos** nuestros scripts hasta ahora) usa
`ReadMem32_nommu` — un **macro** que expande directo a
`addrspace::read32`, sin pasar por el puntero a función `ReadMem32`
que sí quedó re-cableado. Los dos caminos son código distinto en tiempo
de compilación — instrumentar uno no toca el otro. Confirmado en la
práctica: leer memoria con nuestros scripts nunca disparó un watch
propio.

**Build**: reconfigurado `/home/tortita/Coding/flycast/build` con
`cmake -DENABLE_GDB_SERVER=ON .` (el cache tenía `OFF` — el binario
`flycast-gdb` que se venía usando salió de un build anterior con el
flag en `ON` que después se pisó), `make -j12 flycast`, sin errores ni
warnings en los archivos tocados. Binario copiado a
`/home/tortita/flycast-debugger/flycast-gdb` (pisa el anterior).

**Lado Python** (`scripts/gdb_client.py`, extendido):
`insert_read_watch(addr, len)`/`remove_read_watch(addr, len)` (mandan
`Z3`/`z3` — tipo 3 = `BP_TYPE_READ_WATCHPOINT`, coincide con el
protocolo GDB estándar: 0=sw bp, 1=hw bp, 2=write watch, 3=read watch,
4=access watch); `wait_stop(timeout)` (bloquea por la próxima
notificación async sin mandar `c` de nuevo — usar después de un
`cont()` ya emitido, para no pisar el flujo de replies);
`read_regs()`/`read_pc()` (paquete `g`, registro 16 = `reg_nextpc` =
PC, mismo orden que `Sh4RegList` en `debug_agent.h`).

> **Límite del `len` por el wire format**: el `sscanf` de
> `insertMatchpoint`/`removeMatchpoint` en `gdb_server.cpp` usa `%1d`
> para `len` — un solo dígito **decimal** (no hex), o sea máximo 9
> bytes por watch. Para cubrir rangos más grandes, armar varios watches
> contiguos (así se hizo para cubrir Sec12 completa: 4 watches de 8B).
> No se tocó ese parseo — es una limitación preexistente del protocolo
> del server, no algo que dependa de esta sesión.

**Validación (control positivo)**: watch de lectura en
`player+0xEC` (actionID) de Malin, un `HAT:RIGHT` — **disparó al
toque**, `S05` (SIGTRAP), PC reportado (`0x8c0b8526`). Confirma que
todo el mecanismo end-to-end funciona (arma, dispara, reporta el PC
correcto) antes de confiar en cualquier resultado negativo.

**Resultado — Sec12+0x04 (candidato de §9.8) NO se lee durante juego
en vivo, en ningún personaje.** Con el watch armado y el mecanismo ya
validado:
- Los 4 tipos de salto (Hop/Normal/Fast Hop/High Jump), Malin y
  Benimaru: cero hits.
- Watch de las 32 bytes completas de Sec12 (Malin), secuencia variada
  (caminar, agachar, los 4 botones de ataque, salto): cero hits.
- Búsqueda del valor crudo (21557 Malin, 25303 Benimaru) como u16
  literal en todo el player struct (`0x000`-`0xE04`, ambos
  personajes): **no aparece copiado ahí tampoco**.

**Interpretación**: si el valor de Sec12+4 se usa en algún momento, no
es durante la ventana de juego que se pudo probar (después de que el
savestate ya está cargado y en pelea) — la explicación más plausible
es que se lee **una sola vez**, en el setup de la pelea (character
select → orden de equipo → arranque del round), **antes** de que
`flycast-gdb` esté conectado para verlo, y el motor usa después una
copia cacheada que no está guardada tal cual (ni como puntero, ya
descartado en §9.9, ni como valor literal de 16 bits sin transformar)
en el player struct. **No se descarta la hipótesis del todo** — sólo
se descartó "se lee en cada salto" y "vive copiado sin transformar en
el struct". Sigue abierta la posibilidad de que esté transformada
(escalada, sumada a una base, otro ancho) en algún otro lado, o que
sólo se lea en el setup del round (no probado — requeriría llegar a
character-select o forzar un reinicio de round, ver §9.7 sobre lo poco
confiable que resultó navegar el menú a ciegas).

**Lo que sí queda, listo para reusar** (esto es lo valioso de la
sesión, más allá de si Sec12 termina siendo la respuesta): la
infraestructura de watchpoints reales — es genérica, sirve para
cualquier dirección, no sólo Sec12. Próxima vez que haga falta saber
"¿quién lee/toca esta dirección", ya no hace falta desensamblar nada:
armar el watch, provocar la acción, y listo.

### 9.11 Probando "round start" (no sólo mid-fight) — un hit no reproducible, y un bug real de la implementación encontrado en el camino

Pedido del usuario: repetir la prueba de §9.10 pero en el arranque de un
round, no en medio de la pelea — sin necesidad de tocar character select,
forzando un time-over dentro del mismo `kofxi_3.state` ya cargado
(escribir `1` en `TIMER_ADDRS` de `refill.py` y esperar a que expire).

**Bug real encontrado**: los watches tal como quedaron implementados en
§9.10 **no dejan avanzar la ejecución** — `debugTrap()` tira la excepción
`Stop` *antes* de que el `mov` termine de leer, así que la instrucción
nunca se completa y el PC nunca avanza; el siguiente `cont()` re-dispara
la *misma* instrucción para siempre (confirmado: 25 `cont()` seguidos,
mismo PC exacto las 25 veces). Solución agregada a `gdb_client.py`:
`step()` (paquete `s`, sincrónico) — el patrón correcto para pasar un
watch hit es *desarmar → step → rearmar → continuar*, así la instrucción
atrapada se ejecuta una vez sin watch activo y no vuelve a dispararse a
sí misma.

**Primer intento**: watch en las 32B completas de Sec12 (Malin y
Benimaru), timer forzado a 1. **Disparó casi al toque** —
`PC=0x8c0ec0f8`, opcode `0x6120` = `MOV.B @R2,R1` (decodificado a mano),
con `R2=0x8ce00f22` = Sec12(Malin)+0x02 exacto. Con el fix de
desarmar/step/rearmar se intentó capturar el resto de la ráfaga de
lecturas (hasta 80 iteraciones) pero **cada iteración volvió a caer en
el mismo PC/registros** — sugiere que ese `step()` en particular no
logró despegar del todo del punto atascado (posible interacción con el
propio mecanismo de single-step del server, no investigada a fondo).

**Segundo y tercer intento — no reprodujo.** Recargando el savestate de
cero, mismo procedimiento exacto (mismos watches, mismo timer forzado a
1, hasta 35s de espera cada vez): **cero hits**, en ambos reintentos, a
pesar de confirmar por lectura directa que el timer efectivamente llegó
a 0 y el round transicionó (`actionID` volvió a 0 en ambos personajes).

**Conclusión honesta**: un solo hit, no reproducible en 2 intentos
posteriores con el mismo método exacto — **no alcanza para afirmar que
Sec12 se lee al arrancar el round**. Es un dato real (la dirección y el
opcode fueron correctos, no un artefacto de parsing), pero podría ser
coincidencia de timing con otra cosa (ej. la propia escritura al timer
disparando algún refresco de HUD que lee metadata de personaje cerca de
Sec12, no relacionado a física) más que la "recarga de stats al inicio
del round" que se buscaba. **No se llegó a probar el camino que pidió el
usuario como respaldo** (recargar desde el savestate de character select,
`kofxi.state` = slot 0, y navegar hasta el primer round real) — la
sesión anterior (§9.7) ya había encontrado que ese slot tiene el
select-timer congelado en 0 y avanza solo a un combate no controlado
mientras se intenta navegar con screenshots, así que antes de reintentar
esa vía habría que resolver primero ese problema (o encontrar el botón
de confirmación real sin depender del timing).

**Estado del entorno al cierre**: el `kofxi_3.state` recargado quedó
con el timer forzado a 1 dos veces seguidas (podría haber terminado el
match completo, no sólo un round, dependiendo de la config de rounds) —
`player+0x200` volvió a dar NULL después del segundo forzado, señal de
pantalla de resultado/post-match, no de pelea activa. Recargar el
savestate antes de seguir. Quedan watches de Sec12 armados sin remover
(la limpieza falló por el mismo NULL) — no deberían disparar nada raro
en una pantalla de resultados, pero conviene desarmarlos (`z3,<addr>,8`
por cada uno) o simplemente recargar el savestate, que los limpia todos
de una.

### 9.12 Character select real (`kofxi.state`, slot 0) — negativo también, más un incidente de screenshot y un crash real de Flycast

Pedido del usuario: probar el camino de respaldo de §9.11, arrancando
desde el savestate de character select en vez de forzar un time-over
sobre una pelea ya guardada.

**Incidente de screenshot — frenado y reportado al usuario en el
momento.** Cargado `kofxi.state` (slot 0), se intentó confirmar
visualmente con el procedimiento "seguro" ya establecido:
`focus_flycast.py` (reportó `found=yes activeNow.class=[flycast-gdb]`,
éxito) inmediatamente seguido de `spectacle -a`. **La captura mostró
igual una ventana no relacionada** — un stream de YouTube (torneo de
KOF 98) con su chat, no Flycast. Nada sensible expuesto (contenido
público), pero es la primera vez que el procedimiento "seguro" falla
*a pesar de* seguirse correctamente — sugiere una condición de carrera
entre el reporte D-Bus de KWin y lo que `spectacle -a` realmente
captura, no diagnosticada a fondo. **Se frenó ahí y no se volvió a usar
`spectacle`** — memoria actualizada
(`feedback_no_blind_window_focus.md`) para preferir de ahora en más el
método no-visual (pedirle al usuario que describa la pantalla real
mientras uno maneja los inputs) como default, no como fallback.

**De ahí en más, navegación guiada por el usuario** (el usuario mirando
su pantalla real, reportando texto, mientras se manda inputs con
`pad.py`/`pad_seq.py`): el savestate avanzó solo, sin necesidad de
inputs — character select → leader/order select → pelea Ash (P1) vs.
Oswald (P2), confirmando otra vez el timer congelado en 0 de sesiones
anteriores (§9.7). Se dejó avanzar sin interferir, ya que Ash/Oswald es
un par perfectamente válido para la prueba (no hacía falta forzar
Malin/Benimaru específicamente).

**Truco nuevo para armar el watch *antes* de que exista una pelea
activa**: el método de §9.9/9.10 para ubicar Sec12 en vivo depende de
`player+0x200` (`animDataPtr`), que sólo es válido con una pelea ya
activa — inútil para atrapar la carga inicial, que pasa *antes*. En vez
de eso, se usó la **Character Descriptor Table** global de §9.9: buscando
la firma de 16 bytes `(0xABE0, 0x500, 8, 8)` en toda la RAM **mientras
la pantalla estaba en leader/order select** (antes de que la pelea
existiera) aparecieron **6 entradas** (equipos de hasta 3 personajes por
lado, no sólo los 2 activos) — comparando `Sec10` de cada entrada contra
los bytes conocidos de Ash/Oswald se identificaron sus entradas, y
`Sec12 = puntero_Sec11_de_la_entrada + tamaño_de_Sec11_en_el_archivo`
(Sec12 no tiene puntero propio en la tabla, pero es contiguo justo
después de Sec11 — ver §9.9) dio la dirección correcta, **verificada
byte a byte contra el archivo antes de confiar en ella**. Con esto se
armaron los watches de Sec12 completo (Ash y Oswald) *antes* de que
terminara la transición a la pelea.

**Resultado: negativo también.** Ni un solo hit durante toda la
transición character-select → order-select → arranque de la pelea, para
Ash ni Oswald. Se probó además, sobre esta misma pelea recién arrancada
(no reciclada de un `.state` viejo), el mismo forzado de timer=1 de
§9.11 — **también negativo**.

**Total acumulado de intentos**: 1 hit no reproducible (§9.11) + 3
intentos limpios en cero (mid-fight §9.10, round-transition ×2 en
Malin/Benimaru, cold-boot completo + round-transition en Ash/Oswald
recién cargado). El peso de la evidencia ahora inclina bastante hacia
que **Sec12+0x04 no se lee vía una instrucción de carga normal de la
CPU en ninguna de las ventanas observables con esta técnica** — ni en
juego, ni en el arranque de round, ni en la carga inicial desde
character select. No se puede descartar 100% (podría leerse por DMA en
vez de por el intérprete — ver la salvedad ya anotada en §9.10 sobre
que el hook sólo cubre lecturas vía CPU, no copias masivas por DMA/
memcpy que usan `ReadMem32_nommu` directo), pero como pista de "física
de salto por-personaje" se está debilitando sesión a sesión.

**Crash real de Flycast, causa no confirmada.** Varios minutos después
de terminar de probar (con los watches ya desarmados y el juego
corriendo normal), el proceso `flycast-gdb` murió con
`SIGSEGV @ ... invalid access to 0x18` (log completo en
`/tmp/flycast_cs.log` de esa sesión). No se investigó la causa — pudo
ser el parche de watchpoints de §9.10 (aunque el crash pasó bastante
después de la última interacción activa, no en el momento de un hit) o
algo preexistente de Flycast sin relación. **Pendiente**: si vuelve a
pasar, revisar con más cuidado (el log de crash de Flycast suele traer
un backtrace más completo un poco más abajo de la línea `SIGSEGV`, no
revisado todavía). Se relanzó el proceso normalmente después
(`SavestateSlot=3`, Malin/Benimaru) y quedó estable.

## 10. Bloque 1 del plan de retomado — visor/webapp

Pedido del usuario tras cerrar Sec12 (§9.12): "pega la vuelta" al
Bloque 1 (offX/draw_y/escala de velocidad/alturas de salto en el
visor), en vez de seguir insistiendo con la física de salto vía RAM.

### 10.1 Ítems 1-2: `offX` y `draw_y` conectados en el visor

Implementado en `src/editor_static/anims.html` (`show()`) y
`src/uni_editor.py` (endpoint `/api/v2/anim_frames`):

- Backend: se agregó `"draw_y": r.unknown14` al dict de cada frame
  (record +14 — ya se leía del archivo, sólo no viajaba al JSON).
- Frontend: el sprite ya no se centra/ancla al piso de forma
  aproximada (`ox - w/2`, `oy - h`) — ahora usa las fórmulas
  confirmadas de `formato_UNI_animaciones.md` §2.1: borde izquierdo del
  sprite nativo (sin voltear) en `pivote + offX` (`offX = tile_ref -
  1024`, record +12), tope en `pies - draw_y` (record +14). Ninguno de
  los dos campos lleva el factor ×2 que sí llevan las hitboxes (el
  propio doc ya lo confirma: `draw_y=112` matchea el alto real del
  sprite sin duplicar). El flip por `facing` (transform de canvas ya
  existente) sigue aplicando correctamente sobre las nuevas coordenadas
  sin cambios adicionales.

**Verificación**: no hay navegador headless con JS async disponible en
este entorno (`chromium`/`playwright`/`selenium` no instalados;
`firefox --headless --screenshot` no espera a que cargue el JS
asíncrono, capturó la página vacía). Se verificó a nivel de datos en su
lugar, contra los propios ejemplos ya documentados: Ash idle
(`tile_ref=987→offX=-37`, `draw_y=111`, sprite 80×112) — `draw_y≈112`
coincide con el alto del sprite parado, tal cual predice el doc; Ash
salto neutral (`draw_y=127` con sprite de 88px de alto) — `draw_y >
alto`, pies despegados del piso, también consistente con el patrón
documentado para aéreos. No es un render pixel-perfect confirmado
visualmente, pero los números coinciden exacto con los casos ya
verificados contra runtime.

### 10.2 Ítem 3: validar la escala de velocidad — intento en vivo, resultado no concluyente

**Corrección importante encontrada de paso**: la fila de §9.4
("Floreal (131, +262), Prairial (133, +262)") tiene el mismo tipo de
error nombre↔ID que ya se corrigió en otros lugares del documento
(§8.17, §4 de `formato_UNI_animaciones.md`) — **animID 131 es
Prairial** (act 186, confirmado por `name: '4B (advancing)'` en el
modelo v2 y por la asociación de línea 1128) y **animID 133 es
Floreal** (act 187, `'4D (retreating)'`), al revés de como los nombra
esa fila. Además, **la velocidad real leída del archivo no es `+262`**
— con el código actual (`/api/v2/anim_frames`, que ya usa el modelo v2
verificado) da **+2048 para animID 131 (Prairial)** y **-2560 para
animID 133 (Floreal)**, un orden de magnitud más grande. El `+262`
viejo probablemente venía de una extracción anterior al fix de
convención de signo (§9.3) o de un offset distinto dentro del bloque
`extra`; no confiar en ese número. Corregido acá, pendiente arreglar
la fila de §9.4 también.

**Intento de validación en vivo** (no con Floreal/Prairial como pedía
el ítem original — mucho más limpio usar Walk fwd, velocidad
constante sin la física de dash-más-frenado de esas dos): se usó el
`+0x29C` (frame-timer de estado, ya confirmado en §8.10.1/formato
doc §6) para correlacionar cuadro a cuadro en vez de confiar en
`time.sleep()` de wall-clock. Malin caminando (P1, `HAT:RIGHT`
sostenido, 20 muestras cada 0.15s reales), descartando los intervalos
donde `+0x29C` resetea (pasa varias veces durante la muestra — el
timer vuelve a un valor bajo periódicamente incluso sin cambiar de
actionID, algo no completamente esperado y sin investigar a fondo):
**≈0.30 píxeles/frame observados**, contra un valor de archivo de
`1003` para Walk fwd de Malin — escala implícita ≈3354, que no es un
número "limpio" reconocible (no es 256, 1024, 4096...) y la velocidad
observada (0.30 px/frame ≈ 18 px/s a 60fps) suena baja para una
caminata de juego de lucha.

**No se puede dar por validada la escala con este dato.** Motivos para
desconfiar del número: (1) los resets de `+0x29C` durante una caminata
sostenida no calzan limpio con la duración total del ciclo de Walk
(40 ticks) — se vieron intervalos de ~72 y de ~54 frames entre resets,
inconsistente, lo que sugiere que el descarte de intervalos con reset
puede estar sesgando el promedio; (2) el muestreo sigue siendo por
`sleep()` de wall-clock (~6.7 Hz), no cuadro a cuadro real — cada
lectura cae en un punto arbitrario dentro de un frame, no
necesariamente justo antes/después de que el motor actualice X.
**Pendiente real**: repetir esto con una función tipo
`capture_jump_physics.py` pero corrida a máxima frecuencia (sin
`time.sleep` entre samples, sólo el overhead de la lectura GDB) durante
una ventana más larga de caminata sostenida, y graficar X vs. `+0x29C`
en vez de sólo tomar el total — un ajuste lineal sobre muchos puntos
sería mucho más confiable que dos sumas descartando intervalos.

**Ítems 4-5 (desplazamiento en el visor con la escala validada, cachear
alturas de salto) quedan bloqueados por esto** — no vale la pena
implementar desplazamiento en píxeles reales con una escala que no está
confirmada.

### 10.3 Ítem 6 (Bloque 2): Quick Shift — dos hallazgos reales, test en vivo sin resolver

Pedido del usuario: "mirá otra cosa" tras dejar la escala de velocidad,
pasar al Bloque 2 (mecánicas de Ash sin cerrar). Se probó con Malin/
Benimaru (savestate `kofxi_3.state` ya cargado) en vez de Ash/Oswald,
ya que Tag Out/Saving Shift son mecánicas de la máquina de estados
compartida (§3.5) — **para Quick Shift específicamente esto puede no
alcanzar** si depende de propiedades del ataque físico de Ash (ver
abajo, no se llegó a confirmar si importa).

**Hallazgo 1 — el FAQ ya explica los 3 intentos fallidos previos**
(`faq_kofxi_ps2.txt` línea ~4506): *"The Quick Shift is done by pressing
AC/BD while making an attack... You also cannot Quick Switch if your
move misses, though you can from a blocked attack."* Los 3 intentos de
§8.24 nunca mencionan haber verificado que el golpe conectara — muy
probablemente estaban todos whiffeando.

**Hallazgo 2 — la hipótesis de "recurso no lleno" del §8.24 queda
descartada**: cruzando `refill.py` contra `/home/tortita/Documents/kofxi.cht`
(que sí tiene descripciones), las direcciones que ya rellena a 224 para
P1 (`0x27CBDC`, `0x27CBE0`) son exactamente `cheat11 "p1 super meter"` y
`cheat9 "p1 tag meter"` — el "1 skill bar" que pide el FAQ ya se estaba
llenando en todos los intentos anteriores.

**Intento en vivo — no concluyente, dos problemas sin resolver:**
1. Con Malin (P1) vs. Benimaru (P2) a 67 unidades de distancia (~x=1028
   vs 1095), un `BTN_NORTH` (LP) tap seguido de `AC` (LP+HP) 0.08s
   después **no produjo ningún cambio de actionID en Benimaru** (se
   quedó en 0 todo el tiempo) — el LP probablemente no llegó a conectar
   siquiera, o el timing de 0.08s reales es demasiado corto dado que el
   intérprete corre a ~10fps (0.08s reales ≈ menos de 1 frame de juego
   — insuficiente para que el LP complete su ventana activa). Malin sí
   entró en la secuencia de Tag Out (66, visto en el polling), y una
   revisión posterior confirmó que **terminó completando un Tag Out
   normal completo** (66→67→87, un compañero nuevo de P1 quedó activo
   en `0x8c197b40`) — consistente con que el AC haya funcionado como
   Tag Out normal (golpe falló → no hay Quick Shift → el input cae a
   Tag Out normal en su lugar, tal como predice el FAQ).
2. Al verificar cuál personaje realmente estaba bajo control de P1 tras
   el tag (mandando `HAT:RIGHT` y viendo qué slot camina), **la
   posición X subió por igual en los 7 slots activos** — incluidos dos
   personajes en banca que no deberían moverse. Esto contradice el
   modelo de "posición absoluta" ya validado en §8.10.2 y no se
   investigó a fondo — candidatos sin probar: (a) el campo `+0x000` deja
   de ser posición-de-mundo y pasa a ser otra cosa (¿scroll de cámara
   compartido?) para personajes en banca específicamente, (b) hay un
   offset de cámara que se suma a todas las posiciones por igual y que
   nunca se había notado porque las pruebas anteriores (§8.10.2)
   comparaban un solo personaje en dos momentos, no varios personajes
   en simultáneo.

**Pendiente, en orden de lo que habría que resolver primero**: (a)
entender el hallazgo de posición-compartida antes de confiar en
cualquier lectura de X con múltiples personajes en escena a la vez —
podría afectar otras mediciones ya hechas esta sesión (ninguna otra
usó más de 2 personajes simultáneos, así que probablemente no
contamina nada previo, pero hay que tenerlo en cuenta); (b) repetir
Quick Shift con un setup controlado que garantice el golpe conectando
(ej. control manual de ambos jugadores, LP repetido con `pad_seq` y
delays largos acordes a los ~10fps reales del intérprete, verificando
hitstun en el rival antes de disparar AC); (c) confirmar si Quick Shift
en particular depende de datos específicos de Ash (no sólo de la
máquina de estados compartida) — no se llegó a establecer.

### 10.4 Ítem 7 (Bloque 2): Pluviose — CERRADO, 194 confirmado limpio

Se recargó `SavestateSlot=2` (Ash/Oswald) de cero, en un proceso
`flycast-gdb` recién arrancado — **nada de Thermidor corrido en esta
sesión**, condición que pedía §8.24 para poder confiar en el
resultado. Corrido `scripts/map_actionids_ash16.py` sin modificar
(`wait_idle()` propio llegó a 0 sin warning, motion QCFx2 a 0.28s/paso
+ LK): **actionID=194 sostenido en las 30 muestras (4.5s reales)**, no
un blip de una o dos lecturas — coherente con la duración larga de un
Super Desperation Move, igual que Thermidor (`~3s sostenido`, §8.18).

**Conclusión**: **194 = Pluviose**, confirmado. La ambigüedad de §8.24
("¿es Pluviose o la cola de Thermidor arrastrada?") queda resuelta —
con aislamiento real (proceso nuevo, sin Thermidor previo) el resultado
es limpio y estable, no un artefacto de contaminación entre pruebas.

**Nota de proceso, para la próxima vez que haga falta relanzar
`flycast-gdb` en esta sesión**: un primer intento de relanzar
encadenando `pkill -f flycast-gdb` + `sleep` + el comando de arranque
en un solo bloque de `run_in_background` dio una lectura falsa de
`actionID=194 atascado` (ver intento fallido antes de este, con
`SavestateSlot=2` recién cargado) — probablemente una conexión a un
proceso viejo todavía no completamente muerto, o un race del
relanzamiento. **Separar `pkill` del comando de arranque en llamadas
distintas** (no encadenados en el mismo bloque) evitó el problema en el
reintento — mismo patrón de `exit code 144` ya visto varias veces esta
sesión al mezclar `pkill`+`&`/`disown` con `run_in_background`.

### 10.5 Ítem 8 (Bloque 2): Germinal — sin cerrar, pero con datos nuevos del FAQ que reencuadran también el ítem 9

**Gotcha de proceso repetido**: entre cerrar Pluviose y arrancar
Germinal, el timer corrió sin control real de tiempo (~37 min de
uptime del proceso, sesión larga escribiendo docs de por medio) y la
pelea terminó — todos los slots de `playerTablePtr` dieron `facing=0
act=0 x=0` (pantalla de attract/game-over, no una pelea activa).
Recargado `SavestateSlot=2` de cero. **Recordatorio para la próxima**:
si va a pasar tiempo real entre acciones sin research activo (ej.
escribiendo docs), recargar el savestate antes de retomar en vez de
asumir que sigue en pie.

**Sans-Culottes se activó limpio las dos veces** (A→B→C→D vía
`pad.py` uno por uno, 195 detectado en el primer poll). El problema
está en el Germinal en sí:

- **Motion lento** (0.28s/punto, el mismo timing que cerró Pluviose
  limpio): `195 → 160 → (sostenido ~1.65s) → 0`. **160 ya está
  confirmado como Standing E simple** (§8.16) — sugiere que el motion
  QCF expiró del buffer antes de que llegara el botón E, y sólo quedó
  un E suelto.
- **Motion rápido** (0.12s/punto): `195 sostenido (~1.35s) → 0` directo,
  sin pasar por 160 ni por nada nuevo — el buff simplemente se apagó
  (duración ~5s reales según el FAQ) sin que nada se disparara.

**Texto nuevo del FAQ (`faq_kofxi_ps2.txt` líneas 408-424, no citado
antes) que cambia el marco de los ítems 8 y 9**:

> *"Ash glows yellow for about 5 seconds... during which he can perform
> the Ventose and Nivose without charging, **cancel his command
> attacks into specials**... Ash can perform either DM for free while
> this is active, but doing so ends the mode."*
>
> *"GERMINAL: ... **You may also Super or Dream Cancel into this move**
> while the Sans-Culottes is active."*

Esto sugiere que el beneficio central de Sans-Culottes (ítem 9, "sin
carga") puede ser específicamente para **cancelar un command-attack ya
en curso** hacia el especial — no ejecutar el especial suelto desde
neutral, que es lo único que se probó hasta ahora (2 intentos fallidos
en §8.21/8.22 con Nivose "sin carga" desde neutral, y ahora 2 más con
Germinal desde neutral). El texto de Germinal específicamente menciona
"super o dream cancel INTO this move" como una vía **alternativa**
mencionada aparte, lo que implica que el input directo (QCFx2+E) sí
debería andar solo — pero no se descarta que la ventana de reconocimiento
sea distinta estando en el buff, o que haga falta un actionID
intermedio (algún command-normal de Ash) antes del motion, no probado.

**Pendiente concreto para la próxima**: probar Germinal como **cancel
de un command-normal en curso** (ej. Floreal/Prairial) durante
Sans-Culottes, en vez de como input suelto desde neutral — mismo ajuste
que ya se recomendaba para el ítem 9. Si eso tampoco anda, medir el
timing real de la ventana de reconocimiento de motion durante el buff
con más precisión (usar `pad_seq.py` con barrido de velocidades entre
0.12s y 0.28s, no sólo dos puntos).

### 10.6 Verificando la hipótesis del usuario sobre el super meter — confirmado en parte, no resuelve Germinal solo

Pregunta directa del usuario: ¿el super meter sube una barra extra
después de Sans-Culottes? Podría faltar eso para Germinal.

**Hallazgo real, confirmado**: al activar Sans-Culottes, **el super
meter cae de 224 a 0** (`0x27CBDC`, "p1 super meter" del `.cht`, §10.3)
— no sube, se consume por completo. El tag meter (`0x27CBE0`) no se
mueve. Esto es coherente con el FAQ ("Ash can perform either DM for
free while this is active") — "gratis" probablemente significa que el
DM no cobra el descuento habitual porque Sans-Culottes ya se llevó todo
el meter por adelantado, no que el DM sea literalmente sin costo.

**Pero forzar el meter a 224 durante todo el motion de Germinal (no
sólo al activar 195, sino en cada paso del QCF, escribiendo el byte de
nuevo antes de cada input) NO desbloqueó Germinal** — esta vez dio
`195` sostenido (~0.75s) → `0` directo, ni siquiera pasó por el `160`
residual (Standing E) que había aparecido en un intento anterior sin
forzar el meter. Es decir: **con meter garantizado al máximo durante
todo el intento, el resultado no mejoró** respecto a dejarlo caer
naturalmente.

**Conclusión honesta**: el hallazgo del meter es real y interesante
(confirma que Sans-Culottes tiene un costo de recurso real, no es
gratis), pero **no alcanza sólo con eso para desbloquear Germinal** —
o el mecanismo de gasto es más fino de lo que un simple "forzar el
byte a 224" puede simular (ej. el juego podría chequear una
*transición* de valor, no sólo el valor instantáneo, y escribir 224 a
la fuerza puede no generar el evento que el juego espera), o el
verdadero bloqueante sigue siendo otra cosa (motion/timing, o el
requisito de cancelar desde un command-normal en curso, §10.5).

**También se encontró, de paso, que la activación de Sans-Culottes
resultó frágil durante esta sesión larga**: la misma secuencia A→B→C→D
que había activado limpio dos veces antes falló 3 veces seguidas más
tarde (dio sólo `89`/`98`, actionIDs de normales sueltos, como si sólo
el primer botón registrara) — confirmado que los comandos sí llegaban
bien al daemon (`/tmp/pad_p1.log`), así que no es un problema de
scripting. **Sólo se resolvió recargando el savestate de cero** —
sugiere que algo en el estado acumulado de una sesión de pruebas muy
larga sobre el mismo personaje/pelea puede degradar la fiabilidad de
inputs complejos (motion/multi-botón), no sólo el timer. Recordatorio
para sesiones largas: recargar el savestate periódicamente, no sólo
cuando el timer se acaba.

### 10.7 Ítem 10 (Bloque 2): cancel Standing close LK → Messidor — CERRADO, 2 hits confirmados con vida real

Pedido del usuario: repetir el cancel de §8.23 pero sin `refill_all()`
enmascarando el daño, para contar los hits reales.

**Problema nuevo antes de llegar al dato**: acercar a Ash a Oswald
caminando resultó nada confiable esta sesión — la distancia
(`|oswaldX - ashX|`) se mantuvo entre 61-73 unidades pese a caminar
hasta 5s seguidos, consistente con el bug de posición-compartida
encontrado en §10.3 (el drift afecta a ambos personajes por igual, así
que caminar no cierra distancia real). Peor: varios intentos con
`pad_seq.py` encadenando `HAT:RIGHT` + botón no registraron ningún
input en absoluto (actionID de Ash se quedó en 0 el tiempo entero,
igual que la flakiness ya vista en Sans-Culottes, §10.6) — ni
recargando el savestate se resolvió del todo.

**Solución**: en vez de caminar, **teletransportar a Ash por memoria**
directamente al lado de Oswald (escribir `+0x000` y sus 4 espejos
`+0x00A/+0x00E/+0x012/+0x03C`, confirmados en §8.10.2) a 48 unidades de
distancia — sortea el problema de caminar/drift por completo. Con Ash
ya cerca, el mismo patrón de `map_cancels_ash9.py` (LK, esperar 0.85s,
forward+LP) via `pad.py` (subprocess, no `pad_seq` — más confiable esta
sesión) funcionó limpio.

**Resultado, HP real de Oswald (`0x27CEA0`, sin refill de vida durante
la ventana de observación, sólo timer)**:

| Momento | HP Oswald | actionID Oswald |
|---|---|---|
| Antes (max) | 112 | 0 |
| Tras close LK (ya conectado al empezar el poll) | 106 (**-6**) | 0 |
| Tras el cancel a Messidor | 95 (**-9**) | 308 (reacción de golpe) |

**Confirmado: son 2 hits reales, no uno**. El "2-hit combo" que
mencionaba el FAQ ("overhead se pierde al cancelar, debería dar combo
de 2 golpes") queda demostrado con datos de vida reales — 17 de daño
total repartido en dos impactos distintos, con la transición de
actionID de Oswald a `308` marcando exactamente el segundo impacto
(Messidor).

**Lección reusable para próximos tests de posicionamiento**: no confiar
en caminar para acercar personajes esta sesión — **teletransportar por
memoria** (`+0x000` + los 4 espejos) es más rápido y evita tanto el bug
de drift como la flakiness de input intermitente encontrada con
`pad_seq.py` en secuencias compuestas (caminar+atacar).

### 10.8 Ítem 11 (Bloque 2): flag de cancel `+0x4b2` — DESCARTADO (era ruido), pero se encontró la señal real

Pedido del usuario: repetir el diff standalone-vs-cancelado de Messidor
(§8.21) controlando por `animFrameIndex` exacto (+0x2A4), no un solo
snapshot sin alinear.

**Método**: capturar el struct completo de Ash (0x600 bytes) en varios
`animFrameIndex` distintos para cada caso (standalone F+LP desde idle;
cancelado desde Crouching LP), guardando un snapshot por cada
`animFrameIndex` nuevo visto mientras `actionID==184`. Comparar sólo los
`animFrameIndex` que aparecen en **ambas** series (323-327 en esta
corrida) — así cualquier diff es necesariamente del mismo punto exacto
de la animación en los dos casos, no un artefacto de haber capturado en
momentos distintos.

**`+0x4b2` queda descartado como flag de cancel**: con el control
correcto, el valor **cambia dentro de la misma corrida** —
`1,1,1,0` en los frames 323-327 del caso standalone, `0,0,0,0,1` en el
cancelado. No es un booleano estable ligado a "cancelado vs suelto",
es algún contador/toggle que varía cuadro a cuadro dentro de la propia
animación — exactamente el "ruido de timing" que ya se sospechaba en
§8.21, ahora confirmado con datos alineados.

**Señal real encontrada en su lugar: `+0x314` a `+0x31A`/`+0x31C` (el
bloque de 7 bytes ya flagueado como sospechoso en §8.21)**. A
diferencia de `+0x4b2`, este bloque da **exactamente los mismos dos
valores** (`32 38 24 40 22 0e 0e` standalone vs. `2c 34 20 00 05 14
08` cancelado) en los **5 frames alineados sin excepción**
(323, 324, 325, 326, 327) — señal estable, no ruido. Candidato mucho
más fuerte para codificar la pérdida de la propiedad "overhead" que
documenta el FAQ para Messidor cancelado — coincide con la zona ya
identificada en el struct como relacionada a hitboxes/nivel de golpe.
**`+0x049` también se mantuvo estable** (`0xfc` standalone vs `0x26`
cancelado en los 5 frames) — candidato secundario, sin decodificar.

**Pendiente para cerrar del todo**: decodificar qué codifica
específicamente cada uno de los 7 bytes de `+0x314`-`+0x31C` (¿nivel de
golpe/guard type, específicamente? ¿referencia a una hitbox distinta?)
— no se investigó el significado, sólo se confirmó que la diferencia es
real y estable. Sería el mismo tipo de trabajo que ya se hizo para
decodificar el bloque de hitboxes del archivo `.UNI` (§2.2 de
`formato_UNI_animaciones.md`), pero para esta zona del *player struct*
en RAM, no del archivo.

### 10.9 Ítem 12 (Bloque 2): Brumaire vs. hitstun — CERRADO, resultado OPUESTO a Vendemiaire

Pedido del usuario: confirmar si Brumaire (throw básico) también
"no puede combarse desde un hit", igual que ya se había demostrado para
Vendemiaire (§8.18: Messidor conecta → Vendemiaire inmediato whiffea,
`Ash` se queda en `192` sin subir a `201`).

**Setup real (Messidor → Brumaire inmediato) no dio un hit limpio para
encadenar**: a 35 unidades (rango pensado para throw), Messidor
whiffeó dos veces seguidas (`Ash=184` constante, `Oswald` nunca sube a
`308`) — a esa distancia da la sensación de estar *demasiado* cerca
para el alcance de Messidor, no investigado a fondo por qué (el ítem 10
sí conectó Messidor, pero a 48 unidades, no 35).

**Método alternativo, más directo**: en vez de perseguir el setup real,
se **forzó el actionID de Oswald a `308` (hitstun) directamente por
memoria** (`write_mem(OSW+0xEC, 308)`) y se intentó Brumaire (fwd+HP
sostenido 150ms) inmediatamente después — aísla la pregunta real ("¿el
throw conecta contra alguien en hitstun?") del problema aparte de
lograr que el golpe de setup conecte.

**Resultado: Brumaire SÍ conectó** — `Ash=176` (Brumaire), `Oswald=400`
(agarrado, la firma de conexión ya confirmada en §8.20), y ambos
volvieron a `0` naturalmente al terminar la animación. **Esto es lo
opuesto a Vendemiaire**: el throw básico de Ash **sí puede agarrar a un
oponente en hitstun**, mientras que el command grab especial
(Vendemiaire) no puede. Coherente con convenciones típicas de juegos de
pelea: los throws básicos suelen no tener "inmunidad al agarre" durante
el hitstun de pie, a diferencia de command grabs con propiedades de
inicio/recuperación distintas.

**Salvedad honesta sobre el método**: forzar el actionID directamente
por memoria **no es idéntico** a un hitstun genuinamente producido por
un golpe real — podría faltar algún flag invisible que acompañe al
hitstun real (ej. algún timer de "inmunidad a agarre" de N frames que
sólo se setea junto con el daño real, no con el actionID solo). El
resultado es una fuerte señal, no una prueba 100% equivalente a la
metodología usada para Vendemiaire (que sí partió de un golpe real
conectando). Si se quiere cerrar del todo, falta lograr que el golpe de
setup conecte de verdad a la distancia correcta (no se determinó cuál
es esa distancia para Messidor — 48 unidades sí funcionó en el ítem 10,
35 no funcionó acá).

### 10.10 Pedido del usuario: grabar video MP4 del fenómeno de Brumaire — no viable en esta sesión, idea para el futuro

El usuario, confundido por la explicación en actionIDs crudos del ítem
12, pidió un video MP4 del agarre conectando. **No se pudo hacer**: esta
sesión corre sobre **Wayland puro** (`XDG_SESSION_TYPE=wayland`, sin
`wf-recorder` instalado). `ffmpeg` sí está disponible (8.1.2, con
soporte x11grab), pero `x11grab` sólo ve contenido X11/XWayland — bajo
un compositor Wayland no captura el compositor completo de forma
confiable, y no está claro que Flycast (lanzado con `DISPLAY=:0` como
variable de compatibilidad, pero probablemente renderizando nativo
Wayland) sea siquiera visible por esa vía. La ruta "correcta" en
Wayland (portal de captura de pantalla / PipeWire vía
`xdg-desktop-portal`) requiere un **diálogo de permiso interactivo**
que no se puede disparar sin intervención humana — y forzar una
alternativa más agresiva se descartó a propósito, dado el incidente de
captura de ventana equivocada de §9.12 (mismo tipo de riesgo, escala
mayor: una grabación de varios segundos en vez de un solo frame).

**Alternativa usada en su lugar**: repetir la secuencia en vivo
mientras el usuario mira su pantalla real y yo narro los inputs — mismo
patrón ya establecido en §9.12 tras el incidente de screenshot.

**Idea del usuario para una sesión futura**: correr Flycast realmente
**headless** (sin ventana real en el sistema, ej. renderizado
off-screen o a un buffer) con algún mecanismo de captura que no dependa
de tocar el compositor/escritorio en absoluto — eliminaría de raíz
tanto el riesgo de capturar la ventana equivocada como la limitación de
Wayland. **No investigado todavía**: si Flycast soporta un modo
verdaderamente headless (renderizado a archivo/buffer sin abrir
ventana) vía alguna opción de configuración o build flag — candidatos a
revisar en una próxima sesión: renderizado por software a un buffer en
memoria + volcado a PNG/video por *nuestro* lado (sin pasar por el
compositor), o alguna bandera de CI/testing que a veces tienen los
emuladores para grabar directamente el framebuffer interno a un
archivo. Vale la pena mirar el código fuente de Flycast
(`/home/tortita/Coding/flycast`, ya tenemos un checkout local con
cambios propios de §9.10) para ver qué backends de renderizado soporta
además de OpenGL con ventana.

### 10.11 Ítem 13 (Bloque 2): jumping E + normales de Hop/Fast Hop — CERRADO, con un gotcha real de performance

Pedido: completar jumping E para los 4 tipos de salto, y los jumping
normals (LP/LK/HP/HK) de Hop/Fast Hop (Normal jump y High Jump ya
estaban cerrados, §8.20/8.21).

**Gotcha real encontrado primero**: el intérprete se puso notablemente
**más lento** en algún punto de esta sesión larga — un `HAT:UP` corto
(tap de Hop) que antes se resolvía en menos de 1s real tardó **~2-4s
reales** en completar su ciclo `8→14→23→0` esta vez. El primer método
de detección (`while ... if a==14: break`, sondeando cada 30-50ms)
dejó de funcionar de forma confiable con este intérprete más lento —
paradójicamente, sondear más rápido no ayuda: cada `interrupt()`/
`cont()` tiene costo, y sondear en loop apretado le resta tiempo real
de ejecución al emulador en vez de ganarlo. **Se volvió al método de
delay fijo** (mandar el input, esperar un tiempo real fijo determinado
a prueba y error, mandar el botón) — mismo patrón que ya usaban los
scripts viejos de rondas anteriores, más robusto que el polling
condicional bajo este intérprete más lento. `refill_all()` en cada
poll también se sacó del loop (sólo una vez al principio/final) — por
las mismas 16 escrituras de memoria de costo por llamada.

**Resultados — jumping normals de Hop y Fast Hop, set completo**
(mismo patrón de espaciado de 3 ya visto en Normal jump/100,103,106,109
y High Jump/136,139,142,145):

| Tipo | LP | LK | HP | HK |
|---|---|---|---|---|
| Hop | **112** | **115** | **118** | **121** |
| Fast hop | **125** | **128** | **131** | **134** |

**Resultados — jumping E, los 4 tipos**:

| Tipo de salto | actionID (E) |
|---|---|
| Hop | **164** |
| Fast hop | **165** |
| Normal jump | **161** |
| High Jump | **161** (mismo valor que Normal jump) |

**Nota sobre Normal jump y High Jump compartiendo `161`**: a diferencia
de los 4 botones normales (que sí dan valores distintos por tipo de
salto), jumping E dio el mismo actionID para ambos. No es
necesariamente un error — Hop/Fast hop (saltos cortos) tienen cada uno
su propio valor de E (164/165, consecutivos entre sí), mientras que
Normal jump/High Jump (saltos "grandes") podrían compartir la misma
categoría de E — patrón plausible, coherente con el aterrizaje
compartido ya visto (23 para Hop/Normal/High Jump). No se investigó
más a fondo si es real o casualidad de timing.

**Con esto, el Bloque 2 completo del plan de retomado queda cerrado**
(ítems 6-13, cada uno con su resultado documentado — algunos cerrados
limpio, otros con hallazgos parciales/pendientes anotados: Quick Shift
§10.3, Pluviose §10.4, Germinal §10.5/10.6, Sans-Culottes sin carga
sigue pendiente igual que Germinal, cancel 2-hit §10.7, flag `+0x4b2`
§10.8, Brumaire §10.9, jumping E/Hop/Fast Hop acá).

### 10.12 Ítem 15 (Bloque 3): Objetivo C (input buffer) — arrancado por primera vez, avance real con breakpoints reales

Pedido del usuario: qué del Bloque 3 se puede hacer rápido. Se eligió
el Objetivo C (buffer de input) — nunca empezado, con un candidato ya
conocido de una sesión de desensamblado estático vieja
(`disassembly_analysis.md` §7): `read_input @ 0x8C01BAE0`, encontrado
originalmente en el contexto del handler de menú Game Settings
(`0x8C022654`). El plan original (§2.1 de este doc) decía
explícitamente **"Flycast GDB stub — NO sirve para esto... breakpoints
en un PC conocido sí, pero no watchpoints"** y recomendaba MAME en su
lugar — **ya no aplica**: los breakpoints de software estándar SIEMPRE
funcionaron en Flycast (nunca fueron el problema, sólo los watchpoints
lo eran, y ya se resolvió en §9.10 con el parche propio).

**Confirmado: `read_input` se usa también en gameplay, no sólo en
menús.** Breakpoint (`Z0`) en `0x8C01BAE0` durante una pelea activa —
disparó casi al instante. El `PR` (return address) al momento del hit
fue `0x8c04dac6`, un call site **distinto** al de los menús
(`0x8c022658`) — confirma que es una función compartida, reusada desde
al menos dos contextos distintos del juego.

**Single-stepping dentro de la función** (clasificando opcodes a mano —
`0x2xx0/0x2xx1/0x2xx2` = `MOV.B/W/L Rm,@Rn`, sin desensamblador
completo, sólo lo necesario para detectar stores): la función llama a
una sub-rutina compartida en `0x8C031F78` (la misma que aparece como
"init" en el handler de menú Game Settings — otra confirmación de que
es código de bajo nivel realmente compartido) y, **antes de retornar,
hace un solo store real dentro de su propio cuerpo**: `MOV.L R1,@R2` en
`0x8C01BB1C`.

**Con breakpoint puesto exacto en ese store**: `R2 = 0x8C188E00`
(coincide EXACTO con `R5` visto en el primer hit — es el puntero que el
caller le pasa a `read_input` como argumento, no una dirección fija
hardcodeada dentro de la función) y `R1 = 1` (el valor guardado). Esto
es un **struct/buffer real pasado por el caller**, no una variable de
stack temporal — candidato genuino para ser (parte de) "el input
buffer" que pedía el Objetivo C original.

**Estado: avance real, no cerrado del todo.** Lo que falta para
terminar de resolver el Objetivo C: (a) el valor guardado (`1`) parece
un flag de estado simple, no la máscara de botones completa — hace
falta ver si hay más stores *después* de este punto en la ejecución (no
se siguió el trace más allá del `RTS` de `read_input`) o revisar el
resto del struct en `0x8C188E00` (offsets +4, +8...) para encontrar
dónde vive el estado de botones real; (b) `0x8C188E00` podría ser
específico de este call site (`0x8c04dac6`) — no se confirmó si el
handler de menú usa la misma dirección o una distinta al llamar desde
`0x8c022658`; (c) no se investigó qué hace el *caller* (`0x8c04dac6`)
con el resultado después de que `read_input` retorna — ahí probablemente
esté la lógica de reconocimiento de motion inputs (QCF, etc.) que sería
el verdadero valor práctico de cerrar este objetivo (entender por qué
tantos motion inputs esta sesión fallaron por timing).

**Reusable para la próxima**: `gdb_client.py` ganó
`insert_breakpoint(addr)`/`remove_breakpoint(addr)` (paquetes `Z0`/`z0`,
breakpoints de software estándar — funcionan nativos en `flycast-gdb`
sin necesitar el parche de watchpoints) — junto con `step()` y
`read_regs()` ya existentes de §9.10/9.11, da todo lo necesario para
seguir tirando del hilo del Objetivo C sin volver a Ghidra/MAME.

### 10.13 Siguiendo el hilo del caller — probable conclusión: `read_input` es un poller genérico de UI, no el buffer de motion inputs del motor de pelea

Pedido del usuario: seguir tirando del hilo, mirar qué hace el *caller*
de `read_input` con el resultado.

**Primer intento fallido**: breakpoint puesto en la dirección de
retorno exacta capturada la vez anterior (`0x8c04dac6`) — nunca
disparó en 10s. **Confirma algo importante**: `read_input` tiene
**múltiples call sites distintos** que se usan en momentos diferentes,
no un único punto fijo — hay que volver a romper en la función misma
(`0x8C01BAE0`) cada vez y leer `PR` fresco, no asumir que el call site
anterior se repite.

**Segundo intento, call site nuevo (`0x8c0324a4`)**: mismo patrón de
store interno ya visto (`MOV.L R1,@R2` en `0x8C01BB1C`), esta vez con
`R2=0x8C188DFC` (4 bytes antes del `0x8C188E00` visto la primera vez —
refuerza la idea de un array de structs pequeños por-algo, contiguos).
Con dos `step()` más tras el segundo `RTS` se llegó al caller real en
`0x8C0324A4`.

**Lo que hace el caller — el mismo patrón que ya aparecía en el
desensamblado viejo de menús**: literalmente lo primero que hace es
`CMP/EQ #0x2,R0` seguido de `BF` — **exactamente la misma comparación
`resultado==2` que ya estaba documentada para el handler de menú Game
Settings** (`disassembly_analysis.md` §4.1,
`H'8c02265e: cmp/eq H'02, R0`). Con `R0=1` (no 2), toma la rama `BF`
hacia otra función (`0x8C04BC76`) que vuelve a llamar a la misma
sub-rutina compartida `0x8C031F78`/`0x8C031F8A` (la que ya apareció dos
veces antes, en el propio `read_input` y en el handler de menú), hace
chequeos `CMP/EQ #0xFF,R0` (patrón típico de "valor sin setear/
inválido") y termina en un store condicional.

**Conclusión honesta, probable pero no 100% cerrada**: la reaparición
del mismo chequeo `==2` en un contexto de gameplay activo, más la misma
sub-rutina compartida `0x8C031F78` reusada en ambos casos, sugiere
fuertemente que `read_input @ 0x8C01BAE0` **no es el buffer de motion
inputs del motor de pelea** (QCF/HCF/secuencias de botones) — es un
**poller genérico de nivel más bajo**, probablemente compartido entre
UI de menús y algún chequeo de fondo durante el match (candidato más
plausible: "¿se apretó START para pausar?", que el juego
necesariamente tiene que sondear incluso en medio de una pelea). El
sistema que realmente decodifica y bufferea los inputs de lucha
(walk/jump/ataques/motions) es casi seguro **un sistema separado, sin
tocar todavía** — este hilo específico (`read_input`) probablemente no
lleva ahí.

**Valor real de lo hecho igual**: quedó demostrado, con herramienta
propia y reproducible (`insert_breakpoint`/`step`/`read_regs` sobre
`flycast-gdb`), un método completo para seguir cualquier cadena de
llamadas SH-4 desde un punto conocido hasta ver qué hace con el
resultado — reusable para el día que se identifique la función correcta
(candidato para buscarla: algo que lea el estado del pad **cada
frame**, no condicionalmente como este poller, y que alimente un
buffer circular de varios frames de profundidad — la firma esperada de
cualquier sistema de reconocimiento de motion inputs).

## 11. Cierre de sesión 2026-08-22 (continuación) — resumen completo y checklist de retomado

Sesión larga arrancada retomando la investigación de física de salto
(§9.8 en adelante), pasando por infraestructura nueva de watchpoints,
Bloque 1 y Bloque 2 completos del plan, y terminando en Objetivo C.
Cerrada a pedido del usuario ("dejalo anotado y pasemos a otra cosa").

### Infraestructura nueva, la más valiosa para reusar

- **`scripts/locate_uni_sections_live.py`**: deriva las direcciones RAM
  de Sec1-18 de cualquier personaje cargado, sin direcciones fijas
  (ancla en `player+0x200`) — reemplaza al `scan_player_ptrs.py` viejo,
  que dependía de un framecap que ya no existe (§9.9).
- **Watchpoints de lectura reales en Flycast** (§9.10): el protocolo
  GDB estándar (`Z2`/`Z3`/`Z4`) estaba declarado pero nunca implementado
  en el server de Flycast — se implementó de cero (`debug_agent.h`,
  `gdb_server.cpp/.h`, `sh4_mem.cpp` en
  `/home/tortita/Coding/flycast`, **cambios locales sin commitear**).
  `flycast-debugger/flycast-gdb` es ahora esa build parcheada — no
  perder el checkout ni resetearlo sin revisar `git diff` primero. Si
  hace falta recompilar: `cmake -DENABLE_GDB_SERVER=ON .` en `build/`
  + `make -j12 flycast` + copiar el binario.
- **`scripts/gdb_client.py` ganó**: `insert_read_watch`/
  `remove_read_watch` (watchpoints, `Z3`/`z3`, len = 1 dígito decimal,
  máx 9B), `wait_stop` (bloquea por la próxima notificación async sin
  mandar `c` de nuevo), `step` (single-step síncrono — necesario para
  pasar un watch hit sin que se re-dispare para siempre, el bug real de
  §9.11), `read_regs`/`read_pc` (paquete `g`), `insert_breakpoint`/
  `remove_breakpoint` (`Z0`/`z0`, breakpoints de software estándar, ya
  soportados nativos).
- **Teletransporte de personajes por memoria** (`+0x000` + los 4
  espejos `+0x00A/+0x00E/+0x012/+0x03C`) como alternativa a caminar
  para acercar personajes — más rápido y evita el bug de drift de
  posición-compartida (§10.3) que hizo caminar poco confiable esta
  sesión.

### Hallazgos técnicos cerrados

- **Sec12/Sec2 y la física de salto**: no se encontró la fuente de la
  diferencia de altura de salto por-personaje ni en el archivo `.UNI`
  (§9.8) ni en RAM vía watchpoints (§9.10-9.12, negativo en mid-fight,
  round-transition ×2, y cold-boot completo desde character select).
  El único campo per-personaje candidato (Sec12+0x04) resultó no leerse
  nunca vía CPU en ninguna ventana probada — sigue abierta la
  posibilidad de DMA/memcpy (no cubierto por el watch) o de que la
  física esté hardcodeada por-personaje en el ejecutable.
- **offX/draw_y conectados en el visor** (§10.1) — Bloque 1 ítems 1-2.
  Validado a nivel de datos (no hay browser headless con JS async en
  este entorno para un screenshot real).
- **Bloque 2 completo** (§10.3-10.11): Pluviose cerrado (194), cancel
  Standing close LK→Messidor cerrado con 2 hits reales confirmados
  (HP real, sin refill), flag `+0x4b2` descartado (era ruido) con
  `+0x314`-`+0x31C` como señal real encontrada en su lugar, Brumaire
  confirmado que SÍ conecta contra hitstun (opuesto a Vendemiaire),
  jumping E + normales de Hop/Fast Hop completos. Quick Shift, Germinal
  y Sans-Culottes "sin carga" quedan con hallazgos parciales pero sin
  cerrar (ver pendientes abajo).
- **Objetivo C (input buffer)** arrancado por primera vez (§10.12-10.13)
  — probable conclusión: `read_input @ 0x8C01BAE0` es un poller
  genérico de UI, no el buffer de motion inputs del motor de pelea.
  Método de seguimiento de calls SH-4 (`insert_breakpoint`+`step`+
  `read_regs`) queda demostrado y reusable para cuando aparezca un
  candidato mejor.

### Correcciones a hallazgos viejos

- `formato_UNI_animaciones.md` §9: Floreal/Prairial en §9.4 de este doc
  tenían el mismo tipo de error nombre↔animID ya corregido en otros
  lados, Y la velocidad real leída con el modelo v2 actual es
  `+2048`/`-2560`, no `±262` (§10.2) — la fila vieja de §9.4 queda
  desactualizada, no se llegó a reescribir ahí mismo.
- `uni_ram_analysis.md`: el modelo "carga verbatim" sigue siendo
  correcto para Sec1-18 (no sólo Sec10/19 que ya se sabían rotas), pero
  **ninguna dirección absoluta es estable entre boots** — ni las
  secciones ni la Character Descriptor Table (§9.9). Sólo el layout
  relativo (offsets) es confiable.

### Pendientes concretos para la próxima sesión

1. **Quick Shift**: repetir con setup controlado que garantice el golpe
   conectando antes del AC/BD (§10.3).
2. **Germinal y Sans-Culottes "sin carga"**: probar como cancel de un
   command-normal en curso (Floreal/Prairial), no como input suelto
   desde neutral — mismo ajuste para ambos (§10.5/10.6).
3. **Escala de velocidad del visor** (Bloque 1 ítem 3): repetir con
   muestreo a máxima frecuencia (sin `time.sleep` entre samples) +
   ajuste lineal X vs. `+0x29C`, no dos sumas con descarte (§10.2).
   Bloquea los ítems 4-5 del visor.
4. **`+0x314`-`+0x31C`** (candidato real de flag de cancel, §10.8): sin
   decodificar qué significa cada uno de los 7 bytes.
5. **Objetivo C**: encontrar el sistema real de buffer de motion
   inputs — `read_input` probablemente no es (§10.13).
6. Bloque 3 ítems 16-19 (Sección 18 sub-tablas, Secciones 1/3/17,
   tercer personaje para física de salto, desensamblado del ejecutable
   para ir más allá de Sec12) — ninguno es rápido, requieren sesión
   dedicada.
7. **Grabación de video**: pedido del usuario, no viable en Wayland sin
   herramientas nuevas (§10.10) — la idea de correr Flycast headless
   con captura propia queda como investigación futura, no arrancada.

### Estado del entorno al cierre (actualizado — cierre real pedido por el usuario)

**Todo el entorno de debugging en vivo fue apagado a pedido explícito
del usuario** (`flycast-gdb`, `virtual_pad_daemon.py` P1/P2,
`reporter_service.py` — los tres matados, confirmado con `ps aux` que
no queda nada corriendo). Para retomar, usar el checklist de arranque
de más arriba en este mismo documento (🔖 PLAN DE RETOMADO). La build
parcheada de watchpoints sigue en
`/home/tortita/flycast-debugger/flycast-gdb`, lista para relanzar sin
recompilar. Direcciones de siempre válidas (`Ash=0x8C196D3C`,
`Oswald=0x8C19978C`, `playerTablePtr=0x8C217FD0`) — re-derivar con
`find_active_players.py` de todos modos al retomar, nunca asumir.

**El webapp del visor sí quedó corriendo, a propósito** (pedido
explícito del usuario de dejarlo "mejorado" y accesible):
`python3 src/uni_editor.py fs_extracted` relanzado limpio (proceso
nuevo, no el que venía de antes de los cambios de §10.1) en
`http://127.0.0.1:8272/anims` — confirmado sirviendo `offX`/`draw_y`
correctamente vía `curl` antes de cerrar la sesión. Si hace falta
matarlo: `pkill -f "uni_editor.py"`.

## 12. `make webapp-dev` — `uv` faltante, host 0.0.0.0, error 500 (DB sin construir), y nombres de movidas para todo el roster

Sesión corta de seguimiento, ya con el debugging en vivo cerrado.

**`uv` no encontrado**: estaba instalado, pero bajo
`/home/tortita/bebito_tortita/.local/bin/uv` — un sshfs de otro server
montado en ese punto, no el `$HOME` real del usuario. Se instaló de
cero con el instalador oficial (`curl -LsSf https://astral.sh/uv/install.sh | sh`),
quedando en `/home/tortita/.local/bin/uv` (ya en el `PATH` de login —
si una terminal ya abierta no lo encuentra, es el `PATH` cacheado, abrir
una nueva o `hash -r`).

**Host 0.0.0.0**: `Makefile` (raíz del repo, no hay uno separado en
`webapp/`) — agregado `WEBAPP_HOST ?= 0.0.0.0` al lado de
`WEBAPP_PORT` ya existente, pasado a `uvicorn --host`. Accesible por LAN
(`192.168.1.42:8273`) y Tailscale (`100.123.150.66:8273`).

**Error 500 en `/api/characters`**: la base SQLite
(`data/kofxi.db`) nunca se había construido —
`sqlite3.OperationalError: no such table: characters`. `make webapp-db`
la arma (~92s, ETL completo de los 46 `.UNI` en `fs_extracted/` → 40
personajes jugables). **Gotcha repetido varias veces esta sub-sesión**:
`uvicorn --reload` sólo recarga por cambios de código Python — si se
reconstruye la DB (o cualquier archivo de datos) hay que **matar y
relanzar el proceso a mano**, el reload automático no alcanza a
reconectar. Además el `pkill -f "uvicorn kofxi_web"` no siempre mata al
proceso real (el reloader de `--reload` a veces queda con otro patrón
de cmdline) — verificar con `lsof -i :8273` y matar por PID si hace
falta.

**Nombres de movidas para todo el roster**: el usuario notó que el
mapping de nombres reales (Messidor, Floreal, etc., de toda la sesión
de debugging en vivo) sólo estaba cargado para Ash. Investigado:
`webapp/kofxi_web/api/routes.py` → `repositories/queries.py`
(`list_actions`, ya hacía `LEFT JOIN move_names`) → frontend
(`webapp/static/anims.html`, ya renderizaba `a.name`/`a.input_notation`
si estaban presentes) — **todo el pipeline ya estaba conectado de
punta a punta**, sólo faltaban los datos: la semilla
`ACTION_LABELS` en `webapp/kofxi_web/etl/extractors.py` tenía 7
entradas viejas y genéricas.

Reescrita como dos diccionarios: **`COMMON_ACTION_LABELS`** (normales
de pie/agachados, Standing E genérico, throw básico genérico, tag
out/saving shift, los 4 tipos de salto + sus jumping normals + jumping
E, reacciones de hitstun/agarre — 50 entradas) aplicado a **los 40
personajes**, y **`ACTION_LABELS`** (overrides con nombre propio por
personaje — sólo Ash poblado, 13 entradas: Messidor, Floreal, Prairial,
Ventose, Nivose, Vendemiaire, Thermidor, Pluviose, Sans-Culottes,
Brumaire). El merge pasa por personaje en el loop de la ETL
(`merged = {**COMMON_ACTION_LABELS, **ACTION_LABELS.get(char_index, {})}`).

**Salvedad honesta, para no perderla**: `COMMON_ACTION_LABELS` está
extrapolado del modelo de "máquina de estados compartida" ya
confirmado en runtime para actionIDs bajos (Sec5, §3.5 de
`formato_UNI_animaciones.md`, verificado 142/142 en Ash/Oswald/Shen
Woo) — pero la extensión específica a normales/saltos/tag/throw básico
para **los 40 personajes** no se verificó uno por uno en runtime, sólo
para Ash. Si algún personaje tiene una máquina de estados distinta en
ese rango (poco probable pero no descartado), su `move_names` va a
quedar mal etiquetado silenciosamente — nadie lo va a notar salvo que
alguien compare contra runtime real de ese personaje específico.
`total move_names = 2013` (63 Ash + 50×39 resto).

### 12.1 `COMMON_ACTION_LABELS` verificado en vivo contra Benimaru — confirmado

Pedido del usuario: no confiar en la extrapolación de §12 a ciegas,
verificarla contra un personaje real. Se relanzó el entorno de cero
(`SavestateSlot=3`, Malin/Benimaru) para probar.

**Gotcha nuevo encontrado en el camino**: al lanzar
`virtual_pad_daemon.py P1` y `P2` como dos comandos de background
separados, el **orden de creación de los dispositivos uinput no está
garantizado** — esta vez SDL enumeró **"KOF Virtual Pad P2" en el
puerto 0** (jugador 1 en el juego) y **"P1" en el puerto 1** (jugador
2), al revés de lo normal (confirmado en el log de Flycast: `SDL:
Opened joystick 0 on port 0: 'KOF Virtual Pad P2'`). Resultado: mandar
inputs al socket `P2` no movía a Benimaru (que sí es P2 en el juego)
— hubo que mandarlos al socket `P1` para controlarlo. **No es
determinista entre boots** — antes de asumir qué socket controla a
quién, revisar
`grep -i "opened joystick" /tmp/flycast_*.log` (o el log que corresponda)
en vez de asumir `P1=puerto0`.

**Resultado — todo lo probado coincidió exacto con
`COMMON_ACTION_LABELS`**:

| Movida | Predicho | Visto en Benimaru |
|---|---|---|
| Standing LP/LK/HP/HK | 89/92/95/98 | 89/92/95/98 ✓ |
| Crouching LP/LK/HP/HK | 90/93/96/99 | 90/93/96/99 ✓ |
| Normal jump (aire) | 11 | 11 ✓ |
| Hop (aire) | 14 | 14 ✓ |
| Aterrizaje (Hop/Normal/High) | 23 | 23 ✓ (en ambos saltos probados) |

8 normales + 3 estados de salto, los 11 exactos. **La extrapolación de
§12 queda confirmada, al menos para esta muestra** — no se probó el
resto de las 50 entradas comunes (Fast hop/High Jump, jumping normals,
Tag Out/Saving Shift, throw básico, reacciones de hitstun/agarre) ni
otro personaje además de Benimaru, así que sigue sin ser una
verificación al 100% de las 40×50 filas, pero la muestra probada da
confianza alta en el modelo. Entorno relanzado y vuelto a apagar
después de la verificación (mismo checklist que siempre).

### 12.2 Tag Out/Fast hop verificados, y descubrimiento de 4 mecánicas nuevas nunca tocadas (dash, backstep, roll, backroll)

Pedido del usuario: seguir verificando (Tag Out, Fast hop) y, de paso,
investigar mecánicas del FAQ nunca tocadas — run/dash, backstep, roll y
backroll — más su efecto en la distancia.

**Gotcha de proceso nuevo, real**: al relanzar `virtual_pad_daemon.py`
P1 y P2 como comandos de background separados sin matar bien los
anteriores, quedaron **4 daemons corriendo en simultáneo** (2 pares),
generando 4 joysticks virtuales y aumentando la ambigüedad de puertos
de §12.1. Hubo que matar todo por PID y relanzar un solo par limpio
antes de poder confiar en ningún resultado. **El orden P1/P2↔puerto
tampoco es determinista entre boots** (confirmado otra vez, ver
§12.1) — siempre chequear
`grep -i "opened joystick" /tmp/flycast_*.log` después de cada
relanzamiento, no asumir.

**Tag Out en Benimaru — confirmado limpio**: `66→67→87`, exacto como
predecía `COMMON_ACTION_LABELS`. Truco de timing: mandar AC (LP+HP)
como `down/down/sleep/up/up` vía `pad.py` (subprocess, un proceso por
comando) **no** logra la simultaneidad real por el overhead de arranque
de cada llamada — sólo funcionó con `pad_seq.py` (conexión persistente,
sin ese overhead). Mismo patrón, dos veces seguidas, para Emergency
Evade más abajo.

**Fast hop en Benimaru — resultado confuso, sin resolver del todo**:
el mismo motion que da `9→18→24` en Ash (`DOWNRIGHT→DOWNLEFT→UPRIGHT`,
direcciones de pantalla/joystick literales, no relativas al facing)
dio en Benimaru **`10→19→25`** — toda la familia desplazada +1. Un
segundo intento con las direcciones "espejadas" a mano
(`DOWNLEFT→DOWNRIGHT→UPLEFT`, razonando que Benimaru mira para la
izquierda) **no** dio un fast hop limpio (sólo un blip a `6` y vuelta a
idle) — lo cual es un poco contradictorio, porque los inputs de
joystick deberían ser siempre literales/de pantalla (el juego traduce
"adelante/atrás" según el facing internamente, no debería hacer falta
espejar a mano). **No se resolvió por qué la familia cambia** — queda
abierta la pregunta de si `10/19/25` es simplemente "Fast hop, variante
según el ángulo exacto de entrada" (coherente con el hallazgo ya viejo
de §8.15 de que el ángulo separa familias de actionID) en vez de un
error. Pendiente para la próxima: repetir con varias direcciones
finales (`UP` puro, `UPLEFT`, `UPRIGHT`) y ver si sólo una da la familia
"neutral" 9/18/24 en Benimaru también, o si genuinamente ese personaje
usa otro rango.

**Cuatro mecánicas nuevas, nunca antes tocadas en este proyecto,
confirmadas limpias con desplazamiento real medido** (todas contra
Benimaru, facing confirmado `0x0` = mira a la izquierda vs. Malin
`0x2` = mira a la derecha — verificado leyendo el byte de facing en vez
de asumir, dado el lío de Fast hop):

| Mecánica | Input (FAQ) | actionID | Δ posición medido |
|---|---|---|---|
| Forward dash / run | tap F,F(hold) | 29 (arranque) → 30 (corriendo) | 1187→1015 en ~1.4s (rápido) |
| Backstep | tap B,B | 35 | 999→1156 en ~1.6s |
| Emergency Evade (roll adelante) | AB (LP+LK) | 27 | 1186→1062 en ~1.7s |
| Emergency Evade (backroll) | B+AB | 28 | 1026→1098 (parcial, cortado) |

**Sobre "dash + roll" y la velocidad del archivo** (lo que pedía el
usuario estudiar): barrido rápido de velocidad en Sec10 para las 5
animaciones involucradas (vía la API del webapp, personaje Benimaru
id=5) — **sólo la fase "corriendo" del dash (animID 37, actionID 30)
tiene datos de velocidad en el archivo** (`vel=1504`, `dur=4`). Roll
adelante/atrás (animID 42/45), backstep (animID 39) y el arranque del
dash (animID 36) **no tienen ningún bloque de velocidad** — mismo
patrón exacto ya encontrado para la física de salto (§9.2): el
desplazamiento vive hardcodeado en el motor/ejecutable para esos casos,
no en el `.UNI`. Sólo el dash sostenido es simulable desde el archivo
solo, igual que Walk fwd/back.

**Agregado a `COMMON_ACTION_LABELS`** (`webapp/kofxi_web/etl/extractors.py`):
las 5 entradas de esta tabla (27/28/29/30/35), DB reconstruida y
servidor reiniciado — confirmado sirviendo los nombres nuevos vía
`/api/characters/5/actions`. Entorno de debugging apagado de nuevo al
cerrar esta verificación (mismo checklist de siempre); el webapp queda
corriendo.

### 12.3 ¿Normales/roll durante el dash? Y el timing real del double-tap — hallazgo metodológico grande, resultado del mecanismo sin cerrar

Pregunta del usuario: ¿probaste si el roll corriendo influye en algo?
¿qué pasaría con los normales corriendo? Después, en medio de la
investigación, aportó un dato clave: el dash es
"adelante-neutro-adelante(sostenido)" y **el neutro del medio no puede
durar más de unos pocos frames** (usuario estimó ~4, pidió
confirmarlo).

**Hallazgo metodológico grande: `pad_seq.py` no puede reproducir el
double-tap del dash de forma confiable — `pad.py` (subprocess, un
proceso nuevo por comando) sí.** Múltiples intentos con `pad_seq`
(conexión persistente, sin el overhead de arranque de un proceso
Python) con gaps de 0.02-0.06s dieron **walk** (actionID 1), nunca
dash, de forma repetida — incluso replicando exactamente el mismo
patrón que sí había funcionado una vez en §12.2. Cambiando a `pad.py`
(mismo patrón lógico, pero con el overhead natural de ~50-100ms de
arrancar un proceso nuevo por comando) el dash **sí** salió limpio
(`29→30`, con desplazamiento real). Esto es contraintuitivo — uno
esperaría que la conexión *más rápida y precisa* (`pad_seq`) fuera
mejor para timings ajustados, no peor. Sin diagnosticar la causa raíz
todavía; candidatos: (a) algún problema de *flush*/orden de eventos en
`virtual_pad_daemon.py` cuando se mandan comandos muy seguidos por el
mismo socket sin que el daemon llegue a procesarlos como eventos
`uinput` separados con su propio `SYN_REPORT`, (b) el juego necesita
ver el `NEUTRAL` sostenido por al menos un frame de verdad, y el
overhead de `pad.py` — aunque no controlado — casualmente da eso más
seguido que los sleeps cortos exactos de `pad_seq`.

**Barrido del gap neutral, vía `pad_seq` (para tener control preciso
del número), buscando el umbral que pedía el usuario**: **no salió un
umbral limpio** — el resultado alterna sin relación monótona con la
duración del gap (`0.000s→falla, 0.015s→dash, 0.090s→falla,
0.120s→dash, 0.150s→falla, 0.200s→dash`). Esto es coherente con que
exista una ventana real de pocos cuadros (como decía el usuario) — pero
mi control de timing es por **wall-clock de Python**, no por cuadro de
juego real, así que el número exacto de frames que efectivamente pasan
en cada "gap" nominal varía por jitter del intérprete/red, no es
1:1 con el valor que mando. **No se pudo confirmar el número exacto de
frames** (el ~4 que estimaba el usuario queda como hipótesis
razonable, no verificada) — para sacarlo con precisión haría falta
instrumentación sincronizada a frame real (ej. single-step del
intérprete o leer un contador de frame en vivo mientras se manda cada
mitad del input), no sondear con sleeps de Python.

**Normal (LP) durante intento de dash**: resultado ambiguo, sin
confirmar. Un intento dio **actionID 88** (sostenido ~1.4s, sin
desplazamiento) — **distinto** de la Standing LP normal de Benimaru
(89, ya confirmada) — pero el chequeo de "¿llegamos a 30 antes de
apretar LP?" dio negativo en ese mismo intento, así que no está claro
si `88` es una reacción real a "LP durante el arranque del dash (29)"
o simplemente la Standing LP genérica de Benimaru en alguna variante no
identificada todavía (no está en `COMMON_ACTION_LABELS` ni es un
override de Ash). **No confirmado, necesita repetirse con el timing de
`pad.py` ya validado y una confirmación limpia de estar en 29/30 antes
de atacar.**

**Roll (AB) durante intento de dash**: mismo problema — dio **actionID
184** (sostenido), pero otra vez sin confirmación limpia de haber
llegado a 30 antes del AB. `184` es el slot de Messidor en Ash, pero
para Benimaru no tiene entrada en `move_names` — sin identificar qué
es. **Tampoco confirmado.**

**Pendiente concreto para la próxima**: repetir ambos (LP y AB durante
dash) usando el método de `pad.py` ya validado como confiable para el
dash, con una confirmación limpia (polling normal, no apretado) de
haber llegado a `30` antes de mandar el segundo input — y, si hay
tiempo, investigar la causa raíz de por qué `pad_seq` falla
específicamente para este double-tap (podría estar afectando otros
motion inputs de la sesión que se dieron por "flaky" sin más
explicación, como Fast Hop o Sans-Culottes).

### 12.4 Intento de timing sincronizado a frame real vía `+0x29C` — descartado, el campo no se comporta como está documentado

Pedido del usuario: dado que el intérprete no corre a fullspeed,
investigar si hay un contador de frames legible por memoria para
sincronizar el envío de inputs a frames reales del juego en vez de
wall-clock de Python.

**Idea, razonable en el papel**: usar `player+0x29C` (ya documentado
como "frame timer de estado", sube 1 por frame, resetea al cambiar
`actionID` — `formato_UNI_animaciones.md` §6) como reloj: mandar un
input, sondear `+0x29C` hasta que **cambie** N veces (confirma N
frames reales transcurridos, sin importar la velocidad del intérprete
en ese momento), recién ahí mandar el siguiente input. Implementado en
`scripts/frame_wait.py` (`wait_frames(client, player_base, n_frames)`,
reusable).

**Resultado: el campo no se comporta como documentado, descartado por
ahora.** Medición limpia (Benimaru quieto en idle, `actionID`
constante en `0`, sin ningún input de por medio, sólo leyendo
`+0x29C` cada 0.3s reales): **sube ~144 unidades por muestra** —
`~480/segundo`, casi **8× más rápido** que los 60fps que predice "sube
1 por frame visual". Peor: en un intento anterior (con input real de
por medio, mismo campo, mismo personaje) **no se detectó ni un solo
cambio en 6 segundos completos** — directamente contradictorio con la
medición limpia. No se investigó a fondo la causa de la discrepancia
(hipótesis sin confirmar: podría ser un contador ligado a ciclos de
CPU o a `SH4_TIMESLICE` del intérprete — ver `sh4_interpreter.cpp`,
`ctx->cycle_counter += SH4_TIMESLICE` — en vez de a frames visuales de
verdad, lo que explicaría una tasa mucho más alta y variable; o el
campo simplemente no es lo que dice la documentación vieja).

**Conclusión honesta**: no confiar en `+0x29C` como reloj de frame
real hasta entender mejor qué mide exactamente — usarlo así ahora
mismo sería peor que el wall-clock que se quería reemplazar (al menos
el wall-clock es predecible en su propia unidad, esto no). **Pendiente
para la próxima**, dos caminos alternativos si se quiere retomar esta
idea: (a) investigar qué es realmente `+0x29C` antes de confiar en él
de nuevo (comparar su tasa contra algo con frecuencia conocida, ej. el
propio `TIMER_ADDRS` del combate que sí decrementa en tiempo real
real), o (b) ir directo al plan B ya propuesto (breakpoint en el
handler de VBlank de Naomi/Atomiswave — genérico de la plataforma, no
específico de KOF XI — para avanzar frame por frame de verdad con
`cont()`+`wait_stop()`, en vez de confiar en ningún contador leído por
polling).

**Repetición con muestreo fino (corrección del usuario: "0.3 segundos
es mucho tiempo, hazlo cada 10ms")**: se rearmó el entorno desde cero
(daemons + `flycast-gdb` en `SavestateSlot=3`, se confirmó el mapeo de
puerto normal en el log) y se repitió con intervalo objetivo de 10ms
(el real terminó siendo ~200ms por el overhead del protocolo GDB en
cada `interrupt()`/`cont()`):

- **Idle puro, sin input, 40 muestras en 8s**: `+0x29C` **congelado
  en 404** todo el tiempo. Contradice tanto la medición de "sube
  ~480/s" como la hipótesis de que mide algo que avanza solo.
- **Con `HAT:LEFT` sostenido vía `PadSeq('P2')`, 30 muestras en
  ~7.2s (~20ms objetivo)**: `+0x29C`, `actionID` **y la posición X**
  quedaron los tres completamente estáticos (404→404, act=0, x=928)
  durante toda la ventana. Es decir, en esta repetición el input de
  caminar ni siquiera llegó a registrarse en el juego — no es sólo el
  contador el que no se mueve, el personaje tampoco caminó. Se
  revisó `/tmp/pad_p2.log` y sí muestra el comando `HAT:LEFT`
  recibido por el daemon (`cmd: HAT:LEFT`), así que el comando llegó
  al socket; no se determinó por qué no tuvo efecto en el juego esta
  vez (mismo patrón de flakiness de inputs ya documentado en otras
  partes de la sesión — dash vía `pad_seq`).

**Cierre de este sub-hilo**: se decidió no seguir persiguiendo
`+0x29C` esta sesión — tres mediciones limpias, tres resultados
incompatibles entre sí (congelado / ~480/s / sin cambios en 6s),
sumado a que el propio input de prueba falló en el último intento.
Cualquier retoma debe empezar por (a) o (b) arriba, no por más
muestreo con el método actual.

### 12.5 Plan (b) implementado: breakpoint real en VBlank en Flycast — funciona, y resuelve el timing del dash con datos reales

Pedido del usuario: probar primero la opción (b) de arriba — un
breakpoint en el handler de VBlank de la plataforma (genérico
Naomi/Atomiswave, no específico de KOF XI) para avanzar frame por
frame de verdad con `cont()`+`wait_stop()`, en vez de sondear ningún
contador leído por polling.

**Implementación**: en vez de buscar la dirección del ISR de VBlank
del juego en el ejecutable SH-4 (fragil, específico por juego/BIOS),
se enganchó directamente el punto host-side donde Flycast ya dispara
la interrupción real de VBlank — `core/hw/pvr/spg.cpp`, dentro de
`spg_line_sched()`, driven por el scheduler determinístico del SH4
(`sh4_sched_tick`/`sh4_sched_request`), no por reloj de pared. Parche
nuevo (además del de watchpoints de §9.10), todo en
`/home/tortita/Coding/flycast` (cambios locales sin commitear):

- `core/debug/gdb_server.h`/`.cpp`: `debugger::requestFrame()` (marca
  un flag `framePending`, no lanza excepción — seguro de llamar desde
  dentro de un callback del scheduler) y `debugger::debugFrame()`
  (si `framePending`, arma el paquete de stop-reply y hace
  `throw Stop()`, igual que `debugTrap()` pero **sin** el
  `Sh4cntx.pc -= 2` — ese rewind asume que se interrumpió una
  instrucción trampa, acá no aplica, el pc ya es una dirección válida
  de "dónde está el juego ahora mismo").
- `core/debug/debug_agent.h`: `DebugAgent::frameTrap()` — sólo
  `exception = SIGTRAP`, sin tocar pc.
- `core/hw/sh4/interpr/sh4_interpreter.cpp`: `debugger::debugFrame()`
  se llama en `UpdateSystem_INTC()`, **después** de que
  `sh4_sched_tick()` ya retornó — importante: `spg_line_sched()`
  devuelve el próximo delay al scheduler (`handle_cb()` en
  `sh4_sched.cpp` sólo re-arma el timer con ese valor de retorno
  *después* de que el callback vuelve normal); tirar la excepción
  *dentro* de `spg_line_sched()` antes de que retorne dejaría
  `vblank_schid` sin re-armar para siempre (VBlank se apaga después
  del primer hit). Por eso el diseño en dos pasos (flag + consumo en
  otro punto de la pila, ya fuera del callback).
- `core/hw/pvr/spg.cpp`: `debugger::requestFrame()` se llama en
  `spg_line_sched()`.

**Error real cometido y corregido en la misma sesión**: la primera
versión enganchó el hook en el bloque de **VBlank-IN**
(`SPG_VBLANK_INT.vblank_in_interrupt_line_number`,
`asic_RaiseInterrupt(holly_SCANINT1)`). Compilaba y paraba de forma
perfectamente estable (`cont_and_wait()` → siempre `S05`, sin fallos,
validado con `SPG_STATUS` real por MMIO —
`0xA05F810C`/`0x805F810C`/`0x005F810C` todas responden lo mismo,
`scanline`/`fieldnum`/`blank`/`vsync` con el layout de bits real de
`pvr_regs.h`, confirma que el hook dispara justo en la línea de
VBlank programada). Pero al usarlo para calibrar el gap de neutral del
dash (mandar `HAT:LEFT`→`NEUTRAL`→(N frames)→`HAT:LEFT`), **0 de 6
valores de N probados (1,2,3,4,6,8) dispararon el dash** — siempre
sólo caminar. La causa: el muestreo real del input de los pads
(`maple_vblank()`, lo que efectivamente actualiza lo que el juego lee
del controlador) ocurre en el bloque de **VBlank-OUT**
(`vblank_out_interrupt_line_number`), una scanline distinta a la de
VBlank-IN — mandar los comandos de pad sincronizados al evento
equivocado los desalineaba del momento real en que el juego los
muestrea. **Fix**: mover el hook al bloque de VBlank-OUT, justo
después de `maple_vblank()`. Recompilado, mismo resultado de
estabilidad (`S05` siempre), pero ahora sí.

**Resultado con el hook ya en VBlank-OUT — el dash queda
caracterizado con datos reales por primera vez esta sesión**: barrido
de gap de neutral (`HAT:LEFT` tap → `NEUTRAL` → N frames reales vía
`wait_frames()` → `HAT:LEFT` de nuevo, mirando si aparece `actionID`
29→30) contra Benimaru (`pad_seq.py`, `P1`, `SLOT_B=0x8C19978C`):

| gap (frames reales) | resultado |
|---|---|
| 1 | falla (sólo camina, act=1) |
| 2, 3, 4, 6, 8, 10, 12 | **dash confirmado limpio, 100% de las veces** (29→30) |
| 14, 16, 20, 25, 30 | falla (sólo camina) |

**Ventana real del "neutro" del dash: 2-12 frames reales** (el corte
exacto entre 12 y 14 no se afinó, no se probó 13) — más ancha que la
estimación del usuario ("no más de 4 frames", buen instinto de que
había un límite corto, el número exacto resultó mayor). Resultado
100% reproducible en 13 corridas limpias (6 del primer barrido + 7 del
segundo), cero ambigüedad — contraste total con toda la
inconsistencia de `+0x29C` y de `pad_seq` sin sincronizar a frame real
de antes en la sesión (§12.3).

**Nota sobre la unidad de "frame real"**: no se terminó de calibrar
con 100% de certeza que 1 disparo del hook == exactamente 1 frame
visual de 60Hz (un intento de calibrar contra `TIMER_ADDRS`
—`0x8C131E2C`, cuenta 99→0— dio ~182-183 disparos del hook por cada
decremento del timer, sin explicación clara: podría ser que ese byte
no decrementa a 1Hz real, o que hay un factor de campo/frame no
resuelto). Pero la ventana del dash encontrada (2-12) cae justo en el
rango típico esperado para "double tap" en juegos de pelea a 60fps
(unos pocos frames a poco más de una decena), lo que da confianza
indirecta en que el hook sí dispara ~1 vez por frame visual real, sin
ser una prueba matemática. Para uso práctico esto no bloquea nada: la
ventana ya es útil y reproducible tal cual, en "unidades de hook"
consistentes, se sepa o no la equivalencia exacta a milisegundos.

**Infra nueva reusable**: `scripts/frame_wait.py` reescrito —
`wait_frames(client, n_frames, timeout=10.0)` ahora usa
`client.cont_and_wait()` en loop (ya no lee `+0x29C`). Combinado con
`pad_seq.py` (conexión persistente, comandos enviados mientras el
emulador está genuinamente pausado entre frames) permite inyectar
inputs con timing exacto en frames reales por primera vez en el
proyecto — reemplaza definitivamente los sleeps de reloj de pared para
cualquier secuencia de motion input sensible al timing (dash, y
potencialmente Fast Hop/Sans-Culottes/Quick Shift, con las mismas
`pad_seq.py` + `wait_frames()` en vez de `time.sleep`).

**Pendiente para la próxima**: (1) afinar el corte 12/14 (probar 13);
(2) repetir Fast Hop/Sans-Culottes/Quick Shift/Germinal con este
método ya validado, que fueron justamente los casos con timing
ambiguo de sesiones anteriores; (3) opcionalmente, calibrar la
correspondencia exacta hook↔ms si hace falta razonar en tiempo real en
vez de "unidades de frame".

### 12.6 Fast Hop de Benimaru resuelto: 3 variantes reales según dirección final relativa al facing, no un error

Pedido del usuario: seguir con el pendiente (2) de arriba, Fast Hop
primero. Retoma la pregunta abierta de §12.2: el mismo motion que da
`9→18→24` en Ash dio `10→19→25` en Benimaru (toda la familia +1), y un
intento de "espejar a mano" las direcciones no dio un fast hop limpio.

**Hipótesis probada, con el nuevo método de timing exacto por frame
(§12.5)**: la familia de actionID no depende de un error de
notación, sino de la **dirección final del motion, relativa al
facing** (no literal de pantalla). Se fijó el setup (`DOWNRIGHT` 3
frames → `DOWNLEFT` 3 frames, siempre igual) y sólo se varió la
dirección final, contra Benimaru (facing `0x0`=izquierda, `SLOT_B`):

| Dirección final | actionID (arranque→aire→aterrizaje) | Δx medido |
|---|---|---|
| `UP` (vertical puro) | 8→17→23 | 0 (sin desplazamiento) |
| `UPLEFT` (arriba+adelante, relativo) | 9→18→24 | −272 (adelante) |
| `UPRIGHT` (arriba+atrás, relativo) | 10→19→25 | +272 (atrás) |

**Resultado 100% limpio y simétrico** (±272 exacto, transiciones sin
ruido, `23` compartido como aterrizaje de la variante neutra con
Hop/Normal jump/High Jump tal como ya estaba etiquetado) — confirma
que son **3 movidas reales y distintas** (Fast Hop adelante/atrás/
neutro), no una familia desplazada por error. El "arranque" de la
variante neutra reutiliza el mismo actionID que el Hop común (`8`),
sólo diverge una vez en el aire (`17` en vez de `14`).

**Corrección importante a `COMMON_ACTION_LABELS`**: la notación vieja
de `9/18/24` (`"tap DR,DL,UR"`, direcciones literales de pantalla)
sólo es correcta para un personaje que mira a la derecha — para
Benimaru (mira a la izquierda) el motion real que da esa MISMA familia
canónica es `DOWNRIGHT→DOWNLEFT→UPLEFT`. Como esta tabla se aplica a
los 40 personajes por igual, se reescribió la notación en términos
relativos al facing (`D+B,D+F,U+F` etc.) en vez de direcciones
literales — el intento fallido de §12.2 de "espejar a mano" probaba la
lógica correcta pero invirtió también el setup (`DOWNLEFT→DOWNRIGHT`)
en vez de sólo el tramo final, por eso no daba un fast hop limpio.
Agregado a `webapp/kofxi_web/etl/extractors.py`: `9/18/24` renombrados
"Fast hop adelante", `10/19/25` nuevos "Fast hop atrás", `17` nuevo
"Fast hop neutro (aire)", `23` ampliado para mencionar la variante
neutra. DB reconstruida (`make webapp-db`), verificado vía
`/api/characters/5/actions` que las 9 entradas quedaron bien.

**Nota metodológica**: el motion completo (3 direcciones con holds de
3 frames reales cada una vía `wait_frames()` + `pad_seq.py`) fue
**100% reproducible en las 3 corridas** — cero de la ambigüedad/
flakiness que afectó los intentos de Fast Hop de sesiones anteriores
con timing de reloj de pared. Refuerza que el método de §12.5 es el
camino correcto para Sans-Culottes/Quick Shift/Germinal también.

### 12.7 Sans-Culottes: activación sigue sin cerrar (probable bloqueo de elegibilidad LDM, no de timing) — pero se encontró y corrigió un error real (88), y se cerró la guardia universal

Pedido del usuario: seguir con Sans-Culottes "sin carga" primero, y de
paso revisar si las animaciones de guardia (de pie/agachada, con/sin
impacto) son universales entre Ash y Oswald.

**Sans-Culottes — muchos intentos, ninguno activó 88(viejo)/195**:
con el método de timing exacto por frame de §12.5 se probaron, contra
Ash (`ASH=0x8C196D3C`, botones `LP=BTN_NORTH LK=BTN_SOUTH HP=BTN_WEST
HK=BTN_EAST`, secuencia `A,B,C,D` per el FAQ línea 360):

- Taps sueltos (hold/gap 1-10 frames): el primer botón (LP) se traba
  en su propio ataque (`89`, Standing LP) y consume/ignora el resto.
- Acorde creciente (mantener cada botón, sumando el siguiente): a
  partir de cierto punto queda `LP+HP` sostenidos juntos → dispara
  **Tag Out** (`66→67→87`) por accidente, sin importar el gap
  (2-10 frames) — se verificó exhaustivamente que NINGÚN par aislado
  de 2 botones (`LP+HP`, `LK+HK`, `LP+HK`, `LK+HP`) dispara Tag Out
  por sí solo con gaps de 2 a 15 frames; sólo la secuencia completa de
  3+ botones sostenidos lo hace.
- "Ola" (nunca sostener más de 2 a la vez, evitando expresamente los
  pares peligrosos `LP+HP`/`LK+HK`): evita Tag Out, pero tampoco
  dispara Sans-Culottes — sólo normales sueltos.
- Simultaneidad real (los 4 en un solo mensaje de socket): sólo
  ejecuta LP (prioridad al primer botón detectado).
- Con gaps anchos (14-30 frames): sin combo de ningún tipo, sólo
  normales sueltos en cadena.
- **Con el método original que sí funcionó en sesiones anteriores**
  (`pad.py` subprocess, 4 llamadas encadenadas) — **tampoco funcionó
  esta vez**, ni antes ni después de rellenar el meter a 224/224
  (`0x8C0027CBDC`/`0x8C0027CBE0`, estaban en 22/187, lejos de full).

**Hipótesis más fuerte, sin confirmar**: el FAQ (línea 261) dice
explícito **"LDM - Leader Desperation Move. Requires 2 stock bars and
can only be done by the team leader"** — Sans-Culottes es un LDM.
Aunque el meter ya está lleno, no hay ninguna confirmación de que Ash
esté marcado como "líder de equipo" en este savestate (armado a mano
en una sesión de práctica sin selección de equipo real) — sin esa
condición, el input sería **estructuralmente inejecutable** sin
importar qué tan perfecto sea el timing, lo que explicaría por qué
absolutamente ningún patrón de timing probado (ni el que "funcionaba"
antes) lo disparó hoy. **No se encontró ni investigó el flag de
"líder" en memoria** — pendiente real para la próxima si se quiere
retomar esto: buscar ese flag antes de seguir con más intentos de
timing.

**Hallazgo real, no relacionado con timing — corrección a un error
viejo**: en el proceso se confirmó que `88` (documentado en sesiones
anteriores como "Sans-Culottes (pose)", específico de Ash) es en
realidad **"Standing close LP" universal** — Ash mismo, pegándole a
Oswald de cerca (distancia 50u) con LP normal, da `88` limpio y
sostenido (15/15 frames), igual que Oswald. Mismo patrón que ya se
conocía para LK (`91`=cerca vs `92`=lejos): LP cerca = `88`, LP lejos
= `89`. El label viejo de "Sans-Culottes (pose)" en `ACTION_LABELS[0]`
quedó comentado (no borrado, por si `195` en algún momento se
reproduce y hace falta revisar el contexto) y `88` movido a
`COMMON_ACTION_LABELS`.

**Guardia — sí resuelta, 100% universal**: se confirmó que sostener
atrás SIN recibir ningún golpe no tiene una pose de guardia distinta
— da el mismo actionID que caminar atrás (de pie) o agachar
(agachado), no hay estado de "guardia en reposo" separado. El
verdadero estado de guardia sólo aparece al **conectar un golpe real**
mientras se sostiene atrás. Probado con Ash y Oswald teletransportados
a 50u de distancia (`refill_all` + escritura directa de `+0x000` y
espejos), y **con los roles invertidos** para confirmar universalidad:

| Guardia | actionID (impacto→sostenida) | Confirmado en |
|---|---|---|
| De pie | 39 → 41 | Ash (bloqueando a Oswald) y Oswald (bloqueando a Ash) — idéntico |
| Agachada | 43 → 44 | Ash y Oswald — idéntico |

Agregado a `COMMON_ACTION_LABELS`. DB reconstruida, verificado vía API
para char 0 (Ash) y char 1 (Oswald) — mismas 6 etiquetas en ambos.

### 12.8 Búsqueda del flag de "líder de equipo" — no encontrado, pero evidencia conductual fuerte de que el bloqueo es de elegibilidad, no de timing

Pedido del usuario: investigar el flag de líder antes de seguir
gastando tiempo en timing de Sans-Culottes.

**Experimento cruzado, el hallazgo más valioso**: en vez de seguir
adivinando timing para el input de 4 botones de Ash (Sans-Culottes),
se probó el LDM de **Oswald** — `JOKER`, `charge b,f,b,f+E` (FAQ línea
449) — un input de **motion**, técnica completamente distinta al
roll de 4 botones, con el método de timing exacto de §12.5 (carga
atrás 70 frames reales, luego F,B,F rápido + E). **Resultado: sólo se
ejecutó el botón E suelto (`actionID 160`, Standing E genérico) — el
mismo patrón de fallo que Sans-Culottes** (el input base "gana" pero
el LDM nunca se reconoce). Dos personajes distintos, dos técnicas de
input totalmente distintas (roll de 4 botones vs. motion con carga),
mismo resultado exacto — evidencia mucho más fuerte que cualquier
sweep de timing de que el bloqueo es **estructural** (elegibilidad),
no un problema de acertar el input. Refuerza además que el nivel DM
(1 stock, ej. Pluviose `194`, cerrado en §10.4 esta misma sesión) sí
funciona sin problema — sólo el nivel **LDM** específicamente falla
para ambos personajes.

**Búsqueda del byte "líder" en memoria — sin éxito, dos zonas
revisadas**:

1. **Bloque de equipo por jugador** (`0x8C27CBE0` P1 / `0x8C27CDD8`
   P2, encontrado a partir de las direcciones ya conocidas de
   `refill.py`/`kofxi.cht`: justo entre `tag meter`+4 y `life char1`).
   Contiene: `+0x00` super meter (u32), `+0x14` **team size = 3**
   (igual para ambos jugadores, confirma equipos de 3 por el `kofxi.cht`
   con `life char1/2/3`), `+0x18-0x34` 8 punteros a `0x8C1905xx-
   0x8C1907xx` (sin identificar, probablemente datos de portrait/UI de
   select), y `+0xB4-0xBC` **3 punteros con stride de 0x9C bytes**
   (`0x8C190604/6A0/73C` para P1) — un array limpio de 3 sub-registros,
   uno por miembro del equipo. Cada sub-registro (32B) tiene un header
   de 7 bytes donde el 2do y 5to byte son literalmente el **índice del
   slot (0,1,2)** repetido — es contabilidad de UI (cursor/orden de
   selección), no un flag de líder. **Muy probablemente datos
   residuales de la pantalla de character-select**, congelados en el
   savestate, no estado "en vivo" del líder actual.
2. **Struct caliente de Ash/Oswald** (`+0x80` a `+0xC0`): comparado
   byte a byte entre ambos. Única diferencia real: `+0x8C` (facing, ya
   conocido) y `+0x98` (puntero tipo animDataPtr, se espera que
   difiera). Nada que parezca un booleano de líder extra en ese rango.

**Conclusión honesta**: no se encontró el byte/flag de líder esta
sesión — la búsqueda por memoria no dio con él en las 2 zonas más
prometedoras. Pero el experimento cruzado con JOKER de Oswald es
evidencia empírica sólida (no sólo especulación del FAQ) de que
**ninguno de los dos personajes está habilitado para su LDM** en este
savestate, consistente con la hipótesis de §12.7. **Pendiente real
para la próxima** si se quiere seguir esta vía: (a) buscar en la
**Character Descriptor Table global** (§9.9, sección totalmente
distinta a la investigada acá) por si el flag vive ahí en vez de en
estas dos zonas; (b) o, más directo, rehacer el savestate pasando
manualmente por una pantalla real de team/leader select (con el
usuario guiando la navegación, mismo método ya usado en §10.10) en vez
de dejarlo avanzar solo — si el LDM funciona en un savestate nuevo con
un líder elegido a propósito, confirma la hipótesis sin necesidad de
encontrar el byte exacto.

**Segundo intento de JOKER, corrección del usuario sobre la carga**:
el usuario notó correctamente que 70 "frames" del hook de §12.5 podían
no equivaler a 30+ frames reales (la correspondencia exacta nunca se
cerró, §12.5), y que la dirección para Oswald como "2P" ya estaba bien
invertida en el intento original (confirmado: mismo `HAT:RIGHT`=carga
atrás, `HAT:LEFT`=adelante que ya se había usado, sin error de
dirección). Se repitió con carga mucho más generosa (150 y 250 "frames"
del hook): **ninguna de las dos dio JOKER limpio**. `charge=150` dio
`actionID 222` sostenido, `charge=250` dio `224` sostenido — ambos
completamente nuevos (no vistos antes), pero **Oswald quedó
congelado/sin responder** a un input de LP nuevo mandado después
(15 frames sin ningún cambio), y el meter (`0x8C27CDD8`) siguió en
224/224 **sin gastarse** — si fuera el LDM real debería haber
consumido las 2 stock bars. Conclusión: esto fue un **softlock**, no
una ejecución exitosa de JOKER — probablemente una carga tan larga
(150-250 frames sosteniendo `HAT:RIGHT` sin soltar) expone algún caso
límite no relacionado con el LDM en sí. **Se recargó el savestate**
para recuperar el estado limpio. El usuario pidió, si esto no salía
limpio, pivotar a investigar el character select en vez de seguir
gastando tiempo en timing.

### 12.9 Character select a ciegas — sin resultado concluyente, abandonado a pedido del usuario

Pedido explícito del usuario: navegar el character select **a ciegas**
(sin mirar la pantalla real), aceptando el riesgo, para intentar armar
un savestate con un líder elegido a propósito y así confirmar/refutar
la hipótesis de §12.7/12.8.

Cargado `kofxi.state` (slot 0, ya congelado en el character select, sin
nadie seleccionado — verificado con el bloque de equipo en cero). Se
probaron 3 señales de memoria distintas para poder "ver" el progreso
sin capturas:

1. **Escaneo de la Character Descriptor Table** (firma `0xABE0, 0x500,
   8, 8`, misma técnica de §9.9): **0 resultados durante toda la
   investigación**, incluso después de mandar inputs a ambos lados —
   consistente con que esta tabla sólo se puebla más adelante en el
   flujo (leader/order select), no útil como señal temprana.
2. **Diff de RAM completa (16 MB) antes/después de un input**,
   restando el "ruido de base" (mismo diff pero sin ningún input de
   por medio): **inútil** — el ruido de base solo ya fue de ~64 000
   bytes en 30 frames (animaciones/partículas de fondo constantes en
   esta pantalla), y con input subió a >250 000 bytes distintos. Sin
   capturas de pantalla no hay forma de aislar la señal real en medio
   de ese ruido.
3. **Un campo en el "bloque de equipo" ya conocido** (`+0x14`,
   relativo a `tag_meter`, el mismo campo que durante una pelea real
   muestra "team size=3") — parecía prometedor al principio: pasó de
   `0` a `9` después de exactamente 3 taps de LP, para ambos lados
   (P1 y P2). Pero al repetir la prueba con un botón **completamente
   distinto** (HK en vez de LP) dio **el mismo patrón exacto** (`0, 0,
   9, 9, 9`) — descarta que sea progreso real de selección de
   personaje (no depende de qué botón se aprieta, sólo de la cantidad/
   cadencia de inputs) — probablemente algún contador genérico de
   "hay actividad de input" (ej. para saltar un modo demo/attract), no
   relacionado con el equipo.

**Conclusión**: agotadas 3 vías de señal por memoria sin encontrar
ninguna que confirme de forma fiable qué está pasando en pantalla.
Sin captura visual no hay manera de verificar si algún input
efectivamente seleccionó un personaje real. **El usuario decidió
abandonar esta vía** en vez de pasar al método guiado visualmente, y
seguir con otros pendientes (Quick Shift/Germinal) donde sí se puede
verificar todo por memoria sin ambigüedad. El flag de "líder de
equipo" **queda sin resolver**, con dos caminos documentados para
retomarlo si hace falta en el futuro (§12.8): navegación guiada
visualmente, o desensamblado del código que lee el team/leader state.

**§12.10 — Quick Shift CERRADO** (item 6 del Bloque 2, pendiente desde
§10.3): la clave era el timing — el AC/BD sólo da Quick Shift si el
golpe YA conectó (si no, cae a Tag Out o no hace nada). Con Ash/Oswald
a 50u, el LP conecta en el frame ~13; mandando el AC fresco justo ahí
da una secuencia de actionID clara y reproducible (`87→83→84→0`, con
el compañero entrante golpeando de verdad a Oswald, `act=37`),
claramente distinta de Tag Out (`66→67→87` nomás). Etiquetas agregadas
(83/84/85/86). Detalle completo en §12.10.

**§12.11 — Germinal, bloqueado por la MISMA causa que Sans-Culottes**:
se probó el motion directo `QCFx2+E` desde neutral (sin Sans-Culottes)
por si era independiente como Pluviose — no lo es, sólo salió `160`
(Standing E genérico). Confirma que Germinal depende de verdad de
tener Sans-Culottes activo, que ya está bloqueado (§12.7/12.8). No es
un problema nuevo, no vale la pena reintentar sin resolver primero el
flag de líder. Detalle en §12.11.

**§12.12 — Sans-Culottes y Germinal CERRADOS (dato clave del
usuario)**: hacían falta **3 barras de super** (`refill.py` sólo da
2 — escribir `0x8C27CBDC` a `336` a mano), no un problema de líder —
la hipótesis de §12.7/12.8 puede haber sido una pista falsa. Con 3
barras + la técnica de "ola" ya conocida (§12.7, `overlap=4`),
Sans-Culottes activa (`195`, no 100% reproducible run-a-run). Con eso
activo, `QCFx2+E` (motion `hold=3` + margen de 3 frames antes de
arrancar) da Germinal limpio y confirmado: `208`(teletransporte,
posición avanza sostenida)→`209`(conecta, Oswald `act=37`→debuff
sostenido `403`/`380`, nunca vuelve a `0`) — coincide exacto con la
descripción del FAQ. **Bloque 2 100% cerrado.** Dos bugs de infra
nuevos encontrados y documentados: mezclar `pad_seq.py` con `pad.py`
al mismo jugador cuelga indefinido; los daemons de pad pueden
degradarse tras muchas horas igual que el intérprete
([[feedback-flycast-session-degrades]]). Detalle completo en §12.12.

### 12.10 Quick Shift — CERRADO, primer intento real de esta sesión

Item 6 del Bloque 2, pendiente desde §10.3 (sesión anterior, sin
cerrar por un problema de medición con varios personajes en escena).
Retomado con el método de timing exacto de §12.5, que resultó
decisivo.

**Primeros intentos, fallidos (dieron Tag Out en vez de Quick
Shift)**: mandar el combo AC (LP+HP, misma técnica de "acorde
creciente" ya validada para Sans-Culottes en §12.7) mientras Ash
sostenía LP recién presionado, con gaps de 2-8 frames — siempre dio
Tag Out (`66→67→87`) o nada, nunca Quick Shift. Causa: el golpe de
Ash **no había conectado todavía** en ese momento (el FAQ dice
explícito que Quick Shift falla si el ataque no conecta, cae a Tag Out
o no hace nada). Medido el frame de conexión real: con Ash y Oswald a
50u de distancia, el `LP` (Standing close LP, `88`) conecta recién en
el **frame ~13** después de presionado (confirmado por el cambio de
`actionID` de Oswald `0→304`).

**Bug metodológico real encontrado en el camino**: un primer intento
de reintentar con el AC combo bien sincronizado usó `settle()`
(esperar `actionID==0`) para confirmar que Ash volvió a neutral entre
pruebas — pero un personaje **baneado nunca vuelve a `actionID==0`**
(se queda fijo en `87` para siempre), así que tras el primer Tag Out
accidental, `settle()` esperaba en vano y las pruebas siguientes
corrían **contaminadas** (contra quien sea que haya quedado en esa
dirección de memoria tras el tag, no contra Ash). Se corrigió
recargando el savestate entre cada intento (más lento pero confiable)
en vez de confiar en `settle()` tras cualquier posible Tag Out.

**Con el AC combo (fresco, `LP+HP` simultáneo en un solo mensaje de
socket, no sostenido) mandado ~13 frames después de soltar el `LP`
inicial (justo cuando el golpe ya conectó) — Quick Shift confirmado
limpio, reproducido 2 veces en boots 100% frescos**:

```
frame  actionID(Ash-slot)  facing  actionID(Oswald)
  0    87                  0x3e    304   (Ash recién "fuera")
  1    83                  0x3c    304   (entra el compañero, ataque aéreo)
 18    83                  0x3c    0     (Oswald recupera del hit anterior)
 19    83                  0x3c    37    (el ataque del que ENTRA conecta)
 31    83                  0x3c    0
 38    84                  0x0     0     (aterrizaje del que entra)
 44    0                   0x0     0     (compañero activo, idle)
```

**Claramente distinto de Tag Out** (que sólo pasa por `66→67→87` y se
queda ahí, sin la parte de "compañero entra atacando"): acá aparecen
`85`/`86` (vistos en una corrida, facings de transición `0x32`→`0x3e`)
antes de `87`, y después **una secuencia completamente nueva**
(`83`→`84`→`0`) donde el personaje entrante golpea de verdad a Oswald
(su propio `actionID` pasa a `37`) antes de asentarse en idle activo
— coincide exactamente con la descripción del FAQ ("your character
will immediately leave the screen, while the character you tagged
with will jump in... diagonal jumping attack").

**Nota, no resuelta**: el meter en `0x8C27CBDC` casi no cambió
(230→232, subida chica, probablemente regen pasivo normal) —
confirma que esa dirección es el meter de DM/LDM (2 stock bars), NO
el "1 skill bar" que gasta Quick Shift, que debe vivir en otro byte
sin identificar todavía (no crítico para este hallazgo, el resultado
ya está confirmado por la secuencia de actionID/facing/golpe real).

Etiquetas agregadas a `COMMON_ACTION_LABELS`: `83`/`84`/`85`/`86`
(Quick Shift, las 4 fases), `87` ya estaba. DB reconstruida y
verificada vía API.

### 12.11 Germinal — bloqueado por la misma causa raíz que Sans-Culottes, no un problema nuevo

Item 8 del Bloque 2, pendiente desde §10.5. Antes de asumir que
necesita Sans-Culottes activo (como decía el FAQ), se probó el motion
directo **`QCFx2+E` desde neutral, sin ningún intento previo de
activar Sans-Culottes** — por si acaso fuera accesible de forma
independiente (como Pluviose, `QCFx2+K`, ya cerrado en §10.4 con la
misma técnica de motion). Con el método de timing exacto de §12.5
(`D→DR→R` con `hold=6` frames por paso, reusando la lógica de
`scripts/map_actionids_ash16.py` pero con `wait_frames()` en vez de
`time.sleep`): **sólo salió el Standing E genérico (`160`)** — el
motion no disparó nada, confirma que Germinal **sí depende de verdad
de Sans-Culottes activo**, no es un motion independiente como Pluviose.

**No se reintentó activar Sans-Culottes de nuevo** — ya se agotaron
varias técnicas distintas esta sesión (§12.7) sin éxito, y la
evidencia cruzada con JOKER de Oswald (§12.8) apunta a un bloqueo de
elegibilidad de líder, no de técnica de input. Reintentar Germinal sin
resolver esa causa raíz primero sería repetir el mismo callejón sin
salida. **Germinal queda pendiente, bloqueado por la misma causa que
Sans-Culottes** — no es un problema separado, es la misma cadena de
dependencia (§12.7/12.8/12.9 tienen el detalle completo y los caminos
pendientes para desbloquearlo).

### 12.12 Sans-Culottes y Germinal — CERRADOS, con el dato clave del usuario: 3 barras de super, no 2

El usuario corrigió el enfoque de §12.7/12.8/12.11: **hacen falta 3
barras de super, no 2** (`refill.py` sólo llena 2 — hay que escribir
el meter a mano más allá de eso), y Sans-Culottes dura sólo **~5
segundos reales**, con **menos de 2 segundos** de margen real para
meter Germinal (`236236E`) antes de que se apague. Esto reencuadra por
completo la investigación de §12.7/12.8: la hipótesis de "elegibilidad
de líder" **puede haber sido una pista falsa** — el verdadero bloqueo
parece haber sido simplemente **meter insuficiente**, no un flag de
equipo. (El experimento cruzado con JOKER de Oswald en §12.8 sigue sin
explicarse del todo — no se repitió con 3 barras — pero ya no hace
falta perseguirlo, dado que el objetivo real ya se cerró.)

**Cómo escribir "3 barras"**: el campo de meter en
`0x8C27CBDC` (ya usado por `refill.py`, ahí puesto en `224` = 2 barras
si cada barra son 112 unidades) acepta valores más altos — escribiendo
`336` (3×112) como u16 ahí mismo (`client.write_mem(0x8C27CBDC,
struct.pack('<H', 336))`, después de `refill_all()` para no que la
pise) alcanza. No se encontró un byte de "conteo de barras" separado
derivado de esto (se probó un candidato en `0x8C27CBCE`, quedó fijo en
`2` sin importar el valor del meter — sigue sin explicarse, pero no
bloqueó el resultado).

**Bug real de infraestructura encontrado en el camino**: mezclar una
conexión persistente `pad_seq.py` (`PadSeq('P2')`) ya abierta con
llamadas simultáneas a `pad.py` (que abre su propia conexión nueva por
comando) al **mismo** socket de un mismo jugador cuelga `pad.py`
indefinidamente (el daemon aparentemente no maneja bien 2 conexiones
concurrentes al mismo jugador). Costó ~10 min de intentos colgados
hasta diagnosticarlo. **Fix**: nunca abrir `PadSeq` para un jugador
mientras haya llamadas activas de `pad.py` para ese mismo jugador —
terminar todas las llamadas de `pad.py` primero, recién después abrir
`PadSeq`. Además, un output de Python redirigido a archivo con
`timeout` que mata el proceso **pierde todo lo bufferado sin
flushear** — usar `python3 -u` (unbuffered) o `flush=True` en todo
`print()` de un script que corre en background con timeout, si no el
log queda vacío aunque el script haya hecho cosas.

**Segundo bug real encontrado**: los daemons `virtual_pad_daemon.py`
P1/P2 llevaban corriendo desde el arranque mismo de la sesión (muchas
horas, sobrevivieron el incidente colgado de arriba) y en algún punto
quedaron en un estado donde el log mostraba los comandos correctos
llegando pero el juego no reaccionaba a NINGUNO — **reiniciar los
daemons** (matar y relanzar, borrando los sockets viejos) más un
reboot de `flycast-gdb` (para que SDL re-enumere los joysticks nuevos)
lo resolvió. Otro caso más del patrón ya documentado
([[feedback-flycast-session-degrades]]) — pero esta vez del lado del
daemon de input, no sólo del intérprete.

**Sans-Culottes activado limpio, con la técnica de "ola" ya conocida
de §12.7** (superposición rodante A→B→C→D, nunca sosteniendo 2 botones
peligrosos juntos — `overlap=4` frames entre cada paso) **+ 3 barras**:
dio `195` sostenido. **No 100% reproducible run-a-run** (varios
intentos con el mismo `overlap=4` fallaron, dando sólo normales
sueltos) — la activación en sí sigue siendo sensible al timing exacto,
pero ahora **es alcanzable**, cosa que nunca había pasado en §12.7 con
sólo 2 barras.

**Germinal — CONFIRMADO, con datos limpios de posición y del oponente**:
mandando `QCFx2+E` (motion `D→DR→R` con `hold=3` frames/paso,
`wait_frames(3)` extra después de confirmar `195` antes de arrancar el
motion — con `hold=2` y sin ese margen, el motion no registraba nada)
inmediatamente al confirmar `195`:

```
frame  actionID(Ash)  x(Ash)  actionID(Oswald)
  0    208            768     0
 16    208            788     0     (Ash empieza a moverse)
 43    208           1108     0
 45    208           1128     37    (el golpe de Ash conecta)
 47    209           1188     403   (Oswald entra en el debuff)
 74    0                 —    380   (Ash vuelve a idle)
 86    0                 —    380   (Oswald sigue en 380, no vuelve a 0)
```

**Coincide exacto con la descripción del FAQ** ("Ash ignites his hands,
then teleports forward leaving behind a trail of flames... Opponent
will be unable to use command/special/(L)DM moves for about 8 seconds
if this hits"): la posición de Ash avanza de forma sostenida y
continua (768→1128, un teletransporte/dash real, no un salto
instantáneo), el golpe conecta (`Oswald act=37`), y Oswald queda en un
estado **sostenido y distinto** (`403`→`380`, no vuelve a `0` en los 90
frames observados) — coherente con el debuff de "no puede usar
specials" de 8 segundos reales. No se vio a `195` de nuevo en ningún
momento después — coincide con "Using this ends the Sans-Culottes,
regardless of whether it hits or not".

Etiquetas agregadas a `ACTION_LABELS[0]` (específicas de Ash, no
comunes): `195` restaurado (antes comentado como "dudoso" en §12.7,
ahora confirmado), `208`/`209` nuevos para Germinal. DB reconstruida;
`209` no aparece vía API (no tiene fila en la tabla de acciones
estática de Ash — probablemente sólo alcanzable en runtime, no
enumerado en la extracción del ROM) pero la etiqueta queda documentada
en el código fuente para referencia futura.

**Nota agregada 2026-08-23, tras una pregunta del usuario sobre por qué
`177`/`209` no aparecen en el visor pese a estar etiquetados**: causa
raíz encontrada en el ETL (`if typ == 0: continue` en `extractors.py`,
filtrando registros de Sección 5 con `tipo=0`). **Corrección a la nota
original**: `tipo=0` NO significa "sin datos" — `209` tiene un `entry`
real (`135`) apuntando a una animación propia y completa (`186`, 20
frames verificados) que el motor sí usa en vivo (fase de conexión de
Germinal); `177` en cambio resulta compartir la MISMA animación que
`176` (Brumaire HP), sólo con propiedades de daño distintas — dos
mecanismos distintos, no el mismo caso. Detalle completo, con la
diferencia entre ambos, en `formato_UNI_animaciones.md` §3.5.1.

### 12.13 ¿El patrón es general al roster? Sí — y de paso apareció algo mucho más grande, sin resolver

Pedido del usuario: investigar si el patrón `tipo=0` con datos reales es
general al roster, y revisar una sospecha suya sobre un super de Shen
Woo con "una caja larga adicional".

**Sí es general**: barrido de los 40 `.UNI` de `fs_extracted/` (parseo
estático, sin emulador) encontró **394 actionID** con `tipo=0` y
`entry≠0` en total — 8 universales (mismo actionID en los 40
personajes: `6,31,54,62,77,147,167,273`, sin identificar en vivo) más
1-3 propios por personaje, casi siempre en el rango de especiales/
supers. El de Shen Woo (`224`→animID `183`) resultó tener sólo cajas
`vulnerable`, sin hitbox de ataque — no coincide con la sospecha del
usuario.

**Pero investigando eso apareció algo más grande**: contando qué
fracción de las animaciones de Sección 10 de cada personaje son
alcanzables desde CUALQUIER actionID de Sección 5 (visible u oculto),
el **~65-70% no lo son, en los 6 personajes probados** (Ash 67%,
Oswald 65%, Shen Woo 67%, Elisabeth 69%, Duo Lon 70%, Benimaru 69%) —
muy por encima de las 394 fases ocultas de arriba. **Las dos cajas de
ataque más grandes de todo el dataset de Shen Woo caen justo en este
grupo huérfano**: animID `711` (`half_w=120,half_h=94`) y animID `586`
(`half_w=118,half_h=78`, en 2 frames distintos — golpe largo) — sin
ninguna entrada de Sección 5 que las conecte a un actionID, ni visible
ni oculta. **Esto es probablemente lo que recordaba el usuario**, pero
es un fenómeno distinto y mucho más grande — no resuelto, sin
determinar cómo el motor las dispara. Hipótesis más consistente con el
resto del proyecto: relacionado con las Secciones 1/3/17 (100% sin
decodificar desde siempre). Detalle completo, con la tabla de
porcentajes y las hipótesis sobre qué son estas animaciones huérfanas,
en `formato_UNI_animaciones.md` §3.5.2 — ir más allá probablemente
requiere desensamblar el ejecutable SH-4.

**Con esto, Bloque 2 queda 100% cerrado** — todos los ítems 6-13
resueltos esta sesión o en sesiones anteriores.

## 13. Cierre de sesión 2026-08-23 (continuación larga) — resumen completo y checklist de retomado

Sesión larguísima, continuación directa de la cerrada el 2026-08-22
(§11). Arrancó retomando el ítem "medir la física de salto Malin/
Benimaru" y terminó, muchas horas después, cerrando por completo el
Bloque 2 del movelist de Ash (Quick Shift, Sans-Culottes, Germinal —
los tres pendientes desde hacía sesiones). Cerrada a pedido explícito
del usuario ("cerrá todo y dejá la sesión documentada").

### Infraestructura nueva, la más valiosa para reusar

- **Breakpoint real de VBlank en Flycast** (§12.5): parche nuevo en
  `/home/tortita/Coding/flycast` (`core/hw/pvr/spg.cpp`,
  `core/debug/gdb_server.h`/`.cpp`, `core/debug/debug_agent.h`,
  `core/hw/sh4/interpr/sh4_interpreter.cpp` — todo sin commitear).
  `debugger::requestFrame()` se llama en `spg_line_sched()` justo
  después de `maple_vblank()` (VBlank-**OUT**, no VBlank-IN — un
  primer intento en VBlank-IN compilaba y paraba estable pero
  desincronizaba el input del muestreo real del pad, dando 0/6 dashes
  exitosos hasta corregirlo). `debugger::debugFrame()` se llama recién
  después de que `sh4_sched_tick()` retorna en `UpdateSystem_INTC()`
  (nunca dentro del callback del scheduler — tirar la excepción ahí
  deja el timer de VBlank sin re-armar para siempre). Resultado:
  `client.cont_and_wait()` avanza **exactamente 1 frame real de
  juego** por llamada, sin importar la velocidad del intérprete —
  validado contra el registro real de hardware `SPG_STATUS`
  (`0xA05F810C`) y con más de 20 corridas 100% reproducibles a lo
  largo de la sesión. `scripts/frame_wait.py` reescrito para usarlo
  (`wait_frames(client, n)`), reemplaza tanto `time.sleep()` como el
  intento fallido con `+0x29C` (§12.4, descartado por resultados
  contradictorios).
- **`refill.py` con meter ampliable a 3 barras**: el campo de super
  meter en `0x8C27CBDC` (que `refill.py` deja en `224` = 2 barras)
  acepta valores más altos — escribir `336` (3×112) ahí mismo después
  de `refill_all()` habilita los LDM (Sans-Culottes de Ash, y
  presumiblemente cualquier otro).
- **Técnica de "ola" para inputs de 4 botones simultáneos** (§12.7):
  superposición rodante A→B→C→D (nunca sostener 2 botones "peligrosos"
  juntos como `LP+HP` o `LK+HK`, que disparan Tag Out por accidente),
  con `overlap=4` frames — no 100% reproducible run-a-run, pero es la
  única técnica que logró activar Sans-Culottes esta sesión.

### Hallazgos técnicos cerrados

- **Bloque 2 100% cerrado**: Quick Shift (§12.10 — la clave era que
  el AC/BD sólo funciona si el golpe ya conectó, medido el frame
  exacto de conexión), Sans-Culottes (§12.12 — 3 barras de super, no
  2, más la técnica de ola), Germinal (§12.12 — confirmado con
  posición/oponente, coincide exacto con la descripción del FAQ).
- **Fast Hop de Benimaru resuelto** (§12.6): la familia de actionID
  `10/19/25` no era un error — son 3 variantes reales (adelante/
  atrás/neutro) según la dirección final del motion relativa al
  facing, confirmado con desplazamiento simétrico ±272.
- **Guardia universal resuelta** (§12.7): de pie `39→41`, agachada
  `43→44`, confirmado con roles invertidos Ash/Oswald — no hay pose de
  guardia "en reposo", sólo aparece al recibir un golpe real.
- **`COMMON_ACTION_LABELS` muy extendido y verificado en vivo**:
  normales, 4 tipos de salto con sus variantes, dash/backstep/roll/
  backroll, Tag Out, Quick Shift, guardia — todo confirmado universal
  contra Benimaru y/u Oswald, no sólo asumido de Ash.
- **Corrección de un error viejo**: `88` no es "Sans-Culottes (pose)"
  como decía la documentación de sesiones anteriores — es "Standing
  close LP" universal (mismo patrón near/far que ya se conocía para
  LK).

### Hallazgos sin cerrar / caminos muertos

- **Flag de "líder de equipo"** (§12.8/12.9): nunca se encontró en
  memoria. La sospecha de que bloqueaba Sans-Culottes puede haber sido
  una pista falsa — el hallazgo final (§12.12) fue que simplemente
  hacía falta más meter, no una condición de "líder". No se confirmó
  ni se descartó del todo si el líder también importa.
- **Character select a ciegas** (§12.9): abandonado sin resultado —
  3 señales de memoria probadas, todas ruido o falsos positivos. Sin
  captura visual no hay forma de confirmar qué pasa en pantalla.
- **Corte exacto del gap de neutral del dash**: confirmado 2-12 frames
  reales funciona, 14+ no — no se afinó si el corte real es en 13 o
  14.

### Dos bugs de infraestructura nuevos, documentados en memoria

1. Mezclar una conexión persistente `pad_seq.py` (`PadSeq`) ya abierta
   para un jugador con llamadas simultáneas a `pad.py` (que abre su
   propia conexión nueva por comando) para ese **mismo** jugador
   cuelga `pad.py` indefinidamente — el daemon no maneja bien 2
   conexiones concurrentes al mismo jugador. Nunca mezclarlos; cerrar
   todas las llamadas de `pad.py` antes de abrir un `PadSeq`.
2. Los daemons `virtual_pad_daemon.py` (no sólo el intérprete de
   Flycast) también se degradan tras muchas horas corriendo — un caso
   esta sesión donde recargar el savestate no alcanzó (el log del
   daemon mostraba los comandos correctos llegando, pero nada
   registraba en el juego); hubo que matar y relanzar los daemons
   (borrando los sockets viejos) más reiniciar `flycast-gdb` (para que
   SDL re-enumere los joysticks nuevos). Detalle completo en
   `feedback_flycast_session_degrades.md`.

### Correcciones a hallazgos viejos

- `COMMON_ACTION_LABELS[9/18/24]` (Fast hop): la notación vieja
  (`"tap DR,DL,UR"`) era literal de pantalla, sólo válida para
  personajes que miran a la derecha — corregida a notación relativa al
  facing (`D+B,D+F,U+F`).
- `88`: no es "Sans-Culottes (pose)" (era un error de sesiones
  anteriores) — es "Standing close LP" universal.

### Estado del entorno al cierre

**Todo el entorno de debugging en vivo fue apagado a pedido explícito
del usuario** — `flycast-gdb` y `virtual_pad_daemon.py` P1/P2 matados,
confirmado con `ps aux` que no queda nada corriendo. Para retomar,
usar el checklist de arranque al principio del doc (🔖 PLAN DE
RETOMADO). La build parcheada con el breakpoint de VBlank (además del
watchpoint de lectura de §9.10) sigue en
`/home/tortita/flycast-debugger/flycast-gdb`, lista para relanzar sin
recompilar — el checkout de `/home/tortita/Coding/flycast` sigue con
cambios locales sin commitear, no resetear sin revisar `git diff`
primero.

**Los dos webapps quedaron corriendo, a propósito**: `uni_editor.py`
(puerto 8272, visor viejo) y `kofxi_web` (puerto 8273, `make
webapp-dev`, host `0.0.0.0`) — ambos confirmados respondiendo 200 al
cierre. `data/kofxi.db` reconstruida por última vez con todas las
etiquetas nuevas de esta sesión (Fast hop, guardia, Quick Shift,
Sans-Culottes, Germinal).

## 14. Desensamblado del ejecutable SH-4 — primera vez en el proyecto, infraestructura nueva + hallazgo real sobre Secciones 1/3/17

Pedido del usuario, después del cierre de §13: seguir investigando el
~65-70% de animaciones huérfanas (§12.13) yendo directo a desensamblar
el ejecutable, en vez de sólo watchpoints. El usuario aportó el archivo
ya descifrado (`decrypted/ax3201p01.fmem1.dec`, fuera de este repo el
cómo se descifró) cuando el intento inicial contra un volcado de RAM en
vivo pegó en código no relacionado (un loop de UI/HUD).

### Infraestructura nueva

- **`scripts/sh4_disasm.py`**: desensamblador offline reusable contra
  `decrypted/ax3201p01.fmem1.dec` (Capstone, `CS_ARCH_SH`/`CS_MODE_SH4`,
  instalado con `pip install capstone`). El archivo tiene el header
  estándar Naomi/Atomiswave `SYSTEM_X_APP` (256 bytes) — la tabla de
  carga en offset 0x64 dice: RAM `0x8C010000`, tamaño `0x122820`
  (~1.16MB), entry point `0x8C010000`. Verificado cruzando contra un
  volcado de RAM en vivo (dirección ya conocida `read_input @
  0x8C01BAE0`, de Objetivo C en sesiones anteriores): mismos 64 bytes
  en el archivo en offset `0xBBE0` → fórmula confirmada `RAM =
  file_offset + 0x8C00FF00` (válida desde offset 0x100, justo después
  del header).
- **`scripts/build_full_disasm.py`** → **`disasm/ax3201p01_full.txt`**
  (gitignored, mismo criterio que `/decrypted/` — contenido derivado
  del cart con copyright): desensamblado lineal completo del segmento
  de código, 594 960 instrucciones, generado en <1s con
  `md.skipdata = True` (necesario para no cortar en el primer literal
  pool embebido). No separa código de datos — literal pools y padding
  se decodifican como basura, hay que reconocerlos a ojo (se repite el
  patrón: función termina con `nop` de alineación, sigue un bloque
  crudo de literales de 4 bytes, código real retoma después).
- **`scripts/watch_sec1_3_17.py`**: combina el watchpoint real de
  §9.10 con una batería de acciones en vivo (`pad_seq.py`) para
  encontrar qué PC lee las 3 secciones — el método decisivo, encontró
  el hallazgo de abajo en un solo intento.
- **`scripts/analyze_sec5_dispatch.py`**: el barrido de roster de
  §12.13 (registros `tipo=0` con `entry` real, % de animaciones
  huérfanas por personaje), reconstruido y guardado en el repo (antes
  vivía sólo en `/tmp`, corregido a pedido del usuario).

### Hallazgo inicial: mecanismo de acceso a Sec1 encontrado (interpretación corregida más abajo, §15)

Con el watchpoint sobre las 3 secciones de Ash en vivo (`kofxi_2.state`)
y una batería de acciones (caminar, saltar, agachar, los 4 normales):
**una sola dirección de PC domina todos los hits, sin importar la
acción**: `0x8C0BCE94`. Primera lectura (rápida, en caliente): recibe
`(arg1: u16, arg2: byte 0-3)`, resuelve un puntero base vía sub-función,
calcula `base + arg2*2`, **lee un u16 ahí** (el hit del watchpoint), y
devuelve `base + ese_u16` — el mismo algoritmo de dos niveles ya
conocido de Sección 19. Encontrada además una función envoltorio
(`0x8C07D494`, `switch(arg2 0-3)`) y 2 funciones más del mismo
vecindario sin desensamblar (`0x8C0BD30E`, `0x8C0BC848`).

**Esta primera lectura resultó tener `arg1`/`arg2` invertidos — ver §15
para la interpretación correcta y completa**, que además conecta esto
con la Character Descriptor Table ya conocida de §9.9.

## 15. Continuación del desensamblado: la Character Descriptor Table, encontrada por código por primera vez

Pedido del usuario: seguir con las 2 funciones hermanas (`0x8C0BD30E`,
`0x8C0BC848`) de §14.

Bajando la cadena de llamadas histórica (`0x8C0BD30E` → `0x8C0BCF20` →
`0x8C0BCEE8`, y comparando con `0x8C0BCE94` → `0x8C0BCE5C`), la
interpretación de §14 quedó **invertida** — la correcta:

- **`arg1` (no `arg2`) es el que selecciona "qué personaje/slot
  activo"** — se remapea con un array de 1 byte por entrada (fijo por
  boot, `0x8C35B058` esta sesión) a un "slot físico", que indexa un
  **array de registros de 152 bytes, uno por personaje activo/cargado**
  (no sólo los 2 en pantalla — confirma que el motor mantiene resuelta
  en memoria la data de los hasta 3 miembros de cada equipo todo el
  tiempo, no sólo mientras están en pantalla).
- **Cada registro de 152 bytes ES la Character Descriptor Table ya
  documentada** (`uni_ram_analysis.md` §10 / §9.9, la de la firma
  `0xABE0,0x500,8,8`) — confirmado en vivo cruzando cada puntero del
  registro completo de Ash (`0x8C35B328` esta sesión — cerca del
  `~0x8C35B308` ya documentado, la diferencia es normal, la dirección
  absoluta cambia por boot) contra las direcciones ya conocidas de
  Sec1-18: **layout completo de campos mapeado por primera vez**
  (Sec1@+0x00, Sec4-9@+0x08-0x1C, Sec2@+0x20, Sec3@+0x24, Sec13-16@
  +0x28-0x34, **Sec17@+0x38**, Sec18@+0x3C — Sec10/11/12 NO están acá).
  Detalle completo con la tabla entera en `formato_UNI_animaciones.md`
  §3.6.
- `0x8C0BCE5C` (llamada por `0x8C0BCE94`) queda hardcodeada a leer
  siempre el campo **Sec1** del slot. `0x8C0BCEE8` (llamada por
  `0x8C0BCF20`, la cadena de "las 2 funciones hermanas" pedidas) tiene
  la forma idéntica pero lee el campo **Sec3** — mismo array de
  remapeo, mismo stride 152, sólo cambia el literal base
  (`0x8C35B21C` en vez de `0x8C35B1F8`). Esta segunda cadena además
  chequea un centinela `0xFFFF` (ya conocido de Sec18/19) y multiplica
  por 6 al final (records de 6 bytes dentro de Sec3, sin decodificar).
  **`arg2` (0-3) en realidad selecciona un sub-índice DENTRO de Sec1
  misma** (vía la función envoltorio `0x8C07D494`), no una sección
  distinta como se pensó en §14.

**No cerrado del todo**: (a) qué significan los 4 sub-índices dentro de
Sec1 (probablemente no frame_id — rango demasiado chico); (b) no se
confirmó en vivo el código que lee específicamente el campo Sec17
(`+0x38`) — puede ser otra función hermana con la misma forma, sin
identificar cuál; (c) campos sin identificar del registro (`+0x04`,
`+0x40`, `+0x44`, `+0x4C-0x50`, `+0x8C+` — este último grupo con
punteros que no matchean las secciones de Ash, hipótesis sin confirmar:
caché del oponente); (d) qué hace el código con la dirección final
calculada, no se siguió el flujo después del `rts`.

**Pendiente concreto para la próxima**: (1) confirmar quién llama al
wrapper `0x8C07D494` y de dónde sale el slot-selector real en juego
(no sólo el hardcodeado por script de prueba); (2) buscar/confirmar la
función hermana de Sec17 con el mismo patrón que `0x8C0BCEE8`; (3)
watchpoint de escritura (no lectura) sobre el resultado, o breakpoint
en la dirección de retorno, para ver qué hace el código con el puntero
final — es lo que conectaría esto con las animaciones huérfanas
grandes (ej. Shen Woo `animID 711`/`586`, §12.13).

## 16. Qué hace el código con el resultado — Sec1 codifica propiedades extendidas de golpe/efecto

Pedido del usuario: seguir con "qué hace el código con la dirección
final" (pendiente de §15).

Rastreado el único llamador del wrapper `0x8C07D494` (un solo call
site, `bsr` directo desde `0x8C07CE38`). Cadena completa (detalle
técnico línea por línea en `formato_UNI_animaciones.md` §3.7):

1. `arg1` (el slot-selector de la Character Descriptor Table) sale de
   **`player+0xEA`** — un campo nuevo, no documentado antes, distinto
   del actionID (`+0xEC`).
2. Con el puntero resuelto (índice=0), el caller escanea entradas de 2
   bytes filtrando por un bitmask derivado de **`player+0xF7`** (otro
   campo nuevo) — `neg`+`shad` sobre ese byte da un shift dinámico
   0-0x80, seleccionando la primera entrada con el bit correspondiente
   prendido. Huele a filtro por facing/dirección o sub-estado.
3. El **byte alto** de la entrada encontrada se usa como índice para
   llamar **de nuevo a `0x8C0BCE94`, esta vez con índice=4 fijo** —
   confirma que Sec1 tiene al menos 5 sub-tablas internas (0-4), no
   sólo las 4 vistas por el wrapper.
4. Ese quinto índice resuelve un **array con header de conteo +
   registros de 22 bytes (11 campos u16) cada uno**.
5. El registro se **desempaqueta campo a campo con extracción de
   sub-bits** en una struct de salida en memoria del motor: bytes
   completos, nibbles (4 bits), un valor de 5 bits, flags OR-eados
   selectivamente según bits individuales del campo 3 — la forma
   clásica de una tabla de propiedades extendidas de golpe/efecto, no
   de coordenadas de hitbox simples.

**Conclusión**: fuerte evidencia estructural de que Sec1 (accedida a
través de esta cadena completa) guarda **datos extendidos de
propiedades de golpe/efecto por movida**, consistente con la sospecha
original del usuario. **No se determinó el significado semántico de
cada sub-campo** (haría falta capturar valores reales en vivo durante
un golpe concreto y correlacionar contra el efecto visible) ni se
conectó de forma directa con las animaciones huérfanas de Sec5
(§12.13) — sigue siendo la hipótesis más fuerte, no una prueba cerrada.
Detalle técnico completo, con el mapeo de bits confirmado hasta el
campo 3 del registro, en `formato_UNI_animaciones.md` §3.7.

## 17. Captura en vivo (Ash y Shen Woo) — la hipótesis de "hit-properties" queda en duda, más un truco clave del usuario para traer cualquier personaje sin character select

Pedido del usuario: capturar los valores reales de la struct de salida
de §16, para Ash y para Shen Woo (por el hint de "una caja larga" en
un super de Shen).

**Truco del usuario, muy valioso, reusable siempre**: no hay savestate
con Shen Woo cargado, pero en `kofxi_2.state` el equipo de Ash lo tiene
en 3ª posición y el de Oswald en 2ª — un **Tag Out** normal (`B+D` =
`LK+HK` del lado de Ash, `A+C` del lado de Oswald) lo trae directo al
campo, sin necesitar navegar character select. Confirmado en vivo:
`B+D` con los dos botones en **un solo mensaje de socket** (simultaneidad
real, no "acorde creciente") dio Tag Out limpio, con Shen apareciendo
en un slot nuevo de `playerTablePtr` (`0x8C198944` esta sesión — hay
que re-escanear la tabla completa después del tag, Shen NO queda en la
dirección fija de Ash). Detalle completo, reusable para destrabar
pruebas con cualquier personaje del roster, en
`formato_UNI_animaciones.md` §3.9.

**Captura en vivo (breakpoint en `0x8C07CE98`, justo después de que
`0x8C07D114` retorna — la struct de salida es literalmente `r15` del
caller en ese momento)**: capturados valores reales para Ash-idle,
Shen-idle y Shen-golpeando-LP-real (confirmado con `pad.py`, `actionID`
pasó a `89` de verdad esta vez, a diferencia de varios intentos previos
con hold directo que no registraron el input — mismo patrón de
flakiness de siempre esta sesión).

**Resultado, honesto — complica la hipótesis de §16, no la confirma**:
la secuencia de valores capturados es **idéntica byte a byte entre los
3 casos** (Ash-idle, Shen-idle, Shen-golpeando) — un ciclo repetitivo
de período ~21, sin importar personaje ni acción. Esto no es lo que se
esperaría de una tabla de propiedades de golpe (debería cambiar al
menos al atacar) — tiene más pinta de un timer/ciclo de sistema
genérico (efecto visual de fondo, no ligado a combate) que pasa a estar
en este camino de código por coincidencia de implementación. El
mecanismo de acceso (Character Descriptor Table, Sec1 con múltiples
sub-tablas internas) sigue confirmado y es real — la conexión
específica con "hit-properties"/animaciones huérfanas de Shen Woo NO
quedó demostrada. Detalle completo, con los valores exactos capturados
y las dos hipótesis abiertas para explicar el resultado, en
`formato_UNI_animaciones.md` §3.8.

**Pendiente concreto para la próxima**: (a) buscar TODOS los
llamadores directos de `0x8C0BCE94` (no sólo el único wrapper
`0x8C07D494` ya encontrado) — puede haber otro call site sin
enumerar que sí esté ligado a golpes reales; (b) si se retoma, usar el
truco de tag de §3.9 para probar directamente el super de Shen Woo con
la caja larga (`animID 711`/`586`, §12.13) en vez de sólo normales.

## 18. Retomado 2026-08-25 — auditoría de las cajas raras de Sección 10

**12:06 -05. Pedido:** continuar investigando el formato porque algunos
archivos/supers muestran cajas raras. Se empezó por el punto abierto de
§12.13 (`Shen Woo animID 586/711`) y por los bloques extra de Sec10, para
separar geometría real de desalineación del parser.

**Herramienta nueva:** `scripts/analyze_sec10_extras.py`. Recorre todos los
`.UNI` de `fs_extracted/` usando el parser canónico, agrupa `xflags`, tamaños
de `extra`, cajas grandes y prueba una gramática candidata para registros
secundarios. Resultado global: 43 archivos inspeccionados, 133813 registros
aceptados por el parser y 471 valores distintos de `xflags`. Esta diversidad,
junto con cajas evidentemente implausibles (valores 255 y máscaras que
reinterpretan datos arbitrarios), demuestra que la firma robusta para los
142 episodios conocidos no basta para validar a ciegas todo el roster.

**Estructura nueva repetible:** dentro de `xflags=0x0077` hay 1027 payloads
que encajan exactamente como 4 bytes de prefijo + 1..4 unidades de 24 bytes:
374 con una unidad, 250 con dos, 245 con tres y 158 con cuatro. Cada unidad
es 20 bytes con la firma baja de `flags2` más 4 bytes. En Shen anim 586 se ve
directamente en los extras largos. El campo +16 de estas unidades sale del
dominio normal 0..1023 y `flags2` suele traer `0x4000`: evidencia fuerte de
capas/efectos secundarios, no frames principales. Semántica pendiente.

**Corrección importante a §12.13:** `animID 586` y `711` no son propios de
Shen ni prueban la caja larga de su super. Las geometrías exactas de `586`
frame 0 (`box_id=0x6E, half_w=118, half_h=78`) y `711` frame 6
(`box_id=0x6E, x=5, y=28, half_w=120, half_h=94`) aparecen en los **40
personajes jugables**, siempre en el mismo animID/frame. También se repiten
40/40 las cajas de 651, 712 y 897. Los payloads completos sí cambian entre
personajes, por lo que son slots/plantillas comunes parametrizadas, no un
único bloque copiado ni evidencia específica de Shen.

**Decisión:** no tocar aún la extracción ni ocultar cajas por tamaño. Primero
hay que derivar la longitud determinista de los payloads principales por
`xflags` (o encontrar el lector del engine) y marcar la procedencia/confianza
de cada registro. Ocultar las cajas grandes ahora eliminaría también datos
reales de mecánicas comunes. El siguiente blanco útil es el código que
consume Sec10 y avanza el puntero tras `xflags=0x0077`, porque resolverá a la
vez las cadenas de 24 bytes y los falsos inicios de registro.

### 18.1 Captura RAM + cruce con SH-4 — `0x0077` resuelto y corrección del parser

**12:17-12:55 -05. Entorno real:** se relanzaron `flycast-gdb` parcheado,
los pads virtuales P1/P2 y `reporter_service.py`, con autoload del savestate
2. `find_active_players.py` confirmó Ash idle en `0x8C196D3C` y Oswald idle
en `0x8C19978C`. `locate_uni_sections_live.py` ubicó Sec10 de Ash en
`0x8CD31E20-0x8CD4CCA0`. Se verificó byte a byte que el registro idle del
`.UNI` en offset Sec10 `0x1004` coincide con RAM en `0x8CD32E24`.

**Lector real encontrado:** watchpoint sobre `xflags` del idle dio el PC
`0x8C08304C` con `r0=0x8CD32E36` (dirección exacta vigilada) y
`r5=0x8CD31E20` (base Sec10). El desensamblado demuestra que es
`mov.w @r0,r0` dentro de la función `0x8C082D78`, que lee el registro,
decodifica cajas y avanza un cursor de entrada guardado en stack. Se agregó
`scripts/watch_sec10_record.py` para repetir la captura con validación
archivo↔RAM.

**Regla de longitud encontrada en código:** después de leer `xflags`, la
función extrae sus nibbles y despacha handlers mediante las tablas en
`0x8C12A7E0` y `0x8C12A850`. Cada handler retorna en `r0` la cantidad de
bytes consumida y el caller la suma al cursor (`0x8C0833C8-0x8C0833CC`,
`0x8C0833E4-0x8C0833E8`). Para nibble `7`, el handler es
`0x8C083CF2`: lee un u16 y retorna **2** en `0x8C083D72`. Por ello
`xflags=0x0077` consume exactamente **4 bytes** (2+2). Esto ya no es
hipótesis estadística: está cerrado por código del motor.

**Corrección de la conclusión estática de más arriba:** las 1027 supuestas
"cadenas secundarias" eran registros principales reales. El parser sí
saltaba correctamente los primeros 4 bytes, pero rechazaba el siguiente
registro cuando `u16@+16 & 0xFFF >= 1024` (ejemplo real `0x0A1D`). El campo
tiene **12 bits completos**, rango 0..4095; 1024 era la capacidad de la
tabla de animaciones, no el límite de referencias de frame/sprite. Se quitó
esa condición de `_is_anim_record_start` en `src/pal_uni_parser.py`.

**Impacto medido sobre los 43 `.UNI`:** registros recuperados subieron de
133813 a **166337** (+32524). Las cajas grandes detectadas bajaron de 3477
a **2067**, porque mucha basura que antes quedaba agrupada/desalineada pasó
a segmentarse en sus registros reales. En `xflags=0x0077`, los extras de
4 bytes subieron de 33938 a **55845** y las 1027 cadenas falsas desaparecen
por completo. Aún quedan longitudes anómalas para otros `xflags`; toca
extraer las reglas de los demás handlers antes de declarar cerrado Sec10.

> **Corregido el 2026-10-19 (segunda vuelta).** Aquella conclusión era a medias:
> quitar la condición `>= 1024` aceptó **registros fantasma**. El campo no tiene
> 12 bits: el runtime usa **10 bits** para el `frame_id` y los bits 10–11 son
> flags (`slot+0x15`). La frontera correcta no es una firma sino el consumo
> determinista del `uni_decode_animation`; con ella el corpus da 151639 registros
> (no 166337) y **134244** con el parser de entonces, porque el parser además se
> saltaba registros con esos bits altos. Arreglado en `src/pal_uni_parser.py`
> (`_decode_record`): ver
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).

**Traza adicional:** `scripts/trace_sec10_reader.py` usa breakpoint de
software en `0x8C08304C` (más fiable que los stops ruidosos del watchpoint)
y mapea el cursor vivo a animID/frame. Alcanzó a confirmar frames 3/4/5 de
anim 0 de Ash antes de que Flycast se degradara fuertemente: 58 stops
tomaron varios minutos porque la función también procesa otros jugadores/
entidades. Al terminar esta captura los procesos del entorno ya no quedaron
activos; para continuar hay que relanzar el checklist normal.

### 18.2 Auditoría de la corrección experimental — rechazada antes de tocar la DB

Al extender la idea a todos los nibbles bajos se extrajo la tabla completa
de handlers en `0x8C12A7E0`: tamaños de retorno por índice
`[0,0,2,2,4,2,4,2,2,2,4,6,0,0,2,4]`. También se confirmó por código que
`0x4000` y `0x8000` recorren unidades de 4 bytes con bits de continuación
distintos. Aplicar esas longitudes directamente después del bloque de cajas
redujo las cajas grandes globales de 3477 a 1065, un resultado que parecía
prometedor.

**Pero el control decisivo con Germinal lo invalidó:** la DB canónica previa
tiene anim 185 = 59 frames/104 ticks y anim 186 = 20 frames/62 ticks, y esos
20 frames de la fase 209 fueron verificados en runtime en §12.12/§12.13. El
parser experimental devolvía sólo 12/3 (y después 59/20 al restaurarlo).
La causa conceptual es que el cursor que avanzan los handlers SH-4 no se
mapea uno-a-uno al comienzo de `r.extra` calculado por el parser actual; la
función procesa campos variables intercalados y no se puede trasplantar sólo
la suma de retornos.

**Decisión y estado seguro:** se revirtió por completo el cambio productivo
de `src/pal_uni_parser.py`; no se reconstruyó `data/kofxi.db`. Germinal vuelve
a 59/20 y el parser queda idéntico al estado previamente validado. La tabla
de handlers permanece como hallazgo de ingeniería inversa, marcada parcial
en el documento canónico. Para avanzar hace falta mapear el cursor completo
de `0x8C082D78` campo a campo o capturarlo con un watchpoint filtrado por PC,
sin asumir dónde empieza el payload lógico.

### 18.3 Germinal — auditoría parcial de las cajas de animaciones 185/186 y filtro de debugging

**13:20-15:10 -05.** Con el parser canónico se revisaron las animaciones que
corresponden a Germinal: actionID `208` (arranque/teletransporte) apunta a
animación `185` y la fase de conexión `209` usa `entry=135` → animación `186`.
Los conteos estáticos se mantienen en **185 = 59 registros / 104 ticks** y
**186 = 20 registros / 62 ticks**, por lo que no se modificó la DB ni la
segmentación productiva.

Hay cajas que explican el aspecto “raro”, pero todavía no su semántica final:

* anim185, registro 0: slot 2, `box_id=0`, parámetro visual 118,
  `x=18`, `y=60`, colisión `half_h=17`, `half_w=128`;
* anim185, registro 37: slot 0, parámetro visual 58, `x=2`, `y=104`,
  `half_h=48`, `half_w=64`;
* anim185, registro 38: misma familia, pero `half_h=0`, `half_w=64`;
* anim185, registro 43: slot 1 `box_id=0`, parámetro 121, `x=98`,
  `y=112`, `half_h=16`, `half_w=64`, más slot 2 de tipo `0x1`;
* anim186, registro 4 repite la geometría de anim185/43 salvo que el
  último byte de la caja de slot 1 es `0` en vez de `64`.

Estos valores son registros válidos y no deben ocultarse por tamaño. La
diferencia `64 → 0` puede ser una caja inactiva, herencia/estado especial o
un campo que el visor aún interpreta como colisión; no se la promovió a una
regla del formato sin una captura durante la conexión real.

**Infraestructura de captura:** se agregó `scripts/capture_germinal_sec10.py`.
Valida el registro byte a byte entre `.UNI` y Sec10 en RAM, arma un watchpoint
del `xflags` exacto y prepara la secuencia de 3 barras + Sans-Culottes +
`QCFx2+E`. La captura todavía no cerró: tras reinicios de pads/Flycast y foco
de ventana, los comandos llegaron a los daemons pero ambos sockets dejaron
`actionID=0` en los probes; falta verificar el mapeo efectivo SDL→jugador y
repetir con una ronda fresca antes de atribuir el `0` de anim186/4 a una
semántica concreta.

**Corrección de rendimiento validada en paralelo:** el stepping de VBlank se
hizo opt-in (`QKofxiFrame` + `request_frame_stop()`); conectar GDB ya no
detiene el juego en cada frame. El filtro de lectura se compara contra el PC
de la instrucción SH-4 vigente en el hilo del intérprete, y `watch_sec10_record`
dio 0 hits durante 6 s para anim185/586 inactiva y 3/3 hits en
`0x8C08304C` para el registro idle activo. `frame_wait.py` conserva el
stepping determinista cuando se solicita explícitamente.

**Pendiente siguiente:** relanzar pads y Flycast juntos, confirmar primero un
LP que cambie el `actionID` de Ash y repetir la captura sobre anim185/43 y
anim186/4. Sólo si el PC filtrado `0x8C08304C` coincide durante el super se
debe mapear el cursor de extras y decidir si `half_w=0` es inactividad,
herencia o una caja efectivamente degenerada.

## 19. Continuación 2026-08-25 (misma sesión) — Germinal reproducible end-to-end, y un segundo lector de Sec10 encontrado

**15:00-16:30 -05 aprox.** Se retomó exactamente el pendiente de arriba.
Antes de tocar nada se relanzó el entorno completo (pads, `reporter_service`,
`flycast-gdb` con `SavestateSlot=2`) — **nota de proceso nueva**: el mapeo
`pad_seq.py P1/P2` → jugador real del juego (Ash vs Oswald) **no es estable
entre boots** de `flycast-gdb`, aparentemente por el orden en que SDL
enumera los joysticks virtuales. Verificarlo con un probe barato (`--probe-only`
de `capture_germinal_sec10.py`, o cualquier LP suelto) **cada vez que se
relanza el emulador**, nunca asumirlo del boot anterior. Además, `pkill` y el
relanzamiento de `flycast-gdb` deben ir en llamadas de Bash **separadas**
(no encadenadas con `;`) — encadenarlos hizo que el proceso ni siquiera
arrancara un par de veces esta sesión, sin error visible en el log.

### 19.1 Sans-Culottes: la técnica "ola de pie" documentada en §12.7/§12.12 estaba mal explicada — hace falta agacharse

El usuario propuso probar A,B,C,D **con Ash agachado** en vez de parado,
razonando que un LP parado lejano (`89`, con recovery largo) traba el resto
de los botones de la ola. La hipótesis específica ("far A" vs "close A") no
se sostuvo tal cual: LP agachado (`90`, nuevo — confirmado en vivo, no sólo
predicho por el espaciado 90/93/96/99 de `plan_debugging_runtime.md` línea
~1281) también se traba solo, y de hecho con un recovery **más largo** que
el LP parado lejano (no volvió a idle en 29 frames de ventana en una prueba
aislada). Pero la **técnica completa** (agachado, A→B→C→D con solape
rodante, mismos parámetros de `overlap=4` de §12.7) sí activa Sans-Culottes
de forma limpia y repetible: confirmado **4 veces** en boots separados esta
sesión, siempre con la misma firma `[90,90,…,90,5,5,195]` (crouch LP → breve
`5`=agachado-idle → `195`).

**Corrección real a §12.12**: el meter gastado es **224 (2 barras)**, no 336
(3 barras) — medido de forma consistente `336→112` en cada activación
limpia (confirmada por caída real de meter, no sólo por leer `195` una vez;
ver 19.2 sobre el falso positivo). El dato de "3 barras" de §12.12 pudo haber
sido una atribución incorrecta del costo real de otra cosa, o simplemente un
error de medición de esa sesión — no se investigó más a fondo, pero el dato
de hoy es más sólido (4 repeticiones limpias, siempre igual).

Etiqueta nueva para `COMMON_ACTION_LABELS`: `90` = **crouching LP**
(confirmado en vivo; los otros 3 del patrón, `93`/`96`/`99`, siguen sin
confirmar directamente pero el espaciado ya tenía buena evidencia estática).

### 19.2 Gotcha metodológico: `action()==195` puede ser un falso positivo de 1 frame sin costo real

En un intento aislado, `action()` leyó `195` por exactamente 1 muestra y
volvió a `0` 19 frames después **sin que el meter se moviera** (se quedó en
336). El usuario, mirando la pantalla en simultáneo, confirmó que no pasó
nada visible. La causa más probable: un valor transitorio compartido en el
mismo actionID durante alguna transición de estado (agachado→de pie u
otra), no una activación real. **Fix aplicado**: la condición de activación
ahora exige `action()==195 AND meter<300` (el meter cae de inmediato en una
activación real), no sólo ver `195` una vez. Ver el mismo patrón ya
documentado para "single-frame-blip false positive" — vale la pena
recordarlo para cualquier lectura futura de actionID basada en polling
discreto: un solo frame de un valor no es suficiente evidencia por sí solo
si hay una acción con consecuencias medibles (costo de recurso, cambio de
posición) que se puede usar para confirmar.

### 19.3 El hallazgo decisivo: la pose de activación bloquea el reconocimiento de motion inputs — hay que esperar a que Ash vuelva a idle

Con la activación ya resuelta, **todos** los intentos de `QCFx2+E` (Germinal)
disparados **inmediatamente** al confirmar `195` (mismo patrón que
documentaba §12.12 como exitoso) fallaron de forma **100% reproducible**
(4+ intentos limpios): `action()` quedaba pegado en `195` durante toda la
ventana del motion, sin ninguna transición direccional real. Un chequeo de
cordura descartó una regresión general del pipeline de inputs: la **misma
técnica exacta** (mismos `step()`, mismas 5 direcciones, mismo `pad_seq.py`)
disparó **Pluviose limpio** (`194`) desde idle normal en el primer intento.

El usuario diagnosticó la causa real: la pose de activación de
Sans-Culottes (`action=195` mientras se reproduce) **bloquea el
reconocimiento de motion inputs mientras está jugando** — hay que esperar a
que Ash **vuelva a idle** (la pose termina, `action` cae a `0`) antes de
meter el input de Germinal. El **buff visual (amarillo) sigue activo mucho
más tiempo que la pose** — son dos campos/mecanismos distintos, confirmado
por el usuario mirando la pantalla en vivo: a los ~14.3s reales (interprete
lento hoy) Ash ya estaba de nuevo en idle normal pero **seguía amarillo**:
el buff en sí duró **más de 90s reales** en esa medición (interprete a
~9 frames/s reales por el enlentecimiento documentado en
[[feedback_flycast_session_degrades]], sin encontrarse un campo de memoria
que trackee el timer del buff directamente — sólo evidencia visual).

**Medición dura de la pose de activación** (en frames reales de VBlank-hook,
independiente de la velocidad del intérprete): **126-135 frames** consistente
en 4 mediciones separadas, siempre volviendo a `action=0` en ese rango antes
de que el input de Germinal pueda registrar.

**`capture_germinal_sec10.py` actualizado**: `sans_wave()` ahora hace la ola
agachada (no de pie) y se agregó una espera explícita post-activación
(`while action() != 0: step(1)`, tope 300 frames) antes de armar el watch y
mandar el motion. Con este cambio, **Germinal se confirmó disparando de
verdad**: `actual=208` tras el motion, y en una repetición con watch sin
filtro se vio la transición completa hasta `action=209` (fase de conexión).
El usuario confirmó visualmente el efecto completo: Ash teletransportado al
otro lado de la pantalla, oponente con el debuff (tinte azul).

### 19.4 Segundo lector de Sec10 encontrado en vivo: `0x8C082F3C`, dentro de la misma función que `0x8C08304C`

Con Germinal ya reproducible, se repitió el objetivo original de §18
(inspeccionar la lectura real de anim185/43 y anim186/4 durante el propio
Germinal). El watch **filtrado por PC** a `0x8C08304C` (el único lector
conocido hasta ahora, encontrado en §18.1 observando la animación idle)
**nunca disparó** durante Germinal, ni para anim185/43 ni para anim186/4,
pese a que `actual=208`/`209` confirmaban que la animación sí se estaba
reproduciendo. Quitar el filtro de PC reveló la causa: **hay un segundo
punto de lectura**, `0x8C082F3C`, que sí dispara — 8/8 hits limpios sobre
`anim186/seq4 + 0x12` (el campo que el parser llama `xflags`) durante una
repetición real de Germinal, con `r2` apuntando exactamente a la dirección
vigilada y el contenido de memoria idéntico al archivo (`0x03CC`, sin
mutación en runtime).

El desensamblado (`disasm/ax3201p01_full.txt`, función completa
`0x8C082D78`-`0x8C0831B8`) muestra que **ambos PCs están dentro de la misma
función**: `0x8C082F3C` (`mov.w @r2,r3`) vive dentro de un bucle de hasta 3
iteraciones (`0x8C082EFC`-`0x8C08303A`, contador en `@(48,r15)`, cursor móvil
en `@(52,r15)`/r2, avanzando de a 2 bytes por vuelta) que decodifica campos
extra empaquetados — muy probablemente los campos `extra1`/`extra2` de las
`HitboxRect` ya conocidas del parser (el registro de anim186/seq4 tiene 2
hitboxes con `extra1/extra2` reales: `(16,0)` y `(14,14)`). `0x8C08304C`
(`mov.w @r0,r0`, el lector original de §18.1) está **después** de ese bucle,
leyendo el siguiente valor de 2 bytes con un cursor distinto (`r0`).

**Lo que esto implica, sin cerrar todavía**: el byte que el parser etiqueta
`xflags` (offset +18 del registro base de 20 bytes) fue leído en runtime por
el camino del **bucle de sub-campos**, no por el camino que en §18.1 se
asumió como "el lector de xflags". Verificado el layout de bytes del `.UNI`
(`anim186` records 0-6, esta vez sumando bien `20 + 6*popcount(hitbox_mask)
+ len(extra)`): **no hay ningún hueco** — el fin calculado de cada registro
coincide exacto con el offset del siguiente en los 6 casos revisados
(`seq=4`: `0x8574 + 20 + 12(2 hitboxes) + 8(extra) = 0x859C` == offset real
de `seq=5`). **Corrección a una primera lectura apurada de este mismo
hallazgo**: se había calculado mal el fin de `seq=4` olvidando sumar los 12
bytes de sus 2 hitboxes (`hitbox_mask=0x06`), lo que parecía un hueco de 12
bytes sin explicar — no existe tal hueco, la segmentación del parser es
consistente. El hallazgo real que sigue en pie es sólo el del PC: la
lectura got by watch en `record_addr+18` vino de `0x8C082F3C` (dentro del
bucle), no de `0x8C08304C`.

Con el layout limpio, `record_addr+18` es inequívocamente el **último u16
del header de 20 bytes** (`xflags`), **antes** de que empiecen los
hitboxes en `+20`. Que el bucle de `0x8C082EFC` lo lea con su cursor móvil
(en vez de haber sido ya consumido por un lector previo tipo `0x8C08304C`)
encaja con la hipótesis ya escrita en `formato_UNI_animaciones.md` §2.3/línea
153: para `xflags=0x0077` se sabía que el motor despacha por **nibble** y
que el handler del nibble `7` consume el propio valor de xflags como datos
(2 nibbles×7 = 4 B). Para `seq=4`, `xflags=0x03CC` — nibbles (LSB→MSB)
`C,C,3,0` — es un valor **distinto** al `0x0077` ya estudiado, y probablemente
dispara handlers distintos de la misma tabla (`0x8C12A7E0`, tamaños por
índice `[0,0,2,2,4,2,4,2,2,2,4,6,0,0,2,4]` de §18.2 — índice `0xC`→tamaño
`0`, lo que podría explicar por qué el bucle a veces sale temprano vía el
`bra 0x8c083034` visto en el desensamblado). **No confirmado todavía**: falta
trazar bit a bit qué nibble de `0x03CC` gobierna cuántas de las 3 iteraciones
del bucle realmente se ejecutan, y si el u16 en `record_addr+18` termina
convertido en una de las cajas (`half_w`, etc.) o en otro campo. Pendiente
real para la próxima: leer el desensamblado **entre el inicio de la función
y `0x8C082EFC`** con cuidado (qué decide el conteo de iteraciones) y cruzarlo
con la tabla de nibbles.

### 19.5 La pregunta original de §18.3 CERRADA — el bug no era del parser, era de lectura de campos (`extra2`, no `half_width`)

Retomando el mismo día: el desensamblado de 19.4 resultó ser una pista real
pero **tangencial** — `xflags` (offset+18) y la geometría de las cajas
(offset+20 en adelante) son campos completamente distintos, y el watch de
19.4 vigilaba el primero, no el segundo. La respuesta real estaba más
simple, en el propio parser: `src/pal_uni_parser.py`, clase `HitboxRect`
(línea 396+), documenta explícitamente que los **nombres de los campos del
dataclass son alias legacy que NO corresponden al orden real de bytes**:

```
half_width  → byte 0 = visual_param   (NO es half-width)
box_id      → byte 1 = box_id         (correcto)
half_height → byte 2 = y_center       (NO es half-height)
y_offset    → byte 3 = x_center       (NO es y offset)
extra1      → byte 4 = collision_half_h  (el half-height REAL)
extra2      → byte 5 = collision_half_w  (el half-width REAL)
```

Todas las lecturas de §18.3 (hechas a mano contra hex crudo) ya usaban la
semántica correcta de bytes; el error habría estado en volver a leer el
dataclass por nombre de campo sin este mapeo. Con los nombres correctos,
comparando ambos registros directo desde el parser:

```
anim185/seq43 slot1: visual_param=121 box_id=0 y_center=112 x_center=98
                      collision_half_h=16 collision_half_w=64
anim186/seq4  slot1: visual_param=121 box_id=0 y_center=112 x_center=98
                      collision_half_h=16 collision_half_w=0
```

Idénticos en todo salvo `collision_half_w`: `64` (anim185, fase de
teletransporte/dash) vs `0` (anim186, fase de conexión del golpe) — y slot 2
en ambos es idéntico (`63,1,29,11,14,14`). Diferencia real de un solo byte,
sin ambigüedad de parser.

**Barrido de todo `fs_extracted/` (133813 registros, 49066 hitboxes) por
`box_id`**: `box_id=0` tiene `collision_half_w=0` en **3655/4698 = 77.8%**
de sus apariciones — un contraste enorme contra cualquier otro box_id común
(`box_id=1`: 2.5%, `box_id=2`: 0.9%, `box_id=3`: 0.5%...). **Conclusión:
`collision_half_w=0` es la codificación normal y deliberada de "caja
inactiva" para `box_id=0` específicamente**, consistente en todo el roster
— no es corrupción, no es un artefacto de segmentación del parser. Lectura
narrativa coherente con Germinal: durante el dash/teletransporte (anim185)
esa caja slot1 (`box_id=0`) está activa con `half_w=64`; en el frame exacto
de conexión (anim186/seq4) el motor la apaga (`half_w=0`) porque el golpe
ya impactó y no hace falta seguir aplicando daño ese mismo hitbox cuadro a
cuadro. **§18.3 queda cerrado** con esta explicación.

> **Corrección (19 octubre 2026).** El barrido de 49066 cajas sale del parser
> heurístico: con la frontera del runtime (`parse_animation_table` camina los
> registros como `uni_decode_animation`) el fichero tiene **48342** cajas y
> **ninguna** con `box_id=0` ni `collision_half_w=0` — el `.UNI` sólo codifica
> cajas definidas. Los 3655/4698 casos de `box_id=0` son de la **tabla de cajas
> del motor** capturada en runtime (el recuento de 4698 coincide con las
> capturas de `artifacts/`), y ahí `half_w=0` sigue siendo el apagado
> deliberado. La conclusión sobre el significado del campo no cambia; sí
> cambia que no se sostiene con un barrido del fichero. Ver
> [uni-animations.md](../architecture/formats/uni-animations.md) §2.2.
>
> **Y el `box_id ≥ 128` de 49 cajas ya está resuelto** (19 octubre 2026): el
> runtime lee el byte del id enmascarado con `& 0x7F` en las cajas 0-3
> (`uni.c:3968`) y con el byte entero en las 4-5 (`uni.c:3986`), así que el
> parser aplica la misma máscara; las capturas del motor no muestran ningún id
> ≥ 0x80 en los slots 0-5. Ver
> [sec10-box-id-mask-2026-10-19.md](../research/animation/sec10-box-id-mask-2026-10-19.md).

Nota aparte, útil para el visor: si el código del viewer alguna vez lee
`HitboxRect` por los nombres de campo del dataclass en vez de por las
`@property` corregidas (`visual_param`, `y_center`), va a mostrar
`half_width`/`half_height` con la semántica vieja incorrecta — revisar
`uni_editor.py` u otro consumidor si se nota algo raro en las cajas del
visor.

### 19.6 Hallazgo del desensamblado (19.4) que sigue en pie, sin cerrar

Aunque no explica el caso de §18.3, el segundo lector de Sec10
(`0x8C082F3C`, dentro de `0x8C082D78`) y el bucle condicional de hasta 3
iteraciones que arma sigue siendo un hallazgo real y sin cerrar del todo:
se confirmó que el cursor de ese bucle **arranca exactamente en el propio
campo `xflags` del registro** (no en `record+20`), y que la iteración 0
siempre se ejecuta (el bit correspondiente del flag local nunca se setea),
mientras que las iteraciones 1 y 2 se saltan condicionalmente según bits
`0x10`/`0x20` de un byte leído en `contexto+30` (dentro del bloque de
hitboxes del propio registro, para este caso concreto cae en el
`collision_half_h` de la caja slot 2). Esto es consistente con la hipótesis
ya escrita en `formato_UNI_animaciones.md` línea 153 (el handler del nibble
`7` de `xflags=0x0077` consume el propio valor como datos) — `xflags=0x03CC`
(nibbles `C,C,3,0`) parece disparar un mecanismo hermano para nibble `C`.
Sigue pendiente, si se retoma: confirmar con la tabla de handlers de
§18.1/§18.2 (`0x8C12A7E0`) qué significa exactamente que el nibble bajo sea
`C`, y si el u16 de `xflags` "reinterpretado como dato" termina usándose
para algo observable (no parece afectar la geometría de las cajas, que es
un campo aparte).

### 19.7 Shen Woo — Torahyou Rengeki (qcf,qcf+K), primer super de otro personaje con whiff/hit separados en vivo

Pedido del usuario: dado que Germinal reveló un patrón claro
(whiff/startup en una animación, conexión en otra), estudiar los supers de
Shen Woo que el FAQ describe con el mismo patrón — específicamente
**Torahyou Rengeki** (`qcf,qcf+K`, "headbutt, then does a short autocombo
if it hits") y **Tatsu! Geki Ken** (`qcf,qcf+P`).

**Truco de tag reusado de §3.9**: no hace falta character select — Shen es
la 3ª posición del equipo de Ash en `kofxi_2.state`; `LK+HK` en un solo
mensaje de socket sobre el lado de Ash lo trae al campo. Dirección de esta
sesión: `0x8C198944` (misma que en §17 — parece estable para este
savestate). Confirmada la identidad con `locate_uni_sections_live.py`
contra `fs_extracted/0008_0002.UNI` antes de tocar nada.

**Torahyou Rengeki — CERRADO, con datos limpios de ambos casos**:

- **Whiff** (Shen y Oswald a 349u de distancia, sin contacto):
  `actionID` queda en **218** todo el tiempo, resuelve solo a `0` sin pasar
  por ningún otro estado — `entry=143`→**animID 172** (8 registros).
- **Hit** (Shen teletransportado a 67u de Oswald con
  `client.write_mem(SHEN+0x000, ...)`, mismo mecanismo de §12.7): la
  secuencia es idéntica hasta el golpe, pero en cuanto Oswald entra en
  hitstun (`oswald_action` 0→382→306) **Shen transiciona de 218 a 219**
  automáticamente — `entry=144`→**animID 173** (31 registros, mucho más
  larga que la de whiff: es literalmente el autocombo del FAQ). A
  diferencia de Germinal, **este `219` es una entrada de Sección 5 normal
  y alcanzable** (`type=1`), no una fase oculta tipo `209` — más simple de
  lo esperado.

**Comparación de cajas (`animID 172` vs `173`)**: no aparece el patrón de
Germinal (`box_id=0` con `collision_half_w` variando 64↔0) en ninguna de
las dos. Los `box_id` de ataque real (`72`, `62`, `112` — todos ≥32, rango
"attack" de `boxtypes.lua`) sólo existen en `173` (la versión de hit,
lógico: el whiff nunca necesita reafirmar una caja de golpe adicional
porque el autocombo no se ejecuta). Nada resultó "raro" en el sentido de
Germinal para este super en particular — puede que la caja rara que
recordaba el usuario esté en otro de los dos DM/LDM de Shen, sin revisar
todavía (ver pendientes).

**Tatsu! Geki Ken (`qcf,qcf+P`) — identificado pero sin cerrar,
datos ruidosos**: un intento de probar el whiff moviendo a Shen lejos con
la misma técnica de escritura directa de posición dio un resultado extraño
— la posición leída después no coincidía con lo escrito (`SHEN` terminó en
`748`, no en los `400` escritos; `OSWALD` también se había movido solo, de
`964` a `1223`, sin que nadie lo tocara) y `oswald_action` saltó a `350`
en el mismo frame que el input de Shen, a **475 unidades** de distancia —
demasiado rápido y lejos para ser un hit real confirmado, más probablemente
ruido/movimiento no relacionado (¿AI del CPU?, no investigado). El único
dato limpio que sale de ahí: `actionID=216` → `entry=141`→**animID 168**
aparece en el input de LP con el motion, así que **al menos una fase de
Tatsu Geki Ken es `216`/animID 168** — falta repetir con una prueba de
posición más controlada (confirmar el write con un `wait_frames` antes de
leer, y no asumir que ninguno de los 2 personajes se mueve solo entre
escritura y lectura) para separar whiff de hit limpio, igual que se hizo
con Torahyou.

### 19.8 Tatsu! Geki Ken retomado con medición cuidadosa — A y C son movidas realmente distintas, y aparece la "caja rara" que recordaba el usuario

**Causa del dato ruidoso de §19.7**: el `write_mem` directo a `+0x000`
**no alcanza** para teletransportar — el juego lo pisa en 1-2 frames si no
se escriben también los "espejos" ya documentados en `plan_debugging_runtime.md`
línea ~3217/3576 (`+0x00A`, `+0x00E`, `+0x012`, `+0x03C`), que se habían
dejado de usar por error en la prueba anterior. Con los 5 offsets escritos
juntos el teletransporte sí pega y se sostiene. **Nota nueva de esta
sesión**: incluso con los 5 offsets, el motor clampea valores extremos (una
distancia objetivo de 1500-1800 terminó en ~500-580 reales) — el rango
práctico de teletransporte por esta vía es de **~440 a ~1500** en X
aproximadamente, no lo que se escriba literalmente. **Causa probable del
freeze de 30+ min** de §19.7: escribir la posición **mientras el personaje
estaba a mitad de animación** (justo después del input de Tatsu Geki Ken,
sin esperar a que ambos volvieran a idle) - corregido acá exigiendo
`action()==0 AND oswald_action()==0` antes de cada teletransporte.

**Resultado limpio, las 4 combinaciones (A/C × lejos/cerca), reusando el
mismo Shen en `0x8C198944`**:

| Test | Distancia real | Secuencia de `actionID` de Shen | Oswald |
|---|---|---|---|
| A lejos (whiff, ~500u) | 500 | `216` sostenido (140 frames) → `0` | `0` todo el tiempo |
| C lejos (whiff, ~464u) | 464 | `217` sostenido (140 frames) → `0` | `0` todo el tiempo |
| A cerca (hit, ~70u) | 70 | `216` sostenido, **sin cambiar** cuando conecta | `0`→`359` (hitstun) |
| C cerca (hit, ~49u) | 49 | `187`→`198`→`224` (3 fases) | `0`→`305` (hitstun, durante `198`) |

**Hallazgo grande #1 — A y C son estructuralmente distintas, no la misma
animación con botones distintos**: A usa **una sola animación** (`216`→
animID168) tanto para whiff como para hit — Shen ni se entera de si
conectó o no a nivel de `actionID` propio (coincide con "no-recovery
knockdown" del FAQ: un solo golpe, sin fase extra). C en cambio tiene
**tres animaciones separadas por rama**: `217`→animID169 si arranca sin
nadie en rango (whiff puro, nunca se ve `187`/`198` en absoluto — no es un
branch a mitad de animación como Germinal o Torahyou, la decisión ya está
tomada desde el primer frame), o `187`→animID181 (arranque corto, 6
registros) seguido de `198`→animID144 (fase activa donde conecta el golpe,
14 registros) seguido de `224`→animID183 (recuperación/aterrizaje, **la
MISMA entrada oculta tipo=0 que se había atribuido por error a Torahyou en
§19.7** — pertenece a Tatsu Geki Ken C, no a Torahyou).

**Hallazgo grande #2 — la caja rara, encontrada**: comparando animID168 (A)
contra animID169 (C whiff) registro a registro son casi idénticos (mismos
`xflags`, mismas cajas `box_id=0`/`half_w=0` "apagadas" en `seq=14,15,17,18,20`
— el mismo patrón de §19.5), **salvo que animID169 tiene un registro extra,
`seq=16`, que animID168 NO TIENE EN ABSOLUTO** (no es que esté apagado, el
registro no existe):

```
animID169 (C) seq=16: xflags=0x03A7 dur=5 slot=2 box_id=0 vp=127 y=115 x=1
                       half_h=0 half_w=128
```

Un `box_id=0` con `half_w=128` — grande y genuinamente activo (no `0` como
el patrón "apagado" de §19.5), sostenido 5 ticks, presente **sólo en la
versión C**. Encaja con la nota del FAQ ("A is immune to low attacks, C to
high/mid-level attacks") — buen candidato a ser la caja de
invencibilidad/prioridad específica de la versión C, ausente en A porque A
tiene una propiedad de invencibilidad distinta (probablemente codificada
en otro lado, no en una hitbox `box_id=0`). **No confirmado en runtime
todavía** (haría falta un breakpoint sobre el consumo de esa caja
específica, como se hizo para Sec10 en §18-19.4, para probar que el motor
la usa como invencibilidad y no como otra cosa) — pero es la primera "caja
rara tipo Germinal" real encontrada en Shen, tal como pedía el usuario.

### 19.9 `half_w=128` de animID169/seq16 CONFIRMADO en vivo — lectura real del motor, no artefacto

Pedido del usuario: confirmar con un breakpoint en vivo que la caja rara de
§19.8 (`box_id=0`, `half_w=128`, sólo en `animID169`) es realmente
consumida por el motor. Watch de lectura **sin filtro de PC** sobre el
byte exacto (`record_addr + 0x19`, el `half_w` dentro del bloque de
hitbox — único hitbox del registro, `hitbox_mask=0x04` → posición 0 en el
bloque, bytes `+0x14..+0x19`), con Shen a 500u de Oswald (mismo
posicionamiento de §19.8 que da whiff/`217` confirmado) y disparando
`qcf,qcf+C` real.

**Resultado: 10/10 hits, todos en el mismo PC conocido `0x8C08304C`**
(el lector original de §18.1, no el bucle de sub-campos de §19.4/19.6 —
`xflags=0x03A7` de este registro dispatcha distinto que el `0x03CC` de
Germinal). El registro leído es `r0=record_addr+0x18`, un `mov.w @r0,r0`
que trae **2 bytes de una sola vez**: `+0x18` (`collision_half_h`) y
`+0x19` (`collision_half_w`) empaquetados como un solo u16 — el motor los
lee juntos, no por separado. Contenido en RAM idéntico al archivo
(`0x80` = 128, sin mutación), y `action()` de Shen seguía en `217`
(animID169 activo) en el momento de la captura — **confirma que la
lectura ocurre durante la reproducción real de la animación de whiff de
Tatsu Geki Ken C**, no es un artefacto de parser ni una lectura fuera de
contexto.

**Lo que esto NO prueba todavía**: que el valor `128` se use
específicamente como invencibilidad (la hipótesis de §19.8, por la nota
del FAQ). Confirmar eso requeriría trazar qué hace el código con el u16
leído en `r0` después de este punto (probablemente comparado contra el
estado de las cajas del oponente en la misma función `0x8C082D78`, o
usado más adelante por el sistema de colisión) — no se investigó más
allá de esta sesión. Lo que sí queda establecido con evidencia dura: el
dato es real, se lee en el momento correcto, y el mecanismo de lectura es
el mismo lector de Sec10 ya conocido y validado desde §18.1.

**Pendientes concretos para retomar Shen**:
1. Si se quiere cerrar la semántica de invencibilidad de verdad: trazar
   el uso del valor de `r0` después de `0x8C08304C` en este contexto, o
   hacer una prueba de daño (Oswald atacando a Shen durante los 5 ticks
   de `seq=16`) para ver si el golpe conecta o no.
2. Revisar el LDM Bakuten (`C,A,B,C`) — **bloqueado, no es un problema de
   técnica**: el usuario confirmó que Shen no es el líder del equipo en
   este savestate, y sin encontrar el flag de líder (pendiente histórico
   de §12.7/12.8, nunca resuelto) el LDM es estructuralmente inejecutable
   para él. No reintentar sin resolver el flag primero.
3. Revisar los especiales no-DM con branch de hit (`qcb+A→qcf+A` Fuku Tora
   Geki→Kanyuu Ryugeki, o `hcb,f+P` Koukuzure Geki, "now does damage on
   both hits") — mismo patrón potencial, menor prioridad porque no son
   supers.

### 19.10 Quick Shift sobre Tatsu Geki Ken C — bug metodológico grande encontrado, mapping sin cerrar

Pedido del usuario: mapear con qué `actionID`/frames de Tatsu Geki Ken C
se puede cancelar a Quick Shift (`AC` = `LP+HP` simultáneo, fresco) y con
cuáles no — recordaba que de lejos sí se podía pero de cerca (point-blank)
no.

**Bug metodológico grande, encontrado en el camino**: las primeras ~10
mediciones de este intento dieron `QS=no` uniforme, pero un control
directo — reproducir el escenario EXACTO de §12.10 (Ash, LP normal contra
Oswald a 68u, golpe conecta en frame 13, `AC` mandado ahí mismo) — mostró
`85→86→87` (la secuencia real de activación de Quick Shift, documentada
en §12.10) y **se quedó en `87` sin resolver dentro de la ventana de
observación usada** (60-80 frames). Extendiendo la ventana, se confirmó
en vivo que un **tercer personaje del equipo (`0x8c197b40`, no Ash ni
Shen) entró activo con `actionID=0`** — Quick Shift sí se disparó, sólo
que tarda **más de 150-160 frames reales** en resolverse del todo, muy
por encima de los 60-80 usados en todas las mediciones anteriores de esta
sub-sesión (y muy por encima de los 44 frames de la tabla de ejemplo de
§12.10, que puede haber sido tomada bajo una velocidad de intérprete
distinta). **Conclusión: todas las mediciones "QS=no" de los primeros
intentos de esta sub-sesión no son confiables** — quedan descartadas, no
como "Quick Shift no disponible" sino como "ventana de observación
insuficiente".

**Con la ventana corregida (150-180 muestras, ~300-360 frames), 3
mediciones limpias de Tatsu Geki Ken C con golpe confirmado**
(`oswald_action` pasa a `359`) **dieron todas `QS=no` de verdad esta
vez**:

| Distancia (método) | Frame de conexión | Rama de Shen | Quick Shift |
|---|---|---|---|
| 280u (posición default tras el tag) | 70 | `217` sostenido | no |
| 152u (caminando) | 70 | `217` sostenido | no |
| 64u (caminando) | 71 | `217` sostenido | no |

**Corrección importante a §19.8**: la rama `217` **no es exclusivamente
"whiff"** — conecta golpes reales (`osw=359`) en las 3 distancias
probadas acá, incluyendo a 64u (rango que en §19.8, alcanzado por
teletransporte directo, había dado la rama `187→198→224` en cambio). La
elección de rama parece depender de **cómo se llega a la posición**
(teletransporte vs caminar), no sólo de la distancia — no se pudo
reproducir la rama `187` de nuevo esta sub-sesión pese a varios intentos
caminando a distancias similares. **No se llegó a probar Quick Shift
sobre la rama `187→198→224`** — sigue siendo el candidato más prometedor
para donde el usuario recuerda que SÍ se puede, dado que es la única rama
no probada todavía con la ventana correcta.

**Pendiente concreto**: repetir con teletransporte directo (no caminar)
a ~50-70u para forzar la rama `187`, y ahí sí probar Quick Shift con
ventana de 150+ frames en varios puntos (`187` temprano, `198` en el
momento del golpe, `224` en recuperación). El teletransporte por memoria
demostró ser poco confiable dentro de un mismo boot tras varios usos
(convergía a la misma distancia sin importar el objetivo escrito,
`67-70u`, independiente de lo pedido) — usar teletransportes limpios,
uno por boot fresco, como se hizo en §19.8 originalmente.

### 19.11 Quick Shift con mashing AC/BD y búsqueda de distancia — se ve el precursor real, pero aborta antes de completar

Retomado con dos correcciones del usuario: (1) mashear `AC`/`BD`
alternando un frame sí, un frame no (en vez de un solo tap limpio de
`AC`), y (2) usar teletransporte por memoria (los 5 offsets, sólo cuando
**ambos** personajes están en `action()==0`) para buscar la distancia
correcta en vez de caminar — caminar termina esquinando a los personajes
en vez de separarlos limpio por toda la pantalla.

**Calibración de distancia**: con Shen y Oswald ambos en idle, escribir
Shen→150/Oswald→1450 dio una distancia real de **538u** (Shen clampeó a
`912`, Oswald sí llegó a `1450` — asimetría real, no explicada) →
**whiff** confirmado (no conecta en 120 frames). Bajando el objetivo de
Oswald a `1312` (misma escritura de Shen→150, clampeado igual a `912`)
dio **exactamente 400u de distancia real** → **conecta** (frame ~74-75,
rama `217`, la misma "de lejos que sí conecta" corregida en §19.10).

**Con distancia real de 400u, golpe confirmado, y mashing `AC`/`BD`
alternado durante 400 frames tras la conexión, apareció por primera vez
el precursor real completo de Quick Shift** (`217`→`85`→`86`→`87`,
frames 0/1/11/27 relativos al inicio del mashing) — **pero en vez de
resolver a `83`/`84` como en el control de Ash, aborta**:

```
frame  actionID(Shen)
  0    217  (Tatsu Geki Ken C todavía activo)
  1    85   (precursor de salida)
 11    86
 27    87   (Shen "afuera" — igual que el control de Ash en este punto)
115    64   (¡nuevo! no es 83/84 — Shen vuelve a estar en pantalla)
148    65
155    0    (idle completo — Shen sigue siendo el personaje activo)
157    66
235    67
279    87   (intenta salir de nuevo)
```

**Lectura inicial (incorrecta), corregida con un test limpio**: en el
momento pareció que el intento abortaba y luego, revisando el estado del
juego después de cerrar el script sin `cont()` explícito, Ash apareció
activo — se interpretó como "Quick Shift se completó fuera de la ventana
observada". El usuario correctamente desconfió de esa lectura (perder la
observación entre el fin del script y el chequeo posterior no prueba
causalidad). **Repetido con una sola conexión ininterrumpida, mashing
`AC`/`BD` sostenido durante 900 frames tras el golpe confirmado + 100
frames más de cola, sin cerrar nunca la conexión**:

```
frame  action(Shen)  wall_s
  0    217           0.1   (Tatsu Geki Ken C activo, golpe ya conectó)
 99    0             10.9  (idle real — el DM simplemente terminó)
346    66            38.2  (normal propio, disparado por el mashing)
424    67            46.9  (otro normal propio)
454    87            50.2  (mismo actionID "afuera de pantalla" de antes)
850    64            93.6  (vuelve a estar en control, NO 83/84)
 +65   65             —    (cola post-mashing)
 +0    0              —    (idle real, confirmado con find_active_players.py:
                            Shen sigue activo en 0x8c198944)
```

**Nunca apareció `83` ni `84` en 1000 frames totales de observación
continua con mashing activo todo el tiempo.** `find_active_players.py
--all` después del test confirma **Shen sigue siendo el personaje
activo** (`0x8c198944`, `actionID=0`, `facing=0x02`) — no hubo ningún tag,
ni de Ash ni de nadie. **Conclusión corregida: la lectura anterior de
"Quick Shift se completó" era un falso positivo** — lo que probablemente
pasó fue que el chequeo posterior capturó el juego en un momento en que
YA se había hecho otro tag por una causa no relacionada (o el estado
todavía no se había limpiado bien de un intento previo), no una
resolución tardía real de Quick Shift.

**Estado real, con evidencia sólida esta vez**: mashing `AC`/`BD`
sostenido sobre Tatsu Geki Ken C (rama `217`, golpe confirmado, 288u de
distancia) **no dispara Quick Shift** en absoluto, ni rápido ni lento.
Los `85`/`86`/`87` vistos en intentos anteriores probablemente **no son
un precursor real de Quick Shift** sino estados genéricos que también
aparecen en otras transiciones (recovery/giro), coincidencia de valor de
actionID más que evidencia de una tag en curso — hipótesis a revisar si
se retoma. Los actionID `64`/`65`/`66`/`67` (normales propios de Shen
disparados por el spam de botones) quedan sin etiquetar.

**Pendiente concreto**: antes de seguir con la rama `217`, conviene
repetir el **control con Ash** (§12.10, que si mostró `83` real) con esta
misma metodología de conexión ininterrumpida, para confirmar que el
propio mecanismo de detección sigue siendo válido en este boot/sesión.
Si el control con Ash tampoco da `83`/`84` limpio, el problema es más
general (quizás el "1 skill bar" de Quick Shift, nunca localizado en
memoria, genuinamente no está disponible en este savestate/sesión) y no
específico de Shen o de la rama `217`. Todavía no se probó la rama
`187→198→224`.

### 19.12 Oswald — Four Suits (`236214+A`, `qcf,hcb+P`) mapeado, y confirmación cruzada de que `85-87`/`64-67` NO son Quick Shift

Pedido del usuario: repetir el estudio con el DM de Oswald, que según el
FAQ ("Autocombo move. If blocked, Oswald will continue to spin a few
times before stopping... Any hit before the last is DCable") también
debería ofrecer ventanas de Quick Shift en casi cualquier golpe.

**Identificado en vivo** (Oswald como P2, `LP+HP` normal ya validado
antes como AC): motion `D,DL,L` (qcf mirado para facing izquierdo) +
`D,DR,R` (qcb mirado) + `A` da una secuencia reproducible **idéntica en
3 distancias probadas** (34u, 285u, 424u — el teletransporte volvió a
clampear por debajo de lo pedido, no se logró un whiff real esta vez):

```
actionID(Oswald)  entry→animID   descripción
218                142→192       arranque (36 ticks)
216                140→190       fase intermedia (51 ticks)
220                144→194       golpe conecta, entra al loop largo (79 registros/120 ticks)
```

`216`/`218` no cambian con la distancia (34-424u todas conectan igual,
conectando en frames 60/81/100 según la distancia — más lejos, tarda más
en llegar, coherente con que Oswald se desplaza él mismo hacia el rival).
**No se logró un whiff real** en esta sub-sesión — el teletransporte
volvió a clampear (pedido 1400/200 → real 950/526, dist=424, sigue
conectando). El daño acumulado del loop largo (`220`) **noqueó a Ash dos
veces** (`animDataPtr=0`, mismo patrón de intento-de-tag/reset visto
antes) — recuperable esperando a que Oswald vuelva a `action()==0`, sin
necesidad de recargar el savestate.

**Quick Shift, con golpe confirmado (34u, frame 61) y mashing `AC`/`BD`
sostenido 700 frames sin cortar la conexión**: secuencia **idéntica,
actionID por actionID, a la de Shen en §19.11**:

```
220 → 85 → 86 → 87 → 64 → 65 → 0 → 66 → 67 → 87   (nunca 83/84)
```

**Esto es la confirmación cruzada que hacía falta**: el mismo patrón
exacto (`85,86,87,64,65,0,66,67,87`) en **dos personajes distintos**
(Shen y Oswald) con el mismo mashing, sin llegar nunca a `83`/`84`,
descarta que sea casualidad de un solo super — refuerza fuerte la
hipótesis de §19.11: **`85`-`87` y `64`-`67` no son un precursor real de
Quick Shift**, son estados comunes/universales (probablemente parte de
`COMMON_ACTION_LABELS`, compartidos entre personajes) que aparecen ante
el mismo patrón de mashing sin relación con tag-out. **La técnica AC/BD
mashing no logró disparar Quick Shift sobre ningún DM/super probado
hasta ahora** (Tatsu Geki Ken C de Shen, Four Suits de Oswald).

**Pendiente concreto, más urgente que antes**: repetir el control
original de Ash (§12.10) con la metodología actual (conexión
ininterrumpida, ventana larga) es ahora el paso obligatorio antes de
seguir — si ni siquiera ese caso ya confirmado antes da `83`/`84` limpio
hoy, el problema no es de ningún super específico sino de la técnica/
sesión actual (quizás el recurso "1 skill bar" de Quick Shift,
nunca localizado en memoria, no está disponible ahora mismo).

### 19.13 Control con Ash repetido, mismo resultado, y detección de daemons degradados a mitad de camino

**Daemons degradados encontrados en el camino**: un intento de repetir el
control de Ash (68u, golpe confirmado en frame 14) no conectó en absoluto
pese a ser la misma configuración exacta que sí conectaba antes en esta
sub-sesión — `ps -o etimes` mostró los `virtual_pad_daemon.py` corriendo
hacía **12498s (3.47 horas)** sin interrupción. Coincide con
[[feedback_flycast_session_degrades]] (degradación tras muchas horas, no
sólo del intérprete). Reiniciados los daemons + reboot de `flycast-gdb`
(necesario para que SDL re-enumere los joysticks nuevos) — con eso, el
LP volvió a conectar limpio de inmediato.

**Con daemons frescos, control de Ash repetido igual que en §12.10**
(68u, golpe LP confirmado en frame 14, `AC`/`BD` mashing sostenido 700
frames, conexión ininterrumpida): **secuencia idéntica a Shen y Oswald**,
`88→85→86→87→64→65→0→66→67→87`, nunca `83`/`84`. Esto confirma que ni
siquiera el caso históricamente exitoso de §12.10 reproduce hoy con esta
metodología — refuerza que `85`-`87`/`64`-`67` no son Quick Shift.

**Dato final, sin resolver — no descartar sin más pruebas**: un intento
posterior de repetir con un solo tap limpio (no mashing, para aislar si
el mashing sostenido interfiere) encontró que **Ash ya estaba benched
permanentemente (`87`) con un tercer personaje (`0x8c197b40`) activo** —
el estado de bench es sabido que NO se autorecupera
(§12.10, nota metodológica), así que un tag real sí ocurrió en algún
punto. Pero no se vio pasar por `83`/`84` durante el monitoreo activo del
test anterior — la resolución, si fue real, pasó en la ventana ciega
entre el fin de un script (que sí llama `client.cont()` antes de cerrar)
y el siguiente chequeo, el mismo patrón de falso-positivo ya descartado
antes. **No se puede confirmar ni descartar del todo con sólo lectura de
memoria automatizada** — se necesitaría una persona mirando la pantalla
en tiempo real mientras se manda el mashing para resolver esto con
certeza (consistente con
[[feedback_no_blind_window_focus]]: "cuando la lectura por memoria no
alcanza, una persona mirando la pantalla real es más confiable que otro
intento de captura").

**Pausado a pedido del usuario** tras esta ronda — Quick Shift sobre
supers/DM queda como **investigación abierta, sin conclusión firme**:
la hipótesis más fuerte hoy es que `85`-`87`/`64`-`67` no son un
precursor de Quick Shift real, pero el caso del tag real detectado al
final (sin causa clara) impide cerrarlo del todo. Retomar con
observación visual directa del usuario si se quiere resolver de verdad.

**Estado del entorno al cierre de esta sub-sesión**: `flycast-gdb` recargado
varias veces (savestate limpio, `SavestateSlot=2`); dejar correr según la
necesidad de la próxima sesión — revisar con `ps aux` antes de asumir nada.

### 19.14 Reconstrucción estática del segundo lector (2026-08-26)

Se retomó el pendiente de §19.4 sin relanzar Flycast: el desensamblado de
`0x8C082D78` permite seguir exactamente el cursor y las escrituras de cada
iteración.

* El preámbulo copia el encabezado auxiliar del registro a una estructura
  temporal y crea un byte de flags en `stack+35`. Los bits `0x10` y `0x20` de la fuente
  deciden si se habilitan las iteraciones 1 y 2; la iteración 0 se intenta
  siempre.
* Cada iteración toma un `u16` little-endian en `r2`, avanza el cursor dos
  bytes y escribe partes del word en offsets distintos de la estructura de
  salida (entre otros, `+12`, `+14`, `+18`, `+21`, `+24` y `+8`). El cuarto
  `u16`, leído en `0x8C08304C`, se guarda en `+16`.
* El caso de Shen `anim169/seq16` ilustra por qué el PC observado no implica
  un bloque extra separado: desde `registro+18` la secuencia cruda es
  `03A7 007F 0173 8000 033F ...`; `03A7` es el `xflags`, `007F 0173 8000`
  son los tres words que cubren los 6 bytes de la caja y el comienzo del
  bloque adicional. La segmentación de Sec10 sigue siendo continua, sin
  hueco oculto.

Esto confirma que el segundo lector es un decodificador de campos empaquetados
del propio registro, pero todavía no resuelve la semántica de los nibbles
(por ejemplo `0x03A7`/`0x03CC`) ni permite afirmar qué word termina siendo
`half_w`/`half_h` sin observar la estructura de salida después de cada
iteración. Queda como siguiente experimento de runtime: watchpoints de
escritura sobre esos offsets de salida, comparando una caja normal con la
caja rara `anim169/seq16`, o bien una prueba de daño durante sus 5 ticks.
