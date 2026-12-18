# Plan: servicios nativos con el SDK de Atomiswave (paso 2 hacia retirar DreamRecomp)

Fecha: 2026-12-18. Estado: S0 y S1 hechos en la rama dev-0.9.25; S2 en medicion; S3 en parte (creditos nativos, ver al final); S4 y S5 pendientes. Frente lateral del [plan maestro](plan-maestro-decomp-port.md); no abre una
hoja de ruta propia ni cierra paquetes P o C.

## Objetivo

Reemplazar, una por una, las partes del juego que hoy pasan por la emulacion del hardware (cartucho, memoria de
respaldo, monedas, controles) por servicios nativos del PC, usando el codigo y las direcciones del SDK de
Atomiswave (aw-sdk). Cada reemplazo deja de depender de un trozo de DreamRecomp sin cambiar lo que el jugador ve.

Fuera de alcance aqui: video (Ninja/Kamui sobre el PVR) y sonido (driver sobre el AICA). Son el paso 4 y necesitan
su propio plan.

## Punto de partida

- **Hardware emulado a nivel de registros:** `aw_cart` (cartucho y su DMA por G1), `aw_flash` (la flash de la BIOS,
  donde KOF XI guarda su respaldo), `aw_board` (monedas, salidas), `aw_pad` y `maple` (controles).
- **SDK:** la biblioteca de la placa (`sx_`, 28 archivos) y los modulos de Shinobi de la placa (`shinobi_aw`)
  compilan identicos a KOF XI, con direcciones exactas en `games/kofxi/sx_symbols.tsv` y `aw_symbols.tsv`. Ya estan
  ubicados `sxCredit` (0x8C38C538), `sxSetting` (0x8C38C5B0) y `sxInputPlayer` (0x8C38C240).
- **Mecanismo de reemplazo:** el runtime ya sustituye funciones traducidas por C (`set_function_overrides`,
  `KOFXI_C_FUNCS` en `recomp/devices/uni_manual.cpp`), con la traducida siempre disponible como respaldo y
  validacion en las dos capas.

## Reglas para todos los paquetes

1. **Interruptor y respaldo.** Cada servicio nativo se elige por nombre (`KOFXI_C_FUNCS=...` o una opcion) y la
   version traducida queda en el mismo binario. Se activa de fabrica solo cuando pasa la aceptacion.
2. **Prueba diferencial.** Antes de integrar, la funcion nativa y la traducida corren sobre el mismo estado
   (instantanea de RAM y registros) y se compara RAM, registros de salida y efectos en el hardware emulado.
3. **Repeticiones.** El corpus de repeticiones (0.9.14 en adelante) tiene que dar los mismos cuadros. Si un
   reemplazo toca la pelea o el tiempo de carga, cambia `KOFXI_SIM_ID`: se anuncia, va en una version propia y el
   juego en red solo conecta con esa version.
4. **Red.** `net-harness-test` y `lobby-test` en verde; prueba real Windows, Mac y Steam Deck antes de publicar.
5. **Documentacion.** Un informe fechado por paquete en `docs/research/runtime/` y el estado aqui.

## Paquetes, en orden

### S0. Base: llamar y comparar rutinas del juego por nombre (sin cambio para el jugador)

- **Que:** usar la tabla de nombres del SDK (`kofxi_names`) para ubicar rutinas por nombre; una herramienta de
  prueba diferencial (`recomp/tests/sdk_diff_*`) que carga una instantanea, corre la rutina traducida y la nativa y
  compara; un ayudante para leer y escribir las estructuras del SDK (`sxCredit`, `sxSetting`, `sxInputPlayer`).
- **Aceptacion:** la prueba diferencial reproduce una rutina simple del SDK (`sxCreditGetPtr`, `sxSramCrc`) igual
  que la traducida. No cambia `KOFXI_SIM_ID`.
- **Tamano:** chico.

### S1. Ajustes de la placa desde el menu del port

- **SDK:** `sx_SystemSetting` (`sxConfigGet`, `sxConfigGetPtr`), `sx_SystemBackup` (`sxBackupSaveSetting`,
  `sxBackupLoadSetting`, `sxBackupSaveConfig`...), `sx_Credit`, `sx_CoinSetting`.
- **Hoy:** esos ajustes (Free Play, dificultad, rondas, tiempo, monedas por credito) solo se cambian en el menu de
  TEST de la placa; Free Play de la 0.9.24 escribe la RAM y no lo guarda en el respaldo.
- **Nativo:** una pagina **GAME > BOARD SETTINGS** que lee y escribe esos ajustes con el formato del SDK y los
  guarda en el respaldo como lo haria el menu de TEST (mismo CRC de `sxSramCrc`). Free Play pasa a esta pagina y
  queda guardado.
- **Aceptacion:** cambiar un ajuste desde el port y desde el menu de TEST deja el mismo respaldo byte a byte; el
  juego lo muestra igual al reiniciar. Sin red: no toca `KOFXI_SIM_ID` (es un ajuste, no codigo). En red los
  ajustes de la sesion siguen siendo los fijos de `saves/netplay.state`.
- **Tamano:** medio. Es el de mas valor visible para el jugador.

### S2. Sistema de archivos del cartucho nativo

- **SDK:** `gdFsDmy` (las llamadas `gdFs*`, 0x8C01FE6C-0x8C020BD8) y `sxFs` (0x8C03E410-0x8C03F05C), que leen los
  archivos del cartucho por el DMA de G1 (`aw_cart`).
- **Nativo:** `gdFsOpen`, `gdFsRead`, `gdFsGetStat`, `gdFsSeek`, `gdFsClose` atendidos desde la ROM ya
  descifrada en memoria del PC, sin pasar por los registros del cartucho. De paso, el log puede decir que archivo
  carga el juego y cuanto tarda.
- **Riesgo:** si la carga termina en otro cuadro que con la DMA emulada, cambia la simulacion. Primero se mide en
  cuantos cuadros termina hoy cada lectura y el nativo respeta esa cuenta (o se acepta un `KOFXI_SIM_ID` nuevo).
- **Aceptacion:** prueba diferencial por archivo (mismos bytes en la misma direccion) y corpus de repeticiones.
- **Tamano:** medio.

### S3. Monedas y creditos nativos

- **SDK:** `sx_Coin`, `sx_Credit` (`sxCreditCoinIn`, `sxCreditService`, `sxCreditUse`).
- **Hoy:** la moneda es un pulso en el registro 0x280 de `aw_board`, con el temporizador de 100 ms de Flycast y la
  regla de "no mas de una moneda por pulsacion".
- **Nativo:** la moneda del port entra con la misma rutina de la placa (`sxCreditCoinIn`) en el punto del cuadro
  donde hoy la lee `sx_Coin`, sin el temporizador de pulso.
- **Aceptacion:** mismo `sxCredit` cuadro a cuadro en una sesion con monedas; la regla de red (2 creditos al
  empezar, Coin + Start para volver) sigue igual. Cambia `KOFXI_SIM_ID` si cambia el cuadro de la moneda.
- **Tamano:** chico.

### S4. Controles nativos (solo si conviene)

- **SDK:** `sx_Input` (`sxInputExec`, registros en `sxInputPlayer`), Shinobi `pdExecPeripheralServer`.
- **Antes de empezar:** los resultados de `KOFXI_INPUT_AUDIT` en una partida real. Si el juego ya ve el golpe en el
  cuadro siguiente, el beneficio es solo quitar la emulacion Maple, no bajar el lag.
- **Nativo:** llenar `sxInputPlayer` directamente desde el port en el momento de `sxInputExec`.
- **Aceptacion:** misma secuencia de `sxInputPlayer` que con Maple en el corpus; mismo cuadro de reaccion.
- **Tamano:** medio; prioridad baja.

### S5. Respaldo nativo (despues de S1)

- **SDK:** `sx_Sram`, `sx_BackupSrv`, `sx_SystemBackup`, `sx_BackupBook`.
- **Nativo:** las lecturas y escrituras de respaldo van a archivos del PC legibles (ajustes, contabilidad) en vez de
  la flash emulada. La flash queda solo para la BIOS.
- **Aceptacion:** un respaldo existente (`saves/`) se convierte sin perder nada y el juego arranca con los mismos
  datos; el menu de TEST sigue funcionando.
- **Tamano:** medio.

## Orden y criterio para avanzar

S0 → S1 → S2 → S3 → S5 → S4. Cada paquete se cierra con su informe y solo entonces empieza el siguiente. Los que
cambian `KOFXI_SIM_ID` (posiblemente S2, S3 y S4) se agrupan en una misma version para no cortar el juego en red
varias veces.

## Lo que queda de DreamRecomp despues de este plan

- **Traductor:** sigue para el codigo de SNK y las bibliotecas de video y sonido.
- **Runtime:** ya sin cartucho, monedas ni (tal vez) Maple; sigue emulando PVR, AICA, memoria e interrupciones.
  Eso es el paso 4 (Ninja/Kamui y sonido nativos) y la decompilacion del codigo del juego (H2).

## Estado

### S0 (2026-12-18): hecho

- `recomp/devices/kofxi_sdk.{h,cpp}` (fuera de `KOFXI_SIM_ID`): direcciones de `sxCredit`, `sxSetting`
  (0x8C38C5B0) y `sxConfig` (0x8C38C6D4, del literal de `sxConfigGetPtr`); `sxSramCrc`; los registros de respaldo
  `SXA_CREDIT_CONF` (SRAM 0x120, 40 bytes) y `SXA_SYSTEM_SETTING` (0x240, 32 bytes) como los arman
  `sxBackupSaveSetting` y `sxBackupSaveConfig`, y su lectura como `sxBackupLoad*`/`Restore*` (la segunda copia del
  setting se busca 88 bytes despues, igual que la placa).
- `recomp/tools/verify_sdk_backup.cpp` (`kofxi_verify_sdk_backup`, con `DREAM_DEV_INTERPRETER`): corre en el
  interprete las rutinas de la ROM (`sxSramMakeCrcTable`, `sxBackupSaveSetting`, `sxBackupLoadSetting`,
  `sxBackupSaveConfig`, `sxBackupLoadConfig`) y compara con kofxi_sdk en los dos sentidos, mas un registro roto que
  las dos rechazan. Resultado con `kofxi_payload.bin`: `PASS: 8 casos`. Uso:
  `kofxi_verify_sdk_backup recomp/games/kofxi/extracted/kofxi_payload.bin`.

### S1 (2026-12-18): hecho, sin probar en el juego real

- **GAME > ARCADE BOARD**: FREE PLAY (antes en GAME), ATTRACT SOUND y AUDIO. A los 5 s de cada arranque sin red el
  port lee la placa (RAM) y muestra sus valores; un cambio en el menu se escribe en la RAM y en la SRAM de respaldo
  con kofxi_sdk; un cambio hecho en el menu de TEST se adopta. Nunca en red ni durante una repeticion. Free Play de
  kofxi.toml (0.9.24) se lleva a la placa una vez si ella no lo tiene.
- No cambia `KOFXI_SIM_ID` (33e1d20a). Prueba de menu en `test_system_menu.cpp`.
- Falta en el juego real: que FREE PLAY quede tras reiniciar, que el menu de TEST muestre lo mismo y que ATTRACT
  SOUND y AUDIO se apliquen (AUDIO al arrancar de nuevo).

### S2 (2026-12-18): en medicion

- Lo que ya se sabe (estatico): sxFs encola las lecturas (hasta 8) y las corre desde un manejador del vblank por DMA
  de G1; el port emula ese DMA con el ritmo de Flycast (`g1_dma`: 27 ciclos del SH-4 por byte, unos 7 MB/s, y la
  interrupcion al final). Leer en nativo **al instante** cambiaria el cuadro en que termina cada carga: cargas mas
  rapidas, pero otro `KOFXI_SIM_ID` y repeticiones viejas que no cuadran si alguna carga cae en plena pelea. Leer en
  nativo **con el mismo ritmo** no cambia nada para el jugador y solo ahorra la emulacion del DMA, que es poca.
- Sonda: `KOFXI_LOAD_LOG=1` deja `logs/load_log.txt` con cada lectura (cuadro, cuadros que tarda, fad, tamano, si
  habia pelea). Lee la tabla de archivos de sxFs (`sxFsFile`, puntero en 0x8C148148; `sxFsMaxOpen` en 0x8C148138,
  de los literales de `sxFsGetStat`). Solo lee la RAM; no cambia `KOFXI_SIM_ID`.
- 2026-12-18: el log pone el nombre de cada archivo, del directorio que `gdFsInit2` deja en RAM (`gdFsDmyWork` en
  0x8C134ADC, `dirrec` en +0x1044, entradas de 56 bytes {fad, fsize, fname[48]}); si la lectura empieza a mitad de un
  archivo se anota `NOMBRE (+sectores)`. Prueba sin ROM: `make sdk-test` (RAM sintetica). Paquete de prueba para
  Tortita: 0.9.25-test1 (sin los nombres; el siguiente los trae).
- Decision pendiente de una sesion real (demo, seleccion, 3 peleas, Training): si ninguna lectura cae en pelea y las
  cargas largas estan entre peleas, conviene la lectura al instante en una version propia (carga mas rapida); si hay
  lecturas en pelea, se mantiene el ritmo y S2 se limita a nombrar los archivos en el log.

### S3 (2026-12-18): creditos nativos hechos; la moneda por cuadro, pendiente

- **Hecho (fuera de `KOFXI_SIM_ID`):** `kofxi_sdk` lee `SX_CREDIT` (0x8C38C538) y la contabilidad `SX_BOOKKEEP`
  (0x8C38C568, justo despues, como en `sx_Credit.c`) y da creditos (`give_credits`) en los dos modos de la placa
  (comunes y por ranura) con la tabla de tarifas `sxCreditRate`. `kofxi_verify_sdk_credit` lo prueba contra la ROM:
  monedas metidas por `sxCreditCoinIn`/`sxCreditNotify` leidas igual que `sxCreditGetInfo` y `sxCreditHas`; creditos
  de arranque que `sxCreditIsReady` ve listos y `sxCreditUse` deja gastar uno por jugador y ni uno mas; 2 modos x 4
  tarifas, free play y red sobre una placa en Free Play: 188 comprobaciones, PASS. Sin ROM: `make sdk-test`.
- **Red:** el arranque da los dos creditos con `give_credits` en lugar de las cinco escrituras a mano (la tarifa se
  adivinaba dividiendo; en modo por ranura no habria funcionado). Mismo resultado en la configuracion de fabrica.
  Ademas, la red pasa la placa a monedas si el anfitrion tiene Free Play guardado: desde S1 queda en la
  `console.bin` que cargan los dos y la partida en red habria arrancado en juego libre.
- **Menu:** GAME > ARCADE BOARD muestra CREDITS, COINS IN y GAMES PLAYED (las partidas son `gameCount[]`:
  `sxCreditUse` marca `sxCreditBusy` antes de cobrar, asi que `coinGame` no sube por esa via).
- **Hallazgo:** en free play `sxCreditUse` devuelve 0 sin monedas (mira el total antes que el tipo); el juego
  pregunta con `sxCreditIsReady`/`sxCreditHas`.
- **Pendiente (cambia `KOFXI_SIM_ID`, va con S2/S4):** la moneda por cuadro en `aw_board` (un pulso de una lectura de
  `sxCoinRead` en lugar del temporizador de 100 ms de CPU de Flycast). `aw_board` es parte de la simulacion: tocarlo,
  aunque sea detras de un interruptor, cambia la huella.
