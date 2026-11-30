# F4: envío C y confirmación de transferencia

Recuperados `uni_8c05567c` y `uni_8c0556f0`. El consumidor `04B3D4` llama
ahora al envío C; su traslado y copia14 ya estaban recuperados. No se activan
estas funciones en boot.

## Envío05567C

Si el count de salida no es cero, redondea count impar al siguiente par
mediante incremento uint32. Conserva las relecturas de system por `13E044` y
el orden de lecturas de count/buffer/recurso. No limpia el registro de padding.

Llama al original `01BB58` con cinco argumentos reales: recurso system+48,
buffer system+8, tamaño count*16 con wrap, callback `0556F0` y system+8 como
contexto de callback. `invoke_many` preserva r4..r7 y quinto argumento en
pila guest; no se omite éste ni se sustituye el resultado de la llamada.

Si la llamada funciona, ejecuta original `0320DC` con recurso system+48 y
parámetro system+160. Sólo si ambas llamadas funcionan incrementa system+40.
Errores notifican `0336A8` con origen05567C; el consumidor puede notificarlos
de nuevo con su propio origen. Count cero evita llamadas y devuelve cero.

## Confirmación0556F0

Incrementa system+44, llama al original `058D0C(system+152,1)` y limpia sólo
el primer byte de cada registro16bytes. Relee system/count en cada condición
y system/buffer en cada iteración. La comparación del índice/count es con
signo; count negativo no provoca recorrido. Finalmente pone count system+12
y bandera system+36 a cero mediante dos relecturas separadas de system.

Se recuperan efectos RAM. El retorno derivado de SR, máscara de interrupciones,
registros privados y ciclos del original no forman parte de esta equivalencia.
La función requiere sistema RAM inicializado.

## Resultado

**140 casos de consumidor/envío pasan**:44capturas originales y96fixtures con
entradas activas/vacías, cursor0/7, output0/31/32 y pendientes0/1/4/8. La
candidata ya no usa el envío original05567C como bridge: sólo lector04BE14,
primitivas01BB58/0320DC y error0336A8 originales explícitos.

**50 casos de confirmación pasan**:42capturas con sistema inicializado y8
counts dirigidos0/1/2/31/32/33/FFFFFFFF/80000000 sobre RAM frame7200.
Los dos snapshotsframe0 sin sistema inicializado se excluyen por precondición,
no se cuentan como éxitos. El notificador058D0C original se ejecuta realmente.

Se compara RAM SH-4 completa salvo pila privada D000..E000 y traza RAM
>=8C130000 ordenada. Consumidor/envío comparan además r0; confirmación es void
y no compara su retorno CPU. No se acredita equivalencia de todo el espacio
de memoria/dispositivos ni de la CPU. El runner conserva SHA de snapshots,
seis rangos de código y hashes de fuentes/binario en el JSON.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
python3 scripts/verify_recomp_request_consumer.py --out docs/research/runtime/f4-request-sender-composition-2026-10-10.json
```

## Pendiente para la ruta y F4

La confirmación se prueba como llamada aislada. Registrar callback original
0556F0 en la primitiva no demuestra que se ejecute temporalmente ni activa
el cuerpo C en el scheduler. Falta la sonda de envío/confirmación durante el
replay, el receptor de opcode18 y las primitivas de transporte recuperadas.
CPU/IRQ, dominios ampliados, roster y demás lotes de F4 siguen pendientes.
