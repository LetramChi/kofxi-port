# Medición de handlers UNI con Ghidra en Windows

La consulta actual de REA confirma Ghidra **12.1.4** y JDK **21** disponibles.
Su interfaz raw no ofrece SH-4 y el puente Windows P0 tiene admisión más
restringida. Se ejecuta directamente el headless instalado, usando el lenguaje
`SuperH4:LE:32:default` y un proyecto aislado bajo
`artifacts/audit-20261022/ghidra-uni-extra-20261023`.

El import raw contiene los 8388608 bytes originales desde `8c00ff00` hasta
`8c80feff`. El SHA256 del bloque leído por Ghidra coincide con el de la ROM.
El campo image_base del Program raw queda en cero; la verificación de mapeo usa
las direcciones del bloque y sus bytes. Los perfiles, logs y temporales de
este proceso se redirigen a subdirectorios del workspace.

## Resultados

Se usa `-noanalysis`, seguido de disassembly/createFunction en las entradas de
la tabla original, con export de AddressSets y calls. No es un nuevo análisis
automático global del juego.

| Nibble | Entrada | Bytes de cuerpo |
| --- | --- | ---: |
| 1 | `8c083966` | 124 |
| 2 | `8c0839e8` | 130 |
| 3 | `8c083a70` | 134 |
| 4 | `8c083afc` | 154 |
| 5 | `8c083b9c` | 126 |
| 6 | `8c083c20` | 200 |
| 7 | `8c083cf2` | 136 |

La tabla anterior conserva el primer bloque medido. La ampliación cubre los
**29 destinos únicos** de las dos tablas originales de 16 slots, incluyendo
aliases de la tabla primaria. Sus AddressSets suman **3508 bytes**, sin
solapamiento mutuo; tres funciones tienen varios rangos disjuntos, que se
suman sin incluir sus huecos. El nibble 1 coincide con su medición histórica
de 124 bytes. Se incorporaron siete direcciones ausentes del inventario.
El inventario queda en **3753 direcciones y 3750 tamaños conocidos**. Faltan
`8c0556f0`, `8c075a2c` y `8c0cd9c4`.

El nibble 6 contiene dos llamadas directas (`8c083c8a` y `8c083cd2`) a
`8c0840fa`. El proyecto aislado las exporta sin función destino local; se
resuelven en el inventario combinado porque coinciden exactamente con una
entrada histórica medida de 66 bytes. Se conserva el export crudo y el detalle
de esta normalización. El tercer sitio es la llamada calculada `8c084ca6`,
sin destino estático. La cobertura de calls alcanza **3750 cuerpos/10143 sitios**.
No se pierde ningún sitio histórico único al reemplazar las filas de los
cuerpos medidos.

## Límites de reconciliación

La unión global histórica cubre 3737 cuerpos/592829 bytes y la alcanzabilidad
histórica conserva ese alcance. No se suma la medición independiente como si
ya se hubiera comprobado ausencia de solapamiento con todo ese proyecto.
La unión conjunta y la actualización de alcanzabilidad quedan pendientes.

Se añade al manifiesto una procedencia de tamaño y un estado específicos de
entradas runtime medidas, conservando la distinción frente al export antiguo,
auto-análisis y reconstrucciones de límites. Medir cuerpos no prueba semántica
C, aceptación runtime ni equivalencia de CPU.

[Datos, hashes y normalización](uni-extra-ghidra-bodies-2026-10-23.json).
[Estado actual de REA](rea-ghidra-availability-2026-10-23.json).
[Mediciones](../../decomp/kofxi/runtime_entry_body_measurements.tsv),
[rangos y bloque](../../decomp/kofxi/runtime_entry_body_ranges.tsv),
[calls originales](../../decomp/kofxi/runtime_entry_call_inventory.tsv).
