# Selector de acciones por input en C (2026-10-09)

Se recuperó en C el dispatcher `0x8C0A4410`, conservando las rutinas candidatas
como callbacks guest en sus direcciones originales. El dispatcher selecciona
una de tres tablas usando flags del actor: 6 candidatos con `actor+0x494 bit 0`,
8 candidatos si `actor+0x48C & mask` (máscara leída de `0x8C0A449C`) es distinto
de cero, y 21 candidatos en la rama restante. Antes de cada callback escribe el
índice en el byte global apuntado por `*(u32*)0x8C0A44A8`; el primer retorno cuyo
short con signo no sea `-1` gana. Si ninguno califica, devuelve `-1`.

El override C se enlaza a `0x8C0A4410`. La llamada indirecta vuelve al intérprete
guest para ejecutar el predicado original. Así se recuperó el orden y el
despacho de candidatos, pero no la semántica interna de los predicados ni el
significado de sus índices.

## Verificación aislada

`recomp/tools/verify_uni_action_selector.cpp` compara el dispatcher SH-4 con la
función C sobre 20 combinaciones snapshot/luchador, incluyendo Ash `0x8C19711C`
y Kim `0x8C199B6C`. Fuerza las tres ramas de tabla en un caso y conserva el
estado natural en los restantes. Compara retorno, r0-r14, PR/SP y RAM fuera del
marco local; pasan 31 comparaciones del dispatcher, 400 casos de borde para
las hojas +F2/+F4 y 360 casos para ocho hojas input-command.

Reproducir desde la raíz:

```sh
cmake -S recomp -B build/recomp
cmake --build build/recomp --target kofxi_verify_uni_action_selector -j2
build/recomp/kofxi_verify_uni_action_selector \
  artifacts/uni-decomp/ash-versus/f3-damage-compute-candidate-final-2026-10-09/capture-90-ash-contact-candidate.ram \
  0x8c19711c \
  artifacts/uni-decomp/ash-versus/f3-damage-compute-candidate-final-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c199b6c \
  artifacts/uni-decomp/ash-versus/f3-oswald-hit-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c19711c \
  artifacts/uni-decomp/ash-versus/f3-oswald-hit-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c199b6c \
  artifacts/uni-decomp/ash-versus/f3-oswald-block-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c19711c \
  artifacts/uni-decomp/ash-versus/f3-oswald-block-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c199b6c \
  artifacts/uni-decomp/ash-versus/f3-oswald-whiff-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c19711c \
  artifacts/uni-decomp/ash-versus/f3-oswald-whiff-2026-10-09/capture-90-ash-contact-candidate.ram 0x8c199b6c \
  artifacts/uni-decomp/ash-versus/close-88-evade/capture-90-ash-contact-candidate.ram 0x8c19711c \
  artifacts/uni-decomp/ash-versus/close-88-evade/capture-90-ash-contact-candidate.ram 0x8c199b6c \
  artifacts/uni-decomp/ash-versus/close-88-early-jump/capture-90-ash-contact-candidate.ram 0x8c19711c
```

La matriz de diez capturas con inputs variados y ambos actores reproduce las
cifras ampliadas citadas en «Límite encontrado con input variado»:

```sh
args=()
for f in 20 40 60 80 100 120 140 160 180 199; do
  if [ "$f" -lt 100 ]; then label=$(printf '%03d' "$f"); else label="$f"; fi
  ram="artifacts/versus/f3-input-matrix-fixed-candidate-2026-10-09/capture-${f}-f${label}.ram"
  args+=("$ram" 0x8c19711c "$ram" 0x8c199b6c)
done
build/recomp/kofxi_verify_uni_action_selector "${args[@]}"
```

La serie anterior, sobre once snapshots del corpus de contacto, sigue pasando:
22 comparaciones del selector, 220 casos +F2/+F4 y 198 casos input-command.

Para Ash, las cinco capturas naturales usaron la tabla de 21 entradas. En hit,
block y evasión, el selector recorrió los 21 candidatos y devolvió `-1`; en
whiff y salto temprano, el candidato 19 (`0x8C07794C`) devolvió `0`. Kim usa la
tabla de 6 candidatos en tres capturas (base/hit/evasión), rechazando hasta el
índice 5, y la tabla de 21 en las restantes. Ninguno de los snapshots guardados
usa naturalmente la tabla de 8; un escaneo de 63 snapshots RAM del corpus de
artefactos confirmó que esa rama solo se fuerza en el diferencial actual.
Estos resultados identifican decisiones dependientes del estado, pero todavía
no determinan el significado de cada selección.

## Predicado candidato 19

El cuerpo SH-4 de `0x8C07794C` prueba `actor+0x494 & 0x08000000`; si el bit está
libre, lee el halfword firmado de `actor+0xF2`, retorna `-1` si vale `0xFFFF`,
y si no lo vale lo reemplaza con `0xFFFF` y devuelve el valor anterior con
signo. El literal del binario es decimal 242 (`0xF2`), no offset `0x242`.
La implementación `uni_action_candidate_consume_pending_f2` conserva ese
comportamiento y puede activarse como callback C anidado desde el selector.

El mismo verificador compara SH-4 y C con ambos estados del gate y cinco
halfwords (`0`, `1`, `0x7FFF`, `0x8000`, `0xFFFF`) en cada snapshot: 60 casos,
con retorno y RAM externa idénticos. El nombre del campo sigue siendo neutral;
el vínculo con la escritura de +F2 observada en otros handlers no prueba por
sí solo qué acción solicita.

El siguiente entry de la tabla, índice 20 (`0x8C07799C`), comparte gate y
sentinel pero consulta y consume `actor+0xF4`. Su lift independiente pasa los
mismos 60 casos; ambos candidatos suman 120 comparaciones SH-4/C en los seis
snapshots. La integración de C para ambos candidatos pasó el combate
reproducible de 120 frames descrito abajo.

El candidato `0x8C077A44` aparece en los tres tamaños de tabla (índice 3/1/2).
Prueba `actor+0x49C & 0x08000100`: si cualquiera de esos bits está activo,
devuelve `-1`; si ambos están limpios, llama a `0x8C080D84` y acepta su
resultado salvo el sentinel `0xFFFF`.
El lift conserva esa llamada como callback guest con el SP tras el prólogo
(SP de entrada −12 bytes) y PR de retorno `0x8C077A68`. Las 24 comparaciones
aisladas (ambos gates en 12 pares de snapshot/actor) coinciden en retorno y
RAM externa; el gate abierto de Kim ejercita el helper guest.

El candidato `0x8C077A9C` usa el mismo gate y llama a `0x8C080D10`, con PR
de retorno `0x8C077AC0`. Su lift conserva el helper como callback guest y pasa
24 comparaciones en los mismos 12 pares snapshot/actor. El helper se ejecuta
con el stack del prólogo del wrapper, SP de entrada −12 bytes.

El candidato `0x8C0779EC` (índice 2 de la tabla de seis entradas) también usa
el gate `actor+0x49C & 0x08000100`: rechaza cuando algún bit está activo y, si
ambos están limpios, llama al helper guest `0x8C080A6C` con SP de entrada −12 y
PR `0x8C077A10`. Su lift pasa 66 comparaciones SH-4/C en 11 snapshots/actores,
incluyendo ambas polaridades del gate. En la integración de 120 frames se
alcanzó 567 veces y no produjo divergencias observables ni en RAM de ambos
luchadores; el helper `0x8C080A6C` continúa en guest.

El candidato `0x8C077BFC` (índice 8 de la tabla de 21 entradas) comparte ese
gate y delega en el helper guest `0x8C080CD0`, con SP de entrada −12 y PR
`0x8C077C28`. El lift pasa 88 comparaciones SH-4/C en 11 snapshots/actores,
incluyendo ambas polaridades del gate. En la integración de 120 frames se
alcanzó 556 veces, sin divergencias observables ni en RAM de ambos luchadores;
`0x8C080CD0` sigue ejecutándose en guest.

El candidato `0x8C077C4E` (índice 9 de la tabla de 21 entradas) usa el mismo
gate y llama al helper guest `0x8C080842` con SP de entrada −12 y PR
`0x8C077C80`. Si el resultado bajo de ese helper no es `0xFFFF`, escribe
`2` en `actor+0xF6` y `0` en `actor+0x57D`, y devuelve el halfword con signo.
El diferencial pasa 110 comparaciones SH-4/C en 11 snapshots/actores. En la
integración de 120 frames se alcanzó 562 veces; eventos observables y RAM de
ambos luchadores coinciden. Los nombres semánticos de esos dos campos siguen
sin determinarse y `0x8C080842` permanece guest.

El candidato `0x8C077D12` (índice 12 de la tabla de 21 entradas) requiere que
`actor+0x49C & 0x08000100` esté limpio y que el bit 0 de `actor+0x494` también
esté limpio; con ese estado llama al helper guest `0x8C080034` usando SP de
entrada −12 y PR `0x8C077D5C`. Pasa 44 comparaciones aisladas al forzar ambas
condiciones de gate sobre 11 snapshots/actores. La integración corregida pasa
120 muestras y registra 556 entradas, con eventos observables y RAM de ambos
luchadores iguales. La corrida inicial con la polaridad de +494 invertida falló
en la acción 88 y queda solo como diagnóstico; su reporte no es evidencia final.

El candidato `0x8C077CB6` (índice 10 de la tabla de 21 entradas) usa el gate
+49C y delega en el helper guest `0x8C07FFD8`, con SP de entrada −12 y PR
`0x8C077CEC`. Pasa 22 comparaciones SH-4/C sobre 11 snapshots/actores y ambas
polaridades del gate. En la integración acumulativa, con D12 corregido activo en
ambos lados, CB6 se alcanza 562 veces y conserva 120 muestras, eventos
observables y RAM de ambos luchadores.

El candidato `0x8C077D82` (índice 13 de la tabla de 21 entradas) usa el gate
+49C y delega en `0x8C080DD0` con SP de entrada −12 y PR `0x8C077DB4`. Pasa 22
casos SH-4/C sobre 11 snapshots/actores y ambas polaridades del gate. En la
integración de 120 frames se alcanzó 556 veces, con eventos observables y RAM
de ambos luchadores coincidentes. El helper `0x8C080DD0` continúa en guest.

La función `0x8C077B92` está recuperada en C, pero no es una entrada directa de
la tabla de 21 candidatos: en el snapshot de la pelea Ash/Gato, el índice 7
apunta a `0x8C077AF4`. B92 resuelve `actor+0xDC` mediante `0x8C0A36EA`, lee
`actor+0xEC` y, salvo que este halfword sea `0x4E`, lee los flags bajos de
`resolved_state+0x16`: devuelve 0 cuando los bits 0 y 1 están puestos, y −1 en
los demás casos. Las literales en la captura confirman `+0xDC`, `+0xEC` y el
destino `0x8C0A36EA`; el callback conserva SP de entrada −12 y PR `0x8C077BA4`.
El adapter C propaga los registros que deja el helper, restaura SP/PR y suma el
coste de cada rama: 21 ciclos para `+0xEC == 0x4E`, 29 cuando el bit 0 está
limpio, 35 cuando solo está puesto el bit 0 y 34 cuando ambos bits están
puestos. El differential directo sobre 11 snapshots valida retorno, registros,
PR/SP, RAM externa y costes por ruta. En esos snapshots pasan 173
comparaciones del dispatcher, 484 comparaciones input-command en 15
configuraciones y 220 casos de borde para +F2/+F4. La prueba anterior que sustituía
artificialmente el índice 7 por B92 se retiró; no representa la tabla original.

En la pelea Ash/Gato de 180 frames, con los overrides del selector y B92
activos, se registraron 680 entradas a `0x8C0A4410` y 668 a B92. Una sonda
optativa de PR en el override de B92 atribuye las 668 entradas a un solo
callsite: el PR observado es `0x8C077B0E`, que corresponde a la llamada en
`0x8C077B0A`, dentro del candidato `0x8C077AF4`, a offset `+0x16` de su
entrada. B92 es un helper anidado del
candidato 5 de la tabla de ocho entradas; no es una entrada propia de la tabla
de 21. La captura está en
`artifacts/versus/f3-b92-caller-ash-gato-2026-10-09/calls.ndjson`; el escenario,
hash del build y overrides usados constan en `scenario.json`.

Para repetir esta atribución, se puede definir
`KOFXI_ACTION_CANDIDATE_CALL_TRACE=<archivo.ndjson>` junto con los overrides
`uni_select_input_action,uni_action_candidate_input_state_flags` al lanzar
`scripts/run_recomp_versus.py`. El launcher conserva la variable y la registra
en metadata; cada fila guarda PR, PC inferido (`PR - 4`), actor, SP, ciclos y
r0-r3 al entrar a B92.

La repetición v3 capturó RAM de actores y ciclos en cada frame: campos visibles
y eventos del escenario coinciden en 180/180, y los 0x600 bytes de ambos
luchadores coinciden en 180/180 frames.
El comparador informa `status=pass` para estado de juego/eventos observados,
pero `timing_status=different` y `strict_equivalent=false`: difieren 169 de
180 muestras de ciclos, con delta de −78.866 a −11.197 ciclos; coinciden los
frames 58, 87–95 y 126. No se capturaron eventos UNI de contadores, por lo que
la igualdad probada queda limitada a los estados observados del escenario y RAM
de luchadores. Evidencia reproducible:
`artifacts/versus/f3-b92-action91-{base,candidate}-v3-2026-10-09/` y
`artifacts/versus/f3-b92-action91-comparison-v3-2026-10-09.json`.

Se repitió la comparación base/C en el build que incluye la sonda de caller,
con el mismo SHA de ejecutable (`8c5fb863…`), la misma flash inicial y captura
de ciclos más RAM de actor por frame. Se vuelven a obtener estado visible,
eventos observados y RAM de ambos actores iguales en 180/180; los ciclos
difieren en los mismos 169/180 frames y con los mismos límites −78.866…−11.197.
Los once frames con ciclos iguales son 58, 87–95 y 126. Esto confirma que el
desfase no se debe a una pareja base/candidata con builds o flash distintos y
que permanece separado de la equivalencia del estado capturado. Reporte:
`artifacts/versus/f3-b92-timing-comparison-samebuild-2026-10-09.json`; runs:
`artifacts/versus/f3-b92-timing-{base,candidate}-samebuild-2026-10-09/`.

El candidato `0x8C078768` (índice 14 de la tabla de 21 entradas) valida tres
puertas: `actor+0x48C & 0x7FE1`, `actor+0x490 & 3` y `actor+0x494 & 0x400`.
Con ellas abiertas consulta `0x8C0A4B16`, luego llama a `0x8C0B6440` con acción
37 o 38 según `actor+0x48C bit 3`; ambos helpers permanecen guest. El diferencial
aislado pasa en cuatro capturas completas para los dos caminos de acción y las
tres puertas de rechazo, con retorno, r0-r14, PR/SP y RAM externa iguales. Los costes SH-4
medidos son 14 ciclos para cada rechazo temprano, 39 ciclos para el camino que
consulta la acción 37 y 38 para la acción 38. El override opt-in se ejecutó 738
veces en una reproducción de 200 frames. Las 200 muestras visibles, los 207
eventos observables y los 0x600 bytes RAM de cada luchador en cada frame
coinciden; las muestras de ciclos varían entre −297 y +308 ciclos, por lo que
no se afirma equivalencia temporal exacta. El helper `0x8C0B6440` sigue guest y
el resultado no caracteriza todavía qué estados aceptan semánticamente las
acciones 37/38. Evidencia: `artifacts/versus/f3-candidate-078768-comparison-2026-10-09.json`.

Estos lifts amplían la cobertura de la tabla, pero no cierran la semántica
general input→acción. Quedan por caracterizar resultados para inputs,
orientaciones y estados diversos y recuperar o clasificar los otros predicados.

## Integración en combate

Se ejecutó el mismo escenario dos veces con el mismo ejecutable
(`2da9d07642ae39527947d11716a85d24c285914d5c80d1795f942d779d71db7b`) y flash
inicial. Ambos runs conservaron activos los cuatro overrides C del calculador
de daño; el segundo activó además `uni_select_input_action`. El log confirma
entradas repetidas al override en el recorrido normal de input y pelea. El
comparador pasa 120 muestras: no encuentra diferencia en estado muestreado,
eventos de ciclo de vida/input ni en los 0x600 bytes de cada luchador.

Reporte reproducible:
`artifacts/versus/f3-action-selector-comparison-2026-10-09.json`.
Esta escena de 120 frames no tiene instrumentación UNI ni contadores de
contacto, por lo que el resultado demuestra integración estable bajo esta
secuencia, no equivalencia de cada selección semántica ni del efecto de daño.

Una comparación adicional mantuvo el selector C y los cuatro helpers de daño
en ambas corridas; solo la candidata activó además las dos hojas C anidadas.
También pasa 120 muestras, eventos disponibles y RAM de ambos luchadores. El
hash del binario es idéntico en ambas: `03956eab1ba80333b17ddf73b810dddc72a865cb32712c18b805269c595ce7b2`.
Los logs registran 578 entradas a +F2 y 576 a +F4. Reporte:
`artifacts/versus/f3-action-leafs-final-comparison-2026-10-09.json`.

Una comparación posterior añadió también el candidato `0x8C077A44`: 120
muestras sin divergencias, mismo estado de los luchadores y 576 entradas al
override. El hash común fue
`600431464b991e7ea5e725e38486eb63d29a554e81d6d8aaba7c33d30baeb662`.
Reporte:
`artifacts/versus/f3-action-candidate-a44-comparison-2026-10-09.json`.

Las dos comparaciones integradas anteriores se hicieron antes de corregir la
polaridad del gate SH-4 y no son evidencia final para estos wrappers. La
comparación corregida ejecuta el mismo binario
(`7f584696f8f6f5f4c209faf8bd41b03cf4b25603fdcf2e78d16ae37a15a9dda6`) y flash
inicial en ambos lados, con selector, candidatos +F2/+F4, ambos wrappers y
cuatro helpers de daño C activos en la candidata. Pasa 120 muestras, eventos
observables disponibles y RAM de ambos luchadores; el log registra 576 entradas
a A44 y 563 a A9C. Los helpers anidados `0x8C080D84` y `0x8C080D10` siguen
siendo guest, y esta corrida no instrumenta eventos de contacto ni contadores
de combate. Reporte:
`artifacts/versus/f3-action-input-wrappers-fixed-comparison-2026-10-09.json`.

Una extensión añadió el wrapper C `0x8C0779EC` a esa cadena. Con el mismo
binario (`82c8dc2ae45be5a781263edd3ba3941dbfb962896c99eb3b9a81fa3e146e5c22`)
y flash inicial en ambos lados, pasa 120 muestras y la RAM de ambos luchadores;
el log confirma 567 entradas al override. Reporte:
`artifacts/versus/f3-action-candidate-9ec-comparison-2026-10-09.json`.

Otra extensión añadió el wrapper `0x8C077BFC`; la comparación de 120 frames
pasa y registra 556 entradas al override. Permanecen iguales los eventos
observables y la RAM de ambos luchadores. El helper `0x8C080CD0` se conserva en
guest. Reporte:
`artifacts/versus/f3-action-candidate-bfc-comparison-2026-10-09.json`.

La extensión de `0x8C077C4E` pasa 120 muestras integradas y registra 562
entradas, con eventos observables y RAM de ambos luchadores iguales. Reporte:
`artifacts/versus/f3-action-candidate-c4e-comparison-2026-10-09.json`.

El wrapper `0x8C077D82` pasa otras 120 muestras integradas y registra 556
entradas; no aparecen divergencias en eventos observables o RAM de luchadores.
Reporte: `artifacts/versus/f3-action-candidate-d82-comparison-2026-10-09.json`.

Tras corregir la polaridad del bit 0 de +494, el wrapper `0x8C077D12` también
pasa 120 muestras integradas y registra 556 entradas. La evidencia válida es:
`artifacts/versus/f3-action-candidate-d12-fixed-comparison-2026-10-09.json`;
el reporte de la primera polaridad queda como diagnóstico.

El candidato `0x8C077CB6` pasa la comparación acumulativa de 120 muestras y
registra 562 entradas al override. Reporte:
`artifacts/versus/f3-action-candidate-cb6-comparison-2026-10-09.json`.

## Puente de argumentos para callbacks anidados

Los wrappers recuperados que llaman a helpers guest usan argumentos distintos
en r0-r3. El bridge del selector ahora permite especificarlos por llamada: la
familia con gate `actor+0x49C` prepara `(1180, *(u32 *)(actor+0x49C), actor,
target)`; `0x8C077C4E` usa el mismo arreglo para `0x8C080842`; y `0x8C077D12`
prepara `(*(u32 *)(actor+0x494), 1172, actor, 0x8C080034)`. r4 recibe el actor,
SP y PR conservan los valores de entrada reconstruidos por cada wrapper, y los
registros r5-r14 permanecen en el contexto guest compartido. Es una mejora
parcial del adaptador: las funciones guest siguen sin recuperarse y aún falta
validar de forma amplia el contrato de registros preservados, FPU, retornos y
breakpoints.

El verificador SH-4/C incorpora estas rutas anidadas; pasan 360 casos de gates
en ocho hojas input-command, además de las comprobaciones del selector y las
hojas +F2/+F4. La corrida acumulativa de 120 frames sigue pasando para su
escenario; la extensión con inputs variados sí presenta diferencias
transitorias en el punto de muestreo, descritas abajo. Reporte de la corrida de
120 frames: `artifacts/versus/f3-action-register-bridge-comparison-2026-10-09.json`.

## Límite encontrado con input variado

Una secuencia nueva de 200 frames aplica movimiento, salto y ataques a ambos
luchadores y captura diez snapshots. La verificación aislada del selector y
las hojas con esas capturas pasa con 20 combinaciones snapshot/actor: 23
comparaciones naturales/forzadas del dispatcher, 400 casos de +F2/+F4 y 360
casos de gate en ocho wrappers. El escaneo de los snapshots disponibles sigue
sin encontrar una activación natural de la tabla de ocho.

La integración acumulativa con daño, selector y diez hojas C no pasa igualdad
exacta de todas las muestras: el primer desvío aparece en fight frame 76 y hay
tres muestras distintas (frames 76, 77 y 148), todas en coordenadas, con
actionID/vida/guardia coincidentes. Una captura en frame 80 muestra iguales los
bloques RAM de ambos actores y no divergen los eventos observables. Dos
aislamientos vuelven a reproducir los mismos desvíos: selector C con predicados
guest, y selector más diez hojas C. Esto acota el problema al dispatcher o su
puente genérico de callbacks, no a los cuatro helpers de daño; no distingue aún
entre esas dos causas.

El reporte previo de 120 frames sigue siendo válido sólo para el escenario
concreto usado allí, no como prueba de equivalencia ante inputs variados. El
verificador aislado se amplió para comparar r0-r14, PR y SP después de
normalizar el retorno del handler; reveló que la salida de agotamiento del
dispatcher SH-4 deja r1, r2 y r3 iguales al tamaño de la tabla. El handler C
ahora reproduce ese estado y restaura PR/SP en el selector y los wrappers C con
callbacks anidados. El diferencial ampliado pasa los 20 snapshots: 31
comparaciones del selector y 400 casos de las hojas +F2/+F4; las ocho hojas de
input-command suman 360 casos.

La comparación con movimiento, salto y ataques conserva diferencias transitorias
en las muestras de frames 76, 77 y 148. Para aislarlas, se registraron los 0x600
bytes de cada actor y el contador virtual de ciclos en el mismo punto de muestreo
VBlank. En una reproducción de 85 frames con el selector, las diez hojas de
input y los cuatro helpers de daño C activos, la RAM de actor difiere en los
frames 49, 76, 77 y 84. Los campos visibles coinciden en 49 y 84; en 76–77 Ash
está una actualización de movimiento por delante en la candidata. Ambos
actores vuelven a coincidir en RAM en los frames 78–83. El ciclo candidato menos
base es −55.682 en el frame 49, +52 en el 76 y +129 en el 77; por tanto, el
contador virtual cerca de esas muestras no explica por sí solo qué actualización
causa el desfase. Los ciclos son evidencia correlativa: las funciones C omiten
la ejecución de instrucciones SH-4 y todavía no hay una estimación de coste
validada por función. No se aplicó una compensación de ciclos adivinada.

La captura en el mismo punto de VBlank separa este resultado de las capturas
normales, que ocurren después y ocultaban el avance de una actualización. El
reporte y las muestras reproducibles están en
`artifacts/versus/f3-sample-cycles2-comparison-2026-10-09.json`,
`artifacts/versus/f3-sample-cycles2-base-2026-10-09/` y
`artifacts/versus/f3-sample-cycles2-candidate-2026-10-09/`. La causa temporal
precisa y la equivalencia para los casos de aceptación de callbacks siguen
abiertas.

Evidencia local:
`artifacts/versus/f3-input-matrix-comparison-2026-10-09.json`,
`artifacts/versus/f3-input-matrix-action-only-comparison-2026-10-09.json`,
`artifacts/versus/f3-input-matrix-selector-only-comparison-2026-10-09.json`,
`artifacts/versus/f3-register-return-comparison-2026-10-09.json`.

### Ciclos del bridge y orden del contacto

Una segunda reproducción guardó RAM de ambos actores en cada uno de los 200
frames, con mismo input y hash del flash. Al comparar el evento de impacto con
la muestra VBlank se observó que el SH-4 aplica el hit de Kim después de la
muestra del frame 81, mientras la candidata anterior ya mostraba allí la
acción 362 y el daño. Los callbacks guest del selector ejecutaban sobre una
copia de `Ctx`, pero el handler restauraba PR/SP sin propagar `cycles` al
contexto del scheduler.

El handler ahora conserva los ciclos consumidos por esos callbacks. La nueva
comparación elimina las diferencias visibles de los frames 77–81: posición
durante el salto, acción y contadores de contacto vuelven a coincidir. También
desaparecen los desvíos visibles de frames 96–97. Persisten diferencias de
posición en frames 88–93 y bytes internos en 26 muestras; frame 148 coincide
por completo en los dos bloques de actor en esta reproducción. Los ciclos
siguen divergiendo tras el contacto, así que la propagación parcial no cierra
la fase temporal de las funciones de contacto/daño. Reporte y muestras:
`artifacts/versus/f3-selector-cycle-propagation-comparison-2026-10-09.json`,
`artifacts/versus/f3-frame-ram-base-2026-10-09/` y
`artifacts/versus/f3-frame-ram-candidate-cyclefix-2026-10-09/`.

La traza SH-4 base identificó las escrituras internas que antes parecían
marcadores discrepantes: `0x8C077390` alterna temporalmente `actor+0x4B2` y
`0x8C077916` decrementa el halfword `actor+0x4CE`; los snapshots pueden
muestrearlos en fases distintas. El segundo contador se iguala repetidamente
antes del impacto. La traza está en
`artifacts/versus/f3-selector-field-write-trace-2026-10-09/action-selector-trace.ndjson`.

La comparación aislada de las ocho hojas input-command midió el coste SH-4
omitido por cada lift en 20 snapshots. Los gates de rechazo cuestan 14 ciclos;
las ramas de callback de la familia común cuestan 24. `0x8C077D12` cuesta 14
con gate de `+49C`, 20 con su gate secundario de `+494` y 30 al llamar al
callback. Las hojas +F2/+F4 cuestan 13 con el flag de desactivación, 20 con
pendiente `0xFFFF` y 26 con otro valor pendiente. El bridge aplica esos costes
por rama y el verificador ahora falla si cambia alguno de esos valores.

Con esa corrección, selector, diez hojas de acción y cuatro helpers de
combate/daño corren juntos durante 200 frames con el mismo flash inicial e
inputs. Las 200 muestras coinciden en `actionID`, posición, vida, stun y
guardia; no hay diferencias visibles. Quedan diferencias de RAM de 1–2 bytes
en seis muestras (`+0x4B2`, `+0x4CE`, `+0x4BE` y `+0x57D`) y los contadores de
ciclos no son idénticos, así que esto no cierra equivalencia total de actor ni
la temporización fuera de este escenario. Evidencia:
`artifacts/versus/f3-action-leaf-cycle-cost-integration-2026-10-09.json` y
`artifacts/versus/f3-frame-ram-full-costfix-2026-10-09/`.

Una repetición posterior usó literalmente la misma entrada `scenario.native` en
base y candidata, el mismo binario y flash, con RAM de actor en cada frame.
Ash coincide en las 200 muestras y no hay diferencias en eventos observables
ni en campos visibles; Kim conserva cuatro muestras con bytes internos
distintos. Una traza nueva incluye `actor+0x57D` y muestra que es decrementado
por `0x8C0AC1A8` cada frame. El hit carga el valor 8 para Kim en el frame 81
desde `0x8C0ADCFA`; SH-4 lo decrementa a 7 en el 82 y continúa hasta 1 en el
88 y 0 en el 89. En la candidata el snapshot del frame 88 ya ve 1 mientras la
base aún ve 2; ambos ven 0 en el 89. Esto identifica la diferencia como fase
de muestreo del contador, no como divergencia persistente del resultado del
hit. Evidencia: `artifacts/versus/f3-action-trace-matrix-comparison-2026-10-09.json`
y `artifacts/versus/f3-contact-57d-writer-trace-base-2026-10-09/action-selector-trace.ndjson`.
Los ciclos de la integración aún difieren y `+0x4B2/+0x4CE` también muestran
stores transitorios en frames de movimiento; el cierre temporal sigue abierto.

### Traza del selector en cada llamada real

Para cubrir flags que pudieran aparecer y desaparecer entre snapshots, se
ejecutó la matriz de inputs sobre la ruta SH-4 base con trazado opt-in en cada
entrada al dispatcher `0x8C0A4410` y en cada escritura superpuesta a
`actor+0x48C`. La traza registra 360 llamadas en 183 frames: 322 eligieron la
tabla de 21 candidatos y 38 la de 6; ninguna eligió la tabla de ocho (gate
`actor+0x48C & 0x20000`). Se observaron 40 escrituras al campo, pero ninguna
puso ese bit. El escritor más frecuente, `0x8C06F114`, conserva únicamente los
bits `0x80800001`, por lo que tampoco explica la activación del gate.

Esto cierra la búsqueda de activación natural para esta matriz concreta, pero
no demuestra que la tabla de ocho sea inalcanzable bajo otros estados de
combate. El candidato 5 (`0x8C077AF4`) ya está recuperado y pasa la comparación
aislada SH-4/C en 20 capturas, con ambos gates superiores. Además, una prueba
forzada de la rama de ocho coloca cinco candidatos F2 que rechazan y alcanza
el candidato 5; retorno, registros y RAM coinciden en cuatro capturas completas
y el coste del lift es estable en 78 ciclos. Esta prueba solo cubre ese
candidato y esa ruta aceptada: no prueba los otros siete candidatos ni activa
la rama naturalmente durante el combate. La verificación y el override están
en `recomp/tools/verify_uni_action_selector.cpp` y
`recomp/devices/uni_manual.cpp`; el estado vigente también se registra en
`docs/plans/plan-maestro-decomp-port.md`.
