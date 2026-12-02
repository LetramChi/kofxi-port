# Plan del eje C: HLE de gráficos para KOF XI

Estado: una ruta de lote → lista DMA está confirmada durante una pelea
(2026-09-28); la frontera HLE completa sigue abierta. `0x8C0941BC` entrega
cuatro registros de vértice de 28 bytes a `0x8C0135F0`. La plataforma los
serializa dentro de `node.list[0][2]` (`0xE0FBF000`, longitud `0x5080`) y
presenta esa lista al submitter de ch2-DMA. Faltan tipar los siete campos y
cubrir todos los demás productores/listas.

Avance de continuación: el sondeo de input confirma una frontera de plataforma
que entrega seis códigos lógicos por puerto (sin mapearlos a controles físicos),
y `FUN_8c02894a` confirma cinco listas por nodo/frame. El recuento automático
de `jsr @Rn` da 13 candidatos en la banda juego, 1 plataforma y 886 otras;
sirve solo para priorizar lectura manual porque tiene falsos positivos de pools
y no resuelve llamadas cuyo puntero viene de memoria.
Se resolvió además un callback: `FUN_8c0d1a12` entrega cuatro esquinas por el
puntero constante a `0x8C014D2C`, que copia registros al cursor de salida de
plataforma. El mismo callback es usado por tres productores adicionales
(`0x8C0e1d52`, `0x8C0dff4c`, `0x8C0e22b8`) para grupos de tres a cinco
vértices. Esto demuestra una ruta indirecta de geometría juego→plataforma que
alcanza varias familias de productores. El wrapper de preparación selecciona
dos estados (`0x02100002` o `0x00080002`) y llama al setter `0x8C023F88`; el
cierre publica el cursor por `0x8C023F3E`. Las constantes y el cursor están
identificados, pero no el significado del estado ni el material completo.

## Hipótesis de arquitectura (por validar)

El objetivo es conservar la lógica SH-4 del juego y reemplazar su plataforma
gráfica por servicios host. La evidencia muestra dos interfaces: recursos por
handles/paletas y lotes de vértices. `0x8C0932D8` toma registros de 28 bytes
por vértice y los entrega a `0x8C0135F0`, que los copia a la salida activa con
un encabezado por vértice. La cola de registros de 0x1C bytes analizada abajo
gestiona el ciclo de vida de recursos y no es esa ruta de dibujo. La ruta de
`0x8C0941BC` ya está conectada a una lista DMA real en runtime; falta cubrir
las demás listas y objetos de la pelea.

Por ahora, SDL2/GPU es un backend candidato, no una frontera cerrada. La API
HLE debe incluir recursos y lotes de vértices. Antes de fijar su representación
host hay que confirmar el layout provisional de los registros de 28 bytes,
identificar el estado de material que acompaña al lote y seguir los demás
productores visibles por frame. La evidencia actual no exige un TA emulado
como interfaz del juego, pero descarta que interceptar solo handles y paletas
sea suficiente.

## Evidencia disponible sobre la frontera

- `0x8C012730` consulta una tabla de entradas de 12 bytes bajo
  `*0x8C13D7CC + 0x28` usando un índice. La superficie directa desde el juego
  incluye 15 funciones de gráficos y unas 50 llamadas; esa cuenta cubre la
  API de recursos, no la ruta por callback. `0x8C0932D8` transforma vértices
  de 28 bytes y llama al helper `0x8C0135F0`.
- `0x8C0135F0` recibe un puntero a registros de siete palabras, cantidad y
  flag. Copia siete campos por vértice, antepone `0xE0000000` a los vértices
  intermedios y `0xF0000000` al último, y llama a `0x8C023F3E` para actualizar
  el cursor de salida. Antes fija estado bruto `0x0210000E` por `0x8C023F88`
  y selecciona el getter según el flag; aún se desconoce la semántica del
  estado. Sus callers incluyen `0x8C0932D8` y `0x8C0941BC`; la
  interpretación de campos sigue abierta.
- El planificador de frame (`0x8C0298A0`) entrega nodos a
  `gfx_frame_node_submit_lists` (`0x8C0290A0`). La plataforma toma de esos
  nodos punteros/longitudes para listas por tipo, crea los descriptores y los
  manda al FIFO del TA (`0x10000000`) por ch2-DMA.
- `0x8C0275E0` escribe tres palabras por paquete y avanza en pasos de 32 bytes.
  Durante una pelea en Flycast se detuvo en `pref` (`0x8C0276FA`) con
  `r4=0xE100000C`. La UTLB activa tradujo `0xE1000000` a `0x10000000` (área 4,
  PVR). Sus callers conocidos (`0x8C027940` y el salto de tabla en
  `0x8C0118AA`) están en plataforma.
- `0x8C02894A`, llamado desde `0x8C027980`, escribe los inicios y tamaños de
  listas en los nodos que luego consume el planificador. También está en
  plataforma.
- En una ejecución de pelea, `0x8C0941BC` llamó al helper con origen
  `0x8C00EC48`, cantidad 4 y flag 1. El cursor devuelto fue `0xE0FBF2C0`;
  `0x8C02894A` publicó en el mismo nodo `node + 0x4C = 0xE0FBF000`, longitud
  `0x5080` (tipo 2 de la lista 0). El cursor cae dentro del rango publicado.
  El submitter lee esos campos y los entrega por ch2-DMA. El watchpoint
  capturó la escritura en `0x8C01364A`, dentro del serializador de plataforma.
- El registro fuente de stride `0x60` que `0x8C0941BC` consume tiene un
  handle `ushort` en `+0`: lo resuelve `0x8C01307C` mediante una tabla de
  entradas `0xC` y un descriptor indirecto de dos words, aplicados a `ctx+8`
  y `ctx+0xC`. En `+0x5C` hay un selector entre `0`, `0x2000`, `0x4000` y
  `0x6000`, mezclado en el word de estado por `0x8C010516` (máscara
  `0x10009FFF`). GDB confirmó una llamada del productor con handle `1`; su
  descriptor observado contenía `0x24` y `0x100D6800`. Son campos/valores
  identificados, pero el significado completo del descriptor y de cada modo
  permanece abierto.
- En el HUD, la tabla de handles observada en `0x8C359F04` contiene entradas
  distintas para handles `1` y `3`: `entry+0` apunta a `0x8CCD2520` y
  `0x8CCC2460`, `entry+4` vale `0x40A00000`, y `entry+8` apunta a descriptores
  `[0x24, 0x100D6800]` y `[0x24, 0x000D8800]`. Los datos destino y el sentido
  de esos campos siguen sin tipar. Ghidra confirma que los getters
  `0x8C023A36`/`0x8C023A6E` copian `ctx+0xC` a `buffer+0x0C`, donde
  `0x8C01307C` había puesto `descriptor[1]`. Referencia:
  `docs/research/2026-09-28-gfx-question.md`.
- Los dos consumidores directos de esos getters son los escritores
  `0x8C0135F0` y `0x8C0156EC`: escriben vértices a partir del cursor que ya
  avanzó 32 bytes por cabecera y cierran/publican el cursor. No se identificó
  un lector host que interprete el word `buffer+0x0C`; ese byte queda en el
  flujo enviado en la lista DMA. Por eso el descriptor de dos words se debe
  rastrear desde su inicialización/configuración de recursos antes de asignar
  semántica a `descriptor[1]`.
- El arranque en frío mostró la alta en dos etapas: el juego llena las entradas
  `1` y `3` de `0x8C359F04` por `0x8C0129C0` con valores iniciales
  `entry+8=12` y `14`; luego `0x8C012FA2`/`0x8C012EBE` los reemplaza con
  punteros a registros de recurso de 0x18 bytes. En runtime esos punteros
  fueron `0x8CF96958` y `0x8CF96988`, equivalentes a índices 13 y 15 desde la
  base `0x8CF96820` (celda `0x8C13DA4C`). Los registros contienen los words
  `[0x24, 0x100D6800]` y `[0x24, 0x000D8800]`. El `jsr @Rn` en `0x8C0F3988`
  resuelve a `0x8C012FA2` aunque Ghidra no reconoce allí una función; no se le
  asigna nombre. Referencia:
  `docs/research/2026-09-28-gfx-question.md`.
- Hay un segundo contexto estático para `0x8C0941BC`: el callback
  `FUN_8c0a7964`, registrado por `FUN_8c0caee0` al crear elementos de HUD
  como `TIMER` y `HPBAR`, lo llama desde `0x8C0A8062`. En ese sitio `r4` apunta
  a la pila y `r5` se carga desde `SP+0x3C`; la captura confirmó que vale `3`.
  Referencia:
  `docs/research/2026-09-28-gfx-question.md`.
- La captura de esa ruta encontró `r4=0x8C00ED10`, `r5=3` en el caller y
  confirmó tres registros de stride `0x60`. En el callsite de resolución,
  `0x8C094314`, los handles fueron `1, 1, 3`; los modos `+0x5C` observados
  fueron `0x2000, 0, 0`. El lote llegó a `0x8C0135F0` con cuatro vértices y
  produjo cursor `0xE0FBF480`. En `FUN_8c02894a`, la tabla activa delimitó la
  lista tipo 2 como `[0xE0FBF000, 0xE0FC42E0)`, por lo que el cursor cae dentro
  del rango publicado para DMA. Queda demostrado que el consumidor común
  cubre tanto geometría de pelea como HUD y que el HLE debe conservar esa
  frontera de listas además de los handles. Referencia:
  `docs/research/2026-09-28-gfx-question.md`.
- El lote capturado decodifica como cuatro esquinas: los primeros cinco words
  son `float` con valores `(257,0,15,0,0)`, `(257,64,15,0,0.5)`,
  `(385,0,15,1,0)` y `(385,64,15,1,0.5)`; los dos restantes son
  `0xFFFFFFFF` y `0`. La lectura de X/Y/Z/U/V se apoya en la geometría y UV;
  el productor de glifos `0x8C0F08A4` confirma `+0x14` como color empaquetado
  (alfa alto + RGB), mientras `+0x18` sigue sin tipar. No asignar todavía
  significado de offset-color.
- `0x8C0932D8` bifurca por el byte global `0x8C12B080`: cero llama a
  `0x8C0135F0`; distinto de cero llama a `0x8C0156EC`, pasando por separado
  `objeto+0x7C` como selector. `FUN_8c0880f8` conmuta el flag cuando aparece
  el código lógico `0xC8`: `FUN_8c020d9a` devuelve un registro de entrada de
  12 bytes desde `0x8C134AE0 + puerto*0xC`; `FUN_8c06037c` convierte sus seis
  códigos a bitsets con base `0x8C18929C`. `0xC8` cae en el word
  `0x8C1892B4`, bit `0x100`. Falta
  mapear ese código lógico a un control físico/configurable.
- Se activó temporalmente ese global con GDB y se capturó la rama alternativa:
  cuatro registros, cursor `0xE0FC0520` y finalizador en `0xE0FC05A0`.
  `pref` escribió el paquete al alias RAM `0x8CFC0520`. En la misma secuencia,
  el nodo `0x8C14AE0C` publicó `list[0][2] = 0xE0FBF000`, length `0x5300`,
  máscara `0x1F`; el intervalo de salida está dentro del rango DMA.

Un intento anterior de watchpoints en las direcciones cached no capturó
escrituras porque el helper usa el alias `0xE0...`; la captura dirigida por
ese alias resolvió la ruta anterior. No se han auditado los demás buffers,
aliases ni productores, por eso el contrato completo aún no está cerrado.

## API HLE a levantar

Lectura inicial de Ghidra (nombres descriptivos provisionales; no renombrados
en el proyecto):

| Dirección | Observación | Confianza |
|---|---|---|
| `0x8C012730` | resuelve `entries[index].+8` en la tabla de 12 B y consulta/espera el estado del recurso mediante `0x8C0126E0`/`0x8C02486E` | M |
| `0x8C0125A2` | recibe inicio, cantidad y `ushort*`; copia paleta al área PVR `0xA05F9000` en modo `0x10`, y delega otros modos | M |
| `0x8C012038` | calcula bytes requeridos para una textura según dimensiones y formato; el formato ocupa el byte alto de `descriptor[0]` (máscara `0xFF00`) | M; enum exacto por cerrar |
| `0x8C0119C0` | busca o reserva un descriptor de 0x18 B, actualiza un handle y sube referencias al recurso | M |
| `0x8C012FA2` | consulta/reutiliza o reserva un descriptor de recurso y registra su handle | B/M |

En `0x8C012038`, los códigos `0x01`, `0x0D`, `0x09` y `0x0B` devuelven
`width × height × 2`; otros códigos usan tablas o redondeo por bloques. La
tabla de formatos y el significado de cada modo siguen por resolver.

## Trazado de callers (2026-09-28)

Los callers aclaran que la API cubre el registro/estado de recursos y las
actualizaciones de paleta; además hay una cola de trabajos que nace en
funciones de objetos, pero no es por sí sola la cola de dibujo por frame:

- `FUN_8c0d8cb8` consume una tabla de punteros indexada por `param_2` con
  stride de 12 bytes. Toma de cada descriptor dos palabras y dos dimensiones
  de 16 bits, consulta el tamaño con `0x8C012038`, pide/resuelve un recurso con
  `0x8C0119C0` y `0x8C012FA2`, y luego consulta `0x8C012F32` (el puntero
  `PTR_FUN_8c0d8db8` vale `0x8C012F32`) para comprobar el estado del handle. Si
  falla esa consulta, llama a `0x8C012F88` para liberar el registro.
  `0x8C012FA2` consulta/crea una asociación de recurso y registra el handle;
  no es por sí sola la copia de los bytes de textura. Aún falta conectar el
  buffer de entrada con su lector/productor. Esto es un flujo de registro y
  estado de recurso, no una llamada que construya vértices.
- `FUN_8c0924b4` y `FUN_8c092788` recorren arreglos de registros de 0x1C
  bytes como una máquina de estados de trabajos de recursos. Los tipos 1 y 2
  seleccionan/preparan recursos o consultan si ya están listos; no se ha
  demostrado que estos registros sean comandos visuales por frame. Sus
  productores ya están parcialmente localizados abajo.
- `FUN_8c0de6c2` toma de un objeto el handle en `+0x18`, la cantidad en
  `+0x16` y un puntero derivado de `+8`, y llama a `0x8C0125A2` con índice de
  paleta `param_2 << 4`. Esto liga una familia de objetos de juego con
  actualizaciones de paleta por bloques de 16 entradas; falta confirmar el
  significado exacto de los campos y el formato del dato apuntado.
- `FUN_8c0c86e4` es otro ejemplo de carga de paleta: llama a `0x8C0125A2`
  con índice inicial 0, cantidad leída de una variable de 16 bits y un puntero
  estático. El caller `FUN_8c088fa0` obtiene cantidad y datos del bloque de
  recurso y hace esa misma llamada con `param_1 = 0`.

Las direcciones de los punteros de función fueron leídas como datos constantes
en Ghidra; no se renombró ni modificó el programa. El flujo ya conecta
descriptor de textura → cálculo de bytes → registro/consulta de estado, y
objeto → índice de paleta → actualización. Para llegar al contrato de un
runtime HLE aún falta identificar el origen de las tablas y los campos que
escriben los constructores de esos objetos.

### Cola de trabajos de recursos asociados a objetos

El recorrido de 0x1C bytes tiene un productor confirmado, pero el despacho
identificado gestiona disponibilidad y preparación de recursos; no es la cola
de comandos visuales por frame:

- `0x8C0923EC` añade un registro de tipo 2. Su layout observado es `+0`
  argumento/contexto, `+4` tipo (`2`), `+6` índice de 16 bits, `+8/+0xC/+0x10`
  tres argumentos de 32 bits y `+0x14` cero. Incrementa el contador de cola.
- `FUN_8c08e598` es un productor: llama a `0x8C0923EC` con un índice de un
  contador circular global y campos derivados del objeto (`param_3+0x22` se
  desplaza 5 bits; en una rama pasa `param_1+4` como contexto). La relación
  exacta de ese cursor con el recurso aún no está confirmada.
- `0x8C0924B4` consume los registros. Para el tipo 1, selecciona un handle con
  `0x8C01306A`, sincroniza el contexto con `0x8C01307C` y llama al handler
  `0x8C0F3CAC`; este calcula offsets/modo y llega a `0x8C024264` y
  `0x8C024208`, que seleccionan y esperan una operación sobre el recurso.
- Para el tipo 2, el mismo consumidor configura el handle/contexto y llama a
  `0x8C012730`. Este resuelve el descriptor de 12 bytes y `0x8C0126E0` consulta
  el estado del buffer mediante `0x8C02486E`, esperando si sigue ocupado.
- `0x8C0924B4` también procesa flags de limpieza y libera handles al terminar.
  Esto confirma un ciclo de vida asíncrono de recursos asociado a objetos. Sus
  elementos no son paquetes TA ni listas de vértices; la cola por sí sola no
  identifica el comando que dibuja cada objeto.

Para el HLE queda acotada la gestión de recursos (selección de handle,
preparación, espera y liberación) y ya hay una entrada de lotes de vértices.
Sigue abierta la procedencia de sus siete campos, la selección de lista TA, y
la ruta completa que produce objetos visibles con prioridad y mezcla.

### Preparación de bloques de textura en `DEMO_BEHIND_VTRANS`

El análisis previo de recursos identifica la cadena de tarea
`DEMO_BEHIND_VTRANS → 0x8C0D8CB8 → 0x8C02486E`. Al seguir los helpers vecinos
de la misma familia apareció además `0x8C0D89D4 → 0x8C0D8A08`:

- `0x8C0D89D4` toma el puntero del recurso y obtiene un índice a partir del
  campo alto de `param_1[2]`, luego llama a `0x8C0D8A08`.
- `0x8C0D8A08` calcula cuántos subrecursos procesa como
  `byte(resource+0x14) * byte(resource+0x15)`. Por cada uno construye un
  registro temporal de `0x24` bytes con `0x8C0129B4` (campos en +0, +4,
  +0x10, +0x14) y escribe una entrada de 12 bytes con `0x8C0129C0`.
  Calcula tamaño como `ushort(mode) * width * height`, y avanza el puntero
  origen por ese tamaño en cada iteración.
- `0x8C0129B4` y `0x8C0129C0` son constructores de registros: sus cuerpos solo
  copian argumentos a campos; no decodifican ni envían por DMA. Por eso la
  lista resultante identifica subrecursos/destinos, pero no demuestra quién
  materializa los bytes ni que la lista sea el formato final de render.
- `0x8C0D8BD4` reserva un buffer de trabajo de `count * 0xC` bytes (alineado
  a 32) para `byte(resource+0x14) * byte(resource+0x15)` elementos, y guarda
  count y un campo de resource `+4`. Es un candidato concreto para seguir la
  asignación del arreglo de descriptores.

Esto acota el siguiente análisis: identificar el consumidor de la tabla de
12 bytes escrita en `0x8C0D8A08`, y seguir hacia atrás quién rellena el buffer
de recurso usado como origen. El primero da el contrato de transferencia de
subrecursos; el segundo decide qué trabajo de lectura/descompresión hace falta
para que el juego arranque con sus assets.

1. Inventariar las 15 funciones directas de gráficos: nombre/dirección, firma,
   efecto en la tabla de handles y ejemplos de caller del juego.
2. Tipar las entradas de 12 bytes y separar sus campos: identificador de
   textura/objeto, flags y paleta. Confirmar cada campo con usos lectores y
   escritores en Ghidra.
   `entry+8` inicia como valor `12`/`14` y la plataforma lo reemplaza por un
   puntero a record de recurso de 0x18 bytes. Los objetos enlazados a los
   handles HUD 1/3 ya se leyeron en runtime: ambos miden 128×128, lo que
   explica `record+0=0x24`. La fórmula de `record+4` ya está decodificada y
   reproduce los valores observados: combina un flag alto de `obj+0x0C` y la
   base asignada en `obj+0x20`, desplazada 3 bits. `0x8C03FC10` prepara el
   objeto y reserva ese bloque mediante `0x8C040960` → `0x8C053FFE/0x8C053ECE`.
   `0x8C02486E` y `0x8C040EC0` conectan el bloque con la copia/DMA a
   `0xA4000000 + offset`; en arranque frío GDB confirmó una transferencia de
   `0x800` bytes desde `0x8CF82760` a `0xA42C07E0`; los primeros 48 bytes de
   fuente/destino son idénticos a `rom_samples/graficos/0581_Fix.pvp` (`PVPL`,
   paleta Fix). Ese payload vive en `base+0x20C0` dentro de una región temporal
   de `0x2300` bytes inicializada por `FUN_8c022b78`. Los handles HUD
   observados apuntan a bases `0xA46B4000` y `0xA46C4000`. Falta seguir qué
   lookup cargó el PVP, qué son los bytes contiguos, qué rama de transferencia
   se ejecuta y el flag alto que solo aparece en el handle 1.
   Un watchpoint MPR en arranque frío capturó el parámetro byte
   `param_3=0x0C6DD000`, banco 1, tamaño `0x800`; el writer convierte el
   parámetro a `MPR_FILE_OFFSET=0x0636E800`. Aplicando
   `AWCartridge::recalc_dma_offset(MPR_FILE)`, el record 3 (`0x11000` en MROM4)
   resuelve a DMA físico `0x0E6EE000`, offset secuencial `0x0A6EE000`, no al
   inicio del PVP (`0x0A6DD000`). El callsite filtrado muestra contexto
   `0x8C148160` y buffer base `0x8CF82760`; la lectura al final del callback no
   coincide con PVPL. En un seguimiento posterior, un write-watch en esa base
   tuvo cero hits durante 240 s desde reset. Un breakpoint en el consumidor
   `0x8C040EC0` tampoco hitteó en 180 s desde reset. Desde la copia aislada del
   slot de pelea 2, ese consumidor sí hitteó 484 veces en 180 s: las fuentes
   observadas estuvieron entre `0x8C21B200–0x8C21CA60`, con tamaños de
   `0x60–0x200`, y ninguna comenzó con PVPL. Esas pruebas acotan el resultado a
   las escenas/ventanas observadas; todavía falta activar la solicitud exacta
   que carga `0581_Fix.pvp` y remontar la fuente de `0x8CF82760`.
3. Mapear la vida de recursos desde la carga del cartucho hasta VRAM: formato
   PVRT/GBIX, descompresión, paletas, dimensiones, stride y modos de color.
   Reusar los hallazgos en `docs/plans/plan_experimentos_lzss_recursos.md`.
4. Seguir la transformación del objeto por frame: posición, escala, matriz,
   recorte, capa/profundidad, prioridad y transparencia. La matemática SH-4
   portátil se conserva o se reproduce con equivalencia numérica.
5. Identificar los comandos que el juego usa para sprites de personajes, HUD,
   fondos y efectos. No asumir que todo el juego es 2D: comprobar los fondos y
   cualquier geometría 3D por separado.

6. Priorizar los sitios `jsr @Rn` de la banda juego con datos de callers y
   seguir cada origen indirecto relevante hasta el constructor o productor del
   lote. `FUN_8c0d1a12 → 0x8C014D2C` ya está resuelto. El script de recuento no
   es un mapa de callbacks y no basta para concluir que el juego tenga solo 13
   llamadas indirectas.
7. Auditar las cinco listas por frame en `FUN_8c02894a`/`FUN_8c027980` durante
   una pelea, resolviendo los inicios reales (incluidos aliases cached/uncached)
   y capturando sus escritores; los watchpoints anteriores sobre cinco inicios
   no dispararon y no cierran la cobertura.

## Implementación por etapas

### 1. Contrato y trazas

Crear una tabla API revisada desde Ghidra con firma SH-4, argumentos, resultado,
estructura afectada y llamadas observadas. En Flycast, guardar trazas pequeñas
de entrada a las funciones de handle durante una pelea y una pantalla de menú.
Usar el savestate en `XDG_DATA_HOME` temporal y dejar intactas las partidas
guardadas normales.

### 2. Recursos

Implementar registro de handles, carga y liberación de recursos, decodificación
de texturas/paletas y caché. Mantener un ID estable por recurso para que las
llamadas SH-4 no dependan de direcciones de VRAM.

### 3. Render 2D funcional

Implementar primero la entrada de lotes de 28 bytes y separar encabezados
`0xE0000000`/`0xF0000000` de los siete campos de vértice. Cuando el layout y el
estado de material estén tipados, traducir cada quad a un comando host con
textura, paleta, transformación, recorte, prioridad y mezcla. Añadir cola de
frame y orden de presentación. El primer hito visible es una pelea completa
con personajes, HUD y fondos; registrar cualquier primitiva aún no tipada.

### 4. Fondos y efectos

Implementar los modos de fondo y geometría que confirmen las trazas. Replicar
orden de profundidad, transparencias, ventanas de recorte y actualizaciones de
paleta. Si hace falta, usar un backend 3D de SDL/GPU sin reproducir el TA.

### 5. Integración con el runtime del juego

Conectar la API con el scheduler de frames del port, el input, audio y acceso a
recursos. Mantener separada la lógica de escena del backend gráfico para poder
comparar la salida y depurar cada llamada.

## Validación

- Capturar en Flycast y en el port las mismas pantallas: boot, selección,
  pelea quieta, animaciones, golpes, HUD y transición de escenario.
- Comparar imágenes por frame y revisar diferencias por región, además de
  comprobar que handles, paletas y orden de comandos coinciden.
- Medir rendimiento con un frame completo y con el máximo de sprites/efectos
  visibles; la meta es estabilidad de frame, no paridad del driver PVR.
- Cerrar la auditoría DMA: vigilar escritores antes de la transferencia para
  cada tipo/alias y clasificar los PCs. Si aparece un escritor del juego,
  comprobar si escribe parámetros TA o un descriptor que el HLE pueda consumir.

## Siguiente trabajo

La cola de 0x1C bytes es de recursos. La ruta
`0x8C0941BC → 0x8C0135F0 → node.list[0][2] → ch2-DMA` ya está confirmada.
El productor de glifos `0x8C0F08A4` confirma `+0x14` como color alfa+RGB;
`+0x18` no está tipado. Las dos ramas de `0x8C0932D8` ya están enlazadas en
runtime con la misma lista DMA; la alternativa necesitó poner temporalmente
el global `0x8C12B080` a 1. Se rastreó el disparador estático hasta el código
lógico `0xC8`; falta identificar su control físico/configurable en el uso
normal.

Prioridad siguiente: identificar a cuál de los seis controles del registro de
12 bytes corresponde el código `0xC8`, relacionarlo con el mapeo normal de
botones y observar el flag sin forzarlo. En paralelo, seguir un lote de glifos
para resolver `+0x18`, y tipar los siete campos con constructores y más de un
productor. Después auditar los demás tipos de lista y completar la API HLE de
recursos y lotes; no fijar todavía el formato host ni el backend final.
