# F1 — fiabilidad del laboratorio (progreso al 2026-10-08)

Este informe describe el contrato medido de los comparadores UNI y la cobertura
que aún falta para cerrar F1. Las pruebas con datos consumen rutas locales
explícitas; CTest no descarga ROMs ni fixture.

## Evidencia ejecutada

Se configuró CMake con `DREAM_DEV_INTERPRETER=ON`, ROM `fmem1.dec`, fixture
`/tmp/kofxi-p03-capture/uni-probe`, snapshot RAM de esa misma captura y la
autoprueba de fallos activada. El comando ejecutado fue:

```sh
ctest --test-dir build/recomp -R '^kofxi\.uni_' --output-on-failure
```

Pasó 5/5 tests: resolvers sintéticos, replay con fixture,
rechazos del fixture, divergencias sembradas y matriz de animación capturada.
El test de animación comparó 3.584 casos; los resolvers repitieron 38.400
comparaciones, incluyendo verificaciones ABI y 75 dominios con retorno
indefinido que conservaron comparación de accesos y estado. La ejecución directa
reportó `ABI_STATE_PASS cases=38400`, `UNDEFINED_RETURN ... cases=75` y un solo
skip explícito de dominio: `uni_interp_forward_object`.

`kofxi.uni_resolvers.fixture_rejections` confirma que el cargador rechaza un
objeto ausente o duplicado, directivas desconocidas y secciones requeridas
faltantes. El exportador ya exige snapshots y mappings de las cinco secciones
en el mismo frame, hashes de origen y secciones, mappings únicos, rangos guest
válidos y ausencia de solapamientos. Las pruebas manuales previas también
rechazaron hex incorrecto, tamaño de objeto inconsistente, overflow y rangos
fuera de límites. El cargador C++ ahora falla cerrado si se le proporciona un
directorio incompleto; no lo degrada a una prueba sin fixture.

`KOFXI_VERIFY_FAULT=return`, `access` y `state` hacen fallar el comparador en
retorno, secuencia de accesos y memoria final respectivamente. La prueba
automatizada exige los tres fallos. El comparador de resolvers ahora conserva
lecturas y escrituras externas en una sola secuencia, incluyendo su orden
intercalado, ancho, dirección y valor. Para cada caso, el journal guarda el
estado escrito por SH-4 y revierte esas escrituras antes de iniciar C; C ve la
misma RAM de entrada. Se comparan todos los bytes escritos por SH-4 fuera de
la pila privada y la ventana completa del actor. Las escrituras C nativas se
notifican antes del store para guardar y restaurar sus bytes previos.

## Contratos, ABI y límites del comparador

El verificador de resolvers inicializa `r0-r3`, `r8-r14`, el banco alterno,
GBR, MACH/MACL y los registros FPU con canarios; establece explícitamente
`r4-r6`, `PR`, `SP` y `next_event`. Compara `r0`, accesos externos, bytes
escritos fuera de la pila privada, el actor capturado y salidas ABI preservadas:
`SP`, `PR`, `GBR`, `r8-r14`, banco alterno, `FPSCR`, `FR0-FR15`, `XF0-XF15` y
`FPUL`. El mapa ASM obtenido en Ghidra headless para los 35 targets del
comparador y cinco callbacks no muestra usos de `r9-r14`; `0x8C07FF10` guarda
y restaura `r8`. Los targets dejan `SP/PR` balanceados.

La excepción FPU está sustentada por ASM: `0x8C0A422E` escribe `FPUL` y `FR3`
para convertir una distancia entera; `0x8C07FF10` llama a ese helper. En esa
ruta, solo `FR3/FPUL` se clasifican como clobbers volátiles y se excluyen de
igualdad. El resto de FPU se comprueba preservado. `MACH/MACL` y el bit `T` son
scratch/estado volátil y no parte del contrato de retorno C. La misma matriz
de canarios valida 3.584 entradas del decoder y sus callbacks.

Canarios también expusieron 75 combinaciones donde `0x8C0B1370` recibe destino
o fuente nulos: ASM retorna conservando el `r0` de entrada, mientras la rutina
C da `0`. El inventario de llamadas registra dos llamadores: `0x8C0B13FC` y
`0x8C0B16D4`. Sus cuerpos ASM siguen usando otros valores después de la llamada
y descartan `r0`. Por eso el verificador emite `UNDEFINED_RETURN` para ese
campo y sigue comparando accesos y RAM. El resto de los valores de retorno se
compara exactamente.

El verificador de animación compara `r0`, lecturas y escrituras en una
secuencia intercalada por tipo/dirección/ancho/valor y la RAM externa al
intervalo de pila privada. Antes de cada llamada pone canarios en registros
scratch, banco alterno y FPU; valida los preservados `SP/PR/GBR`, `r8-r14`,
banco alterno y estado FPU en 3.584 casos. El snapshot completo se restaura
entre la ejecución original y la C, y no se comparan los bytes de la pila ABI
privada.

El journal de `DcMemory` marca cualquier lectura o escritura MMIO. Si una
comparación lo toca, registra función y argumentos en `SKIP` y no repite el
acceso. La serie actual no produjo esos skips. El diagnóstico de
`0x8C079A54` informa PC de reanudación, registros, estado de evento y estados
repetidos. De su helper `0x8C079E08`, Ghidra muestra que el objetivo del
recorrido es `actor+0x10-8`; el diagnóstico lo vigila en `r3`. En la ejecución
de 200.000 instrucciones, el valor apareció en cuatro ventanas muestreadas,
pero no estaba en `r3` al reanudar en `0x8C079E5A`. El estado se repitió dos
veces y `cycles < next_event` en todas las muestras (`next_event=UINT64_MAX`),
sin evidencia de espera de IRQ. El bloqueo sigue siendo la lista/heap externa
ausente, ahora con valor y punto de búsqueda explícitos.

La instantánea completa de RAM de esa misma captura permite acotar mejor el
problema. El literal de `0x8C079E08` apunta a la cabeza `0x8C213C50`; siguiendo
el enlace `node+0` se recorren 153 nodos válidos de la lista del guest. En el
actor `0x8C19711C`, sin embargo, `+0x10 = 0x036602A0`, por lo que el callee
busca `0x03660298`, que no es ningún nodo de esa lista; además `+4 =
0x4129999A`, valor incompatible con el índice pequeño que `0x8C079A54` usa
para indexar sus dos tablas `0x8C18F444/448`. La captura sí contiene nodos y
tablas reales, así que el anterior «heap ausente» era demasiado amplio: la
evidencia apunta ahora a que el actor usado como argumento no es el tipo de
nodo que espera esta rutina, o a que falta reconstruir una conversión previa.
No se cambia el skip hasta observar el argumento real del callsite.

## Límites que pasan a F2

- Resolver el skip de `0x8C079A54` requiere heap y referencias globales reales;
  su reconstrucción pertenece al contrato Sec4 de F2.
