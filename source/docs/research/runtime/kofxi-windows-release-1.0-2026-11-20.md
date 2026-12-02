# Distribución de KOF XI 1.0 para Windows x64

Esta entrega adopta la Fase 8.3 como base del port. El archivo de jugadores incluye el ejecutable en la raíz, sus tres DLL, el TOML inicial, el preparador, los avisos de licencia y la plantilla de marco. Las fuentes y los resultados históricos se entregan en KOF_XI_v1.0_Sources.zip.

## Identidad del ejecutable

Se reutilizaron los objetos C y C++ verificados en la Fase 8.3. CMake compiló un recurso de versión con LLVM-MinGW y se enlazó el ejecutable con él. Las secciones de instrucciones, datos de solo lectura, datos inicializados, excepciones y almacenamiento por hilo coinciden en contenido y dirección virtual. La lista de DLL importadas también coincide. Las API de versión de Windows devolvieron 1.0.0.0 para archivo y producto y el texto de producto 1.0.

| Archivo o sección | SHA-256 |
|---|---|
| EXE de Windows 1.0 | 24be84062e0b3616b58f554bf1b68dc2cf7dc970160ec3223b9a22214ccdb0ca |
| EXE de Fase 8.3 | d1b2029af076f5b1ea44a3d9f0493b35c8cec30374eb2de910a1a9893c3fe56a |
| Sección .text en ambos archivos | fc20f1b18ec6f58bac7f62cafbdcfc3554a834fd844560018821a294851b6fc9 |

## Preparación e instalación mínima

En una copia limpia con el TOML de fábrica y una ROM local se ejecutó el preparador con Python. Verificó los ocho chips. El SHA-256 de cada .dec coincidió con tools/chips.json y el programa extraído coincidió byte por byte con el usado para probar el EXE. El TOML conservó sus bytes y no se importaron guardados. El archivo prepared.flag es una marca de preparación.

En Wine x64 con Vulkan por software se abrió el EXE de Windows sin argumentos y con un directorio de trabajo externo. La instalación de prueba contenía kofxi_boot.exe, SDL3.dll, libc++.dll, libunwind.dll, config/kofxi.toml, config/extracted/kofxi_payload.bin y los ocho .dec en data. Partió sin logs, saves, overlays, preparador, fuentes, prepared.flag, ROM en ZIP ni NVRAM previa.

La primera sesión creó logs y saves, abrió la ventana del juego y se cerró normalmente después de 43 cuadros. En saves aparecieron console.bin y aw_bios_flash.bin, ambos de 131.072 bytes. El segundo arranque recuperó el perfil local y alcanzó 360 cuadros. Se obtuvo una captura de la imagen presentada de 960 × 720. En la segunda ejecución, Vulkan por software registró una espera de GPU superior a un segundo. El proceso continuó hasta el cuadro 360 y produjo la captura.

Se probó por separado un arranque sin el programa extraído y otro sin el octavo chip. En ambos casos, el EXE señaló el archivo ausente y terminó con un código de error. Se comprobó la integridad CRC de ambos ZIP. Las pruebas de esta entrega cubren instalación y arranque. Las mediciones de rendimiento previas, con su entorno y los equipos pendientes, se documentan en [el informe de la Fase 8.3](kofxi-windows-display-vram-2026-11-20.md).

## Repetir la prueba

1. Extrae el ZIP de jugadores en un directorio con permisos de escritura. Prepara una copia local del cartucho con Prepare_KOF_XI.cmd.
2. En otra carpeta copia el EXE, las tres DLL, el TOML, el programa extraído y los ocho .dec. Abre el ejecutable desde otro directorio de trabajo con los argumentos vacíos.
3. Cierra la ventana. Comprueba la creación del perfil y del informe de sesión. Abre el juego una segunda vez.
4. Para comprobar los diagnósticos, usa una copia de prueba y aparta un archivo preparado cada vez. Revisa el informe de arranque y restaura el archivo antes del siguiente caso.
