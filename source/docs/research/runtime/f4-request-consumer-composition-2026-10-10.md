# F4: consumidor de cola compuesto en C

Recuperado `uni_8c04b3d4`, que compone el recorrido de cola con el traslado
C `055784` y su copia14. Conserva como dependencias originales explícitas
`04BE14` (consulta de estado), `05567C` (envío) y `0336A8` (error).

## Comportamiento conservado

- Sistema nulo devuelve `0D000001`. Capacidad cero termina sin consulta ni envío.
- Consulta estado con system+152 y byte de salida privado; estado byte no nulo
  o bandera queue+28 exactamente 1 devuelve `0B000003`.
- Guarda bandera 1 antes del recorrido. Relee cursor queue+24, incrementa,
  calcula dirección con cursor anterior y wrap sólo por igualdad con capacidad.
- Sólo estado largo 1 provoca traslado. Los huecos consumen recorrido, no
  cuentan como transferencias exitosas. Capacidad se compara con signo.
- Detiene transferencias al alcanzar 32 o el count pendiente capturado al
  entrar. Count cero no se convierte en guarda adicional: aún recorre slots.
- Si falla el traslado, devuelve/notifica error sin ejecutar envío. No agrega
  rollback. Al terminar normalmente llama el envío original `05567C`.

El byte de consulta se suministra como scratch guest privado explícito; el
fixture utiliza `8C00DFD4`, correspondiente al frame original del consumidor.
La candidata no implementa máscara SR ni otros efectos CPU del original.

## Evidencia diferencial

**44 capturas originales + 96 fixtures dirigidos pasan.** Las capturas tienen
cola pendiente vacía en esos instantes, por lo que no se presentan como prueba
de consumo efectivo. Dos estados frame0 cubren sistema deshabilitado.

Los fixtures parten de RAM frame7200 de la segunda captura y modifican sólo
campos de cola/salida y ocho slots: máscaras `00/01/55/FF`, cursor `0/7`, count
salida `0/31/32` y pendientes `0/1/4/8`. Incluyen traslado real, huecos, vuelta
del cursor, consumo parcial, wrap de pendientes y salida por buffer lleno.
El envío, lector de estado y errores ejecutan el código original interpretado;
no son retornos prefijados. Usan los recursos reales de ese snapshot.

Se comparan r0, accesos RAM >=8C130000 con orden/ancho/valor y los 16 MiB de
RAM salvo pila privada D000..E000. Las lecturas C del scratch privado se excluyen
de la traza, coherentemente con la exclusión nativa de esa pila.

El runner valida SHA de las 44 RAM y seis rangos de código contra el payload.
El JSON conserva resultados individuales, fixtures y hashes actuales.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
python3 scripts/verify_recomp_request_consumer.py --out docs/research/runtime/f4-request-consumer-composition-2026-10-10.json
```

Regresiones posteriores: traslado2.688, cola1.200, liberador1.200 y copia20
104 casos pasan.

## Qué sigue abierto

Sin activación boot ni prueba temporal. El envío original invocado en fixtures
no acredita ejecución posterior del callback ni ejecución del opcode18 por el
receptor. Falta recuperar envío/confirmación, observar la ruta durante replay y
resolver CPU/ABI/ciclos/IRQ. Capacidad dirigida8 no cubre lote de32 transferencias
exitosas, capacidad negativa, aliases de estructuras o todo dominio arbitrario.
Los seis rangos verificados no representan todo el grafo transitivo de callees.
F4 completo continúa abierto.
