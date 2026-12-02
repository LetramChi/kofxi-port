# R01 — Prototipo `0C3B34` y bloqueo local de composición por pila observable

Base: `3cde2d9`. Se escribe el cuerpo C semántico de `0C3B34`, reutilizando
asignación/init (`0B16D4` y su cadena), animación (`0825E4`), propiedad (`0BCA62`),
offset FPU (`08D170`) y cleanup (`0B1788`) ya recuperados. Se conservan callbacks
para `0939B0`, `0BF808`, `0A2060` y `0C62D6`.

**Resultado: composición RECHAZADA.** El prototipo queda `lifted`, no comparado
ni aceptado, y **no se selecciona en `0C6338`**. Su API y modo handler-only se
conservan explícitamente como experimento fallido para continuar el diagnóstico.
El dispatcher sigue llamando al handler original para `003A/003B/004A`.
A029 conserva sus seis puentes. Esto es un bloqueo de este contrato, no un
impasse global ni un motivo para declarar el objetivo imposible.

## Modelo intentado

Los argumentos siguen siendo un cursor guest de words; las dos words ajustadas
por `0BF2B8` representan locales del frame original. Se guardan además copias
de las words originales para los finalizadores. Actor y argumento RAM deben
estar separados del marco guest; FPSCR de comparación es cero, sin extender
esta prueba a PR/SZ distintos de cero.

El cuerpo intenta conservar ambas asignaciones, sus caminos de error y cleanup,
la animación especial del selector 74 y la general de 58/59, los stores de
descriptor/flags/posición/offset y ambos finalizadores. No se recortan ramas
para hacer pasar el caso. Sin embargo, cambiar el historial de frames guest
al usar locales host no es equivalente para todos los callees restantes.

## Fallo reproducido, sin modificar filtros

En llamada directa `0C3B34`, actor `0x8C197594`, selector `003A`, words cero,
sobre el snapshot completo del frame 3650:

```text
RESOURCE_BRIDGE begin target=8c0bf808 ... accesses=5870 sp=8c00e000
RESOURCE_BRIDGE end   target=8c0bf808 ... accesses=5905
access[5875] SH4 write 8c13dbe0/4 8c19150c
access[5875] C   write 8c13dbe0/4 41474553
```

También divergen los stores siguientes en `8c13dbe4` (`DA000000` frente a
`67676767`) y `8c13dbe8` (`00000000` frente a `67676767`). Antes de ese punto,
el retorno coincide y el prefijo de 5875 accesos externos coincide; eso **no**
equivale a aprobar el estado final ni el resto de actores/rutas.

Logs originales: `artifacts/a029-handler-first.stdout.txt` y `.stderr.txt`
(PowerShell UTF-16). Diagnóstico sin la decoración de errores PowerShell:
`artifacts/a029-handler-diag.stdout.txt` y `.stderr.txt` (UTF-8).
`KOFXI_DIAG_RESOURCE_BRIDGES=1` muestra rangos de accesos por callback para
localizar el primer mismatch; no cambia argumentos ni filtros del comparador.

## Fuente emitida que explica la dependencia

Cadena concreta: **`0C3B34 → 0BF808 → 010978 → 02A4C0`**.

- `010978` reserva un frame de 300 bytes tras guardar r13/PR. Escribe tres
  words de cabecera en offsets de frame **252, 256, 260** y prepara vértices.
- Llama a `02A4C0` con `r4=frame+108`. Ese consumidor lee su contexto en offsets
  144, 148, 152 y **156**. El último corresponde a **frame+264**, que el emisor
  no inicializa en `010978` antes de la llamada.
- El store en `02A4DC` copia esa word a **`8C13DBE0`**, exactamente la primera
  divergencia dinámica. El consumidor usa también campos float del contexto
  (por ejemplo offsets 112/116/120), que corresponden a otro tramo del mismo
  frame no preparado por `010978`, y produce words de color.

Por tanto no son «tres words de padding que podemos ignorar»: la primera es
una copia de estado de pila previo y otras salen de cálculos sobre campos de
pila. No hay aquí prueba independiente de que esos datos no afecten al render
o a consumidores posteriores. **No añadir una exclusión RAM/trace para taparlo.**

El callback genérico arranca en SP `8C00E000` con un contexto nuevo, mientras
el original llega desde el frame de 52 bytes de `0C3B34`, y arrastra spills de
sus callees anteriores. Conservar solo r4–r6 o poner a cero el frame no conserva
esos efectos. Falta modelar el contrato de memoria de pila/ABI a lo largo de
esta cadena, o recuperar servicios con un contrato equivalente respaldado por
evidencia. No se presupone que corregir solo el valor de SP sea suficiente.

## Verificadores y límites conservados

`--handler-only` en `verify_a029_resource_dispatch.py` ejecuta el prototipo C
directamente para selectores `003A/003B/004A` y registra sus fallos; no los
reinterpreta como PASS. El modo normal compara el dispatcher C con el handler
original, ahora también para esos tres selectores. Ambos publican raíz y número
de bridges **directos** a `0C3B34`: cero para el prototipo directo, uno para la
ruta normal que aún conserva el original. No cuentan entradas transitivas
dentro de los otros handlers originales.

Los tests del parser rechazan un conteo de bridges inesperado y evitan llamar
«retirado» al bridge que el control normal aún usa. Las capturas siguen siendo
llamadas dirigidas al frame final, no entradas naturales de partida.

El [informe del prototipo](a029-handler-prototype-rejected-2026-10-24.json)
conserva el **rechazo** de los tres selectores: cada ejecución termina con código
2 en el primer actor, antes de completar su lista de cuatro. Hay cero casos
completados con PASS; los doce de `expected_calls` son trabajo previsto, no
evidencia de ejecución completa. Para `003B` el primer mismatch vuelve a ser
el acceso 5875; para `004A`, el 5831, en la misma dirección `8C13DBE0`.

El [inventario de la cadena observable](a029-handler-stack-inventory-2026-10-24.json)
retiene cuerpos/hashes de `0C3B34`, `0BF808`, `010978` y `02A4C0`. Las lecturas
de campos no preparados proceden de inspección de la fuente emitida; su efecto
en la RAM exterior está corroborado por el diferencial, no se presenta como
una captura completa de todos los PCs/reads privados.

El [control conservando el handler original](a029-handler-original-control-2026-10-24.json)
pasa **44 llamadas dirigidas**, con **35 resultados no cero**. Para
`003A/003B/004A` exige un bridge directo, no cero: es evidencia de la ruta que
se mantiene, no retirada del original. La suite de regresión del build final
pasa **24451104 comparaciones, `skipped=1`**, por el fixture histórico ausente.
El [reporte de control](a029-handler-regression-control-2026-10-24.json) enlaza
separadamente PASS de baseline y FAIL del prototipo, con hashes de contenido.
**Ninguno de esos PASS acepta el nuevo cuerpo `0C3B34`.** Los tests Python
de inventario/drivers pasan **13/13**.

El nuevo cuerpo queda ahora en el manifiesto por su C/tracker. El tamaño
medido sigue **desconocido**; no se deduce desde comentarios emitidos. Los
históricos donde faltaba esa dirección se conservan como evidencia de ese corte.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resolvers --parallel 3
tools/window-sdk/python312/python.exe scripts/kofxi/verify_a029_resource_dispatch.py artifacts/arcade-runs/a029-leaf-control-20261024-02 --verifier build/recomp-win-window/kofxi_verify_uni_resolvers.exe --rom decrypted/ax3201p01.fmem1.dec --handler-only --out artifacts/a029-handler-prototype-repeat.json
# Se espera rechazo, no usarlo como criterio de aceptación aprobado.
tools/window-sdk/python312/python.exe scripts/kofxi/verify_a029_resource_dispatch.py artifacts/arcade-runs/a029-leaf-control-20261024-02 --verifier build/recomp-win-window/kofxi_verify_uni_resolvers.exe --rom decrypted/ax3201p01.fmem1.dec --out artifacts/a029-handler-control-repeat.json
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
```

Continuación: resolver la observabilidad de los frames en `0BF808/010978/02A4C0`
antes de activar la composición del handler; después completar callees y drenaje
`0824B8`. No reducir el objetivo a tener un cuerpo C que compile.
