# Plan: del UNI a la decompilación semántica

Fecha: 2026-09-30.

## Ejecución 2026-09-30

Primer ciclo ejecutado. Evidencia y límites en
[el informe nativo](../research/animation/uni-native-first-chain-2026-09-30.md)
y [el lote C](../decomp/kofxi/uni.md).

| Etapa | Resultado actual |
|---|---|
| 0 | Boot y selección repetibles; actor y actionID observados; faltan controles separados de whiff/hit/block |
| 1 | Cinco secciones de Ash coinciden completas; 105.483 lecturas con bytes verificados; PCs exactos y argumentos en consumidores instrumentados |
| 2 | Cuatro funciones C99 verificadas mediante 9.672 comparaciones con el SH-4 original |
| 3 | Exportación de 43 UNI; evidencia incorporada a sidecars de Ash/Kim y API del editor |
| 4 | Repetición de Ash con traza idéntica; segunda acción 95 y consumo de otro personaje (Kim controlado por CPU) |

Recorrido positivo: `Ash 88 → Sec4[60] → A001(anim80) → seis registros Sec10
→ descriptores 174..179`. El plan sigue en curso: faltan el escritor del
actionID desde input, la decompilación de los consumidores grandes y la
aplicación de cajas/daño en condiciones de contacto controladas.

Las cuatro funciones verificadas son el primer lote. Su sustitución en el
recomp todavía no se habilitó. El próximo lote comienza por A028 y el avance
de estado hacia `0x8C082D78`, usando la captura positiva ya disponible.

## Continuación 2026-10-01

Versus headless conectado a la sonda mediante ventana relativa al inicio.
Ash 89 → Sec4[61] → anim81 reproducido headless. El escritor 06E538 y
su llamador 075B3A quedaron observados; el predicado 07FF10 explica 88 cercana
versus 89 lejana. A028, reinicio y ocho dependencias del predicado están en C:
14 funciones y 23.551 comparaciones SH-4/C PASS en ese corte. La acción 88 se capturó al
aire, en impacto y en bloqueo con P2 humano; vida/stun/guardia están comparados
bajo condiciones iniciales comunes. El sidecar y el editor conservan varias
trazas, semántica de A001/A028 y observaciones de la triada.

082D78 está recuperada hasta 0838FA y comparada con auxiliares C para los
14 registros de anim80/81: 252 casos entre tres capturas y variantes de flags,
más 256 casos sintéticos. Otros tipos de callback no están verificados.
Sigue pendiente explicar la
aplicación de cajas/extras y atribuir los efectos de contacto a sus consumidores
y campos UNI. Las observaciones de contadores no se convierten en campos
de daño editables sin ese enlace. El primer hito aún no está cerrado.
Ver [evidencia y pendientes](../research/animation/ash-versus-uni-2026-10-01.md).

### Continuación del contacto de Ash

La triada headless de acción 88 ya enlaza en la misma captura el registro
Sec10, la pareja aceptada por el dispatcher y los stores de vida/stun/guardia.
Un RAM snapshot prueba por bytes que el record consultado pertenece a Sec3 del
UNI de Ash. El getter 0BCFEE está en C y pasó 13.064 comparaciones SH-4/C;
el lote completo de resolvers pasó 36.615. El sidecar expone los 64 records
de 18 bytes sin inventar nombres para sus parámetros.

En el impacto de Ash 88, el lector obtuvo Sec3[0].field2=4, field6=6,
field11=6, field13=0 y field15=7. Con Kim y Oswald, la misma caja y los mismos
campos produjeron vida −3/−4 y stun −5 en ambos. El acumulador previo ya
contenía vida −3/−4. La evidencia está en el sidecar y aparece en el panel de
acción 88 del editor. Falta comparar otros ataques y continuar separando
multiplicadores, efectos y unidades universales.

## Objetivo y prioridad

Recuperar C99 legible y funcionalmente equivalente al SH-4 que procesa los
archivos UNI, y convertir ese conocimiento en un parser que explique sus datos
con procedencia y límites claros.

El primer hito será explicar una acción sencilla de Ash de principio a fin:

```text
entrada → selección de actionID → Sec5/Sec4 → animación Sec10
        → descriptores Sec11 y cajas → actualización del objeto
```

Esta cadena es el objetivo de investigación. Cada enlace se debe confirmar;
el orden exacto y las funciones implicadas se corregirán con la evidencia.

Durante este hito, el recomp será el laboratorio principal. Se atenderán sus
fallos e instrumentación cuando bloqueen el experimento. Rendimiento, audio,
controles y nuevas plataformas quedan como trabajo posterior a este recorrido.
Este orden sustituye el orden de trabajo sugerido del
[plan de continuación anterior](plan-continuacion-recomp-decomp-uni.md)
para las próximas sesiones; las tareas pendientes de ese documento se conservan.

## Punto de partida

- Hay 43 sidecars UNI con offsets, hashes, directorios y niveles de confianza.
- Existe un enlace documentado `actionID → Sec4 → animID → Sec10 → Sec11`.
  Debemos distinguir sus enlaces estructurales de los observados en ejecución.
- La decompilación manual y el C++ generado por el recomp son productos distintos.
- El recomp llega a combate y KO. La captura F11 conserva imagen/TA/VRAM,
  pero no demuestra PC, estado SH-4 ni consumo de UNI.
- Sec18, Sec20 y algunos consumidores de Sec3 tienen preguntas abiertas y
  numerosos controles negativos. Se retomarán después del primer caso positivo.

Fuentes iniciales:

- [Sidecars y alcance actual](../research/uni-mapped/README.md).
- [Estado de la decompilación](../decomp/README.md).
- [Convenciones de C, evidencia y estados](../../decomp/CONVENTIONS.md).
- [Secciones UNI abiertas](plan-uni-secciones-abiertas.md).
- [Límites de la captura de KO](../research/runtime/ko-capture-recomp-2026-09-29.md).
- [Compilación y ejecución del recomp](../../recomp/README.md).

## Etapa 0 — fijar un caso reproducible

### Tareas

- [ ] Elegir un normal de Ash fácil de repetir, empezando por el botón A de pie.
      Confirmar el actionID observado; no asignarlo por el nombre del botón.
- [ ] Localizar las notas y consumidores ya conocidos para ese actionID.
- [ ] Fijar personaje rival, escena, posición, estado inicial y entradas.
      Capturar primero la acción sin contacto y después con contacto.
- [ ] Registrar SHA del proyecto/submódulo, opciones de build, hash del UNI,
      configuración, flash inicial y guion de entrada.
- [ ] Comprobar qué permite realmente el recomp: lectura de RAM/registros,
      ganchos de funciones, frame guest y restauración de estado. No asumir que
      dispone de savestates porque Flycast sí los tenga.
- [ ] Si no hay restauración, usar un arranque y selección reproducibles.

### Entregable y cierre

Una receta con dos ejecuciones que alcancen la misma acción y permitan reconocer
el mismo objeto/actionID. Documentar cualquier variación pendiente antes de
comparar trazas.

## Etapa 1 — capturar el consumo del UNI

### Tareas

- [ ] Identificar la instancia real del objeto de Ash y su selector de personaje.
      Usar el mapa existente para `+0xEA`, `+0xEC` y demás campos; confirmar
      dirección, ancho y valores para esta instancia.
- [ ] Identificar bases UNI y posibles copias en RAM. Comparar bytes con el
      archivo original y distinguir offset de archivo, offset de sección y
      dirección guest. Si hubo transformación, registrar la correspondencia.
- [ ] Elegir puntos de observación desde el análisis estático: escritor del
      actionID, inicio/avance del script Sec4 y lectores de animación/cajas.
- [ ] Añadir únicamente los ganchos necesarios que falten. Mantener la integración
      en `recomp/`; aplicar cambios a upstream mediante los parches existentes.
- [ ] Cubrir funciones traducidas y fallback/intérprete según la ruta real.
      Un watchpoint de memoria debe comprobarse frente a los accesos directos
      a RAM; un gancho MMIO no observa necesariamente esas lecturas.
- [ ] Filtrar por objeto, rango UNI y ventana de frames. Capturar inicio de la
      acción, avance y retorno a idle, sin generar un log completo del juego.
- [ ] Registrar un control idle y repetir la acción. Probar que los ganchos están
      activos antes de interpretar cero eventos como ausencia de consumo.

Cada evento debe conservar, cuando aplique:

| Campo | Propósito |
|---|---|
| frame guest y secuencia de evento | Ordenar cambios dentro del mismo frame |
| PC y callsite/destino indirecto | Identificar el consumidor real |
| dirección del objeto y selector | Evitar mezclar jugadores u objetos auxiliares |
| actionID y estado del script | Asociar la lectura al paso de la acción |
| dirección guest, ancho y valor | Conservar la lectura/escritura observada |
| archivo, sección y offset | Volver del runtime a los bytes originales |
| cursor, animID e índice de registro | Reconstruir el recorrido cuando se conozcan |

### Entregable y cierre

Una captura acotada con lecturas positivas y un informe que reconstruya el
recorrido. Un screenshot acompaña la evidencia, pero la asociación con UNI
requiere direcciones y valores. Si el recomp no permite obtener un dato esencial,
usar Flycast como apoyo y documentar qué parte confirmó cada ejecución.

## Etapa 2 — recuperar las funciones que explican el recorrido

### Tareas

- [ ] Construir un mapa reducido de llamadas y datos a partir de la captura.
      Separar helpers, intérprete, actualización del objeto y salida gráfica.
- [ ] Escoger el primer lote de funciones pequeñas: resolvedores/getters y
      handlers alcanzados por la acción. El tamaño del lote lo determina la
      dependencia necesaria para cerrar un enlace, no una cuota de funciones.
- [ ] Para cada función, recuperar límites, ABI, argumentos, retorno, campos
      leídos/escritos, globals y llamadas indirectas.
- [ ] Contrastar Ghidra con ASM SH-4 y pools. Consultar la gemela PS2 si existe,
      conservando SH-4 como referencia de equivalencia.
- [ ] Escribir C99 en `decomp/kofxi/`, con una función por función original y
      accesos de plataforma por HAL. Nombrar campos desconocidos por offset.
- [ ] Registrar progreso `analyzed → lifted → verified` según las convenciones.
      El C generado automáticamente sirve como apoyo; no recibe esos estados
      por el hecho de ejecutar el juego.

### Entregable y cierre

Primer lote de C compilable, con nota por función y revisión de equivalencia
contra ASM. Revisar ramas, signo, anchos, wraparound, orden de accesos y efectos.
Una captura del camino normal no verifica por sí sola todas las ramas.

## Etapa 3 — convertir la evidencia en procesamiento del UNI

### Tareas

- [ ] Reutilizar el parser y los scripts existentes antes de crear lectores nuevos.
- [ ] Añadir o corregir la resolución de los enlaces confirmados para la acción.
- [ ] Conservar bytes crudos, offsets, longitudes y campos todavía desconocidos.
- [ ] Exportar la acción con sus comandos, animación, registros y referencias,
      indicando cuáles relaciones son estructurales, estáticas o runtime.
- [ ] Documentar unidades y significado solo donde la evidencia los sostenga.
      Una caja leída no demuestra por sí sola daño, hitstun o cancelamiento.
- [ ] Comprobar límites y variantes del corpus de 43 UNI; reportar exclusiones
      y entradas no resueltas sin forzar un formato uniforme.
- [ ] Incorporar a la API/visor los campos cuya procedencia ya sea clara.

### Entregable y cierre

El exportador reconstruye offline la acción estudiada y permite comparar sus
offsets/valores con la traza. Toda discrepancia queda explicada o abierta con
un siguiente experimento concreto.

## Etapa 4 — verificar y ampliar el alcance

### Tareas

- [ ] Repetir el caso con las mismas condiciones y comparar eventos relevantes.
- [ ] Verificar el C mediante casos significativos derivados del ASM: ramas,
      sentinelas y límites que realmente puedan cambiar el comportamiento.
- [ ] Si se sustituye una función en el recomp, hacer primero una comparación
      con el original sobre entradas y memoria equivalentes. Comparar retorno,
      escrituras y efectos; no ejecutar dos veces efectos externos sobre el
      mismo estado. Habilitar la sustitución después de resolver discrepancias.
- [ ] Repetir con una segunda acción de Ash y una acción de otro personaje.
      Verificar los enlaces sin exigir igualdad de IDs entre personajes.
- [ ] Actualizar tracker, notas y sidecars con los resultados confirmados.

### Entregable y cierre del primer hito

- Receta repetible y captura positiva del recorrido de Ash.
- Correspondencia explícita entre bytes UNI, direcciones RAM y consumidores.
- Primer lote de funciones en C revisadas contra ASM.
- Exportación offline de la acción consistente con la captura.
- Segunda acción y segundo personaje que delimitan qué se puede generalizar.

## Organización de la evidencia

Guardar logs/dumps locales en un directorio único por ejecución, por ejemplo
`artifacts/uni-decomp/ash-normal/<run-id>/`. Respetar las reglas del repositorio
para datos del juego; versionar recetas, herramientas y conclusiones.

Cada informe debe tener: pregunta, condiciones iniciales, procedimiento,
observaciones, conclusión, límites y siguiente paso. Cada afirmación relevante
debe apuntar a función/PC, offset UNI y evento cuando existan.

## Cómo decidir el siguiente paso

| Bloqueo | Acción |
|---|---|
| La acción no se repite | Ajustar receta de entrada/estado antes de ampliar sondas |
| Hay cero eventos | Confirmar cobertura del gancho, escena y ruta de ejecución |
| Hay datos pero no se sabe qué objeto los usa | Resolver identidad y alias del objeto |
| No coincide RAM con UNI | Seguir carga, copia o transformación del recurso |
| Una función es demasiado grande | Recuperar primero helpers y handlers alcanzados |
| Una interpretación falla en otro personaje | Documentar variante o revisar la hipótesis |
| El recomp bloquea la observación | Corregir el bloqueo o contrastar con Flycast |

## Primera sesión y continuación

La primera sesión cubre la etapa 0 y busca la primera lectura positiva de la
etapa 1. Su salida mínima es una receta, el actionID observado, el objeto real
y una lista justificada de puntos de instrumentación. Si esos datos no se
obtienen, dejar identificado el bloqueo; no prometer cerrar toda la cadena
en una sesión.

Después, avanzar por los enlaces demostrados hasta cerrar el primer hito.
El siguiente recorrido será una acción con contacto para estudiar cajas y
aplicación de daño. Sec18/Sec20 y KO/transiciones se retomarán con la misma
metodología y una escena que alcance sus consumidores.

El progreso se medirá por enlaces demostrados, funciones verificadas y campos
UNI explicados con procedencia. Cada sesión debe cerrar al menos una pregunta
o dejar un experimento reproducible que permita resolverla.
