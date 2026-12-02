# F3: secuencia arcade capturada (2026-10-10)

## Fuente y replay

Captura original: artifacts/arcade-runs/20261010T020041.480546Z/.
inputs.csv tiene 33.446 frames contiguos (557,4 s guest), 30 snapshots RAM/CPU
y termina al cerrar la ventana, con status complete. ROMs, seed RTC y hash del
ejecutable coinciden con el build local.

El replay headless completo produce igualdad exacta en los 33.446 frames:
inputs P1/P2, pads, escena/contador, PC/PR/SR, ciclos, todos los registros
SH-4, contexto FP y estado observable de ambos fighters. Los 60 archivos de
snapshot RAM/CPU también coinciden byte por byte. Incluye las dos activaciones
de Sans-Culottes. El replay se generó en
/tmp/f3-arcade-full-verified/; el comando es:

```sh
python3 scripts/run_recomp_arcade.py \
  --replay artifacts/arcade-runs/20261010T020041.480546Z --headless \
  --out /tmp/f3-arcade-full-verified
```

## Secuencias de Ash observadas

La captura identifica a Ash Crimson (char_id=0) como personaje activo de P1 y
registra dos entradas en la acción 195, etiquetada por el UNI de Ash como
Sans-Culottes (install):

| Frames | Acción | Observación |
|---|---|---|
| 9844–9894 | 195 (51 frames) | Antes del inicio se registra input_p1=0x06A6: bits activos 1, 2, 5, 7, 9 y 10. Tras salir de 195, el estado pasa a 600; P1 pierde 11 puntos de vida en frame 9907. Luego entra en acción 193 (Thermidor) en frame 10036. |
| 24225–24257 | 195 (33 frames) | Vida rival observada en 25. En frame 24258 P1 pasa a acción 304 y pierde 6 de vida; en 24288 pasa a 360 y pierde otros 9. La vida rival observada sigue en 25 durante ese tramo. |

También aparecen acciones Ash 184–194; la tabla local etiqueta 188/189 como
Ventôse, 190/191 como Nivôse, 192 como Vendémiaire, 193 como Thermidor y 194
como Pluviôse. No aparecen acciones 197–209 durante estas activaciones; por
eso la acción 195 por sí sola no demuestra que el modo SC haya quedado activo
o que se hayan ejecutado sus follow-ups.

## Replay diagnóstico con actores y hitboxes

El logger arcade ahora añade `actors` a cada evento de frame: las entidades de
ambos equipos, descriptor y slot, personaje, acción, frame de animación,
orientación, temporizador, posición, vida/stun/guardia, máscara y bytes crudos
de las siete cajas. Los actores CPU usan el bit `0x200` del descriptor; antes
solo se aceptaba `0x100`, lo que los dejaba fuera del registro. No se cambió
el campo `fighters` existente.

El replay enriquecido completo (33.446 frames) coincide en todos los campos
previos y sus 60 snapshots RAM/CPU coinciden byte por byte con la grabación
fuente. Extraje los tres intervalos útiles para conservarlos en
[`f3-arcade-sans-windows-2026-10-10.ndjson`](f3-arcade-sans-windows-2026-10-10.ndjson);
el directorio temporal del replay completo se eliminó después de extraerlos.
Se puede regenerar con `scripts/run_recomp_arcade.py --replay
artifacts/arcade-runs/20261010T020041.480546Z --headless
--allow-binary-mismatch --out /tmp/f3-arcade-enriched`.

## Qué pasó alrededor de Sans-Culottes

La captura encuentra dos entradas de Ash en la acción 195. Los identificadores
de rival se asocian al catálogo local: 29 = Maxima y 35 = Adel Bernstein.

| Frames | Evidencia de Ash | Rival | Resultado observable |
|---|---|---|---|
| 9844–9894 | Install 195. La caja activa `0x58` (ataque) está en slot 1 durante 9863–9870. | Maxima, slot 2; máscara de vulnerabilidad `0x06` durante esa ventana. | Vida rival permanece en 65. Luego Maxima entra en acciones 207/209. Ash pierde 11 en 9907. |
| 24225–24257 | Install 195. La caja `0x58` (ataque) está activa en slot 1 durante 24244–24251. | Adel, slot 0; máscara vulnerable `0x0C` durante esa ventana. | Vida rival permanece en 25. Tres frames después, en 24254, pasa de acción 0 a 88 y la máscara baja a `0x08`; una caja vulnerable sigue activa. Ash pierde 6 en 24258 y 9 en 24288. |

El `boxID` de runtime está en el quinto byte de cada slot (`+0x318` para slot
0), y `0x58` pertenece a la familia de ataque. Esto **no confirma** que el
rival estuviera sin hurtboxes tras recibir un golpe:
en las dos ventanas registradas de ataque de Ash el rival muestra cajas
vulnerables activas. En la segunda, el cambio de acción y de máscara ocurre en
el mismo frame, pero la vida no baja y acción 88 no está clasificada para
Adel; puede ser una respuesta al contacto o una transición independiente. En
la primera tampoco baja la vida de Maxima. Hay un caso concreto para investigar,
pero estos datos solos no separan invulnerabilidad lógica, contacto no
aceptado, armor, hitstop u otra condición del juego.

La acción 195 por sí sola no demuestra que se haya activado el estado de
Sans-Culottes con sus follow-ups: en esas dos secuencias no aparece una acción
197–209 de Ash. El logger ampliado permite revisar una futura repetición con
los rivales visibles y sin confundir sus slots activos.

## Aporte al plan F3

Esta run amplía el corpus real de acciones y deja dos escenarios repetibles
para investigar Ash contra Maxima y Adel. No cierra F3 del
[`plan maestro`](../../plans/plan-maestro-decomp-port.md): ese criterio exige
comparar una cadena concreta entrada → selección → contacto → efectos con C y
SH-4, incluidos HP/stun/guardia y puntos de contacto. Esta sesión no guarda
esa traza de contacto ni es una comparación controlada C-vs-SH-4. Sí sirve
como fixture determinista y localiza una transición candidata en frame 24254;
la siguiente prueba F3 debe reproducir ese ataque en hit/whiff/block y capturar
la rutina que acepta la pareja y las escrituras de efectos.
