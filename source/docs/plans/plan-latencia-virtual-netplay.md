# Plan: latencia virtual para netplay (offline 0 cuadros, online "se pierden" los ocultos)

> **Estado (2026-12-01):** Fase A medida solo en parte (costo por componente) y H2 probada en un escenario
> limitado. Resultados y límites en `tests/RESULTS-latencia-virtual.md`. Las cifras citadas salen del
> README, de `tests/RESULTS.md` y de `startup.log` de una Mac M2 Pro. Lo demás son hipótesis y está
> marcado como tal. Pendiente principal: repetir lo medido con repeticiones de **dos jugadores humanos**
> (sección 11).
>
> Relacionado: `plan-input-lag-dreamcast.md` (otro tema: lag del port de Dreamcast frente a Atomiswave).
> Aquí se habla del port nativo de Atomiswave.

## 1. Objetivo

Que offline el control responda con **0 cuadros** de retraso añadido por el programa, y que online el
retraso de entrada de netplay (D) quede **oculto** por cuadros especulativos (run-ahead, k), de modo
que dos jugadores con ping razonable sientan algo parecido a jugar offline.

Criterio de éxito (a confirmar con Pablo antes de empezar):

- Offline: latencia de control a pantalla igual o menor que hoy con run-ahead 1.
- Online con D = 2 y ping ≤ 60 ms: la latencia percibida es la de offline sin run-ahead, sin tirones
  ni saltos visibles que antes no existían.
- Ninguna regresión de determinismo: mismos hashes de estado entre ambos lados.

## 2. Modelo

```
latencia percibida (cuadros) ≈ P + D − k
```

| Símbolo | Qué es | Valor hoy |
|---|---|---|
| P | retraso propio del juego entre leer el botón y dibujar el resultado | el juego lo dibuja 2 cuadros después; el port ya quita 1 → **P = 1** (README, "Run-Ahead") |
| D | retraso de entrada de netplay (solo del lado local) | `AUTO`: 1 en red local; sube 1 por cada 16 ms de retraso de ida |
| k | cuadros de run-ahead (cuadros especulativos que se muestran) | 0 o 1 offline; **desactivado en netplay**; `2` desactivado desde la 9.8 |

Hipótesis de diseño: el "lag virtual" es la capacidad de k. Usar `k ≤ P + D`; más allá se muestra un
futuro del rival que no existe.

La fórmula es un modelo, no una medida. **Fase A** la verifica.

## 3. Lo que ya sabemos (con fuente)

- El run-ahead de 1 cuadro cuesta emular un cuadro extra sin dibujo extra; medido 4.6–5.7 ms por
  cuadro sin él y 5–10 ms con 1, en los dos PC de prueba (README).
- Se apaga solo si más del 20% de los cuadros pasan de 16.7 ms durante 2 s, y vuelve tras 30 s buenos.
- Offline-only: "se apaga solo en netplay" (README).
- En una M2 Pro: juego 3.4 ms por cuadro de media (máx 10.8), presentar 1.6 ms, latencia de control a
  pantalla 4.5 ms de media (máx 39.9) con `INPUT LAG LOW` (`startup.log`, 2026-12-01).
- Audio en esa misma sesión: colchón de 2646 muestras (60 ms), cola mínima en marcha 1789 muestras.
- Hay instrumentación reutilizable: `kofxi idle: ... would_skip= checks= mismatches= frames_hashed=`
  compara estados con un modo alternativo; `rendimiento total` desglosa juego, rollback, espera de red,
  dibujar, presentar y guardar por cuadro.

## 4. Preguntas abiertas

1. ¿Cuánto del tiempo de un cuadro de juego se va en AICA (ARM7 + DSP), PVR/TA y CPU SH-4?
2. ¿Un cuadro especulativo puede saltarse AICA y TA sin cambiar el estado que importa para la jugabilidad?
3. ¿Por qué `2 FRAMES` daba tirones entre rondas (9.8) y se puede arreglar?
4. ¿Cuánto cuesta guardar y restaurar estado por cuadro (rollback y run-ahead a la vez)?
5. ¿Qué k aguanta cada PC de prueba antes de pasar de 16.7 ms?
6. ¿Cómo se ven los errores de predicción del rival con k alto y ping alto?
7. ¿Cuánto del lag que se siente es audio (colchón de 60 ms) y envío de red, no emulación?

## 5. Fases

Cada fase termina con una decisión escrita (sección 7). No se pasa a la siguiente sin ella.

### Fase A: línea base y verificación del modelo (sin cambiar código del juego)

| Medida | Cómo | Resultado esperado |
|---|---|---|
| Latencia de control a pantalla offline, k = 0 y 1 | línea `latencia:` de `startup.log`; ideal: cámara de alta velocidad o fotodiodo, mismo monitor | confirmar P y que k = 1 la baja ~16 ms |
| Latencia online, D = 1, 2, 3 | misma cámara, dos PC, ping medido | confirmar `P + D` (sin run-ahead) |
| Costo por cuadro por componente | contadores de tiempo alrededor de AICA, PVR/TA y CPU en `kofxi_frameprof` | tabla ms por componente, media y p99, en M2 Pro y en los 2 PC de prueba |
| Costo de guardar y restaurar estado | ya existe la columna `guardar`; medirla con rollback activo | ms por guardado y por restauración |
| Audio y red | medir colchón de audio y el instante en que se envía el UDP respecto a la lectura del control | ms que se podrían recortar |

Salida: `tests/RESULTS-latencia-virtual.md` con las tablas. **Si la fórmula no se cumple, se corrige el
modelo antes de seguir.**

### Fase B: hipótesis y cómo se refutan

| # | Hipótesis | Prueba que la refuta |
|---|---|---|
| H1 | AICA y TA son ≥ 30% del costo de un cuadro | Fase A: si son < 15%, el modo liviano no vale la pena |
| H2 | Un cuadro especulativo sin AICA ni render deja el mismo estado de jugabilidad | correr 10 repeticiones grabadas con modo liviano y completo; comparar hash por cuadro; cualquier diferencia que cambie el resultado la refuta |
| H3 | El tirón de `2 FRAMES` entre rondas viene de cuadros donde el juego se salta cuadros o carga | reproducir con `--press` y un perfil por cuadro en el cambio de ronda |
| H4 | k = 3 cabe en 16.7 ms con el modo liviano en los 3 PC | Fase A más H1 y H2: costo proyectado = (1 + k) × costo liviano |
| H5 | rollback (ventana 6–8) más k no desborda el cuadro | simular con `KOFXI_NET_SIM` y pérdidas de paquetes, medir p99 |
| H6 | recortar el colchón de audio a ~30 ms no produce cortes | `audio cortes` del log durante 30 min de juego |
| H7 | enviar el UDP en el instante de leer el control ahorra ≥ 1 ms | medir el instante de envío antes y después |
| H8 | un predictor del rival mejor que "repetir el último" baja los rollbacks > 20% | contar rollbacks en repeticiones grabadas con ambos predictores |

Nota: las repeticiones de la fase 11 y `tests/replay_sim` permiten correr H2, H5 y H8 sin dos personas.

### Fase C: prototipos mínimos (solo los de las hipótesis que sobrevivan)

- **C1. Cuadro especulativo liviano** (H1, H2): bandera por cuadro que salta AICA y envío de TA, detrás de
  una variable de entorno. Validar con hash de estado contra el modo completo.
- **C2. Run-ahead k = 2 y 3 offline** (H3, H4): arreglar el tirón entre rondas y subir el tope.
- **C3. Run-ahead en netplay** (H5): `k = min(D, k_máx, holgura de CPU)`, con el mismo mecanismo de
  apagado del 20%. Mostrar `LAG x (y ocultos)` en el menú.
- **C4. Recortes baratos** (H6, H7): colchón de audio y momento del envío UDP.
- **C5. Predictor** (H8): solo si H8 se cumple con margen.

### Fase D: validación en vivo

- Mac contra Windows, ping real, 30 min de juego, D = 1, 2, 3, con y sin run-ahead online.
- Registrar: ping, D, k, rollbacks por minuto, saltos visibles reportados, `audio cortes`, p99 de cuadro.
- Las partidas de Fase D las coordina Pablo; nadie decide el resultado solo con medidas de laboratorio.

## 6. Rutas posibles

| Ruta | Qué incluye | Cuándo conviene | Riesgo principal |
|---|---|---|---|
| R1. Solo recortes baratos | C4 | H1 o H2 refutadas, o poco tiempo | gana pocos ms; no resuelve D |
| R2. Run-ahead offline 2–3 | C2 (+ C1 si hace falta) | las medidas muestran holgura de CPU y lo que se quiere es solo offline | no ayuda en netplay |
| R3. Run-ahead online | C1 + C2 + C3 | H1, H2, H4 y H5 se cumplen | saltos visibles del rival con k alto; PC lentos |
| R4. Ruta mixta, k adaptativo por PC | R3 con tope por holgura medida | los PC de prueba difieren mucho en costo | más complejidad de configuración |

## 7. Criterios de decisión

Decidir al final de cada fase, por escrito, en la tabla de la sección 9.

- **Ir a R3 o R4** si: la fórmula de la sección 2 se cumple (error ≤ 0.5 cuadro), H2 pasa sin diferencias,
  y el costo proyectado de `1 + k` cuadros cabe en 13 ms (con margen) en al menos 2 de los 3 PC de prueba.
- **Quedarse en R2 o R1** si: H2 falla, o el p99 con rollback más k pasa de 16.7 ms en PCs de gama media.
- **Descartar el predictor (C5)** si H8 baja los rollbacks menos de 20%.
- **Parar y replantear** si el determinismo entre Mac y Windows se rompe en cualquier prueba.

## 8. Riesgos

- El modo liviano puede alterar un estado que el juego lee de AICA o PVR (sincronización con el sonido,
  fin de render) y cambiar la lógica en un caso raro. Mitigación: hashes por cuadro y repeticiones largas.
- Con k alto, el oponente "salta" al corregir el rollback. Mitigación: tope de k según D y ping.
- Los PC lentos podrían tirar más cuadros que hoy. Mitigación: apagado automático y k adaptativo.
- La cuenta de latencia exige medir con cámara o fotodiodo; las líneas `latencia:` del programa miden
  solo del control al envío a pantalla, no el monitor.
- Todo se verifica contra una sola sesión de una Mac; Windows y los otros PC pueden dar números distintos.

## 9. Registro de decisiones

| Fase | Fecha | Resultado resumido | Decisión | Quién |
|---|---|---|---|---|
| A | | | | |
| B | | | | |
| C | | | | |
| D | | | | |

## 10. Avance hasta ahora

| Qué | Resultado | Dónde |
|---|---|---|
| H1: costo por componente (M2 Pro, modo attract) | el AICA es ~44% del trabajo de un cuadro; el juego traducido ~17% | `tests/RESULTS-latencia-virtual.md` |
| H2: cuadros adelantados con sonido liviano | 0 diferencias en CPU, RAM y VRAM en ~6280 ráfagas, niveles 1 y 2, k = 1 a 4 | idem |
| Ahorro de tiempo del modo liviano | ~20–25% por ráfaga (indicativo, ruidoso; el ARM7 sigue corriendo) | idem |
| Costo fijo de guardar y cargar estado | ~1.2 ms por ráfaga, copia toda la RAM y VRAM; no depende de k | idem |
| Hallazgo sin explicar | 8 bytes de RAM difieren entre dos ejecuciones idénticas con ventana (`0x8c38c510`, `0x8c38db78`) | idem |

**Qué cambió respecto al plan original**

- H2 sale a favor, pero solo con entradas del jugador 1 contra la CPU: **no hay dos humanos**.
- El costo fijo de guardar y cargar estado (~1.2 ms) no estaba en el plan y pesa tanto como un cuadro
  especulativo. Se añade como línea de trabajo (C6, sección 11).
- El código de estudio vive en `kofxi_idle.cpp`, solo con variables de entorno: `KOFXI_RA_LITE` (1 sin
  DSP, 2 sin DSP ni mezcla), `KOFXI_RA_DUAL=1` (cada ráfaga dos veces y comparar), `KOFXI_RA_N` (k, máx 4),
  `KOFXI_RA_HASH` (huella por ráfaga). No cambia el juego normal. Los niveles livianos aún **no** están
  conectados al run-ahead normal ni a netplay.

## 11. Estudio con repeticiones de dos jugadores (propuesto, pendiente)

**Por qué:** el efecto del run-ahead y de la predicción solo se ve con entradas de ambos lados, y esos dos
jugadores pueden estar offline u online. Mi prueba de H2 usó solo el jugador 1 con un guion de botones.
Las repeticiones reales permiten medir sin juntar a dos personas cada vez.

**Qué ya existe:** el juego guarda cada pelea sola en `replays/` (`.kxr`), offline y en red, con el estado
inicial y los botones de ambos lados (README, "Replays"). `--verificar-replays` y `tests/replay_sim`
las reproducen.

**Qué hace falta**

1. **Recoger repeticiones.** Pablo y el dueño del repo juegan varias partidas y copian los `.kxr` a una
   carpeta compartida. Sirven solo las de tipo **VS** y **NET** (dos humanos); las de **CPU** no.
   Idealmente de varios pings y de ambas plataformas.
2. **Modo de estudio para reproducirlas con run-ahead.** Hoy el run-ahead se apaga al reproducir una
   repetición (`!kofxi_replay_playing()` en `runahead_step`). Para el estudio se saltaría esa condición
   con una variable de entorno, sin tocar el juego normal.
3. **Registrar la red de cada sesión** (ping, jitter, retraso D, rollbacks por minuto, ventana) junto a la
   repetición, por ejemplo en `startup.log`. Una repetición guarda las entradas ya confirmadas, no cuándo
   llegaron; sin esto no se puede evaluar rollback real.

**Qué se mediría con ellas**

| Hipótesis | Medida sobre las repeticiones |
|---|---|
| H2 (otra vez) | modo doble (`KOFXI_RA_DUAL=1`) sobre las entradas de dos humanos: ¿siguen en 0 las diferencias? |
| H8 (predictor) | porcentaje de cuadros donde "repetir el último input" falla, y cuántos rollbacks daría para cada D y cada ventana, comparado con un predictor mejor |
| H5 (rollback más k) | costo por cuadro con la ventana de rollback más k, usando las entradas reales |
| C6 | tiempo de guardar y cargar estado antes y después de seguir solo las páginas que cambian |

**Riesgos del estudio**

- Pocas repeticiones o de un solo estilo de juego sesgan las cifras; conviene un mínimo acordado (por
  ejemplo 20 peleas, de al menos dos pares de jugadores).
- Las repeticiones contienen los nombres de los jugadores; conviene acordarlo con ellos antes de
  compartirlas.
- Una repetición guarda lo confirmado: los casos de "el rival hizo algo distinto de lo predicho" salen
  de recalcular la predicción, no de lo que vivieron los jugadores.

**Nuevo prototipo C6 (costo fijo de estado):** el guardado copia ~6656 páginas por cuadro aunque casi
todas no cambian. Seguir solo las páginas modificadas podría bajar el ~1.2 ms fijo por ráfaga. Se mide
primero (cuántas páginas cambian de verdad por cuadro) antes de escribir nada.

## 12. Pendientes para el dueño del repo

| # | Pendiente | Decisión |
|---|---|---|
| 1 | Aprobar o ajustar los criterios numéricos de la sección 7 (13 ms, 20% de rollbacks) | |
| 2 | Coordinar con Pablo la recogida de repeticiones VS y NET (sección 11) | |
| 3 | Decidir si el estudio con repeticiones va antes de conectar el modo liviano al run-ahead normal | |
| 4 | Investigar los 8 bytes de RAM no deterministas entre ejecuciones con ventana | |
| 5 | Decidir si C6 (estado incremental) se hace aunque H8 no se cumpla | |

## 13. Primer paso propuesto

H1 y H2 ya tienen primera respuesta (sección 10). El siguiente paso es la sección 11: recoger
repeticiones VS y NET de dos humanos y repetir H2 y H8 sobre ellas.
