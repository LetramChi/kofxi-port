# Fase 8 de Windows · pruebas del menú y del arranque directo

Se probó el ejecutable PE x86-64 de Windows con Wine en una máquina virtual x86-64, SDL3 y Vulkan con llvmpipe. Se hicieron también pruebas nativas en Linux del mismo código de menú y de revancha. La comprobación de escritorio utilizó un programa que abre el EXE como lo haría un frontend. Quedan por probar el gabinete físico y su frontend concreto.

| Prueba | Resultado |
|---|---|
| Doble clic o frontend | Se abrió el EXE sin argumentos desde otro directorio de trabajo. La ruta de instalación contenía un espacio. El proceso encontró data, config y saves y mostró la ventana del juego. Cerrar la ventana devolvió código 0. |
| Consola oculta y visible | Con mostrar_consola en false, un proceso independiente encontró la ventana del juego y comprobó que carecía de consola. Con true, encontró el juego y se conectó a su consola mediante AttachConsole. |
| Teclado F2 | Se enviaron teclas de Windows para abrir F2 en el juego, pasar a CHEATS, activar REVANCHA SIN FICHA y cerrar el menú. El juego escribió cheat_rematch_free_play en true en el TOML. |
| Teclado F1 | Se abrió F1, se cambió la zona muerta y se cerró el menú. Se guardaron ambas asignaciones de teclado y de mando en el mismo TOML. La zona muerta resultante fue 25 %. |
| Overlay y mandos | Una prueba de Windows leyó el TOML, alternó ventana y pantalla completa a 1280 × 720 y verificó los píxeles del PNG con alfa 0, 128 y 255. Pasaron F8, Alt+Enter y las combinaciones de dos mandos SDL virtuales. |
| Archivos de partida | En saves quedaron console.bin y aw_bios_flash.bin. El informe de sesión se escribió en logs/last_session.log. |
| Instalación incompleta | Con un chip ausente, el EXE devolvió código 2 e identificó el archivo y el comando de preparación. |
| Versus en el EXE de Windows | Los dos equipos terminaron la selección y jugaron 300 cuadros. La vida de Adelheid pasó de 112 a 53. El informe registró cero destinos de llamada sin traducir. |
| Revancha sobre un combate 2P en Linux | Con cero créditos y la opción encendida, A concedió la revancha y B abrió la selección del orden. Con la opción apagada y cero créditos se aplicó continuar. Con un crédito de prueba y la opción apagada se aceptó A. Cada escenario completó 2400 cuadros de pelea. |
| Persistencia y navegación | Cuatro casos de navegación con 42 comprobaciones. La prueba de lectura y escritura del TOML conservó comentarios, las direcciones del juego, los dos jugadores y el estado del overlay. Un TOML dañado se conservó íntegro. |
| Importación y preparación | Los ocho chips se prepararon desde la ROM. Se importaron las dos memorias, el overlay y los ajustes de Fase 7. El payload preparado coincidió con el importado. Repetir la importación conservó los archivos coincidentes y se detectó un destino con ajustes propios. |
| Fuentes | Una segunda compilación desde un árbol limpio completó los 158 pasos de Ninja y enlazó el destino Windows. |

La comprobación de las opciones de consola usa exactamente el ejecutable que figura en el ZIP. Su SHA-256 es **fa47f38b25cfcb8a3ca6d86587adeebfa689121c0fae966407a5eda0f8c7de48**.

## Reproducción

Prepara un perfil en un directorio separado con Prepare_KOF_XI.cmd o Import_Phase7.cmd. Abre bin/kofxi_boot.exe sin argumentos desde otra carpeta. Alterna mostrar_consola en config/kofxi.toml entre dos ejecuciones. Usa F2 y F1, cierra el juego y verifica allí los cambios. El diagnóstico de combate se ejecuta con Python 3 y diagnostics/verify_versus.py --sin-ventana --con-golpes con las dos memorias del perfil desbloqueado.

Las pruebas nativas de navegación y TOML corresponden a los destinos kofxi_system_menu_tests y kofxi_portable_profile_tests. Para el caso de revancha se usó recomp/scenarios/rematch-menu-votes.toml, un perfil con cheat_rematch activo y el valor de prueba de créditos del runtime. La variante B reemplaza el pulso LP de P2 en el cuadro 1000 por LK. Este cambio de interfaz no modifica la clasificación de funciones SH-4 ni los hitos de fidelidad global del plan.
