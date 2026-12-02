# KOF XI: interpretación de DREAM_WATCH_WRITE en la flash

Fecha: 2026-09-29. Evidencia: salida compartida por el usuario al ejecutar
`make recomp-play` con `DREAM_WATCH_WRITE=0x00200000:0x20000`.

## Hallazgos

- Las escrituras `0xA020xxxx` caen en el área 0, offset `0x200000`, que el
  runtime resuelve a `DcMemory::flash_` (la flash Dreamcast sintetizada por el
  HLE de BIOS). No son escrituras a la flash AMD Atomiswave de `0xA0000000`.
- La salida contiene registros identificables por sus bytes en orden little
  endian. Por ejemplo, las palabras en `0xA02001D8..1E4` forman
  `SXA_COIN_NUM`; las de `0xA02000F0..FC`, `SXA_TOTAL_TIME`; y las de
  `0xA020030C..314`, `SXA_CREDIT`.
- Estos registros se vuelven a escribir entre los frames 906 y 921. El campo
  `0xA02000E0` avanza de `0x36B` a `0x371`, consistente con actividad periódica
  del juego. `0x8C0FC7E0` está identificado como `libc_memmove`; el otro punto
  de escritura, `0x8C0FD17A`, todavía no está identificado con confianza.
- En el fragmento compartido no aparece una escritura que identifiquemos como
  `SXA_SYSTEM_SETTING`. Por tanto, sí hay actividad de guardado en esa memoria,
  pero este fragmento no demuestra que se haya guardado el cambio de región.
- La documentación previa del ROM confirma que `SXA_SYSTEM_SETTING` corresponde
  al menú **SYSTEM MENU → CONFIGURATION → SYSTEM SETTINGS**. Los valores AREA
  (`JAPAN`, `NORTH AMERICA`, `EUROPE`, `OTHER`) y LANGUAGE (incluye `SPANISH`)
  están en el ejecutable; el menú tiene una opción **SAVE&EXIT** propia.
  Referencias: `docs/architecture/executable/analysis.md` §8 y
  `docs/guides/exe-editor.md` §8.
- No confundir los dos pasos de salida: primero `SAVE&EXIT` de SYSTEM SETTINGS
  para guardar; después `EXIT` del SYSTEM MENU para regresar al juego. Son
  entradas distintas. El bloqueo observado al volver al juego sigue siendo un
  problema separado de la escritura del registro.

## Persistencia en el recompilado

`DcMemory::flash_` es un búfer de 128 KiB. El launcher ya implementa
`--flash`/`--dump-flash`, pero `make recomp-play` no los conectaba. Por eso las
ejecuciones interactivas sintetizaban la flash desde cero y perdían el estado al
cerrar. Se corrigió el target: si existe, carga
`recomp/saves/kofxi_console_flash.bin`; siempre vuelca a ese archivo al cerrar
normalmente. En la primera ejecución se omite `--flash` porque el launcher
rechaza rutas de entrada inexistentes; el BIOS HLE sintetiza la flash y el
volcado crea el archivo. La flash Atomiswave de `0xA0000000` sigue siendo otro
dispositivo, guardado como `recomp/saves/aw_bios_flash.bin`. Si el proceso se
mata a la fuerza, el volcado puede no llegar a escribirse.

## Verificación posterior

Tras conectar `--flash`/`--dump-flash` a `make recomp-play`, el usuario
confirmó que pudo guardar el sistema en español/OTHER y que el warning regional
ya no aparece al volver a ejecutar. Esto valida la persistencia de los ajustes
del menú. La ruta `EXIT` que retorna al juego se sigue tratando por separado.

## Próxima comprobación

Guardar una traza desde el arranque y marcar el frame antes y después de
cambiar/confirmar la región en SYSTEM SETTINGS. Comparar las escrituras en
`0xA0200000..0xA021FFFF`, identificando el registro `SXA_SYSTEM_SETTING` y su
CRC/duplicado si lo hubiera. Con la persistencia ya conectada, comprobar si el
valor sobrevive a cerrar y relanzar el recompilado. El retorno desde Exit sigue
siendo una comprobación independiente: una escritura correcta no garantiza que
esa ruta retome la partida.
