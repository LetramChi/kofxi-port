# R05 (Windows): no medible en este equipo (6-nov-2026)

## Qué se intentó

Volver a medir el frente **R05 (fullspeed Windows)** con el binario y los
escenarios actuales.

## Entorno disponible

```
Darwin paulo-mbp 25.5.0 arm64 (macOS 26.5, Apple M2 Pro)
wine / wine64: no instalados
Parallels / VMware / VirtualBox / UTM: no instalados
```

No hay host Windows, ni Wine, ni máquina virtual en este equipo. El árbol es
portable (CMake, Vulkan), pero **no se puede ejecutar el binario Windows ni
tomar medidas de frame/audio/RSS allí**.

## Lo que ya existe (no re-medido aquí)

El plan conserva la última medida Windows de un bloque anterior:
**0,70–0,75× con ventana** y **1,07× headless**, con intervalos fuera de plazo.
Esas cifras no se han reproducido en esta sesión y no deben tratarse como
validación actual.

## Qué haría falta para cerrar R05

1. Host Windows con MSVC (o mingw) y runtime Vulkan.
2. El mismo ROM original, flash, `settings.txt` y escenario
   `recomp/scenarios/f4-teams-quick-shift-shen-window.toml`.
3. Medir con vsync y audio: p50/p99 y plazos por frame, muestras descartadas,
   RSS máximo y tiempo host frente a guest.
4. Comparar contra la baseline macOS del 5-nov y explicar cualquier diferencia
   de backend antes de declarar fullspeed.

## Conclusión

R05 queda **abierto y no medible en este entorno**. No bloquea el resto del
plan; la evidencia macOS, los tests y los artefactos de esta sesión siguen siendo
válidos para sus propios dominios.
