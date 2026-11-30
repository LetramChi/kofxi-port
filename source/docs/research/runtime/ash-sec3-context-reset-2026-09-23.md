# Sec3: control desde reset sin savestate — 2026-09-23

## Captura

Se ejecutó una sola instancia de Flycast desde reset, sin `AutoLoadState`,
con navegación, normales, crouch, especiales y salto:

```sh
python3 scripts/probe_sec3_context_entries.py \
  --slot 2 --no-autoload --transition-input --combat-inputs \
  --watch-context-gate-route --watch-context-gates \
  --settle 12 --window 1.0 --gdb-port 3314 --quiet \
  --json-output /tmp/sec3_context_reset_combat_fixed.json
```

La captura produjo 57 paradas, todas en `0x8C0102AA`, asociadas al watchpoint
de memoria durante el boot. No hubo entradas en:

* `0x8C0B6388` o `0x8C0B6440` (callers indirectos de Sec3);
* `0x8C0BCA26` (getter directo de Sec3);
* `0x8C06E6D4`, `0x8C06E6D8`, `0x8C06E708` o `0x8C06E71A` (ruta de gates).

El objeto P1 todavía no existía al principio; la sonda ahora registra ese
campo como `unreadable:...` y continúa, en vez de abortar al intentar leer una
respuesta GDB no hexadecimal. El control no demuestra que Sec3 esté inactiva:
el boot no alcanzó una pelea ni una transición de personaje.

## Conclusión

El estado desde reset no es suficiente para cubrir las categorías pendientes.
La siguiente prueba debe cargar una escena de pelea real mediante navegación
completa o usar una captura de inicialización de objetos; prolongar el attract
o repetir inputs de boot no aporta nuevos callers.

