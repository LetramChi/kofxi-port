# F4: consumidor de solicitudes y envío de paquetes

## Hallazgo estático

La solicitud 18 de `01CFA8` no llega a un switch de handlers SH-4 en la ruta
localizada. Se convierte en un registro de un buffer de salida y se envía
mediante otro recurso. Esto delimita el siguiente trabajo: consumo, envío y
confirmación tienen contratos separados.

| Función | Papel observado en instrucciones originales |
|---|---|
| `031E54` | Si sistema existe, global `13E040` vale 1 y count en system+24 es positivo con signo, llama `04B3D4`. |
| `04B3D4` | Recorre entradas de 32 bytes desde cursor queue+24. Entradas con estado largo 1 pasan a `055784`. |
| `055784` | Añade registro de 16 bytes al buffer system+8: opcode byte desde entry+8 y 14 bytes desde entry+12 a destino+2. Limpia estado de entrada y decrementa system+24. |
| `05567C` | Si hay registros, redondea count impar al siguiente par, llama `01BB58` con recurso system+48, buffer system+8, tamaño count*16 y callback `0556F0`; después llama `0320DC`. |
| `0556F0` | Callback: incrementa system+44, llama `058D0C` con system+152 y valor 1, limpia primeros bytes de registros de salida, count system+12 y bandera system+36. |

`055784` rechaza count de salida >=32 **con comparación con signo**.
No escribe destino+1: no asumir que los 16 bytes se copian íntegros ni que el
byte reservado queda a cero. El count original de solicitudes se conserva en
la pila del consumidor; éste limita transferencias exitosas a 32 o ese count,
y exploración a capacity. Antes comprueba estado mediante `04BE14` y bandera
queue+28; marca esa bandera antes de recorrer. Un error del traslado sale
directamente a la ruta de error: no asumir rollback ni envío final.

La puerta `031E54` usa system+24 (queue+16), pero `04B3D4` recorre hasta la
capacidad queue+12, no sólo ese número de slots. Conserva la distinción entre
entradas pendientes y huecos.

## Evidencia reproducible

```sh
python3 scripts/study_recomp_request_consumer.py --out docs/research/runtime/f4-request-consumer-static-2026-10-10.json
```

El JSON conserva las instrucciones, literales resueltos, llamadas directas y
SHA de los archivos generados de seis funciones. La llamada `04B3D4→055784`
es indirecta mediante r8, cuyo literal resuelto está preservado.

## Límites y continuación

Es análisis estático. No acredita invocación temporal, equivalencia C,
ABI/SR/IRQ, ejecución del opcode en el receptor ni cierre de F4. No se activa
código nuevo en el juego. La identidad del receptor y el significado completo
de opcode18 requieren seguir `01BB58`, `0320DC` y el recurso system+48.

Siguiente paso: recuperar `055784` con memmove real y pruebas de solapamiento;
después componer el consumidor y observar envío/confirmación en la ventana
del cambio de stage ya identificada. Así se puede completar esta dependencia
sin atribuir a la cola la ejecución de una liberación que todavía no prueba.
