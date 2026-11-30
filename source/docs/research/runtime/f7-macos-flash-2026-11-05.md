# F7 — Flash de consola en macOS arm64 (5 noviembre 2026)

> **Origen del ROM (corregido el mismo día):** esta corrida usó el payload
> construido desde el zip modificado de la comunidad. El decomp, el manifiesto
> y el runtime canónico corresponden al ROM original (`6374d8cf…`); véase
> [incidente del ROM modificado](rom-mod-incident-2026-11-05.md).

Comprobación corta del servicio de flash dentro de la cobertura de F7. No cambia
R01–R05 ni cierra F7.

## Qué se probó

Arranque headless de 1 500 frames con `--flash` apuntando a una copia de
`recomp/defaults/kofxi_unlocked_console_flash.bin` (128 KB), dos veces
consecutivas y con el mismo `--rtc-seed 1`.

| Comprobación | Resultado |
|---|---|
| Imagen de 128 KB aceptada | **Sí**: arranca y termina con 0 sin traducir, 0 sin mapear |
| Archivo inexistente | **Rechazado**: `expected 131072 bytes, got 0`, exit 2 |
| Archivo que no es de 128 KB | **Rechazado**, nunca se sobrescribe |
| ¿Escribe el juego en la flash? | **No en este tramo**: `programs=0 sector_erases=0 chip_erases=0 flushes=0` |
| Hash de la imagen tras dos corridas | Idéntico (`7dff873d…`), coherente con 0 escrituras |
| Flash BIOS (`0xA0000000`) | Cargada de `recomp/saves/aw_bios_flash.bin` |

## Lectura

- El *plumbing* de flash funciona y falla cerrado: una ruta vacía o del tamaño
  equivocado detiene la corrida en vez de crear un archivo nuevo encima.
- **La persistencia no queda acreditada.** En 1 500 frames de attract el guest
  no programa ni borra nada, así que no hay escritura que sobreviva a la
  segunda corrida. Para cerrar el punto hace falta una ruta que escriba ajustes
  (menú de opciones o guardado) y comparar la imagen antes/después, más una
  segunda corrida que lea lo escrito.
- El texto de `--help` mezcla la tarjeta de memoria y la flash: «a 128 KB console
  flash image; without it one is synthesised / Created, blank and formatted, if
  the path does not exist». En la práctica, sin `--flash` se sintetiza una; con
  `--flash`, la ruta tiene que existir y medir 128 KB. Es una discrepancia de
  documentación del runtime (submódulo), no del juego. No se editó.

## Artefactos

`artifacts/macos-perf/flash-run{1,2}.{txt,log}` y `flash-a.bin` (copia de la
flash de 128 KB, sin cambios). Ignorados por Git.

## Límites

- No prueba escritura, borrado ni desgaste; solo carga y validación de tamaño.
- 1 500 frames de attract; no cubre opciones ni guardado.
- No compara el contenido con el original ni con Flycast.
