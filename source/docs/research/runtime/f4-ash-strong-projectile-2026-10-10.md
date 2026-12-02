# F4: proyectil fuerte de Ash, acción 189

## Resultado controlado

El escenario `recomp/scenarios/projectile-control-ash-strong.toml` carga
atrás durante 70 frames y pulsa adelante + **C del juego** durante tres.
En el adaptador del escenario, C del juego es el botón Dreamcast `b`.
La acción 189 aparece desde fight frame 72 y termina en 128.

Se comparó SH-4 contra `KOFXI_C_FUNCS=all` con el mismo binario, seed,
flash inicial, equipos e inputs: ambos completan 180 frames. El comparador
exige explícitamente acción P1 189 y entrada al calculador de daño C.

**PASS:** campos de jugador, pertenencia/metadatos de objetos, los 0x600
bytes de cada objeto vivo y parejas/bytes de contacto coinciden. Son
1234 muestras de objetos, incluidas 154 de temporales.
Informe con hashes: `f4-projectile-ash-strong-manual-c-2026-10-10.json`.

| Momento | Observación en ambas rutas |
|---|---|
| +72 | Ash entra en acción 189 |
| +119 | Primer contacto aceptado contra Iori |
| +120 | Segundo contacto aceptado, otra caja receptora |
| +121 | Vida muestreada de Iori 112→103; acción receptora 305 |
| +122 | Vida 103→96; acción receptora 322 |
| +128 | Ash vuelve a acción 0 |

El registrador de contactos C y el calculador de daño C entran dos veces
cada uno. El total es 16 de vida en este estado inicial y receptor;
no se define como daño base universal. La aceptación de contacto y la
vida muestreada son fases diferentes del logger, no una medida de latencia
del control ni del hitstop.

## Relación con Arcade y límites

La Arcade Run ya mostraba acción 189 contra Terry con pérdidas consecutivas
de 9 y 7. El escenario controlado reproduce el patrón y total contra Iori;
no reproduce exactamente el contexto CPU/recursos de aquel frame Arcade.
Tampoco acredita prioridad frente a otros proyectiles, ventanas de follow-up,
instrucciones de lectura UNI ni equivalencia global de CPU/dispositivos.

Los directorios iniciales `f4-projectile-ash-strong-{base,c}-20261010`
usaron por error el botón de escenario `c` (E del juego); no son evidencia
de la acción 189. La comparación aceptada usa los directorios
`f4-projectile-ash-strong-correct-button-{base,c}-20261010` y comprueba
la acción ejecutada antes de aceptar el resultado.
