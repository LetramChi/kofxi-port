# R01 — Corrección de campo y búsqueda de fixtures para `0x8C082616`

Fecha: 2026-10-25. Esta nota corrige una interpretación errónea de una lectura
anterior y delimita qué capturas disponibles cubren el gate de la función. No
retira el puente, no cambia su implementación y no representa aceptación natural
de A029.

## Campo correcto y contrato confirmado

En el cuerpo emitido de `build/recomp-win-window/games/kofxi/gen/kofxi.cpp`, la
función forma `actor + 616` (el literal es **616 decimal**, `0x268`) y lee una
word en `actor + 0x270`. Por tanto, `actor+0x268` es el comienzo de estado
**inline**, no un puntero. La condición inicial es `(u32)(actor+0x270) & 8`.
Si está cerrada, salta la preparación de transición y continúa a
`0x8C0829AC`; no se debe inferir invalidez a partir del valor de la word en
`actor+0x268`.

Con gate abierto, el cuerpo pasa el `s16` leído en `actor+234` como índice a `0x8C0BC7B8`, que
consulta una tabla de bytes con extensión signed en `0x8C35B058`, convierte el
resultado a byte sin signo e indexa un registro de stride 152 en
`0x8C35B1F0`. Devuelve el **puntero leído en ese registro**, no la dirección del
registro. `0x8C082664` toma el bloque de estado inline y ese puntero de fila.
Comprueba la máscara `0x49200` en `state+8`; compara el low-word del primer word
de la fila con el word en `state+12` mediante las instrucciones `mov.w` y
`cmp/hs` emitidas. Si pasa, indexa una palabra de la fila con el valor unsigned
de `state+12`, actualiza `state+0/+4`, limpia bits de `state+8` y llama a
`0x8C082330(state)`. Estas son operaciones observadas en el cuerpo, sin inferir
nombres semánticos de los campos. La ruta retorna `1` si completa esa transición
y `-1` si `0x8C082664` rechaza; la función exterior siempre ejecuta
`0x8C0829AC` y finalmente retorna `0`.

Los cinco callsites emitidos revisados pasan `r4=actor`, `r5=context`. El
contrato estático no basta para sustituir el bridge: `0x8C0829AC` es un cuerpo
de 858 bytes con nueve sitios de llamada directos (incluye una llamada a
`0x8C0BC7B8` y dos a `0x8C08D490`). Algunos destinos ya tienen cuerpo C; los
restantes deben recuperarse o permanecer como callbacks explícitos y cubiertos.

## Capturas y límites

- El snapshot completo de frame 3650 y la captura retrocedida a la entrada A029
  contienen bytes inline en `actor+0x268`; su word de gate en `actor+0x270` es
  `0x00000004`, de modo que ambas son candidatas válidas para la ruta de gate
  cerrado, no para la transición activa. La captura retrocedida tiene SHA-256
  `A9EF445C7A1900CBA292A5738CCC6C4395843594AC5807235B791C78C3EB5F04`.
- Se examinaron todos los 690 archivos `.ram` de 16 MiB bajo `artifacts/` y los
  objetos de jugador vivos indexados por `0x8C217FD0`: 444 observaciones
  válidas de slots de luchador; ninguna tenía `(actor+0x270)&8` activo. Esto
  describe solo el corpus local y los slots identificados, no demuestra que la
  rama no ocurra en otros escenarios o instantes.
- Las capturas Duck/Gato revisadas incluyen estados posteriores a acciones, pero
  sus words de gate tampoco tienen el bit `0x8`. No sirven para afirmar
  cobertura de la rama de transición.

No se debe volver a describir `actor+0x268=0x2700` como puntero inválido: el
valor pertenece al bloque inline. Se puede continuar con pruebas diferenciales
dirigidas usando status/tablas sintéticos bien formados y comparador completo,
etiquetándolas como dominio dirigido. La evidencia de gate activo capturada y
la aceptación natural de A029 siguen pendientes; el bridge permanece intacto.

## Receta de búsqueda reproducible

Desde la raíz del repo, recorrer cada `artifacts/**/*.ram` de exactamente
`0x1000000` bytes; leer los seis slots `u32` en `0x8C217FD0 + 4*i`, conservar
punteros cuyo byte alto sea `0x8C`, y comprobar la word little-endian en
`(actor & 0x00FFFFFF)+0x270` con máscara `0x8`. Resultado de este corte:
`ram_16m=690`, `fighter_slots_valid=444`, `active_gate=0`.

## Estado

No se modificó `uni.c` ni se cambió el bridge. En el corte de esta nota quedaba por crear o adaptar
un diferencial dirigido para el contrato `082616`/`082664` con memoria de estado
y tablas explícitas, cubrir gate cerrado/abierto y resultados de transición, y
comparar con el cuerpo emitido. No atribuir a ese diferencial cobertura de
entrada natural, CPU/ciclos/IRQ globales o cierre de R01.
El avance posterior del mismo día se registra aparte en
[estudio diferencial dirigido](a029-082616-directed-study-2026-10-25.md).
