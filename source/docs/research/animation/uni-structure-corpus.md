# Inventario completo del corpus UNI

Este informe fija el estado verificable del corpus disponible en
`fs_extracted/`. Se generó con `scripts/audit_uni_structure.py` el 21 de
septiembre de 2026. La auditoría valida directorios, offsets y límites; una
estructura reconocida no implica que su semántica de gameplay esté resuelta.

> **Nota (19 octubre 2026):** los conteos de Sec10 de este informe son los del
> parser viejo, que delimitaba los registros con una heurística de firma y
> perdía registros reales. El parser ya camina como el runtime (ver
> [`sec10-segmentacion-parser-vs-runtime-2026-10-19.md`](sec10-segmentacion-parser-vs-runtime-2026-10-19.md))
> y los 43 sidecars se regeneraron con él: Sec10 pasa de 20744 a **23858
> animaciones** y de 134244 a **174015 registros** (39.771 más), o sea de 27
> registros / 6 animaciones por fichero (la variante `0083_0028.UNI`, sin Sec0) a
> 5234 / 668 (`0006_0001.UNI`, Oswald). Las cifras de las demás secciones no
> cambian.

## Cobertura del corpus

- 43 archivos `.UNI` analizados.
- 43/43 directorios válidos; no hubo errores de truncamiento, offsets o
  terminadores.
- IDs observados: 1–20 y 22. La sección 21 no aparece en ningún archivo.
- 40 archivos tienen entrada de configuración (ID 0); tres variantes la
  omiten: `0083_0028.UNI`, `0087_0030.UNI` y `0089_0031.UNI`.
- La presencia no es uniforme: Sec1, 13–16, 18–19 aparecen en 40 archivos;
  Sec6 en 30; Sec7 y Sec8 en 31; Sec9 en 32; Sec20 en 30. Sec10–12 y Sec22
  aparecen en los 43.

## Inventario por sección

| ID | Archivos | Tamaño observado (bytes) | Estado de lectura |
|---:|---:|---:|---|
| 1 | 40 | 576–1888 | tabla u16 con límites observados |
| 2 | 41 | 256–320 | tabla u16 con límites observados |
| 3 | 41 | 1408–1440 | tabla u16 y rutas Sec1→Sec3→Sec2 en casos compatibles |
| 4 | 41 | 4032–7072 | tabla de scripts; referencias A001 candidatas |
| 5 | 41 | 288–5184 | inventario de bytes; estructura parcial |
| 6 | 30 | 64–1824 | tabla de scripts; referencias A001 candidatas |
| 7 | 31 | 32–224 | inventario de bytes; estructura parcial |
| 8 | 31 | 32–768 | tabla de scripts; referencias A001 candidatas |
| 9 | 32 | 32–96 | inventario de bytes; estructura parcial |
| 10 | 43 | 4704–128192 | tabla de animaciones, frames y extras; huecos medidos |
| 11 | 43 | 2496–158112 | descriptores de tiles parseados |
| 12 | 43 | 32 | inventario de bytes |
| 13 | 40 | 130496–381792 | contenedor SOSB/SOSP parseado |
| 14 | 40 | 320–416 | inventario de bytes |
| 15 | 40 | 11744–228544 | contenedor SOSB/SOSP parseado |
| 16 | 40 | 32–224 | inventario de bytes |
| 17 | 41 | 1344–3968 | tabla u16 con límites observados |
| 18 | 40 | 12288–24736 | inventario de bytes |
| 19 | 40 | 1184–3616 | inventario de bytes |
| 20 | 30 | 32–288 | inventario de bytes |
| 21 | 0 | — | ausente en todo el corpus |
| 22 | 43 | 12194–1293474 | payload inventariado; semántica de bytes abierta |

## Resultados de las hipótesis reproducibles

La hipótesis de tabla u16 (primer u16 como límite de tabla y offsets relativos)
es válida y monótona en todas las apariciones de Sec1, Sec2, Sec3 y Sec17.
El modelo de scripts encuentra 8.871 candidatos A001 en Sec4, 395 en Sec6 y
264 en Sec8; 7.732, 253 y 170 respectivamente apuntan a IDs de animación que
el parser de Sec10 reconoce. Son referencias candidatas: los bytes A001 también
pueden ser argumentos y no demuestran ejecución ni una ruta desde una acción.

Sec10 contiene entre 3.025 y 4.023 registros parseados en los personajes
completos (con la frontera del runtime: 27 a 5234 en los 43 ficheros, ver la nota
de arriba). La cobertura restante incluye bytes extra y huecos con datos distintos
de `00`/`FF`; esos spans se conservan en el JSON de auditoría y en la webapp como
evidencia sin nombre semántico.

## Reproducir y consumir la evidencia

```bash
python3 scripts/audit_uni_structure.py fs_extracted \
  --json /tmp/uni_structure.json \
  --report /tmp/uni_structure.md
```

La API `GET /api/characters/{id}/research` expone el mismo inventario por
personaje en `structure.section_inventory`, incluyendo `section_id`, presencia,
offset, tamaño, SHA-256, parser aplicado, nivel de confianza y detalle de la
hipótesis cuando existe. `research.html` muestra las 22 filas posibles para que
una ausencia sea visible y no se confunda con un parser incompleto.

## Límites

El corpus permite afirmar presencia, límites, diversidad y algunas relaciones
estructurales. No permite afirmar por sí solo el significado de Sec5, Sec7,
Sec9, Sec12, Sec14, Sec16, Sec18, Sec19, Sec20 o Sec22, ni convertir candidatos
A001 en rutas ejecutadas. La documentación de gameplay debe citar una fuente de
runtime o marcar la afirmación como hipótesis.
