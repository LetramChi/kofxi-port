# F4: encolado de solicitudes `0x8C031EB0`

Se recuperaron los efectos en RAM de `031EB0` y la ruta fija de copia de
20 bytes de `0FC500`. La limpieza C compone ahora
`0A0906 → 0A082E → 01CFA8 → 031EB0`. Todas las direcciones abreviadas
tienen prefijo `0x8C`.

## Qué hace esta función

`031EB0` **encola** la solicitud, no ejecuta el recurso de solicitud 18.
Lee el sistema en `13E044`; si es cero devuelve estado `0D000001`.
Con sistema válido usa su descriptor de cola en sistema+8:

- lee count en cola+16 y capacity en cola+12, incluso si count es 256;
- si count es exactamente 256, estado `0A000001`;
- en caso contrario lee cursor, lo incrementa en cola+20, lee base en cola+8,
  relee cursor y lo limpia si coincide con capacity;
- usa el cursor anterior para calcular entrada=base+cursor*32;
- escribe largo 1 en entrada, copia 20 bytes de solicitud a entrada+8,
  obtiene tick de `021DFE`, lo escribe en entrada+4 y relee/incrementa count;
- si hay error llama `0336A8(031EB0,estado)` y devuelve el estado conservado.

Las comparaciones son igualdad exacta; no se añadieron guardias genéricas de
capacidad, cursor o overflow. La protección original de SR guarda la máscara
de interrupciones, pone nivel 15 y restaura la máscara anterior. **Esta
recuperación semántica de RAM no implementa esas instrucciones de CPU**.
No se activa en el boot; necesita un adaptador de CPU antes de integración.

## Copia fija de 20 bytes

El original usa r0=20/r1=destino/r2=origen y una tabla de saltos. Primero lee
origen+16; luego lee origen+12 antes de escribir destino+16, lee origen+8
antes de escribir destino+12, y así hasta el store final de destino+0.
La función C `uni_request_copy20` mantiene esa lectura adelantada y el orden
descendente; no se sustituyó por memcpy/memmove ni se generalizó la tabla.

Pasaron **104 casos**: trece diferencias destino-origen, de -24 a +24 en
pasos de cuatro bytes, por ocho patrones. Comparan accesos ordenados y RAM
completa salvo pila privada del fixture. Incluyen origen=destino y solapamientos
en ambas direcciones. No cubren tamaños arbitrarios o alineaciones distintas.

## Composición con capturas

Pasaron **42 estados originales válidos** del caller cleanup; dos frame0 sin
punteros inicializados siguen rechazados. Comparan accesos externos observados
`>=8C130000` y RAM completa fuera de la pila privada. Tick, manejador de error
y liberador `0A0648` siguen ejecutándose como código original interpretado.
No hubo fallos entre estados admitidos.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --request-copy20
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --object-cleanup artifacts/arcade-runs/20261010T140935.195789Z/keyframe-0000007200.ram
```

JSON acompañante: salidas por captura, hashes, límites y resultado de copia.
Los contadores kind0 del verificador agrupan dependencias profundas y no
representan una cantidad de solicitudes encoladas.

## Pendiente

Probar errores/retornos y wrap de cola de forma dirigida, recuperar las
dependencias, identificar al consumidor real de solicitud18 y preservar
SR/IRQ/ciclos para activar C. Este lote amplía la frontera semántica y no
cierra la continuación completa ni F4.
