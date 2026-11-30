# F4: creación de tareas 0x8C079918

Se recuperó el cuerpo `uni_8c079918`, aún sin conectar al runtime.
Diferencial: 60 controles contra SH-4, con pool/heap/memset/copia de nombre
sintéticos. Evidencia y hashes: `f4-task-creation-body-2026-10-10.json`.

## Reserva y fallos

Argumentos: callback, puntero guest al nombre, prioridad signed32,
tamaño de datos y contexto padre. Rechaza prioridad >=256 con comparación
**signed**; no existe lower bound. El control -1 conserva indexado modular
de 32 bits antes de la tabla, sin inventar una validación nueva.

Llama a 0x8C079C7C para tomar una tarea del pool. Si no hay tarea retorna0.
Tamaño0 omite heap y usa data0. Para tamaño distinto de cero llama a
0x8C079CD8; si falla devuelve la tarea mediante 0x8C079CB4 y retorna0.
En éxito limpia datos vía 0x8C022BE0(data,0,size).

## Registro y scheduler

Lee head/tail en 0x8C18F444/0x8C18F448 + prioridad*8 antes de escribir
a la tarea. Inicializa campos +0=0,+8=callback,+12=0,+16=data,
+28=padre,+4=prioridad,+32 word0. Llama 0x8C0FC9F4(task+34,name,15)
y limpia byte+49. No reemplaza esa copia por lógica host supuesta.

Lista vacía: head=task, task+20/+24=0. Lista existente: task+20=0,
task+24=tail, tail+20=task. Escribe head y tail globales en ese orden;
tail nuevo siempre es task. Retorna task.

Se compararon retorno, calls/args/orden, accesos externos, bytes de objetos
y head/tail. Los 60 controles incluyen prioridades0/45/255/256/-1, lista
vacía/existente, tamaño0/0x60C y tres resultados de reserva. No prueban
pool/heap real, ABI/ciclos/IRQ ni reglas generales del scheduler.

## Próximas dependencias

Pool 0x8C079C7C toma un puntero mediante un índice u16 y lo incrementa;
free 0x8C079CB4 decrementa ese índice y vuelve a guardar el puntero.
Heap 0x8C079CD8 recorre bloques y divide o marca bloques usados; su
aritmética y los caminos de fallo requieren comparación separada.
Estas observaciones proceden de exports SH-4/Ghidra; aún no acreditan
C recuperado para esos helpers.

## Pool recuperado y conectado

`uni_8c079c7c` y `uni_8c079cb4` ahora son C directo en creación de tareas.
Reserva lee u16 en 0x8C193444; si >=256 retorna0. En éxito **relee** ese
índice, incrementa el word y devuelve el dword de 0x8C193044+índice*4.
Devolución lee el índice, decrementa low16 y escribe el puntero en la nueva
posición. No valida puntero ni underflow: índice0 se transforma en65535.

393216 controles recorren ambas funciones × todos los índices u16 × tres
punteros, comparando reserva r0, accesos ordenados, word del índice y su
word superior, slot dword, incluido el caso en que slot e índice coinciden.
El r0 de devolución no se considera contrato (los callers lo ignoran).

Los 60 controles de creación vuelven a pasar ejecutando ambos helpers
pool SH-4 reales frente al C directo, y comparan también índice/slot finales.
Quedan tres stubs: heap 0x8C079CD8, memset 0x8C022BE0 y copia de nombre
0x8C0FC9F4. Evidencia: `f4-task-pool-2026-10-10.json`. Los resultados anteriores
con pool sintético quedan históricos. Falta verificar invariantes de vida
en una partida, ABI/ciclos/IRQ y conectar esta creación al runtime.

## Creación sin bridges internos

Se conectó heap `uni_8c079cd8` a creación y se recuperaron sus operaciones
`uni_8c022be0` (relleno byte do/while) y `uni_8c0fc9f4` (copia limitada con
padding0 y doble lectura de bytes no nulos). Los cinco helpers internos
(pool/free/heap/fill/copy) ya se ejecutan en C, sin callbacks externos.
Se mantiene por compatibilidad el argumento calls de la API, ignorado.

Los 60 controles pasan ejecutando **toda la ruta SH-4 original sin stubs**
y comparando contra C, incluidos heap/fill/nombre reales, retorno, accesos
ordenados y bytes de tareas/heap/pool/listas. Fuente:
`f4-task-creation-no-stubs-2026-10-10.json`.

El tamaño0 de creación evita llamar fill. La función fill original es un
do/while que decrementa primero: count0 efectuaría 2^32 escrituras; no se
reemplazó por memset estándar. Ese extremo no se ejecutó en el comparador.
La copia se comprobó en esta integración para el nombre EFFECT/count15;
faltan matriz de strings/counts/aliasing, no se acredita toda la libc.

Este cierre es semántico para la matriz de creación indicada. Quedan ABI,
ciclos, IRQ, integración real y liberación/coalescing. El wrapper A002
todavía no llama este cuerpo C; no se declara cerrado F4 ni scheduler.
