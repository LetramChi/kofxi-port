# Render estructural de sprites de Ash

Se verificó de forma independiente la cadena `PAL + Sec11 + Sec22` para
`0004_0000.UNI` y `0003_0000.PAL`, usando el renderer del parser. Los ocho
primeros descriptores producen imágenes de `80×112` con píxeles opacos:

| Descriptor | Tamaño | Píxeles opacos | SHA-256 de RGBA (prefijo) |
|---:|---:|---:|---|
| 0 | 80×112 | 2422 | `d5673ca59a028f82` |
| 1 | 80×112 | 2430 | `242d5c6a643699a6` |
| 2 | 80×112 | 2482 | `203721a31258b59b` |
| 3 | 80×112 | 2508 | `98a5574df588b968` |
| 4 | 80×112 | 2518 | `22c909f27e6be8d8` |
| 5 | 80×112 | 2509 | `93394e8acfbfb30d` |
| 6 | 80×112 | 2482 | `2558a89776a98184` |
| 7 | 80×112 | 2529 | `d7e08b37e954f31d` |

El resultado confirma que el descriptor de Sec11 y las referencias a tiles de
Sec22 forman una composición visual válida para Ash. No demuestra aún que el
juego use la misma paleta para cada estado ni resuelve el desplazamiento de
sprite, las transformaciones o la selección de páginas SOSP.
