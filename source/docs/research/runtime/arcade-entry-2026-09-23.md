# Entrada arcade desde `kofxi_6.state` — 2026-09-23

## Prueba controlada

Se cargó una instancia limpia de `flycast-gdb` con:

- `Dreamcast.AutoLoadState=yes`;
- `Dreamcast.SavestateSlot=6`;
- GDB en `3401`;
- Dynarec desactivado;
- retraso de 90 s antes de input, para dejar pasar el opening demo.

Inputs de esta variante:

```text
BTN_SELECT → espera 0.5 s → BTN_START
```

Esta variante está etiquetada como prueba **con crédito**. No debe mezclarse
con las pruebas attract sin input.

## Resultado runtime

Raw JSON: `/tmp/arcade-entry-coin-start-slot6.json`.

La secuencia observó:

| tiempo aprox. | PC | estado observado | interpretación |
|---:|---|---|---|
| 90.13 s | `0x8C07A118` | `0001` | registro de descriptor previo |
| 92.04 s | `0x8C0EA218` | `0001` | entrada al preparador candidato de Player Select |
| 93.54 s | `0x8C0950CC` | `0001` | setter de estado llamado |
| 95.02 s | `0x8C0950E0` | `0001` | escritura/watch del estado |
| 96.49 s | `0x8C07A118` | `0102` | descriptor de la escena siguiente |
| 97.98–106.98 s | `0x8C079B32` | `0102` | tareas de la escena activa |

La prueba sin crédito (`START` solo) no produjo `0x8C0EA218` ni `0x0102` en
la misma ventana. Esto separa provisionalmente la ruta attract/demo de la
entrada arcade con crédito.

## Alcance y límite

La captura visual de la pantalla final no se conservó porque la ventana de
Flycast fue cerrada al detectar múltiples instancias concurrentes. Por tanto,
`0x0102` queda confirmado como transición runtime de la ruta con crédito, pero
la etiqueta visual exacta de la pantalla todavía requiere una repetición limpia.

No se debe llamar definitivamente a `0x0102` Player Select hasta obtener esa
captura visual y correlacionarla con roster/input. La evidencia sí descarta que
`0x0201` sea suficiente para identificar Player Select, porque `0x0201` ya fue
observado durante la pelea demo Benimaru–Terry.

> **Actualización 2026-10-18/19.** Ya hay captura visual de `0x0201`
> ([f1-pantallas-render-headless-2026-10-18.md](f1-pantallas-render-headless-2026-10-18.md),
> [obs01-pantallas-pendientes-2026-10-19.md](obs01-pantallas-pendientes-2026-10-19.md)):
> es la cabecera de **atractivo** (logo *THE KING OF FIGHTERS XI* + `© SNK
> PLAYMORE`), no Player Select. Desde la ruta de timeout de versus la cadena
> `0x0201`→`0x0300` (`INSERT COIN(S)`)→`0x0301` (selección) coincide con el
> arranque. Esto confirma la lectura de «attract/demo» de este documento.

## Próxima corrida segura

1. Comprobar con `ps` que no exista ningún `flycast`, `flycast-gdb` ni daemon.
2. Iniciar exactamente un daemon P1 y una instancia de Flycast en `3400`.
3. Cargar slot 6, esperar 90 s y repetir `BTN_SELECT → START`.
4. Capturar sólo la ventana de Flycast inmediatamente después de `0x0102`.
5. Dejar la instancia abierta para inspección o cerrarla explícitamente al
   terminar; no lanzar otra instancia sobre ella.

## Corrida `coin → START` aislada

La variante `--coin-start-only` se ejecutó desde un entorno limpio con
`settle=150`, sin watchers por frame. Raw JSON:
`/tmp/mainloop-slot6-coin-start-only.json`.

La secuencia mínima produjo esta cadena positiva:

```text
BTN_SELECT
  → BTN_START
  → 0x8C0EA218
  → 0x8C0950CC(r4=0x0201)
  → 0x8C07A118(r4=0x8C0A5EC8)
  → 0x8C079B32(r4=0x8C0EA2C4)
```

En la entrada a `0x8C0EA218` se leyó además `player_select_state=0x05`,
`chara_flags=0x7F` y `scene_state=0x0700` antes del setter. Esto confirma la
entrada al preparador arcade y la instalación de su tarea, aunque no asigna
por sí solo el nombre visual final a la pantalla.

La captura de ventana durante la parada GDB mostró frames atrasados del
warning/título; queda descartada como evidencia visual. Para la siguiente
etapa se deben conservar sólo breakpoints de entrada y enviar la navegación de
selección después de que `0x8C0EA2C4` esté instalada, sin detenerla en cada
frame.

## Follow-up después de instalar la tarea

Una variante posterior esperó 20 segundos después de `coin → START` y luego
envió `HAT:RIGHT → BTN_NORTH`. El resultado volvió a confirmar la máquina de
estado de selección (`0x01 → 0x02 → 0x03 → 0x04 → 0x05`) y la instalación de
`0x8C0EA2C4`, pero no produjo `0x8C0699BC`, `0x8C0CA038`, dispatcher UNI ni
`GAME_PLAY`. El JSON es `/tmp/mainloop-slot6-coin-start-followup.json`.

La interpretación actual es que `0x8C0EA2C4` necesita una condición adicional
del objeto/contador o una navegación distinta para consumir el estado `0x05`.
Los breakpoints por frame no deben mantenerse activos durante la captura visual:
congelan frames atrasados del warning o del título aunque el runtime siga
registrando tareas.

## Corrida de seguimiento con espera del callback

Se ejecutó desde un entorno autocontenido y limpio:

```text
coin → START → espera 20 s → RIGHT → NORTH → espera 90 s
```

Raw JSON: `/tmp/mainloop-slot6-player-select-next-90.json`.

La secuencia confirmó una cadena más larga que la prueba anterior:

```text
Player Select state 05
  → 0x8C0EA3AC
      → scene state 0004
      → registra 0x8C0EA44C
  → 0x8C0EA44C
      → espera la bandera 0x8C217544
      → registra 0x8C0EA498 cuando la bandera se activa
  → 0x8C0EA498
  → 0x8C0EAB7C
      → scene state 0008
      → registra 0x8C0EAC68 o 0x8C0EACCC
  → scene state 0100
```

En la misma corrida se observaron registros de tarea con callbacks
`0x8C0EA3AC`, `0x8C0EA44C`, `0x8C0EA498` y `0x8C0EAB7C`; no se observaron
`0x8C0699BC`, `0x8C06E0F2` ni `0x8C0CA038`. Por ello, esta ruta parece omitir
Leader Select y pasar por una rama propia de selección/orden antes de preparar
el combate.

La decompilación estática de `0x8C0EA3AC` confirma que reinicializa la escena,
escribe estado `4`, registra el descriptor `0x8C0E978C` y deja como siguiente
task `0x8C0EA44C`. `0x8C0EA44C` sólo espera `0x8C217544` y aumenta
`0x8C217540`. `0x8C0EAB7C` escribe estado `8`, selecciona el descriptor
`0x8C0A5EC8` o `0x8C0698A8` según `0x8C27CB66`, y registra el callback
`0x8C0EAC68`/`0x8C0EACCC`. Esto da evidencia estática de una fase de orden o
preparación posterior, pero todavía falta la captura visual de esa pantalla y
el callback final que llama al bootstrap de pelea.

## Bifurcación Leader Select versus ruta normal

La selección de handler en `0x8C0EAB7C` ya se puede interpretar estáticamente:

```c
if (scene_submode == 0)
    register_input_handler(0x8C0A5EC8);
else
    register_input_handler(0x8C0698A8);
```

`0x8C0698A8` contiene las cadenas `LeaderDirector` y `LEADER_SEL_DEBUG`,
reinicializa `0x8C27CB70/71` y configura explícitamente la rama Leader Select.
En cambio, `0x8C0A5EC8` sólo prepara la ruta normal, escribe scene state `2`,
registra `0x8C0EA3AC` y deja `0x8C0A5F18` como task de continuación.

La corrida larga registró `0x8C0A5EC8` y nunca registró `0x8C0698A8` ni
`0x8C0699BC`. Esto es evidencia runtime + estática de que, en el caso del
savestate 6 y la configuración probada, Leader Select se omite. La pantalla
que sigue debe clasificarse como la ruta normal de orden/preparación hasta que
una captura visual confirme si es Order Select o una pantalla combinada.

## Corrida con espera larga antes de navegar

Se repitió la prueba desde un entorno sin procesos Flycast previos:

```text
slot 6 → esperar 10 s → BTN_SELECT → BTN_START
       → esperar 60 s → RIGHT → NORTH → esperar 180 s
```

Raw JSON: `/tmp/mainloop-slot6-arcade-followup-wait60.json`.

La corrida volvió a observar la instalación del descriptor normal:

```text
0x8C0EA218
  → setter 0x8C0950CC(r4=0x0201)
  → 0x8C07A118(r4=0x8C0A5EC8)
  → setter posterior 0x8C0950CC(r4=0x0002)
  → registro de 0x8C0EA3AC
```

No hubo entrada observada a `0x8C0EA3AC` ni a sus callbacks posteriores dentro
de esa corrida. Esto no contradice la cadena de la corrida anterior: indica que
la navegación o la condición de consumo del descriptor no quedó sincronizada
con la ventana de seguimiento. La prueba tampoco debe usarse para afirmar que
la ruta termina en `GAME_PLAY`.

Se verificó después que no quedaran procesos `flycast`, `flycast-gdb` ni
`virtual_pad_daemon` activos. Los watchpoints por frame se mantuvieron fuera de
la corrida para no congelar el productor de la barrera `0x8C217544`.

## Lectura estática del tramo posterior

`0x8C0CA038` es el bootstrap etiquetado por la cadena `GAME_PLAY`: limpia los
globales de roster/escena, llama al dispatcher UNI, inicializa el subsistema y
registra `uni_scene_task_update` mediante `0x8C079B32`. No es, por sí solo, una
prueba de que la pelea ya haya comenzado.

`0x8C0CA0C8` es una máquina incremental de tres estados: inicializa, espera la
inicialización de objetos y luego espera que el byte de recursos tenga sus bits
`0` y `1` activos antes de llamar a la continuación. `0x8C0CB978` consume esa
fase y selecciona el preloader cuando vence su contador o cuando aparece el
flag `0x40`. Esto conecta la transición de escena con la carga de recursos,
pero aún falta una captura visual y una entrada runtime a `GAME_PLAY`.

## Watchpoint de la bandera de recursos

Se ejecutó una corrida autorizada fuera del sandbox, porque el servidor GDB no
puede abrir su endpoint desde el sandbox. Raw JSON:
`/tmp/mainloop-slot6-resource-flag-120.json`.

El watchpoint de un byte sobre `0x8C217544` alcanzó estos PCs durante la ruta
de selección:

| PC escritor | evidencia | interpretación estática |
|---|---|---|
| `0x8C081904` | escritura observada después de `move-right` | escritura de la bandera de recurso desde el callback de carga |
| `0x8C081542` | escritura observada después de `confirm` | limpieza/inicialización asociada a `0x8C081530` |

La corrida volvió a registrar `0x8C0EA218`, el setter `0x0201` y el handler
`0x8C0A5EC8`, pero no ejecutó `0x8C0EA3AC` dentro de los 120 s posteriores a
la confirmación. Por ello, `0x8C217544` queda identificado como la barrera de
recursos y sus escritores principales, pero todavía no se puede afirmar con
esta captura que la barrera haya liberado la tarea de orden.

El probe se corrigió para etiquetar como `resource_flag_write` sólo los stops
cuyo PC no pertenece al conjunto de breakpoints de ejecución; los JSON
anteriores a esa corrección deben considerarse históricos y no usar su etiqueta
automática para clasificar cada hit.

## Arranque con crédito y `START` externo

La captura visual de la prueba `START-only` mostró que el slot 6 comienza con
`INSERT COIN(S)` y `CREDITS 0`. Por tanto, el `START` inicial no podía entrar a
arcade. Se mantuvo esa misma instancia y se enviaron externamente `SELECT` y
`START`, sin recargar el savestate ni abrir otro Flycast.

Raw JSON: `/tmp/mainloop-slot6-start-only-90.json`.

La ruta runtime resultante sí avanzó más allá de Player Select:

```text
scene 0700
  → setter 0x0002
  → registro 0x8C0EA3AC
  → setter 0x0004
  → registro 0x8C0E978C
  → setter 0x0100
  → registro 0x8C0EAB7C
```

En esa misma secuencia no apareció `0x8C0699BC` ni `0x8C0698A8`, por lo que
la ruta normal sigue evitando Leader Select. Esta es la primera observación
reproducible desde el warning que conecta la ficha/`START` con la fase posterior
de orden/preparación. La captura visual de esa fase aún debe hacerse con la
instancia mantenida abierta; el probe la cerró al terminar su ventana.

## Retorno al attract cuando no se completa la selección

La corrida visual larga, con `SELECT → START` enviado externamente sobre la
instancia que estaba en `INSERT COIN(S)`, dejó además una traza útil:
`/tmp/mainloop-slot6-manual-credit-visual-180.json`.

La primera parte fue la ruta arcade normal ya descrita:

```text
0700 → 0002 → 0x8C0EA3AC → 0004 → 0x8C0E978C → 0100 → 0x8C0EAB7C
```

Como no se completó la selección, el scheduler no quedó permanentemente en esa
ruta. Más tarde la misma instancia produjo:

```text
0100 → 0008 → 0x8C0698A8
     → 0x0104 → 0x8C0C9FAC
     → escritura de 0x0102 desde 0x8C0C9FB6
```

La combinación de `0x8C0698A8` (handler con cadenas `LeaderDirector` y
`LEADER_SEL_DEBUG`) y `0x8C0C9FAC` (registro de `GAME_PLAY_DEMO`) identifica
esta segunda parte como retorno al attract/opening demo, no como continuación
de la pelea arcade. El estado `0x0201` puede aparecer tanto antes de la ruta
arcade como dentro de la demo; el callback y el descriptor son los que separan
las ramas.

## Repetición visual completa desde el warning

Se repitió la prueba con una sola instancia y se esperó a que terminara la
carga del slot antes de enviar entradas. La secuencia efectiva fue:

```text
crédito → START → HOW TO PLAY → START
  → Player Select
  → selección de equipo
  → Order Select / Select 1st Character
  → confirmación
  → NEXT STAGE / Aqueduct
  → primera pelea
```

Capturas de la ventana de Flycast, sin el escritorio:

```text
/tmp/flycast-final-select-ready.png
/tmp/flycast-final-second-select.png
/tmp/flycast-final-after-third.png
/tmp/flycast-final-next-stage-2.png
/tmp/flycast-fixed-load-60.png
```

La pantalla `ORDER SELECT` visible en `flycast-final-after-third.png` resuelve
la duda de la ruta normal: en esta configuración el attract no necesita pasar
por Leader Select para llegar al orden. `Leader Select` queda como una rama
condicional distinta, no como nombre genérico del estado `0x0201`.
