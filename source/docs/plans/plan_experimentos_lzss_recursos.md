# Plan de experimentos: LZSS y recursos del filesystem

## Objetivo

Reconstruir el recorrido completo de un recurso comprimido del G1ROM:

```text
índice G1ROM
  -> tabla de recursos
  -> lector de sectores
  -> parser/descompresor
  -> buffer final
```

El objetivo inicial no es descomprimir todo el filesystem, sino localizar con
evidencia la rutina que consume el buffer leído y determinar qué formatos usan
realmente los archivos con extensión `.lz`.

## Estado actual

- El índice del manifest corresponde directamente al índice de entrada del
  G1ROM.
- `0547_dmoLogo.lz` y `0548_dmoLogo_o.lz` son payloads idénticos; pueden ser
  aliases o registros duplicados.
- `0570_dmoRating.lz` y `0573_dmoWarning.lz` son recursos DMO pequeños, con
  tamaño declarado `0x2B0`.
- `0873_rating.lz` y `0929_warning.lz` pertenecen a otra familia: contienen
  la firma interna `maz` y declaran `0xA0040`.
- En Ghidra, `FUN_8c0d7b76` selecciona una entrada de una tabla de 93 tipos y
  prepara tamaño, buffer y lector.
- `FUN_8c0e9498` crea una tarea `BEHINDREAD_TASK`.
- `FUN_8c0e9080` lee sectores de 2048 bytes; parece ser lector físico, no el
  descompresor.
- El catálogo de nombres comienza alrededor de `0x8C1123AC` y continúa por
  la zona `0x8C1128D0`.

La inspección de RAM del savestate 1 añadió una confirmación independiente:
el catálogo runtime contiene nombres y pares `offset G1ROM + tamaño` para las
familias que interesan. Por ejemplo, en la tabla cercana a `0x8C1705A0`
(offset `0x1705A0` dentro de la captura RAM):

```text
next_stage.lz  -> offset 0x0A91E000, tamaño 0x0000E881
od_000.lz      -> offset 0x0A92F800, tamaño 0x0004C843
od_c_00.lz     -> offset 0x0A97C800, tamaño 0x000028A8
rating.lz      -> offset 0x0CB4D000, tamaño 0x00012E2E
ra_000.lz      -> offset 0x0CECB600, tamaño 0x0001ECC4
```

La tabla coincide con los offsets del manifest, por lo que el catálogo no es
solo una lista de nombres: también expone la ubicación física y el tamaño que
el loader debe solicitar. La misma captura RAM ya contiene 61 pares `GBIX` /
`PVRT`, mientras que la captura VRAM no los contiene como texto; esto es
compatible con recursos gráficos ya materializados en RAM, pero no prueba por
sí solo que provengan de `.lz`.

La inspección directa de los primeros 32 bytes separó aún mejor las familias:

```text
od_000.lz       -> u32 0x00002020 + GBIX + PVRT
od_c_00.lz      -> u32 0x00008020 + GBIX + PVRT
ps_000.lz       -> u32 0x00002020 + GBIX + PVRT
ps_001_1p.lz    -> u32 0x00002020 + GBIX + PVRT
co_000.lz       -> u32 0x00080020 + GBIX + PVRT
cs_000.lz       -> u32 0x00080020 + GBIX + PVRT
rating.lz       -> u32 0x000A0040 + `maz`
warning.lz      -> u32 0x000A0040 + `maz`
```

Esto descarta, para esos representantes, la hipótesis de “LZSS aplicado al
archivo completo”: los primeros bytes físicos ya son una cabecera de recurso
gráfico reconocible. La investigación debe buscar ahora si existe compresión
por bloques dentro del wrapper `GBIX/PVRT`, mientras que `MAZ` debe analizarse
como formato independiente. La extensión `.lz` es, por tanto, un nombre de
familia/loader y no una garantía del algoritmo físico.

## Experimento 1: clasificar las familias de recursos

Construir una tabla para todos los `.lz` con estos campos:

```text
índice G1ROM
nombre
tamaño físico
u32 inicial
firma interna
nombre interno
hash
familia candidata
```

Conservar como controles:

```text
0547_dmoLogo.lz
0548_dmoLogo_o.lz
0570_dmoRating.lz
0573_dmoWarning.lz
0873_rating.lz
0929_warning.lz
```

### Criterio de éxito

Detectar grupos estables por cabecera, estructura y tamaño declarado, y
separar al menos las familias DMO, MAZ, GBIX/PVRT y cualquier otra variante.

## Experimento 2: reconstruir índice lógico -> recurso

En Ghidra seguir las tablas y referencias usadas por:

- `FUN_8c0d7b76`;
- `0x8C0D7C54`;
- `0x8C0D7CD4`;
- `0x8C1123AC`;
- `0x8C1128D0`.

Para cada entrada conocida intentar obtener:

```text
índice lógico -> tipo -> tamaño esperado -> lector -> nombre/recurso
```

No asumir que el índice lógico coincide con el índice G1ROM hasta comprobarlo
con varios recursos de familias diferentes.

### Casos prioritarios

- `dmoRating.lz` frente a `rating.lz`;
- `dmoWarning.lz` frente a `warning.lz`;
- `go_000.lz`;
- `ra_000.lz`;
- `dmoLogo.lz` frente a `dmoLogo_o.lz`.

### Criterio de éxito

Encontrar una relación reproducible entre una entrada de tabla y al menos tres
recursos del filesystem, incluyendo un recurso `dmo*` y uno `maz`.

## Experimento 3: separar lectura física de descompresión

Tratar provisionalmente `0x8C0E9080` como lector de G1ROM:

- seguir el buffer que devuelve;
- localizar quién lee sus primeros bytes;
- buscar comparaciones con `maz`, `GBIX`, `PVRT` u otras cabeceras;
- localizar bucles que copian o transforman el buffer;
- registrar cuándo aparece el tamaño de salida.

Buscar operaciones típicas de LZSS:

- lectura de flags por grupos de 8 bits;
- desplazamientos y máscaras;
- copia desde una ventana anterior;
- cálculo de distancia y longitud;
- punteros de entrada y salida que avanzan de forma independiente.

### Criterio de éxito

Encontrar una rutina que reciba datos leídos del G1ROM y produzca un buffer o
tamaño de salida distinto del buffer de entrada.

## Experimento 4: empezar con recursos pequeños

Usar primero:

```text
0570_dmoRating.lz
0573_dmoWarning.lz
0547_dmoLogo.lz
```

Son mejores controles porque son pequeños y contienen nombres internos legibles.
Comparar después contra:

```text
0873_rating.lz
0929_warning.lz
```

Hipótesis de trabajo:

```text
DMO pequeño -> parser/loader propio
MAZ grande  -> contenedor gráfico con compresión interna o bloques
```

Esta hipótesis debe confirmarse en Ghidra, no darse por cierta solo por la
extensión `.lz`.

## Experimento 5: validar el decoder LZSS offline

Probar el decoder provisional contra varias familias y registrar:

- tamaño declarado;
- bytes consumidos;
- tamaño de salida;
- firmas resultantes;
- nombres internos recuperados;
- coincidencias con `PVRT`, `GBIX`, `MAZ` u otras cabeceras.

Variantes a probar de forma controlada:

- flags LSB y MSB;
- literal/back-reference invertidos;
- ventana inicial `0xFEE`, `0` y `0xFFF`;
- cabecera de 4, 8, 16 y 32 bytes;
- campos de longitud little-endian y big-endian.

### Criterio de éxito

Una variante solo se considera válida si produce salidas estructuradas y
consistentes en más de un archivo, no si simplemente termina sin error.

## Experimento 6: documentar la rutina candidata

Cuando aparezca el consumidor o descompresor:

- identificar callers y callees;
- registrar parámetros de entrada y salida;
- localizar el tamaño descomprimido;
- comparar las rutas `dmoRating` y `rating`;
- distinguir lectura, parseo, descompresión y carga gráfica;
- anotar las direcciones en este documento y en el tracker de decompilación.

No modificar el programa de Ghidra hasta tener una hipótesis estable; primero
usar análisis y referencias de solo lectura.

## Evidencia runtime y estática acumulada

La primera ronda de runtime no alcanzó todavía una carga confirmada de un
`.lz`, pero sí acotó el problema:

- Un breakpoint en `0x8C024208`, usado como dispatcher de recursos comprimidos,
  no disparó durante 90 s de boot/attract.
- El mismo breakpoint no disparó durante un intento automatizado de Order
  Select de 45 s. Esto no demuestra que el dispatcher sea muerto: el estado
  guardado pudo no haber llegado a la transición esperada.
- La captura DMA del boot registró 1.271 lecturas y cero correspondencias con
  `.lz`; fueron principalmente `.PAL` y `.UNI`, coherente con una escena de
  arranque.
- La captura de transición tampoco produjo `KOFXI_NEXT_STAGE` ni accesos
  correlacionables con `.lz`; el log quedó dominado por `ADX` y `UNI`. Antes de
  interpretar esto como “no se usa `next_stage.lz`”, hay que verificar
  visualmente/por memoria qué escena representa realmente el slot 1.

En Ghidra, la cadena `DEMO_BEHIND_VTRANS -> 0x8C0D86C0 ->
0x8C0D8CB8 -> 0x8C012038/0x8C0119C0/0x8C012FA2` parece resolver recursos y
preparar objetos gráficos. `0x8C02486E` interpreta/copia bloques gráficos,
pero no presenta el patrón de un descompresor LZSS. Las búsquedas de máscaras y
desplazamientos típicos tampoco encontraron aún una rutina LZSS inequívoca en
el programa abierto. Sí aparecieron parsers de cabeceras y unpackers de
bitplanes, que deben mantenerse separados del decoder.

Conclusión provisional: la ruta estática conocida termina en un lector y
gestor gráfico, mientras que el decoder puede estar en otro módulo, ser
invocado por una tarea aún no alcanzada, o trabajar sobre un formato distinto
del LZSS provisional. La próxima prueba debe confirmar el estado runtime antes
de añadir más hipótesis al decoder offline.

## Runtime: confirmar el estado antes de correlacionar `.lz`

Solo volver al emulador cuando la ruta estática esté acotada. El experimento
runtime deberá capturar:

- índice o nombre solicitado;
- dirección del buffer de entrada;
- tamaño leído;
- dirección del buffer de salida;
- tamaño producido;
- caller inmediato.

El intento anterior quedó limitado por la ausencia de `/dev/uinput`, por lo que
no conviene depender del runtime como primer paso.

## Próximo paso recomendado

1. Generar la tabla de familias para todos los `.lz`, aprovechando el catálogo
   runtime que ya confirmó la relación nombre/offset/tamaño.
2. Comparar por lote los headers y wrappers de `od`, `ps`, `co` y `cs`, y
   separar sus posibles bloques internos de la ruta `MAZ`.
3. Seguir en Ghidra los punteros desde `FUN_8c0d7b76` hasta el buffer que
   recibe `FUN_8c0E9080`.
4. Resolver la creación de `DEMO_BEHIND_READ` y `DEMO_BEHIND_VTRANS` desde
   `FUN_8c0d8e4e`; el segundo es el candidato principal para la transformación
   posterior a la lectura física.
5. Inspeccionar los consumidores de ese buffer antes de volver a probar el
   decoder LZSS.
6. Contrastar la ruta estática con una captura mínima en Flycast/GDB, si se
   puede iniciar el emulador sin depender de `/dev/uinput`.
7. Registrar cada resultado aquí, incluyendo hipótesis descartadas.

## Fase ampliada: familias gráficas repetitivas

No procesar todos los `.lz` como si fueran una única variante LZSS. Agruparlos
por prefijo, cabecera y estructura interna.

### Prioridad A: Opening Demo (`od`)

```text
0616_od_000.lz
0617_od_c_00.lz ... 0657_od_c_ff.lz
```

Hipótesis: `od_000` es el recurso principal y los `od_c_*` son chunks de
imágenes o texturas de la Opening Demo. Los controles iniciales son:

```text
od_000.lz
od_c_00.lz
od_c_ff.lz
```

Los tres empiezan con estructuras `GBIX`/`PVRT`, por lo que hay que comprobar
si la compresión afecta al archivo completo, a cada textura o a bloques
internos.

### Prioridad A: Player Select (`ps`)

```text
0661_ps_000.lz
0662_ps_001_1p.lz ... 0667_ps_002_2p_2.lz
0668_ps_c_00.lz ... 0707_ps_c_27.lz (40 archivos, índices 00–27 hex)
```

Hipótesis: `ps_000` contiene el recurso principal de Player Select, los
archivos `ps_001_*`/`ps_002_*` son variantes por jugador y `ps_c_*` son chunks
de personajes o componentes visuales.

### Método común para `od` y `ps`

Sí conviene procesar estas familias en lote, pero en tres pasadas separadas:

1. extraer de la tabla runtime offset, tamaño y nombre;
2. comparar bytes iniciales, firmas y distribución de `GBIX`/`PVRT` entre
   miembros de la misma familia;
3. ejecutar las variantes del decoder provisional y conservar solo las salidas
   que mantengan una estructura válida en varios miembros.

Si los bytes físicos ya empiezan con `GBIX`/`PVRT`, la hipótesis prioritaria
debe ser “contenedor gráfico directo o wrapper”, no “LZSS completo”. Si el
archivo empieza con una cabecera pequeña y luego aparecen bloques que solo se
vuelven `GBIX`/`PVRT` tras transformar los datos, entonces sí pasa a la cola
de candidatos LZSS. Esta regla evita mezclar los unpackers gráficos con la
descompresión.

### Prioridad B: pantallas relacionadas

```text
0457_co_000.lz
0458_co_001.lz
0459_cs_000.lz
0928_WA1.lz
```

Usarlas como controles cruzados para determinar si comparten el mismo loader
gráfico que `od` y `ps`.

## Fase ampliada: experimento conjunto Ghidra + Flycast/GDB

### Hipótesis actual

La evidencia disponible separa el camino en tres capas:

```text
tabla de recursos -> BEHINDREAD_TASK -> buffer leído
                                      -> DEMO_BEHIND_VTRANS (?)
                                      -> parser/descompresor (?)
                                      -> recurso gráfico final
```

`FUN_8c0e9080` solo muestra lecturas físicas de sectores de `0x800` bytes y
temporización. La presencia de `GBIX`/`PVRT` en los archivos `od` y `ps` no
demuestra que esos mismos bytes aparezcan en la salida descomprimida: el
`PVRT` crudo puede ser consumido como parte del flujo de tokens. El decoder
offline queda, por tanto, como hipótesis de trabajo y no como formato
confirmado.

### Paso G1: resolver el task VTRANS en Ghidra

Inspeccionar `0x8C0D8084` y su literal pool cercano para determinar qué
función/descriptor recibe el nombre `DEMO_BEHIND_VTRANS` y cuál es su entrypoint
real. Seguir después sus callees hasta hallar:

- comparaciones de cabeceras o tipos;
- lecturas de tamaño declarado;
- bucles de flags y referencias hacia atrás;
- copias a un segundo buffer;
- llamadas al parser gráfico o al gestor de texturas.

No crear funciones ni modificar tipos hasta confirmar que la región es código
ejecutable y que el flujo no pertenece a un overlay o tabla de descriptores.

### Paso G2: controles estáticos por familia

Usar un representante por familia y comparar el mismo camino de carga:

```text
od_000, od_c_00, od_c_ff
ps_000, ps_001_1p, ps_c_00
co_000, cs_000, WA1
dmoRating, dmoWarning, rating, warning
```

La pregunta clave es si el loader recibe solo un tipo lógico y cambia la
entrada del G1ROM, o si `od`/`ps` activan un transform distinto.

### Paso G3: captura mínima en Flycast/GDB

Cuando la ruta esté acotada, poner breakpoints en:

1. lector de sectores (`FUN_8c0e9080`);
2. entrypoint real de `DEMO_BEHIND_VTRANS`;
3. primera rutina que escribe fuera del buffer leído.

En cada parada registrar PC, argumentos, buffer, tamaño y los primeros 32 bytes
de entrada/salida. Priorizar `od_c_00`, `ps_c_00`, `dmoRating` y `warning` por
ser recursos pequeños o repetitivos. Si no se puede iniciar el emulador por
la entrada virtual, usar una carga/escena que no requiera interacción y dejar
la captura como evidencia pendiente.

### Estado de la hipótesis LZSS

Los experimentos offline actuales producen salidas parcialmente plausibles
pero no reconstruyen de forma consistente el tamaño declarado ni una cabecera
PVR completa. No se deben ajustar más parámetros a ciegas: el siguiente
criterio de éxito es observar la rutina real o una salida runtime verificable.

## Registro de ejecución: VTRANS localizado

La función creadora `FUN_8c0d8e4e` usa este literal pool:

```text
DEMO_BEHIND_READ   -> 0x8C0D8084
DEMO_BEHIND_VTRANS -> 0x8C0D86C0
```

La rutina `0x8C0D86C0` recorre una tabla de entradas, calcula una dirección por
índice y consulta el estado de la transferencia. Cuando corresponde, llama a
`0x8C0D8CB8`. El camino observado es:

```text
0x8C0D86C0
  -> 0x8C0D8CB8
     -> 0x8C012038   calcula tamaño/stride según formato
     -> 0x8C0119C0   resuelve o crea un recurso cacheado
     -> 0x8C012FA2   resuelve estado del recurso
     -> 0x8C02486E   inspecciona/copia bloques de una cabecera gráfica
```

`0x8C02486E` trabaja con una cabecera de recurso, tamaños alineados y offsets
internos; tampoco muestra el patrón de ventana/flags de LZSS. Por ahora,
`DEMO_BEHIND_VTRANS` queda clasificado como coordinador de transferencia y
parseo gráfico, no como descompresor confirmado.

### Consecuencia para el siguiente experimento

El punto más informativo para Flycast/GDB es capturar la entrada a
`0x8C0D8CB8` y a `0x8C02486E`: ahí debería ser posible comparar el buffer
recibido para `od_c_00`, `ps_c_00`, `dmoRating` y `warning`. En paralelo, la
búsqueda estática debe seguir los callers de `FUN_8c02486E` y las rutinas que
llenan el buffer antes de `0x8C0D86C0`; la descompresión puede estar en el
lector genérico o en una capa anterior al task VTRANS.

### Seguimiento estático adicional: preparación de subrecursos

En Ghidra, lectura solamente, se siguió la familia de helpers alrededor de
`DEMO_BEHIND_VTRANS`:

- `0x8C0D89D4` llama a `0x8C0D8A08` con el recurso y un índice derivado de
  `param_1[2] >> 12`.
- `0x8C0D8A08` itera `resource[0x14] * resource[0x15]` subrecursos. Para cada
  elemento calcula `mode * width * height`, construye un registro temporal
  (`0x24` bytes) con `0x8C0129B4`, y añade una entrada de 12 bytes con
  `0x8C0129C0`. Ambos helpers solo copian argumentos a campos; no son el
  decoder ni el emisor DMA.
- `0x8C0D8BD4` asigna un buffer de trabajo de `count * 12` bytes, redondeado
  a 32, para esos subrecursos. Guarda el puntero, el count y el valor de
  `resource+4` en una tabla de slots.
- En la tabla de recursos gráficos, `0x8C012FA2` llama a
  `0x8C012D12`/`0x8C012E30` para reusar o crear el descriptor de 0x18 bytes;
  `0x8C012EBE` enlaza ese descriptor al handle. `0x8C012F32` consulta estado
  y puede invocar `0x8C02486E` sobre el buffer asociado. Por lo tanto, el
  registro del handle y la copia/parsing del bloque son pasos separados.
- El analizador `0x8C0249E0` pasa el buffer asociado (`resource+0x10`) y campos
  de cabecera a `0x8C03FC10`. Este wrapper valida primero con `0x8C011AF0` y,
  si el tipo bajo de cabecera es 3 u otro, elige helpers distintos
  (`0x8C04742E`/`0x8C040AA0`/`0x8C040960`) y puede despachar fase 3. La lectura
  estática todavía no identifica esos helpers como LZSS; el dato permite
  seguirlos directamente como próximos candidatos de carga/descompresión.
- La primera inspección de esos helpers sugiere procesamiento de metadatos de
  textura: `0x8C04742E` clasifica por valores de `+0x0C` (8/16/32/64) y un
  flag de `+0x18`; `0x8C011AF0` traduce formato/tamaños a un descriptor de
  configuración; `0x8C040960` selecciona una operación según flags y modo
  global. No se ve aún un bucle de decoder ni acceso a un archivo comprimido.
- El callback creado para `DEMO_BEHIND_READ` llama a `0x8C0E921A`, que delega
  en `0x8C0E9238`. Este estado de lectura avanza sobre el archivo en unidades
  de sector: pide hasta `0xC` sectores por paso, escribe en
  `buffer + sector_index * 0x800`, y actualiza el contador de bytes leídos. La
  llamada baja a `0x8C02071A`, que escala la cuenta por `0x800` para lanzar la
  operación de I/O. Es evidencia de lectura cruda por sectores, no de
  descompresión.
- `0x8C0E9498` crea además la tarea genérica `BEHINDREAD_TASK`; su helper
  `0x8C0E9048` entra en `0x8C0E9080`. Esta busca el nombre en el catálogo de
  recursos mediante `0x8C020168`, obtiene el tamaño del registro con
  `0x8C0204FE`, reserva un buffer redondeado a sectores de `0x800` bytes y
  prepara la lectura. Esto conecta nombre → registro de archivo → tamaño →
  buffer → lectura por sectores. Aún falta seguir qué función procesa el
  contenido después de leerlo.

Esto concreta las dos incógnitas que faltan para poder reproducir la carga:
seguir quién consume la tabla de 12 bytes creada en `0x8C0D8A08`, y seguir
hacia atrás quién llena el buffer que recibe `0x8C02486E`. El primer camino
define el descriptor de subrecurso; el segundo debe revelar lectura y posible
descompresión. No se obtuvo evidencia nueva de runtime, así que no se afirma
que VTRANS ni el flujo de textura activen actualmente un decoder LZSS.

### Prioridad C: stages

```text
0906_ST_00_GP.lz ... 0922_ST_08_GP.lz
0923_ST_EFF_GP.lz
```

Analizarlos junto a sus archivos `ST_*_DT.pk`. Su cabecera no siempre coincide
con `GBIX/PVRT`, por lo que deben tratarse como una familia posiblemente
distinta.

## Procedimiento de la juguera

Para cada familia:

1. Enumerar archivos, tamaños, offsets del manifest y hashes.
2. Detectar firmas en el archivo completo y en offsets alineados.
3. Registrar cabeceras `GBIX`, `PVRT`, `MAZ` y tamaños internos.
4. Comparar el recurso principal contra sus chunks.
5. Ejecutar el decoder provisional solo desde offsets candidatos, nunca asumir
   que el offset cero es el comienzo del LZSS.
6. Buscar los nombres de la familia en el binario y seguir sus referencias en
   Ghidra.
7. Si se localiza una carga real, capturarla con Flycast GDB: índice, buffer de
   entrada, tamaño leído, buffer de salida, tamaño producido y caller.

### Criterios de éxito por familia

- identificar el contenedor y su cabecera;
- localizar si existe compresión adicional;
- producir una salida con firmas válidas o una textura interpretable;
- vincular al menos un archivo de la familia con su rutina de carga;
- documentar claramente si la familia no usa LZSS.

## Bitácora de ejecución

### 2026-09-22: clasificación inicial

- `od_000.lz`, `od_c_00.lz` y `od_c_ff.lz` contienen `GBIX` seguido de
  `PVRT`.
- `ps_000.lz`, `ps_001_1p.lz` y `ps_c_00.lz` contienen el mismo tipo de
  cabecera `GBIX/PVRT`.
- `co_000.lz` y `cs_000.lz` también usan `GBIX/PVRT`.
- El ejecutable contiene catálogos literales para `ps_000.lz`, `ps_c_00.lz`,
  `od_000.lz` y toda la secuencia `od_c_00.lz` ... `od_c_FF.lz`.
- `ST_00_GP.lz` tiene una cabecera distinta y debe mantenerse separado.

Conclusión provisional: `od` y `ps` son familias excelentes para la primera
experimentación masiva, pero no deben mezclarse con los recursos `DMO` o `MAZ`
hasta confirmar que comparten el mismo descompresor.

### 2026-09-22: primer experimento de descompresión `od`/`ps`

La herramienta actual identifica correctamente estas familias como
`LZSS -> PVR`, pero `decompress_lzss()` todavía comienza a leer flags después
del `u32` inicial. En los recursos `od` y `ps` eso produce una salida parcial:

- `0616_od_000.lz`: declara `0x200020`, emite 667567 bytes;
- `0617_od_c_00.lz`: declara `0x8020`, emite 25481 bytes;
- `0661_ps_000.lz`: declara `0x200020`, emite 1519669 bytes;
- `0668_ps_c_00.lz`: declara `0x10020`, emite exactamente 65568 bytes.

La entrada contiene un wrapper visible antes del stream candidato:

```text
u32 de tamaño
GBIX/PVRT
padding o cabecera PVR
stream LZSS candidato desde 0x20
```

Al probar el stream desde `0x20`, conservando la cabecera previa, la salida
vuelve a contener `GBIX` en el offset esperado y `PVRT` en el offset `0x0E` de
la cabecera reconstruida. Esto no prueba todavía que el decoder sea exacto,
pero sí confirma que `0x20` es un candidato mucho más fuerte que `0x04` para
las familias gráficas.

Resultado operativo: la siguiente versión de la juguera debe probar offsets
de stream por familia y reportar si la salida conserva una cabecera PVR válida,
en vez de aplicar siempre el mismo offset.

Corrección importante: la presencia de `GBIX`/`PVRT` en los bytes crudos no
demuestra que ambos sean cabeceras sin comprimir. En `0617_od_c_00.lz` y
`0668_ps_c_00.lz`, el decoder actual reconstruye `GBIX` al inicio, pero no
reconstruye `PVRT`; los bytes `PVRT` observados en la entrada pueden estar
siendo consumidos como parte de tokens LZSS. Por tanto, la clasificación
`PVR-wrapper` sigue siendo una observación del wrapper crudo, no una prueba del
formato descomprimido.

El script experimental `scripts/probe_lz_variants.py` probó offsets `0x04` y
`0x20`, ambas polaridades de flags, dos empaquetados de offset, tres biases de
longitud y varias posiciones iniciales. Ninguna variante produjo de forma
consistente una salida PVR completa con `PVRT`. Esto descarta seguir ajustando
parámetros a ciegas como estrategia principal.

Nueva prioridad: localizar en Ghidra la rutina que interpreta el buffer después
de `FUN_8c0e9080` y observar con Flycast GDB la entrada/salida real. La rutina
auténtica debe explicar por qué el juego puede consumir estos recursos aunque
el decoder provisional no reconstruya todavía un PVR estándar.

### 2026-09-22: tareas de lectura y transformación

La inicialización del subsistema de demos en `FUN_8c0d8e4e` crea dos tareas
separadas:

```text
DEMO_BEHIND_READ
DEMO_BEHIND_VTRANS
```

La tarea de lectura identificada en `0x8C0E93B0` trabaja con:

- el buffer global alrededor de `0x8C131E58`;
- lectura en bloques de sectores de `0x800` bytes;
- `FUN_8c02071A` como lector de cart/G1ROM;
- temporizadores `0x8C021DFE`, `0x8C021E08` y `0x8C021E42`.

No hay operaciones LZSS visibles en esa tarea, por lo que queda clasificada
como transporte/lectura. El siguiente objetivo es localizar y analizar el
entrypoint real de `DEMO_BEHIND_VTRANS`, que debe consumir el buffer ya leído y
puede contener el parser, la transformación gráfica o el descompresor.

### 2026-09-22: confirmación del catálogo en Ghidra

El catálogo en memoria alrededor de `0x8C110880` contiene, en orden, los
recursos de Player Select y Opening Demo:

```text
ps_000.lz
ps_001_1p.lz ... ps_002_2p_2.lz
ps_c_00.lz ... ps_c_27.lz
PlayerSelect_Movie.Mdp
od_000.lz
od_c_00.lz ... od_c_27.lz
```

Esto confirma que los prefijos son nombres funcionales usados por el juego y
no solo nombres inventados al extraer el G1ROM. También aparecen variantes con
mayúsculas (`PS_C_06`, `PS_C_0E`) dentro del binario, así que el lookup puede
ser sensible al contenido exacto de la tabla, aunque el filesystem extraído
use nombres minúsculos.

Referencias encontradas:

- `ps_000.lz`: `0x8C1108DC`, tabla referenciada desde `0x8C1280DC`;
- `ps_c_00.lz`: `0x8C110948`;
- `od_000.lz`: `0x8C110B40`, tabla referenciada desde `0x8C1293FC`;
- `od_c_00.lz`: `0x8C110B4C`;
- `co_000.lz`: `0x8C11232C`;
- `cs_000.lz`: `0x8C112344`.

Siguiente acción Ghidra: identificar las estructuras que referencian las tablas
`0x8C1280DC`, `0x8C1293FC` y `0x8C130524`, y relacionar sus campos de índice,
tamaño y callback con `FUN_8c0d7b76`.

### 2026-09-22: el dispatcher de recursos no es el decoder LZSS

La lectura de Ghidra de `0x8C024208` resolvió una ambigüedad importante. Su
literal pool contiene:

```text
0x8C0242A4 -> 0x80000000   máscara de tipo/estado
0x8C0242A8 -> 0x8C046AA0   rama cuando el bit está activo
0x8C0242AC -> 0x8C0248E2   rama alternativa
```

`0x8C024208` solo despacha. `0x8C046AA0` selecciona reconstructores según
tipo/formato y sus callees (`0x8C046B10`, `0x8C046CEA`, `0x8C046DC0`,
`0x8C046EA0`) copian campos, reconstruyen cabeceras y llaman a
`FUN_8c040ec0`, que es una copia DMA/TA o `gfx_mem_copy`. No hay allí lectura
de flags, ventana de 4096 bytes ni back-references.

La rama `0x8C0248E2` también copia bloques mediante `FUN_8c0247E2` y
`FUN_8c040ec0`; por tanto, ambas ramas consumen un buffer que ya llega
transformado o preparado. Esto explica por qué el breakpoint en
`0x8C024208` no basta para encontrar el decoder: el decoder, si existe en el
ejecutable, está antes de este dispatcher o en otra capa/módulo.

La función `FUN_8c03f218` quedó confirmada como loader MPR_FILE/GD-DMA: recibe
destino, offset, tamaño y banco; no transforma bytes. La cadena estática actual
queda así:

```text
MPR_FILE/GD-DMA -> buffer de recurso
                 -> transformación/descompresión aún no localizada
                 -> 0x8C024208
                 -> parser/reconstructor PVR/MAZ -> copia gráfica
```

### 2026-09-22: slot 1 y familias cargadas

La captura de `leader_select_probe.py` guardó RAM/VRAM del slot 1. El catálogo
runtime confirmó nuevamente offsets físicos, pero las lecturas DMA observadas
fueron de `UNI` y `ADX`, no de `.lz`; por ello no se puede afirmar que ese
estado haya ejecutado la ruta de Player Select/Opening Demo. La RAM sí contiene
61 firmas `GBIX`/`PVRT`, probablemente recursos gráficos materializados de la
escena actual.

Esto deja dos hechos separados: el juego conoce y cataloga los `.lz`, y el
dispatcher gráfico está presente; aún falta capturar una transición que haga
solicitar uno de esos registros y detenerse antes de que el buffer sea
transformado.

### 2026-09-22: encontrado el decoder real `DECORD_TASK`

La búsqueda estática por funciones que leen bytes y desplazan bits encontró dos
front-ends: `FUN_8c0ec168` y `FUN_8c0ec244`. Ambos reservan un buffer de
`(tamaño + 0x20)` y crean una tarea cuyo nombre literal es `DECORD_TASK`.
Su literal pool contiene el entrypoint `0x8C0EC3DC`, que no estaba reconocido
como función al inicio; se creó en Ghidra como `decord_task_entry` y se guardó
el programa.

El cuerpo de `0x8C0EC3DC` es inequívocamente el descompresor:

```text
contexto de tarea
  +0x1c: puntero de entrada
  +0x18: puntero de salida
  +0x14: puntero de back-reference
  +0x10: longitud del match actual

flag byte: 0x80, 0x40, ..., 0x01
  bit 0: literal de un byte
  bit 1: token de back-reference de un byte

token:
  distancia = 16 - (token >> 4)
  longitud  = token & 0x0f; si es 0, longitud = 16
  copiar desde salida[-distancia], permitiendo solapamiento
```

La tabla apuntada desde `0x8C0EC4E4` está en `0x8C113758` y contiene
`10 01 02 03 ... 0f`, confirmando la conversión de longitud. La rutina usa
`0x8C113758` también desde otro bloque de dispatch equivalente, lo que hace
que no sea una coincidencia local del primer camino.

La prueba offline con esta especificación decodifica los 301 `.lz` de
`fs_extracted` hasta exactamente el tamaño declarado por su header:

```text
301/301 sin error de longitud
169 MAZ (`maz` al offset 0)
114 PVR (`GBIX` al offset 0 y `PVRT` al offset 16)
18 raw/other (incluye familias como DMO/ST que no empiezan con esos magics)
```

Ejemplos concretos:

```text
0617_od_c_00.lz  -> 0x8020  -> GBIX ... PVRT
0547_dmoLogo.lz  -> 0x0c28  -> tabla DMO de 3112 bytes
0873_rating.lz   -> 0xa0040 -> maz, 655424 bytes
0929_warning.lz  -> 0xa0040 -> maz, 655424 bytes
0597_HOW_ASH_000.lz -> 0x20020 -> GBIX ... PVRT
```

Esto reemplaza el decoder provisional de ventana de 4096 bytes. `src/lz_tool.py`
ya usa la rutina confirmada; la compresión quedó como herramienta experimental
de round-trip, no como afirmación de que reproduce exactamente las decisiones
de compresión originales.

#### Próximos experimentos

1. Volcar los 18 resultados `raw/other` y clasificarlos por prefijo (`dmo`,
   `st`, `wa`, etc.) para documentar sus headers internos.
2. Parsear PVR y MAZ después de la descompresión, separando el header común de
   los payloads gráficos.
3. Seguir desde `DECORD_TASK` hacia sus callbacks/estructuras para precisar
   quién rellena el campo de tamaño y cómo el resultado llega a
   `0x8C024208`.
4. Repetir la captura de Flycast GDB con breakpoints en el creador de tarea y
   en `0x8C0EC3DC`; la captura anterior no llegó a una escena que solicitara
   estos registros.

#### Detalle de los formatos previamente llamados `raw/other`

La clasificación reproducible está en `scripts/report_lz_decoded.py`. Los
18 casos se explican así:

- 8 recursos `dmo*`: tablas de recursos. El header contiene el número de
  entradas en los 16 bits bajos de `u32@0x04`, la tabla empieza en `0x18`,
  cada entrada ocupa `0x44` bytes y el nombre está en `entrada+0x04`.
  Ejemplos: `dmoLogo` enumera `dlogo_01_adx.lz`, `dlogo_02_sega.lz` y
  `staffr_092.lz`; `dmoRating` y `dmoWarning` apuntan a `rating.lz` y
  `warning.lz`.
- 9 recursos `ST_*_GP`: contenedores de imágenes tipo `PVPL` con seis o siete
  bloques `GBIX/PVRT` consecutivos. `ST_03_GP` y `ST_07_GP` tienen siete;
  los restantes tienen seis.
- 1 `ST_EFF_GP`: variante compacta sin la firma `PVPL` al inicio, pero con
  cuatro bloques `GBIX/PVRT`; por contenido pertenece a la misma familia de
  contenedores gráficos.

Por tanto, después de aplicar el decoder confirmado ya no queda una familia
desconocida entre los 301 archivos: 169 son `MAZ`, 114 son PVR individuales,
8 son tablas DMO, 9 son `PVPL`, 1 es `PVR-list` compacto. El reparto anterior
de 18 `raw/other` era sólo una limitación del clasificador inicial.

También quedó confirmada una conexión de uso en el ejecutable. El literal pool
de `FUN_8c0d7d9c` contiene `0x8C0EC244`, y `FUN_8c0d82f0` usa el mismo helper.
Ese helper reserva el buffer alineado, crea `DECORD_TASK` y entrega a la tarea:

```text
param_1[0]      tamaño descomprimido
param_1 + 1     stream LZSS de entrada
buffer alineado salida (tamaño + 0x20)
param_2         contexto/callback del consumidor
```

Ambos callers viven en la rama de gestión de demos/recursos que se inicializa
junto a `DEMO_BEHIND_READ` y `DEMO_BEHIND_VTRANS` desde `0x8C0D8E4E`. Ya no es
sólo una coincidencia entre bytes y una rutina aislada: el decoder está
conectado estáticamente a la ruta de carga de demos y recursos.

### 2026-09-22: estructura interna de `MAZ` y `PVPL`

El inspector sobre los 169 `MAZ` muestra una plantilla estable:

```text
0x00  "maz\x02"
0x0c  offset del payload: 0x40 o 0x60
0x10  dimensiones empaquetadas: alto<<16 | ancho
0x14  código de formato/pixel mode
0x30  nombre interno, terminado en NUL
payload  banco de texturas a partir de data_offset
```

La relación entre tamaño y dimensiones permite identificar el contenido sin
adivinarlo. Por ejemplo:

- `p_cut_*`: 64×64, formato `0x50a`, payload equivalente a 100 texturas de
  64×64 a un byte por texel;
- `win_c_*`: 128×128, formatos `0x201`–`0x405`, bancos de 4, 8, 12, 16,
  18, 24, 30, 32, 36 o 40 texturas según el archivo;
- `rating.lz` y `warning.lz`: 64×64, formato `0x80a`, 160 texturas;
- `font24.lz` y `font24s.lz`: 1024×1024, formato `0x100101`, payload de
  `0.5` bytes por texel, consistente con una textura 4bpp única tras el
  header/paleta extendido de `0x60` bytes.

Los `ST_*_GP` tienen otra plantilla: una tabla inicial de offsets/índices,
un bloque `PVPL` en `0x20` o `0x40`, y luego varios objetos PVR completos.
Cada objeto sigue siendo `GBIX` de 16 bytes seguido por `PVRT`; sus headers
permiten recuperar dimensiones y el ID GBIX. Los archivos normales contienen
seis bloques de 512×512; `ST_03_GP` y `ST_07_GP` contienen siete, incluyendo
algunos bloques de 256×256. `ST_EFF_GP` omite la firma `PVPL`, pero conserva
cuatro objetos `GBIX/PVRT` y por eso es una variante del mismo contenedor.

Esto confirma el uso de los sufijos: los `od`/`ps` individuales son texturas
PVR, los `MAZ` son bancos de frames o texturas indexadas, los `ST_GP` son
paquetes de varias imágenes y los `dmo*` son tablas que enumeran recursos
secundarios. El próximo paso útil es reconstruir los campos de la tabla DMO y
de la tabla inicial `PVPL` para mapear cada entrada al índice del catálogo
G1ROM y seguir un caso completo desde nombre hasta payload gráfico.

### 2026-09-22: confirmación dinámica con Flycast-GDB

`scripts/probe_decord_runtime.py` puso un breakpoint lógico en
`0x8C0EC3DC` durante un arranque limpio. El juego llegó al entrypoint sin
input externo y entregó esta tarea:

```text
task        = 0x8C18FC78
param2      = 0x8C193530
size        = 0x2B0 (688)
input       = 0x8CF806A4
output      = 0x8CF803C0
```

El header inmediatamente anterior al stream contenía otra vez `0x2B0`, y el
stream incluía el nombre `warning.lz`. El buffer de salida estaba en cero antes
de ejecutar la tarea; tras dejarla continuar, empezaba por:

```text
0d000000 01004000 18000000 5c000000 78000000 ...
```

que coincide con el header de la tabla descomprimida `dmoWarning.lz`, seguido
por el nombre `warning.lz` y sus registros. Esto confirma en vivo toda la
cadena para al menos una familia:

```text
dmoWarning.lz en G1ROM
  -> stream con header de tamaño
  -> DECORD_TASK / 0x8C0EC3DC
  -> tabla DMO de 688 bytes en RAM
  -> consumidor del subsistema DEMO_BEHIND
```

La captura quedó guardada en `/tmp/decord_runtime_20260922_211311.json` y el
procedimiento es repetible con el script anterior.

Una captura de secuencia (`scripts/probe_decord_sequence.py`) confirmó además
que el entrypoint se reutiliza durante la cadena de carga, no sólo una vez.
En ocho hits consecutivos aparecieron, entre otros:

```text
salida 688      -> tabla dmoWarning
salida 3112     -> tabla dmoLogo
salida 98368    -> MAZ; contiene el nombre interno dlogo_01_adx
salida 65600    -> MAZ; otro recurso secundario de 128x128
salida 46470    -> tabla con nombres secundarios como 0100.lz, 0101.lz...
```

Los otros tamaños de esa secuencia empiezan sin `maz`, `GBIX` o `PVPL` y no
deben clasificarse automáticamente como archivos `.lz` independientes: son
buffers secundarios que también pasan por el decoder genérico. La secuencia
demuestra, sin embargo, que una tabla DMO puede encadenar recursos internos y
que esos recursos vuelven a entrar por `DECORD_TASK` antes de llegar al
consumidor gráfico.

La captura completa quedó en `/tmp/decord_sequence_20260922_211722.json`.

Se repitió la secuencia con dumps completos de los primeros cinco buffers en
`/tmp/decord_seq_dump_20260922/`. El quinto buffer (`46470` bytes) es una
tabla de `0x44` bytes por entrada: declara `0x7a` (122) slots, comienza en
`0x18`, termina la zona de nombres en `0x2080` y contiene 86 nombres no vacíos
del tipo `0100.lz`, `0101.lz`, ..., `1205.lz`. No son archivos top-level de
`fs_extracted`; son claves de un catálogo secundario cargado durante la cadena
de demo/audio. Sus primeros IDs coinciden con la zona `0100` en adelante del
catálogo ADX del manifiesto, pero la correspondencia exacta de todos los IDs
debe comprobarse contra los campos de cada registro.

La lectura de sus primeros registros permite precisar la semántica: el header
declara `count = u32@0x04 & 0xffff`, la tabla comienza en `0x18`, cada entrada
ocupa `0x44` bytes y el primer `u32` de cada entrada es un offset lógico que
avanza `0x1000` por recurso (`0x1000`, `0x2000`, `0x3000`, ...). El nombre
ASCII empieza en `entrada+0x04`; el resto del registro está reservado o en
cero en los casos observados. Es, por tanto, un directorio de un filesystem
secundario, no una lista decorativa de strings.

En la tabla runtime de 122 slots, 86 entradas tienen nombre; el resto son
slots vacíos. Esto explica por qué los nombres `0100.lz`, `0101.lz`, etc. no
aparecen como archivos top-level: son nombres de la capa interna y sus offsets
se resuelven contra el contenedor/archivo que cargó esa tabla.

Los dumps también confirman que algunos hits posteriores son payloads crudos
sin magic: el decoder genérico puede producir buffers de píxeles/audio sin
envoltorio. Por eso la firma del resultado debe determinarse sólo después de
la tarea; no todo hit de `DECORD_TASK` representa un `.lz` top-level autónomo.

### 2026-09-22: `DMX` como contenedor físico de streams LZSS

La relación de offsets quedó demostrada con `0546_dmoLogo.dmx`. Su header es
una tabla de registros de 12 bytes desde `0x04`:

```text
u32@0x00          cantidad de recursos
registro:
  u32             id
  u32             offset físico dentro del DMX
  u32             tamaño comprimido
```

Los tres registros de `dmoLogo.dmx` apuntan a `0x800`, `0x6800` y `0xb800`.
Cada slice comienza con su propio header LZSS y se descomprime exactamente:

```text
id  offset  comprimido  salida   resultado
0   0x800   0x5bcf      98368    MAZ dlogo_01_adx
1   0x6800  0x4fed      81984    MAZ dlogo_02_sega
2   0xb800  0x6400      98368    MAZ staffr_092
```

La tabla `dmoLogo.lz` enumera esos mismos tres nombres en el mismo orden; el
`.dmx` es el paquete físico y el `.lz` es el directorio/índice lógico que los
describe. El mismo parser valida los otros dos DMX presentes:

- `dmoCoinIn.dmx`: 3/3 streams exactos, todos `MAZ`;
- `dmoMiddle_03.dmx`: 5/5 streams exactos, todos `MAZ`.

En total, los 11 streams embebidos comprobados producen salidas exactas. Esto
explica definitivamente la cadena DMO: el juego carga el índice, resuelve el
registro del DMX, extrae el slice comprimido y lo entrega a `DECORD_TASK`; el
resultado es un banco `MAZ` listo para el consumidor gráfico.

El parser reproducible está en `scripts/report_dmx.py`.

### 2026-09-22: corrección de paletas en la extracción visual

La revisión de los PNG mostró que el problema no era siempre un stream
incompleto:

- `PVPL/PVP` con `pixel_fmt=0` contiene entradas ARGB1555 de 16 bits; un
  archivo de 528 bytes tiene 256 colores. El renderer estaba leyéndolo como
  128 colores RGBA de 4 bytes.
- Los `ST_*_GP` llevan la paleta dentro del `PVPL` del propio recurso.
- `HOW` usa los PVP vecinos (`0598` para `0597/0599/0600`, `0604` para
  `0603/0605/0606` y `0608` para `0607`).
- `ps_c_*` son PVR 8bpp válidos. No usan PVP individual: los 40 bancos de
  `0580_FACE.PAL` (256 entradas ARGB1555 cada uno) corresponden uno a uno con
  `ps_c_00`–`ps_c_27`. El extractor ya los aplica y produce retratos correctos.

También se añadió soporte 4bpp para `0582_Fix.pvr` y el extractor visual
`scripts/extract_browseable.py` regeneró los PNG corregidos.

### 2026-09-22: plan operativo para `DMX`, Player Select y Win

#### Estado confirmado antes de instrumentar

El inventario de `fs_extracted` separa tres casos que no conviene mezclar:

| Familia | Cantidad | Forma observada | Pregunta pendiente |
|---|---:|---|---|
| `DMX` | 3 contenedores | tabla de slices LZSS que producen MAZ | qué rutina selecciona cada contenedor y en qué transición |
| `ps` | 45 LZSS | PVR 16-bit, PVR 8bpp twiddled y `FACE.PAL` | validación runtime de la selección, ya no el formato |
| `win` | 130 LZSS | `0930_win_000` es PVR; `win_b_*` y `win_c_{l,M,s}_*` son MAZ | qué bancos se usan para cada resultado y cómo se elige la animación |

Por tanto, las texturas de victoria no están ausentes del filesystem. El
extractor las coloca principalmente en `artifacts/kofxi_browse/maz/`, porque
son bancos MAZ animados y no una sola imagen PVR. Que una hoja de MAZ se vea
incompleta o extraña sigue siendo un problema de interpretación de MAZ,
swizzle o composición, no evidencia de que falten los bytes.

#### Fase A — cerrar el mapa estático con Ghidra y el binario

1. Verificar el proyecto Ghidra sin modificarlo. El snapshot local debe
   conservarse; actualmente el `.gpr` aparece vacío y hay un lock activo, así
   que no se debe borrar ni recrear automáticamente. Si no se puede abrir,
   usar temporalmente el ejecutable y el disassembly exportado para localizar
   referencias, dejando el bloqueo documentado.
2. Buscar las cadenas y referencias de `ps_`, `win_`, `dmo*.dmx`, `PVPL` y
   `MAZ` en el catálogo de recursos. Para cada hit registrar: dirección de la
   cadena, tabla que la contiene, índice lógico, y función que convierte ese
   índice en offset físico.
3. Seguir desde el cargador común hasta los consumidores:
   `DEMO_BEHIND_READ/VTRANS`, `DECORD_TASK`, el parser posterior de MAZ y la
   rutina que emite la textura/paleta a la memoria de vídeo. La meta no es
   sólo encontrar quién descomprime, sino distinguir `PVR`, `MAZ` y payload
   crudo después de la descompresión.
4. Para `DMX`, comprobar si el registro `id` se pasa directamente al lector o
   si se transforma mediante el índice del `.lz` asociado. Los nombres
   internos (`coinin11`, `dlogo_01_adx`, `md_mid_01_01`, etc.) serán las
   etiquetas para correlacionar estática y runtime.

#### Fase B — experimento runtime mínimo con Flycast/GDB

Crear una traza por escenario, sin modificar memoria del juego:

1. Arranque limpio y captura de `DECORD_TASK`, tamaño de entrada/salida,
   primeros bytes del buffer decodificado y contador de llamadas.
2. Repetir en tres puntos: boot/DMO, entrada a Player Select y después de una
   victoria. Guardar cada corrida en un directorio separado para no confundir
   recursos precargados con recursos usados en escena.
3. En cada llamada correlacionar, cuando sea posible, el offset físico del
   filesystem, el nombre del índice, el formato posterior y la dirección de
   destino. Un hit sin magic debe conservarse: puede ser el payload interno
   de un MAZ o una textura que recibe su header por separado.
4. Para los `.dmx`, poner especial atención a lecturas en `0x800` y a los
   offsets de sus registros. El criterio de éxito es observar al menos un
   slice DMX llegar a `DECORD_TASK` y después identificar su consumidor MAZ.

#### Fase C — resolver Player Select

1. Comparar `ps_000` (1024², PVR 16-bit), los seis PVR pequeños de
   `ps_001/002`, los 40 `ps_c_*` (256², 8bpp) y `0580_FACE.PAL`. La
   correspondencia estática ya está confirmada: el sufijo hexadecimal de cada
   `ps_c_*` selecciona el banco de `FACE.PAL`.
2. En runtime se puede capturar la tabla/paleta justo antes de dibujar Player
   Select como validación adicional, pero ya no es necesario para decodificar
   ni editar los archivos.
3. Capturar también los parámetros de textura: ancho, alto, bpp, stride,
   swizzle/twiddling y modo de transparencia. Si los índices de `ps_c_*` se
   ven correctos pero los colores no, el arreglo debe ser sólo de paleta; si
   aparecen bloques desplazados, hay que corregir el layout de texels.
4. Validar el resultado contra una textura conocida en pantalla. Este criterio
   ya se cumple con `0668_ps_c_00`: PNG correcto, transparencia ARGB1555 y
   orientación Morton; la fuente de paleta es ROM (`0580_FACE.PAL`) y el juego
   puede cargarla a RAM/PVR durante la escena.

#### Fase D — resolver Win y la composición de MAZ

1. Usar `0930_win_000` como ancla visual PVR y registrar qué transición lo
   carga. Luego probar por separado `win_b_*`, `win_c_l_*`, `win_c_M_*` y
   `win_c_s_*`; las letras se tratarán como hipótesis de banco hasta que el
   runtime las confirme.
2. Para cada MAZ registrar nombre interno, número de frames, formato y
   dimensiones. Comparar la secuencia de frames con el orden de llamadas en
   la pantalla de victoria, incluyendo si `l/M/s` representan capas o tamaños
   distintos.
3. Instrumentar el compositor de MAZ para recuperar: frame elegido, posición,
   paleta, transparencia y destino de VRAM. Esto permitirá distinguir una
   hoja mal decodificada de una hoja correcta que necesita varias capas.
4. Si no aparece un `win_*` durante la victoria, buscar cargas previas en el
   arranque o en la selección de personaje. El resultado debe indicar
   explícitamente si el juego precarga todo el banco o sólo resuelve el índice
   al final del combate.

#### Orden recomendado y entregables

El orden de menor riesgo es: (1) mapa estático de nombres/índices, (2) traza
de DMO/DMX ya reproducible, (3) una entrada de Player Select, (4) una
victoria, y (5) decoder/render MAZ mejorado sólo después de conocer los
parámetros reales. Cada paso dejará un log, una tabla de correlación y, si
corresponde, una prueba automatizada. No se modificarán ROM ni RAM durante
la primera pasada; las pruebas de encoder vendrán después de tener una
textura de referencia que Flycast acepte.

#### Primer resultado del mapa estático

El catálogo literal del ejecutable da una forma más fuerte de identificar los
recursos que el prefijo del nombre de archivo:

- `ps_000.lz`, `ps_001_1p.lz`, `ps_001_2p.lz`, `ps_002_*` y la secuencia
  `ps_c_00.lz`–`ps_c_27.lz` aparecen contiguos desde el offset de archivo
  `0x1009DC`.
- `win_000.lz` aparece en `0x102054`; a continuación están los formatos
  parametrizados `win_b_%02d.Lz`, `win_c_s_%02X.lz`, `win_c_m_%02X.lz` y
  `win_c_l_%02X.lz`. Esto confirma que `b`, `s`, `m` y `l` son familias que
  el programa selecciona por índice, no nombres accidentales del dump.
- Los nombres `dmoOpening_00.dmx`, `dmoStaffRoll_02.dmx`,
  `dmoMiddle_03.dmx`, `dmoMiddleBoss_04.dmx`, `dmoBossBefore_05.dmx`,
  `dmoBossAfter_06.dmx`, `dmoCoinIn.dmx` y `dmoLogo.dmx` forman un catálogo
  desde `0x10293C`; los `.lz` lógicos asociados comienzan en `0x1029DC`.

La exportación PyGhidra no pudo abrir el snapshot en esta pasada: el proyecto
local tiene un `.gpr` de tamaño cero y el launcher intentó escribir
`java_home.save` en una configuración montada como sólo lectura. No se borró
el lock ni se recreó el proyecto. El análisis continúa de forma segura con el
disassembly y la instrumentación Flycast; para volver a PyGhidra habrá que
abrir/guardar el proyecto desde la GUI o apuntar el launcher a una copia de
configuración escribible.

#### Primera captura runtime reproducible

Se ejecutó `scripts/probe_decord_sequence.py` con Flycast/GDB y se guardaron
20 salidas en `/tmp/kofxi_decord_probe_20260922`. El análisis reproducible es:

```bash
make analyze-capture INPUT=/tmp/decord_sequence_20260922_222418.json
```

La secuencia observada incluyó:

- directorios DMO de 688, 3112 y 46470 bytes; el de 3112 bytes vuelve a
  enumerar los tres recursos de `dmoLogo`;
- un MAZ `dlogo_01_adx`, 64×64, formato `0x403`, salida de 98368 bytes;
- MAZ internos `0110`, `1201`, `1202` y `1203`, demostrando que el nombre
  top-level no tiene por qué sobrevivir en el buffer runtime;
- varios buffers raw sin `maz`, `GBIX` ni `PVRT`. No se deben marcar como
  “LZSS roto”: la entrada `DECORD_TASK` es un dispatcher compartido y recibe
  también tablas o texels sin envoltorio.

Esto cambia el criterio de validación del decoder: una descompresión se valida
por tamaño declarado, bytes producidos y estructura esperada para ese caller;
la presencia de una magic sólo clasifica el resultado. La herramienta nueva
`scripts/analyze_decord_capture.py` y el target `make analyze-capture` dejan
esta separación automatizada.

Una corrida extendida de 90 segundos produjo 60 hits sin cambiar la RAM del
juego. Además de los DMO, aparecieron MAZ internos `0108`, `010e`, `0114`,
`0203`, `0204`, `0300`, `0302`, `0600`, `0602`, `0703`, `1001`, `1002`,
`1011`, `1012`, `1015`, `1109`, `1201` y `1202`. Sus tamaños y formatos son
consistentes con bancos de 64×64; varios no tienen un archivo top-level con el
mismo nombre porque son recursos secundarios resueltos por tablas internas.
El modo attract no llegó a una carga identificable de `ps_c_*`, así que la
ausencia de esos nombres en esta corrida no permite concluir que Player Select
no los use. Para esa fase hace falta controlar la transición con input o
cargar un estado justo antes del menú.

#### Resolución del renderer MAZ (primer recurso incompleto corregido)

La comparación de las hojas antiguas con una lectura twiddled de 16 bits
resolvió las franjas de todos los bancos de victoria probados. En particular,
`0940_win_c_l_00` pasó de una hoja de líneas verticales a frames completos de
personajes con transparencia; `0931_win_b_00` muestra correctamente el fondo
animado. La regla implementada en `scripts/extract_browseable.py` es:

```text
ratio = (len(payload) / (width * height))
ratio == 0.5                 -> 1 frame 4bpp Morton
ratio >= 2 y par             -> ratio/2 frames ARGB1555 Morton
otro ratio entero            -> fallback 8bpp Morton
```

El payload no se reordena al editar: el encoder debe escribir el texel en su
índice Morton y conservar el número exacto de bytes, luego aplicar el LZSS
confirmado. Se regeneró `artifacts/kofxi_browse`; el `manifest.json` ahora
registra `mode=ARGB1555-twiddled` y `swizzle=morton-z` para los bancos
resueltos, sin errores de extracción.

La auditoría completa cubre los 169 MAZ del filesystem: 167 bancos son
ARGB1555 twiddled y 2 fuentes son 4bpp twiddled; no quedó ningún MAZ sin
preview ni con error de extracción. Los extremos de cada frame de los 167
bancos ARGB1555 también pasan el round-trip decoder→encoder byte por byte.

La auditoría estructural del corpus completo confirma además 303 `.lz`
descomprimidos sin error, 126 recursos con PVR (176 bloques PVR), y los 6
contenedores DMX válidos con todos sus slices decodificables. El contenedor adicional
`0567_dmoOpening_00.dm` usa la misma estructura y también tiene sus 122 slices
decodificables; además, `0515_dmoBossBefore_05` y `0549_dmoMiddleBoss_04`, que
perdieron su extensión, ya se extraen como DMX. Los dos `.dm` vecinos quedan
preservados como raw por estar
truncados o no validar como DMX completo. El round-trip conservador de texels PVR
también pasa para cada bloque; para los 40 `ps_c_*`, el round-trip adicional
de índices 8bpp lineales↔Morton pasa archivo por archivo.

#### Vistas humanas de MAZ/DMX

La hoja numerada original no siempre era una representación cómoda: puede ser
un atlas de piezas o una secuencia de frames. `render_maz()` conserva esa hoja
como `*_sheet.png`, pero ahora también genera `*_atlas.png` sin etiquetas y,
para bancos pequeños, `*_anim.gif` con los frames en orden. El mismo camino se
usa para los MAZ directos y para los slices MAZ extraídos de DMX; así la vista
no introduce un formato nuevo ni se separa del decoder/encoder real.

La detección ya no está limitada a DMX. Para cada banco con suficientes piezas
se prueban las factorizaciones posibles y se mide la discontinuidad de los
bordes; sólo cuando la mejor grilla queda claramente separada se genera
`*_jigsaw.png`. Esto recompone, entre otros, `p_cut_*`, `rating` y muchos
`win_*`, mientras que los bancos ambiguos siguen como atlas/animación.

Para `0567_dmoOpening_00.dm`, el extractor genera 122 parejas `.lz`/`.dec` y
previews por slice bajo `artifacts/kofxi_browse/dmx/0567_dmoOpening_00/`.
La detección de jigsaw se aplica por banco: no todos los slices se interpretan
como rompecabezas; los ambiguos se dejan como atlas o animación.

#### Corrección de color en MAZ/DMX

La primera vista del Opening Demo tenía colores erróneos porque el renderer
trataba todos los texels de 16 bits como ARGB1555. La comprobación cruzada con
`coinrogo2`, `11rogo`, `0100` y `0204` mostró que el campo `0x18` del header
MAZ selecciona el formato: `0` es ARGB1555 y `2` es ARGB4444. El pipeline ahora
elige automáticamente el decoder por banco; el logo KOF XI y las
ilustraciones del Opening Demo recuperan sus verdes, grises y degradados,
mientras que SEGA conserva su azul original.

Para `ps_c_*`, la sonda desde boot confirma que `gfx_palette_flush` descarga
tablas de paleta por frame (`0x8C149228` y `0xA05F9000`), pero la correlación
runtime no era necesaria para cerrar el formato: el análisis estático de
`0580_FACE.PAL` encontró exactamente 40 bancos ARGB1555 de 256 entradas, y
cada banco produce el retrato correcto para su `ps_c_NN`.

#### Captura con pad virtual y siguiente experimento

La sonda `scripts/probe_decord_with_pad.py` permite repetir el experimento sin
depender de un savestate y ahora se puede invocar con:

```bash
make probe-decord-pad OUTPUT=/tmp/decord_pad.json DUMP_DIR=/tmp/decord_pad_dumps
make analyze-capture INPUT=/tmp/decord_pad.json
# probar el estado por defecto de Flycast sin alterar la pantalla con input
make probe-decord-pad AUTOLOAD_STATE=1 NO_INPUT=1 OUTPUT=/tmp/decord_state.json
```

El primer intento con coin/start/A y una pulsación de service produjo 70 hits.
Además de directorios DMO, cargó los MAZ internos `0108`, `010e`, `0203`,
`0204`, `0302`, `0601`, `1001`, `1002`, `100d`, `110e_01`, `110f_01`,
`1201`, `1203` y otros bancos asociados a `win_c_s_*` y `win_c_M_*`. Esto
confirma que el input sí altera el camino de carga, pero no alcanzó Player
Select en esa corrida: no apareció una carga clasificable como `ps_c_*`. Esto
no contradice la identificación estática de `FACE.PAL`.

El siguiente paso runtime queda como validación de escena: variar sólo la
secuencia de navegación y correlacionar `ps_c_NN` con el banco `NN` de
`FACE.PAL`. El decoder/encoder ya no depende de conseguir ese estado.

La parte geométrica y de color ya dejaron de ser incompletas: `0580_FACE.PAL`
es la tabla estática de 40 paletas que corresponde uno a uno con los 40
`ps_c_*`, y el extractor ya la aplica al generar los PNG. El CLI ofrece
`pvr-indexes` y `pvr-indexes-replace`, que extraen y reinsertan los 65536
índices lineales de cada `ps_c_*` respetando el Morton 8bpp. El round-trip de
`0668_ps_c_00` es idéntico byte a byte. La única comprobación runtime pendiente
es observar esa misma selección durante Player Select; ya no es necesaria para
decodificar o editar los archivos de forma correcta.

También se probó el `kofxi.state` que Flycast carga como estado por defecto,
con y sin input. En ambos casos la sonda obtuvo cero llamadas a
`DECORD_TASK`; por tanto ese estado no puede etiquetarse como Player Select a
partir de esta prueba. Conviene localizar o crear un estado justo después de
la carga de `ps_000` y antes de la composición de los retratos, o instrumentar
el selector de pantalla en vez de depender de una llamada nueva.

## Pre-descompresión para GDI/PC

Una vez clasificadas las familias, el uso de recursos pre-descomprimidos en la
GDI de Dreamcast y en el port PC se planifica en
[`plan-predecompresion-recursos-gdi-pc.md`](plan-predecompresion-recursos-gdi-pc.md).
Ese plan empieza por medir el decoder; no asume que quitar LZSS sea una mejora.

## Referencias

- `docs/plans/plan_ghidra_lzss.md`
- `docs/research/rom/pk-lz-pal.md`
- `src/g1rom_fs.py`
- `src/lz_tool.py`
- `fs_extracted/_manifest.txt`
