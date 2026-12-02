# Cómo retomar UNI y el laboratorio web

## Punto de entrada

Leer [plan vigente](uni-parallel-plan.md), [cadena de consumidores](sec2-indirect-findings.md)
y [comparación por campo](sec2-consumer-findings.md). Revisar `git status --short`:
Claude trabaja en otros módulos; preservar cambios concurrentes.

## Estado comprobado

- 40 UNI comparables: 25 campos u16 constantes y 99 variables en Sec2.
- Tipos 1/3 de Sec1 subtabla 4 seleccionan Sec3 subtabla 4 y Sec2 bloque 1.
  Hay 173 rutas filtradas, 92 pares archivo/registro Sec3, todas dentro del bloque.
  Los 539 ceros del barrido bruto no son seleccionados por ese filtro.
- D114 escribe en estructuras temporales de pila en los cinco callers vistos.
  El wrapper 0x8C081424, selector 2, devuelve salida+0; su significado sigue abierto.
- 276 mutaciones en memoria en 40 archivos pasan. Se cambia un bit de cada
  word de registros usados: el central afecta las rutas correspondientes; los
  vecinos son controles negativos. Valida sensibilidad, no efectos de combate.

## Reproducción desde la raíz

```sh
python3 scripts/analyze_sec2_layout.py fs_extracted --json /tmp/sec2-layout.json --report /tmp/sec2-layout.md
python3 scripts/trace_sec2_indirect.py decrypted/ax3201p01.fmem1.dec fs_extracted --json /tmp/sec2-indirect.json
python3 scripts/experiment_sec2_mutations.py fs_extracted --json /tmp/sec2-mutations.json
python3 -m unittest discover -s scripts -p 'test_*.py' -q
webapp/.venv/bin/python -m pytest webapp/tests -q
```

`src/uni_sec2_routes.py` comparte el lector entre scripts y API. El escáner de
llamadas sólo detecta pares adyacentes; no es un análisis completo de flujo.
La prueba de mutaciones no escribe UNI, ROM ni DB. Los JSON de /tmp son
regenerables, no persistentes; la imagen y el corpus no se añaden a Git.

## Ver las mejoras del webapp

`/api/characters/{id}/research` incluye `structure.sec2_routes`. Abrir
`/research.html` → «Rutas Sec1 → Sec3 → Sec2»: registros, tipo, valor y estado.
La descarga JSON incluye las rutas. Los exports antiguos muestran un aviso.

Arranque con DB/configuración según `webapp/README.md`:

```sh
webapp/.venv/bin/python -m uvicorn kofxi_web.api.main:app --app-dir webapp --port 8273
```

Para actualizar el sitio estático, revisar su destino y usar `make export-viewer`
según ese README. Esta pasada no regeneró dist ni desplegó. Se verificaron
API/export con tests; falta inspección visual interactiva en navegador.

## Próxima sesión

Avance más reciente: +0xEC ya figura como actionID en runtime-globals.md;
E3A8 copia EC→EE y F0→EC, luego limpia F0 a FFFF. E6346 compara +0x224
con EC y E63C4 actualiza esa copia. Priorizar identidad de objetos y contraste
del valor Sec2 con IDs de acción. Evitar etiquetar cancel/hitstun prematuramente.

Prioridad más reciente: seguir escritores de objeto+0xEC y consumidores de
objeto+0x224 / bit 0x4000 de +0x238. El bloque E6388–E6412 compara +0x24C
con +0xEC y lo limpia condicionalmente; el informe contiene pseudocódigo local.
El escáner ahora incluye 18 candidatos de cargas del literal 0x24C, varios
son offsets de pila: no atribuir todos a la misma estructura.

Actualización: el laboratorio ya permite seleccionar un segundo personaje y
comparar valores por índice Sec2 referenciado. Cero y ausencia son distintos;
no supone igualdad semántica de acciones. Falta CSV e inspección visual.
El wrapper ya tiene tres callers resueltos: selector 2 escribe objeto+0x24C,
0 escribe +0x248 y 1 escribe +0x24A. Priorizar origen del objeto y lectores de
esos campos; los pasos históricos siguientes quedan como contexto.

1. Buscar literales/callers hacia 0x8C081424; seguir el cuarto argumento y el uso
   de r0 al retornar. Registrar destinos antes de asignar nombres físicos.
2. Añadir comparación entre personajes con estados ausente/no compatible y
   procedencia; luego exportación CSV de diferencias.
3. Seguir tareas 4/5 del plan: dispatch y variantes.

## Límites que deben conservarse

0083_0028.UNI tiene Sec2 de 320 bytes: no truncarla a 256. Las capturas históricas
de `uni-animations.md` §3.8 no justifican llamar a la salida hit-properties.
Estructura y mutaciones del lector no prueban ejecución ni física. Contar rutas
y referencias únicas por separado, porque varias rutas pueden leer el mismo word.

## Continuación 2026-09-21

Nuevo [contraste Sec2 con acciones](sec2-action-domain.md): 173/173 rutas
coinciden con registros del primer bloque Sec5; 92 words únicos por archivo,
130 rutas con tipo 1 y 43 con tipo 0, todas con entrada no nula. Valores
predominantes 176/177. Script `scripts/compare_sec2_actions.py`, con hashes y
límites de bloque, y tests offline. Compatibilidad numérica, no prueba causal.
Pendiente: identidad del objeto y lectores de bit 0x4000 en +0x238.

## Continuación: lectores del flag

[Informe de consumidores](sec2-flag-consumers.md): bit 0x4000 de +0x238
habilita en E826A la carga +0x248/+0x24A y, junto a bit 0x80, una ruta que
copia +0x228→+0x22A y cambia +0x210/+0x220 en E8A94. E806C escribe +0x24C
y vecinos sobre el mismo argumento r5. Tabla 131D38, índices 9/10, contiene
E806C/E82D0; dispatch en E46B2 y E722C. Falta cerrar alias con E6290/E3A8.
Script `trace_sec2_flag_consumers.py`; 12 tests Sec2 pasan.

## Continuación: objeto común y selector resueltos localmente

[Cadena de dispatch](sec2-dispatch-object.md): E24E4 pasa el mismo objeto a
E6290, E4660 y E46C4; sus tablas conectan escritor y ambos lectores del flag.
Byte 128..175 → categoría 9/E806C; 176..191 → categoría 10/E82D0; ambos usan
E8962 en segunda tabla. El retorno 2 habilita repetición en el caller.
15 tests Sec2 pasan. Pendiente preciso: registro global fila+0 frente a
fila+0x14+4*slot; los getters de consumidores y escritor E3A8 difieren, no
suponer igualdad. Seguir escritores de esos punteros y descriptor +0xDC.

## Continuación: alias por selección y descriptor

[Registro de objetos](sec2-registry-alias.md): CAB5E copia un puntero de
CC0C+stride*g+4*s a CBF8+stride*g, usando el índice de CBA7+stride*g.
CAD06→07961E escribe DC con grupo/slot del mismo objeto. Esto cierra la
igualdad de getters cuando el descriptor corresponde al slot seleccionado;
no afirma igualdad para cualquier descriptor. Otra ruta 075764/075778 actualiza
puntero e índice. Script `trace_sec2_object_registry.py`; 19 tests Sec2 pasan.
Siguiente: lectores +248/+24A y origen de salida+8/+10 en D114; captura
conjunta pendiente. No confundir este registro con el de handlers/IRQ.

## Continuación: máscara/selector de entradas

[Vecinos de Sec2](sec2-neighbor-inputs.md): salida+8 = Sec1.word[+10]&3F00;
salida+10 = Sec1.word[+4]>>8. Alimentan obj+248/+24A y E483C→8104C→8111C→
BC1C, que actualiza estado actual/previo y flancos de entrada. E2862 llama
E483C desde el mismo caller común. En las 173 rutas: selectores 4/8/0/19,
todos <35; máscaras principalmente 0400/0800. No son parámetros de Sec2.
22 tests pasan. Pendiente: lectores de 8C21408C y papel CPU/reproducción/otro;
no asignar botones/direcciones concretos todavía.
