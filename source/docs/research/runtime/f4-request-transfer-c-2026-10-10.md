# F4: traslado de solicitudes recuperado en C

`uni_8c055784` recupera el traslado desde entrada de cola a registro de salida.
Su copia de 14 bytes usa C con HAL, conserva alineación, dirección y ancho de
los accesos de la ruta correspondiente de `0FC7E0`. No llama al copiador
original ni al memmove del host. El handler de error `0336A8` permanece como
dependencia original explícita.

## Semántica conservada

- Lee system por `13E044`, sin introducir guarda de puntero nulo.
- Rechaza count de salida >=32 con comparación con signo; vuelve a leer count
  en ruta aceptada, incrementa con aritmética uint32 y calcula destino base+count*16.
- Escribe sólo el byte bajo del opcode largo de entry+8 al primer byte del
  destino. El byte siguiente no se limpia.
- Copia entry+12..entry+25 a destino+2..destino+15. Si origen y destino son
  iguales no accede al contenido. Ambos pares usan words; otro caso usa bytes.
  Destino menor que origen copia hacia delante, mayor copia hacia atrás.
- Limpia el estado largo de entry, vuelve a leer system y decrementa pendientes
  system+24 con wrap. No sustituye estas lecturas por valores cacheados.
- En rechazo devuelve `0A000001` y notifica error real; en aceptación devuelve cero.

## Prueba diferencial

**2.688 casos pasan**: siete counts de salida, cuatro counts pendientes, doce
desplazamientos del destino respecto de entry, cuatro patrones y dos
alineaciones de entry. El JSON contiene matriz exacta, hashes y salida.

Se comparan retorno r0, orden/ancho/valor de accesos RAM >=8C130000 y los
16 MiB de RAM completos salvo pila privada del fixture D000..E000. La candidata
ejecuta cero bridges de copia y 768 errores originales, con callback de error
del sistema nulo. El verificador rechaza cualquier bridge distinto al error.

Antes de recuperar la copia, 308 casos pasaron con memmove original; ese paso
aisló el cuerpo del traslado. El resultado actual elimina esa dependencia.

Regresiones ejecutadas tras la recuperación: cola 1.200, liberador 1.200 y
copia20 104 casos, todas pasan.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec --request-transfer
```

## Alcance pendiente

No se activa en boot. CPU/ABI/ciclos/IRQ, callback de error dinámico, aliases
con estructura system/global, tamaños arbitrarios de memmove y ejecución temporal
no están probados. Falta componer `04B3D4`, envío `05567C` y receptor; opcode18
serializado todavía no demuestra liberación efectiva ni cierre de F4.
