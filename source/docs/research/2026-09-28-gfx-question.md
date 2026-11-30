# La pregunta de gráficos: ¿el juego arma datos del TA? (2026-09-28)

> Continuación de `2026-09-28-api-surface.md`. Decide el plan del eje C:
> si el juego aporta parámetros de vértice o solo recursos/descriptores, eso
> decide si el HLE debe aceptar lotes de vértices además de la API de sprites.

## Respuesta parcial: el juego no accede directamente al TA

Hallazgos, todos sobre la imagen SH-4, con la partición de
`propagate_ps2_pairs.py` y excluyendo los pools de literales:

1. **Ninguna función de la banda de juego (`0x8C060000–0x8C0DFFFF`) usa
   directamente el mecanismo de envío al TA.** No hay escrituras a QACR
   (`0xFF000038/3C`) en el binario. La plataforma sí usa dos caminos: encola
   listas por ch2-DMA (`SB_C2DSTAT/SB_C2DST`, p. ej. `0x8C026278`) y, como se
   encontró después, emite parámetros por store queue desde `0x8C0275E0`.
2. **`pref` aparece en 45 funciones, todas de plataforma,** pero la mayoría
   son de matemática (la pila de matrices, `0x8C013188`, y compañía): ahí
   `pref` es un prefetch de caché, no una escritura al TA. La constante
   `0xE0000000` por sí sola no clasifica los usos encontrados: en
   `0x8C0135F0`, en cambio, aparece como palabra de control antes de vértices
   intermedios. La banda de juego tampoco contiene escrituras directas a las
   store queues.
3. **Las constantes "tipo TA" del juego son flags de gameplay.** Las familias
   `0x80800000/0x80800008/0x80802001` y los usos de `0x10000000`/`0x11000000`
   se leyeron a mano en `0x8C070BD8`, `0x8C071A00` y `0x8C060640`: son
   máscaras sobre campos de objetos del juego y pruebas de bits (`tst`) antes
   de llamar a otra función. `0x80802001` ni siquiera es una PCW válida (usa
   un bit reservado).
4. **La interfaz no se limita a recursos por handle.** La familia directa
   `0x8C012730`/`0x8C0125A2` gestiona handles y paletas, pero apareció además
   una ruta de lotes de vértices: `FUN_8c0932d8` transforma registros de
   `0x1C` bytes y llama indirectamente a `0x8C0135F0`; este helper de
   plataforma antepone una palabra de control y copia siete palabras de cada
   registro a un buffer de salida. Por tanto, la plataforma serializa/envía,
   mientras el juego sí aporta datos por vértice a través de esa interfaz.

## Lo que queda abierto

**Una ruta de lotes ya está conectada en runtime con una lista DMA activa de
la pelea, pero falta cubrir toda la escena.** Pueden existir además otras
rutas por:

- llamadas indirectas (`jsr @Rn` con Rn que no sale de un pool: tablas de
  funciones, callbacks de tareas, vtables como `*0x8C021ACC`), o
- datos: el juego deja descriptores (objetos o sprites) en estructuras que
  la plataforma recorre por su cuenta.

La evidencia establece que el juego entrega registros de 7 palabras (28
bytes) por vértice. Una muestra de pelea tiene cinco palabras que se decodifican
como floats y dos palabras enteras; sus valores encajan con una quad texturada.
La interpretación provisional es X/Y/Z, U/V, color base y color offset, pero
los dos últimos campos aún requieren confirmación. El helper
`0x8C0135F0` antepone el control y copia las siete palabras. Falta cubrir los
demás productores y auditar las otras listas y aliases DMA.

## Continuación del análisis estático (2026-09-28)

El callback indirecto usado dentro de `0x8C0941BC` sí pudo resolverse sin
modificar Ghidra: la carga literal en `0x8C0948A8` vale `0x8C0D130C`. Esa
función recibe punteros a datos temporales del lote y escribe tres componentes
de posición transformados usando valores de orientación/escala y tablas de
trigonometría; después `0x8C0941BC` copia ese resultado al registro de 0x1C
bytes y añade las otras palabras calculadas/copiadas antes de llamar a
`0x8C0135F0`. Esto apoya que el registro contiene datos geométricos procesados
por el juego, aunque todavía no asigna significado fiable a las otras cuatro
palabras. La captura runtime descrita abajo confirma que esta ruta se ejecuta
durante la pelea.

Los getters `0x8C023A36`/`0x8C023A6E` escriben un encabezado de 32 bytes en el
buffer activo, guardan el cursor en el contexto de plataforma y devuelven el
espacio después del encabezado. `0x8C023F3E` actualiza el cursor final. La
lectura estática no mostró dónde se publica ese buffer en
`node + 0x44/+0xE4`; la correlación runtime de abajo cierra ese enlace para
`node.list[0][2]`.

La comparación de los dos helpers también establece el estado bruto usado por
esta ruta: `0x8C0135F0` llama a `0x8C023F88` con `0x0210000E`; según el flag
elige el getter `0x8C023A36` o `0x8C023A6E`, y termina con
`0x8C023F3E`. En la captura de pelea (GDB, 2026-09-28) el flag fue `1`, y el
lote transformado recibido en `0x8C0135F0` fue `r4=0x8C00EC48`, `r5=4`,
`r6=1`, `r7=0x8C00EBD0`. Así queda una constante reproducible para el emisor
host, aunque `0x0210000E` todavía debe conservarse como estado opaco y no como
un enum con significado inventado.

### Confirmación dinámica de un lote y su escritor

En Flycast, con una copia temporal de `kofxi_2.state` y GDB, se detuvo una
llamada a `0x8C0135F0` durante la pelea: `r4=0x8C00EC48` (origen), `r5=4`
(vértices), `r6=1` (selección de getter) y `PR=0x8C0948CE`, que sitúa el
caller en `0x8C0948CA` dentro de `0x8C0941BC`. Tras el getter, el cursor era
`0xE0FBF2C0`. Un watchpoint de escritura en ese alias detuvo la CPU en
`0x8C01364A`, dentro del serializador de plataforma, con `r3=0xE0000000`.

Los 112 bytes de entrada se capturaron como cuatro registros de 28 bytes:

| Vértice | Palabras como `float` (0–4) | Palabra 5 | Palabra 6 |
|---:|---|---:|---:|
| 0 | `257, 0, 15, 0, 0` | `0xFFFFFFFF` | `0` |
| 1 | `257, 64, 15, 0, 0.5` | `0xFFFFFFFF` | `0` |
| 2 | `385, 0, 15, 1, 0` | `0xFFFFFFFF` | `0` |
| 3 | `385, 64, 15, 1, 0.5` | `0xFFFFFFFF` | `0` |

La secuencia de esquinas y UVs apoya la lectura provisional
`X, Y, Z, U, V, color, offset-color`; el volcado por sí solo no prueba la
semántica de las dos palabras enteras.

La correlación decisiva se capturó luego **en una sola ejecución**, también
desde una copia temporal del slot 2: tras el lote, `0x8C02894A` construyó el
nodo activo `0x8C14ABDC`. Su máscara de tipos era `0x1F`; la entrada de
`list=0, type=2` tenía puntero `0xE0FBF000` y longitud `0x5080`. El cursor de
salida `0xE0FBF2C0` cae dentro de ese rango, a `+0x2C0`; los cuatro registros
serializados ocupan `0x80` bytes y caben en la longitud. `gfx_frame_node_submit_lists`
consume precisamente los punteros/longitudes de esos campos, por lo que esta
ruta llega a una lista que la plataforma envía por ch2-DMA al TA. El watchpoint
en el alias cached `0x8CFBF2C0` no disparó porque la escritura se hizo por el
alias `0xE0...`; ese intento anterior no invalida la correlación. Las pruebas
usaron `XDG_DATA_HOME` bajo `/tmp`; el savestate original no se modificó.

## Qué tiene que pasar para cerrar la pregunta

En orden, del más barato al más caro:

1. **Contar las llamadas indirectas por banda** (script en `scripts/kofxi/`,
   sin Ghidra): `jsr @Rn` en juego contra plataforma. **Hecho; resultado abajo.**
2. **Conectar el lote del juego con la lista de salida:** hecho para una ruta
   activa de pelea, en Ghidra y en una misma sesión runtime: cursor de
   `0x8C0135F0` dentro del buffer `node.list[0][2]`, cuya longitud no nula
   consume `gfx_frame_node_submit_lists`. Sigue pendiente mapear otros
   productores y tipar con exactitud los siete campos.
3. **Confirmación runtime (flycast-gdb):** confirmada para esta ruta. Se capturó
   el caller de gameplay, la escritura del helper de plataforma y el nodo con
   puntero/longitud coincidentes. Los watchpoints sobre todos los escritores y
   aliases de las demás listas siguen pendientes.
4. **Escribir `docs/plans/plan-eje-c-graficos.md`:** ya existe; ahora debe
   reflejar la ruta a lista DMA confirmada y priorizar el tipado de campos y
   cobertura de productores restantes.

## Estado de la evidencia

| Afirmación | Confianza |
|---|---|
| En la ruta capturada, el juego entrega cuatro registros y la plataforma los serializa en `node.list[0][2]`, una lista consumida por el submitter DMA | H (misma sesión Flycast: argumentos del helper, cursor de salida y nodo con puntero/longitud que lo cubren; Ghidra confirma el consumidor) |
| Las constantes "tipo TA" del juego son flags | M (3 familias leídas a mano, no todas) |
| La API de recursos usa handles y paletas | M (Ghidra en `0x8C012730`/`0x8C0125A2`, varios callers) |
| El juego entrega registros de 7 palabras por vértice a `0x8C0135F0` | H para el caller capturado (`0x8C0941BC`): breakpoint runtime durante la pelea con puntero `0x8C00EC48`, cantidad 4 y flag 1; Ghidra confirma la estructura de 0x1C B |
| Los primeros cinco campos del ejemplo son X/Y/Z/U/V | H como interpretación de la muestra: los floats forman cuatro esquinas (257/385 × 0/64), Z=15 y UV 0..1 × 0..0.5; convención por confirmar en otros lotes |
| El serializador de plataforma escribe el lote en una lista del nodo DMA | H para la ruta capturada: `0x8C01364A` escribe el marcador en `0xE0FBF2C0`; en esa misma ejecución `node + 0x4C` es `0xE0FBF000`, length `0x5080`, type mask `0x1F`; `gfx_frame_node_submit_lists` consume esos campos |
| La ruta alternativa de `0x8C0932D8` también aporta a una lista del nodo DMA | H bajo activación temporal del modo: `0x8C0156EC` emitió 4 registros entre `0xE0FC0520–0xE0FC05A0`; el nodo activo en la misma secuencia tenía `list[0][2]=0xE0FBF000`, length `0x5300`, mask `0x1F`, que cubre todo ese intervalo |
| El juego escribe directamente palabras de protocolo TA | No observado: el caller de juego escribe registros de siete palabras en RAM; el serializador de plataforma añade el control en la lista DMA. Otras rutas aún pueden cambiar el alcance |

## Resultado del paso 1 (2026-09-28)

Añadido `scripts/kofxi/count_indirect_calls.py`. Recorre `jsr @Rn` dentro de
los intervalos aproximados entre entries del inventario de Ghidra y comprueba
si hay un `mov.l @(disp,PC),Rn` al mismo registro dentro de las 40 instrucciones
anteriores. Resultado en la imagen descifrada actual:

| Banda | `jsr @Rn` candidatos | Con `mov.l` reciente al mismo registro | Sin ese origen estático |
|---|---:|---:|---:|
| Juego (`0x8C060000–0x8C0DFFFF`) | 13 | 1 | 12 |
| Plataforma (`0x8C010000–0x8C05FFFF`) | 1 | 0 | 1 |

El único candidato del juego con carga reciente está en `0x8C0D26A0`; la carga
observada es `0x090001E2`, fuera del rango del código SH-4. No es evidencia de
un destino de código ni de que ese sitio sea gráfico. Los 12 restantes son
llamadas indirectas según el patrón de opcode, pero su destino puede venir de
una tabla, un argumento u otra carga que este conteo no resuelve.

**Conclusión del paso 1: inconcluso por sí solo.** El número bajo de candidatos
no demuestra que el dibujo se haga por datos: el análisis usa entries e
intervalos aproximados y no clasifica cada llamada. Los intervalos pueden
incluir pools de literales, así que los conteos no son una enumeración
certificada de callbacks. La evidencia de los pasos 2 y 3, registrada abajo,
es la que orienta la frontera HLE.

### Revisión de un candidato indirecto (2026-09-28)

La pasada inicial situó un `jsr @Rn` en `0x8C066474`, pero Ghidra no reconoce
esa dirección como instrucción dentro de una función; la inspección de bytes
muestra que el sitio real cercano es una secuencia de dispatch/inicialización
en `0x8C066440–0x8C06646A`. Sus destinos constantes incluyen
`0x8C091F22`, que reserva/inicializa un registro de 0x1C bytes,
`0x8C0A9CB8`, que limpia dos tablas de 32 entradas, y `0x8C0BEB70`, que libera
un recurso por callback. Esto clasifica esa secuencia como gestión de estado y
recursos, no como productor visual. También demuestra que los intervalos del
script pueden asignar una instrucción al bloque equivocado; antes de usar los
12 candidatos restantes hay que resolver cada sitio con límites de función y
destino real. No se obtuvo de este candidato evidencia nueva sobre el dibujo.

## Avance de lectura Ghidra del paso 2 (2026-09-28)

Consulta de solo lectura a `gfx_frame_node_submit_lists` (`0x8C0290A0`),
`gfx_ta_list_desc_init` (`0x8C044100`) y `gfx_dma_src_translate`
(`0x8C039DEA`), coherente con el levantamiento existente en `gfx.md`:

- El nodo que consume el planificador guarda una matriz de 5 listas por hasta
  5 tipos: punteros en `node + 0x44 + 0x14·l + 4·t` y longitudes en
  `node + 0xE4 + 0x14·l + 4·t`; `node + 0x184` indica qué tipos están
  presentes.
- La plataforma lee esos campos, traduce el puntero de origen
  (`gfx_dma_src_translate`) y construye un descriptor de transferencia con
  destino `0x10000000` (FIFO del TA), canal 2 y longitud. Después entrega el
  descriptor al planificador DMA.

Esto identifica el formato que **consume** la plataforma justo antes del DMA:
un nodo con punteros/longitudes por lista y tipo. El xref de escritura de
`0x8C14BDA8` lleva a `FUN_8c0299a0`; `0x8C02894A`, llamado desde
`0x8C027980`, llena los campos de buffer del nodo. Ambos están en plataforma.
El paso 2 encontró, además, el generador del camino store queue descrito abajo.

## Emisión de parámetros TA por la plataforma (2026-09-28)

La lectura Ghidra de `0x8C0275E0` (`FUN_8c0275e0`) encontró un escritor activo
de paquetes de 32 bytes. Para cada entrada habilitada escribe tres palabras
consecutivas a la dirección que apunta el cursor, ejecuta `pref` y avanza el
cursor 32 bytes. El desensamblado alrededor de `0x8C0276EE–0x8C0276FA` es:

```asm
mov.l r2,@r4
add   #4,r4
mov.l r12,@r4
add   #4,r4
mov.l r11,@r4
add   #4,r4
pref  @r4
```

En Flycast, cargando `kofxi_2.state` en un `XDG_DATA_HOME` temporal, el
breakpoint de ejecución se detuvo en `0x8C0276FA` durante la pelea con
`r4=0xE100000C`; el breakpoint anterior, en `0x8C0276EE`, mostró
`r4=0xE1000000`. Es la región de store queues del SH-4: el camino de plataforma
escribe datos en la cola y `pref` la envía. `MMUCR=0x00040001` (bit AT activo)
en ese instante; QACR leyó cero, pero con el MMU activo eso no identifica la
traducción de la cola. La entrada UTLB 17 (`PTEH=0xE1000300`,
`PTEL=0x100001BE`, página de 1 MiB) traduce `0xE1000000` a `0x10000000`, área
4 del bus PVR. La captura confirma que el emisor escribe hacia el TA durante
la pelea.

Los callers estáticos de este emisor están en plataforma: `0x8C027940` y un
destino de salto de tabla en `0x8C0118AA`. La cadena recorrida es:

```text
0x8C0117C8 → 0x8C011914 → 0x8C027940 → 0x8C0275E0
                                      └→ 0x8C027980 → 0x8C02894A
```

`0x8C02894A` prepara en el nodo los inicios y longitudes que luego consume
`gfx_frame_node_submit_lists`; todos esos escritores y consumidores están en
la banda de plataforma. Además de la API de recursos por handles, una ruta
activa del juego entrega registros de vértice a la plataforma, que los
serializa dentro de una lista publicada por el nodo. No se ha observado al
juego escribir encabezados/protocolo TA directamente; otros caminos siguen
por auditar.

Como comprobación adicional, durante la misma pelea se leyeron cinco fuentes
DMA (`0x8C126C60`, `0x8CFBE800`, `0x8CFBF000`, `0x8CFFF000`, `0x8CFFF800`), una
por tipo de lista. Watchpoints de escritura sobre sus inicios, armados antes de
reanudar el estado, no dispararon en 30 segundos. Es un resultado inconcluso:
no demuestra ausencia de otros escritores ni que se hayan cubierto todos los
buffers/aliases.

**Conclusión de trabajo: el emisor TA y el empaquetador final identificados
son de plataforma; un lote de cuatro vértices de gameplay llega a una lista
del nodo que consume el submitter DMA.** Esto confirma que el HLE debe aceptar
lotes además de handles/paletas. Faltan los siete campos, las demás rutas de
gameplay y la auditoría de escritores/aliases restantes. Ver
`docs/plans/plan-eje-c-graficos.md` para el plan revisado.

## Callers de la API y ciclo de recursos (2026-09-28)

Lectura adicional de callers y punteros de función constantes en Ghidra,
siempre sin modificar el programa:

- `FUN_8c0924b4` y `FUN_8c092788` recorren arreglos de registros con stride
  `0x1C`; manejan ramas según el nibble bajo del primer byte y llaman a
  `0x8C012730` en una de las ramas. Eso enlaza el recorrido de objetos de juego
  con la resolución de handles, aunque todavía no tipa el registro completo.
- `FUN_8c0d8cb8` consume una tabla de descriptores de textura con stride de 12
  bytes. Extrae dimensiones de 16 bits y palabras del descriptor, consulta el
  tamaño requerido en `0x8C012038`, reserva/reusa y registra el recurso vía
  `0x8C0119C0`/`0x8C012FA2`, y consulta el estado con `0x8C012F32`. Si falla,
  libera mediante `0x8C012F88`. La lectura no identificó todavía quién
  materializa los bytes de textura en el buffer asociado.
- `FUN_8c0de6c2` envía una actualización a `0x8C0125A2` con índice de paleta
  `param_2 << 4`, cantidad de 16 bits desde objeto `+0x16`, y datos desde una
  dirección calculada con objeto `+8`. Es evidencia de paletas actualizables
  por bloques de 16 entradas, no de vértices proporcionados por el juego.
- `FUN_8c0c86e4` y `FUN_8c088fa0` son otros callers de `0x8C0125A2`; el segundo
  calcula la longitud de datos desde un bloque y pasa un puntero que apunta al
  bloque más su cabecera de `0x10` bytes.

Esto estrecha la interfaz observable del juego a: tabla de descriptores de
texturas, handles de recursos, una cola de trabajos de recursos asociados a
objetos y actualizaciones de paleta. Esa cola no identifica el dibujo por
frame. El paso siguiente es seguir los escritores de las
tablas y el helper que llena el buffer de textura; luego una traza de Flycast
puede validar valores concretos de handle/formato/paleta. El seguimiento de
todos los buffers DMA permanece pendiente e independiente.

## Cola de recursos asociada a objetos (2026-09-28)

`0x8C0923EC` añade registros de tipo 2 con un índice de 16 bits y tres
argumentos de 32 bits; `FUN_8c08e598` los produce usando un cursor circular y
campos derivados de un objeto. Sin embargo, el consumidor `0x8C0924B4` revela
que esa cola gestiona recursos, no comandos de dibujo:

- Tipo 1: configura el handle actual (`0x8C01306A`/`0x8C01307C`) y llama a
  `0x8C0F3CAC`, que calcula offsets y prepara el recurso vía
  `0x8C024264`/`0x8C024208`.
- Tipo 2: llama a `0x8C012730`, que resuelve un descriptor por handle y
  consulta/espera el estado mediante `0x8C0126E0`/`0x8C02486E`.
- Al terminar, el consumidor atiende flags de limpieza y libera handles.

Por tanto, la cola confirma el ciclo de vida asíncrono de recursos de alto
nivel, pero **no** demuestra cómo se dibuja cada frame ni qué parámetros de
transformación recibe el emisor TA. Es independiente del productor de lotes
descrito abajo. La auditoría de buffers DMA permanece abierta.

## Productor de lotes de vértices hallado en el juego (2026-09-28)

Una revisión de los callers de `0x8C01306A`/`0x8C01307C` y de las referencias
del contador indirecto llevó a la ruta `0x8C092DEE → 0x8C0932D8 → 0x8C0135F0`:

- `0x8C092DEE` recorre una tabla de objetos de render. Para los registros cuyo
  tipo es 0, llama a `0x8C0932D8` con cuatro vértices en `objeto + 8`, además
  de un campo de estado en `+0x7C`.
- `0x8C0932D8` copia cada vértice de 7 palabras (`0x1C` bytes) a un buffer
  temporal. Modifica las dos primeras palabras según una transformación y
  preserva las otras cinco; luego llama con el buffer, el conteo y un flag al
  callback constante `0x8C0135F0`.
- `0x8C0135F0` copia los siete campos de cada vértice en el buffer activo y
  antepone `0xE0000000` a los vértices intermedios y `0xF0000000` al último
  del lote. El callback final es `0x8C023F3E`, que actualiza el puntero de
  salida.
- `0x8C0941BC` recorre registros de origen con stride `0x60`, construye cuatro
  registros de salida de `0x1C` bytes por elemento y llama a `0x8C0135F0` con
  el flag 1. Tiene callers en `0x8C068xxx`/`0x8C069xxx`, además de la familia
  de objetos de `0x8C0A7964`; por rango y uso, esto enlaza el camino de lotes
  con rutinas del juego. La captura runtime confirma que `0x8C0941BC` es uno
  de los callers ejecutados durante una pelea; no se ha probado aún el caller
  de `0x8C0932D8`.
- Otros callers del helper incluyen el dispatcher de objetos `0x8C092DEE`
  y la rutina de glifos `0x8C0F08A4`.

Esto es evidencia positiva de un formato intermedio de vértices proporcionado
por el juego, y corrige la lectura anterior que limitaba la API a handles.
No equivale aún a demostrar que el juego escriba encabezados/protocolo TA:
en la ruta seguida, la plataforma elige el encabezado y realiza la copia final.
La prioridad inmediata es tipar los 7 campos que `0x8C0941BC` construye desde
sus registros de origen y repetir el trazado con otros callers del helper.

### Registro de origen: handle y selector de estado

La lectura de `0x8C0941BC` permite tipar dos campos de su registro de origen
de stride `0x60`:

- En `+0`, lee un `ushort` y lo pasa a `0x8C01307C` antes de construir la quad.
  Esa función usa el handle como índice a una tabla de entradas de `0xC` bytes
  bajo el contexto activo (`ctx+0x28` apunta a la celda que contiene la tabla).
  De `entry+8` carga un puntero a un descriptor de dos words; copia
  `descriptor[0] & 0x3F` a los seis bits bajos de `ctx+8` y `descriptor[1]`
  a `ctx+0xC`. Por tanto `+0` es un handle de recurso gráfico que enlaza la
  quad con status/base de recurso. Los dos words se dejan opacos: su dirección
  y significado completos dependen del descriptor activo.
- En `+0x5C`, lee una palabra y compara con `0`, `0x2000`, `0x4000` y
  `0x6000`. Pasa el modo coincidente a `0x8C010516`, que actualiza el word de
  estado `ctx+8` con máscara `0x10009FFF` y OR del modo seleccionado. Esto
  confirma un selector de bits de estado por quad, pero no la semántica de
  cada combinación.

La ruta se comprobó en Flycast con el estado temporal de pelea: se detuvo en
`0x8C094314`, justo antes de llamar a `0x8C01307C`; `r4=1` era el handle leído
del registro. La entrada activa `table+0xC` apuntó a `0x8CF96958`, cuyo
descriptor contenía los words `0x00000024` y `0x100D6800`. Es una observación
de una sola ejecución/handle, no una tabla general de recursos. Con esto queda
cerrada la asociación registro de sprite → handle → descriptor de estado y la
frontera para que un HLE resuelva recursos; faltan los campos geométricos del
registro `0x60`, paleta/dimensiones y el significado de bits de estado.

### Segundo contexto del consumidor: callback del HUD

Ghidra muestra otro caller de `0x8C0941BC`: `FUN_8c0a7964`, desde el sitio
`0x8C0A8062`. El literal de `0x8C0A808C` apunta a `0x8C0941BC`. A su vez,
`FUN_8c0caee0` pasa `FUN_8c0a7964` al constructor de elementos en
`0x8C0CB1C8`; en esa misma función se crean elementos con etiquetas `TIMER`,
`HPBAR`, `POWBARS`, `READY` y `HitCombo`. La evidencia estática conecta así
este consumidor de registros de stride `0x60` con el ciclo de vida del HUD,
además de la ruta de pelea examinada dinámicamente.

`FUN_8c0a7964` prepara datos locales en la pila y llama a `0x8C0941BC` con
`r4 = SP+0x44`, `r5 = *(SP+0x3C)`, `r6 = 0`, `r7 = 0` en el sitio de llamada.
Todavía no se ha decodificado el prototipo real ni vinculado el valor de `r5`
con un registro completo de `0x60` bytes. Por ello no se debe asumir que el HUD
usa los mismos handles, formatos o valores que la quad capturada en la pelea.

La captura de Flycast cerró esa duda para este caller. En `0x8C0A8062`,
`r4=0x8C00ED10`, `r5=3`, `r6=r7=0`: `r4` apunta al lote local y `r5` es su
cantidad. En la entrada de `0x8C0941BC` se conservaron el mismo puntero y
cantidad. El buffer contenía exactamente `3 * 0x60` bytes; al pasar por el
callsite `0x8C094314`, antes de `0x8C01307C`, los handles de las tres entradas
fueron `1`, `1`, `3` (el registro del segundo argumento seguía apuntando a la
celda de contexto `0x8C13D7CC`). Así queda comprobado que el HUD usa la misma
ruta de resolución de handle que la pelea.

Valores brutos del primer registro HUD: `+0=1`, `+2=0x0101`, `+4=1004.0f`,
`+0x10=0x80`, `+0x12=0x40`, `+0x14=0x3E000000`, `+0x18=1.0f`,
`+0x1C=1.0f`, `+0x20=0x00800080`, `+0x24..+0x30=0xFFFFFFFF`,
`+0x44=64.0f`, `+0x48=64.0f`, `+0x5C=0x2000`. El segundo registro usa
handle `1` y modo `+0x5C=0`; el tercero, handle `3` y modo `0`. Son muestras
que ayudan a distinguir variantes del mismo layout, no una asignación completa
de semántica a esos offsets.

La tabla activa de handles y el descriptor se leyeron también en la misma
sesión runtime. La celda `0x8C13D7CC` contenía el contexto `0x8C13D6AC`; en
`ctx+0x28` estaba la celda `0x8C12B598`, que contenía la base de tabla
`0x8C359F04`. Las entradas de 12 bytes observadas fueron:

| Handle | `entry+0` | `entry+4` (raw) | `entry+8` descriptor | Descriptor (2 words) |
|---:|---:|---:|---:|---|
| 1 | `0x8CCD2520` | `0x40A00000` | `0x8CF96958` | `0x00000024`, `0x100D6800` |
| 3 | `0x8CCC2460` | `0x40A00000` | `0x8CF96988` | `0x00000024`, `0x000D8800` |

Los primeros punteros referencian regiones de bytes distintas. Se leyó su
contenido, pero no se identificó aún su formato. Tampoco se asigna significado
a `entry+4` ni a los words del descriptor. La inspección estática de
`0x8C023A36` y `0x8C023A6E` sí cierra un enlace: ambos getters escriben en la
cabecera de salida el contenido de `ctx+0xC` como word en `buffer+0x0C`; el
primero combina además `ctx+8` con una constante/máscara y el segundo copia
`ctx+8` directamente. Como `0x8C01307C` coloca `descriptor[1]` en `ctx+0xC`,
los valores observados `0x100D6800` y `0x000D8800` llegan a ese campo de la
cabecera en las respectivas rutas. Su interpretación gráfica sigue abierta.
El seguimiento de los getters a sus productores acota qué ocurre después: son
`0x8C0135F0` y `0x8C0156EC`. Cada ruta obtiene el cursor después de reservar o
escribir una cabecera de 32 bytes; luego escribe paquetes de vértices y
publica el cursor mediante sus rutinas de cierre. La lista resultante se
presenta después por DMA. No aparece aquí un consumidor software que
interprete individualmente `buffer+0x0C`: la palabra forma parte de los bytes
de cabecera enviados en la lista. Esto favorece clasificarla como palabra del
flujo gráfico/TA, pero no demuestra su subcampo ni permite equipararla a una
dirección de textura. El siguiente paso es remontar quién inicializa los
records de recurso de 0x18 bytes y contrastar su contenido con los assets;
para asignar semántica al word hacen falta esos datos o una decodificación
demostrable del formato de cabecera.

### Cadena runtime de alta del recurso (arranque en frío)

En un boot frío instrumentado se vigiló la tabla antes de cargar un savestate.
El pool de entradas `0x8C359F04` estaba inicialmente en cero. La rutina
`0x8C0129C0` escribe tres words en cada entrada; Ghidra la muestra como tres
stores desde registros. En la llamada del juego desde `FUN_8c0a611c`
(`PR=0x8C0A620A`), se capturó primero el handle `1`:
`entry=0x8C359F10`, origen `0x8CCD3520`, word intermedio `0x40800000` y valor
inicial `entry+8=12`. La llamada siguiente escribió el handle `3` en
`0x8C359F28`, con origen `0x8CCC3460`, el mismo word intermedio y valor inicial
`entry+8=14`. Se ejecutó el store tras cada parada del watchpoint y se
confirmaron los 12 bytes escritos. Por tanto, esos valores `12` y `14` son
estados iniciales de `entry+8`, no los punteros a descriptor observados en la
pelea.

Después, el registro de recursos de plataforma `0x8C012FA2` pasó por
`0x8C012EBE`. Ghidra muestra que esta última rutina sustituye `entry+8` por
`resource_index * 0x18 + descriptor_array_base`. Los watchpoints capturaron
los stores a las entradas de los handles `1` y `3`; se avanzó una instrucción
y se confirmó que quedaron enlazadas respectivamente a `0x8CF96958` y
`0x8CF96988`. En la misma ejecución, el word de base de descriptores en
`0x8C13DA4C` valía `0x8CF96820`: los dos punteros son los registros de índice
13 y 15 (stride `0x18`) de esa base. Sus primeros dos words runtime fueron
`[0x24, 0x100D6800]` y `[0x24, 0x000D8800]`, los mismos que se habían leído en
la sesión de pelea. Así queda comprobada la cadena: la rutina de juego publica
una entrada con un valor inicial; la plataforma resuelve/crea el recurso y
reemplaza `entry+8` por un puntero a su registro de 0x18 bytes; el consumidor
`0x8C01307C` toma de ese registro los dos words que incorpora al estado de
salida. El significado de esos words aún permanece abierto.

El backtrace del alta incluyó `0x8C012FA2` y un caller en `0x8C0F3988`; ese
sitio ejecuta un `jsr @Rn` cuyo literal en `0x8C0F3A70` resuelve a
`0x8C012FA2`. Ghidra no tiene creada una función en `0x8C0F3988`, así que su
papel se deja sin nombre. Los xrefs estáticos de `0x8C012FA2` incluyen además
`0x8C0D8CB8`, el cargador de metadatos de texturas ya documentado. La lectura
siguiente debe remontar cómo esos records de 0x18 bytes se llenan desde las
entradas de recursos y sus datos de origen; no hace falta buscar un lector
software posterior de `buffer+0x0C`, pues se envía como parte de la cabecera.

La misma ejecución se siguió hasta la emisión y preparación de listas. Desde
`0x8C0941BC`, el helper `0x8C0135F0` recibió `r4=0x8C00EC48`, `r5=4`, `r6=1`
(`PR=0x8C0948CE`). Los cuatro vértices fueron:
`(257,64,15.01,0,0.5)`, `(257,128,15.01,0,1)`,
`(385,64,15.01,1,0.5)`, `(385,128,15.01,1,1)`; cada uno llevaba además las
palabras `0xFFFFFFFF, 0`. Al publicar el cursor, `0x8C023F3E` recibió
`0xE0FBF480`.

En la llamada siguiente a `0x8C02894A`, el contexto activo referenciaba para el
tipo de lista `2` el intervalo `[0xE0FBF000, 0xE0FC42E0)`, longitud `0x52E0`.
El cursor HUD queda dentro de ese rango en `+0x480`. La tabla de descriptores
DMA se construye desde esos inicios/finales y el submitter ya está identificado
como consumidor de esas listas. Esto confirma en runtime que el lote HUD llega
a la lista de tipo 2 que prepara la plataforma para submit; no es una inferencia
basada solo en la forma del buffer. Las direcciones pertenecen a esta ejecución
y pueden variar entre frames/boots.

### Comparación estática de otros productores (2026-09-28)

La lectura de `0x8C0F08A4` (rutina de glifos) añade una comparación útil del
mismo contrato de 28 bytes. Construye coordenadas/UV y escribe explícitamente
en `+0x14` el byte alfa desplazado a los bits altos combinado con una palabra
de color de 24 bits. Esto identifica `+0x14` como color empaquetado con
confianza alta. En `+0x18` copia otra palabra de cada esquina, sin operación
que permita llamarla offset-color todavía; el nombre queda sin resolver.
Después llama a `0x8C0135F0` con cuatro registros.

`0x8C0932D8` tiene dos ramas para un mismo lote de origen. La rama de
`0x8C093484` entrega `r4 = stack + 4`, `r5 = count`, `r6 = estado` al callback
de `0x8C0135F0`; transforma las dos primeras palabras del registro y preserva
las cinco restantes. La otra rama (`0x8C0933BE`) llama a `0x8C0156EC`, una
ruta de plataforma distinta, pasando el mismo buffer temporal, cantidad y el
estado local de `+0x7C` como selector.

El cuerpo de `0x8C0156EC` permite precisar esa diferencia estáticamente:
consulta estado del contexto, elige `0x8C023A36` o `0x8C023A6E` según el
selector, y recibe de ese getter el cursor después del encabezado de 32 bytes.
Si el estado permite emitir, recorre los registros de entrada y escribe
paquetes de 32 bytes hacia atrás con `pref @r1`; el último paquete usa una
palabra distinta de terminación. Es una escritura por store queue hecha por
plataforma, separada del serializador `0x8C0135F0`; en este punto, antes de la
captura dinámica que sigue, aún faltaba saber si el buffer de destino se
publicaba en una lista DMA.

Por tanto, `0x8C0135F0` no cubre por sí solo todos los modos del productor
`0x8C0932D8`: una rama ya estática usa la salida de listas DMA que capturamos
antes; la otra termina en el escritor de store queue `0x8C0156EC`.

### Activación y confirmación dinámica de la rama store queue (2026-09-28)

La condición que elige las dos ramas no es el campo de objeto `+0x7C`: es el
byte global `0x8C12B080` (`*PTR_DAT_8c093314`). Con valor cero,
`0x8C0932D8` llama a `0x8C0135F0`; con valor no cero llama a `0x8C0156EC` y
le pasa aparte `objeto+0x7C` como selector.

El bit que conmuta ese modo ya se puede expresar como código lógico de entrada.
`FUN_8c020d9a` obtiene un registro de entrada de 12 bytes por puerto desde
`0x8C134AE0 + puerto*0xC`; `FUN_8c06037c` examina sus seis bytes de códigos
en `+2..+7` y los convierte a bitsets con base `0x8C18929C`:
`bitset[code >> 5] |= 1 << (code & 31)`. Para `code=0xC8`, el grupo es
`0xC0..0xDF`, cuyo word está en `0x8C1892B4` (`0x8C18929C + 6*4`), y el bit
es `1 << 8 = 0x100`. `FUN_8c0880f8` conmuta `0x8C12B080` cuando ve justamente
ese bit.

La cadena estática de captura ahora se sigue un paso más: el sondeo de cuatro
puertos en `0x8C020E00` llama indirectamente a tres servicios (tabla por puerto,
estado del dispositivo y datos de configuración), exige el bit `0x40` de
estado, un byte de tipo `8` en `record+4`, y luego copia seis bytes desde el
bloque devuelto por el servicio de configuración a `0x8C134AE0+puerto*0xC`
(`FUN_8c020c60`). `FUN_8c06037c` recibe esos códigos ya traducidos y los
convierte en bitsets. Así que `0xC8` es un código lógico en una frontera de
servicio de plataforma; el análisis del ejecutable no demuestra qué botón
físico/configurable lo produce, ni cuál de los seis slots lo contiene.

La tabla de servicios por puerto está en `0x8C147688` con stride `0x78`
(`FUN_8c050510`), y el sondeo recorre 4 entradas. No se ha podido asignar
semántica fiable a los offsets de esos registros ni seguir el callback de
configuración hasta el periférico, por lo que no se debe etiquetar `0xC8` como
un botón concreto. La dependencia concluyente que sí queda es: plataforma
produce seis códigos por puerto → el juego agrega bitsets → el juego interpreta
el código `0xC8` para conmutar el modo alternativo.

### Recuento estático de llamadas indirectas por banda

Se reanudó el paso barato del plan con `scripts/kofxi/count_indirect_calls.py`.
Sobre la imagen y el inventario de funciones actuales cuenta instrucciones
`jsr @Rn`: 13 en la banda juego (`0x8C060000–0x8C0E0000`), 1 en plataforma
(`0x8C010000–0x8C060000`) y 886 en otras bandas. Solo 2 sitios quedan asociados
a un `mov.l @(disp,PC),Rn` reciente (ventana de 40 bytes): uno en juego y uno
en “other”; ninguno en plataforma. Esto no identifica por sí mismo callbacks ni
resuelve vtables: los literales pueden estar separados por más de 40 bytes,
los punteros pueden venir de memoria/registro y los pools pueden contar como
instrucciones. Se toma como inventario de candidatos, no como prueba de que la
banda “other” sea lógica de juego.

### Revisión estática del publicador de listas

La lectura de `FUN_8c02894a` confirma que el nodo publica cinco listas (`0..4`)
por frame. Por cada lista calcula inicio y longitud desde tablas indexadas por
el frame y el tipo de lista, ejecuta `FUN_8c028860` para ciertos casos, y puede
anteponer un bloque de 32 bytes mediante `pref`. En la ruta de envío normal,
cada descriptor de TA se crea con longitud, inicio traducido por
`gfx_dma_src_translate` y flags; si la lista seleccionada es el límite activo,
le instala callback y número de lista antes de enviar. Esto hace de
`FUN_8c02894a`/`FUN_8c027980` el punto práctico para asociar capturas futuras
con las cinco fuentes, pero los literales de las listas DMA fijas no tienen
xrefs estáticos y cuatro buffers no quedaron identificados por direcciones
estáticas. Los watchpoints previos de sus inicios no dispararon en 30 s, lo
cual sigue siendo inconcluso.

### Callback gráfico indirecto resuelto

Entre los candidatos de la banda de juego, `FUN_8c0d1a12` construye en stack
cuatro registros de esquina a partir de un objeto (`x/y`, ancho/alto, campos
de color/estado) y llama al callback `PTR_FUN_8c0d1ba8`. El literal en
`0x8C0D1BB8` vale `0x8C014D2C`, dentro de la banda de plataforma. Esa función
recibe la dirección de los registros y la cantidad, obtiene el cursor del
contexto gráfico y copia los registros a la salida activa; avanza el cursor
por paquetes. El callback anterior de la misma familia (`0x8C014CD8`) decide
un estado de salida: selecciona entre las palabras constantes `0x02100002` y
`0x00080002`, las pasa a `0x8C023F88` para actualizar el contexto de TA y
obtiene el cursor mediante `0x8C0239D8` o `0x8C023A0A`. El contexto usado por
`0x8C014D2C` contiene marcadores `0xE0000000`/`0xF0000000` y una referencia a
la celda de cursor `0x8C13DA38`. `0x8C014D06` cierra el estado y publica el
cursor mediante `0x8C023F3E`. Por tanto ya hay una frontera concreta de
geometría más estado TA/material compartido; el significado de las dos palabras
de estado y de los campos del lote no está tipado aún. No es evidencia de que
el juego escriba formato TA: los helpers que fijan estado, transforman/copian
el lote y actualizan el cursor están en la plataforma.

El total de 13 `jsr @Rn` de la banda juego incluye al menos un salto de tabla
(`FUN_8c062e20`, selector indexado) que el decodificador cuenta como llamada;
por ello tampoco es un conteo exacto de callbacks. El `jsr` de `FUN_8c0d1a12`
resuelto a `0x8C014D2C` es evidencia más útil que los totales agregados.

El mismo destino aparece en tres productores más: `FUN_8c0e1d52` emite grupos
de 5, 3 o 4 vértices según su rama; `FUN_8c0dff4c` emite cuatro esquinas; y
`FUN_8c0e22b8` arma otro grupo de cuatro. Sus literales apuntan a
`0x8C014D2C` (emisión/copia), con preparación y cierre por `0x8C014CD8` y
`0x8C014D06`. Esto confirma que el callback plataforma sirve a varias familias
de geometría del juego y no solo a un objeto aislado; los campos de material,
textura y prioridad aún requieren trazado.

Para probar la segunda rama sin alterar el savestate se escribió temporalmente
`1` en `0x8C12B080` con GDB, en una copia aislada del slot 2. La secuencia
capturada fue:

1. `0x8C0932D8` vio el flag forzado a 1.
2. `0x8C0156EC` recibió `r4=0x8C00EE98`, `r5=4`, `r6=1`.
3. El getter devolvió el cursor `0xE0FC0520`, inmediatamente después de un
   encabezado de 32 bytes. En `0x8C01576A`, antes de `pref`, `r1` apuntaba a
   ese mismo alias; los 32 bytes correspondientes aparecían en RAM cached
   `0x8CFC0520`.
4. Al retorno del finalizador, el cursor era `0xE0FC05A0`: cuatro paquetes de
   32 bytes ocuparon `[0xE0FC0520, 0xE0FC05A0)`.
5. En el siguiente `0x8C02894A`, dentro de la misma ejecución, el nodo activo
   `0x8C14AE0C` tenía máscara `0x1F`, `node+0x4C = 0xE0FBF000` y
   `node+0xEC = 0x5300` para `list[0][2]`. El intervalo escrito queda dentro
   del rango publicado: `0xE0FBF000 + 0x5300 = 0xE0FC4300`.

Así queda confirmada la ruta alternativa hasta la misma lista de nodo que
consume el submitter DMA: el juego aporta registros; el código de plataforma
los convierte con store queue en el buffer de lista. Esta ejecución necesitó
forzar el flag global; el análisis estático ya localiza el disparador lógico
como entrada `0xC8`, pero falta asociarlo con un control físico/configurable y
observarlo activarse espontáneamente.

El conjunto analizado ahora demuestra múltiples productores de registros,
una rama serializada a lista DMA y otra que escribe por store queue en la misma
lista. La segunda se ejecutó en el slot de pelea con el flag forzado; falta
observar ese modo activado por su entrada normal y auditar todos los objetos
visibles.

La prueba dinámica se intentó con el slot 2 copiado a un `XDG_DATA_HOME`
temporal. En esa sesión se observó `0x8C0941BC` con `r4=0x8C00ED10`, `r5=3` y
`r6=0`, confirmando que hay lotes de tres registros además del ejemplo de
cuatro. En un intento posterior no se alcanzó la rama alternativa de forma
natural; la sección anterior documenta su activación temporal y la
correlación en runtime. Al cerrar la primera instancia temporal Flycast
reportó SIGSEGV durante la salida (`invalid access to 0x18`); el proceso
terminó y el savestate original quedó intacto.
# Confirmación runtime de los campos del record (2026-09-28)

En una copia temporal del savestate de pelea (`XDG_DATA_HOME` bajo `/tmp`),
se leyeron los records enlazados a los handles 1 y 3 y los objetos señalados
por `record+0x0C`:

| Handle | Record | Words `+0/+4/+8` | Objeto | Campos del objeto |
|---:|---:|---|---:|---|
| 1 | `0x8CF96958` | `0x24`, `0x100D6800`, `0xFFFFFFFF` | `0x8CF83188` | `+0x10=128`, `+0x14=128`, `+0x1C=0x24`, `+0x20=0x006B4000` |
| 3 | `0x8CF96988` | `0x24`, `0x000D8800`, `0xFFFFFFFF` | `0x8CF831D8` | `+0x10=128`, `+0x14=128`, `+0x1C=0x24`, `+0x20=0x006C4000` |

Esto confirma que ambos objetos tienen dimensiones 128×128 y que
`FUN_8c0243b6` produce el word `0x24` desde los tamaños normalizados
`+0x10/+0x14`. El segundo word difiere entre handles y depende de más campos;
queda opaco. `record+8` valía `0xFFFFFFFF` en ambos casos. La lectura no
observó el constructor ejecutándose en vivo y no permite asignar significado
semántico a `0x100D6800`/`0x000D8800`. La instancia temporal se cerró y el
savestate original no se modificó.

### Derivación estática completa del segundo word

La lectura de `FUN_8c0243b6` cierra la composición de ese word. Si `R` es el
objeto señalado por `record+0x0C`, el constructor calcula:

```text
format = (R[+4] >> 16) & 0x0000FF00
word1  = ((R[+0x1C] | R[+0x0C]) & 0xFF800000)
       | ((R[+0x20] >> 3) & 0xF81FFFFF)
```

Solo para `format` `0x0500`, `0x0600`, `0x1300` o `0x1400` se añade
`(record[+8] & 0x3F) << 21`; para `0x0700`, `0x0800`, `0x1500` o `0x1600`
se añade `(record[+8] & 0x30) << 21`. En las dos muestras, `R[+4]` vale
`0x01020002`/`0x01000002`, así que `format=0x0100` y ninguna condición se
activa. `record[+8]=0xFFFFFFFF` no contribuye al resultado.

La aritmética reproduce ambos valores, sin residuos:

| Handle | `(R+0x0C | R+0x1C) & 0xFF800000` | `(R+0x20 >> 3) & 0xF81FFFFF` | `word1` |
|---:|---:|---:|---:|
| 1 | `0x10000000` | `0x000D6800` | `0x100D6800` |
| 3 | `0x00000000` | `0x000D8800` | `0x000D8800` |

Además, `FUN_8c03fc10` manda `R+0x20` como parámetro de salida a
`FUN_8c040960`; sus caminos indirectos `0x8C053FFE`/`0x8C053ECE` escriben
por ese puntero la base de una asignación alineada de un pool. Esto demuestra
que `R+0x20` es una base asignada por la plataforma que el descriptor desplaza
3 bits y enmascara; llamarla dirección de textura/PVR es una interpretación
fuerte por el contexto, pero todavía falta enlazar esta reserva con la copia
final de los bytes. `R+0x0C` contribuye el flag alto `0x10000000` solo en la
muestra del handle 1; su origen y semántica siguen abiertos.

La cadena estática queda acotada así: `0x8C0249E0` analiza metadatos hacia el
objeto, `0x8C03FC10` inicializa el descriptor de formato/dimensiones y reserva
el bloque, y `0x8C0243B6` compone los dos words que consume el handle. El
siguiente experimento útil es seguir quién copia/llena el bloque asignado y
desde qué rango del buffer de recurso, y en paralelo identificar de qué campo
sale `R+0x0C`.

### Conexión de la reserva con la transferencia de bytes

La lectura de los callsites completa esa conexión en estático. `FUN_8c024a1e`
llama a `FUN_8c02486e` con el objeto de recurso y el record del handle.
`FUN_8c02486e` toma la base destino de `obj+0x20`, suma el offset del bloque,
limita la cantidad al tamaño registrado y pasa ese destino, el puntero fuente y
la cantidad a `FUN_8c040ec0`. En el callsite `0x8C0248D0`, el delay slot fija
el primer argumento como destino calculado; `r5` conserva el puntero fuente,
`r6` lleva la cantidad y `r7=0`.

`DAT_8c040f70` vale `0xA4000000`. La ruta de copia de `FUN_8c040ec0` escribe a
`0xA4000000 + destino`; si puede usar la ruta DMA, prepara un descriptor con
ese mismo offset y copia directamente el resto no alineado. Por tanto, para
las dos muestras, los destinos base son `0xA46B4000` y `0xA46C4000`; el bloque
reservado por `FUN_8c03fc10` sí se usa como destino de la transferencia de
textura. Queda probado el flujo buffer fuente → región de memoria gráfica
mapeada, aunque falta identificar los bytes fuente concretos, validar el
contenido en runtime y nombrar el formato/flags sin inferirlos solo por la
dirección.

### Transferencia observada en arranque frío (Flycast/GDB)

Una instancia aislada arrancada sin cargar savestate sí alcanzó una llamada
con bytes reales. El breakpoint lógico detuvo primero a `0x8C02486E` para el
record de recurso en `0x8CF82F84`; el siguiente stop fue la rutina de copia
`0x8C040EC0`. En esa entrada, GDB mostró `r4=0x002C07E0` (offset destino),
`r5=0x8CF82760` (fuente), `r6=0x800` (longitud) y `r7=0`; `PR=0x8C0248D4`
sitúa el retorno dentro de `0x8C02486E`. La fuente estaba alineada a 32 bytes.

Se capturaron 64 bytes de la fuente antes de ejecutar la copia y se leyeron
64 bytes en `0xA4000000 + 0x002C07E0` al parar en la siguiente llamada a
`0x8C02486E`. Ambos volcados coincidieron byte por byte:

```text
5fbff1f9ffffffff4f2f01011d150000a8115911000000000100000000000000
00000000000010110010001121f897ff001091f51010d99daf6944fff4f5ff6c
```

Esto confirma dinámicamente que la ruta escribe el buffer fuente en la
dirección derivada de `0xA4000000 + offset`. Cuando se volvió a leer la fuente,
ya contenía ceros, así que el buffer parece temporal/reutilizable; esa
observación no identifica todavía el archivo o formato que lo llenó. Tampoco
se registró cuál rama interna de `0x8C040EC0` ejecutó (descriptor DMA o copia
directa). En la ejecución cargada desde savestate, la misma función solo se
observó con longitud de entrada cero, lo que explica por qué hacía falta el
arranque frío.

### Identificación del payload fuente

Una lectura posterior en la misma instancia fría confirmó que los primeros
48 bytes en `0x8CF82760` coinciden exactamente con
`rom_samples/graficos/0581_Fix.pvp` (`equal=True` en comparación byte a byte).
Empiezan con `PVPL` y el tamaño de chunk `0x28`; la investigación de assets
clasifica ese archivo como paleta ARGB1555 de 16 colores para Fix. La copia
capturada era de `0x800` bytes, así que esto identifica el payload PVPL al
principio del bloque fuente, no atribuye los `0x7D0` bytes restantes al archivo
de 48 bytes.

En la misma ejecución, el watchpoint de escritura sobre `0x8CF806A0` detuvo
`FUN_8c022b78` en `0x8C022B84`, su store inicial con `movca.l`. La rutina
rellena en iteraciones de `0x20` bytes una región de `0x118 * 0x20 = 0x2300`
bytes desde esa base; el payload identificado comienza en `base + 0x20C0`.
Esto coloca la paleta dentro de una región temporal inicializada antes de su
commit gráfico. El buffer de lectura sectorial también apuntó a esa base en
una parada anterior, pero el global ya había cambiado al observar la tarea
siguiente; no queda probado que ese mismo lector escribiera este PVPL.

La siguiente incógnita ya no es el contenido de este bloque: es qué búsqueda
de archivo/registro cargó `0581_Fix.pvp`, y qué parte del bloque mayor contiguo
se copia junto a la paleta. El pool de nombres `dmo...lz` visto en la tarea
`BEHINDREAD` es otra actividad de carga y no se enlaza aún con esta paleta.

### Solicitud MPR observada durante la búsqueda de `0581_Fix.pvp` (2026-09-28)

En un arranque frío aislado de Flycast, con watchpoints sobre
`AW_MPR_FILE_OFFSETL/H`, se capturó la rutina `0x8C03F218` programando una
transferencia con `r6=0x0C6DD000`, `r7=0x800`. La parada en `0x8C03F2F2`
mostró `r1=0x0636E800`, que es `r6 >> 1`; Ghidra confirma que la rutina escribe
`param_3 >> 1` en `OFFSETL` y `param_3 >> 17` en `OFFSETH`. El caller
`0x8C03F92A` de la parada pasa `first_file_index=3`; el otro handler
`0x8C03F664` también usa ese índice. El argumento byte capturado es
`0x0C6DD000` y el loader solicita una ventana de `0x800` bytes.

La captura eligió banco MPR 1. `0x0C6DD000` es el argumento byte `param_3` del
loader, no una dirección de bus ya resuelta: la rutina programa
`param_3 >> 1 = 0x0636E800` como `MPR_FILE_OFFSET`. En
`AWCartridge::recalc_dma_offset(MPR_FILE)`, Flycast lee `FILE_ABS_OFFSET` del
record 3 en el banco seleccionado y calcula
`(mpr_offset + file_abs_offset + 2*mpr_file_offset) & 0x07FFFFFF`; si el
resultado es al menos `mpr_offset`, añade `bank*0x08000000`. Para banco 1, el
record 3 está en MROM4 y su base es `0x11000`. Con `mpr_offset=0x02000000`, el
resultado físico es `0x0E6EE000`; al quitar el hueco del mapa físico equivale
al offset secuencial `0x0A6EE000`. No es el inicio de `0581_Fix.pvp`
(`0x0A6DD000`), sino `0x11000` bytes después. Así que la ventana MPR capturada
no es la lectura directa del inicio de ese PVP. Sigue abierta qué solicitud sí
alimentó el buffer temporal con PVPL y cómo llegó a la copia gráfica.

La pila de esa misma parada sitúa el retorno guardado en `0x8C03FAD8`, justo
después del `bsr 0x8C03F218` en `FUN_8c03f92a`. Esto identifica el handler
asíncrono de DMA directo para la ventana objetivo; no es la rama
`FUN_8c03f664` que acaba haciendo `memmove`. Por eso el breakpoint puesto antes
de ese `memmove` no disparó en la ventana observada. En `FUN_8c03f92a`, al
completar DMA se avanza el cursor del buffer y el contador de bytes. El callback
ya se capturó abajo; el dato que falta es seguir el puntero que devuelve
`GetDmaPtr()` y el consumidor que traslada los bloques a la región temporal.

### Correlación de solicitud y callback (2026-09-28)

Un breakpoint lógico en el callsite `0x8C03FAD4`, filtrado por
`r6=0x0C6DD000`, confirmó en una misma ejecución que la solicitud usa contexto
`0x8C148160`, buffer base `0x8CF82760`, tamaño `0x800`, estado inicial 0,
restante `0x800` y cursor 0. El quinto argumento guardado del loader MPR era
`1`, el banco que selecciona `cart_io_select_mpr_bank`. En los callbacks
posteriores de `FUN_8c03f92a` para ese contexto, el estado pasó por 1 y luego
0; el restante llegó a 0 y el cursor a `0x800`.

Al terminar la solicitud, ni los primeros 48 bytes de `0x8CF82760` ni los de
`0x8CF82F60` (base + `0x800`) coincidieron con `0581_Fix.pvp`. Una lectura
posterior confirmó que los aliases cached, uncached y físico consultados dan
los mismos bytes; una diferencia de alias/caché no explica el resultado. El
contenido observado fue variable en la base y distinto en base+`0x800`. La
lectura no explica aún la relación entre el rango que Flycast resuelve para la
solicitud, el buffer temporal interno que aparece en registros durante
`0x8C03F218` y el payload `PVPL` copiado a VRAM en otra sesión. No atribuir
`r4=0x8CF82F60` observado dentro de
`0x8C03F218` al argumento de buffer: en el callsite filtrado, el argumento
`r4` y el campo base del contexto valían `0x8CF82760`. La solicitud pasó por
varios ciclos estado 1 → estado 0 con cursor `0x800` y vuelta a cursor 0; aún
falta explicar por qué se vuelve a emitir y en qué momento sus datos se
transforman o se copian al buffer de recurso.

### Búsqueda dirigida del escritor de PVPL (2026-09-28)

Se añadió `scripts/capture_pvp_writer.py` para observar desde GDB el primer
word del buffer fuente conocido (`0x8CF82760`) y, como alternativa, romper en
el consumidor `0x8C040EC0` para inspeccionar su argumento `r5`. Las pruebas
arrancaron Flycast con la carga automática de estados desactivada o con una
copia del slot bajo `XDG_DATA_HOME` temporal; el estado original no se tocó.

- Desde reset, el write-watch sobre `0x8CF82760` no tuvo hits en 240 s.
- Desde reset, `0x8C040EC0` no tuvo hits en 180 s.
- Desde una copia aislada del slot de pelea 2, el consumidor tuvo 484 hits en
  180 s. En esa ventana sus fuentes estaban en `0x8C21B200–0x8C21CA60`, con
  longitudes observadas de `0x60–0x200`; ninguna fuente comenzaba con `PVPL`.

Esto no contradice la captura anterior que copió un bloque con PVPL desde
`0x8CF82760`: la observación del slot 2 cubre otro intervalo de escena y otro
conjunto de buffers. Tampoco permite concluir que el consumidor nunca use ese
buffer. El siguiente avance debe reproducir la escena o la solicitud que llena
`0x8CF82760` —posiblemente cargando el slot de selección/orden en una copia— y
capturar el caller de `0x8C040EC0` cuando `r5` apunta al bloque PVPL. La ruta
MPR capturada antes queda descartada como lectura directa del inicio del PVP:
Flycast resuelve ese caso a `0x0A6EE000`, mientras el archivo empieza en
`0x0A6DD000`.
