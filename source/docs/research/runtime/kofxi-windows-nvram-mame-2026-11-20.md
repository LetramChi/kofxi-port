# Atomiswave SRAM y arranque recompilado verificados el 20 de noviembre de 2026

Lote local del kit Windows x64, sobre la revisión de archivo afd247e8 y DreamRecomp 51a148c7. El alcance combina una prueba dirigida de arranque para P2 y una prueba de portabilidad del guardado para P1. Las puertas globales de ambos paquetes siguen abiertas.

## Cómo reproducirlo

Aplica el parche 0076 y recompila `kofxi_boot` con SDL3 y Vulkan. En el kit, prepara el set AX3201 y sus dos archivos NVRAM con `Preparar_KOF_XI.cmd`. Ejecuta `py -3 diagnostico/probar_desbloqueados.py` y después añade `--con-golpes` para medir el daño. El escenario usa los cinco personajes por tiempo y semilla de RTC 1. La captura independiente se repite con `py -3 diagnostico/capturar.py --mame RUTA_MAME --roms CARPETA_ROMS`.

## Evidencia

Antes del cambio el selector rechazaba a Gai en el cuadro 3120. El runtime formateaba la SRAM Atomiswave suministrada por el usuario al buscar una firma de Dreamcast. Se preserva su imagen original en la inicialización. Gai, Hayate, Silber, Adelheid y Jyazu quedaron accesibles con el mismo guardado. El escenario con dos equipos llegó al combate en el cuadro 6055 y completó 300 cuadros. Los 511 eventos JSON coincidieron, campo por campo, en Windows y Linux. El registro de la ejecución Linux con ventana también coincide. En la variante Linux con entradas de ataque, la vida de Adelheid pasó de 112 a 53.

MAME 0.289 coincidió en los nueve retornos y en la salida 0x8C05A918 en dos capturas. Cada punto compara 19 registros y 4 MiB de RAM. El comparador reproduce las 406 lecturas externas del registro y contrasta las 176 escrituras. Hay 12 lecturas de reloj. Los SHA-256 de los dos estados finales son distintos por el paso del reloj. Se comprobó el control negativo de RAM y la variante PE del comparador.

## Límite

El código usado es el traducido del juego. Este lote no cambia la clasificación de las funciones en el manifiesto. El modo gráfico se probó en Linux x64 y los binarios Windows en Wine x64 sin ventana. Falta una sesión jugada en Windows 11 físico con audio y mando, además de la matriz de aceptación de P1 y H1.
