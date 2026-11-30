# B: limpieza de escena guest y primeros equipos correctos en la directa

Continuación de [fragmentación RAM](b-ram-arena-2026-11-06.md).
**Mejora runtime dirigida, no cierre de B/D ni ruta de producto.** Con limpieza
completa antes de la selección y entrada en frame 2000, se crean seis actores
con los IDs pedidos, desaparece la silueta monocroma y cambian los retratos.
No se usa el reset global de texturas ni el reset aislado de arena.

## Qué mantenía separados los bloques

En el dump del lote anterior, las reservas candidatas siguen referenciadas:

| Reserva | Campo que la conserva | Interpretación |
|---|---|---|
| `8CD0AC60`, 480 bytes | `8C130CD4` | record de recurso 115 |
| `8C90AEC0`, 864 bytes | `8C130D1C` | record de recurso 121 |
| `8CC37420`, 864 bytes | `8C130D10` | record de recurso 120 |
| `8CF6F0E0`, 46496 bytes | `8C13076C` | buffer principal del sistema de escena |
| `8CF80C40`, 592 bytes | `8C131A50` | otro buffer del mismo ciclo |

`owner-references.json` conserva las referencias alineadas de RAM, no una
prueba exhaustiva de punteros en registros o estructuras no alineadas.
`0D9048` libera cada record `130770+id*12`, sus texturas (`012928`) y buffers
(`0D77A4`, que llama a `0236FC`). `0D9134` recorre los recursos y libera también
los buffers principales antes de destruir la arena y soltar su respaldo.
No se libera a mano ninguna de las cinco reservas ni se presupone que sean
las únicas referencias vivas.

## Entrada de cancelación correcta, en lugar de invocar el destructor aislado

La rutina natural **`0D6666`**:

1. Invalida el estado de render anterior.
2. Retira tareas mediante `079850` y limpia registros de objetos.
3. Ejecuta `0A0906` para retirar objetos de esa escena.
4. Llama a **`0D8B84`**, que registra `0D9134` por `079918`, prioridad 250.

Así el destructor se ejecuta por el scheduler guest, puede esperar cargas y
continuar varios frames, y se retira con su contexto real. No se llama a su
cuerpo `0D9134` desde el host ni se fuerza el free del bloque de respaldo.

Experimento nuevo **`KOFXI_DIRECT_SCENE_CLEANUP=1`**, apagado por defecto:
solicita esa cancelación en frame 800, antes del constructor de selección en
1000. La traza `early-cleanup/` verifica en frame **803**:

```text
0235D6(arena=3698A4) → 021A08(respaldo=8CABC360)
→ 0D9312 limpia 131A30 → 0E9028 desactiva 131E60
```

La selección sólo se permite si ambos punteros están a cero y el estado de
limpieza es **5**, publicado por `0D9370`. El primer guard experimental esperaba
erróneamente 0 y rechazó una limpieza ya terminada; se corrigió contrastando
el código guest y el dump natural. Test sintético: estado 0–4 o cualquier
puntero pendiente rechazan el handoff. El byte de estado se reutiliza después;
no se exige que siga en 5 durante toda la selección.

Además, `079B32` **escribe el callback en context+8**: no crea una tarea nueva.
Se corrige ese comentario en el experimento. El scheduler de escena ejecuta
posteriormente la transición de combate instalada allí.

## Por qué esperar hasta 6000 no era una prueba válida de esa frontera

Después de limpiar, la selección sí puede progresar y expirar. En las corridas
`cleanup-window[-v2]/` y `cleanup-no-reset-window[-v2]/`, el guard de frame
6000 rechaza la entrada. `cleanup-gate-6000/` registra en ese instante un
**respaldo nuevo `8C671940` y override `3698A4`**, estado 0: el juego ya ha
vuelto a cargar la presentación. No es el respaldo inicial que quedó sin
liberar; aquél sí se soltó en 803. Esas corridas no crean combate y sus 145
headers pertenecen a otra pantalla, no constituyen PASS de B.

Se prueba entrada **2000**, manteniendo selección real en 1000, antes de esa
vuelta a la presentación. Sigue siendo un horario de diagnóstico: aún hay
que sustituir los frames fijos por readiness/estado guest verificado.

## A/B final: resultado y captura

`control-final/` y `cleanup-final/`: mismo binario, RTC=1, flash inicial,
equipos `{0,1,2}/{7,6,9}`, entrada 2000, 4004 frames, dump/captura en 4000.
Ambos preparan los campos confirmados de equipos. **Ninguno** activa
`KOFXI_DIRECT_TEXTURE_RESET` ni `KOFXI_DIRECT_FILE_ARENA_RESET`.
La única diferencia de entorno es `KOFXI_DIRECT_SCENE_CLEANUP=1`.

| Medida | Sin limpieza | Con limpieza |
|---|---:|---:|
| Actores válidos de la tabla | 0 | **6** |
| IDs actor+EA | no válidos | **0,1,2,7,6,9** |
| Headers SQ texturados, 4000–4002 | 0 | **338** |
| Headers sentinel | 0 (sin muestras) | **0** |
| Accesos sin mapear | presentes | **0** |
| Arena override / respaldo | activos | **0 / 0** |

La imagen `cleanup-final/screenshot-000.png` muestra escenario y HUD, P1 con
detalle/colores y retratos distintos para los miembros de los equipos.
Ya no es una silueta roja ni seis Ash. Es inspección visual dirigida y
contraste de IDs en RAM, **no comparación píxel a píxel con hardware o emulador
independiente**. Reloj 99 en los primeros frames de combate → 88 en la última
muestra 3960; P1 recibe daño del CPU sin intervención de salud.

`verified-summary.json` guarda hashes del binario final y PPM, métricas y la
prueba de inputs. Las corridas previas al helper de guard tienen su hash en
cada receta; las dos carpetas finales usan el binario final común.

## P1, sin fijar salud

`neutral-entry-2000/` y `p1-entry-2000-v2/`: captura/replay Arcade, mismos
ajustes de limpieza/equipos, sin variables de intervención de salud.

- Derecha 2900–2949: `x=608→882`, acción 1.
- Pulsos B (8/30 frames) en 3000–3399: acción 95; daño de P2 **112→100**
  en frame **3103**. Neutral P2=112 al mismo corte.
- Izquierda 3450–3509: `x=830→479`, acción 2.
- Los seis IDs permanecen en `actors[]`; el helper `fighters[1]` de versus
  sigue sin seleccionar al CPU por su máscara de descriptor. Se contrasta
  identidad con la tabla de actores, no con ese puntero cero.

La primera corrida `p1-entry-2000/` pulsó derecha demasiado pronto (2700–2759)
y no se movió antes del desbloqueo de inputs; los ataques quedaron fuera de
alcance y no dañaron a P2. Se conserva como límite, no se cuenta como prueba
de daño. No se generaliza la prueba dirigida a todos los comandos o personajes.

## Verificación y continuación

Artefactos: `artifacts/modes-perf/20261106-b-scene-cleanup/`. Recetas con rutas
absolutas/cwd aislado. Para reproducir el candidato, los flags son:

```text
KOFXI_DIRECT_ENTRY=2000 KOFXI_DIRECT_SELECT=1 KOFXI_DIRECT_NO_STEPS=1
KOFXI_MODE_SEED=1 KOFXI_DIRECT_PREPARE_TEAMS=1 KOFXI_DIRECT_SCENE_CLEANUP=1
```

Usar `cleanup-final/recipe.json` con directorio/saves nuevos y sin los dos
flags de reset anteriores. Conservar RTC/flash; comprobar actores, headers y
accesos sin mapear, no sólo el exit code.

- **51 tests Python, 8/8 CTest PASS**; target launch profile **6 casos/87
  assertions**, incluido guard de limpieza.
- Builds `kofxi_boot` Vulkan y headless macOS PASS; warnings registrados.
- No cambia submódulo, C decompilado ni manifiesto/estados por función.
- Sin commits ni activación automática en la ruta de producto.

Queda: readiness sin frames mágicos, confirmación/orden de selección por una
frontera completa (el helper sigue escribiendo campos), referencia independiente
del resultado y aceptación integrada de B. No se inicia D sobre la base de una
única captura correcta. Los fallos anteriores se conservan como históricos.
