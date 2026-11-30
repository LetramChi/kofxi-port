# Lote de contacto ampliado: celdas de agarre, aereo y excepcion de proyectil (11 octubre 2026)

Tres celdas nuevas en `docs/research/runtime/f4-mechanic-matrix-spec.toml`, todas con el modulo de
contacto y el pipeline de combate en el arranque por defecto, candidato `all` y `boot_activated=true`:

| celda | condicion | frames | cuerpos C que entran | resultado |
|---|---|---|---|---|
| `f4-contact-shen-grab` | agarre por comando 206->207 de Shen contra Adelheid | 360 | `0x8C07FF10`, `0x8C0B4C86` | pass, aceptada |
| `f4-contact-air-ash-iori` | impacto aereo: Ash en salto contra Iori (objeto 188) | 180 | `0x8C07FF10`, `0x8C0B4C86`, `0x8C0A5378` | pass, aceptada |
| `f4-contact-projectile-clash-far-whiff` | excepcion de proyectil: dos contactos reciprocos 0x10 en +88 y neutralizacion en +89 | 180 | `0x8C07FF10`, `0x8C0B4C86` | pass, aceptada |

La matriz queda en **11 celdas, 11 aceptadas**. Los escenarios ya existian y estaban documentados
(`f4-shen-command-grab-2026-10-10.md`, `f4-ash-iori-air-matrix-2026-10-10.json`,
`projectile-clash-ash-iori-2026-10-10.md`); lo que faltaba era la fila con la declaracion de
integracion y su comparacion base/candidato.

## Limites declarados

- La celda de aire cubre **una** condicion de salto; la matriz de aire documenta cuatro condiciones y
  dos controles espejados, que siguen fuera de la fila.
- Las reglas de esquina, vulnerabilidad, otros receptores y otras orientaciones no estan cubiertas
  por estas tres celdas, y asi queda declarado dentro de cada una.
- El alcance de la comparacion es estado de jugador muestreado por frame y eventos de versus; no
  RAM global ni estado de dispositivo.

## Que compara exactamente cada celda (y que no)

Con la sonda armada en las dos corridas, el comparador usa el flujo de eventos de la sonda y compara,
ademas de la RAM de los dos jugadores por frame:

- **objetos vivos**: los eventos `sample` embeben **los 0x600 bytes** de cada objeto vivo
  (`objects[].ram_hex`, 3072 caracteres hex) ademas de indice de tabla, objeto, descriptor, personaje,
  `actionID`, `x`, `y`, orientacion y mascara de caja activa. En la celda del choque se compararon
  **1.276 instantaneas de objeto** (180 frames x hasta 9 objetos) y todas coinciden, RAM incluida.
  La secuencia del choque se ve ahi mismo: en los frames 85-89 los dos proyectiles (`0x8C1A3B18`,
  `actionID 0`, y `0x8C1A412C`, `actionID 0`) se acercan (x 608/928 -> 788/824) y en el 90 el segundo
  ya no esta en la lista viva mientras el primero pasa a `actionID 1`: contactos reciprocos y
  neutralizacion, medidos e iguales en las dos corridas.
- **parejas y efectos**: `collision_callback_args` (las llamadas de contacto) y los contadores
  `combat_accumulator_write` / `combat_counter_write`, mas los instantaneos `object` y el `mapping`.
- **RAM de jugador por frame**: 360/360 (agarre) y 180/180 (aereo y choque), cero muestras distintas.

Lo que **no** se compara, y queda escrito en la fila como `unverified_observations`, son los eventos
que emite un observador de store atado a un PC de store del invitado: `action_write`,
`pending_action_write`, `action_selection_context`, `action_commit_args` y
`external_parameter_result`. Cuando un cuerpo C ejecuta esos stores no hay PC que observar, asi que
sus recuentos difieren por construccion (por ejemplo, en el agarre: 21/5, 37/21, 58/26, 16/0, 62/60).
No se declaran instrumentacion: se registran como observaciones no verificadas, y la fila las lleva.

Tambien se corrigio el comparador para alinear las muestras con el log de **versus** (los ficheros
`sample-<frame>-pN.ram` los escribe el driver de versus, no la sonda: mezclarlos abortaba con
"missing per-frame fighter RAM capture" y antes lo habria hecho pasar en falso) y se quito del puente
transcrito la nota por llamada, que enterraba el log de la sonda (491.544 eventos `tramo_callee` en
una corrida de 180 frames).
