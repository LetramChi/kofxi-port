# F4: corrección de orientación en parejas de contacto

**Estado actual:** choque y ambos controles pasan la comparación C-vs-SH-4
con el binario corregido; el piloto F3 también pasa su regresión. Las secciones
que describen divergencias conservan el historial de diagnóstico.

## Estado del plan

F3 está cerrado para el piloto Ash B contra Oswald: entrada, selección,
contacto y efecto en hit, block y whiff. La equivalencia se limita a los
observables documentados; no acredita todos los personajes ni ciclos CPU.
F4 ya está en curso y amplía esa cobertura.

## Divergencia encontrada

Las primeras comparaciones de los tres escenarios de proyectiles con
`KOFXI_C_FUNCS=all` conservan campos de jugador, pero difieren en RAM de
objetos. Los informes `f4-projectile-{clash,ash,iori}-manual-c-2026-10-10.json`
conservan el resultado anterior a esta corrección.

La rutina SH-4 `0x8C0B4C86` obtiene el atacante del global `0x8C35A9A8`
y el defensor de `0x8C35A9D8`. Lee el bit `0x02` de orientación en
`objeto + 0x8C` para ajustar el bit `0x40` de cada caja. La versión C leía
el atacante desde `0x8C35A9DC` y usaba desplazamiento `0x8300` en ambas
lecturas. El espejo de BIOS `0x8405` del wrapper encubría esa interpretación
incorrecta en el piloto anterior. Se corrigieron las lecturas y se eliminó
el espejo.

## Evidencia aislada

El verificador actualizado ejecuta la rutina SH-4 y C sobre la captura
`artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram`.

Resultado: **PASS, ocho variantes**: dos orientaciones por actor y dos
estados de disponibilidad de cola. Retorno y 16 MiB de RAM coinciden,
excluyendo solamente los 24 bytes de pila privada de la rutina original.
Ya no se excluye ni inicializa un byte BIOS.

## Pendientes

La corrección aislada no cierra todavía el lote integrado de proyectiles.
La comparación anterior también detectó una diferencia de un byte en
Shen en banca (`0x8C197F20 + 0x4B2`) durante el frame de pelea 75.
La repetición con el binario corregido completó 180 frames por ruta:
las parejas de contacto coinciden, no hay diferencias en campos de jugador
ni en pertenencia/metadatos de objetos. Persiste la diferencia RAM de Shen
anterior. Informe: `f4-projectile-clash-facing-fixed-2026-10-10.json`.
Debe aislarse su origen y repetir los controles individuales corregidos.
No se debe ignorar ese byte para declarar equivalencia.

Después siguen Ash acción 189, agarre de dos hits de Shen con supercancel,
y ventanas de vulnerabilidad durante Sans Culottes. Las capturas Arcade
aportan casos; su observación no sustituye el cotejo C contra SH-4.

## Localización del byte de Shen

La sonda se amplió para detectar stores de varios bytes que alcancen el campo.
La repetición `f4-projectile-clash-wide-store-{base,c}-20261010` confirma que
el byte pertenece a un contador **word** en `objeto + 0x4B2`: el PC
`0x8C077390` decrementa el word y `0x8C0773A0` lo recarga desde
`objeto + 0x4B4` cuando es negativo. En frames 73..77 ambas rutas muestran
la misma secuencia de stores: recarga a 1 en frames impares y decremento a
0 en los pares. El frame 75 sigue muestreando distinto.

Evidencia extraída: `f4-shen-bank-counter-writes-2026-10-10.json`.
Esto acota la investigación al orden temporal entre estos stores y la muestra;
no prueba todavía igualdad de ciclos ni autoriza a omitir el contador.
La siguiente comprobación debe registrar el contexto/ciclos de ejecución real
en ese punto y aislar los overrides del selector.

## Aislamiento del override responsable

Informe: `f4-projectile-override-isolation-2026-10-10.json`. Todos los pares
usan igual binario, escenario, seed, equipos y flash inicial dentro de cada
comparación. Se compararon 180 muestras y todos los bytes de cada objeto vivo.

| Overrides activos | Diferencias RAM de objetos |
|---|---|
| Selector solamente | Ninguna |
| Predicados de input solamente | Ninguna |
| Registrador de contacto solamente | Ninguna |
| Selector y predicados juntos | Ninguna |
| Todos excepto `uni_normal_attack_is_far` | Ninguna |
| `uni_normal_attack_is_far` solamente | Shen +0x4B2 en frame 75 |

No hubo diferencias de campos de jugador en estas comparaciones. Esto
identifica el override de `0x8C07FF10` como suficiente para reproducir la
divergencia en este escenario. Su wrapper actual solo sustituye `r0`;
no conserva el coste de ciclos ni los registros temporales de la rutina SH-4.
Todavía debe distinguirse qué parte de ese contexto causa el desplazamiento.

También se ensayó cargar el coste del dispatcher antes de cada callback del
selector. El informe `f4-projectile-clash-prefix-cycles-2026-10-10.json`
conserva el resultado: la divergencia seguía idéntica. Esa modificación
experimental fue retirada; no era la solución a este caso.

Siguiente paso: medir el contrato de contexto y ciclos de `0x8C07FF10` y de
sus dos helpers, corregir el bridge y repetir todos los escenarios de
proyectiles y las regresiones del piloto F3. Dejar SH-4 activo para ese helper
sirvió para aislar el fallo; no cierra la integración C requerida por F4.

## Corrección del coste de distancia cercana/lejana

Se añadió un diagnóstico aislado con RAM real al verificador de resolvers:

```sh
KOFXI_DIAG_NORMAL_DISTANCE_RAM=artifacts/versus/f4-projectile-clash-wide-store-base-20261010/capture-85-contact-85.ram \
  build/recomp/kofxi_verify_uni_resolvers decrypted/ax3201p01.fmem1.dec
```

Los 84 casos recorren seis actores de ambos equipos, siete máscaras de botones
y dos geometrías (capturada y actores colocados en la misma coordenada X).
El resultado C coincide con SH-4 en los casos cercanos y lejanos; el coste
medido va de 203 a 224 ciclos. Datos y hash de la captura:
`f4-normal-distance-cycle-measurements-2026-10-10.{json,ndjson}`.

El wrapper ahora carga el coste de `0x8C07FF10` y de sus helpers inlined,
según la prioridad de botones, el lado, la rama del getter de parámetros y
el resultado cerca/lejos. Los costes se derivan de los bloques SH-4 y se
cotejan con las mediciones; no son una demora elegida para ajustar el frame 75.
Las ramas de parámetros nulos/ausentes y lados 2/3 se derivan del código,
pero no están ejercitadas por estas 84 mediciones de luchadores reales.

La repetición integrada con `KOFXI_C_FUNCS=all` pasa el choque Ash–Iori:
180 frames, 1276 muestras de objetos (196 de temporales), todos los 0x600
bytes por objeto, campos de jugador y parejas de contacto iguales.
Informe: `f4-projectile-clash-far-cycles-2026-10-10.json`.
La diferencia de Shen +0x4B2 desaparece al conservar el coste del helper.
Esto no acredita igualdad de registros CPU globales ni entrega de eventos
en cada instrucción; sí corrige la divergencia integrada observada.

## Cierre de esta interacción de F4

| Caso | Frames | Muestras de objetos | Resultado |
|---|---:|---:|---|
| Choque Ash–Iori | 180 | 1276 | Contactos, jugadores y RAM de objetos iguales |
| Ash solo | 180 | 1252 | Igualdad anterior y cálculo de daño C ejecutado |
| Iori solo | 180 | 1289 | Igualdad anterior y cálculo de daño C ejecutado |

Los tres informes `f4-projectile-{clash,ash,iori}-far-cycles-2026-10-10.json`
registran los hashes del mismo binario, escenario y flash inicial por pareja,
y acreditan las entradas C requeridas. Ningún byte de objeto se omite.

La regresión `f3-regression-far-cycles-2026-10-10.json` también pasa hit,
block y far-whiff de Ash B contra Oswald: 180 muestras por caso, campos de
jugador y objetos completos idénticos. Esto conserva el cierre del piloto F3
tras corregir contacto y coste de distancia.

Se actualizó la observación de la matriz de Ash, el conocimiento del UNI
(mapped sidecar) y la tarjeta de investigación de Ash/Iori de la webapp
con este alcance C confirmado. No se generaliza prioridad o resistencia de
proyectiles a otras acciones ni se declara F4 completo. El próximo lote
es Ash acción 189 y la secuencia de agarre/supercancel de Shen.
