# Referencia independiente con Flycast Dojo 6.46

## Instalación identificada

La ruta entregada por el usuario contiene Dojo 6.46, ROM de KOF XI, BIOS
Atomiswave y estados guardados. Identidad del ejecutable y archivos relevantes
en [el informe de rendimiento](sq-window-performance-2026-10-22.md).
No se modifican config, entradas, saves ni estados de Fightcade.

## Vía de captura encontrada

El [código Lua del tag dojo-6.46](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/lua/lua.cpp)
registra callbacks de vblank, lectura de memoria y lectura/inyección de botones.
La función de número de frame devuelve `dojo.FrameNumber`, no un contador
genérico de ciclos SH-4: su relación con vblank debe medirse. La API registrada
no expone directamente registros CPU ni IRQ. Esto permite preparar una captura
de dominio; no basta para cerrar EQ-01.

En Windows, [setupPath](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/windows/winmain.cpp)
ubica config junto al ejecutable y datos en su subdirectorio `data`. Por eso
hay que copiar el ejecutable: cambiar solamente el directorio de trabajo no
aísla los saves. El [parser CLI](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/cfg/cl.cpp)
acepta ROM y valores virtuales de config, pero no presenta una opción de
ejecución determinista con los inputs JSON del recompilado.

## Preparación reproducible

`scripts/prepare_flycast_reference.py --installation RUTA --out DIRECTORIO_NUEVO`
copia ejecutable, DLL, ROM y BIOS; comprueba hashes y crea config nuevo. No copia
config privada ni estados y no inicia procesos. El probe Lua preparado observa
300 vblanks sin escribir inputs ni memoria guest y solicita salir.

Pendientes para aceptar la referencia:

1. Ejecutar el probe aislado y comprobar carga de Lua en el binario distribuido,
   continuidad de callbacks y relación con `dojo.FrameNumber`.
2. Establecer correspondencia de bits de botones, orden de lectura/input y
   arranque reproducible (RTC, flash y BIOS), antes de convertir el replay.
3. Capturar CPU/IRQ en la misma ancla mediante una interfaz adicional o una
   compilación instrumentada de Flycast. El oracle del submódulo actual prueba
   hojas de instrucciones, no sustituye una ejecución completa del juego.
4. Comparar RAM y estado por anclas y analizar la primera divergencia. Estados
   guardados previos y capturas manuales no establecen igualdad de inputs.

## Resultado de los probes ejecutados

Se prepararon y ejecutaron dos copias independientes con flash nueva, sin
estados guardados ni entradas inyectadas. Ambas salieron normalmente mediante
Lua, sin timeout: 300 y 1800 callbacks consecutivos. En el probe corto el
contador API permanece en 1 durante el arranque. En el largo hay 490 pasos sin
incremento; termina en 1310 frente a 1800 vblanks observados. No se debe usar
directamente como índice equivalente al frame del recompilado, aunque después
del arranque sí avanza.

En el largo aparece la firma `MUTE` de la imagen original en la muestra 480.
La escena pasa de 0 a 7 en 521, a `0x00070002` en 1139 y a `0x00020004` en
1142. Esto confirma que se cargó y ejecutó código del juego y que se puede
observar desde Lua. No establece que los estados iniciales coincidan con el
replay del recompilado. El propio contador de callbacks debe conservarse junto
al contador API y una ancla semántica del arranque.

Evidencia: [probes, hashes y transiciones](flycast-dojo-probes-2026-10-22.json).
Los logs completos y copias privadas están en `artifacts/flycast-ref/dojo646-isolated-01`
y `dojo646-isolated-02`. La configuración de red y la integración automática
del firewall se desactivaron en las copias. No se modificó Fightcade.

Quedan pendientes la entrada controlada por vblank, su orden respecto al
muestreo de botones, arranque equivalente y acceso a CPU/IRQ. El probe no
constituye evidencia de equivalencia ni de decompilación completa.

## Entrada controlada y selección automática

Los probes posteriores fijan `SOCDResolution=2` y desactivan corrección diagonal
en las copias, para igualar la neutralización de direcciones opuestas del
recompilado. El [código de Dojo 6.46](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/hw/maple/maple_devs.cpp)
permite distintas políticas; su [configuración por defecto](https://github.com/blueminder/flycast-dojo/blob/dojo-6.46/core/cfg/option.cpp)
no debe suponerse idéntica. El corpus grabado de 3651 frames no contiene pares
de direcciones opuestas: [censo](eq01-input-profile-2026-10-22.json).

Se ejecutaron cinco probes aislados, todos con salida normal:

| Probe | Entrada | Resultado |
|---|---|---|
| Control, 1800 vblanks | Ninguna | Sigue en escena `0x00020004` |
| Start, 1800 | Máscara `0x8`, callbacks 1200–1209 | Misma cadena de escenas que el control |
| Crédito y Start, 1800 | `0x800` en 1160–1169; Start en 1200–1209 | Escena `0x0201` en 1169, `0x0300` en 1207 |
| Crédito y Start, 3600 | Igual | Entra en `0x0301` en 3489; todavía fase 1 al terminar |
| Selección automática, máximo 4800 | Igual; salida al detectar escena `0x0301` y fase 17 | Detecta el estado en 3603 y sale normalmente |

Los logs verifican exactamente los diez callbacks de cada pulso y su liberación.
La prueba larga inicial terminaba tres callbacks antes del estado buscado; la
salida por condición evita depender de una duración adivinada. No se requirió
una partida manual nueva. El control muestra que no bastaba con pulsar Start
sin crédito en ese arranque fresco.

Esto confirma consumo de entrada y un ancla semántica reproducible. No demuestra
la fase exacta de polling del mando frente a IRQ ni reproduce aún los inputs
del corpus del recompilado. Ese corpus pulsa A durante `0x0300` para avanzar
el intro; estos probes no lo hacen. No se deduce un error de ciclos de sus
duraciones distintas. RTC, flash, arranque y estado completo de dispositivos
siguen pendientes de alineación.

Reproducir preparación: `scripts/prepare_flycast_reference.py --installation RUTA
--out DIRECTORIO_NUEVO --probe-frames 4800 --start-pulse-at 1200
--coin-pulse-mask 0x800 --stop-at-selection`. El script prepara y registra hashes;
no inicia el emulador. Evidencia: [probes, configuración y transiciones](eq01-original-input-probes-2026-10-22.json).

## Identidad de bytes frente a un volcado original

Se comparó `ax3201p01.fmem1.dec`, base `0x8C00FF00`, contra el volcado original
conservado `session1/ram-001665-010220103.bin`. En las **420867 direcciones** que
el traductor presenta como instrucciones decodificadas, coinciden los dos bytes
de cada palabra. La lista procede del propio traductor, no de un segundo decoder;
puede incluir datos interpretados como código y no representa cobertura ejecutada.

El conjunto completo de comentarios contiene 420976 direcciones y **no coincide
totalmente**: en `0x8C116780` hay `0000` en la imagen y `2020` en RAM. El cuerpo
generado para esa dirección solo emite `.word 0x0000` y `unimplemented`; no aparece
como función en el manifiesto Ghidra. Se conserva el fallo global y se informa
por separado el subconjunto decodificado, sin borrar la diferencia ni promover
ese destino a función válida. El vecindario era cero en ROM y contiene valores
escritos en RAM; su consumidor sigue sin identificar.

La comprobación aporta identidad de bytes en las direcciones medidas, no
equivalencia de instrucciones, funciones C, estado inicial ni IRQ. No aumenta
los conteos de decompilación o funciones comparadas. Reproducción mediante
`scripts/compare_guest_code_snapshot.py`; [resultado y hashes](eq01-original-code-identity-2026-10-22.json).
