# Sec2: cierre del experimento por campo

Fecha: 2026-09-20. Investigación offline; sin sesiones Ghidra/Flycast.

## Reproducción

```sh
python3 scripts/analyze_sec2_layout.py fs_extracted --json /tmp/sec2-layout.json --report docs/research/animation/sec2-layout-experiment.md
python3 -m unittest discover -s scripts -p 'test_analyze_sec2_layout.py' -v
```

El JSON incluye SHA256 por archivo, valores u16 por posición, histogramas por
campo y exclusiones. El Markdown conserva los 124 campos comparados.

## Resultado y corrección de la muestra

40 archivos tienen Sec2 de 256 bytes y fronteras 8/104/200/216. Hay 25
posiciones u16 constantes y 99 variables en el payload. Los hashes distintos
por bloque son 37/40/27/19.

El informe inicial incluía incorrectamente `0083_0028.UNI`: comparte las cuatro
fronteras iniciales, pero su Sec2 tiene **320 bytes**. Truncarla a 256 ocultaba
64 bytes y falseaba el tamaño del último bloque. Se excluye explícitamente de
esta comparación; los otros dos UNI de sistema carecen de Sec2. Esto corrige
la afirmación anterior de 41 archivos con spans 96/96/16/40.

## Consumidores estáticos

Fuente: `disasm/ax3201p01_full.txt`, direcciones indicadas para reproducir la
inspección. La atribución a Sec2 usa el mapa del descriptor documentado en
`docs/architecture/formats/uni-animations.md` §3.6.

| Función | Operación observada |
|---|---|
| `0x8C0BC7F0` | Remapea slot, aplica stride 0x98, carga campo +0x20 y devuelve base + u16[índice] |
| `0x8C0BC848` | Llama al getter en BC866; suma 6 × u8(r6); devuelve word con signo de +2 (BC87E) |
| `0x8C0BC890` | Llama al getter en BC8B0; suma 6 × u8(r6); copia word +0 al puntero r7 y devuelve word con signo de +4 (BC8D6) |

Los dos bloques de 96 bytes admiten 16 registros de tres words cada uno.
La multiplicación por seis está demostrada por instrucciones; el rango válido
del índice y qué bloques seleccionan los callers todavía están abiertos. Los
bloques de 16 y 40 bytes no deben reinterpretarse enteros como esos registros.
No se encontraron `bsr` directos hacia BC848/BC890 en el listado: hace falta
resolver referencias indirectas, no concluir que las funciones están muertas.

## Contraste con física del webapp

Inspeccionado `webapp/kofxi_web/services/research.py`: `velocity` procede de
extras de frames y no es velocidad calibrada en píxeles/tick. Gravedad,
hitstun y blockstun no tienen medidas independientes integradas. Tampoco hay
una correspondencia demostrada entre índice de registro Sec2 y acción.

Por ello no hay una pareja de observaciones homologables para calcular una
correlación de física válida en este lote. Comparar todos los words con todos
los frames produciría coincidencias sin vínculo causal. El resultado negativo
queda registrado: ningún campo nuevo recibe nombre físico.

## Siguiente prueba concreta

Resolver cargas de literales que apuntan a BC848/BC890 y seguir r5/r6 en sus
callers. Registrar (slot, bloque, registro, destino del resultado). Si el destino
es posición o velocidad, contrastar entonces la misma acción y personaje con
medidas Atomiswave. La variante de 320 bytes requiere analizar su cola por
separado. El cruce nuevo confirma que `0x8C07D448` fija `r5=1` antes de la
llamada a `0x8C0BC848`, por lo que la ruta D114 solo alcanza el bloque `+0x68`;
no alcanza la entrada `3` (`+0xD8`) de `0083_0028.UNI`. Tampoco apareció una
llamada directa ni un pool hacia `0x8C0BC890`. Esto acota la cola extendida como
no alcanzada por la cadena demostrada, pero no la declara globalmente inactiva
mientras queden callers indirectos sin resolver. Este lote cierra comparación por campo y contraste estático inicial;
no cierra la semántica completa de UNI ni las mejoras del webapp.
