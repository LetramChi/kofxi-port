# KOF XI (Atomiswave) para Windows x64 · Versión 1.0

Abre **kofxi_boot.exe** desde la carpeta del juego. RetroFE, CoinOPS y Playnite pueden lanzar ese mismo archivo con los argumentos vacíos. Necesitas un controlador gráfico con Vulkan y una carpeta en la que puedas guardar cambios.

## Si ya jugabas con la Fase 8.3

Cierra el juego y copia el **kofxi_boot.exe** de esta entrega sobre el de tu instalación. Puedes usar tu configuración, el cartucho preparado, los guardados y los marcos actuales. Puedes consultar la versión en **Propiedades → Detalles** del EXE.

## Primera instalación con tu copia de kofxi.zip

1. Extrae el ZIP del juego entero en una carpeta.
2. Abre **kofxi_boot.exe**. La primera vez pide tu **kofxi.zip** (el set de Atomiswave), lo verifica y prepara el juego en unos segundos. Si dejas kofxi.zip en **roms** o junto al EXE, o lo arrastras sobre el EXE, no pregunta nada. No hace falta Python.
3. Desde ahí se juega directamente desde el EXE.

## Qué incluir al compartir

El ZIP de jugadores contiene el port compilado y el preparador. Cada persona puede usar su propia ROM. Al distribuir el port, conserva **licenses/** y facilita el archivo **KOF_XI_v1.0_Sources.zip** junto a la descarga de jugadores. Las fuentes incluyen las instrucciones de compilación para el desarrollador.

| En la carpeta del juego | Uso |
|---|---|
| kofxi_boot.exe, SDL3.dll, libc++.dll, libunwind.dll | Los cuatro archivos van juntos en la raíz. |
| config/kofxi.toml | Configuración de arranque, pantalla, controles y trucos. Para un perfil nuevo, usa el TOML del ZIP de jugadores. |
| config/extracted/kofxi_payload.bin | Programa del juego extraído de tu ROM. El EXE lo necesita al arrancar. |
| data/*.dec | Ocho chips del cartucho preparado. Conserva todos. Si faltan, el EXE vuelve a pedir kofxi.zip. |
| overlays/ | Opcional. Inclúyela si quieres ofrecer un marco. Usa una ruta relativa al juego en archivo_overlay para que el PNG se encuentre en otro PC. |
| saves/ | Opcional para el primer arranque. El port crea la carpeta. Conserva tu copia si quieres mantener las memorias de la recreativa y los personajes que hayas desbloqueado. |
| logs/ | El juego crea la carpeta y escribe los informes de cada sesión. Puedes omitirla de una copia para compartir. |
| roms/ y nvram/ | Entradas de preparación e importación. Puedes archivar fuera del juego los originales cuando hayas comprobado tu instalación. |

Las carpetas **sources/**, **tests/** y **diagnostics/** de los antiguos kits eran material de desarrollo. Un jugador recibe el ejecutable ya compilado. La ROM, los chips preparados y las partidas se generan a partir de la copia y el perfil de cada instalación.

## Controles y pantalla

| Acción | Entrada |
|---|---|
| Abrir el menú unificado | F2 o Select + RB |
| Elegir sección | Controllers, System o Cheats |
| Moverse y aceptar | Flechas y Enter, o cruceta y botón inferior del mando |
| Volver al nivel anterior o reanudar desde la portada | Esc o botón derecho del mando |
| Insertar ficha con el mando | Select, al soltarlo |
| Cambiar entre ventana y pantalla completa | System → Display Mode → Windowed / Fullscreen, F11 o Alt + Enter. La elección se guarda en el TOML. |
| Mostrar u ocultar el marco (pantalla completa o ventana 16:9) | F8 |
| Mostrar u ocultar el contador de FPS | F10 |
| Salir del juego | System → Exit Game |

**F1** y **Start + Select** quedan libres. Puedes asignar la salida del juego a **Start + Select** desde tu frontend. **Controllers** permite asignar P1 y P2, configurar su teclado o mando y ajustar la zona muerta. En **System** están también escenario, filtros, escala, presentación, volumen y reinicio. **Cheats** controla los trucos de los dos jugadores.

En **config/kofxi.toml**, la sección **[escritorio]** incluye **mostrar_consola**, **pantalla_completa**, **mostrar_overlay** y **archivo_overlay**. El marco configurado inicialmente es **overlays/kofxi.png**. Coloca allí tu PNG o indica otra ruta, como **overlays/template_1920x1080.png**. **System → Window** elige la forma de la imagen: **16:9** (por defecto: ventana de 1280 × 720, con el juego 4:3 al centro y el marco a los lados) o **4:3** (solo el juego, sin marco; en pantalla completa queda con bandas negras). Vale tanto en ventana como en pantalla completa. Si a cada lado del juego queda un ancho suficiente (desde unos 120 píxeles), la información va en **paneles laterales**: sobre el marco con **16:9**, o sobre las franjas negras con **4:3** en pantalla completa. A la izquierda va P1 y a la derecha P2. Cada sección se enciende o apaga en **System → Info Panels**: **Players** (nombre, y con *Name + Score* también las victorias; F7 recorre los tres estados; sin red, P1 usa el **Name** de Netplay, P2 el **P2 Name** de esta página, y sin nombre se lee PLAYER 1 / PLAYER 2; contra la CPU, el nombre va al lado de la persona), **Team** (los tres personajes de cada lado; el líder lleva una insignia **L** y va en verde, como su barra en el juego) e **Input History** (una fila por cambio: número del teclado numérico, flecha, casillas A–E, ST y CO, y los cuadros que duró). Debajo están FPS + Stats (F10), Stats Detail, Spectator Count y Replay / Live Info. Si todas las secciones están apagadas, el panel no se dibuja y queda solo el arte. El historial funciona al ver repeticiones o partidas en vivo y también **jugando sin red**, contra otra persona o contra la CPU (el lado de la CPU no tiene botones y no muestra historial). La opción que antes se llamaba Overlay ahora es **System → Frame Art** (F8). Si no hay franjas (ventana **4:3**, monitor 5:4 o ventana muy chica), los nombres, el ping y los espectadores van sobre el juego como antes, sin la sección Team ni el historial de la pelea propia; al ver una repetición, el historial sí aparece sobre el juego. Los menús, el daño del combo (siempre visible, es parte del juego) y los avisos grandes siguen sobre el juego. Arrastrar el borde de la ventana la cambia a mano sin tocar el ajuste. **System → Scale → 1x** usa 640 × 480 internos. Los cambios de escala se aplican al próximo inicio.

## Importar un perfil anterior

Para recuperar guardados de Flycast, pon **kofxi.zip.nvmem** y **kofxi.zip.nvmem2** junto a tu kofxi.zip o en **nvram/** antes del primer arranque. Para el **.nvmem2** hace falta también la BIOS **awbios.zip** (o **bios0.ic23**) en esa misma carpeta. Un perfil que ya exista en **saves/** no se toca.
