# Plan paralelo UNI, física y webapp

Actualizado: 2026-09-20. Este plan no depende de Ghidra ni de una sesión de
Flycast; cada resultado debe poder reproducirse con la imagen, los UNI y el
webapp local.

## Objetivo

Último cruce: +0xEC es actionID según documentación runtime; escritor E3A8
conserva EC en EE y aplica F0 como nueva acción. +0x224 se compara con EC
y se actualiza como copia en el consumidor. Sigue pendiente identidad del objeto
y semántica precisa de la condición procedente de Sec2.

Última investigación: localizado consumidor E6388–E6412 que compara +0x24C con
+0xEC, usa cero como caso especial y puede limpiar +0x24C/cambiar flags. Ver el
último apartado de sec2-indirect-findings.md. Próximo objetivo: escritores de
+0xEC y consumidores de +0x224 / bit 0x4000 de +0x238.

Guía para retomar: [uni-resume.md](uni-resume.md).

Llegar a una representación navegable de `acción → script → animación →
parámetros físicos`, manteniendo separados los hechos estructurales de las
hipótesis semánticas.

## Ampliación priorizada: estado vigente

Los avances inferiores conservan la secuencia histórica; esta lista refleja
las tareas actuales.

1. **Webapp:** integrado visor por personaje de rutas Sec1→Sec3→Sec2, valores
   s16, estados y evidencia estática, incluida en descarga JSON. Pendientes
   comparación entre personajes, diferencias por campo y CSV. No desplegado.
2. **Uso final:** seguir callers de 0x8C081424, selector 2, y clasificar destino
   (recurso, temporización, movimiento u otro). Entregable: cadena de lecturas
   y escrituras con ABI, direcciones y límites de confianza.
3. **Cambios controlados:** ejecutadas 276 mutaciones sobre copias en memoria
   de 40 archivos; 276 pasan. Cambiar el word central altera las rutas que lo
   leen; modificar words vecinos no altera el resultado. Prueba de sensibilidad
   del lector estático, sin inferencia causal sobre gameplay. Runtime pendiente.
4. **Sec7→Sec6 y Sec9→Sec8:** contrastar índices, límites y consumidores sobre
   el corpus. Entregable: referencias válidas, inválidas y ausentes por archivo;
   buscar A001 por sí solo puede confundir argumentos con instrucciones.
5. **Excepciones y huecos:** analizar los 64 bytes adicionales de Sec2 en la
   variante de 320 bytes y clasificar huecos de Sec10. Entregable: spans con
   origen y controles negativos, sin etiquetar automáticamente frames nuevos.

Las partes 2, 4 y 5 pueden investigarse independientemente del frontend.

Último avance: comparación entre dos personajes integrada en research.html para
los índices Sec2 referenciados, distinguiendo cero de ausencia. CSV pendiente.
El selector 2 de 0x8C081424 se sigue hasta un store en objeto+0x24C; los
selectores 0/1 escriben +0x248/+0x24A. Próximo paso: lectores y origen de ese
objeto; aún no se asignan nombres físicos. Ver sec2-indirect-findings.md.

## Avance ejecutado: comparación Sec2

Continuación: [llamada indirecta Sec3→Sec2](sec2-indirect-findings.md).
Resuelta D450→BC848: selecciona bloque 1, índice derivado del byte alto de
Sec3 subtabla 4, y escribe en salida+0. El cruce produce 101 referencias dentro
del bloque y 539 ceros pendientes de análisis de alcanzabilidad. Próximo paso:
identificar la estructura de salida de 0x8C07D114 y sus callers.

Avance siguiente: encontrados cinco call sites, todos con salida temporal en
pila. Aplicado el filtro de tipos 1/3 de Sec1: 173 rutas en 40 archivos, todas
dentro del bloque Sec2, ninguna hacia los 539 ceros. Ver la continuación del
informe. Pendiente inmediato: consumidores del wrapper 0x8C081424, selector 2,
que devuelve salida+0. Semántica física y mejoras de interfaz siguen abiertas.

Completado el barrido por campo y contraste de consumidores inicial. Véanse
[resultados](sec2-consumer-findings.md) y [matriz](sec2-layout-experiment.md).
La muestra homogénea corregida es de 40 archivos: 25 campos u16 constantes y
99 variables. La variante de 320 bytes queda excluida explícitamente. Las
pruebas cubren variación, signo, corpus vacío y rechazo de fronteras distintas.
La correlación física queda pendiente de un vínculo registro–acción y medidas
independientes; el webapp todavía no proporciona ambos. El próximo paso es
resolver callers indirectos de BC848/BC890. Las tareas A y C siguen abiertas.

## Líneas de trabajo

### A. Estructura completa de UNI

Estado: parser generalizado a directorios con/sin configuración y capacidades
variables de Sec10. El mapa estático de consumidores confirma Sec2 en `+0x20`
y un dispatcher compartido para Sec4/Sec6/Sec8.

Próximos pasos:

1. recuperar callers indirectos de los getters (`jsr @rN`);
2. validar tablas Sec6/Sec8 contra Sec7/Sec9;
3. clasificar huecos de Sec10 sin convertirlos automáticamente en frames;
4. cerrar un informe de cobertura por personaje.

### B. Sec2 y parámetros de pelea

Estado: cuatro fronteras repetibles en `0x08/0x68/0xC8/0xD8`, con spans
`96/96/16/40` en los 40 archivos comparables de 256 bytes. El análisis mide
variación por bloque y por campo; la variante de 320 bytes se trata aparte.

Próximos pasos:

1. comparar por campo u16 entre personajes;
2. cruzar variación con acciones, velocidad, salto, reacción y hitstun del DB;
3. buscar consumidores SH-4 compatibles;
4. sólo entonces publicar nombres físicos con confianza y evidencia.

### C. Webapp

Estado: `/api/characters/{id}/research` ya expone directorio, tablas u16,
rutas Sec4 y candidatos Sec6/Sec8.

Próximos pasos:

1. añadir comparación de dos personajes;
2. visualizar descriptor `0x98` y rutas de sección;
3. exportar CSV/JSON de campos Sec2 y animaciones huérfanas;
4. mostrar nivel de confianza y fuente de cada etiqueta.

## Criterio de avance

Cada lote debe dejar: (a) script reproducible, (b) salida Markdown/JSON, (c)
tests offline, y (d) una lista explícita de lo que todavía no está demostrado.

## Dependencias y límites

El significado final de daño, gravedad o hitstun requiere consumidores runtime o
correlaciones controladas. El main loop de Claude puede confirmar esas rutas más
adelante, pero no bloquea los análisis estructurales de A/B/C.

## Avance 2026-09-21: dominio de acciones

[Contraste reproducible](sec2-action-domain.md): los 173 valores Sec2 filtrados
caben en registros del primer bloque Sec5 del mismo personaje (92 words
únicos por archivo). 43 rutas apuntan a registros tipo 0 con entrada no nula;
no deben descartarse. Falta cerrar identidad de objetos y validar ejecución.

## Avance: lectores del bit 0x4000

[Dos lectores inspeccionados](sec2-flag-consumers.md): gate de carga de
+0x248/+0x24A y gate de cambio de control/copia +0x228→+0x22A. Resuelta
entrada indirecta E806C/E82D0 por tabla 131D38, índices 9/10. Siguiente tarea:
seguir selector y puntero objeto en dispatch E46B2/E722C; alias global pendiente.

## Avance: identidad local y selector de dispatch

[Informe](sec2-dispatch-object.md): mismo objeto en la cadena E24E4→E6290 /
E4660 / E46C4; tablas 131D38/131D88 enlazan los consumidores. Rangos de byte
128..175 y 176..191 seleccionan categorías 9/10. Alias con escritor E3A8 sigue
abierto: getters consultan fila+0 frente a fila+0x14+4*slot del registro global.
Siguiente paso: escritores del registro y descriptor +0xDC. Script ampliado
exporta 256 rutas; 15 tests Sec2 pasan.

## Avance: alias condicional del registro de objetos

[Stores y descriptor](sec2-registry-alias.md) resuelven el vínculo pendiente:
entrada seleccionada copia un slot y DC codifica ese grupo/slot. La igualdad
con el getter de E3A8 vale para el descriptor del slot seleccionado. No es
una garantía para todas las llamadas. Segunda actualización de selección
inspeccionada en 075764/075778; 19 tests Sec2 pasan. Priorizar semántica de
lectores +248/+24A y de salida+8/+10 de D114, con runtime aún pendiente.

## Avance: vecinos conectados con generación de entradas

[Origen y consumidor](sec2-neighbor-inputs.md): 248/24A proceden de Sec1 y
alimentan máscara/selector hacia BC1C, con estado anterior/actual y flancos.
173 rutas compatibles con lookup directo; 22 tests Sec2 pasan. Sec2 sigue
siendo el valor de comparación de acción que condiciona esa ruta. Próximo
paso: lectores del estado en 8C21408C y clasificación de su controlador.
