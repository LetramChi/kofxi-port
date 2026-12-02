# F2: inventario de destinos Sec4

Actualizado: 2026-10-09.

El inventario reproducible está en
[`sec4-handler-inventory-2026-10-08.tsv`](../research/animation/sec4-handler-inventory-2026-10-08.tsv)
y se genera con `scripts/kofxi/report_sec4_handler_coverage.py` usando la ROM
descifrada. El script valida que la tabla `0x8C12B0B0` contenga 157 punteros
únicos, alineados y dentro de la RAM de código; luego cruza cada slot con los
censos Sec4 y las rutas de acción analizadas.

El cruce incluye 43 archivos UNI: 41 censos disponibles y dos archivos sin
Sec4 analizable. En los 41 censos aparecen 70 de los 157 opcodes, con 54.177
apariciones acumuladas. Los 87 ausentes del corpus no se clasifican como
código muerto. Trece destinos tienen implementación C completamente verificada;
A029 tiene un cuerpo C parcial. Los verificados son A001 (`0x8C097E5A`),
A010 (`0x8C09879C`), A015 (`0x8C098912`),
A01A (`0x8C0989DE`), A01B (`0x8C098A54`), A01C (`0x8C098AAE`), A024
(`0x8C098E20`), A028 (`0x8C099166`), A02C (`0x8C099450`) y A05C
(`0x8C09B6FC`), A06A (`0x8C09BE06`), A06B (`0x8C09BE64`) y A080
(`0x8C09CC98`). Otros 143 no tienen implementación C.

A01B aplica el par de operandos solo si la máscara se cruza con el byte
`object+0x281`. Su hoja `0x8C097D08` guarda un valor normal en `object+0xF2`
o, con `0xFFFF`, activa el bit 2 de `object+0x438`. La comparación cubre 2.048
casos del handler (256 gates × cuatro masks × dos values) y todos los 65.536
valores de la hoja, incluyendo retorno, accesos ordenados y RAM final. A01B no
pertenece a la ruta piloto de Ash; A029 aún no está completamente cerrado.

A01C consume tres words: escribe los dos primeros en `object+0x442/+0x444`,
multiplica el tercero como entero unsigned por el float de `object+0x94`, aplica
el `FTRC` SH-4 (truncado, saturación y NaN→`0x80000000`) y guarda su mitad baja
en `object+0x446`; luego activa bit 1 de `object+0x46C`. Se compararon 65.586
casos: todos los valores u16 del multiplicador y factores que cubren signo,
fracciones, cero, overflow, infinito y NaN. Se comparan retorno, accesos
ordenados, RAM y los registros FPU preservados; `FR2`, `FR3` y `FPUL` se tratan
como scratch porque el ASM los modifica. A01C tampoco pertenece a la ruta piloto.

A024 (255 apariciones en 40 archivos) y A02C (289 en 41) comparten la hoja
`0x8C097D08` de A01B. A024 llama cuando el threshold u16 del operando es menor
o igual que `u16(object+0x400)`. A02C desplaza el threshold u16 16 bits y lo
compara como signed contra `s32(object+0x1C)`. Cada una pasó los 65.536 valores
de umbral; A02C añade 30 casos de borde en límites signed y wrap. Retorno,
accesos intercalados y memoria final coinciden. Ninguna pertenece a la ruta
piloto de Ash.

A06A (240 apariciones en 40 archivos) lee el operando antes del estado del
objeto, calcula el lado desde `object+0xDC` y consulta un word de gate en la
tabla `0x8C27CBB6` con stride `0x1F8`. Si el bit bajo está activo, delega el
commit en `0x8C097D08`. Pasó 262.144 casos: todos los valores u16 de gate para
cada uno de los cuatro lados; se comparan retorno, accesos y RAM.
A06B (520 apariciones en 40 archivos) es el escritor complementario de ese
gate: calcula el mismo lado, lee el word, activa bit 1 y lo escribe de vuelta.
Pasó 262.144 casos (todos los words u16 en los cuatro lados), comparando
retorno, acceso ordenado y RAM final.

A080 (650 apariciones concentradas en un archivo) une el resolver Sec4 y la
hoja de A01B: lee dos operands, resuelve el contexto, comprueba bit `0x20` en
`context+0x498`, compara su selector `+0xEC` con el segundo operand y, si
coincide, aplica el primero. Pasó 131.078 casos entre las dos ramas del
resolver, todos los words u16 para el gate y selectores coincidentes/no
coincidentes, con retorno, accesos y RAM final comparados.

La ruta piloto de Ash, acción 89, usa A001, A010, A015, A01A, A028, A029 y A05C.
A029 está recuperado parcialmente en C y conserva ocho callees en bridge SH-4;
la comparación integral de la ruta piloto los ejecuta explícitamente como SH-4
original y pasa retorno, RAM completa y accesos ordenados.
A029 concentra
10.484 apariciones en el corpus y su cierre transitivo observado desde el
intérprete Sec4 incluye 316 funciones; recuperarlo por completo no es una
edición local pequeña. Este inventario fija el orden por alcance real y evita
usar frecuencia como sustituto de equivalencia.

El cuerpo de A029 está ahora en C con bridge explícito para ocho callees aún
no levantados. La comparación pasa cinco rutas: los retornos de control `0x20`
y `0`, las ramas del gate del resolver con bit `0x08000000` claro/activo y el
camino de finalizadores. Este último requiere el estado válido del gestor de
cola (`object+0xDC = 0x100`, contador global `0x8C217FCC = 0`); con un objeto de
ceros, `0x8C08D898` entra al panic `0x8C0950EE`. El validador `0x8C08D738` y la
ruta válida de `0x8C08D898` ya están en C: pasaron 23 casos del validador y 51
casos de cola (17 tags × contadores 0, 1 y 127), incluyendo retorno guest
`0x8C217FD0`, accesos ordenados y estado final. La ruta de panic conserva su
bridge porque no retorna. A029 se marca `partial_c` porque sus ocho callees
restantes siguen ejecutándose como SH-4 original: no se cuenta
ese bridge como equivalencia C de sus dependencias.

Los ocho destinos explícitos del cuerpo A029 que siguen en SH-4 son
`0x8C082616`, `0x8C0844FC`, `0x8C0824B8`, `0x8C08258C`, `0x8C076808`,
`0x8C0B1804`, `0x8C078F80` y `0x8C079230`. Se invocan por
`UniSec4Calls.invoke`; el lift no instala callbacks vacíos ni devuelve cero
cuando falta un destino. El harness apunta ese contrato al SH-4 original.
Ambas formas de llamada A029 observadas en la captura de acción 89 pasaron
comparación aislada de retorno, estado y 296 accesos ordenados. Esto no cierra
la única lectura adicional del intérprete completo, registrada en la nota de
`0x8C096074`.

Como primer paso de ese cierre, el helper `0x8C084A34`, llamado desde A029, ya
tiene implementación C. Se comparó sobre los 65.536 valores posibles del word
de countdown, con los words de entrada y la RAM final, y pasó. Cuando el
countdown inicial es cero, el original no define `r0`; el caller A029 lo
sobrescribe sin leerlo. El comparador omite solo esa comparación de retorno y
mantiene activas las comprobaciones de accesos y RAM.

También se recuperaron los tres helpers de límites llamados por A029:
`0x8C0966B2`, `0x8C096722` y `0x8C09660A`. Comparan los dos words signed del par
con límites guest; el último ajusta sus límites con márgenes unsigned. El
agregador `0x8C0965A4` combina las máscaras y actualiza los flags en
`object+0x438`. Las pruebas diferenciales cubren 150 combinaciones para los dos
primeros helpers y otras 450 para el tercero y el agregador, cruzando valores
signed de borde, umbrales y márgenes, además del orden de accesos y la RAM final.
Estos helpers se invocan en el lift parcial C de A029; su pase aislado no
equivale a cerrar A029 ni sus ocho callees puenteados.

El comparador verifica A010 sobre los 256 valores del byte `object+0x438`, A05C
sobre esos mismos valores con tres operandos distintos y A015 sobre cada valor
de ese byte cruzado con los 65.536 valores del word bajo en `object+0x498`.
Son 16.778.240 comparaciones diferenciales en conjunto, incluidos retorno,
accesos ordenados y RAM. El barrido A015 cubre exhaustivamente los 16 bits
bajos del word, con los 16 bits altos en cero. `SEC4_LEAF_PASS targets=4`
registra esta cobertura. A01A se comparó en 60 combinaciones de índice
`{0,1,2,3,8}`, valor `{0x1234,0xFFFF}`, gate del registro y límite `{0,4,255}`;
la prueba incluye retorno, orden de accesos y estado final.

El inventario cubre asignación de slots, presencia en los censos del corpus y
estado de implementación C. No demuestra ejecución runtime de los 157 destinos
ni que los 87 sin aparición estén muertos.

## Dominio de `uni_interp_resolve_slot`

La condición del brazo `0x8C0D0C60` es
`(object[0xDC] & 0x01E00000) != 0`. El levantamiento estático del productor
documenta que `+0xDC` se construye con bases `0x0100` o `0x0200`, más índice y
grupo; esos componentes no alcanzan los bits 21–24. La captura de dos actores
vivos aporta 1.927 muestras con solo `0x100` y `0x205`. Por eso el comparador
mantiene ese dominio observado separado de los casos sintéticos que fuerzan la
otra rama.

Los dos callees del resolver ya tienen C y están integrados en
`uni_interp_resolve_slot`. `0x8C0A3806` busca el contexto por lado/slot y lee
`context+0x10`; 32 casos verifican punteros válidos y nulos para las 16
combinaciones lado/slot (`A0A3806_CONTEXT_PASS`). `0x8C0D0C60` indexa por lado y
selector byte; 16 comparaciones cubren cuatro lados y selectores de borde,
incluida una entrada nula (`A0D0C60_CONTEXT_PASS`). El caller pasa además dos
casos de rama alterna: uno con el resultado apuntando a RAM y otro con el
resultado fuera de SDRAM (`RESOLVER_SLOT_PASS`). Para este último, el SH-4 no
produce un load observable y devuelve cero; el helper C ahora comprueba el
rango SDRAM antes de leer, en vez de permitir que el alias genérico de HAL
convierta el puntero inválido en otra dirección de RAM. Así no se cuenta como
PASS un acceso espurio a bytes ajenos. El dominio real observado sigue siendo
solo la primera rama.

El detalle y las pruebas originales están en
[`sec4-a028-2026-10-04.md`](../research/animation/sec4-a028-2026-10-04.md).
