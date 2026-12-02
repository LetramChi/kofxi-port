# Plan de menús adicionales del host (KOF XI)

**Creado:** 08-nov-2026
**Estado:** M0 base y M1 implementados; M2/M3/M4 planificados.
**Relación con el plan maestro:** frente de producto/UX. No cambia R01–R05, no
retira puentes y no sustituye la aceptación de fidelidad. Cualquier opción que
altere gameplay es **opt-in y off por defecto**.

Referencias:

- [Plan maestro](plan-maestro-decomp-port.md).
- [Revisión de SFA3](../research/runtime/sfa3-recomp-feature-review-2026-11-08.md);
  SFA3 es GPLv3 y el runtime propio, así que se reimplementan ideas, no código.
- Menú actual: parche `recomp/patches/0052-system-menu.patch` y
  `0056-launcher-profiles.patch` (`SystemMenu`, `InputMenu`).

## 1. Objetivo y límites

Añadir pantallas que el juego original no tiene, sin tocar el guest por defecto:

- un menú de sistema con **páginas** navegables (SYSTEM, CHEATS, DISPLAY, INFO);
- opciones de vídeo y diagnóstico que hoy solo existen por variables de entorno;
- cheats de entrenamiento opt-in, con escrituras de host explícitas y trazables;
- una base para integrar más adelante pantallas dentro del propio juego.

**Fuera de alcance de este plan:** netplay, widescreen con extensión de arte,
contenido PS2/PSP y sustitución del scheduler. Esos frentes necesitan su propio
estudio y aceptación.

## 2. Fases

### M0 — Base de páginas y persistencia

- `SystemMenu` con páginas y una fila `PAGE < ... >` (izquierda/derecha cambia).
- Teclas: arriba/abajo mueve, izquierda/derecha ajusta, Enter/Start activa,
  Escape/B cierra. Sin cambios en el juego.
- Esquema de `settings.txt` extensible y compatible: las claves nuevas tienen
  valores por defecto y un archivo viejo sigue cargando.
- Página **INFO** de solo lectura: build/commit, SHA-256 del payload, frame
  actual, modo, ruta de saves y teclas.
- Acceso a **CONTROLS** desde el menú (reutiliza `InputMenu`; si la integración
  resulta frágil, se deja F1 como acceso directo y se documenta).

**Aceptación:** el menú abre/cierra sin tocar el guest; la navegación se prueba
con un test de host que dibuja a un búfer y escribe un PPM; `settings.txt`
round-trip; sin cambios de comportamiento con todo off.

### M1 — CHEATS / TRAINING (primer incremento)

- Página CHEATS con toggles independientes:
  - P1/P2 vida infinita (pin del punto activo a `0xFFFF` cada frame);
  - P1/P2 super a 224 (`team+0x88`);
  - P1/P2 tag a 224 (`team+0x8C`);
  - P2 con 1 de vida para probar el KO (`one-hit KO` del lado CPU).
- Aplicación una vez por frame, después de la lógica del guest, con PC 0 y
  traza opcional para distinguir la escritura del host.
- Persistencia en `settings.txt`; todo off por defecto.
- Equivalente por entorno `KOFXI_CHEATS=health1,super1,...` para pruebas
  headless, sin abrir ventana.

**Aceptación:** con cheats off, una corrida de control no cambia RAM/estado
respecto al mismo binario sin el parche; con cheats on, la salud/meter del
muestreo de versus se mantiene y la corrida no introduce accesos sin mapear.
No es aceptación de gameplay ni de R01–R05.

**Riesgos:** el pin denso de vida puede interferir con la bookkeeping de KO
(por eso `cap` existe); el KO de P2 puede dejar la ronda sin cerrar si se baja
la vida sin un golpe. Se prueba con un escenario que ya llega a daño/KO y se
documenta el límite.

### M2 — DISPLAY / CRT

- Escala interna 4–6× (el shader actual limita a 4 taps; hay que ampliar el
  resolve o usar otro camino).
- Fullscreen real: ventana / borderless / exclusivo, resolución y refresco
  (hoy `dream-recomp` no lo expone en el menú).
- CRT off / scanlines / PVM con nivel; color estándar / TV / vívido.
- Todo off por defecto y aplicable en vivo cuando el renderer lo permita.

**Dependencia:** build con Vulkan/SDL3 y prueba con Vulkan software (Lavapipe)
o una ventana; no se acepta solo por compilar. El shader de SFA3 sirve de
referencia conceptual; se reimplementa.

### M3 — INFO / diagnóstico

- Estado del runtime: frame, ciclos, destinos sin traducir, accesos sin mapear,
  texturas vivas, RSS.
- Acceso a diagnósticos existentes (`KOFXI_*`) sin editar el entorno a mano:
  state hash, texture trace, frame times, TA list, captura de screenshot.
- Los toggles que necesiten reinicio se marcan como «next launch».

**Aceptación:** la página no escribe RAM guest; los valores coinciden con el
reporte de la corrida.

### M4 — Integración en pantallas del juego (investigación)

- Localizar el menú/pausa de KOF XI y enganchar una página extra (estilo SFA3
  `DISPLAY`/`CHEATS` dentro del Option Mode).
- Requiere mapa de estado, fuente y rutinas de dibujo del juego; no se promete
  fecha. Se documenta primero como estudio, sin tocar el guest.

**Aceptación:** una pantalla adicional navegable dentro del juego, con el mismo
estado que la del host y sin divergencias de RAM cuando está cerrada.

## 3. Orden y dependencias

1. M0 (base y persistencia).
2. M1 (cheats; no necesita ventana para probarse).
3. M3 (info; barato y útil para diagnosticar M1/M2).
4. M2 (display/CRT; necesita renderer y prueba visual).
5. M4 (integrado; estudio aparte).

M0 y M1 pueden ir en el mismo lote. M2 no debe retrasar R01–R05.

## 4. Contrato de aceptación

- Identidad: commit, parche, compilador, `settings.txt` y hash del binario.
- Control negativo: misma corrida con cheats off; RAM/estado debe coincidir con
  el binario sin el parche.
- Cheats: traza de escritura con frame, dirección, antes/después y PC 0;
  muestra de salud/meter estable; sin accesos sin mapear.
- Menú: PPM del búfer del menú, navegación por teclas y round-trip de settings.
- Límites explícitos: una corrida no demuestra todas las escenas ni modos; los
  cheats no son aceptación de gameplay.

## 5. Archivos previstos

| Archivo | Cambio |
|---|---|
| `recomp/devices/kofxi_cheats.h` | API de cheats (set/parse/activo) |
| `recomp/devices/register_devices.cpp` | timer por frame y aplicación |
| `recomp/patches/0056-launcher-profiles.patch` | settings y arranque (histórico) |
| `recomp/patches/0067-menus-extra.patch` | páginas y CHEATS (INFO queda para M3) |
| `recomp/README.md` | teclas y claves de `settings.txt` |
| `docs/research/runtime/` | informe del lote con receta y límites |

## 6. Estado

- **M0: base implementada en el lote del 08-nov** (páginas SYSTEM/CHEATS y
  esquema de settings compatible). La página INFO sigue en M3 y falta la prueba
  de navegación en ventana.
- **M1: implementado en el lote del 08-nov** (cheats de vida/super/tag y P2 a 1
  de vida, aplicación por vblank, `KOFXI_CHEATS` para headless y traza opt-in).
  Evidencia, A/B y límites en el
  [informe de menús extra](../research/runtime/menus-extra-cheats-2026-11-08.md).
- M2/M3/M4: planificados.
- Extra del 10-nov: `ALL BOSSES` (SYSTEM), `ONE HIT KILL` OFF/P1/P2/BOTH,
  `JUDGEMENT P1 WIN`, `ROUND TIME` y `TIME STOP`, `LDM ANY CHAR`, `CPU STOP`, vida por lado de tres estados (CHEATS) `STAGE` y `RESET GAME` (SYSTEM) y `SAME CHARS` (SYSTEM), páginas `DEBUG 1/2`, exclusiones entre opciones y recarga en
  caliente (`KOFXI_CHEATS_FILE`), parche `0071`. Compilan en Docker; sin prueba en juego. Ver
  [informe](../research/runtime/unlock-bosses-2026-11-10.md).
- 11-nov: `JUDGEMENT` gana `P2 WIN` (-90; token `p2win`), `MASTER VOLUME` (SYSTEM, volumen general del host) y `RESET GAME` / SB_SFRES
  pasan a **reiniciar el juego dentro de la misma ventana** (sesión nueva de sistema; `Live` se reapunta a la VRAM nueva).
  Verificado: tests, lógica del menú y una sesión headless con `KOFXI_RESTART_AT`; la ruta con ventana y el audio real quedan
  sin probar (el entorno no tiene GPU ni SDL).
