# R01 — Dispatcher `0C6338`, argumentos guest y tres sitios indirectos

Base: `e5d4a58`. Se recupera `uni_a029_0c6338(selector, arguments, calls)`;
`arguments` es una **dirección guest al bloque de argumentos del SP de entrada**,
no un `va_list` host ni un traslado implícito a r5–r7. **A029 conserva seis
bridges** y los destinos de tabla de este cuerpo siguen explícitos como guest.

## Corrección del inventario

`inventory_a029_dependencies.py` solo contaba `call_indirect`, pero el emisor
también usa `call_guest_indirect`. Ahora cuenta ambas formas; el test semilla
incluye las dos. `0C6338` tiene **tres** sitios: `0C6428`, `0C647E`, `0C64B8`,
además de su llamada directa a `0C6200`. Los JSON anteriores se conservan como
históricos; no usar su cero de sitios indirectos para cerrar esta cadena.
La misma corrección identifica **un sitio indirecto en `0A2060`**, además de
sus 38 destinos directos ya inventariados; esa cadena tampoco se limita a ellos.

El [inventario corregido](a029-dispatch-inventory-2026-10-24.json) incluye los
cuerpos de los consumidores y sus hashes. No es un grafo binario exhaustivo ni
una prueba de ejecución de cada destino de tabla.

## Cuerpo semántico completo, sin recortar ramas

- El selector se trunca a u16; se separan byte bajo y flags altos.
- El cursor inicial es `arguments+4` si eso es múltiplo de cuatro; si no,
  `arguments+8`. Las words siguen exactamente las decisiones de avance y
  dirección de lectura del SH-4, no las reglas ABI del compilador host.
- Bit `0x1000` tiene prioridad: consume dos words con signo, limpia ese bit
  del selector y llama a la hoja C `0C6200`. El resultado del dispatcher es cero.
- Sin ese bit, `0x0100` selecciona el destino de `0x8C12CA70 + low*4`.
- En caso normal se lee actor desde el contexto del primer argumento. Para
  low `<224`, se activa temporalmente bit 2 de `actor+0x59C` si flags tiene
  `0x0800`; con low `<96` se despacha por `0x8C12CAE8 + low*4`. Después se
  limpia bit 2, incluso cuando no hubo llamada o el bit ya estaba puesto.
- Low `>=224` resta 224 y usa la tabla por personaje:
  `read32(0x8C12EC94 + read16(actor+0xEA)*4)`, seguida del índice ajustado.
- Los tres sitios indirectos invocan el callback original con selector bajo,
  contexto y cursor guest en r4/r5/r6. No se sustituyen consumidores por stubs.
- Resultado no cero: lee su actor en `result+0x10`, escribe selector u16 en
  `actor+0x60A` y retorna el resultado.

Se preserva el orden de lecturas de tablas/contexto, relecturas antes de los
callbacks y stores de flags. No se añaden bounds checks que cambien al original;
que un índice quepa en un byte no demuestra que todos sus destinos sean válidos.

La API es de RAM ordinaria y argumentos separados del marco privado del
intérprete; no conserva spills guest, registros scratch, ciclos ni IRQ. El
harness permite FR0–FR11 y FPUL volátiles para este coordinador no hoja, pero
mantiene las comprobaciones de registros callee-saved, FPSCR y banco/XF. Eso
verifica el **original**, no transforma la firma semántica en un override CPU.

## Matriz dirigida inicial

**565504 casos** contra instrucciones originales, sin skips de dispositivo:

- SP guest con alineaciones 0 y 2, en P1 y P2.
- Todos los selectores u16 con bit `0x1000`, cruzados con counts `0,1,2,3`:
  524288 casos de prioridad de flags, cursor, signos y composición con `0C6200`.
- Sin `0x1000/0x0100`, todos los flags altos en low `69` y `96..255`: 41216.
  Low 69 usa el noop **real de la ROM**, `0C0ACC`; los índices por personaje
  usan la tabla real del personaje 0 (también `0C0ACC`). No se parchean tablas.

Estos casos no demuestran por sí solos los demás consumidores normales, la
tabla `0x0100` ni el epílogo con resultado no cero. El cuerpo implementa esas
ramas sin cerrarlas por ausencia en la matriz. El primer log está en
`artifacts/a029-dispatch-directed-first.log`.

La suite completa del cuerpo final pasa **23386143 comparaciones**, `skipped=1`
por el fixture histórico ausente, sin nueva exclusión de dispositivo en esta
matriz. Log: `artifacts/a029-dispatch-resolvers-final.log`. Los siete tests
Python iniciales de inventario/driver pasan; uno verifica ambas grafías de llamada
indirecta. El resumen ABI histórico del log no enumera todas las excepciones:
el contrato por destino implementado en el harness y descrito arriba es el
preciso para el dispatcher.

El [reporte de la suite](a029-dispatch-verification-2026-10-24.json) conserva
salida completa e identidades C/harness/ejecutable/ROM/manifiesto. Los casos de
SP con residuo 2 son pruebas de las decisiones del runtime/intérprete actual,
no una afirmación de ABI válido o ausencia de excepciones en hardware SH-4.

## Consumidores reales y resultados no cero sobre captura completa

Una segunda comparación usa el frame 3650 del corpus Duck/Gato sin parchear
tablas ni sustituir handlers: ocho selectores `0x0100..0x0107` y el recurso
normal `0x003A`, para cuatro actores, con las dos words de argumentos en cero.
Los **36 casos pasan**, incluidos **27 retornos no cero** y las escrituras de
selector en el actor del objeto devuelto. También pasan los originales que
retornan cero; no se filtran por el resultado deseado.

El [reporte de captura](a029-dispatch-capture-2026-10-24.json) registra cada
actor/selector/resultado, stdout/stderr y hashes de captura, ROM, ejecutable y
driver. `verify_a029_resource_dispatch.py` comprueba identidad ROM/sesión, tamaño
RAM, cuerpos medidos de dispatcher/hoja frente a ROM y el conjunto exacto de
cuatro actores. Exige éxito del proceso, un resumen por actor/selector y al
menos un resultado no cero en el lote; no acepta líneas ausentes o duplicadas.
Sus tres tests negativos, junto con los siete anteriores, pasan **10/10**.

Esto cubre los caminos de esas tablas y el epílogo en este estado dirigido,
**no recupera el código de los handlers** ni sus ramas para otros parámetros.
Los índices normales restantes, los demás personajes y argumentos de recursos
siguen pendientes. No son entradas naturales ni aceptación global del CPU.

## Receta

```powershell
cmake --build build/recomp-win-window --target kofxi_verify_uni_resolvers --parallel 3
$env:KOFXI_VERIFY_RESOURCE_DISPATCH_ONLY='1'
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
Remove-Item Env:KOFXI_VERIFY_RESOURCE_DISPATCH_ONLY
build/recomp-win-window/kofxi_verify_uni_resolvers.exe decrypted/ax3201p01.fmem1.dec
tools/window-sdk/python312/python.exe scripts/kofxi/inventory_a029_dependencies.py --generated-source build/recomp-win-window/games/kofxi/gen/kofxi.cpp --downstream-address 0x8c0c6338 --downstream-address 0x8c0c6200 --downstream-address 0x8c0a2060 --out artifacts/a029-dispatch-inventory-repeat.json
tools/window-sdk/python312/python.exe -m unittest discover -s tests -p 'test_a029*.py'
tools/window-sdk/python312/python.exe scripts/kofxi/verify_a029_resource_dispatch.py artifacts/arcade-runs/a029-leaf-control-20261024-02 --verifier build/recomp-win-window/kofxi_verify_uni_resolvers.exe --rom decrypted/ax3201p01.fmem1.dec --out artifacts/a029-dispatch-capture-repeat.json
```

El harness contiene además `KOFXI_VERIFY_RESOURCE_CAPTURE_RAM` y selector
`KOFXI_VERIFY_RESOURCE_CAPTURE_SELECTOR` para llamar dirigidamente al dispatcher
con los cuatro actores del snapshot frame3650. Estos modos no son entradas
naturales. Conservar fallos y límites; no eliminar selectores para obtener PASS.

## Continuidad

Falta ampliar aceptación de consumidores y recuperar los destinos necesarios
de las tres tablas, y componer `0824B8` sin
puentes pendientes. No se cuentan seis→cinco por mover una llamada original al
dispatcher. `08258C/0A2060` sigue abierto y comparte esta dependencia ampliada.
