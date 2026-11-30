# Regiones de la ROM fuera del bootrom: qué son

Investigado el 2026-09-19 (punto 1 del cierre de la BIOS). Confianza por
afirmación: **A** alta, **M** media, **B** baja.

## Flash alta 0x10000–0x1FFFF: particiones (A)

La BIOS vive en una flash AMD de 1 Mbit con sectores de arranque arriba. La
mitad alta se usa con las mismas particiones que la flash de la Dreamcast
(flycast las modela así, `core/hw/flashrom/flashrom.h`, `GetPartitionInfo`):

| Rango | Tamaño | Partición | Uso |
|---|---|---|---|
| 0x10000–0x17FFF | 32 KB | GAME | la BIOS la borra en NOTICE |
| 0x18000–0x19FFF | 8 KB | RESERVED | la BIOS guarda el ID (64 bytes) del último cart |
| 0x1A000–0x1BFFF | 8 KB | **FACTORY, protegida** | registro de fábrica de la placa; la BIOS nunca la borra |
| 0x1C000–0x1FFFF | 16 KB | USER | la BIOS la borra en NOTICE |

- **Los 12 bytes de 0x1A000** (`01 11 03 02 07 00 16 3b 01 5f 00 00` en
  bios0, `01 11 03 03 11 00 43 17 0a 2c 00 00` en bios1) son lo único que
  difiere entre los dos volcados: son datos **de cada placa** en la partición
  FACTORY (protegida contra escritura: flycast responde "protegido" solo para
  0x1A000 en la verificación de sectores). Empiezan igual (`01 11 03`):
  probablemente fecha de grabación 2001-11-03 (M) y el resto un número de
  serie o de lote (B). La BIOS no los usa.
- **KOF XI tiene su propio driver de la flash** y lee parte de ella (A):
  `FUN_8c0fbbd8` programa un byte (AA/55/A0), `FUN_8c0fbc5e` borra un sector
  (AA/55/80/AA/55/30), `FUN_8c105354` copia un registro y lo valida. En la
  corrida de prueba leyó 0x10000–0x13FFF (primera mitad de GAME) y
  0x1C000–0x1FFFF (USER), 16 KB de cada una, desde 0x8C0FBC0C y 0x8C105392;
  no leyó RESERVED ni FACTORY y no escribió nada.
- En el camino NOTICE la BIOS borra GAME, RESERVED y USER, no FACTORY (A).

## Bloque X 0x9E1C–0xA6AB (residuo no funcional)

Hechos (A): `0x9E1C` es un pool de literales; el código SH-4 compilado empieza
en `0x9E34` (GBR=0x8C000000) e incluye un parser ISO9660 y un despachador de
syscalls en 0xA4D8. Llama funciones en RAM (0x8C000462…0x8C0010F0,
0x8CE00000) que no están en la ROM. Ni el bootrom, ni el propio Bloque X, ni
KOF XI lo referencian. El probe runtime armó las 24 entradas conocidas y
ninguna se ejecutó (`block_x_runtime.md`). Tiene `bsr` a 0x9CDC–0x9DB8, que
caen sobre la fuente y el logo. El despachador lee un literal PC-relativo en
0xA6BE que contiene basura (0xEAED): **ese código no puede funcionar en esta
posición**.

El fragmento no es exclusivo de Sammy: `bios0[0x9E34:0xA4A0]` es idéntico
byte por byte a `fpr-24363.ic48[0x69E30:0x6A49C]` (1644 bytes). En el rango
completo `0x9E34–0xA677` comparten 2110 de 2116 bytes; solo difieren seis.
Los mismos `bsr` rotos y
literales incompletos aparecen en Sega. `0xA1F4` interpreta registros de
directorio ISO9660 (campos 0x06/0x0E/0x19/0x20/0x21 y sectores de 0x800), por
lo que el núcleo es un fragmento heredado e incompleto de un loader GD-ROM.
La cola Sammy `0xA678–0xA6AB`, ausente en FPR, contiene patrones de prueba de
flash y el string `BOOTROM WRITE OK`, compatible con una utilidad de grabación.

## 0xA6AC–0xFFFF: ~22 KB sin identificar

Hechos (A):

- idénticos en bios0 y bios1; la región de datos posterior no existe en la
  BIOS de Sega (`fpr-24363`), aunque el fragmento de loader anterior sí;
- ningún literal de la BIOS ni del ejecutable de KOF XI apunta ahí;
- **nadie los lee** en runtime: arranque + 2 minutos de KOF XI con traza de
  lecturas de datos a la ROM desde cualquier pc
  (`scripts/bios/trace_bios_rom_reads.sh`; el control positivo del barrido del
  bootrom sí aparece);
- `0xA6AC–0xA6CB` es el prefijo no identificado anterior a las ventanas de
  entropía medidas;
- tres trozos medidos desde 0xA6CC por entropía: 0xA6CC–0xC6CB
  (~6.5 bits/byte), 0xC6CC–0xE6CB
  (~3.9), 0xE6CC–0xFFFF (~7.7). Tiradas de la misma palabra de 32 bits
  repetida (p. ej. `925a92a8` ×10 en 0xD010) y, desde 0xED00, cada palabra
  aparece dos veces seguidas;
- no es una imagen: renderizada como RGB565 a varios anchos da ruido (el logo
  de 0x1498 renderizado igual sí se ve).

## Clasificación de 0x9E1C–0xFFFF

La evidencia permite separar tres procedencias:

| Rango | Clasificación |
|---|---|
| 0x9E1C–0xA677 | Fragmento residual e incompleto de loader ISO9660/GD-ROM heredado por las BIOS Sammy y Sega (A) |
| 0xA678–0xA6AB | Probable residuo de prueba/programación de flash, solo en Sammy (M) |
| 0xA6AC–0xFFFF | Datos residuales sin identificar (B) |

La hipótesis de una herramienta que armó o grabó la imagen solo se aplica con
apoyo directo a la cola desde 0xA678 y posiblemente a los datos posteriores:

- `BOOTROM WRITE OK` es el mensaje de una herramienta que graba el bootrom;
- el fragmento espera correr en RAM (GBR 0x8C000000) y llama a otras partes de sí mismo
  en RAM que no están en la ROM;
- sus `bsr` apuntan a código justo antes de 0x9E1C, que quedó tapado cuando se
  escribió el contenido real (fuente y logo) encima del buffer;
- su literal pool es basura y nunca se ejecuta;
- los 22 KB siguientes no los usa nadie y no tienen formato reconocible;
- es igual en bios0/bios1; el núcleo del loader también está en la BIOS Sega,
  mientras la cola con `BOOTROM WRITE OK` no.

No descartado: que sea una herramienta de servicio o actualización que otro juego
o un cart de fábrica ejecuta (no se probaron otros juegos ni modos de servicio).

## Consecuencias

- Reconstrucción: la zona sigue como `.incbin` opaco (`rom_block_x`,
  `rom_unknown_a6cc`), necesaria solo para la igualdad byte a byte.
- **Espacio para mods (M)**: si la hipótesis es correcta, 0x9E1C–0xFFFF (~24.5 KB)
  es espacio libre en el sector 0x08000–0x0FFFF, que la BIOS nunca borra. Para
  usarlo en una BIOS modificada conviene antes probarla con más juegos.
