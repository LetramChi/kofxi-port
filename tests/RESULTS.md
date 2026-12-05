# KOF XI Fase 9.10 · Resultados

## Fase 9.10: ventana 16:9, paneles laterales, historial de botones y espectadores (beta)

LC con RTX 3070 Ti (Asus, pantalla 2560 × 1440) y un portátil con Iris Xe (Acer, pantalla 3:2 de 2256 × 1504, con batería), sin red y en red local.

| Prueba | Resultado |
|---|---|
| Ventana 16:9 y 4:3 | System → Window cambia entre las dos en ventana y en pantalla completa. 16:9 abre en 1280 × 720 con el marco a los lados; 4:3 queda sin marco. |
| Paneles laterales | Con 16:9 sobre el marco y con 4:3 en pantalla completa sobre las franjas negras. Nombres, victorias, ping, equipos e historial correctos en el Asus. En la pantalla 3:2 del Acer las franjas son más angostas (unos 125 px por lado) y el texto sale en el tamaño menor, como se esperaba. |
| Info Panels | Cada sección se enciende y apaga sola; F7 recorre OFF / NAME / NAME + SCORE; P2 NAME con teclado y con mando. Con todo apagado queda solo el arte. |
| Líder del equipo | La insignia L verde marca al líder de cada lado (por ejemplo Benimaru y Maxima), igual que la barra verde del juego, también después de un KO. |
| Historial de botones sin red | Contra otra persona en los dos lados; contra la CPU, solo el lado humano. Se borra al reiniciar el juego. |
| Reinicio desde el menú | Con RUN-AHEAD activo, Reset Game ya no cierra el juego (el estado guardado de la sesión anterior quedaba apuntando a memoria liberada). Esto también afectaba a la 9.9.1. |
| Costo de los paneles | Dibujar: 0,5–1,1 ms por cuadro en el Asus. La capa de texto se sube a la GPU solo cuando cambia (301 veces en 11 minutos). En ventana 4:3 no se dibuja el historial de la pelea propia. |
| Partida en red local | Asus anfitrión y Acer invitado, retraso 2 (automático), ping 31–32 ms, 36 753 cuadros, cuatro peleas: 307 resúmenes sin diferencias en los dos PCs, 12 y 5 rollbacks (máximo 4 cuadros). Hubo un corte de red de 4,1–4,2 s, el mismo en los dos PCs; el juego esperó y siguió sincronizado. |
| Acer con batería | En algunos tramos de 30 s, hasta un 31 % de los cuadros llegó un poco tarde (17–18 ms) por esperar a la GPU Intel al presentar; ni la emulación ni los paneles pesan (el Acer jugaba en ventana 4:3, sin paneles). Es el ahorro de energía de Windows con batería. |
| Pruebas automáticas | Menú: 26 casos, 388 comprobaciones (WINDOW, INFO PANELS, P2 NAME y tamaños de pantalla de 640 × 480 a 3840 × 2160). Simulación de repeticiones con el líder del equipo. Espectador: estado igual y 1772 cuadros sin diferencias. Actualización: igual que en la 9.9.1. |

**Espectadores (beta).** Mirar en red local se probó en las versiones de prueba. Por internet, la última versión (descarga del estado que se frena si sube el ping de la partida) todavía no se prueba entre casas distintas. El servidor de partidas ya está publicado con lo necesario y sigue funcionando con la 9.9.1.

**Pendiente.** Probar espectadores por internet. Marcador sin red (NAME + SCORE). Historial de botones de la pelea propia en red. Salas. Run-ahead 2. Relé para redes que bloquean la conexión directa (postergado).

SHA-256 del EXE distribuido: **ba790c18b9cd12ef46261974e47c1255bfce712bb153e8b5ed752855e1af059e**.


## Fase 9.9.1: actualización automática, verificación de repeticiones y detalles de uso

LC con RTX 3070 Ti (Asus) y un portátil con Iris Xe (Acer), sin red y por internet (Santiago–Santiago, dos conexiones distintas).

| Prueba (versión final) | Resultado |
|---|---|
| Actualización automática | Con un pre-release de prueba (v9.9.2-test) en este repositorio, F2 mostró UPDATE GAME en los dos PCs. Descargó el kit, comprobó el SHA-256 con el `SHA256.txt` del release, reemplazó solo los 3 archivos distintos (`kofxi_boot.exe`, `README.md`, `RESULTS.md`), se relanzó solo y al abrir borró los `.old`. Controles, opciones y partidas guardadas quedaron igual. |
| Verificación de repeticiones | `Verificar_Repeticiones.cmd` reprodujo todas las repeticiones guardadas (en red, versus y contra la CPU, de los dos PCs y de la 9.9): todas IGUAL. En la simulación, una entrada alterada a propósito sale como PROBLEMA y el código de salida es 1. |
| Tirón al empezar la pelea | Guardar el estado para la repetición bajó de unos 50 ms a 2–4,5 ms (memoria preparada de antemano). |
| YOUR INPUT DELAY en plena pelea | Por internet: el invitado bajó 3 → 2 → 1 y el anfitrión subió y bajó 3 → 4 → 3 → 2, durante la misma pelea. Sin desincronizar. |
| Mando desconectado en plena pelea | El juego siguió sin problemas, y al reconectarlo el mando volvió a responder sin tocar el menú. Desde esta versión el registro anota cada mando conectado o desconectado. |
| Partida por internet | Ping 84–87 ms, retraso 3, 15 762 cuadros: las huellas por cuadro y las entradas de los dos PCs son idénticas; 132 y 137 resúmenes sin diferencias. Hubo un corte de red de 4,3 s (los dos PCs dejaron de recibir al mismo tiempo): el juego esperó y siguió sincronizado. |
| BOARD TEST | F2 → System → BOARD TEST (pide confirmar) abre el menú de la placa; se recorre y se sale con la palanca, los botones o el teclado. |
| TEST y SERVICE sin asignar | Con la configuración de fábrica aparecen como `--` en CONTROLLERS. Las instalaciones existentes conservan sus teclas. |
| Esc dos veces | La primera pulsación muestra el aviso; la segunda, dentro de 2 s, cierra el juego. |
| Menú en inglés | Todos los textos de la sala y de los errores de red en pantalla están en inglés (el registro sigue en español). Sin internet, el aviso ahora pide revisar la conexión de ese PC. |
| Pruebas automáticas | Menú: 17 casos, 132 comprobaciones (REPLAYS, BOARD TEST, UPDATE). Actualización: lectura del release, SHA-256 equivocado, instalación sobre un kit falso, carpetas que no se tocan y limpieza. Simulación de repeticiones con el orden de GekkoNet y modo verificación. |

**Errores encontrados y corregidos.** Con un nombre de versión largo (9.9.2-TEST) la fila de actualización se encimaba con el texto de la derecha; ahora dice UPDATE GAME con la versión a la derecha, y los errores largos se parten en varias líneas.

**Pendiente.** Run-ahead 2. Relé para redes que bloquean la conexión directa (postergado).

SHA-256 del EXE distribuido: **810bff3900ceed4f0366c0dc192bd4dc42db2b8b5bca9a52eebac86ee1724697**.

## Fase 9.9: repeticiones y todos los personajes en red

LC con RTX 3070 Ti (Asus) y un portátil con Iris Xe (Acer), sin red, en red local y por internet (Santiago–Santiago, dos conexiones distintas).

| Prueba (versión final) | Resultado |
|---|---|
| Repeticiones sin red | Cada pelea contra la CPU se grabó sola (4,2–5,9 MB; el estado comprimido queda en 16–22 %). Reproducidas enteras, iguales a lo jugado cuadro por cuadro, y de vuelta al juego donde estaba. Una pelea con ALL BOSSES (4812 cuadros) también. |
| Controles de la repetición | Pausa, cuadro a cuadro, x2/x4 y "siguiente round" (para justo al empezar el round). Al terminar o al salir se vuelve a la lista con la misma elegida. El historial de botones va centrado bajo el DMG del combo. |
| Repeticiones en red local | Dos peleas (5493 y 5348 cuadros): los archivos del Asus y del Acer traen exactamente las mismas entradas y resúmenes, y coinciden con el registro de la sesión. Sincronía: 124 y 134 resúmenes, sin diferencias. |
| Partida por internet | Retraso 3, ping 93–118 ms, 25 500 cuadros, 1 y 22 rollbacks, 213 y 214 resúmenes sin diferencias. Dos peleas versus y una contra la CPU, grabadas en los dos PCs. |
| Todos los personajes en red | Con los trucos apagados (en red siempre lo están), el invitado eligió a Shion y Jyazu y el anfitrión a Magaki. |
| Repetición en red reproducida | La segunda pelea por internet (7430 cuadros) se vio entera sin separarse, dos veces. |
| SAVE REPLAYS | Con ON se guardó la pelea en red; con OFF, en el otro PC, no se guardó nada. |
| Nombres en red | Siempre arriba, bajo CHALLENGER, en todas las pantallas; F7 los oculta. |
| Pruebas automáticas | Menú: 15 casos, 122 comprobaciones (página REPLAYS, SAVE REPLAYS y vuelta a la lista). Simulación de repeticiones sin red y en red con el orden de GekkoNet, incluida una entrada alterada a propósito: el aviso aparece en el cuadro siguiente. |

**Errores encontrados y corregidos.** Las repeticiones en red mostraban "OUT OF SYNC FROM 0:00" aunque se reproducían bien: GekkoNet guarda cada cuadro después de jugarlo y la comprobación comparaba con la huella del cuadro siguiente. Las grabadas antes del arreglo sirven igual. El registro contaba como tirones el avance rápido de x2/x4 y "siguiente round"; ya no.

**Pendiente.** Guardar el estado al empezar cada pelea sin red cuesta un tirón de unos 50 ms. Prueba en red del retraso por jugador durante la partida. Run-ahead 2. Relé para redes que bloquean la conexión directa.

SHA-256 del EXE distribuido: **38af22078cfcc4723606230d503f8c50926e1159de3559032ffb16baf25f30e5**.

## Fase 9.8: preparación sin Python, remapeo rápido, código ordenado y arreglos

LC con RTX 3070 Ti (2560 x 1440 al 150 %), sin red, en una carpeta nueva desde el kit.

| Prueba (versión final) | Resultado |
|---|---|
| Preparación desde kofxi.zip (sin Python) | El EXE pidió el archivo, verificó los 8 chips con sus SHA-256 y arrancó solo: **2,4 s**. Importó console.bin y aw_bios_flash.bin de Flycast. Con un ZIP que no es la ROM avisa, no escribe nada y deja elegir otro. El descifrado C++ coincide byte a byte con el preparador anterior (pruebas con chips sintéticos). |
| config/kofxi.toml borrado | Se vuelve a crear con los valores de fábrica y el juego arranca. |
| Remapeo rápido desde CONTROLLERS | Los 7 botones (A–E, Start, Coin) asignados al mando y guardados en una pasada. DEVICE parte en el mando conectado. |
| Botón al cerrar el menú | Ya no llega al juego (antes podía elegir un personaje al salir de F2). |
| Aviso de versión | "esta 9.8, ultima publicada 9.7": consulta correcta a GitHub, sin aviso porque no hay una más nueva. |
| Run-ahead 1 | Antes, en transiciones y entre rounds la imagen se congelaba 250–470 ms (el juego seguía a 1,00X). Ahora se muestran los cuadros normales en esos momentos: en una sesión de 5 min, 0 congelamientos y 846 cuadros mostrados así. Quedan tirones sueltos de 50–75 ms. |
| Run-ahead 2 | 6 a 13 tirones de 70–374 ms por sesión, en las cargas entre rounds, con cortes de audio en los mismos cuadros. **Desactivado en 9.8** hasta corregirlo. |
| Pipelines de Vulkan | Con la caché en cache/: 0–3 pipelines nuevas por sesión, 0 tirones atribuidos a pipelines. |
| Pruebas automáticas del menú | 15 casos, 107 comprobaciones sin errores. Al ponerlas al día aparecieron dos errores, ya corregidos: con el mando no se podían escribir las letras del código de partida, y al cambiar MODE el cursor saltaba a NAME. |

**Errores encontrados y corregidos.** El config/kofxi.toml del kit 9.7 traía STAGE = 00 CAMBODIA y VS LIMIT = NONE (quedó guardado de una prueba); en 9.8 vienen en AUTO. Quien ya tenga la 9.7 puede ponerlos en AUTO en F2 → Cheats.

**Pendiente.** Una vez el juego quedó en "No responde" al pasar a ventana con run-ahead y PRESENT IMMEDIATE; no se repitió. Desde 9.8, si el juego deja de avanzar 5 s, startup.log anota dónde quedó (líneas "bloqueo:"). Prueba en red del retraso por jugador durante la partida. Run-ahead 2. Relé para redes que bloquean la conexión directa.

SHA-256 del EXE distribuido: **b841d9ee0169706e77258c47beea5390fd16ba1f92561215d27eb4788eb1afcf**.

## Fase 9.7: juego por internet sin VPN

LC con RTX 3070 Ti en la conexión de la casa (anfitrión) y Acer con Iris Xe conectado por el punto de acceso de un celular (invitado): dos redes y dos IP públicas distintas, sin abrir puertos.

| Prueba (versión final) | Resultado |
|---|---|
| Tipo de NAT (STUN, Cloudflare y Google) | Los dos lados con el mismo puerto visto por ambos servidores: NAT compatible con conexión directa. El router de la casa asigna al juego otro puerto público (no el 7000). |
| Encuentro por código | El anfitrión publicó 3 direcciones (red local, IPv4 pública e IPv6). El invitado las recibió y la conexión quedó abierta en 2,1 s por la IPv4 pública; 3,1 s desde CONNECT hasta empezar. La red del celular no tenía IPv6. |
| Sesión de 8 minutos, 3 peleas | Ping 77 ms (anfitrión) / 87 ms (invitado), variación 13 ms; retraso 3 elegido por AUTO; 8 y 12 rollbacks en 27.345 cuadros (máximo 6); 228 comprobaciones de sincronía sin diferencias; 0 avisos de conexión inestable; 0 cortes de audio en los dos PCs. |

**Pendiente.** Relé para las conexiones donde los dos routers bloquean el camino directo. Probar IPv6 con dos redes que la tengan. Revancha rápida como regla del anfitrión. Texto nítido a la resolución de la ventana.

SHA-256 del EXE distribuido: **93169424a3db928ff24e448c92056b74284d8f33d24300bf76d146b092c3ca0d**.

## Fase 9.6: lag interno del juego, run-ahead sin red y dibujo sin esperar a la GPU

Mismos equipos (LC con RTX 3070 Ti, Acer con Iris Xe), sin red.

| Prueba (versión final) | Resultado |
|---|---|
| Lag interno (KOFXI_LAGTEST=1, 315 golpes LP/LK/HP/HK/E) | El juego lee el mando en el primer cuadro posible en todos los golpes. En el 79 % de los golpes con respuesta, dibuja el cambio 2 cuadros después de leerlo (el 3 % lo dibuja 1 cuadro después). La placa lo muestra un cuadro más tarde (doble búfer); este port muestra cada dibujo de inmediato. |
| Trabajo por cuadro sin run-ahead | LC 7,3 → 5,7 ms y Acer 4,6 ms tras quitar la espera a la GPU (antes cada dibujo esperaba ~2,3 ms). |
| Run-ahead 1 | LC 9,4–9,9 ms, Acer 5,8–10,3 ms por cuadro; sin bajadas automáticas. |
| Run-ahead 2 | LC 11,4–12,3 ms, Acer 6,8–10,6 ms por cuadro; sin bajadas automáticas. |
| Audio | LC: 0 cortes. Acer: 8 cortes breves en 5,5 min con run-ahead, en tirones sueltos de 60–230 ms. |

**Errores encontrados en las pruebas y corregidos en esta fase.**

- La primera medición partía del cuadro en que se detecta la pulsación, cuando el juego ya la había leído (64 % de mediciones sin cambio); ahora parte del cuadro anterior.
- El seguro automático contaba cuadros tarde y un solo tirón bajaba el run-ahead para siempre; ahora mide el trabajo por cuadro en ventanas de 2 s y vuelve a subir tras 30 s limpios.
- La ráfaga dibujaba dos cuadros y uno de ellos el equivocado (pensado para el doble búfer de la placa).
- La ventana pedía los píxeles en cada cuadro y la espera a la GPU solo cambiaba de lugar.

**Pendiente en esa fase.** Tirones sueltos con run-ahead en el Acer (cortes breves de audio).

SHA-256 del EXE distribuido: **5b0fd90734ee0ec5a27398ed87c4bde82d5d5797229abe875624497a901ba80d**.



## Fase 9.5: latencia, retraso 1 en LAN y audio estable en red

Mismos equipos y red (LC con RTX 3070 Ti como anfitrión, Acer con Iris Xe como invitado), rollback máximo 6. Todas las sesiones terminaron con la comprobación de sincronía sin diferencias.

| Prueba (versión final) | Resultado |
|---|---|
| Latencia del programa (control leído → imagen entregada a la pantalla) | LOW: 5–7 ms promedio en los dos PCs, sin red y en red (picos de 9–18 ms). CLASSIC (orden anterior): 16,8–17,0 ms. Unos 11 ms menos por cuadro. La GPU no acumula cuadros en cola (espera 0,0 ms). |
| Retraso AUTO en la red de la casa | Ping 5 ms → retraso 1 (antes 2): 16 ms menos. Entre 0 y 8 rollbacks por partida, de 1–2 cuadros, de 2–5 ms cada uno. |
| Alineación al inicio | La sesión parte con un PC 4–6 cuadros adelantado. Antes lo corregía alargando cuadros 8 s (674 cuadros alargados y cortes de audio en ese PC). Ahora, en 2 rondas (6 + 5 cuadros de espera), queda alineada en el cuadro 101 (1,7 s); 1 cuadro alargado en toda la partida. |
| Audio en red | 0 cortes en los dos PCs. Cola mínima durante el juego 2317–2457 muestras (~53 ms de 60). El ajuste fino de ritmo no pasó de -0,82 % y estuvo sobre 0,5 % el 0–0,4 % del tiempo. |

**Errores encontrados en las pruebas y corregidos en esta fase.**

- Cada cuadro terminado esperaba el turno del siguiente (~11 ms) antes de salir a la pantalla.
- El PC adelantado se quedaba sin audio mientras alargaba cuadros al empezar.
- Una espera única al inicio se quedaba corta o se pasaba (el desfase no cambia en la misma medida que la espera); ahora va por rondas.
- Con el ajuste de ritmo activo, SDL deja 7 muestras en la cola y nunca llega a 0: el sonido volvía sin colchón tras un tramo mudo.

**Pendiente.** Juego por internet sin VPN (servidor de encuentro, códigos de partida, conexión directa). Run-ahead sin red. Revancha rápida como regla del anfitrión. Texto nítido a la resolución de la ventana.

SHA-256 del EXE distribuido: **6493472a378e50371a931faff7fabcc62df87da7b11f79abcd896fa5ae9df941**.


## Fase 9.4: nombres, marcador, overlay y remapeo rápido

Mismos equipos y red que la 9.3 (anfitrión e invitado alternados entre el LC con RTX 3070 Ti y el Acer con Iris Xe), retraso 2 y rollback máximo 6. Todas las sesiones terminaron con la comprobación de sincronía sin diferencias.

| Prueba (versión final) | Resultado |
|---|---|
| Nombres | "SDX \| LETRAM CHI MARTEL" (23 caracteres con «\|») y "LAPTOP-VALELUZ" llegaron completos en la sala, el registro y la pantalla de los dos PCs. |
| Marcador | Sesión de 13 min: P1 1 - 2 P2, igual en los dos PCs. Las peleas contra la CPU no sumaron y las de un nuevo retador sí. |
| Indicadores en pantalla | Nombres bajo CHALLENGER en la pelea, en la fila de CREDIT(S) en selección, orden, victoria y continuar; contra la CPU el nombre del lado con puntaje baja. F7 y F10 independientes; las opciones de OVERLAY se guardan. |
| Remapeo rápido | Manteniendo START 2 s en TEST CONTROLLER, también durante la partida. |
| Sonido al llegar a la selección | Primera conexión: de 23–27 cortes a 0 (el arranque rápido ya no manda audio a pedazos). Al empezar, el PC que va adelantado puede tener 1–2 cortes breves mientras alarga cuadros para emparejarse. |

**Errores encontrados en las pruebas y corregidos en esta fase.**

- Los equipos se repetían en el registro al terminar cada pelea.
- La barra «\|» no se escribía con el teclado latinoamericano; ahora se toma el carácter que escribe Windows.
- Contra la CPU, el nombre tapaba el puntaje y "BEAT BY".
- El aviso de salida se cortaba con nombres largos.
- La línea de detalle completo tapaba la barra de poder de P2.
- El arranque rápido de la primera conexión dibujaba 1 de cada 20 cuadros y su audio llegaba a pedazos.

**Pendiente.** Revancha rápida como regla del anfitrión. Texto nítido a la resolución de la ventana. Los 1–2 cortes de audio del PC adelantado al empezar la sesión.

SHA-256 del EXE distribuido: **5b78631ea1666c98d35d47bab1db2ee13a8ca7cc6b2267641dddfe5947afe240**.


## Fases 9.1–9.3: desconexiones, conexión fácil y estado de arranque

Mismos equipos que la 9.0 (anfitrión con RTX 3070 Ti, invitado con Iris Xe), red de casa, retraso 2 y rollback máximo 6. Todas las sesiones de esta fase terminaron con la comprobación de sincronía sin diferencias.

| Prueba (versión final) | Resultado |
|---|---|
| Primera conexión (sin estado guardado) | Arranque automático hasta la selección en 6,1 s (anfitrión) y 6,9 s (invitado), con 2 créditos que los dos START dejaron en 0. Los dos PCs guardaron el mismo estado (huella 257c0e9f4c6fd521). |
| Conexiones siguientes | Estado cargado en 32–35 ms en vez del arranque; selección con 0 créditos y sin personajes elegidos. |
| Partida tras cargar el estado | 17.167 cuadros: 3 rollbacks, 0,20 s de esperas, adelanto promedio de 0,28 cuadros. |
| Reglas de arcade | El perdedor quedó como CPU, entró con COIN + START y el contador bajó de 1 a 0. |
| Desconexión y vuelta | El aviso apareció en los dos PCs; al volver a conectar, el puerto UDP 7000 quedó libre. |

**Errores encontrados en las pruebas y corregidos en esta fase.**

- Tras una desconexión, el juego relanzado heredaba el socket de GekkoNet y no podía abrir el puerto UDP 7000. Ahora el relanzamiento no hereda handles y el socket de la sala tampoco es heredable.
- El arranque metía una sola moneda (los créditos de KOF XI son comunes a los dos lados): el jugador 1 entraba solo y el reloj le elegía el equipo. Ahora entran los dos con START en el mismo cuadro y la selección empieza sin personajes elegidos.
- Las pausas del propio PC se informaban como "reconectado".
- El estado de arranque no coincidía entre PCs: copiaba punteros del proceso y bytes de relleno. Ahora los punteros se anulan, la huella ignora el relleno y la clave ya no depende de console.bin, que cambia al jugar.
- Después de cargar el estado, el juego corría sin freno: el anfitrión iba 8 cuadros adelantado y esperaba al invitado 76–80 s por sesión (parche 0107).
- El estado guardaba los créditos sobrantes de jugar offline. Fijarlos exige escribir las monedas, los créditos y la bandera de "hay crédito" del gestor de monedas del juego; con solo las copias, el juego los reponía, y con la bandera mal puesta, START no respondía.

**Pendiente.** Solo se probó en red local. Windows Defender puede marcar el EXE (sin firma) como Bearfoos.B!ml; ver el README.

SHA-256 del EXE distribuido: **7b46a4539ef59f76bda2947b7fc3c2345d1c5bc6856d4e264bdcfeae1d0becff**.

## Fase 9.0: juego en red LAN (beta)

Rollback con GekkoNet entre dos PCs de la misma red de casa. Anfitrión (jugador 1): laptop con Ryzen 9 6900HX y RTX 3070 Ti. Invitado (jugador 2): portátil con Core i5-1135G7 e Intel Iris Xe. Retraso de entrada 2 y rollback máximo 6. Cada sesión deja en logs/red las entradas confirmadas y un rastro con un hash de 1/16 de la RAM por cuadro (la parte medida rota cada cuadro); los rastros de los dos PCs se compararon cuadro a cuadro.

| Sesión | Cuadros | Rastros iguales | Comprobaciones de sincronía | Rollbacks | Ping promedio |
|---|---:|---:|---:|---:|---:|
| Con jugar_red.ps1 | 37.844 (10,5 min) | todos | 316 sin diferencias | 0 | 21–38 ms |
| Desde F2 → NETPLAY | 28.741 (8 min) | todos | 240 sin diferencias | 1 (5 cuadros, 13,7 ms) | 23–33 ms |

**Repetición.** Repetir sin red las entradas grabadas de la primera sesión dio el mismo rastro que la partida en vivo en los 4.294 cuadros repetidos: la emulación es determinista entre los dos equipos.

**Costo del rollback.** En el Iris Xe, re-simular un cuadro cuesta 2–3 ms. En una prueba automática con 3 cuadros de rollback en cada cuadro, el portátil se mantuvo en 60 fps. Durante la re-simulación el DSP de audio sigue su curso sin rebobinarse y los canales avanzan sin mezclar, para que el sonido no se repita.

**Errores encontrados en las pruebas y corregidos en esta versión.**

- Al entrar desde F2 → NETPLAY, el juego se relanzaba con la línea de órdenes del proceso anterior, incluido su --flash: cada PC cargaba su propia partida guardada en vez de la copia de la sesión, y la desincronización aparecía en el cuadro 240. Ahora el relanzamiento repite la línea de órdenes original y, en red, la flash de consola siempre sale de la carpeta de la sesión y nunca se escribe (parche 0103).
- Con el menú F2 abierto en el anfitrión (RTX 3070 Ti), el invitado bajaba a media velocidad: los menús se mezclaban con el cuadro directamente sobre memoria de la GPU. Ahora se dibujan en memoria normal; con el menú abierto 4,5 s en el anfitrión, el invitado no esperó ningún cuadro.
- La repetición de una sesión usaba las partidas guardadas propias en vez de las de la sesión.

**Pendiente.** Solo se probó en red local. Faltan el aviso grande cuando el rival se va, una pantalla de IP más clara (lista de partidas en la red, IPs recientes) y una partida guardada en la selección de personajes para no esperar el arranque.

SHA-256 del EXE distribuido: **d377e3b736ae944445cde7bd777b0c1a33bdaa338be5ec874a3fa3e2ca9037d8**.

## Fase 8.5 y anteriores


Pruebas en Windows sobre hardware real. Equipo principal: laptop con Ryzen 9 6900HX, RTX 3070 Ti Laptop (driver 32.0.16.2114), Radeon 680M integrada (driver 31.0.14084.6002) y pantalla de 165 Hz, enchufada a la corriente. Desde la 8.5 también un portátil con Core i5-1135G7 e Intel Iris Xe (driver 27.20.100.9466, pantalla de 59 Hz), probado con batería. Las corridas automáticas usan 10.000 cuadros del modo demo con monedas y pulsaciones programadas.

### Fidelidad

Cada versión se comparó con una huella de referencia: un hash de la CPU, la RAM, la VRAM y la memoria de sonido cada dos cuadros, 4.821 puntos por corrida. La versión 8.4 dio la misma huella que la referencia sin límite de velocidad y también a 60 fps con audio y vsync. La imagen dibujada fue idéntica píxel a píxel a la versión anterior en los 9.615 cuadros.

### Rendimiento

| Medida (10.000 cuadros sin límite de velocidad) | Antes de las optimizaciones | 8.4 |
|---|---:|---:|
| Tiempo total | 72–112 s | 34–49 s |
| Cuadros pesados de cambio de escena, RTX (suma) | 420 ms | 163 ms |
| Cuadros pesados de cambio de escena, Radeon 680M (suma) | 622 ms | 126 ms |
| Reservas de memoria al driver para texturas | 1.797 | 2 |

Con ritmo normal (audio y vsync), en ambas GPUs: 59,9 fps de promedio, percentil 99 de 18,3 ms y 0 cortes de audio. A 640 × 480 la Radeon 680M integrada corrió tan rápido como la RTX: el límite es la CPU.

Mejoras de esta fase: salto de la espera del juego, DSP de audio predecodificado, memoria de texturas por bloques con anillo de subida compartido, colchón de audio de 60 ms y 15 bloques del juego que corrían en el intérprete y ahora están traducidos.

### Guardado de estado

El módulo de guardado y carga de estado, base del rollback futuro, se probó rebobinando 1, 7, 60 y 300 cuadros: 47 de 47 pruebas dieron un estado idéntico byte a byte tras re-simular. Con seguimiento de escritura de Windows, guardar tarda unos 0,12 ms y cargar unos 0,2 ms. El módulo está inactivo salvo que se use.

### Sesiones de juego

Dos sesiones manuales de 29 y 57 minutos con mando, pantalla completa y overlay terminaron sin cierres. La memoria se mantuvo entre 455 y 480 MB. Salir del SYSTEM MENU de la placa (F3) reinicia el juego dentro de la misma ventana, como en la placa real. Al minimizar y restaurar la ventana se rehace la cadena de pantalla 13 veces en vez de 919.

### Fase 8.5: equipos con gráfica integrada y cambio de modo

**Intel Iris Xe (i5-1135G7, con batería).** La huella fue idéntica a la referencia. Sin límite de velocidad corrió a 1,6–2,2 veces el tiempo real; con ritmo normal, 59,78 fps de promedio en una sesión manual de 12 minutos y 0 cortes de audio fuera de los cambios de modo. Dibujar un cuadro cuesta 1,5–4 ms de los 16,7 disponibles.

**Cambio entre ventana y pantalla completa.** La pausa la pone el driver al rehacer la cadena de pantalla, no Windows (4–9 ms). Medido con 10 cambios automáticos:

| | Antes (8.4) | 8.5 |
|---|---:|---:|
| Pausa por cambio, RTX 3070 Ti (peor / promedio) | 48–62 / 29 ms | 47–57 / 28–30 ms |
| Pausa por cambio, Iris Xe (peor / promedio) | 236 / 172 ms | 165–229 / 111–129 ms |
| Cortes de audio en 10 cambios, Iris Xe | 5 | 0 |
| Cortes de audio en 10 cambios, RTX 3070 Ti | 0 | 0 |

En Intel, al entrar a pantalla completa el driver vuelve a pausar 2 o 3 cuadros después de rehacer la cadena; la 8.5 mantiene el audio en pausa limpia hasta que pasan 4 cuadros normales, en vez de dejar que se quede sin muestras.

**Ritmo.** La espera entre cuadros acumulaba el tiempo en pausa en una variable de un bloque que terminaba antes de que corriera el juego; la lambda del vblank la seguía leyendo y escribiendo en un hueco de la pila que después ocupaba el audio. No tenía efectos visibles hasta que cambió ese objeto: en una versión de prueba, el juego dejó de esperar y corrió al ritmo de la pantalla (2,7x a 165 Hz). Corregido en el parche 0097: 60,05 s de reloj por 60 s de juego en ambos equipos, y la guarda del audio intacta en todas las corridas.

**CONTROLLERS.** La página KEYBOARD solo acepta teclas y la del mando solo botones o ejes (antes guardaba lo otro, que el juego nunca leía). Supr deja una fila sin asignar y la fila vacía se conserva al guardar.

### Menú

menu.png, system.png, cheats.png y controllers.png muestran el menú de esta versión. Pasaron las pruebas del menú (kofxi_system_menu_tests): 8 casos, incluidos el orden de CONTROLLERS, desasignar con Supr, cancelar con Esc y conservar una fila vacía en el archivo.

SHA-256 del EXE de la 8.5: c97600f8c9bc60858f75fbcafde0c1c0b033c0a904b5e836ddc601362a4a273e.
