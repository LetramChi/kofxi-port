# Revisión del recomp de Street Fighter Alpha 3 (Dreamcast) — qué aplicar a KOF XI

**Fecha:** 08-nov-2026
**Referencia revisada:** [`irnutsmurt/Street-Alpha-3-Dreamcast-Recomp`](https://github.com/irnutsmurt/Street-Alpha-3-Dreamcast-Recomp),
commit `56bef2258079ec9389b98d801bc66e1e6424cb77` (`v0.2.13`, 29-oct-2026),
licencia **GPL-3.0-or-later**.

**Alcance:** revisión de características del runtime/recompilador ajeno para
decidir qué merece la pena reimplementar en KOF XI sobre dream-recomp. No se
copió código ni se modificó el repositorio. Es una comparación de arquitectura,
no una aceptación de nada.

## 0. Qué es y qué no es

SFA3 no usa `dream-recomp`: es un port independiente con su propio recompilador
SH-4 (`tools/recomp`, ~1 900 líneas Python) y su propio runtime C/Vulkan
(`runtime/`, ~15 600 líneas). Corre sobre Dreamcast, no Atomiswave. Por eso
**ninguna pieza encaja como drop-in**: lo reutilizable son ideas, interfaces y
recetas; el código tendría que reescribirse sobre la API de dream-recomp.

Además, la licencia es un límite real: SFA3 es **GPLv3-or-later** y
dream-recomp es **GPLv2**. Copiar código de SFA3 dentro de nuestro árbol sería
una incompatibilidad de licencias salvo que se cambie la licencia del proyecto.
Este informe asume **reimplementación limpia**, no copia.

## 1. Inventario de características

| Característica | Cómo está hecha en SFA3 | Aplicabilidad a KOF XI | Coste |
|---|---|---|---|
| **Netplay por delay + lockstep** | Lobby LAN, captura de input a `F - delay`, reenvío de los últimos frames, bloqueo de frame hasta tener ambos inputs, hash de RAM cada 60 frames y reset determinista en sitio | **Alta como diseño**, baja como urgencia: depende de R04/determinismo, que sigue abierto | Muy alto |
| **Hash de estado por vblank** (`SFA3_HASH_LOG`) | FNV sobre RAM 16 MiB, VRAM 8 MiB, audio 2 MiB y `Ctx` completo, una línea por frame | **Alta e inmediata** para R04/F1: primera divergencia frame a frame; no exige netplay | Bajo |
| **Modo determinista** (`SFA3_DETERMINISTIC`) | Los IRQ no dependen del timer del host; el reloj avanza por instrucciones | **Alta como referencia** para R04 (calendario de polls); en dream-recomp el reloj ya es virtual, pero el disparo de IRQ sí depende del host | Medio |
| **Reset de máquina en sitio** | `longjmp` + reset de IRQ/MMIO/PVR/TA/AICA/tasks, sin reiniciar el proceso | Útil para replays/netplay y para volver a un estado de laboratorio | Medio-alto |
| **Traza de lecturas con PC** (`SFA3_READ_TRACE`) | Instrumenta cada instrucción emitida con `g_pc` y registra `(PC, dirección)` de lecturas de datos | **Alta para R01/F6**: el plan declara que falta atribución PC de datos; esto la da sin emulador | Medio |
| **Log de sprites** (`SFA3_SPRITE_LOG`) | Engancha el dibujante de partes y registra objeto/banco/parte/posición/frame | Media para F5/regresión visual; ayuda a atribuir píxeles a objetos | Bajo-medio |
| **Remapeo de controles** | `controls.c`: dos jugadores, teclado + mando, nombres por tipo de mando, `DEVICE AUTO/XBOX/PS/SWITCH/KEYBOARD`, macros 3P/3K, hotplug | **Alta** para F5/F7; nuestro `InputMenu` ya remapea, pero faltan device naming, hotplug/focus-loss y macros | Bajo-medio |
| **Menú de pausa/opciones dentro del juego** | Sustituye las pantallas del juego (`hle_pause_*`, `hle_option_*`, `hle_display_*`) y dibuja con la fuente del juego | Media; nuestra tarjeta F2/P ya cubre lo esencial, pero no está integrada en la pausa del guest | Medio |
| **Cheats de entrenamiento** | Vida/super/guardia infinita, half health, one-hit KO, desbloqueos; solo contra CPU, nunca netplay | Media para F4/training y pruebas; bajo riesgo si es opt-in | Bajo |
| **Resolución interna 4:3/16:9 hasta 6× + CRT/PVM + color TV** | `options.c` + `vk_renderer.c` + `shaders/blit.frag` (scanlines/PVM), `render_height` configurable | **Media**: nuestro menú ya tiene escala 1–3 y SHARP/SMOOTH; falta 4–6×, fullscreen real, CRT y color | Bajo-medio |
| **Widescreen 16:9 con extensión de escenario** | `widescreen.c` + `wide_filler.c`: cámara, layout por capas, culling, relleno procedural desde el arte del stage | **Baja ahora**: es el trabajo más game-specific y caro; el plan lo pospone a después de fidelidad/rendimiento. dream-recomp ya tiene un estudio Hor+ para Crazy Taxi | Muy alto |
| **HLE de BIOS/GD-ROM/flash** | `hle.c`: sysinfo, ROM font, flash, GD-ROM, cola de comandos | **No aplica directamente**: es BIOS Dreamcast; KOF XI usa BIOS Atomiswave y ya tenemos decomp/flash propios. dream-recomp ya tiene HLE Dreamcast | — |
| **Task switch con fibers** | `task.c` + `fiber.c`: cada tarea guest en una fiber del host | **Riesgoso**: KOF XI compila su scheduler; sustituirlo cambia el modelo de pila/IRQ. No recomendado sin un fallo reproducible | Alto |
| **Dispatch de overlays por firma de bytes** | `overlay.c`: elige la función recompilada cuya firma coincide con los bytes cargados en RAM | **Media como idea** para F6: si KOF XI ejecuta copias reubicadas de código, un matcher de bytes podría resolverlas; hoy no hay evidencia de que haga falta | Medio |
| **Contenido cruzado PSP** | Recompila MIPS de PSP, convierte assets y extiende RAM/tablas | **Fuera de alcance** del primer port AW; el plan exige un alcance separado para contenido PS2/PSP | Muy alto |
| **Setup app/updater/Steam/Zig** | `sfa3port.py`, instalador PyInstaller, Zig + SDL3 empaquetados, actualización incremental | **Alta para F9**, no ahora; es la referencia más completa para un paquete autónomo | Alto |

## 2. Lo que sí tomaría ahora

### 2.1 Hash de estado por frame para R04/F1

Es la idea con mejor relación valor/coste. Un log opt-in de una línea por
vblank con hashes de RAM principal, VRAM, RAM de audio y `Ctx` permite:

- comparar dos corridas del mismo binario y encontrar el primer frame distinto;
- comparar contra una referencia (Flycast/Dojo) si ambos exportan el mismo
  formato;
- detectar desincronización sin necesidad de implementar netplay.

No sustituye EQ-01 ni la comparación independiente: solo localiza la primera
divergencia. Encaja en F1/R04 y no toca gameplay.

### 2.2 Traza de lecturas con atribución de PC para R01

SFA3 demuestra que se puede instrumentar el C emitido (sus comentarios
`/* 8C...... */`) para poner `g_pc` antes de cada instrucción y registrar
lecturas de datos. Nuestro C emitido ya lleva el comentario de dirección por
instrucción (`// 0x8c0104b0: ...`), así que la misma técnica es viable con un
script de instrumentación y el observer `on_ram_read` que ya existe en
dream-recomp.

Esto cubre un límite declarado del plan: «atribución PC de datos del intérprete
sigue no disponible». Es opt-in, ralentiza, y no es aceptación por sí solo, pero
sirve para auditar las lecturas de la tabla de recursos de A029 y las fronteras
post-llamada.

### 2.3 Input: hotplug, foco y macros

Nuestro `InputMenu` ya tiene rebinding, deadzone y trigger ramp. Faltan cosas
concretas que SFA3 sí resuelve:

- liberar botones al desconectar un mando o perder el foco (F5 lo pide);
- nombrar el dispositivo (Xbox/PS/Switch/teclado) y elegirlo explícitamente;
- macros de varios botones (3P/3K) y su representación en el fichero;
- captura de mando durante el rebinding sin que el juego vea la pulsación.

Es un cambio acotado en `recomp/devices/aw_pad.cpp` + `patches/0024` y no toca
la simulación.

### 2.4 Menú de sistema: fullscreen real, CRT y más escala

Nuestro menú tiene `MODE/SCALE/FILTER/PRESENT/FPS/EXIT`. SFA3 añade:

- ventana / borderless / fullscreen exclusivo y modo de refresco;
- resolución interna independiente (hasta 6×; nuestro shader limita los taps a
  4, así que 5–6× exigiría subir `kMaxTaps` o cambiar el resolve);
- CRT off / scanlines / PVM con nivel, y niveles de color TV/vídeo;
- `skip intro`.

Son mejoras de producto, no de fidelidad. Deben quedar **off por defecto** y no
retrasar R01–R05. La parte de CRT se puede reimplementar en `present.frag` a
partir de la idea (beam/scanline/grille/glow), no copiando el shader GPLv3.

## 3. Lo que dejaría para después

### 3.1 Netplay

El diseño de SFA3 es un buen plano: delay lockstep, repetición de inputs,
hash de RAM periódico y reset determinista. Pero KOF XI no tiene menú online de
Atomiswave y nuestro R04 sigue abierto. Implementarlo antes de tener
determinismo y estado inicial equivalente repetiría el error que el plan ya
documenta con Fightcade/Dojo. Si se aborda, debería ser un frente propio (R06 o
F7) con aceptación de determinismo, no un extra del port.

### 3.2 Widescreen 16:9

El trabajo de SFA3 es impresionante, pero es el peor candidato para portar:
depende de la cámara, las capas de fondo, el culling y el arte de cada stage.
dream-recomp ya tiene un estudio de Hor+ para Crazy Taxi y concluye que hay que
tocar el guest, no solo el renderer. Para KOF XI habría que repetir ese estudio
con sus propias estructuras. El plan lo deja después de fidelidad y rendimiento;
mantengo ese orden.

### 3.3 Menús dentro del juego y cheats

Integrar DISPLAY/BUTTON CONFIG/CHEATS en las pantallas del propio juego mejora
la experiencia, pero es game-specific y compite con R01. Los cheats de
entrenamiento (vida/super/guardia, one-hit KO) son baratos y útiles para F4,
pero deben ser opt-in y nunca formar parte de una aceptación.

### 3.4 Setup app y actualizaciones

La arquitectura de SFA3 (instalador, copia local del disco, actualización
incremental, Zig + SDL3 empaquetados, accesos directos/Steam) es la referencia
más cercana para F9. No es trabajo de este lote.

## 4. Lo que no aplica

- **HLE de BIOS Dreamcast:** KOF XI es Atomiswave; su BIOS, flash y cartucho
  tienen otro contrato. Nuestro `decomp/bios` y `AwFlashDevice` siguen siendo
  la vía.
- **Task switch por fibers:** cambiaría el scheduler compilado y el modelo de
  pilas/IRQ; sin un fallo reproducible no compensa el riesgo de fidelidad.
- **Overlays por firma:** útil solo si aparece ejecución de copias reubicadas;
  hoy el runtime reporta 0 destinos sin traducir. Se puede estudiar en F6, no
  portar ahora.
- **Contenido PSP/PS2:** fuera del alcance del primer port AW; el plan exige un
  alcance separado.
- **Save states:** SFA3 no los tiene; su netplay reinicia la máquina, no guarda
  estados. No hay nada que tomar aquí.

## 5. Orden recomendado

1. **R04/F1:** log de hash de estado por vblank (opt-in) y comparador de primera
   divergencia.
2. **R01:** instrumentación de PC por instrucción + traza de lecturas para
   auditar la tabla de recursos de A029.
3. **F5/F7:** hotplug/foco, device naming y macros en input.
4. **F7/producto:** fullscreen real, CRT y escala 4–6×, off por defecto.
5. **F9:** diseño de paquete autónomo/actualización, inspirándose en SFA3.
6. **Futuro:** netplay y widescreen como frentes separados, con sus propios
   estudios y aceptación.

Nada de esto cambia R01–R05 ni el inventario. Es una lista de ideas
reutilizables, no una repriorización del plan maestro.
