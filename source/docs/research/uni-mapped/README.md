# Sidecars UNI mapeados

Estos JSON acompañan a los `.UNI` originales y no modifican sus bytes. Cada
archivo conserva el nombre de origen, hash SHA-256, directorio de secciones,
offsets absolutos y mapas con niveles explícitos de confianza.

Ash y Kim incorporan desde 2026-09-30 `runtime_evidence.native_uni_reads`,
con hash de traza, lecturas verificadas y relaciones con argumentos del objeto
cuando se demostraron. La receta de regeneración usa `--runtime-evidence`
explícitamente; una exportación estática no conserva esa evidencia. Ver
[el informe nativo](../animation/uni-native-first-chain-2026-09-30.md).

Estos 43 sidecars se regeneraron el **2026-10-19** con el parser de Sec10
arreglado (camina los registros como el runtime, ver
[la nota](../animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md)):
pasan de 20744 a **23858 animaciones** y de 134244 a **174015 registros**. El
`runtime_evidence` se volvió a montar en la misma regeneración: las trazas
nativas se re-analizaron con `scripts/analyze_recomp_uni.py` contra el sidecar
nuevo (244 observaciones de Ash y 187 de Kim, mismo reparto por acción) y las
claves de evidencia que no produce ningún script (`combat_contact`,
`creation_cpu_chain`, `nivose_lk_sec4_creation`, `projectile_air_contact`) se
conservaron tal cual del volcado anterior.
También conserva `character.file_index`, `character.roster_index` y el nombre
del catálogo local cuando existe; los índices 0x28+ quedan explícitamente sin
nombre para no confundir variantes del corpus con personajes confirmados.

El `box_id` de las cajas 0-3 sale enmascarado con `& 0x7F`, igual que lo lee
el runtime (`uni.c:3968`); las cajas 4-5 conservan el byte entero. Eso cambia
49 cajas del corpus (11 ficheros): antes se clasificaban con ids que no están
en la tabla de `boxtypes`. Ver
[`sec10-box-id-mask-2026-10-19.md`](../animation/sec10-box-id-mask-2026-10-19.md).

`0004_0000.UNI.mapped.json` es el sidecar principal de Ash. Incluye:

`corpus-index.json` resume los 43 sidecars, hashes, secciones presentes e
identidad de roster; 40 tienen nombre del catálogo local y tres índices de
variante permanecen sin nombre.

- Sec1–3, Sec4/Sec5 y Sec6–9 con offsets, entradas y rutas auxiliares. Sec4
  conserva cada word y sus comandos `A0xx` con offsets y operandos observados;
  sus nombres de gameplay siguen separados como unresolved.
- Cada acción de Sec5 conserva también el enlace resumido
  `actionID → Sec4 → animID → Sec10 records → Sec11 descriptors`, incluyendo
  offsets y resolución de `frame_id`.
- Sec10 con animaciones, registros, hitboxes y payloads extra segmentados por
  `xflags` usando los anchos de handlers recuperados en runtime. La frontera de
  cada registro la fija el decodificador del runtime (`uni_decode_animation`),
  no una firma de bytes: `length` es el tramo que ocupa el registro en la
  sección, `descriptor_index` y `descriptor_extras_hex` son los `second_extras`
  del descriptor 0 según la tabla primaria, y `extra_hex` es sólo la carga útil
  de handlers (nibble bajo + unidades `0x4000`/`0x8000`). Las colas no
  atribuidas (`extra_unclassified_tail`) quedan vacías en todo el corpus; se
  conserva el campo por si aparece una.
- Sec11–16 y Sec22 con descriptores, referencias de tiles, configuración,
  páginas SOSB/SOSP, tablas de coordenadas y capacidad de tiles. Los
  descriptores Sec11 incluyen offset absoluto y tamaño de cada registro.
- Sec17–20 con sus tablas estructurales y categorías por `actionID`.
  Sec18 incluye offsets absolutos de sus seis subtablas y de sus 256 cues
  cuando el directorio es válido; Sec20 incluye cada palabra `u16` con offset
  absoluto y representación signed/padding.
- La matriz de frame data de Ash y la ruta ejecutable de aplicación de daño.
  La evidencia runtime histórica conserva además los pares activos de
  receptores observados (`0x00/0x02`, `0x01/0x02`, `0x02/0x02`), sin promoverlos
  a daño por acción porque ese registro no contiene `actionID` ni selector UNI.

Los campos `confirmed`, `candidate`, `unknown`, `unresolved` y
`external-reference` se conservan separados. Las conclusiones de daño que no
están almacenadas en UNI apuntan a la ruta runtime documentada en
`ghidra_evidence.combat_damage_route`.

`ghidra_evidence.sec18_runtime_consumer` conserva la ruta estática del cursor
runtime asociado a `+0x208`: el getter `0x8C0BCD48` devuelve registros de 8
bytes que `0x8C0E82D0` recorre y clasifica por su byte alto. La asociación
exacta con subtabla, acción o cue de Sec18 sigue abierta hasta obtener una
lectura positiva en runtime.

El enlace runtime entre receptor y parámetros está auditado en
[`roster-selector-probe-2026-09-21.md`](../runtime/roster-selector-probe-2026-09-21.md):
`object+0xEA` coincide con el `charID` activo para Ash, Oswald y Gato, mientras
`object+0xDC` conserva el descriptor de rol del objeto.
Cada sidecar conserva además `receiver_character_catalog`, con los IDs del
roster, nombre disponible y nombre de archivo UNI esperado; las filas no
observadas en vivo permanecen marcadas como catálogo, no como daño medido.

La captura cruda de las tablas que alimentan esa ruta está en
[`ash-damage-tables-2026-09-21.json`](../runtime/ash-damage-tables-2026-09-21.json).
Conserva los selectores `+0xDC/+0xEA`, las tablas de estado y los registros de
parámetros leídos desde RAM; los registros que el estado no pobló permanecen
en cero y no se convierten en valores de daño.
También se conservan las capturas independientes de los slots 3 y 4, que
amplían los IDs observados a Malin/Benimaru y Gato:
`ash-damage-tables-slot3-2026-09-21.json` y
`ash-damage-tables-slot4-2026-09-21.json`.

El editor local incorpora el resumen en `/api/character_info?char=00`. Para
consultar el mapeo completo de un personaje usa
`/api/mapped_info?char=00`; añadir `&action=91` devuelve la fila de frame data
de esa acción sin alterar el `.UNI`.

En Ash hay 2.343 registros con payload extra (de 4.316 en total): todos quedan
segmentados por handlers, **0** tienen una cola posterior no atribuida y **0**
son más cortos que el ancho mínimo predicho por el modelo. Con la frontera del
runtime el reparto se cierra en todo el corpus (95.412 registros con payload,
0 colas, 0 truncados); antes del arreglo 269 registros de Ash arrastraban una
cola porque el parser se había desalineado. Estos estados se conservan por
registro y no se convierten automáticamente en cajas, daño o cancelamientos.

Regeneración reproducible (mapa estático):

```text
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped
```

Regeneración con evidencia nativa (Ash y Kim). `analyze_recomp_uni.py` vuelve a
derivar el `analysis.json` de cada captura contra el sidecar recién exportado
(el `metadata.json` guarda la ruta del UNI de la máquina original, así que hay
que apuntar `uni` al `fs_extracted` local) y luego se monta el sidecar con las
trazas. `--focus` sólo admite un valor (el último gana), así que Ash y Kim se
exportan en **dos invocaciones** separadas:

```text
python3 scripts/analyze_recomp_uni.py <run> --mapped <sidecar nuevo>   # por corrida
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped \
  --focus 0004_0000.UNI --runtime-evidence <analysis.json> [--runtime-evidence ...]
python3 scripts/export_uni_mapped.py fs_extracted --out docs/research/uni-mapped \
  --focus 0018_0007.UNI --runtime-evidence <analysis.json>
```

Las trazas de Ash (5 corridas: `close-88-early-jump`, `close-88-block`,
`action-writer-close-hit`, `first-whiff`, `ash-normal/run03`) y de Kim (1:
`kim-normal/run01`) están identificadas por el `trace_sha256` del
`events.ndjson`; el exportador rechaza evidencia con hash o fichero distinto.
