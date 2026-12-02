# ORD-01: orden de equipo y detector de pelea lista

Fecha: 2026-10-18. Base: `e643502`. Estado: **cerrado el 2026-10-19** — matriz
ejecutada, causa atribuida al selector de actor y arreglo validado; ver
[ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md).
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

La matriz de abajo ya se ejecutó (19 de octubre): el original fija que el orden
es válido; el recomp fallaba por el selector de actor del conductor, no por el
orden. Resultado y causa en
[ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md).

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
| `ord01-20261019T020135Z-ABC` | ABC / 1 / P1 | none | sí | ready 5957 | — | `artifacts/versus/` |
| `ord01-20261019T020135Z-ACB` | ACB / 1 / P1 | none | sí | ready 5957 | — | `artifacts/versus/` |
| `ord01-20261019T020135Z-CAB` | CAB / 1 / P1 | none | sí | timeout 12000 | `selected_char=0` vs `expected_char=2`, acción 87 | `artifacts/versus/` |
| `ord01-20261019T020135Z-CBA` | CBA / 1 / P1 | none | sí | timeout 12000 | ídem CAB | `artifacts/versus/` |
| `ord01-20261019T021740Z-{ABC,ACB,CAB,CBA}` | las cuatro / 1 / P1 | none | sí | ready 5957, complete 5987 | — (arreglo aplicado) | `artifacts/versus/` |

**Cerrado el 19 de octubre:** la condición divergente era el selector del
conductor, que leía `team+3` (un byte que el programa no referencia) en vez del
campo real de miembro activo, `team+0x53`. Con el arreglo las cuatro órdenes
declaran `ready` en 5957. Causa, evidencia (literales del binario y volcados
`failure.ram`) y controles en
[ord01-cierre-point-2026-10-19.md](ord01-cierre-point-2026-10-19.md).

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
