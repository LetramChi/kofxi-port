# Lote de movimiento activado y comparado con la linea base traducida (11 octubre 2026)

El lote deja de ser C verificado por funcion y pasa a ser **C activo en el runtime comparado a nivel
de juego**. Mismo binario, mismo escenario (`f4-movement-ash-oswald.toml`, 240 frames), mismo guion
nativo, mismo flash inicial:

| corrida | seleccion | eventos | overrides entrados |
|---|---|---|---|
| baseline | `KOFXI_C_FUNCS=none` (linea base traducida) | 447 | 0 |
| candidato | 13 nombres del lote transcrito | 447 | 11 de 13 |

`scripts/compare_recomp_manual_c.py artifacts/versus/f4-activation-baseline
artifacts/versus/f4-activation-candidate --function <13 nombres> --address <13 direcciones>`:

```json
{ "status": "pass", "gameplay_state_equivalent": true,
  "timing_status": "equivalent", "strict_equivalent": true,
  "status_scope": "gameplay_state_and_observed_events" }
```

Los dos cuerpos que no entran (`0x8C0DCAA8`, `0x8C0DCB04`) son exactamente los que el escenario no
ejecuta: coinciden con las cero capturas de la sonda, asi que el candidato cubre todo lo que el
escenario ejercita.

## Contrato de activacion

`recomp/devices/uni_manual.cpp` añade el adaptador generico de cuerpos transcritos: puente sobre el
`Ctx` vivo (`call_guest_indirect` para cada llamada, con el fichero de registros copiado de ida y
vuelta), suma de los ciclos que el cuerpo acumula, y `NonLocalReturn` cuando el destino del `rts` no
es el `pr` de entrada. Se activa por nombre (`KOFXI_C_FUNCS=uni_transcribed_movement`) o por
direccion, y **no** entra en el arranque por defecto: eso es lo que la fila de matriz decide.

## Etiquetas de estado viejo->nuevo por jugador

De los eventos `action_write` de la sonda en el sitio unico de commit (`0x8C06E538`), en las mismas
ventanas donde el diferencial por funcion pasa:

- **agacharse** (ventana relativa 60-100, frames 6017-6023, diferencial 8/8 y 4/4):
  `0x8C19711C 0->4@6019 4->5@6022`, `0x8C199B6C 0->4@6019 4->5@6023` — los dos jugadores.
- **salto y aterrizaje** (ventana relativa 100-170, frames 6057-6119, diferencial 10/10 y 10/10):
  `0x8C19711C 5->6@6059 6->0@6060 0->8@6069 8->11@6073 11->23@6108 23->2@6109 2->0@6119` (la cadena
  documentada `0->8->0x0b->0x17->2->0`) y `0x8C199B6C 5->6@6059 6->0@6060 0->2@6089 2->0@6119` (el
  jugador 2 no salta en el guion).

## Limites que siguen declarados

- La activacion es **opt-in por nombre**: el arranque por defecto sigue siendo solo el tramo de
  solicitudes. La fila de matriz declara `boot_activated=false` por eso.
- En el candidato **siguen traducidos** el driver `0x8C075A2C` (que llama a los activados) y los
  callees directos de los cuerpos activados `0x8C0A377A`, `0x8C0A3836`, `0x8C0A5E94`, `0x8C079176`,
  `0x8C079B32`, `0x8C0BC976`, `0x8C0BCFEE`, `0x8C0BD116` y `0x8C0B6388`: tienen cuerpo C verificado
  pero todavia **sin adaptador de runtime**. Tener el cuerpo en `uni.c` no es activacion.
- El escenario no ejecuta `0x8C0DCAA8` ni `0x8C0DCB04` (llamada indirecta): siguen escritos sin
  verificar y necesitan su propia ruta.
- El lote cubre la ruta de estado; los otros seis lotes de F4 y F5-F9 siguen abiertos.

## Fila de matriz

`scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml --only
f4-movement-ash-oswald` produce `pass | aceptado=False`: el diferencial pasa, y la fila **no** se
acepta porque declara `boot_activated=false` (la activacion del lote es opt-in por nombre, no el
arranque por defecto, que hoy sigue siendo solo el tramo de solicitudes). La celda lista en
`callees_still_original` el driver y los nueve callees directos de los cuerpos activados que
todavia corren traducidos, con cuerpo C verificado pero sin adaptador de runtime.

## Activacion por defecto y arranque limpio

El lote entra en el **arranque por defecto**: sin `KOFXI_C_FUNCS`, `uni_manual.cpp` activa los once
cuerpos con evidencia de juego. Los otros dos (`0x8C0DCAA8`, `0x8C0DCB04`) **no**: ningun escenario
los ejecuta todavia, y la regla de este arbol es que lo no validado se pide por nombre. La tabla del
adaptador lleva el flag por cuerpo, no una condicion generica.

Evidencia con el binario final (`kofxi_boot` relinkado), arranque por defecto contra la linea base
traducida, tres rutas:

| ruta | muestras por frame | eventos | cuerpos C entrados |
|---|---|---|---|
| `f4-movement-ash-oswald` | 480/480 identicas por SHA-256 | 447/447 sin diferencia | 11 |
| `f3-ash-b-hit-oswald` | 480/480 identicas | 444/444 sin diferencia | 11 |
| `projectile-control-ash` | 480/480 identicas | 456/456 sin diferencia | 11 |

Con el comparador (candidato que nombra los once) las tres dan `status=pass`,
`gameplay_state_equivalent=true` y `timing_status=equivalent`. La celda
`f4-movement-ash-oswald` de la matriz queda **`pass | aceptado=True`**.

## Bug real del guardin de retorno no local (cazado antes de enviarlo)

El adaptador copiaba `ctx.pr = regs.pr` **antes** de comparar `regs.pc != ctx.pr`, así que comparaba
el valor consigo mismo y nunca habria detectado un destino de `rts` alterado. Ahora guarda el `pr` de
entrada antes de ejecutar el cuerpo y compara contra ese valor, y registra el caso. **Control
negativo**: con un cuerpo parcheado para reportar `0xDEADBEEF`, el runtime imprime
`kofxi C override: 0x8c076870 returned to 0xdeadbeef, not to its caller 0x8c0b0800 (non-local return)`
y el diferencial del harness lo dice igual (`rts destination C=deadbeef expected=8c00f000`); el
cuerpo se reemitió despues y todo vuelve a pasar.

Nota de build: el cuerpo vive en `uni.c`, que enlaza en el ejecutable, no en la libreria
`kofxi_devices`: cualquier control negativo de runtime exige recompilar y **relinkar `kofxi_boot`**.

## Dependencia traducida que queda (medida, no estimada)

Corrida del escenario de movimiento con el arranque por defecto y la sonda armada
(`artifacts/uni-probe-dep/events.ndjson`), 240 frames:

- entradas a cuerpos C activados: **53.744**
- despachos que salen de un cuerpo C: **45.333**
  - a cuerpos del lote activados: **33.270 (73,4 %)**
  - al tramo de solicitudes (también C): **5.103 (11,3 %)**
  - a código **todavía traducido**: **6.960 (15,4 %)** en 22 destinos

Los destinos traducidos con más peso son `0x8C0A3836` (4.785), `0x8C0FC7E0` (memmove, 1.339),
`0x8C058D0C` (464), `0x8C0BCFEE` (93), `0x8C0BD116` (62) y `0x8C0A377A`/`0x8C0BC976`/`0x8C079B32` (31
cada uno). Esos ocho concentran el 96 % del residuo, así que son la lista corta para el siguiente
paso si se quiere una ruta de estado sin código traducido.
