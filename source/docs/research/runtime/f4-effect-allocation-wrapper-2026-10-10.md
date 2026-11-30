# F4: wrapper de asignación de efectos 0x8C0B16D4

C parcial: `uni_8c0b16d4`; comparación contra SH-4 en 256 casos con
allocator principal, inicialización y posicionamiento sintéticos.
No se declara cerrado A002 ni el sistema de vida de objetos.

## Contrato

Seis argumentos ABI: contexto padre, flags, callback de ejecución,
x low16, y low16, source. Si source es cero, side=0; si no, lee
(source+0xDC)&12 >>2. Llama a **0x8C079918** con callback,
string guest `0x8C111628` (EFFECT), side+45, tamaño 0x60C y padre.
Retorna 0 inmediatamente si esa asignación falla.

En éxito, lee actor de contexto nuevo+16 y escribe contexto nuevo en
actor+0x5DC. Luego llama **0x8C0B0CCC(contexto, source, flags)**.
Si source no es cero, escribe x/y low16 en actor+0x5EC/+0x5EE y llama
**0x8C0B1370(actor, source)** para posicionamiento. No escribe esas
coordenadas ni llama placement cuando source es cero. Retorna el contexto
nuevo, conservando el actor obtenido antes de la inicialización.

## Evidencia y límites

`f4-effect-allocation-wrapper-2026-10-10.json` registra matriz, hashes y
resultado. Incluye side 0..3, source nulo/no nulo, fallo/éxito, bordes
signed16 y bits altos en x/y, cuatro variantes de flags. Compara retorno,
argumentos/orden de llamadas, accesos ordenados y bytes externos.

Las tres dependencias siguen bridged; este C no está conectado todavía
al runtime A002 ni tiene prueba ABI/ciclos/IRQ. El allocator real y sus
reglas de tareas/memoria siguen pendientes. El helper de inicialización
0x8C0B0CCC además copia campos del padre y tiene ramas float/callbacks,
por lo que no debe sustituirse por un memset o por la copia de actor.

## Posicionamiento recuperado y conectado

`uni_8c0b1370` ya es C directo en el wrapper. Si actor o source es cero,
no accede a RAM externa. Lee source+0x8C bit 1 para el signo del offset x
(actor+0x5EC); relee source+0x8C bit 0 para el signo del offset y
(actor+0x5EE). Suma esos offsets a source x/y (words +0/+2), escribe
actor x/y y limpia los dwords actor+0x48/+0x4C. Tanto negaciones como
sumas retienen low16; no se saturan coordenadas.

La lectura de source y no una copia anticipada preserva casos alias:
por ejemplo source=actor-2 hace que la escritura de x afecte la posterior
lectura de y. El diferencial compara accesos ordenados y bytes externos
para 525568 casos: todas las orientaciones byte, gates nulos, alias igual
/y desplazado, y barridos de todos los words de offsets y coordenadas
por cada combinación de los dos bits de orientación. No se interpreta
el r0 incidental como contrato de retorno (los callers lo ignoran).

El wrapper vuelve a pasar 256 controles ejecutando el placement SH-4 real
frente al C directo, con sólo dos stubs: allocator 0x8C079918 e inicializador
0x8C0B0CCC. Evidencia: `f4-effect-placement-2026-10-10.json`. Los resultados
previos con tres stubs son históricos. Quedan ABI/ciclos/IRQ e integración
runtime, además de los dos helpers todavía nativos.

## Asignación de tareas conectada a C

El wrapper ahora llama directamente `uni_8c079918`: ya no usa bridge para
la asignación principal. Sus pool/free/heap/fill/copy internos también son C.
Los 256 controles pasan ejecutando toda esa ruta SH-4 real y placement real;
queda **un único stub**, inicializador 0x8C0B0CCC. En esta matriz el fallo de
asignación se produce mediante pool agotado; el fallo de heap se cubre en
los controles específicos de creación de tareas, no en este incremento.

Además, fill/copy pasan 282340 controles: fill cuenta1..256, todos los byte
values y cuatro alineaciones; copy cuenta0..32, terminadores0..33, bytes
1/0x80/0xFF y seis desplazamientos solapados/distintos. Coinciden accesos
ordenados, bytes RAM y r0 de copy. No se ejecuta fill count0 ni se demuestra
su enorme recorrido modular. Evidencia:
`f4-task-memory-effect-integration-2026-10-10.json`.

Se conserva el inicializador explícito y el wrapper aún no está conectado
al runtime A002; ABI/ciclos/IRQ y vida real de objetos permanecen abiertos.

El wrapper también llama el cuerpo inicializador C: 256 controles pasan
con siete stubs internos de configuración/contexto/transformaciones,
además de 300 controles del cuerpo aislado. Evidencia:
`f4-actor-initialization-differential-2026-10-10.json`. El resultado anterior
con inicializador entero sintético es histórico; no prueba esas dependencias.
