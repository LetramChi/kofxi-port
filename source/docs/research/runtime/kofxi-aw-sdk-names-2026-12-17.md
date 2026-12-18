# Nombres del SDK de Atomiswave en el port (0.9.24, fase 1)

Fecha: 2026-12-17. Alcance: solo para mostrar (crash.txt, startup.log). No cambia la simulacion: `KOFXI_SIM_ID` sigue en `33e1d20a`.

## Receta

1. Bajar el estado actual de aw-sdk (`games/kofxi/` y `src/lib/sx/`).
2. Con una build hecha (para nombrar los modulos `sx_` por orden necesita `gen/kofxi.cpp`):

       python3 -I scripts/import_sdk_symbols.py <aw-sdk> --gen <build>/games/kofxi/gen

   Escribe `recomp/devices/kofxi_sdk_names.inc`. Correr de nuevo cada vez que avance el SDK.
3. `make names-test` (tambien en CI, Linux y macOS).

## Que entra

- `modules.tsv`: los modulos `exact` y `near` (Sega, CRI, Hitachi). Los `partial` no: darian nombres falsos.
- `symbols.tsv`: los nombres de esos modulos (sin el `_` de SHC). En una direccion con dos nombres gana el primero.
- `src/lib/sx/*.c`: el modulo (direccion y tamano de la cabecera) y las direcciones sueltas que nombra la cabecera.
  Con `--gen`, las funciones del `.c` se asignan por orden a las entradas que el traductor encontro dentro del
  modulo, solo si son la misma cantidad. Hoy: `sx_Coin` 12/12, `sx_LongBook` 11/11, `sx_Sram` 13/13; `sx_Input`
  queda solo como modulo (9 entradas, 12 funciones en el `.c`). `sx_BackupSrv` no trae su direccion en KOF XI.
- Dos zonas sin modulo: 0x8C0F0000-0x8C0F3E4C (codigo de SNK comun con NGBC) y 0x8C0F3E4C-0x8C105550 (biblioteca de
  la placa). Dentro de ellas solo se usan nombres exactos.

Primera corrida (SDK con 5 modulos sx_): 663 modulos y zonas, 2532 nombres.

Segunda corrida, mismo dia (SDK con el codigo de los 27 archivos sx_ de KOF XI y `games/kofxi/sx_symbols.tsv`): 686
modulos y zonas, 2781 nombres. Las 26 rutinas de modulo sx_ quedan ubicadas sin huecos entre 0x8C0F3E4C y
0x8C1055DC. Las direcciones exactas de sx_symbols.tsv confirman la asignacion por orden del fuente de la primera
corrida en sx_Coin, sx_LongBook y sx_Sram (el importador ahora solo la usa para las static, y solo si coincide con
las exactas). Los datos de los modulos (por ejemplo `sxSetting`, `sxCredit`) siguen sin ubicar en el SDK.

## Pila nativa a funcion del juego

`kofxi::guest_frames_init` recorre 0x8C00F000-0x8C133000 con `find_function` al arrancar (unos 10 ms, 5702
funciones) y ordena los punteros nativos. Una vuelta de la pila se atribuye a la funcion traducida anterior mas
cercana. Limites:

- Arriba de la ultima funcion traducida se acepta hasta 16 KB o hasta la primera funcion conocida del runtime o de
  boot_main que quede por encima. En la build de Linux, sin ese limite, las vueltas del runtime salian como
  `fn_8c1327e8`.
- Un ayudante no inline dentro de un archivo `gen/` (por ejemplo `Memory::read8_fast`) se atribuye a la funcion
  anterior. Solo afecta a la vuelta mas reciente.
- Se probo en Linux (AppImage de clang) con `KOFXI_CRASH_TEST`. Windows compila (llvm-mingw) pero no se pudo correr
  aqui; macOS lo prueba CI con `names-test`.

## Prueba manual

`KOFXI_CRASH_TEST=8c0fc8a0[,N]` cae a proposito en la llamada numero N a esa direccion. En este entorno, sin las
mask ROM completas, el juego se detiene a los 0,008 s, asi que solo se vio una vuelta (`fn_8c010000`).

## Arreglo aparte

Cerrar el juego mientras la consulta de version a GitHub seguia en su hilo podia caer en libcrypto al salir (la
limpieza de OpenSSL al mismo tiempo que curl) y dejar un crash.txt falso. Ahora, en ese caso, se sale sin la limpieza
de salida.

Tercera corrida (SDK con datos de los modulos sx_ a sus direcciones y `src/lib/shinobi_aw`): 690 modulos y zonas,
2793 nombres. `sx_Backup` paso a llamarse `sx_BackupBook` y aparece `sx_BookMenu`. Se agregan como modulos syStartKn
(0x8C010268), syVideo (0x8C0224F4) y Shinobi (0x8C04EA64). Datos que quedan ubicados (de los literales de
`sxCreditGetPtr` y `sxCreditGetSetting`): `sxCredit` en 0x8C38C538 (el bloque de creditos que ya leia versus.cpp) y
`sxSetting` en 0x8C38C5B0 (`type` 1 = free play).

Cuarta corrida (SDK con `games/kofxi/aw_symbols.tsv`, el sistema de archivos del cartucho `gdFsDmy` y `sxFs`, los
modulos G2 de Shinobi R11 y 189 secciones mas de las bibliotecas R10 y R11): 885 modulos y zonas, 2849 nombres. Las
rutinas de shinobi_aw salen ahora de aw_symbols.tsv; el orden del fuente de syStartKn no coincidia con las
direcciones exactas, asi que ya no se usa ahi (la tercera corrida tenia esos 7 nombres por orden). De las secciones
R10/R11 sin nombres en symbols.tsv se toma su primera rutina.

Quinta corrida (SDK con `sg_syRtc` y `syIntChkScif` de la placa, y `sy_g2_write` casi igual): 887 modulos y zonas,
2855 nombres. `sg_syRtc` (el reloj, 0x8C039E40) queda como modulo sin nombres por rutina: aw_symbols.tsv aun no lo
trae y el orden del fuente no coincide con las entradas traducidas.

Sexta corrida (SDK con `symng`, `sg_exck` casi igual y `syChain` en curso): 889 modulos y zonas, 2858 nombres. Para
los modulos de shinobi_aw sin direcciones exactas se nombra al menos la primera funcion del fuente, que SHC deja al
inicio del modulo (symng: sylMngLockCs, que en 0x8C022BEC lee SR como un bloqueo; sg_syRtc: syRtcInit; sg_exck:
syExtChkInit).

Septima corrida (SDK con `syChain` igual a la ROM, `sg_exck` mas cerca, `sx_AwLogo` solo de NeoWave y los modulos
`twin`, dos modulos de la biblioteca con los mismos bytes): 908 modulos y zonas. Los twin entran como modulo con los
dos nombres ("a | b") y sin rutinas.

Entregas del 2026-12-18 (sx_FlashRom, sx_CRUT_RFID y sx_socket de otros juegos: sin cambios para KOF XI; luego
`sbInitAw` y `sbRomBoard` de shinobi_aw, el arranque del sistema Shinobi de la placa en 0x8C05A7AC-0x8C05AA3C): 910
modulos y zonas, 2864 nombres. El importador lee tambien el rango "KOF XI 0x...-0x..." de las cabeceras.

## Fase 3: cuando el juego lee los controles (sx_Input)

Hallazgos (estaticos, con el codigo de sx_Input del SDK, el desensamblado del programa y el codigo traducido):

- **El filtro de muestras no se usa.** sx_Input tiene `sxInputSample` (se queda solo con los botones apretados en
  todas las lecturas Maple de un cuadro), `sxInputUpdatePer` y `sxInputGetPer`. En KOF XI nada los llama: ni una
  llamada directa en el codigo traducido ni su direccion como dato en el programa. Un toque corto no se pierde por
  ese filtro y no agrega cuadros.
- **Una lectura por cuadro.** El juego llama a `sxInputExec` (0x8C0F5C8C) desde su bucle principal (la funcion
  0x8C05AA44, dos llamadas) y desde el menu de servicio (`sxSmMain`). `sxInputExec` llama a
  `pdExecPeripheralServer` de Shinobi (0x8C021434) y copia lo leido a `sxInputPlayer` (0x8C38C240, 24 bytes por
  jugador: on, off, press, release y dos ejes) y `sxInputSystem` (0x8C38C340: test y servicio, los 4 bits altos
  del primer mando).
- **Test y servicio** salen de los bits 12 a 15 del mando 1, que el port ya manda como Service (bit 12) y Test
  (bit 13). En red estan apagados.
- **Donde entra el control del PC.** El port fija el mando en el vblank-out (despues de esperar el ritmo) y el bus
  Maple responde al DMA del vblank con ese valor. No hay un muestreo extra dentro del cuadro.

Lo que falta medir en una partida real (aqui el juego no arranca sin las mask ROM): cuantos cuadros pasan desde que
el port fija un golpe hasta que la placa lo registra y hasta que el personaje empieza el golpe. Para eso:
`KOFXI_INPUT_AUDIT=1` (sin red y con RUN-AHEAD en OFF) deja `logs/input_audit.txt` al salir, con cada golpe dado
desde neutro y un resumen (mediana, minimo y maximo). Con ese numero se decide el tope de RUN-AHEAD: hoy es 1
cuadro; si el juego tarda 2 o mas cuadros en reaccionar, un tope de 2 seguiria sin ser mas rapido que la placa.

## Fase 4: Free Play sin red

`sxCreditSetType(1)` de sx_Credit pone el tipo de credito en `sxCredit.type` (0x8C38C538) y `sxSetting.type`
(0x8C38C5B0); con 1, sxCreditCoinIn y sxCreditService no cuentan, y sxCreditUse, sxCreditIsReady y sxCreditHas
devuelven 1 (Start siempre alcanza). GAME > FREE PLAY (apagado de fabrica) escribe esos dos bytes desde boot_main en el
vblank, sin red y fuera de las repeticiones, solo cuando no tienen el valor pedido. No toca KOFXI_SIM_ID ni el
formato de las repeticiones. Sin probar en el juego real (aqui no arranca): falta ver que el titulo diga FREE PLAY y
que P2 entre solo con Start.
