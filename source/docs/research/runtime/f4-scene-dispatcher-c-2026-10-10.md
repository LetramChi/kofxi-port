# F4: dispatcher de escenas recuperado en C

Se añadieron cuerpos semánticos C para `0CD9C4` y sus dependencias pendientes
`095814`, `095568`, `095600`, `095668`, `095718`, `079B32`, `079B50`
y `0CEC3C`. Todas las direcciones tienen prefijo `0x8C`. No hay activación
nueva en el boot ni ejecución de los callbacks que registra el dispatcher.

`079B32` escribe el callback en tarea+8 solamente si la tarea no es nula.
`079B50` copia tarea+12 a tarea+8; no tiene guardia de puntero nulo.
`095814` pone bit 1 y limpia bit 0 del byte `27CA88` mediante dos accesos
separados. Si la escena pertenece a `03xx`, pone bits 0 y 1 en `27CA89`.

`095568` copia `27CB5D` a `27CB5E` solamente cuando es distinto de cero,
vuelve a leerlo para esa copia y limpia `27CB5D`, `27CB5C`, `27CB61` y los
bytes `27CBAE+lado*504` hasta el límite leído de nuevo en `27CB70`.

`095600` y `095668` consultan `27CB5E` por cada lado, limpian dos bits
de `27CA8C` con accesos separados y escriben respectivamente modo 2 o 3
en `27CB6C+lado`. La condición compara dos bytes extendidos con signo
como enteros **sin signo**. El array de modos puede solaparse con el límite
`27CB70`: preservar la lectura por iteración es necesario para índices
fuera del uso habitual. `095718` es la escritura del modo 2.

`0CEC3C` no tiene efecto externo semántico, pero el original sí escribe
su argumento en pila privada. La composición C omite ese efecto privado;
no pretende preservar registros, pila, ciclos ni IRQ.

## Verificación

La matriz de dependencias contiene 11.264 casos: once funciones × 256
índices/límites byte × cuatro configuraciones. Comprueba las rutinas previas
de retiro junto a estas siete dependencias, accesos externos ordenados y
RAM completa salvo el intervalo de pila del fixture. La tarea nula se
cubre en `079B32`; `079B50` usa una tarea válida.

La matriz de composición contiene 8.192 casos: selector y dispatcher con
cuatro escenas, dieciséis patrones de selección, dieciséis de actividad,
dos modos y dos tablas. Usa los callees reales del intérprete, no respuestas
sintéticas. Compara accesos y RAM completa salvo pila privada, y el retorno
solo para el selector. Las ramas 0, 3, 5 y default del dispatcher no son
alcanzables mediante los retornos del selector recuperado en este fixture;
su código se conserva, pero esta matriz no las certifica.

Resultado y hashes: `f4-scene-dispatcher-c-2026-10-10.json`. Sigue pendiente
la equivalencia de CPU/IRQ y la ejecución temporal del replay, además del
resto del alcance de F4.
