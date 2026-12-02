# Brecha entre la web KOF XI y el atlas MvC1 — 2026-11-02

## Método y límites

Base local: commit `9276063` (adopción OpenSpec y archivo histórico).
Referencia solicitada: [MvC1 Character Data Map de Morphus56K](https://morphus56k.com/blog/mvc1-character-data-map#mvc1?c=ryu&m=st-lp&vs=chun-li&o=whiff&f=14).
Se consultó el contenido público mediante HTTP y se inspeccionó código local;
no se manejó un navegador interactivo ni se probó la simulación externa.
El fragmento del enlace requiere JavaScript: no se verificó su restauración
exacta de Ryu/Chun-Li/frame 14. Las funcionalidades de referencia siguientes
son las descritas/renderizadas por la página, no una auditoría de su exactitud.

La página declara 16 personajes, 288 normales y 109/121 comandos medidos,
datos contrastados con ROM y excepciones explícitas. Esas cifras pertenecen a
MvC1 y no constituyen un objetivo numérico trasladable a KOF XI.

## Lo que hace atractiva la referencia

No es solo una tabla: relaciona **movimiento → tiempo → espacio → resultado →
fuente**. Permite empezar jugando con una escena y profundizar en registros,
fórmulas y metodología sin perder el movimiento seleccionado. El buen modelo
de producto puede adoptarse sin copiar su diseño ni sus reglas de CPS-2.

## Comparativa por capacidad

| Capacidad de referencia | KOF XI actual, según fuentes inspeccionadas | Brecha y entrega propuesta |
|---|---|---|
| Ficha unificada de personaje/movimiento | Tres páginas: `anims.html`, `playground.html`, `research.html` | Estado de selección común, ruta por movimiento, paneles Resumen/Timeline/Laboratorio/Evidencia |
| Listado por normales, aéreos, especiales y comandos | Actions, categorías, nombres/inputs curados; muchos IDs sin nombre | Catálogo curado con variantes cerca/lejos, suelo/aire, identidad por acción, filtros y búsqueda |
| Startup/active/recovery y explicación | SQL y cálculo cliente ya existen; fórmulas distintas y suma de animaciones | Reconciliar convenciones, gaps, rutas condicionales y no confundir duración visual con ejecución |
| Playback y frame meter | Timeline del visor por registro visual; step del playground salta registro | Reloj común por tick, step ±1 tick, scrub y saltos a eventos; no rehacer el render desde cero |
| Whiff/Hit/Block con dos timelines | Playground detecta AABB, no reacción temporal; triadas externas a la web | Importar encuentros medidos y timelines por actor; resultados desconocidos explícitos |
| «Both press», ganador/trade | Dos animaciones simultáneas y contacto geométrico | Separar contacto de resolución; modo medido primero y modelo acotado después |
| Postura, distancia, lado y timing | Arrastre X/Y, facing, zoom y velocidad en cliente | Controles numéricos, identidad del setup y dominio válido; cambiar distancia invalida un replay medido |
| Ventaja, castigo y alcance | No se encontró pipeline de primer tick accionable ni ventaja contextual | Instrumentar/validar accionabilidad; amenaza temporal no equivale a castigo si no alcanza |
| Fórmula de daño por pasos | Daño base/registro y campo llamado `hitstun`; informes de fórmula y guardia | Explicar factores, RNG y truncado con dominio; separar acumuladores de duraciones |
| Comparador del roster/movimiento | Datos e investigaciones parciales; no tabla normalizada comparable | Métricas con unidades, condiciones, denominador y cobertura; desconocido no se ordena como cero |
| Cajas a través del tiempo (2D/3D) | Cajas del frame actual, extras y herencia | Envolvente temporal 2D y alcance por tick; 3D opcional posterior |
| Inspector de registros/bytes | Research muestra secciones, offsets, hashes y extras | Enlace movimiento→contacto→registro→byte→consumidor; promover material ya existente |
| Share y enlaces de estado | No se localizaron hash/URLSearchParams de escena en las páginas inspeccionadas | URL versionada con dataset, movimiento, encuentro, modo y tick; restauración API/estático |
| JSON/CSV/GIF/imagen/wiki | Descarga de research JSON y export completo del sitio | Export contextual JSON/CSV/PNG primero; GIF y plantilla wiki después de acordar formato |
| Sprites desde ROM local | Sprites PNG/atlas precalculados; no importador ROM en navegador | Reutilizar atlas existentes; carga local de ROM es extensión separada, no requisito MVP |
| Controles comprensibles y móviles | Canvas y varios eventos de ratón; teclado parcial en visor | Pointer/touch, teclado, resumen textual de canvas, leyenda sin depender solo de color |

## Fuentes locales y hallazgos que condicionan el plan

### Ya hay una base aprovechable

- [ds.js](../../webapp/static/ds.js) comparte consultas API/JSON y handles
  PNG/atlas; no hace falta sustituir todo por otra arquitectura.
- [anims.html](../../webapp/static/anims.html) ya ofrece filtro de acciones,
  nombres, parámetros, fases, paletas, cajas y timeline seleccionable.
- [playground.html](../../webapp/static/playground.html) ya permite dos o más
  entidades, facing, arrastre X/Y, fondo, zoom, reproducción y detección de contacto.
- [research.py](../../webapp/kofxi_web/services/research.py) enlaza interacciones
  observadas de Ash/Iori y Shen; no todo el conocimiento sigue fuera de la UI.
- [modelos](../../webapp/kofxi_web/db/models.py) y [DTOs](../../webapp/kofxi_web/schemas/__init__.py)
  conservan blobs, acciones, `param_record`, aproximación Sec17 y curación.

### Falta un contrato temporal y espacial compartido

- [views.sql](../../webapp/kofxi_web/db/views.sql) suma tiempos de animaciones
  vinculadas a una acción; una lista de relaciones no prueba ejecución lineal
  de todas ellas. El cliente también concatena esas animaciones.
- El visor calcula cajas efectivas y fases en JS; el playground tiene otra
  rutina de herencia y criterios ofensivo/vulnerable por tipo **o slot**.
  [simulation.py](../../webapp/kofxi_web/services/simulation.py) carga cajas
  crudas del frame y filtra por tipos; no reproduce esa herencia del cliente.
  Por tanto hace falta comprobar paridad, no asumir que hay un único motor.
- El step del playground avanza un registro, no un tick. Su bucle toma `dur`
  antes del `while`; al atravesar varios registros con duraciones diferentes
  reutiliza ese valor. Es un riesgo localizado por lectura, no un bug reproducido
  en navegador en esta auditoría. El plan exige un caso de prueba que lo aísle.
- El backend geométrico no incluye `y` por instancia; la UI sí lo permite.
  Debe existir un nuevo contrato de escena que no modifique silenciosamente el API antiguo.

### Medir stun no es medir frames de aturdimiento

[analyze_recomp_versus_trials.py](../../scripts/analyze_recomp_versus_trials.py)
clasifica resultados mediante cambios de vida/stun/guardia y declara que la
duración muestreada de una acción **no es** duración de hitstun/blockstun.
[run_frame_data_triad.py](../../scripts/run_frame_data_triad.py) contiene un
piloto con atacante Ash fijado: no es todavía una matriz genérica del roster.

El [estudio de triadas del 19-oct](../research/runtime/ash-frame-data-triads-2026-10-19.md)
contiene límites y divergencias, pero hay avances posteriores:
[fórmula del 21-oct](../research/runtime/damage-formula-runtime-2026-10-21.md)
documenta factores de daño y RNG en un dominio concreto;
[bloqueo medido](../research/runtime/block-medido-2026-10-21.md) corrige recetas
anteriores y distingue el coste del medidor de guardia del aturdimiento temporal;
[registro del hitbox, 22-oct](../research/runtime/hitbox-damage-record-2026-10-22.md)
es la referencia posterior para el registro realmente consumido, frente a una
aproximación por acción/Sec17. No se usa un histórico anterior como estado final.

El campo web llamado `hitstun` no basta para publicar ventaja en frames. Hace
falta un registro de unidades y un observable reproducible de **primera acción
posible** para ambos jugadores; ni el delta del contador ni la primera pose
neutral lo demuestran automáticamente. Tampoco la fórmula parcial de un impacto
resuelve throws, combos, proyectiles o todo el dominio FPU/RNG.

## Recomendación de alcance

1. **Base fiable y atlas atractivo:** integrar lo existente, normalizar métricas,
   UI, tiempo/slots, compartir y exportar. Puede publicarse sin cerrar toda la decompilación.
2. **Laboratorio medido:** primer piloto Ash acción 88 frente a Oswald/Kim,
   usando recetas existentes como candidatos, no como fixtures aceptados de antemano.
   El hit/block/whiff debe revalidarse para el mismo setup y su accionabilidad.
3. **Simulación acotada:** resolver hit/block/both-press solo en dominios que
   pasen comparación por tick contra encuentros capturados. Fuera de ellos,
   geometría exploratoria o «sin soporte», sin resultados fabricados.
4. **Ampliar cobertura y presentación:** otros normales/personajes, movimiento,
   comandos, cancelaciones/equipos, después extras de export y visualización 3D.

No hace falta esperar H2 para una web útil. Sí hace falta evidencia específica
para mostrar «+3», «castigable» o «gana P1» como hechos de KOF XI. Las correcciones
del runtime y su aceptación independiente siguen bajo el maestro, no este plan.

Plan formal: [build-kofxi-combat-atlas](../../openspec/changes/build-kofxi-combat-atlas/proposal.md).
No se ejecutaron builds, tests funcionales, export ni nuevas partidas en esta comparación.

## Verificación documental del plan

- `openspec validate --all --strict --no-interactive --json`: ambos cambios válidos, sin incidencias.
- `openspec status --change build-kofxi-combat-atlas --json`: cuatro artefactos completos; no implica implementación.
- Auditoría estructural: 20 requisitos únicos, 40 escenarios WHEN/THEN y 29 tareas pendientes.
- Comprobación de enlaces de los Markdown modificados/nuevos: 148 enlaces locales, ninguno roto.
- `git diff --check`: sin errores de whitespace.

Estos controles verifican la documentación, no el comportamiento futuro del atlas.
