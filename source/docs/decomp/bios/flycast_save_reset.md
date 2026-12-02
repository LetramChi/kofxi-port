# flycast borra los saves de los juegos Atomiswave en cada arranque en frío

Investigado el 2026-09-19. Reproducible con `scripts/bios/test_save_persistence.sh`.

## Síntoma

La SRAM de KOF XI (`~/.local/share/flycast/kofxi.zip.nvmem`) vuelve a los
valores por defecto cada vez que el juego arranca en frío en flycast. Solo se
conserva lo que se restaura desde un savestate.

## Cómo funciona en el hardware real

La BIOS guarda en su propia flash (sector 0x18000) los 64 bytes de identificación
del último cart (header + 0x10: `"SNK-PLAYMORE…THE KING OF FIGHTERS XI…"`). En
cada arranque los compara con el cart insertado (`boot_backup_check`, 0x7A4):

- iguales → sigue al juego sin tocar nada;
- distintos → pantalla **NOTICE / ALL BACKUP DATA WAS CLEARED**, borra los 128 KB
  de SRAM de backup del cart (0xA0200000), borra los sectores de flash y graba el
  ID nuevo.

Es decir, en un Atomiswave real los saves solo se pierden al **cambiar de juego**.

## Qué hace flycast

flycast sí guarda la mitad alta de la flash de la BIOS por juego
(`<juego>.nvmem2`, 64 KB = flash 0x10000–0x1FFFF) y la SRAM (`<juego>.nvmem`).
El problema es el orden de carga al arrancar un juego arcade
(`core/emulator.cpp`, rama `isArcade()`, commit `d5e74ad75`):

1. `naomi_cart_LoadRom()` carga la BIOS del zip en `sys_rom->data`;
2. `nvmem::loadFiles()` carga `<juego>.nvmem2` en `sys_rom->data + 0x10000`
   (`MemChip::Load`, a partir de `write_protect_size`);
3. `naomi_cart_LoadBios()` ("Reload the BIOS in case a game-specific region is
   set") **vuelve a copiar los 128 KB de la BIOS del zip** sobre `sys_rom->data`.

El paso 3 pisa el ID guardado con la flash borrada de la ROM original, la BIOS
no lo encuentra y toma el camino NOTICE: borra la SRAM. Al salir, flycast guarda
esa SRAM borrada (y el ID recién grabado, que se volverá a pisar la próxima vez).

## Evidencia

| Escenario | Transiciones hasta el salto | Resultado |
|---|---|---|
| A1: primer arranque, directorio de datos vacío | 1072 (NOTICE) | esperado; guarda `.nvmem2` con el ID |
| A2: segundo arranque, mismo directorio (el `.nvmem2` con el ID está en la ruta que usa flycast) | **1072 (NOTICE)** | el ID guardado no se usa |
| B: BIOS con el ID ya escrito en 0x18000 + save desbloqueado | **712 (sin NOTICE)** | SRAM idéntica al save (0 bytes distintos) |
| Tus archivos reales (copia aislada) | 1072 | SRAM a 100 bytes del save *default*, 201 del *unlocked* |

1072 − 712 = 360 transiciones = la espera de 0xB4 frames que solo hace NOTICE.
B descarta cualquier otra causa: con el ID presente en la flash que ve la BIOS,
el save se conserva.

## Arreglo aplicado (2026-09-19)

Opción 1 de abajo, en el flycast parcheado (`tools/flycast/kofxi-debug.patch`,
binario `~/flycast-debugger/flycast-gdb`; el anterior quedó en
`flycast-gdb.bak_pre_nvmem2_fix`): `nvmem::reloadAWBiosFlash()` en
`core/hw/flashrom/nvmem.cpp`, llamado en `core/emulator.cpp` justo después de
`naomi_cart_LoadBios()`.

| Escenario (`test_save_persistence.sh`) | Sin parche | Con parche |
|---|---|---|
| A: 2º arranque con `.nvmem2` guardado | 1072 (NOTICE) | **712** |
| B: control con ID pre-grabado + save | 712, 0 bytes distintos | 712, 0 bytes distintos |
| C: `kofxi.zip` normal + save desbloqueado, 2 arranques | 1072, SRAM reseteada | **712/712, 0 bytes distintos** |

Con directorio de datos vacío (primer arranque de un juego) sigue tomando
NOTICE, como en el hardware real, y la traza de referencia sigue idéntica.

El arreglo solo está en este flycast: otros builds (el de uso diario, Fightcade,
Dojo…) siguen borrando los saves hasta que lo integren.

## Formas de arreglarlo

1. **Arreglar flycast** (la correcta): volver a cargar `<juego>.nvmem2` después
   de `naomi_cart_LoadBios()`, o que `naomi_cart_LoadBios()` no pise la zona
   escribible en Atomiswave. Candidato a reportar upstream.
2. **BIOS con el ID pre-grabado** (sin tocar código): como en B. Sirve solo para
   un juego (otro juego vería un ID distinto y borraría sus saves) y hay que
   quitar la BIOS de adentro de `kofxi.zip`, porque flycast busca la BIOS por
   CRC primero en el zip del juego.
3. **BIOS modificada** que no borre la SRAM en NOTICE: cambia el comportamiento
   del hardware real (cambiar de juego ya no limpiaría el backup).
