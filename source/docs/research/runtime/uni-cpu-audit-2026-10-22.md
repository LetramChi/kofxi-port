# Auditoría UNI, decompilación y rendimiento — 22 octubre 2026

Actualización 23-oct: inventario ampliado con cinco entradas de tabla ejecutadas
que faltaban (3746 direcciones, 3737 tamaños, 9 pendientes). Hay 299 cuerpos C,
200 comparados y aceptación opt-in explícita de extras 1/4/5 en el corpus.
La variante del nibble 4 usa dos escalas, ×256 y ×16. Este avance no cierra
CPU independiente ni fullspeed. Ver [resultado actualizado](uni-nibble4-integration-2026-10-23.md).

## Rendimiento y fidelidad

No hacen falta nuevas partidas manuales por ahora. El corpus Duck/Gato de
3651 frames permite repetir las entradas automáticamente.

El parche `recomp/patches/0032-aica-host-timing.patch` añade medición opcional
con `DREAM_HOST_PROFILE`. Conserva el orden de dispositivos y los ciclos guest.
En `artifacts/arcade-runs/host-timing-profile-01`, 60,914 s guest requieren
82,85 s host sin ventana: aproximadamente 0,74 veces la velocidad original.
ARM7 consume 10,071 s, mixer/DSP 8,555 s y el resto medido de AICA 0,403 s.
Los 63,82 s restantes aún incluyen despacho, memoria, SH-4, captura y otros
costos; no son una medición exclusiva del SH-4.

El control sin medición tarda 85,98 s. Hubo otras tareas de auditoría durante
estas ejecuciones: esta diferencia no demuestra una mejora ni mide con
precisión el costo de instrumentación. Los relojes también incluyen esperas
del sistema operativo y costo de medición.

Comparaciones contra control: 3651 frames sin diferencias en los campos
registrados; 14/14 archivos RAM/CPU y el WAV idénticos byte a byte.
Evidencia local: `artifacts/audit-20261022/*frame-comparison.json` y
`host-timing-binary-comparison.json`. Los snapshots disponibles son anteriores
al combate. Esto valida el control de instrumentación en ese corpus; falta
una referencia independiente para afirmar fidelidad de CPU global.

Siguiente paso de rendimiento: separar despacho SH-4, memoria y captura,
repetir intervalos sin carga concurrente y optimizar el costo dominante
conservando el replay. El filtrado visual queda después de CPU/fullspeed.

Actualización posterior: captura medida por separado y primera optimización
del planificador validada. El replay baja a 68,38–69,59 s host con RAM/CPU,
audio y flash conservados; aún falta fullspeed. Ver [detalle y controles](scheduler-performance-windows-2026-10-22.md).

## UNI y función recuperada

La auditoría estructural recorre 43 archivos UNI, con cero errores de directorio:
23858 animaciones, 174015 registros y 95412 registros con payload extra.
La segmentación no prueba que todos los campos tengan semántica conocida.
La sección 21 no aparece en el corpus.

Se recuperó `uni_extra_scaled_channel16` (`0x8C083B9C`, nibble 5).
Lee un entero de 16 bits con signo, aplica escala x16 y actualiza el canal
seleccionado por el byte bajo del modo. Incluso los modos sin escritura leen
el operando. El verificador ejecuta las instrucciones originales frente al C:
**393552 casos pasan**, incluidos todos los operandos para modos 1/2,
fronteras con signo, aliases del modo y RAM P1/P2. Compara accesos ordenados,
r0 y 4096 bytes de RAM externa. No verifica ABI, ciclos ni MMIO, y el helper
todavía no está integrado como reemplazo en ejecución.

La revisión posterior detalla el [contrato de integración pendiente](uni-nibble5-integration-contract-2026-10-22.md):
stack observable, temporales/T, cuentas de ciclos del runtime y polling de IRQ.
El resultado semántico de la hoja no cierra esas puertas por sí solo.

Reproducción: compilar `kofxi_verify_uni_extra_scaled_channel16` y ejecutarlo
con `decrypted/ax3201p01.fmem1.dec`. Resultado conservado en
`artifacts/audit-20261022/nibble5-verification.txt`.

La tabla original `0x8C12A7E0` confirma las direcciones de handlers 1 y 4:
`0x8C083966` y `0x8C083AFC`; se corrigen dos direcciones antiguas documentadas.
La escritura del nibble 5 ya estaba explicada en la investigación del 21 de
octubre; el avance nuevo es el cuerpo C y su comparación diferencial.

## Qué falta para completar la decompilación

Inventario reconciliado: 3741 direcciones, 3737 cuerpos con tamaño conocido,
298 con C escrito y 199 con evidencia de comparación. No es un porcentaje
de equivalencia ni de integración. El registro aún no determina de forma
global qué funciones están integradas o aceptadas por escenario.

Faltan destinos indirectos, contratos de CPU/FPU/IRQ y referencia externa;
también integración, comparación y escenarios para gran parte de los cuerpos.
En UNI siguen abiertos el intérprete de Sec4 y sus callees, consumidores
específicos de Sec2/3, variantes y selectores de Sec6–9, flags y escalas de
Sec10, composición gráfica y rutas de Sec11–20/22. REA/Ghidra ayuda a recuperar
código, pero no reemplaza una referencia independiente del hardware/emulador.
