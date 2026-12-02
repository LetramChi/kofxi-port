# F4: selector3695F4 y consulta de registros por lado

## Escritores y evidencia negativa delimitada

Se inspeccionaron los **44 keyframes RAM** de las dos capturas arcade: byte8C3695F4 vale0 en todos, incluidos los keyframes de entrada a word0308. El JSON `f4-scene-selector-keyframes-2026-10-10.json` conserva valores, escena word, cuatro bytes de registros por lado, frame, ruta y SHA-256. Los keyframes son dispersos: no excluyen valores transitorios entre muestras ni prueban qué callback se ejecutó.

Escritores confirmados estáticamente en la unidad12:

| PC | Escritura |
|---|---|
| 0D2EAA | selector=0 al preparar la ruta0D2E94 |
| 0D3272 | selector=3 si byte[registro]==6 |
| 0D33AA | selector=2 si signed8(registro+18)>=2 |
| 0D33D8 | selector=1 en la otra rama de esa comparación |

El registro viene de un puntero privado del caller; sus campos/semántica deben identificarse. Esto no permite etiquetar3695F4 como ganador P1/P2.0D2EF4 sólo selecciona dos callbacks0308 para valores1/2. La ruta alternativa0CD9C4 sigue siendo candidata para las transiciones arcade. Las notas previas de literal pointers son estáticas y no prueban tablas: las ocurrencias vistas son también pools de mov.l.

## Consulta recuperada0A39C8

`uni_8c0a39c8()` lee, en orden, los bytes de8C27CBAE+i*1F8 para i=0..3. Retorna máscara con bit i **únicamente cuando el byte es exactamente2**. Valores con bit1 encendido como3/82 no cuentan. No escribe memoria externa. El original usa frame privado de12bytes y retorna una máscara0..15.

La consulta aparece en0CD84C y0CD9C4; sus consumidores aplican AND3 en las rutas inspeccionadas. No se denomina todavía máscara de ganador o de jugador humano/CPU: requiere semántica del registro y escritores.

Pasan **8.192 comparaciones semánticas** (cuatro posiciones variadas × todos los256 bytes × ocho combinaciones0/2 de los otros tres registros), con retorno y orden de las cuatro lecturas iguales al SH-4 interpretado. Pasan además las524.288 regresiones de0950CC. No se agotó256^4 ni se probó ABI/ciclos/IRQ/private stack.

```sh
CCACHE_DISABLE=1 cmake --build build/recomp --target kofxi_verify_uni_scene_transition --parallel 8
build/recomp/kofxi_verify_uni_scene_transition decrypted/ax3201p01.fmem1.dec
```

Evidencia con hashes: `f4-scene-side-mask-2026-10-10.json`. Código C enuni.c; sin activación boot. El próximo lote debe recuperar las consultas0A3B50/0A3AF0 y ramas0CD84C, asociando condiciones a callbacks en las ventanas arcade. Política de resultado, round clock, IA y progresión siguen abiertas; F4 no está completo.
