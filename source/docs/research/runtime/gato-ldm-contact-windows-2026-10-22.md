# Gato: encadenamiento natural con contacto en Windows

## Resultado

La corrida `artifacts/versus/gato-contact-windows/guest-01` completó 360 frames
de pelea con `KOFXI_C_FUNCS=none`, MSVC Release y la build con renderer habilitado
ejecutada en headless. `ready` en frame 6089; no hubo errores del escenario.
Binario SHA-256:
`58660bea7bf890cb7b701131e0f836771950cddcaa7aae76386cd1da0b4fee8c`.

| Frame de pelea | Acción P1 | Salud P2 | Medidor P1 |
|---:|---:|---:|---:|
| 108 | 210 | 112 | 336 |
| 130 | 211 | 94 | 112 |
| 162 | 212 | 77 | 112 |
| 254 | 0 | 46 | 112 |

El escenario acerca P1 manteniendo `right` entre frames 20 y 45, carga el
medidor en 95 y envía `dp+E` repetidamente desde 100, cada 20 frames hasta 220.
Los comandos se solapan con distintas fases; las muestras no identifican por
sí solas cuál pulso se consumió para cada transición. El daño y las acciones
observadas acreditan contacto y encadenamiento natural hasta 212.

## Qué cambia para A03F

La acción 213 no aparece en ninguna muestra. El contacto permite avanzar
respecto de los intentos anteriores que solo alcanzaban 210; todavía no prueba
que 213 sea una cuarta etapa ni que deba aparecer con otros intervalos.
Antes de seguir barriendo timing, revisar las referencias y condiciones de
entrada de 213: la secuencia observada de tres acciones ya llega a 212.
El diferencial de A03F (rama de llamada) permanece abierto. No se ejecutó
una variante con override C ni se compararon dumps de RAM en este experimento.
Tampoco hay nueva evidencia de A061.

## Reproducir

Escenario versionado: `recomp/scenarios/gato-ldm-contact-chain.toml`.
Desde PowerShell en la raíz, con un directorio de salida nuevo:

```powershell
$env:KOFXI_C_FUNCS = 'none'
& .\tools\window-sdk\python312\python.exe .\scripts\run_recomp_versus.py --headless --binary .\build\recomp-win-window\games\kofxi\kofxi_boot.exe --scenario .\recomp\scenarios\gato-ldm-contact-chain.toml --out .\artifacts\versus\gato-contact-retry
```

La build ahora copia SDL3.dll junto a los ejecutables de boot y captura. Esta
corrida arrancó sin añadir SDL3 al PATH, confirmando que el loader encuentra la
dependencia. La ejecución headless no valida la presentación de la ventana.

## Control con los mismos pulsos, sin acercamiento

`artifacts/versus/gato-contact-windows/guest-no-approach-01` usa el mismo binario,
seed, medidor y pulsos `dp+E`; solo omite `right` en frames 20..45. Completó
360 frames sin errores, ready 6089. Escenario versionado:
`recomp/scenarios/gato-ldm-no-approach-control.toml`.

210 comienza igualmente en 108, pero vuelve a 0 en 138, sin 211/212.
La salud P2 permanece en 112 durante ese tramo. Los pulsos posteriores producen
160 en frames 149 y 209; el primero de esos normales sí causa daño (salud 93).
El daño final de la corrida no demuestra que el LDM conectó: hay que revisar
la acción y la salud durante 108..138.

El control respalda que, para estos pulsos, el acercamiento/contacto inicial
permite encadenar. No prueba necesidad de contacto para toda entrada posible
ni identifica el frame en que se consume cada comando. 213 no aparece en
ninguna de las dos corridas.
