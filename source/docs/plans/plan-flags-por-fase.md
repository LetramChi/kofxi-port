# Plan: buscar banderas de configuración por cercanía a las fases del juego

**Estado:** plan (10-nov-2026). No hay trabajo cerrado aquí; el resultado de partida son las anclas de la
tabla de abajo, medidas en `docs/research/runtime/unlock-bosses-2026-11-10.md`. No cambia el orden del
plan maestro; es un trabajo de investigación opt-in del host.

## Idea

Una bandera de desarrollo se lee en el módulo que modifica. Las que ya conocemos lo confirman: el
desbloqueo de personajes se lee en la rutina del selector, el reloj congelado en la del reloj de ronda y
el LDM libre en la de disponibilidad de comandos. Si se sabe qué funciones corren en cada fase (selección,
orden, entrada, pelea, cierre de ronda, resultados), las banderas de esa fase deberían estar en
variables globales que esas funciones comprueban y que quedan cerca, en el binario, de las anclas.

## Anclas conocidas (ya medidas)

| Fase | Ancla (función) | Bandera | Efecto probado |
|---|---|---|---|
| Selección de personaje | `0x8C06779C` | `0x8C35AB40` bits `0x01..0x40` (PS xxx), `0x80` (PS SAME) | desbloquea ids 33..39; repetir personaje en el equipo |
| Selección (máscara) | `0x8C066646` | `0x8C18F09A` | máscara de liberación por tiempo |
| Pelea: disponibilidad de comandos | `0x8C07C854` | `0x8C35AB3C` `0x20000000` (L CMD FREE) | el LDM sale con un personaje que no es líder |
| Pelea: reloj y judgement | `0x8C0A7964` | `0x8C35AB38` `0x10` (Time Stop) | reloj de ronda congelado |
| Menú de debug | `0x8C05C9C4`, init `0x8C05D0D0` | `0x8C35AB38/3C/40` | define las 63 opciones |

Distribución estática de lectores directos (literal del word): grupo 0, 24 funciones; grupo 1, 9; grupo 2, 3,
todas entre `0x8C05xxxx` y `0x8C0Exxxx`. `QUICK FREE` y `SAVING FREE` no tienen lector directo (inertes).

## Avance del 10-nov

Hecho: paso 1 (tabla bit -> lectores de las 63 opciones, con
`scripts/scan_debug_flag_readers.py`) y el primer barrido de pruebas A/B; resultados y mapa de
módulos de depuración en
[`debug-flags-search-2026-11-10.md`](../research/runtime/debug-flags-search-2026-11-10.md). Quedan los
pasos 2 a 4 (fases y funciones exclusivas por fase) y la decodificación de `SXA_SYSTEM_SETTING`.

## Método

1. **Tabla bit -> lectores (estático).** Para cada una de las 63 opciones, listar las funciones que
   comprueban su bit (`tst #imm,r0`, `tst rA,rB` con literal potencia de dos, `and`). Ya hecho para los 3
   bits de arriba; falta el resto. Un bit sin lector es inerte (se descarta sin probarlo).
2. **Mapa de fases.** Marcar ventanas de frames por la palabra de escena (en las corridas del 10-nov:
   `769` selección, `771` orden, `50463491` pelea, `50529032`/`50856706`/`50856716` cierre y
   resultados, `51118852`, `50594566`, `328193` fin) y las fases de selección/orden de los eventos de arranque.
3. **Funciones por fase.** Con la ruta calls-only del recomp (`KOFXI_UNI_TRACE_CALLS`,
   `KOFXI_UNI_CALLS_ONLY=1`) o muestreo de PC (`--sample`, `--sample-file`) recoger qué funciones corren
   en cada ventana y quedarse con las exclusivas de cada fase.
4. **Búsqueda por cercanía.** Para cada función exclusiva y para cada ancla, mirar las funciones en
   ±0x2000 bytes y listar las variables globales que prueban con una máscara de un solo bit. Priorizar las
   que viven en la BSS (se ponen a cero en cada arranque: `0x8C15EA80-0x8C38DC60`), se escriben desde pocos
   sitios (init/menú) y no cambian por frame.
5. **Validación A/B.** Cada candidato se prueba con `scripts/probe_debug_flag.py` (mismo escenario con y
   sin la escritura, comparando vida, stun, guard, meter, acción, reloj y timeover) más un escenario que
   ejerza la fase. Si no cambia nada, puede ser inerte o necesitar otro contexto: se registra así, sin
   dar el efecto por descartado.
6. **Otras fuentes de configuración.** La flash solo guarda siete registros (`SXA_TOTAL_TIME`,
   `SXA_CREDIT_CONF`, `SXA_COIN_NUM`, `SXA_SYSTEM_SETTING`, `SXA_CREDIT`, `SXA_MVSPTIME`, `SXA_MVSPINFO`);
   `SXA_SYSTEM_SETTING` son los ajustes del test menu. Decodificarlo es un trabajo aparte.

## Criterio de aceptación

Una bandera nueva se da por encontrada cuando hay (a) un lector estático con la máscara y (b) una
diferencia medible A/B en una fase concreta, o (a) solo, marcada como «lector sin efecto probado».
Nada de esto es aceptación de gameplay ni cierra una fase del plan maestro.

## Riesgos

- Muchos lectores pueden estar compilados con la condición fija: ya pasa con 59 de las 63 opciones.
- Una prueba negativa depende del escenario (un solo golpe conectado en la de `PIYO/GRAD MUTEKI`).
- `QUICK/SAVING FREE` y similares pueden consultarse por otro camino (máscaras calculadas, no literales).
