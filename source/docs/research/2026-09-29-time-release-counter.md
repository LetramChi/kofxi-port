# KOF XI: menú Time Release y contador de SXA_TOTAL_TIME

Fecha: 2026-09-29. Evidencia: análisis local del ejecutable y la traza de
escrituras a flash compartida durante la sesión.

## Cómo llegar al menú oculto

La indicación anterior de bajar después de **EXIT** era incorrecta: el usuario
confirma que la navegación no deja mover el cursor más allá de esa opción. La
página y su handler existen en el ROM (`0x8C04BD60` y `0x8C04BE60`), pero todavía
no tenemos una ruta de entrada funcional desde el menú normal. El handler
referencia `RELEASE TYPE` en `0x8C189260`; queda confirmar su alias/mapeo antes
de describirlo como parte del guardado.

La documentación previa local identifica la tabla descriptora del menú en el
offset de ROM `0x04BF88` y las opciones de tipo 0–5. Para el recorrido y la
estructura consultar `docs/architecture/executable/disassembly.md` §5–6 y
`docs/guides/exe-editor.md` §1.

## Inspección después de 1 min 10 s en el test menu

El volcado actual `recomp/saves/kofxi_console_flash.bin` fue actualizado el
2026-09-29 23:56:39 local. `SXA_TOTAL_TIME` aparece en `0xF0` y `0x110`, como
dos registros/candidatos consecutivos. El candidato más reciente contiene,
antes de la clave:

```text
47 16 00 00 | 00 00 00 00 | 89 00 00 00 | 36 AC 2D 08
```

Como u32 little-endian son `0x1647`, `0`, `0x89` y `0x082DAC36`. `0x89` (137
decimal) es candidato a contador de tiempo; `0x1647` parece índice/secuencia de
registro. El registro siguiente tiene `0x1648`, lo cual apoya que la palabra
cercana sea una secuencia de guardado, pero falta decodificar el layout y el
CRC para identificar los campos con certeza.

Los guardados de referencia contienen `0x270` en ese candidato para
`save_locked.nvmem` y `0` en `default.spanish`; son estados distintos, no un
antes/después controlado. Por eso no podemos atribuir el `0x89` únicamente a
los 70 segundos recientes ni afirmar todavía sus unidades.

## Corrida controlada de 5 minutos guest

El 2026-09-30 se copió el guardado a `/tmp/kofxi-time-before.bin` y se ejecutó
el launcher headless con `--flash` apuntando a esa copia, `--dump-flash` a
otro archivo temporal, `--press test@120` y `--max-seconds 300`. El proceso
terminó por el límite de tiempo tras exactamente 300 s guest (17.983 frames),
en 72,81 s de host. El guardado real conservó su SHA-256 y no se tocó.

Antes: prefijo de registro `0x1647 | 0 | 0x89 | CRC`. Después: `0x5C64 | 0 |
0x89 | CRC`. El tercer u32 se mantuvo exactamente en `0x89`; el primer u32
aumentó `0x461D` (= 17.949), casi lo mismo que los 17.983 frames guest. Esto
indica con bastante fuerza que la palabra en `0xE0` es secuencia/contador de
actualizaciones del registro, **no el acumulador de horas**, y que la palabra
en `0xE8` no cuenta simplemente tiempo encendido mientras el juego corre en
este estado de test/idle. La diferencia de 34 respecto de frames puede deberse
a inicialización y frames antes/después de que empiece el guardado.

La pulsación `test@120` se envió, pero el run headless no capturó imagen ni
validó visualmente que el menú de test quedara abierto. Para aislar el contador
de tiempo de juego, la siguiente medición útil es una corrida de igual duración
con gameplay activo y compararla con esta corrida de test/idle.

## Prueba de inyección: 1.440 horas expresadas en frames

Se preparó otra copia temporal y se escribió `1440 × 3600 × 60 = 311.040.000`
(`0x128A1800`) en little-endian en las dos copias candidatas del campo (`0xE8`
y `0x108`). Se dejaron intactos los CRC originales porque el algoritmo del
registro todavía no está identificado. Tras arrancar el juego durante 5 s
guest, el volcado mostró ambos campos en cero y secuencias nuevas `0x109` y
`0x10A`. El juego descartó/reinicializó los registros alterados al detectar
que no eran válidos. Es un resultado negativo controlado: no demuestra que el
campo sea el contador de Time Release ni que 60 fps sea la unidad que el juego
espera. Tanto el flash persistente como la copia de referencia quedaron
intactos.

Para que el juego acepte un cambio hecho fuera de él, se necesita regenerar el
checksum o importar un registro completo que ya tenga un checksum válido. La
prueba de abajo confirma la segunda vía.

## Importar registros desde `kofxi.zip.nvmem.unlocked.spanish`

La muestra desbloqueada (`rom_samples/saves/kofxi.zip.nvmem.unlocked.spanish`)
contiene el contador candidato `0x15E07EB5` / `0x15E07EB4` y diez flags de
personaje con valor `4` (por ejemplo `0x2C0`, `0x2D0`, `0x2D4`, `0x2DC`,
`0x2E0`, `0x318`, `0x328`, `0x32C`, `0x334`, `0x338`). El contador equivale a
367.034.037, aproximadamente 1.699,23 horas si fueran frames a 60 Hz; supera
las 1.440 horas calculadas, aunque esto por sí solo no prueba la unidad.

Pruebas aisladas sobre copias:

- Cargar el archivo `.nvmem` entero con `--flash` no funciona como importación:
  su cabecera no es la cabecera de la flash de consola del recompilado y el
  juego inicializa los registros como nuevos.
- Combinar los bloques del save completo desde `0x20` con la cabecera de la
  flash actual también hace que se reinicialicen los registros. No usar ese
  método.
- Copiar únicamente los dos registros `SXA_TOTAL_TIME` completos (`0xE0..0x120`,
  incluyendo checksums) a una copia de la flash actual sí fue aceptado. Tras 5 s
  guest, el valor `0x15E07EB5` se mantuvo y el juego actualizó las secuencias y
  checksums de ambos duplicados.
- Copiar el bloque `0x2C0..0x380` con los flags de la muestra a otra copia
  también conservó los diez valores `4` después del arranque. Esto indica que
  se pueden importar áreas seleccionadas conservando sus datos de registro.

Ninguna prueba modificó `recomp/saves/kofxi_console_flash.bin` ni los archivos
de `rom_samples/saves/`. Hay base técnica para crear un importador selectivo,
pero antes conviene verificar visualmente en Player Select que los personajes
aparezcan desbloqueados, y luego documentar las áreas exactas por nombre de
registro para evitar sobreescribir ajustes ajenos.

Para esa verificación se preparó `/tmp/kofxi-unlocked-visual-test.bin` a partir
de la flash actual, importando solo `0xE0..0x120` (Time Release) y
`0x2C0..0x380` (flags/registro SXA_CREDIT) desde el save desbloqueado. Smoke
headless de 5 s guest: terminó por límite de tiempo; el tiempo `0x15E07EB5` y
los diez flags `4` permanecieron. La flash activa del proyecto sigue intacta.
El usuario confirmó luego que los personajes aparecen desbloqueados en Player
Select usando esta flash temporal. Queda verificada visualmente la importación
selectiva de estos flags en el recompilado.

## Save inicial predeterminado del recompilado

Por solicitud del usuario, la copia confirmada se guardó como fixture
versionado en `recomp/defaults/kofxi_unlocked_console_flash.bin` y como save
activo local en `recomp/saves/kofxi_console_flash.bin` (ignorado por Git). El
Makefile instala el fixture en el path activo si falta, y desde ahí persiste
cambios como antes. El save previo quedó respaldado en
`/tmp/kofxi-console-flash-before-unlocked-default.bin`. No se creó commit.

## Lo que dice la traza de SXA_TOTAL_TIME

- El registro está en la flash persistente de Dreamcast, no en la flash AMD del
  board Atomiswave. En el volcado observado, empieza en `0xA02000E0` y la clave
  `SXA_TOTAL_TIME` está en `0xA02000F0..0xA02000FC`.
- En la traza en vivo, la palabra en `0xA02000E0` avanzó de `0x36B` (frame
  906) a `0x371` (frame 921). El archivo presenta otro candidato a campo de
  tiempo, `0x89` en `0xE8`; aún no reconciliamos el layout exacto con la traza.
- Esto demuestra que el dato cambia durante la ejecución, pero **no determina
  su unidad**: el juego reescribe registros en bloques y los frames citados no
  son una medición continua del instante de incremento. No asumir que sean
  segundos, frames ni horas.
- La dirección de escritura `0x8C0FD17A` parece formar parte del guardado; la
  traza actual no identifica con certeza su función ni al consumidor que
  convierte este acumulador en desbloqueos.

## Siguiente experimento para obtener la unidad

Hacer copias de `recomp/saves/kofxi_console_flash.bin` y arrancar el juego con
una copia limpia de referencia. Tomar snapshots del registro tras intervalos
controlados de tiempo real y de frames de juego, por ejemplo 1, 5 y 10 minutos,
sin entrar a menús. Comparar los bytes alrededor de `0xE0..0x104`, incluyendo
el CRC, antes y después de cerrar normalmente para que el dump se complete.
Repetir con el juego pausado/en menú si es posible. Una correlación lineal con
frames indicaría ticks de juego; con el reloj de pared, unidades temporales o
un tick de timer. No modificar el original: el target `make recomp-play`
persiste ese archivo.

Para acelerar desbloqueos, primero hay que localizar las lecturas del contador
y verificar el ancho, endianess, CRC/duplicación y condición de comparación.
Cambiar el campo a mano antes de ese análisis puede invalidar el bloque de
guardado o alterar otro contador.
