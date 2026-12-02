# Nibble 4 de UNI: dos enteros con escalas distintas

## Aceptación integrada

El reemplazo opt-in termina el replay con **89 entradas y 89 retornos**.
Conserva los 23 campos de 3651 frames, los 20 archivos binarios y las huellas
de los 3360 renders. Los binarios incluyen ocho pares RAM/CPU, WAV, flash de
consola final y flash AMD inicial/final. El control usa el mismo ejecutable sin
reemplazos. [Resultado individual](uni-nibble4-integrated-replay-2026-10-23.json).

La composición de los nibbles 1/4/5 también conserva esos datos: 5228/89/13
entradas y retornos, respectivamente. [Resultado conjunto](uni-nibble1-4-5-composition-2026-10-23.json).
Los tres siguen opt-in, sin activación por defecto ni por `all`.

`scripts/compare_uni_override_replay.py` exige contador positivo esperado,
ambos streams completos, snapshots finales RAM/CPU, igualdad binaria y huellas
gráficas. Una prueba negativa con 90 entradas esperadas rechaza correctamente
la captura real de 89 (`artifacts/audit-20261022/nibble4-counter-negative.json`).

## Recuperación

`uni_extra_scaled_pair16` recupera la entrada original `8c083afc`, observada
89 veces en el replay Duck/Gato (5 en modo 1 y 84 en modo 2). El helper semántico
y la variante con registros son dos vistas de la misma entrada original.

## Contrato recuperado

Lee dos s16 consecutivos incluso cuando el modo bajo no escribe destino.
El primero se escala ×256 y el segundo ×16. Devuelve 4 bytes consumidos.

| Modo bajo | Primer valor | Segundo valor | Otros efectos sobre destino |
| --- | --- | --- | --- |
| 1 | `+0x18` | `+0x20` | limpia `+0x28/+0x40/+0x34`; byte `+0x30=1` |
| 2 | `+0x1c` | `+0x24` | limpia `+0x2c/+0x44/+0x38`; byte `+0x31=1` |
| otros | sin escritura | sin escritura | conserva lectura de ambos operandos y prologue |

La variante de registros conserva 20 bytes de stack, el cursor local avanzado
dos bytes entre lecturas, temporales/T y 39 sitios de acceso con PC original.
Recarga destino y operandos guardados en stack en el orden original, para no
perder efectos de solapamiento. Las cuentas del runtime son 49/51/27 ciclos
para modos 1/2/otros, sin atribuirlas a mediciones de hardware.

## Comparación dirigida

Pasan 660436 casos semánticos: todos los primeros u16 con tres patrones del
segundo, todos los segundos u16 con dos fronteras de signo del primero, y
productos de fronteras/aliases/solapamientos. No se enumeran los 2^32 pares.
Pasan también 864 casos de registros/stack con RAM completa, 160 RAM/MMIO por
la API y otros 160 por el adaptador vivo, callback de entrada, 288 casos IRQ
(12 IRQ/RTE por ruta) y cuatro retornos no locales. Se vuelven a ejecutar las
suites de los nibbles 1 y 5. [Resultados y hashes](uni-nibble4-contract-2026-10-23.json).

El PC de la instrucción RTS y la representación de destino de retorno de la API
se verifican separadamente. El intérprete comparte helpers del runtime; no es
una prueba independiente de SH-4. Quedan excepciones por accesos inválidos,
todos los dispositivos y cobertura más amplia de las rutas UNI.

La activación es explícita con `KOFXI_C_FUNCS=uni_extra_scaled_pair16`; no se
añade al arranque por defecto ni a `all`. La aceptación integrada necesita
replay sin divergencias y contador positivo, y se registra por separado.

## Corrección del inventario

Esta entrada y las de los nibbles 2/3/6/7 faltaban del inventario anterior.
Se corroboran con los punteros originales de `8c12a7e0` y las llamadas observadas.
Se incorporan las cinco direcciones sin inventar tamaños Ghidra: quedan 3746
direcciones conocidas y 3737 tamaños medidos (9 pendientes). No se presentan
las otras cuatro entradas como C recuperado. [Censo y ROM](uni-runtime-entry-census-2026-10-23.json).

```powershell
build/recomp-win-window/kofxi_verify_uni_extra_scaled_channel16.exe decrypted/ax3201p01.fmem1.dec --pair
build/recomp-win-window/kofxi_verify_uni_extra_entry_irq.exe decrypted/ax3201p01.fmem1.dec --pair
```
