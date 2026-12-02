# UNI: resultados y próximos experimentos (2026-09-20)

Se ejecutaron cuatro experimentos offline sobre los **43 UNI** de
`fs_extracted/`, sin Ghidra ni Flycast. El [informe completo](uni-structure-experiments.md)
incluye matriz por sección y hashes del corpus. No se cambió el parser canónico
ni se modificaron ROMs, UNIs o la base del webapp.

## Reproducción

```sh
python3 scripts/audit_uni_structure.py fs_extracted \
  --json /tmp/uni-structure-audit.json \
  --report /tmp/uni-structure-audit.md
python3 -m unittest discover -s scripts -p test_audit_uni_structure.py -v
```

El JSON conserva offsets, tablas candidatas, referencias individuales y diez
huecos máximos por archivo. Los offsets internos son relativos a su sección;
sumar `sections[id].offset` para obtener la posición dentro del UNI.

## Hallazgos estructurales

1. **La entrada de configuración es opcional.** El directorio general empieza
   en +4 y contiene `u32 count` entradas empaquetadas seguidas de `FFFFFFFF`.
   En los 40 personajes la primera entrada tiene ID 0 y apunta al bloque de
   configuración; no es un campo independiente obligatorio. Los otros tres
   archivos omiten esa entrada: `0083_0028.UNI`, `0087_0030.UNI`,
   `0089_0031.UNI`. Este modelo pasa los 43 directorios sin errores de límites
   o IDs duplicados. El parser actual interpreta siempre +4 como config_offset
   y, por ello, no es un lector general de todas estas variantes.

2. **La capacidad de Sec10 no siempre es 1024.** `0083_0028.UNI` tiene
   `u32[0] = 64`; `0087_0030.UNI` y `0089_0031.UNI` también son variantes
   pequeñas. El lector ahora usa ese valor para calcular `4 + capacity*4`, y
   recupera 6, 38 y 12 animaciones parseables respectivamente. Forzar 1024
   entradas producía spans solapados; esa regresión queda cubierta por el
   auditor. Las variantes aún necesitan validación semántica adicional.

3. **Tablas u16 directas en Sec1/2/3/17.** La hipótesis «primer u16 = longitud
   de tabla, valores = offsets relativos a sección, FFFF = ausente» pasa límites
   y monotonía en todos los archivos que contienen cada sección. Generaliza
   estructuralmente el acceso de Sec1/Sec3 ya documentado; no prueba la
   semántica de todos los subíndices.

4. **Sec2 conserva las mismas cuatro fronteras en los 41 archivos que la
   contienen:** offsets `[8, 104, 200, 216]`. En 40 archivos la sección termina
   en 256 bytes y los spans son `[96, 96, 16, 40]`; `0083_0028.UNI` termina en
   320 bytes y extiende la cola desde `0xD8` a 104 bytes. Esa cola adicional
   sólo contiene `0x00`/`0xFF` en la muestra disponible y queda como reserva
   compatible, no como semántica demostrada. Esto permite comparar posiciones
   homólogas sin adivinar una única estructura de 256 bytes. Aún no demuestra
   que los bloques de 96 bytes sean arrays de 16 registros de 6 bytes, ni que
   sus campos sean constantes de física.

5. **Sec6 y Sec8 admiten la estructura de scripts de Sec4:** 30/30 y 31/31
   tablas presentes, respectivamente. Sus patrones alineados `A001 + u16`
   añaden **371 pares archivo–animID**, en 33 archivos, respecto al mismo
   barrido sobre Sec4 (se cuentan sólo destinos parseados). En Ash, Sec8
   aporta anims **145, 165 y 192**, al inicio de scripts 0, 7 y 8, en offsets
   de sección **22, 186 y 216**. Esto descarta tratar Sec8 simplemente como
   un bloque de constantes de daño. Falta demostrar dispatch y ejecución;
   la búsqueda general de A001 puede confundir argumentos con opcodes.

## Qué falta cubrir realmente

En las 43 Sec10 compatibles, la unión de spans del parser deja **599.864 bytes
sin atribuir**. Otros **654.480 bytes** sí se conservan como extras opacos.
Estos dos números miden cosas distintas: bytes fuera de spans y bytes dentro
de spans sin interpretar. Headers/cajas reconocidos tampoco garantizan
semántica correcta en todo el roster: siguen sujetos a la firma heurística.

Los huecos incluyen padding, colas cortas no retenidas y regiones largas que
el parser no segmenta. No es válido llamarlos todos «frames nuevos», ni sumar
estos valores para dar un porcentaje de gameplay descifrado. El experimento
de cobertura no demuestra significados de daño, gravedad o hitstun.

## Orden para continuar hacia un formato completo

1. Validar semánticamente las animaciones recuperadas de las variantes pequeñas;
   verificar sus referencias desde Sec4/Sec6/Sec8 y no sólo la firma de frame.
2. Levantar el dispatch de Sec7→Sec6 y Sec9→Sec8 como **hipótesis a probar**;
   cruzar sus índices y consumidores offline antes de ampliar `action_animations`.
3. Comparar por campo los cuatro bloques de Sec2 y buscar sus consumidores
   en el listado SH-4. Cambiar un campo en una copia sólo será una prueba de
   gameplay si se mide su efecto en una ejecución controlada.
4. Resolver las fronteras de extras de Sec10, empezando por los huecos más
   grandes. Usar como controles las animaciones con evidencia runtime previa;
   no relajar firmas para «recuperar» registros sin controlar falsos positivos.
5. Seguir consumidores para vincular campos a posición/velocidad, vida,
   reacción y recursos. La estructura del archivo por sí sola no distingue
   daño de un ID de efecto o una referencia de script.

**Estado:** estructura más amplia y casos refutables identificados; formato
completo y semántica de combate aún no determinados. Siete pruebas sintéticas
validan directorios, controles negativos, bases relativas, contabilidad de
spans y capacidades variables.
