# Transparencias: medición del orden por polígono (6-nov-2026)

## Cómo ordena hoy el renderer

`render/src/vk/renderer.cpp` separa las listas del PVR: opacos, punch-through y
translúcidos. Para los translúcidos:

- Calcula **un solo depth por polígono**: el máximo `z` (1/w) de sus vértices
  (`add_list`), es decir, el punto más cercano.
- Ordena los polígonos con `std::stable_sort` de menor a mayor depth y los dibuja
  en ese orden, con blend configurado por los bits SrcInstr/DstInstr del TSP.
- El test de profundidad se mantiene, pero **no se escribe** depth en los
  translúcidos.

Eso es correcto para polígonos translúcidos que no se cruzan: el orden entre
polígonos es también el orden por píxel. Falla cuando dos superficies se cruzan
en profundidad, porque dentro de un mismo polígono el orden varía por píxel y un
solo valor no puede representarlo.

## Medición sintética

`recomp/tests/test_translucency.cpp` dibuja dos quads translúcidos que cubren
toda la pantalla con profundidad opuesta: A es más cercano a la izquierda y B a
la derecha. Ambos tienen el mismo vértice más cercano (`z = 0.9`), así que el
orden por polígono los deja empatados y dibuja uno último en toda la imagen.
La referencia se calcula por píxel: se mezcla primero el más lejano y después el
más cercano, con alpha 0,5.

Resultado en MoltenVK, 32×32:

```
translucency: 512/1024 pixels differ from per-pixel order (50.0%), 512 on the wrong half
```

La mitad izquierda —donde el polígono dibujado último es el más lejano— sale con
el orden invertido. No es un error de mezcla ni de profundidad: es exactamente la
limitación del orden por polígono.

El test se registra como `kofxi.translucency`. Hoy **pasa mientras el artefacto
existe** (comprueba que los píxeles de la mitad incorrecta difieren); cuando se
implemente un camino por píxel habrá que invertir la comprobación.

## Qué haría falta para cerrarlo

Un camino por píxel no es un cambio de comparador: hay que resolver el orden
dentro de cada píxel. Las dos opciones realistas:

1. **Depth peeling**: varias pasadas; en cada una se dibujan los fragmentos
   translúcidos de la capa más cercana que queda y se guarda su profundidad. Es
   exacto con suficientes capas, pero multiplica el coste por capa y necesita
   ping-pong de depth y comparadores distintos por pasada.
2. **OIT ponderado (WBOIT)**: acumulación y revealage en dos attachments y
   composición final. Es una sola pasada, pero **aproxima** el blend; no
   reproduce exactamente los modos SrcInstr/DstInstr del PVR.

Ninguna es un parche local: ambas tocan creación de pipelines, attachments y
shaders. Antes de elegirlas hace falta medir cuánto aparece el caso en el juego
real: polígonos translúcidos que se solapan en pantalla con rangos de profundidad
cruzados.

## Medición en escenas reales

`0061-translucent-overlap-probe.patch` cuenta, por frame, pares de polígonos
translúcidos cuyas cajas 2D se solapan y cuyos rangos de profundidad
(`[mín z, máx z]`) se intercalan; esos son los pares que un único depth por
polígono no puede ordenar. Está apagado salvo con
`KOFXI_TRANSLUCENT_OVERLAP=1`.

Corrida BD Ash→Shen (2000 frames de combate, ventana sin límite, sin audio),
`artifacts/modes-perf/20261106-translucency-real/`:

```
translucent overlap: frames=7875 pairs=1636110 crossing=1636101 frames_with_crossing=7784 skipped_frames=0
```

- El solape translúcido **no es raro**: 1,64 millones de pares en 7875 frames
  (~208 por frame).
- Casi todos los pares solapados tienen rangos de profundidad intercalados, así
  que el orden por polígono es ambiguo por construcción en esta escena.

**Esto no mide error visible.** Rangos intercalados no garantizan que el plano
más cercano cambie dentro del solape; para eso haría falta comparar la
profundidad por esquina del área común o una referencia externa. Lo que sí
descarta es tratar el caso como una rareza que se pueda ignorar sin medir.

## Implementación acotada: orden por celdas (`KOFXI_TRANSLUCENT_SPLIT`)

`0062-translucent-cell-order.patch` añade, **apagado por defecto**, un camino
intermedio: cada quad translúcido se subdivide en una rejilla `N×N` y se ordenan
las celdas por su profundidad central en vez del quad entero. No es depth
peeling ni per-pixel exacto; reduce el error donde un solo depth no representa
una superficie inclinada, a cambio de más triángulos.

Detalles que importan:

- Posición y `1/w` son lineales en pantalla, pero UV y colores no. Las esquinas
  de cada celda se calculan **en perspectiva** (ponderadas por `1/w`); una
  interpolación bilineal simple cambió el 97 % de los píxeles de una captura y
  se descartó.
- Sólo se subdividen quads (`count == 4`); triángulos y strips quedan como
  estaban.
- Los vértices extra se añaden después de los del frame, así que los índices
  originales siguen siendo válidos.

Fidelidad en la prueba sintética (32×32, dos superficies cruzadas):

```
translucency whole-polygon: 512/1024 pixels differ (50.0%), 512 on the wrong half
translucency 8x8 cells:     0/1024 pixels differ (0.0%), 0 on the wrong half
```

La prueba `kofxi.translucency` ahora exige que las celdas reduzcan el error a
menos de la mitad del orden por polígono.

Coste y diferencia visual en la escena real (BD Ash→Shen, 2000 frames de
combate, ventana sin límite, sin audio, `artifacts/modes-perf/20261106-tsplit2/`):

| Medición | Off | 8×8 celdas |
|---|---:|---:|
| p50 | 8,11 ms | 8,95 ms |
| p99 | 9,26 ms | 10,53 ms |
| Máximo | 19,49 ms | 19,39 ms |
| Píxeles distintos en la captura 8000 | — | 182 / 307 200 (0,059 %) |

La diferencia visual es local (translúcidos solapados), no global. El coste
sube ~0,8 ms de mediana y sigue dentro de un frame de 60 Hz en esta escena.

**No se activa por defecto**: falta validar la mejora en capturas contra una
referencia y medir el coste con audio/vsync y en escenas con más translúcidos.
Tampoco sustituye al depth peeling: dos superficies que se crucen *dentro de una
misma celda* siguen mal ordenadas.

## Depth peeling real (`KOFXI_TRANSLUCENT_PEEL`)

`0063-translucent-depth-peeling.patch` implementa depth peeling de capas
acotadas (1–4), apagado por defecto:

- Set 1 de descriptores con dos texturas de profundidad; el pipeline layout
  tiene dos sets y el shader las muestrea con `texelFetch` en el píxel del
  fragmento.
- Por capa: pasada de profundidad (solo depth, `LESS`, color enmascarado),
  pasada de color (`LESS_OR_EQUAL` contra la profundidad de esa capa, sin
  escribir depth) y copia de la profundidad a una imagen muestreable.
- Orden lejano→cercano para conservar el blend del guest (src alpha / one minus
  src alpha).
- El shader descarta lo que está detrás del opaco y lo ya mezclado.

Fidelidad en la prueba sintética de dos superficies cruzadas:

```
whole-polygon: 512/1024 pixels differ (50.0%)
8x8 cells:       0/1024 pixels differ (0.0%)
2 peel layers:   0/1024 pixels differ (0.0%)
```

Coste en la escena real (BD, ventana sin límite, sin audio, 2000 frames):
p50 **8,13 → 8,32 ms** y p99 **9,31 → 9,39 ms**.

**Pero la fidelidad en la escena real todavía no es aceptable**: la captura del
frame 8000 difiere en **38 249/307 200 píxeles (12,45 %)** y faltan sprites/HUD
(retratos negros, zona del luchador izquierdo ausente). El camino queda
**experimental, opt-in y apagado por defecto** hasta aislar el tratamiento de
punch-through/sprites y validar la profundidad muestreada en MoltenVK. No se
presenta como cerrado.

### Diagnóstico: no era punch-through, eran las capas

La instrumentación `KOFXI_DRAW_DEBUG` muestra que en KOF XI el pase opaco tiene
**1 polígono** (el fondo) y la lista translúcida **138**, todos con
`tsp_use_alpha` activo y sin blend opaco equivalente. Es decir, personajes, HUD
y escenario se dibujan como translúcidos reales: con 2 capas sólo se alcanzan
las dos más lejanas por píxel y todo lo cercano desaparece.

Con **8 capas**:

| Medición | Off | Peel 8 |
|---|---:|---:|
| Píxeles distintos (captura 8000) | — | 8 870 / 307 200 (**2,89 %**) |
| p50 sin límite | 8,13 ms | 8,56 ms |
| p99 sin límite | 9,31 ms | 9,44 ms |
| p50/p99 con vsync | 16,68 / 17,2 ms | **16,68 / 17,21 ms** |
| Frames >20 ms con vsync | 0 | **0** |
| Audio descartado | 0 | **0** |

La captura con 8 capas muestra personajes, HUD y retratos completos. El 2,89 %
restante se concentra donde el orden por píxel difiere del orden por polígono
(es el cambio buscado), pero **no se ha validado contra una referencia
independiente**; por eso sigue opt-in y no se activa por defecto.

Mapa de diferencias (celdas de 80×80, píxeles con delta > 8) en
`artifacts/modes-perf/20261106-peel-layers/diff.png`:

```
   0     0     0   474   425     0     0     0
   0     0     0   479   509     0     0     0
   0     0     0    32    52     0    19     0
   0     0     0   286   446   277   351     0
   0     0     0   223   270   252   344     0
 342     0     0   500   822   459   336   335
```

Las diferencias caen en la zona de los luchadores, sus efectos y la esquina del
HUD; no aparecen en el fondo ni en zonas sin translúcidos. Eso es coherente con
correcciones de orden, pero no demuestra que el orden nuevo sea el del hardware.

### Bloqueo para cerrar el frente

Falta una **referencia independiente del mismo frame**: una captura del juego
original en Flycast/hardware o un savestate equivalente. Flycast no puede
reproducir el escenario guionado del arnés ni hay savestates del port; sin esa
referencia no se puede decidir si el 2,89 % son correcciones o errores. Hasta
entonces el peeling queda opt-in.

Artefactos: `artifacts/modes-perf/20261106-peel-layers/peel8/frame.png`,
`.../peel-vsync/`, y el recuento `KOFXI_DRAW_DEBUG` en
`.../20261106-peel-diag/counts/run.log`.

## Estado en el plan

- Medición sintética: hecha (`kofxi.translucency`, 50 % de píxeles mal).
- Medición en escena real: hecha (solape y ambigüedad ubicuos); falta el
  criterio de error visible.
- Mitigación por celdas: implementada detrás de `KOFXI_TRANSLUCENT_SPLIT`
  (apagada por defecto). 0/1024 píxeles mal en la prueba; +0,84 ms de mediana y
  0,059 % de píxeles distintos en la captura real. No es per-pixel exacto.
- Depth peeling: implementado detrás de `KOFXI_TRANSLUCENT_PEEL` (apagado por
  defecto). Con 2 capas fallaba en escena real porque casi todo el juego está en
  la lista translúcida (1 opaco, 138 translúcidos). Con **8 capas**: 0/1024 en
  la prueba, 2,89 % de píxeles distintos en la captura, +0,43 ms de mediana y
  **0 frames >20 ms / 0 audio descartado con vsync**. Sigue opt-in hasta validar
  contra una referencia independiente.

## Convergencia de capas (8 vs 12 vs 16)

Para saber si 8 capas bastan se comparó la misma captura del frame 8000 con
12 y 16 capas:

| Comparación | Píxeles distintos |
|---|---:|
| peel12 vs peel8 | 0,411 % |
| peel16 vs peel8 | 0,411 % |
| **peel12 vs peel16** | **0 % (idénticas)** |
| peel12 vs off | 3,29 % |

12 y 16 producen la **misma imagen**, y 8 difiere de ellas sólo un 0,41 %: el
resultado converge a partir de 8 capas en esta escena. Coste (sin límite, sin
audio): p50 8,56 ms (8 capas), 8,99 ms (12) y 9,06 ms (16); ninguno superó 20 ms
en 2 200 frames.

Esto acota el error por capas faltantes, pero **no sustituye una referencia
independiente**: la convergencia dice que no quedan capas por dibujar, no que el
orden/mezcla sea el del hardware.

## Límites

- La escena es sintética y en un backend (MoltenVK). No mide el coste de un
  camino por píxel ni su impacto en el juego.
- El porcentaje (50 %) describe esta geometría concreta, no una tasa del juego.
- No se ha comparado con el original en una escena con transparencias cruzadas.
