# Extra E y conversión u8.8: recuperación dirigida

Base: `393cc75`, más los cambios de este lote. Estado: implementación y
contratos dirigidos de memoria/FPU/IRQ verificados en Windows con MSVC.
No cambia el conjunto de overrides del juego ni acredita aceptación runtime.

## Cambios

- `uni_extra_aux_operand_float_regs` recupera `0x8C084C86`, incluido el
  spill de FR0 antes de seleccionar modo y el callee con estado FPU completo.
- Se reutiliza el cuerpo C de `0x8C095110` que ya estaba en el checkpoint.
- El adaptador mantiene el hook de llamada, los polls de ambos niveles y
  los retornos no locales. No se registra como override seleccionable todavía.
- Los accesos de parejas conservan dos operaciones ordinarias de 32 bits;
  las lecturas rápidas del helper no se convierten en lecturas etiquetadas.
- El destino del callee sigue el literal original plegado por el emisor.
  No se valida aquí código automodificable ni alteración de ese destino.

## Comparadores reproducibles

Compilar con `DREAM_DEV_INTERPRETER=ON`:

```text
cmake --build build/recomp-win-window --target kofxi_verify_uni_extra_e kofxi_verify_uni_extra_entry_irq
build/recomp-win-window/kofxi_verify_uni_extra_e.exe decrypted/ax3201p01.fmem1.dec
build/recomp-win-window/kofxi_verify_uni_extra_entry_irq.exe decrypted/ax3201p01.fmem1.dec --operandfloat
```

En otros sistemas se usa el directorio de build correspondiente y se omite
`.exe`. Con `KOFXI_VERIFY_ROM` explícito, CTest registra
`kofxi.uni_extra_e.contract` y `kofxi.uni_extra_e.irq`.

El build extrae los dos cuerpos emitidos **sin reescribirlos** desde su propio
`games/kofxi/gen/kofxi.cpp`. La cabecera generada registra el SHA256 de esa
fuente y queda fuera de git. El extractor tiene tres pruebas de conservación
y rechazo, ejecutables mediante:

```text
python -m unittest discover -s tests -p test_uni_extra_e_reference.py
```

La prueba del helper recorre los 65536 operandos u16 en precisión simple:
compara contexto completo y ventana de pila contra cuerpo emitido e
intérprete, y resultado contra `float(operand) / 256`.

La matriz dirigida de E/helper coteja contexto completo, contexto en cada
acceso observado, trazas ordenadas, RAM completa, MMIO y hook de llamada.
Varía PR/SZ/FR, bits RM, lecturas rápidas activadas/desactivadas, aliases
P1/P2, mezcla RAM/MMIO, solapamiento de pila y patrones de literal alterados.
Incluye mutación de FPU durante stores de pareja.

La extensión IRQ prueba eventos en la entrada de E y antes del helper,
también en modos inactivos: E siempre llama al helper. Además comprueba
cambios de retorno en el marco de E y desde el helper anidado.

## Límites y siguiente puerta

- Pasar contra el cuerpo emitido no demuestra legalidad de instrucciones
  SH-4 con PR=1 ni equivalencia de excepciones o redondeo al hardware.
- La interpretación comparte runtime: no sustituye EQ-01/Flycast.
- La ventana de pila del barrido exhaustivo no equivale a RAM global; la
  comparación de RAM completa corresponde a la matriz dirigida.
- El corpus Duck/Gato anterior no observa E. Antes de aceptación runtime
  hace falta un escenario automatizado con entradas efectivas y regresión
  individual/compuesta; un contador cero no basta.
- Búsqueda estática adicional: el parser existente no encuentra nibble E
  en los dos nibbles bajos de `xflags` de los registros Sec10 que devuelve
  para **43 archivos UNI** de `fs_extracted/`. Resultado local:
  `artifacts/extra-e-static-candidates.json`. Es una búsqueda negativa acotada
  al parser y a esos registros: no demuestra que el handler sea código muerto,
  ni cubre datos construidos en ejecución o formatos/rutas no decodificados.
- La matriz no cubre todos los alias/MMIO ni todas las mutaciones posibles.

## Resultados registrados

- Extractor: **3/3 pruebas pasan** en Python 3.12 de Windows.
- Compilación inicial del comparador E/helper: correcta con MSVC.
- Helper, barrido completo: **65536 operandos** contra cuerpo emitido,
  intérprete y fórmula u8.8, contexto completo y ventana de pila. Esta fase
  del pase extenso termina correctamente.
- E/helper, modo rápido `--quick`: **16 operandos** contra cuerpo emitido,
  intérprete y fórmula u8.8; **288 casos dirigidos**, con **48 mutaciones FPU**.
  Es un subconjunto: no cubre todos los bits RM/FR ni la mezcla de dispositivos
  que ejercita el modo completo. El resumen del pase rápido se ha separado
  explícitamente del resumen de cobertura completa en el código del comparador.
- Regresión D: **3072 casos**, **1024 mutaciones**, pasan tras recompilar.
- CTest `kofxi.devices` y `kofxi.resume`: **2/2 pasan** tras recompilar.
- IRQ de E/helper: **6912 casos**, con **384 IRQ/RTE reales por ruta**,
  más **cuatro retornos no locales desde E y dos desde su helper**, pasan.
  Se comparan polls, contexto salvo representación del PC final, RAM completa,
  pending/INTEVT y hook de llamada.
- Diferencial extenso de E/helper: **18432 casos y 3072 mutaciones FPU pasan**.
  Se conserva contexto completo, contexto por acceso, accesos ordenados,
  16 MiB de RAM, MMIO y hook de llamada. Incluye PR/SZ/FR, bits RM 0–3,
  lectura rápida activada/desactivada, P1/P2, solapamiento y literales alterados.
  El primer intento agotó 600 s y no se contó como PASS; el pase posterior,
  con límite de 1200 s, terminó con código 0 y ambos resúmenes PASS.

ROM usada: SHA256
`6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
