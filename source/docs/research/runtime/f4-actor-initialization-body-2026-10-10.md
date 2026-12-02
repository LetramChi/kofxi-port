# F4: cuerpo de inicialización de actor 0x8C0B0CCC

Se recuperaron ambas ramas en `uni_8c0b0ccc`. **Sólo compilación confirmada**;
falta comparación diferencial. No se conectó al wrapper ni al runtime.
Pools verificados contra ROM y hashes en
`f4-actor-initialization-body-2026-10-10.json`.

## Con padre

Obtiene actor de context+16, configura mediante 0x8C07961E con
(source+0xDC)&63 | flags y source+0xEA signed16. Copia +0xE4 low6, OR flags
con relectura del destino; copia +0x5F1, escalas +0x90/+0x94, orientación
+0x8C (OR0x3C), coordenadas words +0/+2. Limpia +0x48/+0x4C.

Lee factor float32 en 0x8C0B0E08 y source+4, escribe su suma en actor+4.
Después escribe byte actor+8=1, relee byte y descriptor y ejecuta helper
contador 0x8C08D170, **sobrescribiendo actor+4**. Esa primera escritura no
se elimina, porque pertenece al contrato observable de accesos.

Copia +0x5E2,+0x9C,+0xA0,+0xA8,+0xAC y arrays de cuatro dwords en
+0xB4/+0xC4, words +0xD4/+0xD6 y bytes +0xD8/+0xD9; limpia +0xA4.
Resuelve contexto desde source+0xDC y enlaza actor+0x28C.
Copia tres estructuras de tamaño0x28 en +0x29C; para cada una llama
0x8C084E28 con cinco argumentos (1,0,0,0,estructura+0x18).
Guarda source en actor+0x5F4.

Vuelve a resolver contexto para actor+0x28C: si descriptor&0x01E03C00 y
word+0x5E2&0x8000, usa word+0x5E2 low6; si no y descriptor&0x01E08000,
consulta 0x8C0A3806 y lee descriptor del actor resuelto; en los demás
casos relee descriptor propio. No se fusionan ambas resoluciones.

## Sin padre

Configura con (0x10000,0x30,actor), byte+0x5F1=0, escalas2.0,
orientación+0x8C=0, posición320/240, +0x48/+0x4C=0, byte+8=9 y float+4
obtenido del helper contador. Byte+0x298=0x26, +0xA4/+0x9C=0,
+0xA0=0x8C12F154, arrays+0xB4=0xFFFFFF y +0xC4=0, +0xAC=0,
byte+0xD9=0, +0xA8=1. Inicializa tres transformaciones vía 0x8C08DA18 y
limpia +0x5F4.

## Pendiente

Siete dependencias quedan explícitas. Falta comparar cuerpo, callbacks,
bytes y accesos contra SH-4 con efectos controlados y luego con callees
reales. También faltan ABI/ciclos/IRQ e integración; no es cierre de F4.

## Diferencial del cuerpo y conexión al wrapper

El cuerpo pasa 300 controles: tres disposiciones del padre (nulo, distinto,
mismo actor), cinco descriptors, cinco flags y cuatro words de selector/
override. Incluye signed16, máscara de override, contexto resuelto y wrap
counter255→0. Los siete callees se sustituyen por callbacks con efectos
controlados; el helper float contador ejecuta SH-4 real. Se comparan llamadas,
argumentos/orden, accesos ordenados y todos los bytes del fixture.

Se conectó al wrapper de efectos; sus 256 controles vuelven a pasar
con creación de tareas/heap/fill/copy, cuerpo inicializador y placement
nativos reales. Ya no se sustituye el inicializador entero: sólo sus siete
callees. El aumento en cantidad de stubs refleja una frontera más interna,
no recuperación de sus siete implementaciones. Evidencia:
`f4-actor-initialization-differential-2026-10-10.json`.

El estado anterior de sólo compilación queda histórico. Faltan la semántica
real de esos callees, cobertura float amplia, ABI/ciclos/IRQ e integración
A002 en partida. No se considera cerrada la creación de actores ni F4.

## Índice e inicialización de contexto recuperados

`uni_8c0cf0d8` calcula `((side*3)+group)*6+2`, side=(descriptor&12)>>2,
group=(descriptor&48)>>4. No accede a RAM externa.
`uni_8c0cf110` escribe selector low8 en record+12, limpia words+6/+8,
tres words+0/+2/+4, bytes+13/+14 y word+10, en ese orden, y retorna1.
El byte+15 no se toca; no se reemplaza por un memset de16 bytes.

Pasan 327680 controles: resolver con todos los words low16 y bits altos
no cero; inicializador con todos los words selector y cuatro alineaciones.
Coinciden r0, accesos ordenados y bytes RAM. Se conectaron ambas funciones
al inicializador de actores: siguen pasando 300 controles del cuerpo y
256 del wrapper ejecutando estos dos helpers SH-4 reales.
Evidencia: `f4-actor-context-2026-10-10.json`.

Quedan cinco callees sintéticos: configuración0x8C07961E,
transformaciones0x8C08DAAE/0x8C084E28/0x8C08DA18 y resolución0x8C0A3806.
No se declara ABI/ciclos/IRQ ni integración runtime. La prueba anterior
con siete stubs queda histórica.

## Transformaciones: hojas recuperadas

Se recuperaron `uni_8c08da18` (inicializa campos) y `uni_8c08daae` (copia
campos) con orden de accesos original. Pasan 12288 controles: ambas hojas,
256 patrones de bytes consecutivos, cuatro alineaciones y seis offsets
source/destination, incluyendo solapamiento y misma dirección. Coinciden
r0=0, accesos ordenados y todos los bytes del fixture.

Inicialización pone byte+0x10=1, byte+0x11=0, word+8=0xFFFF,
byte+0x12=0, words+10/+12/+14=0, bytes+0x13..+0x15=0, dword+0=0,
bytes+0x18..+0x1B=0, byte+0x1C=0xFF, word+0x26=0.
Copia los mismos campos excepto byte+0x10, con el orden original;
no sustituye la rutina por copia completa ni snapshot anticipado del source.
Los campos restantes permanecen intactos.

Evidencia: `f4-actor-transform-2026-10-10.json`. Aún no se conectaron
al inicializador; el siguiente incremento debe ejecutar estas hojas
nativas reales. Falta ABI/ciclos/IRQ e integración runtime.

## Transformaciones conectadas al cuerpo

Se conectaron ambas hojas C al inicializador. Pasan nuevamente 300 casos
del cuerpo y 256 del wrapper, ejecutando 0x8C08DA18/0x8C08DAAE SH-4 reales
en la referencia. Quedan tres stubs: 0x8C07961E, 0x8C084E28 y 0x8C0A3806.
Evidencia: `f4-actor-transform-integration-2026-10-10.json`.

El dispatcher 0x8C084E28 usa tabla0x8C12A850, indexada por tipo low4.
La creación llama tipo1, que apunta a0x8C084E96. Ese callback sólo escribe
cuando mode low8=1: byte+1=0, bytes+2/+3/+4=0xFF, words+14/+6/+8/+10/+12=0,
en ese orden; retorna0 en ambas ramas. No toca byte+0/+5. El dispatcher
retorna-1 y arma un vector en stack; en el ASM escribe dos veces el word
local+2 (el tercer argumento queda sobrescrito por el cuarto). Estas
observaciones se contrastaron con ROM/disasm; falta recuperar/verificar
esa llamada y el resto de tipos. No se considera cerrado el dispatcher.

## Callback tipo1 y cuerpo dispatcher

`uni_8c084e96` pasa 786432 controles: todos los mode words low16 (bits
altos no cero), cuatro alineaciones y tres patrones de destino. El vector
entrante es una dirección inválida deliberada que el callback no lee.
Coinciden r0=0, accesos ordenados y bytes externos en rama activa/inactiva.

Se recuperó además el cuerpo `uni_8c084e28`, con scratch guest de16 bytes
propiedad del caller. Preserva los words privados +14/+12/+10/+8, los
reads/stores del vector +0/+2 (incluida sobrescritura), lookup de tabla por
low4, llamada modo1 y retorno-1. El target0x8C084E96 es C directo;
los demás targets permanecen como bridges. **Sólo compilación confirmada
para el dispatcher**: falta diferencial de pila, handoff y tabla. No se
conecta aún al inicializador/runtime ni se acredita recuperación general
de callbacks. Evidencia: `f4-transform-type1-callback-2026-10-10.json`.

## Dispatcher verificado y conexión de tipo1

El cuerpo dispatcher pasa 262144 controles: todos los tipos u16, bits
altos no cero y cuatro patrones signed16 de operands. Compara r0=-1,
16 bytes de frame privado/accesos ordenados, lookup de tabla, target/args
y efectos externos. Ejecuta callback0x8C084E96 real; sustituye los demás
callbacks. No se declara recuperación de esos callbacks generales.

`UniSec4Calls.transform_scratch` permite proporcionar un frame guest de
16 bytes propiedad del caller. Si es cero se conserva el bridge original.
Con frame no cero, el inicializador llama dispatcher C; la referencia SH-4
recorre dispatcher y callback tipo1 reales. Pasan 300 controles del cuerpo
y 256 del wrapper. Quedan **dos callees sintéticos**, 0x8C07961E y0x8C0A3806.

La comparación exterior excluye accesos privados del scratch proporcionado:
no prueba que corresponda a la pila/PC/IRQ de integración. El dispatcher
sí tiene control privado aislado en la matriz indicada. El runtime normal
no proporciona ese frame todavía. Evidencia:
`f4-transform-dispatch-integration-2026-10-10.json`. Quedan ABI/ciclos/IRQ,
configuración/resolver y conexión A002 real antes de cerrar esta ruta.

## Resolver del actor padre conectado

`uni_8c0a3806` usa el resolver descriptor→contexto, retorna0 si el contexto
es nulo y, en otro caso, lee directamente context+16. Se ajustó el C previo:
la comprobación genérica de dirección SDRAM no existe en el original.
Pasan1536 casos (descriptors byte completos/bits altos, contexto nulo/no
nulo, tres valores de retorno) con r0/accesos ordenados/sin writes externos.

Se conectó al inicializador, y pasan sus300 controles y256 del wrapper
con ese resolver SH-4 real. Queda **un stub**, 0x8C07961E. Evidencia:
`f4-parent-actor-integration-2026-10-10.json`. No se prueba contexto inválido
fuera de RAM, ABI/ciclos/IRQ ni integración real.

La configuración0x8C07961E inicializa descriptor/selector y arrays antes
de encadenar múltiples inicializadores/contextos/transforms. Pools y
llamadas directas se registraron en
`f4-actor-configuration-contract-2026-10-10.json`; esa función aún no tiene
C recuperado. Reducir la frontera a un stub no equivale a cerrar sus callees.
