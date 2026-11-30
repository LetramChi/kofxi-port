# Auditoría estructural de Sec20

Sec20 se reporta como una secuencia acotada de palabras `u16` desde el offset interno `0x10`. Los valores se conservan como bytes; la vista signed solo describe su rango y no asigna semántica.

## 0004_0000.UNI

Tamaño: 128 bytes; palabras desde `0x10`: 56; `0xFFFF` de relleno: 2; palabras no vacías: 54; rango signed observado: -65..52.

Prefijo: `10004600ffffffffffffffffffffffff`

## Corpus

Analizados: 30 de 43 archivos.

Las variantes de tamaño y los prefijos distintos quedan registrados para buscar
lectores runtime; todavía no se asigna a Sec20 una función de gameplay. El
control runtime de Ash encontró la copia completa, no una concatenación
inferida desde Sec19: el bloque de 128 bytes en `0x8CDC2340` coincide byte a
byte con el archivo. La prueba de lectura sigue siendo negativa para dos
entradas reales (`+0x10` y `+0x2C`) en idle/BTN_NORTH y salto; esto conserva la
posibilidad de DMA, copia derivada u otra escena.

La revisión estática de los getters indirectos y sus límites está en [el
informe Ghidra de Sec20](uni-sec20-ghidra-2026-09-23.md).
