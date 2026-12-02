# Observaciones locales anteriores al cierre de ORD-01

> Conservadas al integrar origin/main el 22 de octubre de 2026. Este texto es histórico:
> ORD-01 quedó cerrado el 19 de octubre. El diagnóstico vigente está en
> [ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md).
> Las hipótesis y pendientes siguientes describen el estado previo al arreglo.

# ORD-01: orden de equipo y detector de pelea lista

Fecha: 2026-10-18. Base: `e643502`. Estado: inspección estática y parche diagnóstico;
compilación y validación dinámica pendientes.
Plan: [validación y recuperación](../../plans/plan-validacion-original-y-recuperacion.md).

## Pregunta

¿CAB/CBA impiden entrar en combate, o el conductor no reconoce la pelea que
el juego ha preparado? El timeout y la escena 771 reportados no resuelven solos
esta distinción. 771 decimal es `0x0303`; su nombre visual sigue sin confirmarse.

## Respuesta del original (18 de octubre)

Reproducido a mano en Flycast (ROM original, lectura de RAM del SH-4):
CAB, CBA y ABC **entran los tres en `0x0303`** (pantalla de combate) y los cuatro
combates de la corrida se jugaron hasta el KO. Es decir, el juego **no** rechaza
los órdenes que empiezan por C. Junto con F1 (`771 = 0x0303 = combate`), esto
descarta H1 (input/orden no aceptado) como causa del timeout: queda por ver
**qué condición de readiness** no se cumple en el recomp (H3 selector de actor /
H4 condición de acción). Matriz y evidencia:
[flycast-original-ref-2026-10-18.md](flycast-original-ref-2026-10-18.md).

La matriz de abajo sigue pendiente en el lado del recomp: el original fija que
el orden es válido, no cómo termina el arranque del conductor.

## Evidencia previa, no ejecutada de nuevo aquí

La [nota de frentes](f4-frentes-abiertos-2026-10-18.md) documenta `count=3` y
`used=7` en órdenes que no llegan a ready; ABC/ACB sí llegan. El
[estudio de tag](f4-teams-tag-order-2026-10-11.md) reportó CAB con líderes 1 y 3.
No atribuir el fallo al líder sin reproducir estos controles.

## Hallazgos de lectura de código

En `recomp/devices/versus.cpp`, `kofxi_versus_tick`:

- El orden se pulsa por miembro, con E junto al líder. El conductor espera
  90 frames tras cada cambio de contador, mantiene pulsaciones 8 frames y
  separa sus inicios al menos 24 frames.
- Se comprueba equipo/orden/líder capturados al llegar a tres selecciones.
- `active_object` escoge por lado y slot del descriptor frente a `team+3`.
  Su comentario documenta una limitación después de relevos; **no demuestra**
  que la misma limitación ocurra durante este arranque.
- Ready exige orden verificado para ambos lados, ambos objetos presentes,
  control humano igual a 1, personaje igual al primero del orden solicitado
  y acción 0 durante 180 frames consecutivos.
- El log de boot anterior mostraba fases y tareas, pero no todas esas condiciones.

Hipótesis competidoras: H1 input/orden no aceptado; H2 preparación del juego
atascada; H3 selector de actor incorrecto; H4 condición de acción 0/estabilidad
inadecuada para el caso; H5 diferencia introducida por módulos C activados.
Ninguna queda confirmada por esta inspección.

## Instrumentación preparada

Variable opcional: `KOFXI_VERSUS_READINESS_TRACE=1`.
Emite `kind=readiness` cada 60 frames durante boot y al alcanzar el timeout:

- `stable`, `neutral` y por jugador `order_verified`, `point`, `human`;
- `expected_char`, `selected_object`, `selected_char`, `selected_action`;
- `actors`: todos los actores aceptados por el enumerador existente
  `arcade_actors`, independiente de la elección puntual de `active_object`.

`actors` no es un volcado de todos los objetos posibles: conserva los filtros
existentes de descriptor, slot y rango. Un actor ausente en ese listado no prueba
que no exista en RAM. Objeto seleccionado cero significa ausente; los valores
255/65535 de personaje/acción son sentinelas en ese caso.

El runner guarda el valor de la variable en `scenario.json`. El diagnóstico no
cambia inputs, RAM ni las reglas de ready. Añade lecturas y E/S del host; su
posible efecto sobre rendimiento o timing debe medirse, no suponerse nulo.
El muestreo de 60 frames localiza condiciones persistentes; para una primera
divergencia exacta hará falta captura más fina alrededor del evento identificado.

## Receta para el checkout preparado de la máquina headless

Primero integrar estos cambios, registrar revisión y compilar con las recetas
del proyecto. No ejecutar contra un binario antiguo: ignoraría la instrumentación.
Después ejecutar este bloque Bash con un directorio de salida nuevo:

```bash
export KOFXI_C_FUNCS=none
export KOFXI_VERSUS_READINESS_TRACE=1
run_id=$(date -u +%Y%m%dT%H%M%SZ)
for order in ABC ACB CAB CBA; do
  python3 scripts/run_recomp_versus.py --headless \
    --player1 ash,oswald,shen-woo --player2 oswald,terry,ryo \
    --order1 "$order" --order2 ABC --leader1 1 --leader2 1 \
    --seed 1 --frames 30 --boot-timeout 12000 \
    --out "artifacts/versus/ord01-${run_id}-${order}"
  # Conservar también las ejecuciones fallidas; el siguiente orden es un control.
done
```

Usar una sesión de shell dedicada y registrar las demás variables KOFXI heredadas;
`KOFXI_C_FUNCS=none` no es una declaración de que todo el entorno esté normalizado.
No introducir controles de vida, reloj, recursos o CPU en esta matriz.
Repetir el control ABC con trace desactivado antes de usar cifras temporales.

## Lectura de resultados

| Observación | Siguiente prueba; no conclusión automática |
|---|---|
| `order_mismatch` o count incompleto | Comparar botones y estructura de orden con la referencia |
| Orden verificado, objeto seleccionado ausente | Examinar tabla viva, descriptor y `team+3` |
| Actor esperado en `actors`, seleccionado distinto | Investigar selección de actor; confirmar cuál recibe input |
| Actor esperado y humano correctos, acción no cero | Identificar la acción en ASM/UNI y observar si hay control real |
| `stable` se reinicia repetidamente | Capturar cada frame alrededor del reinicio |
| Sin actores preparados y escena persistente | Seguir tareas, recursos y transición del juego |
| Diferencia solo con C activado | Aislar módulo y comparar contrato contra referencia |

Si CAB y CBA fallan pero ABC/ACB pasan, añadir BAC/BCA, luego variar líder y lado.
En paralelo, reproducir manualmente el orden en el original. No reducir la espera
ni aceptar cualquier actor para convertir un timeout en PASS.

## Estado del entorno local y comprobaciones

- Python disponible: 3.12.10.
- No existe `build/` en este checkout; `third_party/dream-recomp` está vacío.
- CMake no fue localizado en PATH por la consulta realizada.
- WSL inicialmente devolvió acceso denegado en sandbox; la consulta autorizada
  terminó correctamente sin listar distribuciones.
- No se lanzó el juego ni se capturó una ventana o RAM nueva. No se instaló WSL,
  un emulador ni dependencias y no se contactó la máquina remota.
- El parche C++ necesita compilación y ejecución en el entorno preparado.
- Comprobaciones locales realizadas: `git diff --check`, compilación sintáctica
  Python con `py_compile` y `run_recomp_versus.py --help`, sin errores. Estas
  comprobaciones no validan el C++ ni prueban el comportamiento del juego.

## Registro de resultados (completar tras ejecutar)

| Run / revisión | Orden / líder / lado | C activado | Orden verificado | Ready / timeout | Primera condición divergente | Artefacto/hash |
|---|---|---|---|---|---|---|
| Pendiente | ABC / 1 / P1 | none | — | — | — | — |
| Pendiente | ACB / 1 / P1 | none | — | — | — | — |
| Pendiente | CAB / 1 / P1 | none | — | — | — | — |
| Pendiente | CBA / 1 / P1 | none | — | — | — | — |

## Resultados dinámicos MSVC encontrados en artefactos locales

Al retomar la investigación se encontraron corridas completas en
`artifacts/versus/ord01-20261018T231057Z-*` (18 de octubre), generadas por
`build/recomp-win/games/kofxi/kofxi_boot.exe`. El `scenario.json` registra el
mismo SHA-256 de binario en las cuatro corridas:
`3ba6fefab914288f18371051eb309719ee26743ca0fbd297716191de8bf326f2`,
`KOFXI_C_FUNCS=none` y `KOFXI_VERSUS_READINESS_TRACE=1`.

| Orden P1 | Estado del artefacto | Evidencia final | Lectura |
|---|---|---|---|
| ABC | completo, `ready=true` | `ready` en frame 5957; 6 actores en la última muestra | Control positivo: el conductor llegó a readiness. |
| ACB | completo, `ready=true` | `ready` en frame 5957; 6 actores en la última muestra | Segundo control positivo. |
| CAB | traza hasta el límite de 12000 frames | última muestra: frame 12000, escena 771, orden verificado para ambos lados, 6 actores; P1 selecciona `char=0/action=87` frente a `expected_char=2`, P2 selecciona `char=1/action=0`; `stable=0`, sin evento `ready` | Los actores sí existen y pasan el enumerador. Para P1 el selector devuelve el primer miembro (Ash) en vez del esperado (Shen-woo); además su acción es 87. Aún no se sabe cuál condición rompe la cadena estable. |
| CBA | traza hasta el límite de 12000 frames | última muestra: frame 12000, escena 771, orden verificado para ambos lados, 6 actores; P1 selecciona `char=0/action=87` frente a `expected_char=2`, P2 selecciona `char=1/action=0`; `stable=0`, sin evento `ready` | Reproduce la selección y el timeout de CAB. |

ABC/ACB/CAB/CBA usan los mismos equipos, seed 1 y binario, variando el orden
solicitado. En CAB y CBA el enumerador lista seis actores, incluidos los tres
de P1; el actor de Shen-woo (`char_id=2`, descriptor slot 2) aparece con
`action=0` desde la muestra de frame 5820. Recalculando el predicado esperado
por personaje y lado sobre las muestras existentes, ambos órdenes C mantienen
los dos personajes esperados en acción 0 durante **104 muestras consecutivas
separadas por 60 frames**, desde 5820 hasta 12000. La resolución temporal no
prueba por sí sola continuidad en cada frame, pero sí muestra que los actores
esperados existen y permanecen observacionalmente neutrales durante mucho más
de los tres segundos requeridos.

Las cuatro corridas anteriores demostraban que el objeto devuelto por `active_object()` no coincide con el personaje que el driver calcula desde `d.order[side][0]` en CAB/CBA; por s? solas no demostraban que `active_object()` fuera incorrecto. La ronda din?mica con renderer de m?s abajo a?ade controles y deja abierta la sem?ntica del actor inicial.

La carpeta `ord01-20261018T230321Z-*` contiene intentos iniciales que terminaron
antes de producir muestras útiles (tres eventos por archivo). No se cuentan
como corridas. El control adicional `ord01-westack-CAB` sí alcanza 12000 frames
y reporta orden verificado, escena 771 y seis actores en muestras anteriores;
su configuración no coincide completamente con la matriz normalizada y no se
debe mezclar con ella sin revisar sus variables y eventos.

La siguiente prueba debe contrastar la tabla de orden y el slot activo con el original. La comparaci?n din?mica posterior, registrada m?s abajo, todav?a no resuelve esa sem?ntica.

ORD-01 reproduce un timeout, pero la selecci?n del actor como causa sigue sin quedar demostrada. La ronda con renderer y controles est? documentada al final; no se ha implementado una correcci?n.

## Intento de observación en modo ventana

El 18 de octubre se preparó una corrida CAB visible con la misma configuración
(`seed=1`, `KOFXI_C_FUNCS=none`, readiness trace) en
`artifacts/versus/ord01-window-20261018T205035-CAB/`. La ejecución terminó antes
de iniciar el juego con el mensaje:

```
this build has no renderer: configure with -DDREAM_RENDERER=ON and make sure Vulkan, SDL3 and glslc are found
```

La build existente `build/recomp-win` se configuró con `DREAM_RENDERER=OFF` y
`SDL3_DIR=SDL3_DIR-NOTFOUND`; el preset Windows también fija renderer OFF.
Se confirmó que `vulkaninfo.exe` existe, pero no están `glslc`, Vulkan headers/
import library ni SDL3. El inventario de Computer Use tampoco expone una ventana
nativa en esta sesión. Por eso no hubo captura visual ni interacción con el
juego; la corrida no generó `events.ndjson`.

Se intentó configurar en `build/recomp-win-window` con `DREAM_RENDERER=ON`,
usando `vcvars64.bat` y el Windows SDK ya instalados. El toolchain MSVC 19.44,
`rc.exe` y `mt.exe` funcionan; CMake detectó explícitamente `Vulkan FALSE`
y `SDL3 0`. La configuración se detuvo además porque `find_package(Python3)`
apunta al intérprete inexistente `E:/github/kofxi_aw_modding/.venv/Scripts/python.exe`.
Los `pyvenv.cfg` de `.venv` y `.venv-1` refieren a la instalación base antigua
`C:/Users/Tortita/AppData/Local/Programs/Python/Python312/python.exe`, que ya no
está disponible. Esto también impide usar el runner Python desde este checkout.

Para continuar visualmente hace falta disponer de un intérprete Python válido,
Vulkan SDK (incluye `glslc`) y SDL3 para configurar una build Windows con
`DREAM_RENDERER=ON`, y que la sesión habilite el control/captura de apps nativas.
No se instalaron ni descargaron dependencias.

Cerrar ORD-01 exige evidencia de causa y controles tras la corrección; este
documento y el diagnóstico solo preparan el experimento.

## Primera investigación posterior al commit del plan

Checkpoint del plan: `56a4464`. Inspección offline del ejecutable local mediante
Capstone 5.0.9, instalado únicamente en `.venv/ord01-deps` (ignorado por Git).
SHA-256 del archivo descifrado completo:
`6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
Mapeo utilizado: dirección SH-4 = offset de archivo + `0x8C00FF00` para el payload.
Los literal pools se interpretaron como datos; un desensamblado lineal no los
convierte en instrucciones ejecutadas. Este análisis no ejecuta el SH-4.

### Orden escrito y camino compartido

| Elección | Escritura de tabla de orden | Escritura de asignación/líder | Marca used | Helper de efecto común |
|---|---|---|---|---|
| A | `0x8C06DB40` | `0x8C06DB6C` | `0x8C06DB72` OR 1 | llamada `0x8C06DB7C` |
| B | `0x8C06DC00` | `0x8C06DC2C` | `0x8C06DC32` OR 2 | llamada `0x8C06DC3C` |
| C | `0x8C06DCC0` | `0x8C06DCEC` | `0x8C06DCF2` OR 4 | llamada `0x8C06DCFC` |

Las tres ramas usan base de orden `0x8C27CBCC` (= team+`0x78`), stride de lado
`0x1F8`, e índice igual al contador de elegidos antes de incrementarlo. La base
de registros de miembro es `0x8C27CCA0` (= team+`0x14C`); escriben en
`base + lado*0x1F8 + miembro*0x20 + 0x10` la posición OR el flag de líder.
Las tres llamadas de efecto apuntan a `0x8C0A2060`, con argumento 312 (`0x138`)
y segundo argumento cero. No se atribuye aquí un nombre visual al efecto.

Al completar el número requerido de miembros, la ruta común
`0x8C06DD08..0x8C06DD28` pone `task_data+3=1`. La condición compara el contador
con `byte[0x8C27CBA9 + lado*0x1F8]` (= team+`0x55`). La rama humana ya completa
salta a esa comprobación desde `0x8C06D912`.

La tabla de 18 bytes en `0x8C11088B` contiene, agrupada de tres en tres:
`012`, `021`, `102`, `120`, `201`, `210`. Son las seis permutaciones. La ruta
automática las indexa en `0x8C06DDCC..0x8C06DDDE`; su existencia no prueba
que todo el arranque de cada orden funcione en el recomp.

**Conclusión limitada:** el código inspeccionado representa las seis órdenes y
comparte su señal de finalización. No aparece aquí una regla que prohíba empezar
por C. No se ha demostrado ausencia de fallos posteriores, ni que CBA/CAB sean
equivalentes al original. El siguiente punto útil es observar `task_data+3`, la
retirada de la tarea y la creación/selección de actores tras completar el orden.

### Analizador preparado y comprobado

`scripts/analyze_versus_readiness.py` consume uno o más `events.ndjson`:

```bash
python3 scripts/analyze_versus_readiness.py \
  artifacts/versus/ord01-FECHA-ABC/events.ndjson \
  artifacts/versus/ord01-FECHA-CAB/events.ndjson
```

Reporta última escena, muestras disponibles, ready explícito, errores y las
condiciones incumplidas por jugador en la última muestra. Busca el personaje
esperado solo entre candidatos del mismo lado. Si lo encuentra pero el selector
elige otro o ninguno, señala una investigación del selector, sin declarar causa.
Una muestra neutral no sustituye los 180 frames ni el evento `ready`; un archivo
antiguo sin diagnóstico queda como evidencia insuficiente. Un ready tampoco
borra un error posterior. El informe resume el estado observado, no certifica
equivalencia ni finalización exitosa de todo el escenario.

Validación local: seis pruebas unitarias pasaron con
`python -m unittest discover -s scripts -p test_analyze_versus_readiness.py -v`.
No hay fixtures dinámicos nuevos del juego: los casos de prueba son sintéticos
y comprueban interpretación de evidencia, no gameplay.

## Segunda ronda dinámica con renderer Windows

Esta sección actualiza y reemplaza la hipótesis de `active_object()` planteada en la ronda anterior. El entorno local se habilitó sin tocar los venv existentes ni variables globales: Python 3.12.10 portable, SDL3 3.4.18 compilado desde fuente y Vulkan SDK 1.4.363.0 copiado con `copy_only=1`. CMake detectó `Vulkan backend enabled`, SDL3 y Python 3.12.10; `kofxi_boot.exe` se compiló correctamente en `build/recomp-win-window/games/kofxi/`.

La corrida en modo ventana `CAB / ABC`, líder 1 en ambos lados, seed 1, llegó a escena 771 con seis actores y ambos órdenes verificados. A frame 12000 no hubo `ready`: P1 esperaba `char=2` (Shen-Woo), pero `active_object()` seleccionaba `char=0/action=87` (Ash); P2 esperaba y seleccionaba `char=1`, con `action=0`. El evento final es `boot timeout before requested versus became ready`. Artefactos: `artifacts/versus/ord01-window-rebuilt-20261018T/`.

Dos controles reducen la ambigüedad, aunque no cierran la causa:

| Corrida | Resultado | Lectura |
|---|---|---|
| `CAB`, líder P1=3 | Interrumpida deliberadamente en frame 6540; orden verificado, P1 sigue seleccionando Ash (`char=0`) y espera Shen-Woo (`char=2`). | Cambiar solo el líder no hizo coincidir el actor observado con el esperado en esta muestra. No se completó el escenario. |
| `ABC`, líder P1=1 | `ready` en frame 5957; 30 frames de pelea completados en frame 5987; `status=complete`. | Control positivo: con la misma plantilla, el primer personaje esperado y el seleccionado son Ash (`char=0`). |

La corrida principal confirma el timeout y que ambos órdenes quedaron verificados; el control ABC confirma que el mismo ejecutable puede alcanzar readiness. Sin embargo, CAB/ABC aún admite dos explicaciones: el juego pudo iniciar realmente con el miembro de roster 0 pese al orden registrado, o el driver pudo interpretar mal qué miembro queda activo tras la pantalla de orden. Cambiar el líder no resolvió esa diferencia. No cambiar `active_object()` ni el predicado hasta contrastar la semántica de la tabla de orden y el slot activo contra una traza comparable del original.

La corrida principal se lanzó con `--window`, pero esta sesión no permitió verla: el inventario CUA devolvió `apps=[]`, `browsers=[]`, y el proceso no tuvo `MainWindowHandle` observable desde PowerShell. No se obtuvo captura visual. La nota anterior que decía que no se habían instalado dependencias describe el intento inicial; desde entonces se instalaron las dependencias locales indicadas arriba.

### Comparación de actores en los artefactos headless

Una comparación directa de `actors[]` en las trazas normalizadas `ABC`, `CAB` y
`CBA` (frames 5700–6000) confirma que el `point` reportado permanece en 0 en
los tres casos y que las entradas del roster no se reordenan: los slots 0, 1 y
2 conservan `char_id` 0, 1 y 2. En `ABC`, el esperado y el seleccionado son
Ash (slot 0, acción 0); en `CAB`/`CBA`, el esperado es Shen-Woo (slot 2, acción
0), pero el selector sigue tomando Ash (slot 0, acción 87). Esto acota la
divergencia a la relación entre el orden solicitado, el miembro activo y el
estado de acción; no demuestra por sí solo cuál miembro aparece en pantalla.

Las coordenadas observadas tampoco bastan para atribuir el miembro visible sin
render o referencia original: en ABC el actor de slot 0 con acción 0 está en
`(608,672)`, mientras slots 1/2 tienen acción 87 y están cerca de
`(128,446)`/`(128,509)`; en CAB/CBA Ash slot 0 con acción 87 está cerca de
`(128,473)` y Shen-Woo slot 2 con acción 0 está en `(608,672)`. Queda pendiente
contrastar esos campos contra una captura visual o la RAM del original en la
misma escena. Artefactos: `artifacts/versus/ord01-20261018T231057Z-{ABC,CAB,CBA}/events.ndjson`.

### Próxima prueba discriminante

1. Capturar en el original, durante `0x0303`, la tabla de orden, el byte `team+3`, el miembro marcado líder y el personaje que ocupa el plano en CAB y ABC. Esto determina si `team+3` es el actor inicial, el líder o un índice de roster independiente del orden.
2. En el recomp, volcar los mismos campos después de `order_verified` y al primer frame de `scene=771`; comparar el primer actor visible con la secuencia almacenada y la marca de líder.
3. Repetir con una captura CUA nativa habilitada para confirmar qué se ve en la ventana; el proceso de esta sesión sí fue lanzado con renderer y `--window`.

Estado: timeout de CAB reproducido en renderer Windows; ABC completa; causa del mismatch y verificación visual pendientes. No hay corrección implementada.
