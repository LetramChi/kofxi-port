# F4: cuerpo de configuración del actor, 0x8C07961E

Se agregó `uni_8c07961e` a `decomp/kofxi/src/uni.c`, siguiendo el orden
del export ASM y los pools registrados en
`f4-actor-configuration-contract-2026-10-10.json`.

El cuerpo escribe descriptor, selector y valores iniciales; limpia dos
arrays de tres dwords y llama a los inicializadores en el orden nativo.
Después de `0x8C07F328` vuelve a leer `actor+0xDC`: conservar el descriptor
original en una variable para esa consulta cambiaría el comportamiento si
el primer inicializador lo modifica. Los helpers de contexto `0x8C0CF0D8`
y `0x8C0CF110` se ejecutan mediante sus cuerpos C ya recuperados.

Los 13 inicializadores restantes siguen como llamadas explícitas al código
original. Incluyen `0x8C08D9C8`, que recorre registros de tamaño `0x28`,
llama a `0x8C08DA18` y a otro helper sobre `registro+0x18`.
Suponer que basta con `0x8C08DA18` omitiría esa segunda inicialización.

## Estado y siguiente paso

La comprobación de sintaxis C11 y 3072 comparaciones diferenciales pasaron.
La matriz combina 256 descriptores, cuatro selectores límite y tres valores
que el primer inicializador escribe sobre el descriptor. Coinciden el orden
de lecturas/escrituras externas, las llamadas y argumentos, y los 4096 bytes
del fixture. Los 13 inicializadores usan efectos sintéticos idénticos en
ambas rutas; los dos helpers de contexto ejecutan sus cuerpos reales.
Evidencia: `f4-actor-configuration-differential-2026-10-10.json`.

No se conectó al inicializador de actores: la ruta existente conserva la
llamada original a `0x8C07961E`. Faltan recuperar los 13 inicializadores,
ampliar los fixtures y verificar ABI, ciclos e integración temporal.
Este avance no cierra F4.

## Cuatro inicializadores reales

Se recuperaron y conectaron `0x8C079108`, `0x8C0849A0`, `0x8C0DC5DC`
y `0x8C0C5FE0`. Pasaron 4096 controles individuales: cuatro funciones,
256 patrones de bytes consecutivos y cuatro alineaciones. Coinciden los
accesos externos ordenados y todo el fixture. El retorno incidental r0
no forma parte de estos cuerpos void.

`0x8C0C5FE0` conserva inicialmente bits `0x18` de `actor+0x59C`, limpia
cuatro palabras separadas por 12 bytes con valor `0x00FF`, y vuelve a leer
el byte antes de aplicar `0xFD`. `0x8C0DC5DC` limpia 32 registros de ocho
bytes en orden de palabras `+4, +0, +2, +6`. `0x8C0849A0` deja intactos
los bytes `+6/+7`; no se reemplazó por memset.

El configurador completo pasó de nuevo sus 3072 controles con estas cuatro
implementaciones reales y nueve inicializadores sintéticos. Se aumentó el
límite de instrucciones del verificador de 1000 a 4000 para ejecutar el
bucle nativo de 32 registros; el primer intento se detuvo por ese límite.
Evidencia: `f4-actor-configuration-leaves-2026-10-10.json`.
La ruta de juego sigue usando el configurador original hasta cerrar las
restantes dependencias y la integración temporal.

## Borrado inicial y array de transformaciones

Se conectaron otros dos inicializadores del configurador:

- `0x8C08408C` limpia exactamente `0x8C` bytes mediante el byte fill C
  recuperado `0x8C022BE0`.
- `0x8C08D9C8` inicializa registros de `0x28` bytes mediante los cuerpos
  reales de `0x8C08DA18` y el nuevo `0x8C0854E0`. Este último escribe los
  bytes 0/1 a cero, 2..5 a `0xFF`, y cinco palabras desde +6 a cero.
  El límite de iteraciones es signed32: los negativos no iteran y r0=0.

La matriz de hojas ampliada pasó 7168 controles, incluyendo patrones de
bytes y cuatro alineaciones. Para el array se alternaron counts
0,1,3,4,0x80000000,0xFFFFFFFF según el patrón módulo seis (no producto
cartesiano completo). Se comparó también su retorno. El configurador pasó
sus 3072 casos con siete inicializadores sintéticos restantes. Evidencia:
`f4-actor-transform-array-2026-10-10.json`. ABI, ciclos, interrupciones y
la conexión al inicializador activo siguen pendientes.

## Registro +268 y estado de efectos

Se recuperaron `0x8C082330`, `0x8C0823C0` y `0x8C0B18F4`, y se
conectaron los dos últimos al configurador. El primero limpia bytes
+12..+1F y después palabras +E/+10 del registro. El segundo conserva
la secuencia de tres dwords, una palabra, un byte, la palabra sentinela
+20 y la llamada al primero.

En `0x8C0B18F4` las filas de cuatro palabras avanzan sólo seis bytes:
la última palabra de cada fila coincide con la primera de la siguiente.
Se conservan todas las escrituras repetidas, así como la escritura cero,
relectura y OR 0x20 de la palabra de flags. No se sustituyó por un borrado
compacto que eliminara accesos observables.

Pasaron 10240 controles de diez hojas/cuerpos (256 patrones, cuatro
alineaciones, con la matriz de counts previamente indicada) y 3072 del
configurador con cinco inicializadores sintéticos restantes. Evidencia:
`f4-actor-configuration-extra-leaves-2026-10-10.json`.
Pendientes en esta cadena: 07F328,0AAEAC,095B80,0E23BC,079474. También
siguen pendientes ABI/ciclos/IRQ e integración activa; F4 no está cerrado.

## Arrays de efectos y estado auxiliar

Se recuperaron `0x8C07F328`, `0x8C0AAE3E` y `0x8C0AAEAC`.
El primero inicializa dos registros con stride 0x1C, preservando el orden
de bytes, palabras y dwords, las palabras sentinela y los campos finales.
El segundo limpia dos arrays de seis dwords de forma intercalada.
El tercero ejecuta el byte fill real sobre 16 bytes y termina llamando al
segundo cuerpo C; no quedan puentes internos en estas tres funciones.

Pasaron 13312 controles de cuerpos individuales y 3072 del configurador.
Al sustituir el primer inicializador sintético por su cuerpo real, la
tercera dimensión de la matriz del configurador pasó a ser el patrón inicial
de memoria (0,0x3C,0xFF); ya no se simula que ese inicializador modifique
el descriptor. Los registros se comparan enteros y por accesos ordenados.
Quedan simulados sólo 095B80,0E23BC,079474. Evidencia:
`f4-actor-effect-arrays-2026-10-10.json`. ABI/ciclos/IRQ y conexión al
inicializador activo continúan pendientes.

## Configuración e inicialización completas sin simulación de callees

Se recuperaron los tres cuerpos pendientes: `0x8C095B80`, `0x8C0E23BC`
y `0x8C079474`. El configurador llama ahora directamente a todos sus
inicializadores C, manteniendo el orden nativo. Se conectó también al
cuerpo C de `0x8C0B0CCC` en las ramas con padre y sin padre.

Resultados sin callees sintéticos:

- 16384 controles de 16 cuerpos individuales, con patrones y alineaciones.
- 3072 del configurador completo.
- 300 del inicializador de actores, incluyendo fuente nula y alias fuente=actor.
- 256 de creación de efectos, incluyendo fallo del pool y ramas con/sin padre.

Coinciden los accesos externos ordenados, los fixtures completos, los
contadores y el retorno de creación. El dispatcher de transformaciones
utiliza el scratch guest explícito de los verifiers. Evidencia:
`f4-actor-configuration-no-stubs-2026-10-10.json`.

Esto cierra la recuperación semántica de esta ruta bajo los fixtures
controlados; no prueba ABI, pila privada, ciclos ni interrupciones.
El ejecutable normal no se cambió a esta ruta y A002/A003 todavía tienen
handoffs por integrar. El alcance completo de F4 continúa abierto.
