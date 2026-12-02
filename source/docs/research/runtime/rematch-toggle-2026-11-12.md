# Toggle de revancha A+Start / B+Start en el recomp (12-nov-2026)

**Origen:** el usuario integró la rama `ATG-01` (commit `f7a6619d`, parche v10
`scripts/make_astart_rematch_patch.py`) y necesitaba probarlo en el recomp sin
regenerar a mano el payload traducido.

## Por qué no se puede activar escribiendo RAM

El traductor de dream-recomp es AOT y **incrusta los literales** del juego en el
C++ generado. Por ejemplo, el call site `0x8C0CE0C4` se emite como
`c.r[4] = 0x8c06625cu;` (comprobado en
`build/recomp-vk/games/kofxi/gen/kofxi.cpp`), no como una carga de memoria.
Repuntar en RAM los 7 literales del parche v10 no cambiaría el callback que
ejecuta el recomp; además el payload sólo es entrada del traductor, no el código
que corre (el código lo emite el build).

Por eso el toggle es **host-side**: reproduce la puerta del wrapper v10 con dos
overrides de función del guest, que el traductor sí consulta en cada llamada
indirecta (`call_indirect` → `find_function_override`).

| Dirección | Función original | Override |
|---|---|---|
| `0x8C06625C` | callback "new challenger" (`fn_8c06625c`) | wrapper F3 del parche |
| `0x8C07A118` | registra `main.next = r4` | SAVE: si `pc == 0x8C069A22` y `r4 == 0x8C0CA038`, copia orden/posiciones |

El SAVE usa las mismas direcciones que el parche: `team0 = 0x8C27CB54`,
`order = team+0x78`, posiciones `team+0x15C + 0x20*n`, flag de líder
`team+0xA0`. El valor inicial del buffer es la orden estándar del v10
`{0,1,2,0, 0x80,1,2,0}` por lado.

La puerta es la misma que v10 salvo la lista de escenas: `wipe_pending != 0`
(`0x8C27CB5C`), escena baja `0x8C27CB64` en la lista aceptada (v10 exige `8`;
el host acepta `8` y `3` por defecto) y `(raw1P & raw2P)` activo a nivel bajo:
A (`bit 2`) tiene prioridad y restaura orden/líder; B (`bit 10`) limpia el bit de
líder de ambos equipos y entra por `fn_8c0699bc`; sin A/B se llama a
`fn_8c06625c`. Los writes del host usan `pc 0` para distinguirlos de stores del
SH-4.

## A+Start: qué fallaba (12-nov, prueba del usuario)

El usuario probó el flujo real en arcade (2P ganó y 1P pulsó A+Start): el
order select (B+Start) funcionó perfectamente, pero la revancha directa
(A+Start) dio «resultados muy raros». Reproducido en headless con el escenario
de ATG:

- `fn_8c0ca038` reinicia una **secuencia de entrada de 12 pasos**
  (`0x8C36517A`); en el flujo normal corre durante la pantalla de VS (escena
  `0x0302`). Con A+Start se arranca desde el resultado, así que la escena ya es
  `0x0303` y el combate se ve durante ~550 frames con el estado anterior:
  vida 88, reloj 5, punto 1.
- La inicialización completa (`fn_8c0ca158`, que pone vida 112 y reloj 99)
  termina ~550 frames después; los actores aparecen hacia el frame 14000.
- Saltar o acelerar la secuencia a mano no es seguro: forzar el contador a 11
  avanza el estado pero salta inicialización y acaba en un fault de instrucción;
  recorrer los pasos en bucle no avanza (esperan tiempo/carga real).

Mitigación aplicada: el camino A ejecuta también el **reset del parche v6 de
ATG** (`rematch_reset_match_state`): vida/sombra y stun/guard 112 en los tres
slots de ambos equipos, punto activo 0, medidor y stock Saving-Shift 0 y reloj
99, antes de saltar a `fn_8c0ca038`. Medido: tras A+Start, `112/112`, reloj 99
(capado a 10 por `time10`), punto `0/0`; antes eran `112/88`, reloj 5, punto
`0/1`. El estado visible ya es sano desde el primer frame, pero la transición
interna de la secuencia de entrada sigue existiendo y **A+Start no está
validado como partida jugable completa**; B+Start sí (ver la evidencia).

### Prueba con el ROM parcheado de ATG

Para separar el parche de la emulación host, se descifró
`ax3201p01.fmem1` (AWCrypto `0xD3`): tiene 258 bytes distintos de la imagen
original y coincide con la salida del script v10 **salvo dos bytes**
(`0x8C06665A=0xFF`, `0x8C0678E5=0xA0`, parches ajenos de unlock/same-chars). Se
generó el payload v10 sin scene-check, se tradujo y compiló en
`build/recomp-atg` y se corrió el mismo escenario. Resultado: **el ROM parcheado
reproduce exactamente el fallo**: `char_id=255` hasta ~14000, luego los actores
aparecen pero quedan estáticos y no hay daño. Por tanto, el A+Start roto es del
parche v10, no del toggle host.

**Recomendación inmediata:** usar B+Start (order select), que sí funciona. A+Start
queda como reproducción fiel del parche para estudiar el fallo;
`KOFXI_REMATCH_A_SELECT=1` prueba el flujo select como alternativa experimental.

### Prueba con flash vacía (12-nov)

Se repitió con **console flash y board flash borradas** (131072 bytes a `0xFF`
cada una, sin el save de personajes desbloqueados). El juego arranca y juega con
normalidad, pero no cambia el diagnóstico:

- En el escenario normal el callback de escena `0x0308` llegó con `wipe=0`
  (nadie se unió), así que A+Start no disparó; el timing de la partida con flash
  vacía es distinto y el equipo no se agota en la ventana.
- En el escenario acelerado (`time10`+`judge1`) volvió a llegar `wipe=0` en la
  pantalla de victoria y el flujo siguió a `0x030A`; tampoco hubo join.
- El fallo de actores ya está reproducido con el ROM parcheado real y el save
  desbloqueado; la flash no participa en esa inicialización.

Conclusión: **el save/flash no es la causa**. B+Start sigue siendo el camino
fiable; A+Start directo necesita un diseño distinto (actores), no un save limpio.


### Segunda vía: disparar en la entrada de 0x0308 (misma fecha)

El 12-nov se probó también la idea de disparar **antes** de `0x030A`, en la entrada
de `0x0308` que ejecuta el KO (`fn_8c0d1e14`, `pr=0x8C0D1E22`). El prototipo
host-side (`KOFXI_REMATCH_AT_KO=1`) guarda un snapshot de los dos bloques de equipo
al entrar al combate natural y lo restaura en esa entrada; la escena no sale de
`0x03020303` y el combate nuevo responde. Hallazgos que corrigen esta nota:

- Los words crudos **sí** muestran `A+Start` en la declaración del ganador
  (`p1=FF73`, `p2=FFF3`), aunque el juego no procese Start.
- El SAVE de `pc 0x8C069A22` de este parche guarda `00FFFFFF` en versus (el orden
  real se copia después); restaurarlo deja `point=255` y actores sin control.
- Saltarse la secuencia de entrada (`0x8C27CB98=2`) termina en fault `0x400`: la
  secuencia es necesaria.
- `0x8C0D1D60` no es la única entrada de `0x0308`; en el KO medido corre
  `0x8C0D1E14`.

Detalle, receta y límites: [revancha en 0x0308](rematch-ko-entry-2026-11-12.md).

## Cómo probarlo

- Ventana: `F1`/`F2` → página `CHEATS` → fila `A/B+START REMATCH`. Se guarda en
  `settings.txt` como `cheat_rematch=on`.
- Headless (build sin renderer): `KOFXI_CHEATS=rematch` o
  `KOFXI_CHEATS_FILE=...` en caliente.
- Diagnóstico: `KOFXI_REMATCH_TRACE=1` imprime cada entrada del wrapper con
  `wipe`, escena y los words crudos de 1P/2P, más una línea cuando el SAVE
  guarda el orden. `KOFXI_REMATCH_SCENE=N[,M...]` restringe las escenas
  aceptadas (por defecto `8,3`: la del parche v10 y la llamada de fin de equipo
  observada en versus).

Reproducción headless (build sin renderer, el escenario de ATG ya pulsado
A+Start al final):

```sh
cmake --build build/recomp --target kofxi_boot --parallel 8
KOFXI_CHEATS=rematch KOFXI_REMATCH_TRACE=1 \
  python3 scripts/run_recomp_versus.py \
    --scenario recomp/scenarios/zz-astart-rematch-reset-test.toml --headless \
    --binary build/recomp/games/kofxi/kofxi_boot --out /tmp/rematch-headless
```

Resultado medido: `wipe=2 escena=3 p1=FF7F p2=FFF3 accion=1`; tras el reset v6,
vida `112/112`, reloj 99 (10 con `time10`) y punto `0/0` desde el primer frame,
sin pasar por `0x030A`. La secuencia interna de entrada sigue su curso (~550
frames); ver el apartado de A+Start.

## Evidencia

- `kofxi.devices`: 75 casos / 918 213 aserciones, incluidas las nuevas de token,
  puerta (A/B/Start, escena, wipe), round-trip de orden/posiciones y reset de
  vida/punto/medidor/reloj: **PASS**.
- Corrida headless de versus (`zz-astart-rematch-reset-test.toml`), SAVE del
  orden: dos entradas en `pc 8C069A22`, una por cada order select.
- Entrada del wrapper observada con `wipe=2` y `p1=FF7B p2=FFF3` (P2 con A+Start
  mantenidos): la decodificación activo-bajo es correcta.
- A+Start con el reset v6: en el frame 13346 queda `112/112`, reloj 99 (10 tras
  el cap de `time10`), punto `0/0` y el estado de orden restaurado. Sin el reset
  era `112/88`, reloj 5, punto `0/1`. La escena sigue en `0x0303` y la
  secuencia interna de entrada tarda ~550 frames; ver el apartado de A+Start.
- B+Start (P1 sin A en ese frame, P2 con `lk+start`): `accion=2`, la escena pasó
  a `0x0302` (líder/orden) con P2 a 112 y después a combate `0x0303`; el SAVE de
  orden volvió a ejecutarse. Confirma el camino B+Start.
- Compilan `build/recomp` (sin renderer) y `build/recomp-vk` (menú + Vulkan).

## Límites (importante)

- Es una **emulación de la decisión del parche en el host**, no el parche ROM
  byte a byte. Un fallo de la puerta puede ser del harness, no del parche.
- En el escenario de versus probado, la llamada a `fn_8c06625c` ocurrió con
  escena `3`, no `8`; el parche v10 (`escena == 8`) la rechazaría. Por eso el
  toggle acepta por defecto `8,3` (`KOFXI_REMATCH_SCENE` lo restringe): la `3`
  es una extensión documentada del host para el camino de fin de equipo del
  recomp, no una lectura distinta del parche. Con `KOFXI_REMATCH_SCENE=8` se
  replica la puerta v10 al pie de la letra. Las pantallas por KO (`0x0308`) no
  invocaron ese callback en el escenario.
- No se recompiló el payload parcheado, no se comparó contra el parche en
  Flycast y no es aceptación de gameplay ni cierre de la revancha D.
