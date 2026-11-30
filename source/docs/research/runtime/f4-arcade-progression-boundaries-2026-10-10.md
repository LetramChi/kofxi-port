# F4: límites de progresión en las capturas arcade

Se añadió `scripts/study_recomp_arcade_progression.py` para indexar todas las muestras de frame de las dos capturas del usuario. Rechaza huecos/duplicados de frame; registra segmentos de escena, cambios de identidad raw en `fighters`, cruces positivos→cero y cruces de health word positivo→no positivo signed16 por entrada de `actors`. Conserva SHA-256 de cada fuente. No utiliza etiquetas visuales inventadas para scene ni char_id.

| Captura | Frames | Segmentos de escena | Cruces health signed16 en actors |
|---|---:|---:|---:|
| 20261010T020041.480546Z | 33.446 | 21 | 0 |
| 20261010T140935.195789Z | 13.704 | 11 | 6 |

Los seis puntos de la segunda captura son frames **3858, 5156, 6840, 10507, 11649 y 12790**, todos en escena raw **0x03020303**. Los words cambian respectivamente 5→0, 2→FFFF, 1→FFFF, 9→FFFF, 3→FFFF y 4→0. Las entradas son tabla3 salvo tabla4 en 5156. FFFF se conserva crudo y se interpreta como -1 únicamente para seleccionar el límite; no se afirma una regla universal de KO a -1.

La segunda captura cambia de 0x03020303 a 0x03030308 en frame7385 y de nuevo en13318, con vuelta a 0x03020303 en8678. La primera entra cinco veces a 0x03020303 (1044,6786,13702,20653,28290). Esto establece ventanas de progresión observable, no el significado definitivo de cada escena ni sus callbacks causales.

## Limitación encontrada

`fighters` no es un registro suficiente de ambos luchadores durante esta captura: en frame4000 el player2 tiene object=0 mientras actors tabla3 mantiene object=0x8C199FE4 y health=FFFF. El reporte conserva ese hecho y escanea actors separadamente. Los char_id exportados se conservan como campos raw sin usarlos como identificación certificada del roster. La primera captura no tiene cruces detectados con este predicado; eso no demuestra ausencia de KO, ni justifica descartar sus datos.

PC/PR son muestras al frame, no la función que realizó el store de vida o decidió el ganador. No se deduce el round clock del state_timer de animación. El siguiente experimento del lote IA/partida debe usar los keyframes anteriores a estas ventanas y observar stores/callsites de resultado y transición; la recuperación C y la equivalencia de temporizador/ganador/progresión siguen pendientes.

## Reproducción

```sh
python3 scripts/study_recomp_arcade_progression.py artifacts/arcade-runs/20261010T020041.480546Z/events.ndjson artifacts/arcade-runs/20261010T140935.195789Z/events.ndjson --out docs/research/runtime/f4-arcade-progression-boundaries-2026-10-10.json
```

El JSON contiene las fuentes con hash, muestras de antes/después, límites de todos los segmentos y las limitaciones de interpretación. Este avance no acredita cierre del lote IA/partida ni F4 completo.

## Desglose de escena tras recuperación0950CC

El long scene empaqueta word27CB64 y word27CB66. El JSON conserva raw y añade ambos campos explícitos. La transición raw03020303→03030308 corresponde al word actual0303→0308; la interpretación del word contiguo depende del escritor. Véase `f4-scene-transition-word-2026-10-10.md` para la operación C comprobada y sus límites.
