# F4: actualización de acción de efecto, 0x8C06EDDC

Se recuperó el cuerpo C desde el ensamblador. Lee la acción F0 y ejecuta
la consulta de actor padre0A3806 C. Las consultas0A3836/0BC976 y el reset
095D36 permanecen puentes explícitos. Los argumentos efectivos son1/3/1;
el decompilador mostraba registros incidentales como argumentos adicionales.

Si action < count, se leen ambos bytes de metadata en record+4+action*4.
Sus valores no se usan después del reset095D36, pero los accesos se
conservan. Actor+39F se OR con3F; actor+270 se AND con600. Después del
reset se releeEC para copiarlo aEE, se escribe la acción seleccionada enEC,
y se ponen F0/F2/F4 aFFFF. Actor+498 se OR con20, actor+490 se AND primero
conFFFFFFFE y luego conFFFFFFFD, mediante lecturas/escrituras separadas.
Se limpia el byte3EC.

Pasaron192 controles: cuatro descriptores, cuatro acciones, cuatro variantes
y tres tamaños de tabla. El reset sintético cambiaEC aA55A para comprobar
la relectura posterior. Coinciden orden de accesos externos, argumentos y
orden de callees, y RAM externa. Evidencia:`f4-effect-action-update-2026-10-10.json`.

Pendientes: recuperar los tres callees, integrar el cuerpo con el helper
A002 y verificar ABI/ciclos/IRQ/runtime. El helper aún llama al update
original; no se atribuye a estos controles equivalencia de sus dependencias.

## Reset y resolver rival reales

Se recuperaron095D36 (reset de estado) y0A3836 (actor rival desde contexto).
El reset conserva campos no escritos por el original, inicializa el byte
record+48 a3 y limpia las palabras/arrays en orden. No se sustituye por
memset. El resolver usa el contexto rival ya recuperado y sólo lee+10 si
el contexto no es nulo.

Pasaron17408 controles de17 cuerpos de inicialización/reset,1536 del
resolver rival y192 del update, ahora con un único callee sintético0BC976.
El primer intento del verificador del resolver reutilizó r4 después de
la ejecución nativa, aunque0A3644 modifica ese registro. Se corrigió para
pasar a C el descriptor de entrada original; se conserva el diagnóstico
de discrepancias. No se atribuye preservación de r4 a esta prueba semántica.

Evidencia:`f4-effect-update-callees-2026-10-10.json`. Pendientes la consulta
de acciones0BC976, conexión al helper y ABI/ciclos/IRQ/runtime.

## Consulta de acciones C con frame guest explícito

Se recuperó0BC976. Selector se estrecha a word y variante a byte; un mapa
byte en35B058 selecciona una fila de stride98. Se consultan en orden los
bancos con máscaras8300,600C00,1803000: no son else-if y la última bandera
que coincide gana, conservando las lecturas anteriores. El offsetword de
la variante se suma al base;FFFF usa la primera palabra de la tabla.

Sin banderas, el original lee el puntero previo de su local scratch+4.
El cuerpo C requiere un frameguest explícito de16bytes, conserva sus
lecturas/escrituras y no inventa un valor para el puntero. Se agregó
`UniSec4Calls.action_scratch` opcional: cero conserva el lookup original;
con frame proporcionado06EDDC ejecuta todos sus cuerpos C.

Pasaron32768 controles del lookup (8 combinaciones de bancos,4 selectores,
256 variantes,4 offsets), comparando retorno, accesos ordenados de tabla y
frame y los16bytes del frame. El update pasó de nuevo192 controles sin
callees sintéticos. Para los casos sin banco, el verificador nativo siembra
el local de lookup al entrar; C recibe ese mismo word en su scratch.
Esto verifica el cuerpo con estado de pila controlado, no la pila natural
del juego. En fixtures de variante0 el offsetword pisa parte del count;
los192 casos no son una matriz independiente de counts reales.

Evidencia:`f4-action-table-effect-update-2026-10-10.json`. Pendientes
scratch/ABI/ciclos/IRQ en runtime y conexión al helper de creación.
