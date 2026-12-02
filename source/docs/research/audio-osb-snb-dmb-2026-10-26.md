# Investigación de OSB, SNB, DMB y eventos UNI

Fecha: 2026-10-26. Estudio independiente; no modifica el plan maestro ni el
trabajo de R01.

## Resultado breve

- `0453_Common.OSB` es un banco SOSB v2 verificable: magic `SOSB`, 65 offsets
  válidos a cabeceras `SOSP` y payload de audio ADPCM4 según el parser existente.
  Mide 615,104 bytes y su SHA-256 es
  `dde07bf2e147edd0b58f830af7e46bde618071512816000e0b92e02ec4207663`.
- Los `.snb` no parecen contener el audio voluminoso: casi todos son tablas de
  filas de seis bytes y los ejemplares no vacíos terminan en una fila cero. En
  los 25 emparejamientos `demo` y `ST*_SE`, quitada esa fila terminadora, la
  cantidad de filas coincide exactamente con la cantidad de programas SOSB.
  Esto sustenta que el SNB está asociado al banco, pero no asigna semántica a
  sus cuatro bytes restantes ni prueba cómo el juego usa cada fila.
- `0454_Common.snb` es una excepción: 702 bytes (117 filas incluyendo cero),
  frente a 65 programas en `0453_Common.OSB`. Su relación puede incluir más de
  un banco/espacio de IDs o ser de otro tipo; no se concluye.
- Los `.dmb` tienen estructura de tabla de offsets a registros de átomos de seis
  bytes (339 y 16 entradas en los archivos presentes). La hipótesis existente es
  datos de secuencia/demo, pero no se demostró que contengan audio ni IDs de clip.
- Los UNI contienen SOSB/SOSP en secciones 13/15 para datos de sprites. En
  `0004_0000.UNI` hay 32 y 10 páginas respectivamente; sus informes existentes
  dicen expresamente que no se conoce enlace página→descriptor ni semántica de
  render runtime. Esa firma no demuestra que se trate de bancos de voz.
- Los ADX son una colección aparte (359 archivos, 80,560,696 bytes en total).
  No se halló todavía un puente estático validado desde un evento UNI a un ADX,
  OSB/SNB, ni una observación runtime de reproducción de un clip.

## Inventario reproducible

Ejecutar desde la raíz del repositorio:

```powershell
.venv\Scripts\python.exe scripts\inventory_audio_resources.py fs_extracted `
  --output artifacts\audio-research\fs-extracted-audio-inventory.json
```

La herramienta lee recursos, calcula SHA-256 en streaming y escribe el JSON
fuera de `fs_extracted`; no extrae ni cambia originales. El artefacto generado
contiene los 426 nombres, tamaños, hashes SHA-256, prefijos y hechos
estructurales limitados.

| Extensión | Archivos | Bytes totales | Ceros |
|---|---:|---:|---:|
| OSB | 26 | 2,878,688 | 0 |
| SNB | 37 | 2,046 | 10 |
| DMB | 2 | 6,228 | 0 |
| ADX | 359 | 80,560,696 | 0 |
| MLT | 2 | 800 | 0 |

Hashes útiles:

| Archivo | SHA-256 |
|---|---|
| `0453_Common.OSB` | `dde07bf2e147edd0b58f830af7e46bde618071512816000e0b92e02ec4207663` |
| `0460_demo.OSB` | `3732b36fa67afad6f96a45f4e6693f93653b0d4b9e9a88df9dc1b2c69624938d` |
| `0454_Common.snb` | `de643682b2367d302b4c68bb15acd31ed21d0272f06bc3d67ff9636df40ce8fa` |
| `0461_demo.snb` | `0c517382de30d0ca6f609be25a8d1e841a56098ef84896b4ff3594b856167413` |
| `0492_dmg_cmn.dmb` | `951adac97cd727bbb741abd9110e9b2fa1a4c48b956d9a36ca3cf7db2369ed79` |
| `0494_dmg_sys.dmb` | `fdfc9085dab5f774d5c61859ac04ce5585aa34056250dbda2cd8755b500061b8` |

El hash del inventario JSON generado en la verificación final es
`2d37a1e4fb03d4c764c7538ec04109c30f545beb29c6ddbc2b0ad0a94c34af0c`.

## SOSB/OSB: banco de muestras

La salida dirigida de `src/aica_tool.py`:

```powershell
.venv\Scripts\python.exe src\aica_tool.py osb-info fs_extracted\0453_Common.OSB
```

identifica SOSB versión 2, tamaño declarado 615,084 bytes, 65 programas; los 65
offsets apuntan a cabeceras `SOSP`. Sus direcciones de muestra recorren el
payload y el parser local los clasifica como ADPCM4. La suma de longitudes de
muestra interpretadas es 1,401,164 muestras (no duración definitiva: la tasa
de muestreo y el significado completo de todos los parámetros dependen del
driver/headers). El mismo inspector clasifica los otros 25 OSB como SOSB v2.

Los programas se guardan en páginas SOSP de 64 bytes; el área entre la tabla de
offsets y los datos muestreados contiene esas cabeceras. Hay flags distintos de
`0x0100` en varios archivos, así que no se debe asumir que cada banco usa un
único ajuste. La conversión WAV de `aica_tool.py` sirve como inspección, pero
su decodificación y tasa por defecto no constituyen prueba de la salida exacta
del hardware ni de la asignación semántica de cada programa.

El nombre `Common` por sí solo no acredita que las 65 muestras sean voice clips;
puede contener efectos u otros sonidos. No se escuchó ni etiquetó cada muestra
en este corte.

## SNB: índice/metadata candidato, significado abierto

Los SNB no vacíos tienen tamaños múltiplos de seis y una fila final de seis
ceros. En los pares con idéntico sufijo lógico:

- 16/16 bancos `demo` emparejados tienen filas no terminales = programas OSB.
- 9/9 bancos `ST*_SE` emparejados también coinciden.
- En conjunto son 25/25 coincidencias exactas.
- `0454_Common.snb` tiene 116 filas no terminales frente a 65 programas.
- Diez SNB `_V.snb` están vacíos; que sus nombres contengan `_V` no basta para
  llamarlos bancos de voces.

El primer `u16` de los SNB `demo`/`ST*_SE` es, con frecuencia, el ordinal
secuencial 0..N-1. Otros campos varían, por ejemplo `0461_demo.snb` repite
`00 00 08 05 f0 1f` en sus primeras filas, mientras `0879_ST00_SE.snb` comienza
`00 00 07 dc d3 1f`. La forma de seis bytes y el pareo por cantidad sustentan
una tabla auxiliar relacionada con los programas, no los nombres de campos ni
la prueba de que el primer word sea un sound ID reproducido.

## DMB y MLT

`scripts/report_demo_scripts.py fs_extracted` registra:

- `0492_dmg_cmn.dmb`: 339 offsets de 16 bits y 339 registros válidos. Cada
  registro se compone de átomos de seis bytes; predominan 12 y 24 bytes.
- `0494_dmg_sys.dmb`: 16 offsets y 16 registros válidos, de 6 o 12 bytes.
- Los valores frecuentes de `word0` se conservan como candidatos a
  opcode/bandera; el reporte `docs/research/demo_scripts.md` no les asigna
  semántica. Ghidra identifica `FUN_8c0bc214` como helper de carga de recursos
  MLT/SNB/OSB, no como intérprete DMB.

Los dos MLT son cabeceras SMLT v2 con entradas que nombran bancos SOSB u otros
tipos. `0660_Port00_15.mlt` mide 640 bytes y describe 19 entradas con tamaños y
offsets ROM; las secciones registradas exceden el archivo local, indicio de un
mapa de recursos externos y no de payloads embebidos completos. `0926_TestSound.mlt`
mide 160 bytes y anuncia una entrada SMSB de 96 bytes presente a partir de
`0x40`; estructura SMSB no analizada en este estudio. Es información auxiliar
para interpretar carga/bancos, no evidencia de emisión desde UNI.

## UNI y correlación con audio

El parser `src/pal_uni_parser.py` confirma firmas SOSB en secciones 13/15 y
extrae cabeceras SOSP. El censo encontró 43 UNI; 40 contienen secciones 13–16.
Los informes `docs/research/animation/uni-sprite-references.md` y
`uni-sosp-headers.md` las clasifican como ruta de recursos de sprites y dejan
sin resolver el enlace descriptor→página y la semántica runtime. En la UNI
`0004_0000`, por ejemplo, Sec13 tiene 32 páginas SOSP y Sec15 10. No son el
`.OSB` de audio sólo porque comparten la familia de contenedor/página.

La búsqueda estática no encontró ocurrencias `ADX ` en las UNI de personajes
consultadas. El runtime de recompilación muestra ejecución AICA/ARM7 y salida
WAV, y el ejecutable se ha identificado en otros estudios con CRI ADX streaming;
eso confirma infraestructura de audio general, no qué clip fue solicitado por
una animación concreta. No se halló llamada/ID de voz documentado en el mapeo
UNI inspeccionado ni trace de key-on/ADX que ate una animación, una tabla SNB y
un programa de OSB.

Por tanto, no hay afirmación de que las UNI actuales codifiquen eventos de voz.
Un evento de animación, un sonido reproducido por un golpe y una pista ADX
ambiental podrían recorrer sistemas distintos. Las referencias estáticas no
demuestran que el audio se haya emitido.

## Próximo experimento con mayor rendimiento

Antes de intentar deducir más campos por patrones, elegir una animación/evento
reproducible y observar una ejecución de referencia con:

1. carga del recurso OSB/SNB activo y el selector de banco/programa;
2. llamada de driver/request y/o estado AICA/key-on en el instante del evento;
3. clip WAV/ADX oído/capturado y correspondencia temporal con esa solicitud.

Una vez obtenido un ID observado, contrastarlo con filas SNB y programa OSB;
repetir con control negativo (misma acción sin evento o evento alterno). Si se
busca correlación de voz de personaje, `0453_Common.OSB` es candidato por
tamaño, no un resultado confirmado. Los DMB deben permanecer como secuencias
sin semántica de audio hasta identificar su consumidor y observar efecto.

## Límites y preservación

- Los originales de `fs_extracted` no se modificaron ni reempaquetaron.
- No se cambió `docs/plans/plan-maestro-decomp-port.md`, inventario de funciones,
  estado ni objetivo R01.
- Git conservaba al inicio el archivo no relacionado
  `recomp/scenarios/a029-resource-oswald-saving-shift-2000.toml`; sigue fuera de
  este estudio y no debe confundirse con sus artefactos.
- Un conteo de programas, una firma compartida, una tabla SNB pareada o un PASS
  del parser no demuestran reproducción runtime ni equivalencia de sonido.
