# F4: reserva de proyectiles, 0x8C0B13FC

Se recuperó el cuerpo C desde el export SH-4 y sus pools. Todavía no se
comparó diferencialmente ni se conectó al helper de A003.

El registro admite ocho plazas por lado, en 0x8C27CC54 con stride 0x1F8.
0x8C0B114C cuenta entradas nulas; 0x8C0B11A6 devuelve la primera o -1.
Ambos cuerpos C pasaron 32768 controles: dos funciones, los 256 patrones
de ocupación y 64 descriptores. Coinciden r0 y lecturas ordenadas; no hay
escrituras. Evidencia: `f4-projectile-slots-2026-10-10.json`.

El creador reserva una tarea BUL_CTL con datos de 0x60C bytes y una tarea
BULLET sin datos. Intenta ambas reservas aunque falle la primera. Si falla
cualquiera, destruye todas las reservas no nulas y devuelve cero.
Si ambas existen, BULLET comparte los datos de BUL_CTL y se registran los
dos contextos en las tablas paralelas 0x8C27CC54/0x8C27CC74. Sin fuente,
la plaza es -1 y no se escriben estas tablas.

La configuración, inicialización y colocación usan los cuerpos C ya
recuperados. Si el descriptor bajo de la fuente difiere del actor padre,
se escribe ese descriptor en actor+5E2 y después se relee para OR 0x8000.

Pendiente: comparar el creador completo, recuperar la destrucción de tareas
0x8C079A54, conectar A003 y verificar ABI/ciclos/interrupciones. La función
de destrucción sigue como puente explícito. F4 continúa abierto.

## Destrucción de tareas recuperada

0x8C079A54 tiene cuerpo C y se conectó a las ramas de fallo del creador.
Lee primero el estado de la tarea; si ya es 0xFFFF llama al diagnóstico
0x8C0950EE y no vuelve a liberar el pool. Para tareas activas lee head/tail
antes de liberar los datos. Después elimina la tarea de la lista, marca su
estado 0xFFFF, actualiza head/tail y llama al pool-free C0x8C079CB4.
El caso intermedio conserva las relecturas de next/previous.

Pasaron48 controles: tres prioridades, cuatro posiciones de lista,
datos nulos/no nulos y estado activo/destruido. Coinciden accesos ordenados,
argumentos/orden de callees y RAM externa. La liberación de heap079E08 y
el diagnóstico0950EE usan efectos sintéticos idénticos; no se da por
recuperada su semántica. Evidencia `f4-task-destruction-2026-10-10.json`.
El primer intento del verificador comparó r4 en una llamada sin argumentos;
se corrigió esa comparación para verificar sólo los argumentos efectivos.

Pendiente inmediato: recuperar079E08 y comparar la reserva de proyectiles
completa en sus ramas de éxito/fallo. ABI/ciclos/IRQ siguen abiertos.

## Liberación de heap real

Se recuperó079E08 y se conectó a079A54. Convierte el tamaño negativo del
bloque a positivo, une el anterior sólo si es contiguo y libre, y después
une el siguiente sólo si es contiguo y tiene tamaño signed32 positivo.
Se mantienen las relecturas nativas, incluyendo dos lecturas de next por
paso durante la búsqueda. El contador privado de autoenlaces no altera
la memoria externa; no se agrega un guard que el original no contiene.

Pasaron102 controles de heap:16 combinaciones de raíz/vecinos y argumento
nulo, con seis tamaños incluyendo INT32_MIN. Pasaron de nuevo48 controles
de destrucción de tareas, ahora con heap release real. Sólo el diagnóstico
0950EE del estado ya destruido queda sintético. Evidencia:
`f4-heap-release-integration-2026-10-10.json`.

No se verifican punteros desconocidos/listas corruptas, ABI, ciclos ni IRQ.
La comparación del creador de proyectiles completo sigue pendiente.

## Creador completo comparado sin funciones simuladas

Pasaron1536 casos de0B13FC con todas las funciones reales, incluyendo
reserva/pool, heap, configuración, inicialización, placement, consultas de
plazas y destrucción de reservas parciales. Las callbacks originales de
las tareas se registran; no se ejecuta su ciclo de actualización aquí.

Matriz: fuente nula/presente, cuatro lados, ambas reservas disponibles,
una plaza de pool, pool lleno, heap insuficiente, cuatro palabras de
coordenadas límite, dos flags, padre nulo/presente con descriptor distinto,
y máscaras de ocupación0/7F/FF. En heap insuficiente la primera tarea falla
al pedir datos pero la segunda puede reservarse; después se destruye.
Con una plaza de pool puede reservarse la primera y fallar la segunda.

Se compara r0, accesos externos en orden y RAM desde offset180000 hasta
su final, cubriendo listas/pool/registro/heap/actores/contadores. Se restaura
la RAM completa antes de ejecutar C. Las escrituras de pila privada se
excluyen. El diagnóstico de tarea ya destruida no aparece en estos casos.
Evidencia: `f4-projectile-allocation-no-stubs-2026-10-10.json`.

Siguiente: conectar los cuerpos de reserva a los helpers A002/A003 y
comparar esas rutas completas. ABI/ciclos/IRQ y runtime siguen pendientes;
F4 permanece abierto.
