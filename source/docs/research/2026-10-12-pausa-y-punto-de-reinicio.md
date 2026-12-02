# Pausa del 12 de octubre de 2026: estado y punto de reinicio

Se pausa el trabajo a peticion del usuario. **El plan no esta terminado.** Este documento dice que
esta cerrado con evidencia, que queda abierto y cual es el siguiente paso concreto de cada cosa,
para que la reanudacion no exija releer la sesion.

## Que esta cerrado y con que evidencia

- **F6 (salida INTERMEDIA), el hito grande**: el juego corre **sin el interprete de desarrollo**. El arreglo del emisor
  (`recomp/patches/0027-emitter-store-scan-fixes.patch`) quito el cuelgue de `0x8C0A9D9C` (de no
  terminar a 0,13 s) y con el se corrieron **las 20 celdas que la matriz tenia entonces** en la
  configuracion `DREAM_DEV_INTERPRETER=OFF`: 20 de 20 aceptadas, los mismos tiempos que con
  interprete (`docs/research/runtime/f6-nointerp-matrix.json`).
  **Limite actual**: la matriz tiene ya **25** celdas, y estas **cinco no estan acreditadas sin
  interprete** las cinco son: `f4-ai-round-timeout`, `f4-input-command-window-iori`, `f4-roster-r1-kyo-shared-body`, `f4-roster-r2-ash-strong`, `f4-roster-r2-iori-projectile`.. Repetir `scripts/run_f4_matrix.py --binary
  build/nointerp/games/kofxi/kofxi_boot` sobre el spec actual, con `--out-root` aparte, cierra esa
  distancia y es el primer paso natural al reanudar.
- **Matriz de mecanicas F4**: **25 celdas, 25 aceptadas** (`f4-mechanic-matrix.json`), con la mayoria
  de filas a **0 frames de diferencia de ciclos**.
- **Fin de ronda**: el reloj real es `0x8C27CB78` (el visible `0x8C131E2C` es copia derivada) y el
  disparador es el flag `0x00040000` de `0x8C35BF24`. Medido de punta a punta
  (`f4-round-end-trigger-2026-10-11.md`).
- **Reglas de equipos**: el cambio mete al tercer miembro y el lider no influye; el KO entra el
  siguiente miembro (el contador no basta, el golpe dispara) y es celda.
- **Ventanas de comando**: cargado de Ash 17 frames, cuarto de circulo de Iori 10, cada uno con celda
  (`f4-input-command-window-2026-10-11.md`).
- **Roster**: inventario de los 43 UNI y plan de pruebas por clase, con las clases R1 y R2 ejecutadas.
- **Progresion con semilla**: reproducible y con control (misma semilla identico byte a byte, semilla
  distinta difiere).
- **F9**: reproduccion desde cero (submodulo limpio mas parches: construye y corre) y el metodo de
  comparacion con sus dos trampas.
- **Comparador**: empareja actores por lado y no falla abierto si faltan volcados.

## Que queda abierto (y su siguiente paso)

1. **Generalizar las ventanas de comando al resto del roster** (F4): medir mas personajes con el
   mismo criterio. Cuidado conocido: en comandos de movimiento los intentos deben ir separados ~200
   frames o el movimiento se filtra y el barrido sale no monotono.
2. **Cuerpo del tag** (equipos): el indice ya esta fijado (`0x8C07794C`, indice 19 de la tabla de 21
   en `0x8C12B3DC`); falta el cuerpo que ejecuta la accion 66.
3. **Victoria/derrota como resultado** (IA y partida): el temporizador y su disparador estan; falta
   el resultado calculado. El relevo tras el KO **si entra** (Terry, `slot 1`, controlado desde
   ~f400 en `artifacts/versus/match-ko/`); lo que engana es el muestreo de jugador, que da «sin
   actor» porque el `point` que usa se queda en 0. Leccion escrita en
   `f4-teams-rules-2026-10-11.md`: tras un KO se leen los **objetos** y su `slot`. Escenarios:
   `recomp/scenarios/f4-teams-tag-ko.toml` y `f4-ai-match-ko.toml`. **Ademas, versus no puede
   responder al resultado**: con el P1 a cero de salud la cadena de escenas es identica a la normal,
   asi que el contador de salud no decide; la via es el modo arcade.
4. **F5**: alcanzables y observables combate, fin de ronda, salida a pantalla final y cambios de
   escena por input; faltan las **etiquetas** de esas pantallas (`0x0201` esta descartado como
   identificador de Player Select por `arcade-entry-2026-09-23.md:44-51`) y el KO encadenado al
   resultado. Tres experimentos escritos en `f5-final-screens-2026-10-11.md`, dos sin recompilar.
5. **F7**: un destino verificado (Linux x86-64); falta un segundo antes de declarar portabilidad.
6. **F8 (Switch/PS4)**: bloqueado por falta de hardware y cadenas de herramientas; no se escribe un
   backend sin poder ejecutarlo.
7. **Captura viva de los cinco cuerpos**: falta el replay de arcade que los ejecute.
8. **Eventos por PC de store**: diagnostico y decision escritos
   (`f4-store-pc-events-design-2026-10-11.md`, opcion A elegida); implementacion diferida a
   proposito porque es refinamiento de evidencia, no criterio de aceptacion.
9. **Seis filas de la matriz** siguen con 1-9 frames de diferencia de ciclos, declaradas.

## Como reanudar

La lista de tareas vive en el estado del objetivo (21 items, 13 cerrados). Todo el trabajo esta
commiteado; el submodulo esta limpio. La maquina tiene 6 GiB de RAM: construir con `--parallel 3` y
no solapar dos builds ni una build con el emulador.

## Correccion del balance: F6 intermedio no es F6 final

Al dar el estado por fases se dijo «F6 ~85%». Es enganoso: lo acreditado es la **salida intermedia**
del plan (`plan-maestro-decomp-port.md:497`, «build estatico jugable sin interprete en los casos
aceptados»), y **falta la salida final** del mismo lote (lineas 489-495), distinta y **sin empezar**:

- **retirar la dependencia de traduccion automatica**: poder compilar la logica recuperada **sin
  regenerar sus funciones desde el binario original**;
- **separar los modulos grandes** (scripts, animacion, actores, contacto, reglas, escenas, recursos)
  tras estabilizar equivalencia, manteniendo procedencia y contratos;
- **auditar** overflow, conversiones, shifts, alineacion, aliasing, limites y precision FPU, con
  sanitizadores y casos de borde dirigidos.

Balance honesto: **F6 intermedio hecho; F6 final sin empezar.**
