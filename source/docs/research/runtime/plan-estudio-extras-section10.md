# Plan de estudio de los extras de Section 10

## Objetivo

Determinar la naturaleza de los payloads que aparecen después de los registros
de frame en Section 10 de los archivos UNI, especialmente las familias
identificadas por `xflags`, y convertir sólo los datos confirmados en elementos
visibles del webapp.

La regla principal es no asumir que todo `extra` es una hitbox. El parser actual
conserva los bytes, pero algunos spans pueden contener parámetros de movimiento,
efectos, spawns, offsets o comandos del motor.

## Estado conocido

- Las cajas ofensivas faltantes de Gato act 94 y 97 están en bloques extendidos.
- El formato confirmado para esos casos es un subregistro de seis bytes:

  ```text
  [x, boxID, y, flags, halfHeight, halfWidth]
  ```

- El runtime obtiene el `boxID` desde una palabra empaquetada y lo escribe en
  `player+0x318`.
- Gato, Ash y Oswald contienen numerosos bloques extendidos; el fenómeno es
  común a los UNI de personajes.
- Hay payloads de 2, 4, 6, 8, 10, 12, 16 bytes y bloques mucho más largos.

## Fase 1 — Normalizar la extracción estática

Para cada registro de Section 10 guardar:

```text
personaje
anim_id
secuencia del frame
frame_id
offset absoluto en el UNI
xflags
hitbox_mask / hitbox_active
offset y longitud del extra
bytes crudos
```

Generar además hashes de payloads para distinguir datos repetidos del motor de
datos exclusivos de un personaje o movimiento.

Herramienta base:

```bash
python3 scripts/inventory_uni_extras.py
```

### Resultado de la Fase 1

La extracción normalizada ya está disponible con:

```bash
python3 scripts/inventory_uni_extras.py --json /tmp/uni_extras_inventory.json
```

El inventario cubre 40 UNI normales con Section 10, más algunos archivos
especiales con tablas reducidas. En los UNI normales se obtuvieron:

- 20.696 animaciones;
- 133.813 registros de frame;
- 64.946 registros con payload posterior;
- 654.332 bytes de payload acumulado.

Las familias principales (`0x77`, `0x20`, `0x55`, `0x70`, `0x8000`, `0x8011`,
`0x8034`, `0x8064`, `0xC000` y `0xC011`) aparecen en los 40 personajes. Esto
indica que `xflags` describe formatos o estados comunes del motor, no una
sección exclusiva de cada personaje.

También hay payloads idénticos entre personajes. Por ejemplo, `DC FF 00 00`
con `xflags=0x77` aparece 2189 veces en 40 UNI distintos. Esos casos deben
tratarse como metadatos comunes o plantillas de animación hasta que un
watchpoint demuestre que modifican una estructura jugable.

La separación práctica queda:

1. **Payload común corto**: 2–4 bytes y hashes compartidos por muchos UNI;
   primera hipótesis: offsets, flags o parámetros base.
2. **Payload estructurado variable**: 6–16 bytes con variación por acción;
   candidato para cajas, movimiento o efectos.
3. **Bloques largos**: secuencias de subregistros; requieren reconocer sus
   marcadores internos antes de extraer campos.

## Resultado inicial de la Fase 2

Los valores observados confirman que `xflags` debe tratarse primero como un
bitmask, no como un identificador de formato único. Por ejemplo, `0x8034`,
`0x8064` y `0xC011` combinan bits altos con bits bajos que también aparecen
solos (`0x34`, `0x64`, `0x11`).

Distribución global de las familias principales:

| `xflags` | Registros | Longitud dominante | Archivos normales |
|----------|-----------|--------------------|-------------------|
| `0x0077` | 37.440 | 4 bytes | 40/40 |
| `0x4000` | 299 | 4 bytes (269/299) | 40/40 |
| `0x8000` | 4.104 | 4 y 8 bytes | 40/40 |
| `0x8064` | 2.293 | 12 bytes | 40/40 |
| `0x0020` | 1.859 | 2 bytes | 40/40 |
| `0x0055` | 1.762 | 4 bytes | 40/40 |
| `0x8011` | 1.603 | 4 bytes | 40/40 |
| `0x0070` | 1.393 | 2 bytes | 40/40 |
| `0x8030` | 34 | 6 bytes (26/34) | Gato y otros |
| `0x8034` | 851 | 10 bytes | 40/40 |
| `0xC011` | 493 | 8 bytes | 40/40 |
| `0xC000` | 385 | 8 y 12 bytes | 40/40 |

La longitud dominante no define por sí sola el significado: las mismas
familias tienen excepciones largas en supers, efectos y animaciones complejas.
La siguiente etapa debe comparar esos outliers contra runtime, empezando por
los que modifican slots de hitbox o aparecen en acciones conocidas como
Germinal.

### Verificación de fronteras mediante la tabla de handlers

La tabla recuperada del ejecutable tiene anchos por nibble
`[0, 0, 2, 2, 4, 2, 4, 2, 2, 2, 4, 6, 0, 0, 2, 4]`. Al sumar los tres
nibbles bajos y añadir las unidades separadas de 4 bytes cuando están presentes
`0x4000` y/o `0x8000`, el verificador `scripts/verify_xflags_handler_sizes.py`
obtiene:

| `xflags` | Ancho previsto | Coincidencias / registros globales |
|----------|----------------|------------------------------------|
| `0x0020` | 2 B | 1838 / 1859 |
| `0x0034` | 6 B | 584 / 584 |
| `0x8030` | 6 B | 26 / 34 |
| `0x0077` | 4 B | 33938 / 37440 |
| `0x8011` | 4 B | 1399 / 1603 |
| `0x8034` | 10 B | 835 / 851 |
| `0x8064` | 12 B | 2229 / 2293 |

El caso más fuerte es `0x0034`: los 584 registros tienen exactamente seis
bytes. Esto confirma su frontera estática, pero no que sus campos sean una
caja. En `0x8034` y `0x8064`, más del 97 % coincide con 10 y 12 bytes,
respectivamente; en `0x0077` las longitudes mayores son frecuentes porque el
span puede contener continuaciones/registros posteriores. Las discrepancias
no se interpretan como padding ni se fuerzan dentro del parser: se conservan
como outliers para el análisis runtime.

El resumen por posición (`scripts/describe_extra_fields.py`) añade una
señal negativa contra la hipótesis de “caja oculta” para `0x0034`: el byte 1,
que sería `boxID` bajo la gramática confirmada de seis bytes, está en el rango
`0x20–0x3F` en **0 de 584** registros. En los cuatro payloads exclusivos de
Gato asociados a 206–209 tampoco aparecen los marcadores de una caja de
ataque. Por ahora la clasificación correcta es “parámetro de acción con
frontera confirmada”, no hitbox; el consumidor runtime debe determinar si es
desplazamiento, control o efecto.

### Anomalía de frontera en `0x8030`

La tabla de handlers predice seis bytes para `xflags=0x8030` (dos bytes del
nibble `3` más la continuación de cuatro bytes de `0x8000`). El inventario
completo no siempre termina el span ahí: aparecen 26 registros de seis bytes,
seis de diez y dos de 38. En Gato la distribución es concreta:

| anim | frame | longitud | payload | relación conocida |
|---:|---:|---:|---|---|
| 62 | 71 | 10 | `00 06 08 01 00 80 02 02 00 00` | sin caja canónica |
| 128/129 | 187 | 10 | `00 01 00 03 00 c0 0b 02 00 60` | caja canónica `0x33` |
| 142 | 121 | 6 | `00 04 11 02 00 40` | sin caja canónica |
| 160 | 187 | 6 | `00 04 0d 03 00 00` | super A, caja `0x32` |
| 161 | 187 | 6 | `00 01 0d 03 00 00` | super C, caja `0x32` |
| 172 | 172 | 6 | `00 06 12 03 00 40` | sin caja canónica |

Los spans de diez bytes no deben etiquetarse automáticamente como “un
registro de caja”: los primeros seis coinciden con la frontera del handler y
los cuatro restantes (`02 02 00 00` o `0b 02 00 60`) todavía no tienen
consumidor identificado. Tampoco se pueden eliminar como padding sin observar
la lectura del cursor. En particular, el extra de los supers 160/161 es de
seis bytes y queda separado de su caja canónica `0x32`.

### Evidencia de consumidor para el nibble `7`

La lectura del ejecutable permite distinguir `0x0077` de una caja. El handler
`0x8C083CF2`, seleccionado por el nibble `7`, hace lo siguiente:

1. lee un `u16` desde el cursor de Section 10;
2. según el argumento de eje, lo escribe en los offsets `+0x40` o `+0x44` de
   la estructura de salida que recibe el handler, y reinicia campos
   auxiliares asociados;
3. retorna `2`, que el caller suma al cursor.

La segunda aparición del nibble `7` repite el consumo, de modo que
`xflags=0x0077` consume 4 bytes. El handler no escribe directamente
`player+0x314..+0x39E` ni un `boxID`; por tanto la clasificación de `0x0077` queda como
**movimiento/estado confirmado por código**, aunque el significado preciso de
los valores y su transformación temporal todavía requiere captura runtime.
Esta evidencia también explica por qué la longitud de 4 bytes coincide tan
bien con el inventario sin convertir esos bytes en hitboxes.

La evidencia está en las instrucciones del desensamblado
`disasm/ax3201p01_full.txt`: el handler carga el word en
`8C083D06–8C083D08`, escribe en `8C083D2E–8C083D3E` (variante 1) o
`8C083D5A–8C083D6A` (variante 2), y devuelve `2` en `8C083D72`. Es una
escritura de estado derivada del payload, no una simple copia de bytes ni una
escritura en la matriz de hitboxes.

#### Tablas de dispatch recuperadas en runtime

Una lectura de memoria del ejecutable vivo recuperó dos tablas que el
desensamblado por sí solo hacía fácil confundir con pools de literales:

| selector | literal observado | tabla runtime | rol conservador |
|---|---:|---:|---|
| primary/continuation | `0x8C083350` | `0x8C12A850` | selector de continuación/variante |
| low-nibble | `0x8C0833F4` | `0x8C12A7E0` | selector por nibble bajo de `xflags` |

La tabla `0x8C12A7E0` contiene, en orden `0..F`, los entry points
`0x8C08394C`, `0x8C083966`, `0x8C0839E8`, `0x8C083A70`, `0x8C083AFC`,
`0x8C083B9C`, `0x8C083C20`, `0x8C083CF2`, `0x8C083D80`, `0x8C083E0E`,
`0x8C083EA4`, `0x8C083F64`, `0x8C084C14`, `0x8C084C2E`, `0x8C084C86` y
`0x8C084D02`. Sus anchos de retorno son exactamente los anchos por nibble
ya usados por el verificador: `0,0,2,2,4,2,4,2,2,2,4,6,0,0,2,4`.

La tabla `0x8C12A850` contiene la ruta complementaria, con entry points desde
`0x8C084E7C` hasta `0x8C08544C`; sus anchos observados son
`0,0,0,0,0,2,2,4,4,4,6,6,6,0,0,0`. Durante una captura idle se observó
`0x8C084E96`, con acción `0`; esto confirma que la instrumentación estaba
viendo la tabla viva, pero no constituye evidencia de que ese handler sea el
consumidor de los extras de los supers de Gato.

La distinción entre ambas tablas es material. Los handlers de
`0x8C12A850` escriben un registro compacto con forma de caja a partir de
`r5+1` y hasta `r5+14`: varios índices generan plantillas fijas con
`boxID=1`, `2` o `3`, y los índices `5..C` consumen entre uno y tres `u16`
antes de completar ese registro. El índice `1` (`0x8C084E96`) limpia campos
del registro cuando `r6=1` y retorna cero. Esto hace plausible que
`xflags=0x4011` seleccione una operación de preparación/limpieza, pero aún no
prueba que el registro se copie a `player+0x314..+0x39E` ni que sea una caja
ofensiva. En cambio, los handlers de `0x8C12A7E0` escriben los campos de
estado descritos abajo. La herramienta imprime ambas clasificaciones para
evitar confundir “ancho de retorno” con “tipo de salida”.

El mapa completo queda reproducible en `scripts/describe_runtime_extra_handlers.py`.
Las direcciones y anchos son evidencia de dispatch y frontera, no nombres ni
semántica de campos: salvo el nibble `7`, todavía falta capturar cada handler
con una acción objetivo y correlacionar sus escrituras.

La inspección estática de los cuerpos añade una restricción útil: los handlers
`0x8C083966`–`0x8C083F64` escriben campos de la estructura de salida recibida
por `r5`, principalmente en `+24`, `+28`, `+32`, `+36`, `+40`, `+44`, `+52` y
`+56`; los handlers `0x8C084C86` y `0x8C084D02` escriben grupos pequeños en
`+8`, `+12`, `+16` y `+20` y pueden llamar helpers. En los cuerpos examinados
no hay una escritura directa a la matriz de cajas del jugador
(`player+0x314..+0x39E`). Por ello estos handlers quedan clasificados como
**transformadores de status/salida**, no como escritores directos de cajas.
La conclusión no cubre efectos transitivos de los helpers ni el código que
consume después esa estructura; esos dos casos siguen requiriendo captura
runtime dirigida.

### Qué ya puede afirmarse de los nibbles `3`, `4` y `6`

La lectura del cuerpo de los handlers permite precisar la operación sin
inventar una geometría. El nibble `3` consume un `u16` y lo coloca como valor
de 16.8 (`u16 << 8`) en el grupo de salida elegido por el subtipo (`r6=1`:
campos `+24/+32`; `r6=2`: `+28/+36`), limpia los campos alternativos y marca
el grupo con los bytes `+48/+49`. El nibble `4` consume dos `u16`: aplica la
misma conversión al primero y convierte el segundo con `<< 4`, escribiendo el
par en el grupo correspondiente. Ambos handlers retornan `2` y `4` bytes,
respectivamente.

El nibble `6` también consume dos `u16`, pero el segundo se escala con `<< 1`
y después llama al helper `0x8C0840FA`; el resultado del helper se vuelve a
escribir en el campo `+24` o `+28` del grupo seleccionado. Esto demuestra que
`0x0034`, `0x8034` y `0x8064` contienen parámetros de una estructura de
movimiento/estado, no seis o diez bytes que el parser deba convertir
directamente en cajas rojas. La semántica final del helper y del consumidor
posterior sigue abierta, pero la frontera y las transformaciones locales ya
quedan documentadas.

El helper no es un simple almacenador: el caller `0x8C084142` le pasa un
valor base y un parámetro de escala, combina el resultado con campos de la
estructura de estado del actor (posición, desplazamiento/facing y
acumuladores en punto fijo), aplica sumas/restas según los bits de orientación
y devuelve un valor transformado. El caller lo escribe de vuelta en los
campos `+24`/`+28` y actualiza también los campos de posición derivados
`+60/+62` y `+80`; las llamadas desde el nibble `6` vuelven al registro
auxiliar, no a `player+0x314..+0x39E`. Por eso la clasificación actual más
precisa es **transformación de coordenada/estado relativa al actor**; para
llamarlo “movimiento” en sentido gameplay todavía falta seguir quién consume
esa estructura después.

### Unidades separadas `0x4000` y `0x8000`

El camino posterior al dispatch confirma que los bits altos no forman parte de
los tres nibbles bajos. Cuando aparece `0x4000`, el lector consume cuatro bytes
como dos `u16`, deriva campos mediante máscaras/desplazamientos y llama a
`0x8C082408` desde `0x8C08344C`. Ese helper registra el puntero/valores en
tablas globales indexadas y avanza un contador: los campos se almacenan en
`0x8C217924`, `0x8C217928`, `0x8C217930` y `0x8C217932`, con stride de 12
bytes por índice. No escribe directamente en `player+0x314`.

La unidad `0x8000` también consume cuatro bytes, empaqueta dos `u16` y llama a
`0x8C082528` desde `0x8C083516`, que registra la entrada en otro conjunto de
tablas globales (`0x8C21795C` y `0x8C217960`, stride de 8 bytes). En
consecuencia, la frontera de cuatro bytes está confirmada
para ambos bits, pero su efecto actual se clasifica como **registro auxiliar o
de recurso global**, no como hitbox. El seguimiento offline de las referencias
de esas tablas identifica además sus drenajes:

- `0x4000`: la cola lógica comienza en `0x8C217928`, con stride de 12 bytes;
  `0x8C0824B8` la recorre y llama a `0x8C0C6338`, un parser/dispatcher de
  registros variables que devuelve un objeto auxiliar.
- `0x8000`: la cola comienza en `0x8C21795C`, con stride de 8 bytes;
  `0x8C08258C` la recorre y llama a `0x8C0A2060`, una rutina de creación o
  actualización de recurso auxiliar.

Las dos rutas se limpian por contador después de drenarse y no contienen una
escritura a `player+0x314..+0x35A`; por eso ahora existe un consumidor
identificado, pero no una relación con cajas rojas. La geometría, si existiera,
debería aparecer en un consumidor posterior distinto del writer de hitboxes;
no hay evidencia para dibujarla desde el payload crudo.

### Descomposición exacta de `0x8030` en los supers de Gato

La frontera recuperada permite separar sin heurística los seis bytes del
record activo:

| payload | nibble `3` | unidad `0x8000` | salida observada |
|---|---|---|---|
| `00 04 0d 03 00 00` (anim 160) | `00 04` (2 B) | `0d 03 00 00` (4 B) | status/registro auxiliar + tabla global |
| `00 01 0d 03 00 00` (anim 161) | `00 01` (2 B) | `0d 03 00 00` (4 B) | status/registro auxiliar + tabla global |

El nibble `3` usa `0x8C083A70` y escribe la estructura auxiliar recibida por
`r5`; la unidad alta usa `0x8C082528` a través de la ruta `0x8000`. Ninguno
escribe directamente la matriz de cajas. La caja `boxID=0x32` observada en
`fid=187` pertenece al registro canónico del frame y no puede atribuirse
causalmente a estos seis bytes sólo por coocurrencia. `payload_layout()` en
`scripts/describe_runtime_extra_handlers.py` deja esta segmentación
reproducible y conserva cualquier cola posterior como `tail`.

La misma regla explica las familias medianas más frecuentes sin buscar cajas
por ventanas internas:

| `xflags` | descomposición | ejemplo de Gato | frontera |
|---|---|---|---:|
| `0x8034` | nibble `4` (4 B) + nibble `3` (2 B) + `0x8000` (4 B) | `a4 03 40 07 10 f5 04 03 00 40` | 10 B |
| `0x8064` | nibble `4` (4 B) + nibble `6` (4 B) + `0x8000` (4 B) | familia común; revisar payload exacto por record | 12 B |

Los dos primeros subbloques pasan por handlers que modifican estructuras de
salida/estado; la unidad alta sólo registra la entrada global. Así, en estas
familias tampoco hay evidencia de una escritura directa de `boxID` desde el
payload. Esto no descarta que una estructura auxiliar sea consumida después,
pero sí impide promover automáticamente sus bytes a hitboxes. Las longitudes
dominantes `10` y `12` dejan de ser anomalías de parser: son la suma exacta de
los handlers recuperados.

### Corrección del cálculo de fronteras (2026-08-27)

La auditoría de longitudes descubrió una omisión en la primera versión del
inventario: `0x4000` se marcaba como longitud desconocida, mientras que sólo
`0x8000` sumaba cuatro bytes. La lectura del ejecutable y la distribución
estática muestran que son unidades independientes, ambas de 4 bytes, en el
orden `0x4000` y luego `0x8000`. Por tanto, el cálculo vigente es:

```text
longitud = suma(nibbles bajos) + 4 si 0x4000 + 4 si 0x8000
```

Fórmula de **primeras** unidades. Ambos lectores encadenan (ver «Corrección de
frontera de registro» al final): `0x4000` mientras el segundo `u16` tenga
`0x2000` y `0x8000` mientras tenga `0x8000`, así que la longitud real puede
excederla; `payload_layout()` con el payload lo resuelve.

Esto explica directamente `0xC011` como 8 bytes (dos unidades altas),
`0x8034` como 10 bytes y `0x8064` como 12 bytes. Se actualizaron el ETL del
webapp, `inventory_uni_extras.py`, el verificador y el descriptor de layouts;
`payload_layout()` ahora deja visibles ambos subbloques. La corrección cambia
la frontera del parser, no la clasificación semántica: los helpers de las dos
unidades siguen registrados como colas de recursos auxiliares y todavía no hay
evidencia de que sean cajas rojas directas.

Se añadió `scripts/describe_runtime_extra_handlers.py` para conservar el mapa
de anchos y evitar que el análisis vuelva a inferir entry points sólo por
proximidad en el desensamblado. La herramienta deja explícitos los anchos de
los 16 nibbles, las dos tablas vivas y las unidades altas; sólo etiqueta como
semántica confirmada aquello que el código permite observar directamente. Para
los demás nibbles muestra `handler semantics pending`; conocer el ancho no
equivale a conocer el efecto.

### Actualización de agrupación estática

Se añadió `scripts/report_uni_extra_families.py`, que consume el inventario
normalizado y genera grupos por `xflags + longitud + SHA-256`. El reporte evita
colapsar payloads distintos sólo porque comparten flags.

Resultados relevantes:

- Hay 463 valores de `xflags` distintos en 64.946 registros con extra.
- `0x0077` tiene 37.440 registros, pero 3.753 payloads exactos distintos; su
  forma dominante es de 4 bytes, aunque también contiene secuencias de 28 a
  más de 400 bytes.
- `0x8000` tiene 4.104 registros y 482 payloads exactos; predominan 4 y 8
  bytes, pero también aparecen bloques largos.
- `0x8064` es más regular: 2.293 registros, 2.229 de 12 bytes y 111 hashes.
- `0x8034` también es relativamente regular: 851 registros, 835 de 10 bytes
  y 96 hashes.
- `0x0034` aparece como 584 bloques de exactamente 6 bytes, mientras que
  `0x4020` y `0x8020` contienen principalmente bloques de 6 bytes. Son buenos
  candidatos para comparar con el subregistro de cajas, pero aún no están
  confirmados.
- Los patrones exactos más comunes cruzan muchos personajes; por ejemplo,
  `DC FF 00 00` con `0x0077` aparece 2.189 veces en los 40 UNI normales.
  Eso favorece una interpretación como metadato común, no como parche
  específico de Gato.

La conclusión de esta fase es que la unidad de estudio no puede ser sólo
`xflags`. La siguiente matriz de candidatos debe usar al menos:
`xflags`, longitud, alineación del bloque, marcador interno y contexto de la
animación. En particular, las ventanas de seis bytes deben probarse primero en
`0x0034`, `0x4020`, `0x8020`, `0x8000` y `0x8011`, registrando si el runtime
escribe un `boxID` o cambia otra estructura.

### Comparación corregida de las familias altas

Con el inventario que ya incluye `0x4000`, la comparación entre los 40 UNI
normales queda así. “Compartidos” cuenta hashes exactos presentes en más de un
personaje; es una señal de formato común, no una prueba de significado común.

| familia | registros | hashes | compartidos | longitud dominante |
|---|---:|---:|---:|---|
| `0x4000` | 299 | 126 | 13 | 4 B (269) |
| `0x8000` | 4.104 | 482 | 191 | 4 B (2.685), 8 B (1.335) |
| `0x8030` | 34 | 29 | 0 | 6 B (26) |
| `0x8034` | 851 | 96 | 10 | 10 B (835) |
| `0x8064` | 2.293 | 111 | 25 | 12 B (2.229) |
| `0xC000` | 385 | 133 | 3 | 12 B (199), 8 B (112) |
| `0xC011` | 493 | 117 | 12 | 8 B (330) |

El contraste es útil: `0x8030` es pequeño y específico por personaje, aunque
su frontera y su ruta alta ya están confirmadas; `0x8034` y `0x8064` tienen
formas dominantes compartidas por todos los personajes y son mejores candidatos
para un formato común. `0x8000` es común a nivel de handler, pero sus bloques
largos y sus 482 hashes indican que contiene varias subfamilias. Los bloques
largos de `0x4000`, `0x8000`, `0xC000` y `0xC011` deben seguir tratándose como
colas o spans compuestos, nunca como cajas por su sola longitud.

Se añadió `scripts/report_extra_subrecord_candidates.py` como inventario
heurístico reproducible. Con la restricción `--exact-len 6` encuentra 78
payloads candidatos en 6 UNI y 23 combinaciones de `xflags`; la mayor
concentración está en `0072_0022.UNI` (43 registros), seguida por
`0052_0018.UNI` (12). Sin esa restricción aparecen 3.440 ventanas en bloques
largos, lo que demuestra que el filtro de forma por sí solo produce demasiados
falsos positivos. Por eso el reporte no modifica el parser ni el webapp.

Para regenerar el inventario y el reporte:

```bash
python3 scripts/inventory_uni_extras.py --json /tmp/uni_extras_inventory.json
python3 scripts/report_uni_extra_families.py \
  /tmp/uni_extras_inventory.json --output /tmp/uni_extra_families.md
```

### Contexto de acciones de Gato

Al cruzar Section 5 → Section 4 → Section 10, los bloques `0x0034` aparecen
en acciones alcanzables de Gato, no sólo en datos huérfanos:

| Acción | Animación | Secuencia | `xflags` | Payload | Offset UNI |
|-------:|----------:|----------:|---------:|---------|----------:|
| 206 | 162 | 1 | `0x0034` | `80 05 b6 0a 00 f8` | `0x8E9A` |
| 207 | 164 | 15 | `0x0034` | `00 fd 00 00 d0 f6` | `0x90B6` |
| 208 | 166 | 11 | `0x0034` | `c0 ff 00 02 00 f8` | `0x93A8` |
| 209 | 167 | 13 | `0x0034` | `40 00 80 01 bc f8` | `0x9694` |

Estos cuatro casos son acciones despachables de Gato y constituyen buenos
representantes para runtime. El cruce estático por sí solo **no** demuestra que
sean supers/Germinal en Gato: esos nombres proceden de la tabla de acciones
curada para Ash y no deben transferirse al personaje 0x0D sin una captura de
la acción y su contexto de juego. El primer `s16` cambia entre valores grandes
y pequeños, por lo
que no se debe llamarlo “velocidad” automáticamente aunque el bit `0x20` haga
que el ETL lo exponga como `velocity`; los cuatro bytes restantes necesitan un
consumidor runtime para distinguir desplazamiento, parámetros de efecto o
control de animación.

### El nibble 2: un desplazamiento en unidades de 2 (20-oct-2026)

El handler del nibble `2` es `0x8C0839E8` y consume un `u16`.  En el corpus:

- 3824 frames en 40 personajes (combinaciones `2:0`, `2:2`, `2:1`, `2:4`, `2:7`
  y, en 77 frames, el nibble `2` como nibble bajo);
- el **95 % de los valores son pares** (8, 2, −2, 16, −8, −16, 4, 0, 6, −4…),
  lo que encaja con la unidad de mundo de 2 píxeles con la que el visor
  convierte las cajas;
- el handler escribe en el mismo grupo de campos que los nibbles `1` y `3`.

El ETL lo expone como `velocity` porque el bit `0x20` de `xflags` lo
selecciona, pero el nombre correcto mientras no haya consumidor runtime es
**parámetro de desplazamiento en unidades de 2**.  El visor lo etiqueta ya así.
Queda pendiente el nibble `5` (2749 frames; el 94 % con valor 0 y el resto
múltiplos de 4, lo que apunta a un índice).

### Resultado adicional: `0x8000` no es una caja por sí solo

El inventario de Gato muestra que la familia `0x8000` tiene muchos extras
cortos de 4 bytes (`05 05 00 00`, `06 05 00 00`, `20 02 00 40`, etc.) y unos
pocos spans largos. El desensamblado y la reconstrucción del cursor confirman
que el salto inicial de 4 bytes es necesario para que el siguiente registro
principal se lea correctamente; no convierte ese bloque en una hitbox. En los
spans largos puede haber subregistros posteriores, por lo que el flag no basta
para decodificar todo el payload.

La inspección de los dos lectores separa las rutas. `0x8C08344C` (flag
`0x4000`) lee dos `u16`, llama a `0x8C082408` y puede avanzar otros cuatro
bytes mientras el segundo `u16` de la unidad anterior conserva bits en
`0xFF00`; esos bloques son continuaciones del mismo consumidor. En cambio,
`0x8C083516` (flag `0x8000`) lee un solo par empaquetado, llama a
`0x8C082528` y termina esa ruta en el ejecutable actual. Por tanto,
`handler_len(xflags)` debe entenderse como el ancho mínimo de las primeras
unidades altas: una cola de 4, 8, `...` bytes puede ser una cadena adicional
de `0x4000`, pero no se debe atribuir automáticamente a otra unidad `0x8000`.

En particular, Gato anim 98/seq 1 usa `0x8001` y 116 bytes: contiene el
subregistro ofensivo confirmado, varios registros canónicos de vulnerabilidad
y otro subregistro aparente que no fue materializado por el runtime. Esto
confirma que una misma familia puede mezclar control de lectura, cajas y otros
datos dentro de un span; la frontera del subregistro debe conservarse en el
inventario.

La matriz de longitudes de Gato permite separar este caso de la familia base:

| Familia | Longitud | Registros | Lectura actual |
|---|---:|---:|---|
| `0x8000` | 4 B | 47 | unidad base del handler; no es una caja por sí sola |
| `0x8000` | 8 B | 34 | unidad `0x8000` de 4 B más cola posterior; no es una segunda unidad alta confirmada |
| `0x8000` | 46–52 B | 4 | cadena compuesta, requiere segmentación |
| `0x8001` | 116 B | 1 | caso act 97: bloque base más registros posteriores |

Los cuatro spans largos de `0x8000` no forman una única subfamilia por
longitud: corresponden a acciones y cadenas distintas. El inventario conserva
la cola exacta para poder comparar sus límites con el lector runtime; por
ahora sólo se puede afirmar que la unidad inicial de cuatro bytes está
explicada por el handler.

### La cola no es necesariamente padding

La comparación entre `extra_len` y `handler_len` muestra que varias colas
posteriores tienen estructura repetida y no deben descartarse silenciosamente.
Por ejemplo, en Gato act 94 (`anim92/seq1`, `0x8000`) el handler alto consume
los primeros cuatro bytes `02 01 00 80`, pero la cola contiene, entre otros,
cuatro spans de seis bytes:

```text
0c 21 21 12 0c 16
3f 01 20 14 10 16
3f 01 28 04 0e 0e
3f 02 11 04 22 14
```

El primero coincide con la caja `boxID=0x21` que el writer materializa en
runtime. En consecuencia, la regla correcta es separar `handler_payload` de
`tail` y conservar ambos: el lector recuperado explica los primeros cuatro
bytes y el bucle puede seguir leyendo unidades altas o alcanzar una estructura
anidada del mismo episodio. El webapp ya los muestra como `tail` con offset y
bytes; sólo el subregistro de act 94 está elevado a `confirmed-runtime`.

El mismo patrón aparece en otras familias: `0x8034` suele ser diez bytes de
handler más cuatro posteriores, `0x8064` doce más cuatro, y `0xC011` ocho más
cuatro. La repetición no basta para darles una semántica única, pero sí
descarta tratarlos como relleno genérico. La línea de investigación pasa a ser
recuperar la condición de terminación y el significado de cada unidad de la
cadena, antes de separar artificialmente el tail como “segunda etapa”.

El informe reproducible de colas cuantifica además `1.419` records `0x8000`
con cola (1.335 de exactamente 4 B), `50` records `0x8064` (48 de 4 B), `12`
records `0x8034` (11 de 4 B) y `77` records `0xC011` (68 de 4 B). Las colas
de cuatro bytes no son aleatorias: por ejemplo, `01 02 30 40` aparece 233
veces en `0x8000` y `08 05 00 00` aparece 40 veces en `0x8064`. Esto justifica
mantenerlas como una segunda unidad de análisis, sin convertir todavía esos
patrones repetidos en cajas.

### Casos visualmente sospechosos: `Gato 198`, `Ash 208` y `Shen 217`

Se añadió el modo `--actions` a `scripts/report_extra_action_context.py` para
inspeccionar una acción completa, incluidos records sin extra y sus cajas
canónicas. Esto evita confundir un rectángulo extraño del frame header con
una caja escondida dentro de Section 10.

El resultado estático actual es:

| personaje/acción | animación y records relevantes | cajas canónicas observadas | extra asociado |
|---|---|---|---|
| Gato 198 | `anim147`, `seq1/fid7` | `s1 id=0x00 hw=120 hh=208`; también `seq0/fid39`, `s3 hw=63 hh=38` | `seq1 xflags=0`, 14 B |
| Ash 208 (Germinal) | `anim185`, `seq43/fid623` | `s1 id=0x00 hw=121 hh=112`, `s2 id=0x01 hw=63 hh=29` | `0x03CC`, 12 B |
| Shen 217 | `anim169`, `seq14/fid312` y `seq16/fid314` | `s0 id=0x00 hw=111 hh=113`; `s2 id=0x00 hw=127 hh=115` | `0x03A7`, 6/10 B |

Esto cambia el diagnóstico: en los tres casos existe una definición de caja
en el registro canónico o en una transición cercana. Los tamaños grandes y
los `box_id=0` explican por qué pueden verse como rectángulos anómalos o como
una silueta ausente; no son evidencia, por sí sola, de una caja roja faltante
en el `extra`. El extra sigue siendo relevante: por ejemplo, `Shen seq16`
usa `0x03A7` y un subbloque de 10 bytes, pero la captura runtime previa sólo
confirmó que ese dato se lee y que la caja de `box_id=0` tiene `half_w=128`;
no confirmó que el extra escriba su geometría.

La consulta reproducible es:

```bash
python3 scripts/report_extra_action_context.py fs_extracted/0030_000D.UNI --actions 198
python3 scripts/report_extra_action_context.py fs_extracted/0004_0000.UNI --actions 208
python3 scripts/report_extra_action_context.py fs_extracted/0008_0002.UNI --actions 217
```

La separación definitiva entre “rectángulo intencional”, “caja de estado” y
“placeholder visual” requiere correlacionar `hitbox_active`, el slot runtime y
la escritura al frame header durante la acción. No se añadieron candidatos al
webapp a partir de estos tamaños: la evidencia actual sólo justifica mostrar
las cajas canónicas y el extra por separado.

La segmentación por la tabla recuperada refina esos tres ejemplos:

| registro | bytes explicados por handlers | cola posterior |
|---|---|---|
| Gato `198/anim147/seq1`, `xflags=0` | 0 B | 14 B completos |
| Ash `208/anim185/seq43`, `0x03CC` | nibble `3`, 2 B | 10 B |
| Shen `217/anim169/seq16`, `0x03A7` | nibbles `7+ A + 3`, 8 B | 2 B (`00 08`) |

En particular, el rectángulo de Gato 198 no puede atribuirse al handler de
Section 10: ese record no tiene nibbles con ancho distinto de cero; todo su
span posterior es cola. En Ash y Shen sólo una parte pequeña del span pasa por
handlers conocidos, mientras las colas restantes siguen sin decoder. Esta
distinción queda visible mediante `payload_layout()` y evita promover por
error una caja canónica grande a “hitbox extra”.

### Censo dirigido de `0xC000` y `0xC011` (2026-08-28)

El inventario muestra una diferencia útil entre estas familias y `0x8034`/
`0x8064`: la frontera mínima de `0xC000`/`0xC011` ya queda completamente
explicada por dos unidades altas (`0x4000` + `0x8000`, 8 bytes), mientras que
las colas posteriores son una segunda capa heterogénea. En el inventario de
los 40 UNI normales:

| familia | records con cola | cola dominante | patrón repetido dominante |
|---|---:|---:|---|
| `0xC000` | 257 | 4 B (199), también 162 B (29) | `0c 01 00 00` ×162 |
| `0xC011` | 77 | 4 B (68) | `09 01 00 00` ×42 |

Los cuatro bytes repetidos no deben etiquetarse como cajas: no pasan por la
tabla de handlers de los nibbles bajos y aparecen después de las dos unidades
altas ya consumidas. Las colas de 162 bytes, en cambio, contienen secuencias
con estructura interna repetida (pares de parámetros y registros de longitud
variable), por lo que son candidatas a datos de recurso/animación anidada, no
a padding. El reporte reproducible es:

```bash
python3 scripts/report_extra_tails.py \
  /tmp/section10_inventory_current.json --flags 0xC000 0xC011 --top 12
```

Se intentó validar un representante alcanzable de Gato (`action 202`,
`anim155/seq5`, `0xC000`) con el lector exacto y ambas barras rellenadas. La
captura no llegó a arrancar porque el entorno perdió `/dev/uinput`, aunque el
módulo `uinput` seguía cargado; por tanto no se extrae ninguna conclusión
runtime de esta tentativa. Queda como siguiente captura cuando el dispositivo
virtual vuelva a estar disponible.

El inventario específico de Gato contiene 15 records `0xC000`: ocho de 12 B,
cinco de 8 B, uno de 16 B y un outlier de 92 B (`anim527/seq1/fid394`). El
outlier empieza con una unidad alta de 8 B y después presenta una secuencia
repetida de bloques de 4 B y grupos con forma de registro (`02 02 00 01 ...`),
por ejemplo:

```text
00 00 17 20 20 ec 01 00   # unidad alta mínima
0c 01 00 00 01 00 00 00   # inicio de cola
07 00 00 00 02 02 00 01 ...
```

La repetición de esos grupos, junto con la variación de sus campos finales,
es suficiente para descartar padding uniforme, pero no para fijar un stride
semántico: el consumidor `0x8C0C6338` interpreta registros variables y puede
introducir alineación propia. Por eso el ETL y el visor conservan el outlier
como una cola cruda segmentada, sin forzarlo a registros de cajas de 6 B.

## Fase 2 — Agrupar por familia

Prioridad inicial:

| Familia | Motivo | Prioridad |
|---------|--------|-----------|
| `0x8000`, `0x8011` | Ya contiene subbloques de colisión confirmados | Alta |
| `0x8034`, `0x8064` | Payloads medianos y estructurados | Alta |
| `0xC000`, `0xC011` | Bloques largos, posibles secuencias de efectos | Media |
| `0x0077`, `0x0020`, `0x0055` | Muy frecuentes; probablemente metadatos comunes | Media |

Para cada grupo registrar:

- longitudes posibles;
- primeros bytes y patrones repetidos;
- personajes y animaciones donde aparece;
- si está asociado a una animación de ataque, super, Germinal o efecto;
- candidatos de registros de seis bytes alineados.

## Fase 3 — Validar contra runtime

### Primera captura reproducible

Se limpió el entorno y se comprobó que el único listener `3263` pertenecía a
la instancia recién lanzada con `kofxi_4.state`. Con Gato activo en P1:

- el lector de Section 10 correlacionó cuatro registros del idle con
  `0030_000D.UNI`;
- un watchpoint en `P1+0x318` detuvo el escritor en `0x8C0830A4`;
- en ese punto `r0=0x21`, `r2=P1+0x314` y `r5=0x8CDA2BE0`, la base runtime de
  Section 10;
- después de retirar el watchpoint y ejecutar una sola instrucción, la memoria
  mostró `boxID=0x21` en `P1+0x318`.

La captura fue producida por C y el estado runtime indicó `action=95`. Es
evidencia del consumidor de la caja, pero todavía no separa con certeza act 94
de act 95 en la tabla de Section 4. D no disparó en una ventana de tres
segundos; se conserva como experimento inconcluso.

### Actualización: act 94 y act 97

Se corrigió el posicionamiento del probe: `posX` vive en `player+0x000`, no
en las direcciones globales usadas inicialmente. Con P1=820 y P2=835, la
captura pointblank produjo resultados reproducibles:

| Input | action runtime | fid | máscara | `boxID` escrito | destino |
|-------|----------------|-----|---------|-----------------|---------|
| C / `BTN_WEST` | 94 | 124 | `0x0E` | `0x21` | `P1+0x318` |
| D / `BTN_EAST` | 97 | 148 | `0x0C` | `0x21` | `P1+0x318` |

En ambos casos el PC fue `0x8C0830A4`, con `r2=P1+0x314` y el valor `0x21` en
`r0`; después de ejecutar una sola instrucción el byte quedó escrito en
memoria. Esto confirma dinámicamente las dos cajas extendidas de Gato. No
implica todavía que todas las ventanas de seis bytes sean cajas: las demás
familias siguen requiriendo clasificación por consumidor.

### Probe inicial mal clasificado: resultado inconcluso para `0x0034`

Se añadió `scripts/probe_gato_extra_runtime.py`, que usa paradas VBlank
determinísticas y registra `action`, `fid`, posiciones, `player+0x024/+0x054`,
los siete slots de caja y los cursores `+0x200/+0x208/+0x250/+0x3F8/+0x3FC`.
Con el motion `236236A` en la instancia actual, el runtime entró en
`action=204` y luego volvió a neutral; no alcanzó `action=206` dentro de la
ventana. La muestra confirma que el instrumento funciona, pero no permite
clasificar `0x0034`. En ese momento se buscaba erróneamente `206`; la
evidencia posterior demuestra que `action=204` ya era el super A correcto.

### Repetición controlada 2026-08-27

Con una sola instancia recién cargada desde `kofxi_4.state`, SDL asignó P1 al
pad lógico P1 y se ejecutó el probe con `236236A`, meter escrito a 336 y
posiciones `820/835`. La secuencia observada fue `action=0/1/4` durante el
motion y luego `action=204`, con `fid 181..187`; no apareció `action=206` ni
los animIDs 162/164/166/167. El probe terminó limpiamente y se cerraron
Flycast y ambos pads. El resultado contiene el super A real; sólo sigue siendo
inconcluso para `0x0034`, que pertenece a otros records.

Se hizo una segunda repetición con `BTN_WEST` (`236236C`). Esta vez el estado
entró en `action=330`, con `p200=0`, un estado no combatiente previamente
asociado a tag; no llegó a `action=206` ni a la familia de animaciones
`162/164/166/167`. Por
tanto tampoco es una muestra válida del payload `0x0034`: sólo demuestra que
esa combinación de pad/estado puede consumir la entrada como tag. El probe
ahora marca explícitamente esas muestras con
`probe_valid=false` y razón `noncombat-state`, para que no entren por
error en la matriz de decodificación.

### Intento runtime abortado por conflicto de GDB

En una preparación posterior, el launcher cargó visualmente el state pero el
binario informó `Gdb server exception: bind: Address already in use`. La
sesión fue descartada completa: no se conectó un probe, no se enviaron
inputs y sus lecturas no forman parte de la evidencia. Después de cerrarla,
`fuser 3263/tcp` y la lista de procesos no mostraron Flycast, GDB ni pads.
Antes del siguiente experimento hay que verificar el dueño del puerto justo
después de arrancar y abortar si el listener no pertenece a la instancia
recién creada.

### Primer runner combinado: captura no objetivo

El runner combinado (`scripts/run_gato_extra_probe.py`) se ejecutó con una
sola instancia, `kofxi_4.state`, P1 y `BTN_NORTH`. El listener perteneció al
PID recién creado, el state cargó y el probe registró el idle inicial
(`action=0`, `fid=7`, `p200!=0`). Después del motion la muestra pasó a
`action=308`, `fid=395/396`, `p200=0`; no apareció `action=206` ni una de las
animaciones 162/165/166/167. Es una reacción de combate/estado no objetivo,
no evidencia de tag ni del consumidor de `0x0034`. El wrapper cerró Flycast y
los dos pads automáticamente.

El probe fue corregido para separar `action=330` (estado no combatiente; tag sospechado)
de otros estados con `p200=0`, como `action=308` (puntero de jugador ausente
durante la reacción). Ambas muestras quedan fuera de la matriz, pero ya no se
les asigna la misma causa.

### Repetición con dummy fuera de rango

Se repitió el runner con `P1 x=820`, `P2 x=1400` y `BTN_WEST`. El movimiento
direccional sí fue recibido (P1 llegó aproximadamente a `x=797`), pero la
secuencia no cambió `action=0` ni produjo `action=206/207/208/209`; todos los
frames observados conservaron `probe_valid=true`. Esta captura descarta que
el dummy interrumpiera la acción, pero no valida el super: el input de C/QCF×2
no fue reconocido como una acción de Gato en ese state. El resultado queda
marcado como “input recibido, acción no ejecutada”, no como evidencia negativa
del formato `0x0034`.

La repetición posterior con 30 frames de asentamiento cambió el diagnóstico:
`236236C` sí fue reconocido y produjo `action=205`, con `fid 181–187`, mientras
P2 permanecía fuera de rango. No apareció `action=206`; por ello el motion no
debe clasificarse como fallido. La evidencia separa el despacho runtime de
205 del de 206; `205` es el super C real. El registro no se usa como muestra
del payload `0x0034` de 206.

Finalmente se repitió el mismo input en pointblank (`P1 x=820`, `P2 x=835`).
La secuencia no llegó a 206: pasó a `action=330` durante 40 muestras y luego
a `action=298`, con `p200=0`. La proximidad sí cambia el resultado respecto
del whiff a distancia, pero la captura por memoria no basta para afirmar que
330 sea exclusivamente tag; se conserva como estado no combatiente/acción
especial, separado de la evidencia de 205. No se eleva ninguna de estas dos
acciones a decoder de `0x0034`.

### Prueba del botón D a distancia: estado válido, acción no despachada

Se intentó repetir el runner con `BTN_EAST` (D), `P1 x=820`, `P2 x=1400` y
30 frames de asentamiento. La primera ejecución no es válida porque el
launcher recibió `--slot 5`, pero ese archivo no existe en el directorio de
estados; el log confirma que Flycast no cargó ningún state. Se descartó sin
usar sus lecturas.

La repetición con el estado existente `kofxi_4.state` sí cargó correctamente.
El probe observó `action=0`, `fid=7..6`, `probe_valid=true`, y el input
direccional fue consumido (la posición terminó cerca de `x=797`), pero el
botón D no produjo una transición a `action=206`/`207` ni a los animIDs
162/164/166/167. Los slots conservaron únicamente las cajas normales del
idle. Esto es otra muestra de **input recibido, acción no ejecutada**: no
aporta evidencia negativa sobre la estructura de `0x0034`, ni permite afirmar
que `BTN_EAST` sea el mapeo efectivo de D en esta configuración. El runner
cerró la única instancia y ambos pads; la comprobación posterior no mostró
listener en `3263` ni procesos residuales.

### Corrección: supers reales de Gato (`236236A`/`236236C`)

Con Gato en P1 y el dummy fuera de rango, `236236C` produjo
`action=205`, `anim=161` y la secuencia `fid=181..187`. La variante A se
confirmó después en pointblank: `236236A` produjo `action=204`, `anim=160` y
la misma secuencia final. En ambos casos la caja ofensiva aparece en
`fid=187` como `boxID=0x32` en slot 0, con máscara `0x0D`.

El record estático final es canónico: `anim160/seq6` y `anim161/seq6` tienen
`fid=187`, `boxID=0x32` y `xflags=0x8030`; no dependen de una ventana extra
oculta. Los extras de preparación de `action=204/205` son `0x8000` y, para
205, `0xC000`, pero no deben confundirse con la caja ofensiva del super. Esto
corrige los intentos anteriores que buscaban 206/207 como si fueran los
supers de Gato.

### Extra `0x8030` en el frame activo de los supers

El frame activo final de ambos supers contiene además un extra `0x8030` de
seis bytes, pero aquí sí existe simultáneamente una caja ofensiva canónica:

| Anim | Acción observada | `fid` | Extra | Caja canónica |
|------|------------------|------:|-------|---------------|
| 160 | 204 (`236236A`) | 187 | `00 04 0d 03 00 00` | `0x32`, slot 0 |
| 161 | 205 (`236236C`) | 187 | `00 01 0d 03 00 00` | `0x32`, slot 0 |

En Gato, el inventario completo tiene siete registros `0x8030`, cuatro de
ellos con una caja ofensiva canónica en el mismo record y tres sin ella. Los
payloads son específicos de Gato y también aparecen en acciones que no son
estos supers. La captura A/C confirma la caja canónica, pero no permite
atribuirle causalmente el extra; `0x8030` queda como familia mixta pendiente
de consumidor.

### Evidencia runtime previa reutilizable

El historial de depuración (`docs/plans/plan_debugging_runtime.md`, §§19.4,
19.5 y 19.9) contiene capturas que deben formar parte de esta matriz, en vez
de repetirlas como si fueran desconocidas:

- **Germinal, anim185/186:** `box_id=0` con `collision_half_w=64` durante el
  dash (`anim185/seq43`) y el mismo registro con `collision_half_w=0` en la
  conexión (`anim186/seq4`). El valor `0x00` es una codificación deliberada
  de caja inactiva para `box_id=0`: en el barrido global ocurre en 77,8 % de
  sus apariciones. El byte de tamaño fue leído en runtime durante la acción,
  así que no es padding ni corrupción; la semántica de la caja es una
  colisión/estado especial, no un nuevo formato de `extra`.
- **Shen, anim169/seq16:** el registro con `xflags=0x03A7`, `box_id=0` y
  `collision_half_w=128` fue leído 10/10 veces por `0x8C08304C` durante la
  reproducción real. Está confirmado como dato consumido por el motor; que
  represente específicamente invencibilidad sigue siendo hipótesis.
- **Segundo lector:** `0x8C082F3C` lee el campo `xflags` dentro de un bucle de
  subcampos, mientras `0x8C08304C` lee otros campos con un cursor diferente.
  Esto refuerza que `xflags` funciona como control empaquetado por nibbles y
  no como un ID plano de payload. Para familias como `0x03A7`/`0x03CC` hay
  que seguir la tabla de handlers antes de interpretar sus bytes como cajas.

Estas observaciones elevan Germinal a **confirmado para la codificación de
inactividad** y Shen seq16 a **candidato confirmado como dato runtime**, pero
no convierten automáticamente sus `xflags` en decodificadores de extras.

Para cada representante de una familia:

1. Cargar el personaje y la acción correspondiente.
2. Reproducir la acción en una ventana controlada.
3. Capturar el frame runtime y los punteros activos.
4. Armar watchpoints sobre:

   ```text
   player+0x314..player+0x39E   hitboxes y máscara
   player+0x024 / +0x054        movimiento o velocidad
   player+0x200                 cursor de animación
   player+0x208 / +0x250        cursores auxiliares
   player+0x3F8 / +0x3FC        cursores de script
   ```

5. Registrar PC, registros SH4, dirección de origen y valor escrito.

La familia se clasifica según el efecto observable:

| Cambio runtime | Clasificación |
|----------------|---------------|
| Escribe `boxID`, posición o tamaño en un slot | Hitbox |
| Cambia velocidad, desplazamiento o gravedad | Movimiento |
| Activa una entidad o tabla externa | Efecto/spawn/proyectil |
| Cambia sólo cursores o flags | Control de animación/script |
| No produce cambios observables | Padding, metadata o ruta no ejecutada |

## Fase 4 — Comparar entre personajes

### Primera comparación reproducible: Ash, Shen y Gato

Se añadió `scripts/compare_uni_extra_families.py`, que compara spans completos
de `record.extra` por SHA-256, longitud y `xflags`. Se ejecutó sobre
`0004_0000.UNI` (Ash), `0008_0002.UNI` (Shen) y `0030_000D.UNI` (Gato). El
resultado no interpreta los bytes; sólo mide si el payload exacto se comparte
entre archivos.

| Familia | Registros Ash/Shen/Gato | Payloads exactos compartidos por los 3 | Payloads exclusivos del conjunto |
|---------|--------------------------|-----------------------------------------|----------------------------------|
| `0x0034` | 12 / 12 / 15, todos de 6 B | 9 | 4, todos exclusivos de Gato |
| `0x8000` | 94 / 82 / 85 | 19 | 63 |
| `0x8034` | 19 / 19 / 28, todos de 10 B | 10 | 8 |
| `0x8064` | 57 / 56 / 56, casi todos de 12 B | 23 | 4 |
| `0xC000` | 6 / 6 / 15 | 2 | 10 |
| `0xC011` | 11 / 15 / 13 | 3 compartidos por los 3, 1 adicional Ash+Shen | 7 |

Los cuatro `0x0034` exclusivos de Gato son exactamente los ya correlacionados
con las acciones 206–209: `80 05 b6 0a 00 f8`, `00 fd 00 00 d0 f6`,
`c0 ff 00 02 00 f8` y `40 00 80 01 bc f8`. Esto fortalece la conclusión de
que esos seis bytes son parámetros específicos de las cuatro acciones, pero
no revela todavía si son desplazamiento, control de animación o efecto.

En cambio, `0x8064` tiene 23 payloads exactos compartidos por los tres UNI y
sólo cuatro exclusivos en el conjunto; `0x8034` tiene diez compartidos y ocho
exclusivos. Son mejores candidatos para buscar una gramática común del motor
que para añadir reglas especiales por personaje. `0x8000` presenta muchos más
payloads específicos y bloques largos en Gato, por lo que debe dividirse por
longitud y frontera antes de compararlo.

Esta comparación cumple el criterio estático de dos personajes/movimientos,
pero no el de consumidor runtime. Por ahora las familias quedan así:

- `0x0034`: contexto de super/Germinal confirmado para Ash; en Gato está
  correlacionado estáticamente con las acciones 206–209, que no son los
  supers `236236A/C` (204/205). Su semántica sigue pendiente.
- `0x8034` y `0x8064`: estructura común probable; consumidor pendiente.
- `0x8000`, `0xC000` y `0xC011`: familias mixtas; requieren segmentación y
  muestras runtime separadas para bloques cortos y largos.

La verificación estática se repitió sobre el inventario completo actual. El
modelo de anchos recuperado de la tabla de handlers predice exactamente los
584/584 registros de `0x0034` (seis bytes), 835/851 de `0x8034` (diez bytes) y
2229/2293 de `0x8064` (doce bytes). Para `0x8000`, la división observada es
47/44/50 bloques de cuatro bytes y 44/38/34 de ocho bytes en Ash/Shen/Gato,
además de cinco bloques largos exclusivos de Gato; esto confirma la frontera
base, pero no autoriza a tratar el bloque largo como una caja. Las discrepancias
restantes son precisamente los casos compuestos o de ancho variable que deben
seguir al consumidor runtime.

### Primera correlación runtime de `0x8034` en Gato: co-ocurrencia, no causalidad

El barrido controlado encontró una ruta reproducible adicional: el motion
`214214C` llevó a Gato a `action=197`. El cruce estático de esa acción es
`anim=144/seq=5`, `frame_id=29`, con el payload `0x8034` de diez bytes
`a4 03 00 0a 88 f6 09 03 00 40`. En ese mismo `fid=29`, el dump de los siete
slots mostró:

```text
slot 0: boxID=0x38 (attack), half_w=12, half_h=255
raw slot: 0c 00 0c 00 38 00 28 18 0c ff
mask: 0x08
```

La secuencia completa obliga a rebajar esa interpretación: `fid=202`, el frame
anterior, ya contiene canónicamente `boxID=0x38` en slot 0; `fid=203` y luego
`fid=29` lo conservan por herencia/sticky. Por tanto, el registro `0x8034`
co-ocurre con una caja alta/estrecha, pero esta captura **no demuestra** que la
materialice. El `0x8034` queda como `candidate` no renderizable, y el webapp
conserva la observación runtime junto con `causal_status=inherited-from-fid-202`.
La diferencia entre “aparece en el mismo frame” y “lo escribió este registro”
es ahora un criterio explícito de la matriz; hace falta un watchpoint o una
transición desde un frame limpio para elevar la familia.

La evidencia estática que sustenta la corrección es concreta: en `anim 144`,
`seq=3/fid=202` tiene `xflags=0xC000` y la definición canónica de slot 0 con
`boxID=0x38`; `seq=4/fid=203` no define cajas; `seq=5/fid=29` tiene el
`0x8034` y tampoco define slot 0. El dump runtime sigue exactamente ese orden,
por lo que no debe usarse esta ejecución como confirmación del consumidor de
`0x8034`.

La variante independiente `214214D` llevó a `action=191`, que tiene la misma
estructura: `anim=133/seq=3/fid=202` ya define canónicamente `boxID=0x38`, y
`anim=133/seq=5/fid=29` contiene otro `0x8034`
(`a4 03 00 0a 88 f6 04 03 00 40`) sin definir slot 0. Runtime volvió a
conservar `boxID=0x38` al llegar a `fid=29`. Esta repetición hace improbable
que la caja observada sea una materialización exclusiva del payload `0x8034`;
la hipótesis de control/parámetro gana peso, aunque aún requiere observar la
escritura exacta para cerrarla.

Se añadió `scripts/probe_gato_extra_reader.py` para observar el breakpoint
general del lector (`0x8C08304C`) y mapear su puntero fuente al record exacto.
Las ejecuciones del instrumento produjeron lecturas válidas de otros records
de Section 10, pero el breakpoint ralentiza el emulador y no llegó a observar
`anim144/seq5`; por ello `target_record_hits=0` se registra como “record no
observado”, no como evidencia de que `0x8034` no se consuma. En paralelo, el
probe normal reprodujo `action=197`, `fid=199..203→29`, confirmando que el
state sí alcanza la ruta; aún falta una captura del consumidor sin alterar
ese timing. El wrapper `scripts/run_gato_extra_reader.py` cierra la única
instancia y los pads al terminar.

#### Trazado del caller de transformación (2026-08-28)

Se añadió el modo `--probe-transform` al mismo runner y se repitió
`214214C` con ambas barras rellenadas. En `action=197` se observaron varias
entradas a `0x8C084142` (`r4` apuntando a estructuras de P1/P2 y de estados
auxiliares, con `r6` variando entre `0`, `2`, `0x3C` y `0x3E`), pero ninguna
entrada a `0x8C0840FA` dentro de la ventana de 60 paradas. Tampoco se observó
la lectura del record `anim144/seq5/fid29` con `0x8034`: el trace alcanzó un
`0x8000` de `anim144/seq1/fid200` y otros records de control.

El resultado es **inconcluso**, no negativo. Confirma que el caller pertenece
al flujo activo de transformación durante la pelea, pero no permite atribuirle
el `0x8034` ni afirmar que el helper se ejecute para ese record; los
breakpoints cambian el timing y la captura debe fijarse al cursor exacto del
record o a una transición de frame limpia.

#### Read-watch exacto del record `0x8034` (2026-08-28)

Para separar el problema de timing se añadió `--exact-read` al probe del
lector. El runner espera ahora la enumeración real de cada dispositivo en
`/proc/bus/input/devices`, además del socket, y confirmó `P1 -> joystick 0` y
`P2 -> joystick 1`. Con `214214C`, `refill_all` para ambos jugadores y un
watchpoint de lectura de dos bytes sobre el campo `xflags` del record objetivo,
se obtuvieron `20/20` paradas en `PC=0x8C08304C`, todas mapeadas a
`anim=144/seq=5/fid=29/xflags=0x8034`.

Esta captura es evidencia fuerte de que el lector visita exactamente el
record `0x8034` durante `action=197`, y no depende de inferirlo por proximidad
ni de una caja que permanezca por herencia. El watchpoint está colocado sobre
el `xflags`, no sobre cada subcampo posterior; por eso confirma la selección
del record, pero aún no prueba por sí solo qué handlers internos ni qué
consumidor posterior procesan sus diez bytes. Esa diferencia queda explícita
en la matriz de confianza.

#### Dispatch interno encadenado del `0x8034` (2026-08-28)

Se añadió `--trace-handlers`: después del primer read-watch exacto, retira el
watchpoint y arma los cuatro call-sites de dispatch, sin penalizar los frames
anteriores. En la repetición de `214214C`, el mismo cursor del record produjo:

```text
primary-call-1   handler=0x8C084E7C  cursor=0x8CDA8098
secondary-call-1 handler=0x8C083A70  cursor=0x8CDA8098
bytes: a4 03 00 0a 88 f6 09 03 00 40
```

El segundo handler coincide con la entrada recuperada para el nibble `3` y
escribe en la estructura auxiliar recibida por `r5`; el primer handler es la
entrada primaria de ancho cero. Por tanto, ahora sí está confirmado que el
record `0x8034` no sólo es visitado: sus rutas internas de dispatch se
ejecutan en runtime. Ninguno de esos dos stops muestra una escritura directa
en `player+0x314..+0x39E`, así que la familia sigue siendo `candidate` no
renderizable y la atribución final depende del consumidor posterior.

#### Comparación runtime con `0x8064` en el backdash (2026-08-28)

El probe se generalizó para seleccionar un `(anim, seq)` concreto y se aplicó
al representante alcanzable de Gato: `action=35` (backdash),
`anim=40/seq=0/fid=34`, `xflags=0x8064`. Con el mismo read-watch exacto y
`--trace-handlers`, el record fue leído en `PC=0x8C08304C` y luego produjo:

```text
primary-call-1   handler=0x8C084E96
secondary-call-1 handler=0x8C083C20
cursor           0x8CDA49D2
payload          00 f6 99 77 00 04 e0 f6 1d 01 00 00
```

`0x8C083C20` es el handler recuperado para el nibble `6`: consume cuatro
bytes y llama al transformador `0x8C0840FA` desde la estructura auxiliar. La
captura no mostró una escritura directa a la matriz de hitboxes. Esto da una
comparación runtime útil: `0x8034` despacha el nibble `3` (`0x8C083A70`) y
`0x8064` despacha el nibble `6` (`0x8C083C20`), pero ambos permanecen en la
ruta de status/transformación y no deben renderizarse como cajas rojas sin
una prueba del consumidor final.

#### Experimento inválido: secuencia de Sans-Culottes aplicada a Gato (2026-08-28)

Aquí se detectó un error de metodología: el probe y el UNI cargados son los
de Gato (`0030_000D.UNI`), mientras que Sans-Culottes es una mecánica de Ash.
El modo temporal `sequence-236236` envió `A -> B -> C -> D` y luego
`236236A`, pero no debe describirse como una activación de Sans-Culottes.
Con ambas barras rellenadas, el read-watch alcanzó el `action=206` propio del
contexto de Gato, `anim=162/seq=1/fid=29`, y el payload:

```text
80 05 b6 0a 00 f8
```

El dispatch del record produjo `primary-call-1 -> 0x8C084E7C` y
`secondary-call-1 -> 0x8C083A70`, esta última la entrada del nibble `3`, con
el cursor exacto del bloque. No apareció una escritura directa a
`player+0x314..+0x39E`; por tanto, la captura sigue siendo útil para el
formato `0x0034`, pero no prueba nada sobre Sans-Culottes de Ash ni sobre sus
acciones homónimas. La validación correcta de Ash se realizó después y queda
documentada en la sección siguiente.

La comparación estática explica por qué el número no basta: en Ash,
`action=206` apunta a `anim=154` (`seq=15/16`, `fid=476/477`) y sus records
extra son `0x8000` (`0e 02 00 40` y `05 03 00 40`); en Gato, el mismo número
apunta a `anim=162/seq=1/fid=29` y al `0x0034` mostrado arriba. Los action IDs
son índices locales al character UNI, no nombres globales de movimiento.
Por ello el experimento de Gato no puede validar ni refutar el Sans-Culottes
de Ash, aunque sí sirvió para cerrar el dispatch de `0x0034` en Gato.

En la misma captura, el `0x8000` de `anim133/seq2/fid=201` es
`0d 02 00 40`. Durante ese frame no cambian ni `pos_x` (`812`) ni
`vel_24/vel_54` (`0/0`), y no hay slot ofensivo activo; el desplazamiento
aparece recién después, al entrar en `fid=29` (`vel_24=26752`). Esta muestra
no prueba qué hace `0x8000`, pero sí descarta clasificar ese bloque concreto
como “velocidad” o como caja: debe permanecer como control/efecto desconocido
hasta capturar su consumidor.

El barrido estático complementario (`scripts/report_extra_static_correlation.py`)
refuerza la cautela: en Gato, `0x0034`, `0x8034` y `0x8064` tienen 0 registros
con una caja ofensiva canónica en el mismo record (15, 28 y 56 registros,
respectivamente). En cambio, `0x8000` tiene 20/85 y `0xC000` 7/15 con una caja
ofensiva canónica. Es una correlación, no una atribución causal, pero prioriza
los watchpoints: `0x8034` debe estudiarse como control/parametrización antes
de intentar dibujarlo como una caja roja.

Para preparar la validación en vivo se añadió
`scripts/report_extra_action_context.py`. En Gato, los representantes
alcanzables de `0x8034` aparecen en acciones 179/185, 190–193 y 196–200; los
de `0xC000` en 95, 160, 190, 191, 196, 197, 202 y 205. El cruce confirma
además que las cuatro acciones de `0x0034` sí son despachables (`type=1`):
206→anim162/seq1, 207→anim164/seq15, 208→anim166/seq11 y 209→anim167/seq13.
Así, el próximo probe debe usar una acción/animación observada directamente,
no sólo un nombre de movimiento inferido.

Como control adicional, la Sección 19 de Gato clasifica esas acciones como
`[0xA4]` para 206/207 y `[0x56, 0x79]` para 208/209 (los valores crudos son
`[164]` y `[86, 121]`). Es evidencia de que pertenecen a rutas de ataque y,
en 208/209, a una ruta con modificador/estado adicional; no es suficiente para
nombrarlas “Sans-Culottes” o “Germinal”. La matriz runtime debe registrar esa
categoría junto con el `action`, en vez de heredar etiquetas de Ash.

#### Validación correcta: Sans-Culottes de Ash (2026-08-28)

Se repitió el probe con `kofxi_2.state` (Ash P1 / Oswald P2),
`fs_extracted/0004_0000.UNI`, ambas barras rellenadas y el input directo
`236236A`. El registro objetivo coincidió en RAM:

```text
action local esperado: 206
anim=154 seq=15 fid=476 xflags=0x8000
extra: 0e 02 00 40
```

El read-watch filtrado a `0x8C08304C` confirmó la lectura del record de Ash,
y el dispatch posterior fue `primary-call-1 -> 0x8C084E7C` y
`secondary-call-1 -> 0x8C08394C`. Por tanto, esta captura sí pertenece a la
ruta de Ash y corrige la atribución equivocada de la prueba anterior.

El payload de cuatro bytes no es una caja roja por sí mismo: es una unidad de
la familia `0x8000`, cuyo handler alimenta la cola auxiliar de recursos/estado.
La coincidencia de `0x8000` en el contexto de Sans-Culottes queda confirmada,
pero su efecto visual o mecánico concreto todavía requiere seguir el objeto
consumido por esa cola.

Comparar los payloads por:

- bytes exactos;
- `xflags` y longitud;
- posición relativa dentro de Section 10;
- animación y categoría de acción;
- efecto producido en runtime.

Si un patrón es idéntico en muchos personajes y produce el mismo cambio, se
considera formato común del motor. Si sólo aparece en un personaje o en una
familia de movimientos, se considera payload específico hasta tener más
evidencia.

### Repetición válida de los supers reales de Gato (2026-08-27)

Se repitió el experimento con `kofxi_4.state`, Gato en P1, `P1=820` y el
dummy fuera de rango en `P2=1400`. La primera ejecución con `P2=835` no
despachó la acción y no debe usarse como evidencia negativa; al separar al
dummy, ambos comandos fueron reconocidos:

| Input | Acción | `fid` activo | Máscara | Slot/caja runtime |
|---|---:|---:|---:|---|
| `236236A` (`BTN_NORTH`) | 204 | 187 | `0x0D` | slot 0, `boxID=0x32` |
| `236236C` (`BTN_WEST`) | 205 | 187 | `0x0D` | slot 0, `boxID=0x32` |

Los bytes completos del slot 0 fueron, respectivamente,
`2a 00 3e 00 32 40 31 1c 12 ff` y
`2a 00 3e 00 32 40 32 18 12 ff`. Esto confirma que las cajas rojas de ambos
supers están presentes en runtime y que la correspondencia correcta es
`action 204 → anim 160` y `action 205 → anim 161`. No son los contextos
estáticos 206–209 ni una caja oculta proveniente de esos records.

El primer intento de esta tanda usó el slot 5, que no existe en el entorno
actual; Flycast informó que no cargó el state y la captura fue descartada.
Los slots disponibles se verificaron antes de repetir (`kofxi_4.state` es el
state reciente que contiene la escena). También se comprobó al finalizar que
no quedaran procesos Flycast, pads ni listener GDB.

### Control de instrumentación del dispatch (2026-08-27)

Se corrigió `scripts/probe_gato_handler_dispatch.py`: su rama de
`236236` estaba enviando por error `DOWN, DOWNLEFT, LEFT` (el motion de
`214214`). El probe ahora distingue correctamente las dos secuencias. También
se añadió un modo sincronizado por VBlank que prepara el motion sin
breakpoints y los instala justo antes del botón.

Las repeticiones actuales del dispatch siguen deteniéndose en el lector de la
escena idle (`action=0`, handler efectivo `0x8C084E96`, cursor en un buffer
runtime), sin capturar la transición a `action=204`. Esta captura queda como
**instrumentación inconclusa**: demuestra que el cursor observado no es una
dirección directa del UNI, pero no permite asignar semántica a ningún extra.
La reproducción A/C mediante `probe_gato_extra_runtime.py`, sin esos
breakpoints, sigue siendo la fuente de verdad para las cajas runtime.

En una repetición posterior, con el mismo state 4 y `refill_all`, la entrada
`236236A` sí produjo `action=204`, pero la traza sólo alcanzó la ruta
`primary-call-1` (`0x8C08336A`) y el handler `0x8C084E96`, leyendo el registro
de `anim=160`; esto confirma que el super es observable en el lector y que su
extra no es necesariamente una caja. La repetición siguiente arrancó en
`action=0` y no alcanzó el super, por lo que se descartó como muestra de
gameplay. El probe fue ampliado para armar los cuatro call sites
(`0x8C08333E`, `0x8C08336A`, `0x8C0833C4`, `0x8C08340A`); falta todavía una
captura estable de los handlers low-nibble durante A y C.

La repetición de `236236C` realizada después quedó únicamente en
`action=0`, aun con `refill_all`, y fue descartada. El state 4 no debe
considerarse determinista para este probe de dispatch: antes de atribuir un
handler a C hay que exigir `action=205` y validar el `fid` y la posición del
episodio. La muestra runtime independiente que sí confirmó C (`action=205`,
`fid=187`, `boxID=0x32`) continúa siendo la evidencia válida de su caja.

### Primera captura dinámica de los consumidores altos (2026-08-28)

Se corrigió además el step-over del probe de dispatch: después de un
breakpoint de software se retira temporalmente el breakpoint del call-site, se
ejecuta el `JSR` atrapado y se reinstala. Sin esto, el probe reentraba el mismo
`TRAPA` y ocultaba los siguientes puntos.

Con el modo `--probe-high`, una ejecución que sí alcanzó `action=204`
(`anim=160/seq=0/fid=181`, `xflags=0x4011`) observó esta cadena:

| punto | registros relevantes | lectura conservadora |
|---|---|---|
| `0x8C082408` (`0x4000`) | `r4=0x8C1905D0`, `r5=0x003A`, `r6=0`, `r7=0x00B0` | helper recibe la unidad alta y la encola |
| `0x8C0C6338` | `r4=0x003A`, `r5=0x8C196FA4`, `r6=2`, `r7=0x00B0` | drenaje/dispatcher de recurso |
| `0x8C0A2060` | `r4=0x0123`, `r5=0`, `r6=0x8C14BDC4`, `r7=0x54` | consumidor de recurso observado en el mismo episodio |

La primera y segunda filas son evidencia directa de que la unidad `0x4000`
del episodio llega a su consumidor. La tercera demuestra que la ruta del
consumidor `0x8000` también está activa durante la pelea, pero todavía no
prueba que ese registro concreto provenga del `0x8000` del frame de Gato: el
probe no alcanzó `0x8C082528` antes de ese consumo. Se conserva por ello como
**consumo runtime observado, atribución de origen pendiente**. Ninguno de los
stops escribió `player+0x314..+0x35A`; la caja ofensiva del super siguió
siendo la escritura canónica `boxID=0x32`.

La captura larga posterior consiguió la atribución directa que faltaba para
`0x8000`, aunque el record apareció durante `action=0` y no durante el super:
`anim=143/seq=1/fid=200/xflags=0x8000`. Se observó el dispatch primario y,
después, ambos puntos de la ruta alta:

| punto | registros relevantes |
|---|---|
| `0x8C082528` (`0x8000`) | `r4=0x8C190840`, `r5=0x40000212`, `r6=2`, `r7=0x8C19978C` |
| `0x8C0A2060` | `r4=0x40000212`, `r5=0x8C19978C`, `r6=0`, `r7=0x8C19978C` |

Esto enlaza un payload `0x8000` concreto con su consumidor y confirma que la
cola no es sólo una inferencia estática. La prueba sigue sin mostrar una
escritura de hitbox; el vínculo con `action=204/205` queda reservado para una
captura posterior del super que alcance ese mismo record.

La inspección estática de los primeros frames de esos supers muestra el caso
concreto que motivó la investigación: `anim160/seq0` contiene
`xflags=0x4011` y `2c 00 3a 00`, mientras `anim161/seq0` contiene el mismo
`xflags` y `28 00 3a 00`. El dispatch primario observado selecciona el índice
`1` (`0x8C084E96`), que con `r6=1` limpia el registro compacto de salida y
retorna ancho `0`. No hay base para renderizar ese payload como caja ni para
atribuirle una geometría ofensiva: queda documentado como **preparación/
limpieza de salida**, mientras que la unidad `0x4000` continúa su flujo hacia
la cola de recursos y `0x8C0C6338`; faltan sólo los campos semánticos del
recurso, no la identificación de su consumidor.

#### Repetición aislada de los supers con ambas barras (2026-08-28)

Se repitió el experimento desde una instancia nueva de Flycast, cargando el
state 4 y ejecutando `refill_all` para P1 y P2 antes de cada motion. La traza
sincronizada de `236236A` capturó ambos records del super dentro de
`action=204`:

| record | bytes observados | ruta alta | resultado |
|---|---|---|---|
| `anim160/seq0/fid181`, `xflags=0x4011` | `2c 00 3a 00 02 00 00 00` | `0x4000` | helper `0x8C082408` → consumidor `0x8C0C6338` |
| `anim160/seq1/fid182`, `xflags=0x8000` | `17 02 00 40 02 00 00 00` | `0x8000` | helper `0x8C082528` → consumidor `0x8C0A2060` |

Esto confirma directamente que el `0x8000` de la secuencia del super A no
es un dato huérfano del UNI: se procesa en runtime junto al `0x4000`. No se
observó una escritura adicional de hitbox ofensiva; la caja sigue siendo la
que aparece en la matriz canónica.

La repetición equivalente de `236236C` usó `BTN_WEST`, que es el mapeo C del
pad del proyecto, pero no alcanzó `action=205`; quedó en `action=0` y produjo
records auxiliares del state idle. Además, los daemons SDL enumeraron P2 como
joystick 0 y P1 como joystick 1 en esa ejecución. Por eso no se usa como
resultado negativo: queda pendiente repetir C fijando explícitamente el
puerto de P1 y exigiendo `action=205` antes de atribuir cualquier extra.

La repetición posterior corrigió precisamente esa condición: los wrappers
ahora esperan a que el socket/dispositivo de P1 exista antes de crear P2, y
SDL enumeró P1 como joystick 0 y P2 como joystick 1. Con ambas barras
rellenadas, `236236C` alcanzó `action=205` y produjo:

| record | bytes observados | ruta alta | resultado |
|---|---|---|---|
| `anim161/seq0/fid181`, `xflags=0x4011` | `28 00 3a 00 03 00 00 00` | `0x4000` | helper `0x8C082408` → consumidor `0x8C0C6338` |
| `anim161/seq1/fid182`, `xflags=0x8000` | `17 02 00 40 04 00 00 00` | `0x8000` | helper `0x8C082528` → consumidor `0x8C0A2060` |

Por tanto, A (`action=204`) y C (`action=205`) comparten la misma pareja de
unidades altas y ambos consumidores runtime. La diferencia observada en el
primer bloque es `2c 00 3a 00` frente a `28 00 3a 00`; en el segundo, el
payload conserva `17 02 00 40` y cambia el segundo `u16` (`02 00` frente a
`04 00`). Esos campos siguen siendo parámetros del recurso, no coordenadas
de una caja ofensiva.

Se añadió `scripts/probe_gato_super_box_writer.py`, que observa el mismo
destino `P1+0x318` usado por la correlación de act 94/97 y acepta sólo stops
con `action=204` o `205`; además registra `r5` (base temporal de Section 10)
y ejecuta la instrucción atrapada antes de leer el slot. La primera ejecución
del probe fue inconclusa porque el state recargó recursos después del input y
no hubo stop dentro de la ventana. Esto no es evidencia negativa: la muestra
debe repetirse cuando el episodio esté efectivamente en combate.

El probe normal usa ahora `refill_all`, la rutina validada que llena vida,
timer y los dos meters mediante escrituras de un solo byte, igual que
`refill.py`: `0x8C27CBDC` para P1 y `0x8C27CDD4` para P2. Es importante no
escribir un `u16`, porque el byte contiguo pertenece a otro campo del bloque
de equipo y puede invalidar la captura. Con este procedimiento se repitieron
A y C: ambos volvieron a producir `action=204/205`, `fid=187` y `boxID=0x32`.

## Fase 5 — Reglas de decodificación

Implementar cada formato en capas:

1. **Confirmado**: se convierte a hitbox runtime y se dibuja con su color real.
2. **Candidato**: se dibuja opcionalmente en amarillo y muestra offset/bytes.
3. **Desconocido**: se muestra sólo como hex, longitud y `xflags`.

Nunca interpretar cualquier ventana de seis bytes como una caja: primero hay
que respetar el marcador, la alineación y la cantidad de subregistros del
bloque.

## Fase 6 — Integración en el webapp

### Estado actual

La primera capa ya está implementada: `frames` conserva `extra_hex`,
`extra_offset` y `extra_len`; la API y el export estático los entregan, y el
visor los muestra bajo el checkbox `Extras UNI`. Esta capa es deliberadamente
cruda: no dibuja candidatos ni los incluye en startup/active/recovery.

La segunda capa quedó implementada para los dos casos Gato ya correlacionados:
`anim 92/seq 1` (act 94, C) y `anim 98/seq 1` (act 97, D). El ETL conserva una
lista `extra_candidates` con offset absoluto, bytes, confianza, fuente y
geometría medida en runtime. El visor tiene un toggle `Candidatas`; una entrada
`confirmed-runtime` se dibuja roja y las futuras entradas no confirmadas quedan
preparadas para dibujarse amarillas. Estas cajas siguen fuera de la lista
canónica `hitboxes` y, por tanto, fuera del cálculo de frame data.

La detección es intencionalmente exacta (personaje, animación, secuencia y
payload), no una búsqueda global de ventanas de seis bytes. Esto deja una
regresión cubierta por `test_confirmed_nested_extra_is_exposed_separately` y
mantiene visible la procedencia hasta que se descifre la gramática general.

La captura ampliada de act 97 (volcado de los 7 slots) mostró que el primer
subregistro sí se materializa en slot 0, mientras el segundo (`12 21 30 fe 24
14`, offset relativo `0x66`) no genera otra escritura de `boxID` ni ocupa un
slot en esa ejecución. Por ello se conserva como `candidate` no renderizable,
en vez de elevarlo a una segunda caja ofensiva.

La reconstrucción de prueba con Ash y Oswald verificó que `extra_len` coincide
con la cantidad de bytes de `extra_hex`. Se sincronizó `webapp/.venv` con
`uv sync --extra dev`; la colección detecta 40 tests y el subconjunto
`tests/test_frame_data.py -k extra` pasa completo (`5 passed`) y la suite
completa pasa `40 passed`. Durante esta verificación se corrigieron seeds
curados desactualizados de Ash para las acciones 206/207 y 103–105/129.
El runner de API usa un adaptador síncrono sobre `httpx.ASGITransport`, porque
el `TestClient` de Starlette/AnyIO de este entorno Python 3.14 no inicializa su
portal; las rutas sí se ejercitan por la interfaz ASGI real.

Como verificación reproducible, usando `webapp/.venv` (SQLAlchemy, FastAPI,
Pydantic, httpx y pytest) se ejecutó directamente `_extra_candidates` y su
cobertura pytest:
el caso de act 94 devuelve una entrada `confirmed-runtime` renderizable, y el
caso de act 97 devuelve esa entrada más la segunda como `candidate` con
`renderable=false`. Esto verifica el contrato de procedencia de ambos casos,
y la cobertura de los contratos de extras y de sus endpoints queda verde dentro
de los 40 tests; la única adaptación está en el transporte del cliente de
test, no en la semántica de las rutas.

También se añadió una migración aditiva en `db/session.py`: una DB existente
recibe `frames.extra_candidates_json` mediante `ALTER TABLE`, sin borrar ni
reconstruir los datos anteriores. Se verificó sobre una copia de la DB completa.

El visor expone:

- checkbox `Extras UNI` para el payload crudo;
- offset y longitud del bloque;
- `xflags` en hexadecimal;
- lista de candidatos decodificados;
- toggle separado para mostrar candidatos;
- etiqueta de confianza (`confirmado`, `candidato`, `desconocido`).

La implementación actual ya muestra `xflags` en hexadecimal en la cabecera del
frame, además del bloque crudo y la lista estructurada de candidatos.
También muestra la segmentación reproducible del payload: nibbles bajos,
`high-0x4000`, `high-0x8000` y cualquier `tail`, con offset relativo, tamaño y
bytes. Las unidades altas se etiquetan como recursos auxiliares; no se dibujan
ni se incorporan al cálculo de frame data.
Cuando existe una cadena `0x4000`, el visor aplica la condición recuperada del
segundo `u16` y separa las unidades adicionales como `high-0x4000-chain`.
Después de esa frontera, o en colas asociadas a `0x8000`, conserva los bytes
como `cola posterior candidata` sin asumir una semántica.
También etiqueta visualmente las tres formas con evidencia suficiente para
clasificar su frontera/consumidor (`0x8000` corto, `0x0020` de velocidad y
`0x0077` de 4 bytes); no asigna esa etiqueta a payloads que sólo coinciden por
longitud o por una ventana interna.

Los candidatos no entran en la lógica de startup/active/recovery ni en la
simulación de golpes hasta que runtime confirme su semántica.

## Criterio de finalización

Una familia se considera estudiada cuando:

- se conoce su frontera y longitud;
- existe al menos un ejemplo estático reproducible;
- se conoce su consumidor o efecto runtime;
- se ha comparado al menos entre dos personajes o movimientos;
- el webapp la muestra con el nivel de confianza correcto;
- hay una prueba o captura que evite regresiones.

### Matriz de estado actual (2026-08-28)

La siguiente tabla separa explícitamente los niveles de evidencia; conocer el
ancho del handler no equivale a conocer el efecto de gameplay.

| familia/unidad | frontera | consumidor o transformación | gameplay/caja | estado |
|---|---|---|---|---|
| nibble `3` | 2 B | escribe `u16<<8` en salida auxiliar | no es writer directo de cajas | handler confirmado |
| nibble `4` | 4 B | escribe valor fijo + escala en salida auxiliar | no es writer directo de cajas | handler confirmado |
| nibble `6` | 4 B | transformación vía `0x8C0840FA` | no es writer directo de cajas | handler confirmado |
| nibble `7` | 2 B | escribe salida `+0x40/+0x44` | no es writer directo de cajas | handler confirmado |
| `0x4000` | 4 B por unidad, con cadena posible | cola `0x8C217928` → `0x8C0C6338` | recurso/efecto, no caja directa | consumidor confirmado |
| `0x8000` | 4 B por unidad | cola `0x8C21795C` → `0x8C0A2060` | recurso/efecto, no caja directa | consumidor confirmado |
| `0x0034` | 6 B | dispatch observado en Gato | efecto/desplazamiento pendiente | frontera + dispatch |
| `0x8034` | 10 B dominante | nibbles `4+3` y unidad `0x8000` | no causalidad de caja demostrada | frontera + consumidores parciales |
| `0x8064` | 12 B dominante | nibbles `4+6` y unidad `0x8000` | no causalidad de caja demostrada | frontera + consumidores parciales |
| `0xC000`/`0xC011` | 8 B base + cola | dos unidades altas; cola posterior pendiente | efectos/recursos probables | runtime pendiente |
| subregistro de 6 B en Gato 94/97 | variable dentro de cola | writer `0x8C0830A4` → `player+0x318` | `boxID=0x21` confirmado | hitbox confirmada |

La única entrada que actualmente puede elevarse al cálculo/render de una caja
extra es el subregistro medido de Gato act 94/97. Las demás deben permanecer
como payload, estado o candidato no renderizable hasta que una captura vincule
el origen exacto con una escritura o un efecto observable.

## Cierre de sesión y pendientes (2026-08-28)

### Conclusiones que quedan cerradas

- `extra` no es sinónimo de hitbox. Section 10 mezcla parámetros de estado,
  transformaciones, recursos/efectos y colas anidadas.
- La frontera mínima se puede reconstruir con la tabla de handlers: tres
  nibbles bajos más unidades independientes de 4 B para `0x4000` y `0x8000`.
- `0x4000` y `0x8000` alimentan colas globales con consumidores distintos;
  ninguna de las rutas observadas escribe directamente la matriz de hitboxes.
- Los nibbles `3`, `4`, `6` y `7` tienen transformaciones de salida confirmadas
  por código. El visor las etiqueta como status/salida, no como cajas.
- La caja extendida de Gato act 94/97 sí está confirmada por el writer runtime
  (`0x8C0830A4`, `boxID=0x21`, `P1+0x318`) y es la única que se promueve a
  `confirmed-runtime` en el webapp.
- La validación de Sans-Culottes se hizo finalmente con Ash y su UNI correcto;
  la prueba anterior con Gato queda registrada como inválida para esa mecánica.
- Los rectángulos sospechosos de Gato 198, Ash 208 y Shen 217 tienen cajas
  canónicas grandes o `box_id=0`; sus extras no deben recibir geometría por
  inferencia visual.

### Pendientes para una próxima sesión

1. Restaurar el dispositivo `/dev/uinput` y repetir sólo las capturas dirigidas
   de `0xC000`/`0xC011` (por ejemplo Gato `action 202 → anim155/seq5`).
2. Capturar una escritura causal para un record `0x8034` y otro `0x8064`,
   partiendo de un frame limpio, para distinguir parametrización de herencia
   de cajas.
3. Seguir los consumidores posteriores de las colas largas de
   `0xC000`/`0xC011`, especialmente el outlier de Gato `anim527/seq1/fid394`.
4. Repetir runtime para los casos `box_id=0` de Ash/Gato/Shen y registrar
   `hitbox_active`, slot, PC y valor escrito antes de cambiar su clasificación.
5. Investigar los nibbles restantes (`2`, `5`, `8`, `9`, `A`, `B`, `E`, `F`)
   con la misma regla: primero frontera y escritura/efecto observado, después
   cualquier decoder del webapp. **Actualizado el 19-oct-2026:** el censo del
   corpus deja sólo **dos** nibbles sin semántica en uso, el `2` y el `5`; el
   `8`, `9`, `A`, `B`, `E` y `F` **no aparecen en ningún registro** de los 43
   ficheros, así que no hay trabajo pendiente para ellos (ver el censo abajo).

## Censo de los nibbles bajos en el corpus (19-oct-2026)

Recuento sobre los 43 UNI mapeados (todos los registros de Sec10, 23858
animaciones):

| nibble | registros que lo usan | personajes | ancho | semántica |
|---|---:|---:|---:|---|
| `1` | 20 388 | 43 | 0 B | handler vacío (reinicio) |
| `2` | 4 636 | 40 | 2 B | **pendiente** |
| `3` | 4 768 | 41 | 2 B | `u16` → salida fija 16.8 según subtipo |
| `4` | 5 751 | 40 | 4 B | 2 `u16` → salida fija + escala |
| `5` | 4 871 | 40 | 2 B | **pendiente** |
| `6` | 3 244 | 40 | 4 B | transformación relativa al actor |
| `7` | 143 040 | 40 | 2 B | `u16` → salida `+0x40/+0x44` |
| `0`, `8`, `9`, `A`, `B`, `C`, `D`, `E`, `F` | **0** | 0 | — | nunca aparecen |

Las combinaciones de nibble alto y bajo más frecuentes son `7:7` (70 479
registros), `1:1` (9 059), `6:4` (2 621), `2:0` (2 575), `5:5` (2 122) y `3:4`
(2 035) — esta última es la familia `0x0034` (6 B) que sí contiene el
subregistro de caja confirmado en Gato 94/97.

El trabajo que queda de este frente es, por tanto, **el nibble `2` (4 636
registros) y el `5` (4 871)**, más las familias de unidades altas
(`0x4000`/`0x8000`) y el resto de la tabla de estado. Los nibbles `8`, `9`,
`A`, `B`, `E` y `F` se pueden cerrar como «no usados en el corpus».

## Actualización (21-oct-2026): la tabla de los ocho nibbles, leída del guest

`scripts/describe_extra_nibbles.py` extrae del guest descompilado
(`build/recomp/games/kofxi/gen/kofxi_part_*.cpp`) los handlers de los nibbles
bajos y **a qué campo de la estructura auxiliar del actor escribe cada uno, y
con qué escala**. La tabla del runtime `0x8C12A7E0` tiene una entrada por
nibble:

| nibble | handler | escribe en `aux` | escala | lectura |
|---:|---|---|---|---|
| 1 | `0x8C0836E4` | limpia el grupo entero | — | reinicio del canal |
| 2 | `0x8C0839E8` | `+40` (eje 1) / `+44` (eje 2) | **cruda** | desplazamiento |
| 3 | `0x8C083A70` | `+40` / `+44` | `shll8` (×256) | 16.8 fijo |
| 4 | `0x8C083A9C` | `+24` y `+28` / `+32` y `+36` | `shll8` | dos campos con escala |
| 5 | `0x8C083B9C` | **`+32` (eje 1) / `+36` (eje 2)** | **`shll2` ×2 (×16)** | **desplazamiento en unidades de 16** |
| 6 | `0x8C083C20` | `+24` (1.º u16 `<<8`) y `+52` (2.º u16 `<<1`) | mixta | transformación relativa al actor |
| | | | | **cerrado el 21-oct-2026**: el nibble 6 lee **dos** u16 del cursor y escribe en **dos** campos del actor con escalas distintas. Ejemplo (Ralf, act 204 seq 17, extra `80 08 80 67`): 1.º u16 = 0x0880 = 2176 → `<<8` → `aux+24`; 2.º u16 = 0x6780 = 26496 → `<<1` → `aux+52`. Lo que el motor haga después con esos dos campos (la transformación «relativa al actor») **no** está medido: es el consumidor runtime que queda pendiente. |
| 7 | `0x8C083CF2` | `+40` / `+44` | cruda | salida de dos ejes |

**El nibble `5` queda cerrado**: escribe el u16 del cursor **multiplicado por
16** (`shll2` dos veces) en `aux+32` (eje 1) o `aux+36` (eje 2), y marca el flag
de eje en `aux+48`/`aux+49`. Es el **desplazamiento en unidades de 16**, un
campo hermano del que usa el nibble `2` (que escribe el valor crudo en
`aux+40`/`aux+44`).

El corpus lo respalda: los 21 valores distintos del nibble 5 son casi todos
múltiplos de 16 y leídos como s16 son negativos (`0xF600` = −2560, `0xFF00` =
−256, `0xFE00` = −512 …), o sea desplazamientos **hacia la izquierda** con la
escala ×16 ya aplicada. `scripts/describe_nibble5.py` hace el recuento.

**Con esto los ocho nibbles del censo tienen semántica** y el frente de los
extras de Sec10 queda cerrado en lo estático. Lo que queda es el **consumidor
runtime** del canal (qué lee `aux+32`/`aux+40` y cómo lo aplica al actor), que
es el mismo hueco que quedaba para el nibble 2.

**Cerrado también el consumidor runtime (21-oct-2026).** Con el observador de
lecturas (`KOFXI_UNI_READ_RANGE`) sobre el rango de salida del actor se ha
localizado el consumidor: la función `0x8C084142`. Resultado, en
[`extras-consumer-runtime-2026-10-21.md`](extras-consumer-runtime-2026-10-21.md):

- `aux` **es la estructura del actor** (`r5` en los handlers es el puntero del
  actor), así que la tabla de arriba se traduce a offsets del actor:
  `aux+24 → actor+0x18`, `aux+32 → actor+0x20`, `aux+40 → actor+0x28`,
  `aux+52 → actor+0x34`.
- Los displacements de los nibbles 2/3/7 (`actor+0x28`/`+0x2C`) se **suman a
  la posición x/y del actor** (×2, con el signo del sentido de movimiento) y se
  limpian.
- El valor `actor+0x18` (nibbles 4 y 6) va a un **acumulador 16.16** de
  posición (×2) y a `actor+0x5C`.
- El **nibble 6** escribe además un factor en `actor+0x34`; si el flag
  `actor+0x30` tiene el bit 1, ese valor se multiplica por el factor con un
  producto 16.16 × 16.16 (`0x8C0840FA`) antes de aplicarse. Ésa es la
  «transformación relativa al actor».

No se ejecutaron más pruebas runtime después de este cierre. El estado del
trabajo queda reproducible mediante los scripts listados abajo, el inventario
`/tmp/section10_inventory_current.json` y la suite local del webapp.

## Herramientas y archivos relacionados

- `scripts/inventory_uni_extras.py` — inventario estático global.
- `scripts/report_uni_extra_families.py` — agrupación por flags, longitud y
  hash exacto.
- `scripts/compare_uni_extra_families.py` — comparación de payloads completos
  entre personajes por hash, longitud y familia.
- `scripts/verify_xflags_handler_sizes.py` — verifica fronteras observadas
  contra los anchos de handlers recuperados del ejecutable.
- `scripts/describe_runtime_extra_handlers.py` — imprime el mapa de anchos por
  nibble, la terminación de `0x4000/0x8000` y separa la única semántica de
  handler confirmada de las pendientes.
- `scripts/report_high_unit_consumers.py` — resuelve las colas `0x4000/0x8000`,
  sus drenajes y los targets de consumidor desde el desensamblado SH-4.
- `scripts/describe_extra_fields.py` — mide variación por posición sin
  interpretar campos.
- `scripts/report_extra_subrecord_candidates.py` — inventario heurístico de
  subregistros de seis bytes, sin elevarlos a hitboxes.
- `scripts/report_extra_tails.py` — resume las colas posteriores al ancho de
  handler conocido, preservando sus repeticiones sin asignarles semántica.
- `scripts/report_extra_static_correlation.py` — compara extras con cajas
  ofensivas canónicas del mismo record, sin inferir causalidad.
- `scripts/probe_runtime_box_writer.py` — localiza escritores runtime de cajas.
- `scripts/probe_gato_super_box_writer.py` — cruza escrituras de `boxID` con
  `action=204/205` y registra el vínculo con Section 10 durante los supers.
- `scripts/probe_gato_handler_dispatch.py` — captura handlers low-nibble y,
  con `--probe-high`, los helpers/drenajes de las unidades altas.
- `scripts/run_gato_extra_probe.py` — lanza una única instancia aislada y
  ejecuta el probe sin competir por la conexión GDB.
- `src/pal_uni_parser.py` — parser de Section 10.
- `webapp/static/anims.html` — visor y overlay.
- `docs/research/runtime/hitbox-mapping.md` — correlaciones confirmadas.

## Corrección de frontera de registro (2026-10-19)

Una re-segmentación con el algoritmo **exacto** del runtime
(`scripts/resegment_sec10.py`, replica `uni_decode_animation`) muestra que la
frontera del parser del webapp no es sólo «heurística conservadora»: **se traga
registros completos**. Las 20744 animaciones mapeadas caen exactas en el fin de
tabla que marca la Sección 10, y 4479 (21.6%) tienen registros perdidos; 19926
registros reales desaparecen del parser (todos con `fid` válido en Sec11).

Consecuencias directas sobre este plan:

- Las «colas» largas de familias `0x8000`/`0x8001` **no son cola**: son los
  registros siguientes. El caso de Gato act 94 (anim 92) que este documento
  listaba como cuatro «subregistros» (`0c 21 21 12 0c 16`, `3f 01 20 14 10 16`,
  `3f 01 28 04 0e 0e`, `3f 02 11 04 22 14`) es en realidad un **registro propio**
  (`fid 124`, `cuerpo[6]=0x0f`, 4 cajas); el parser lo pierde por su byte +4.
- El lector `0x8000` **encadena**: `uni.c:4030-4037` cierra con
  `while (word & 0x8000)`. La nota «single four-byte unit» de
  `scripts/describe_runtime_extra_handlers.py` (y por tanto `payload_layout()`)
  era falsa: en Gato act 94 la cadena es de 8 B. **Corregido el 2026-10-19**,
  junto con la máscara del `0x4000`.
- El lector `0x4000` encadena con `value & 0x2000` (`uni.c:4028`), **no** con el
  byte alto `0xFF00` que anotaba la herramienta. Con `0xFF00` fallan 61
  animaciones y 53 se pasan del fin de tabla; con `0x2000` las 20744 caen
  exactas. `total_length(xflags)` sigue siendo una cota inferior sin payload.
  Los sidecars conservaron el reparto antiguo hasta que se regeneraron ese mismo
  día con el parser arreglado: el corpus mapeado pasa a 95.412 registros con
  payload, **0 colas sin atribuir y 0 truncados** (antes 269 colas y 42 truncados
  sólo en Ash). El ETL de la webapp también se reconstruyó con el parser nuevo.
- La regla de frontera vigente para el inventario debe ser la del runtime
  (anchuras por nibble + cadena `0x4000`/`0x8000`), no «hasta la firma».

**Aplicado el 2026-10-19:** `src/pal_uni_parser.py` ya camina los registros como
el runtime (`_decode_record`): el corpus pasa de 20744 → 23858 animaciones y de
134244 → 174015 registros, sin registros perdidos ni fantasma, y los `frame_id`
caen siempre dentro del pool de la Sec11. El barrido además se detiene ante el
relleno `0xFF` del último slot de 14 ficheros (no es un registro). Lo que este
documento llamaba «colas» largas, «subregistros» de 6 B y «anomalías de
longitud» son, con la frontera correcta, registros siguientes o bytes de handler
ya contados; el inventario de extras (`inventory_uni_extras.py`) hereda el
reparto nuevo al re-ejecutarlo.

Detalle, prueba runtime (Ralf `623+P` → `fid 230`) y auditoría completa en
[`docs/research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](../animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md).
