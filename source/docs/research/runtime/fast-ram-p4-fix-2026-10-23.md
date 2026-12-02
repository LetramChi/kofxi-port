# Corrección de clasificación P4 en lecturas rápidas

Al revisar los costos de memoria del perfil inmediato se detectó una diferencia
entre las rutas rápida y virtual. El parche 0022 clasificaba RAM usando solo
`(addr & 0x1c000000) == 0x0c000000`. Incluía así direcciones P4 que `DcMemory`
despacha por su mapa P4 antes de considerar RAM.

## Reproducción y corrección

Con un dispositivo mapeado en `0xec000000..0xec001000`, una lectura en
`0xec000080` devolvía `0x78` por `read8`, pero `0xbe` por `read8_fast`, tomado
de RAM. Se retuvo el verificador anterior: falla con código 1 y ese diagnóstico.

El parche 0049 añade la exclusión de P4 a `Memory::is_main_ram`; todas las
lecturas rápidas usan ese predicado. Las demás regiones conservan sus accesos
virtuales. Se aplica a la copia de build sin modificar el submódulo fijado.

`kofxi_verify_fast_ram_regions` pasa 96 casos: cuatro anchos (8/16/32/64 bits),
16 aliases de RAM y 8 regiones P4. Comprueba igualdad de valores con la ruta
virtual y 80 lecturas del dispositivo, incluidas las dos de 32 bits por cada
lectura de 64 bits. El verificador anterior falla y el nuevo pasa, con hashes
conservados en [la evidencia](fast-ram-p4-regression-2026-10-23.json).

Esto corrige coherencia del acceso emitido con el mapa del runtime. No demuestra
implementación completa de P4/MMU del SH-4 ni fidelidad universal de CPU. No es
una optimización de rendimiento y no se incrementan contadores de decompilación.

## Regresión integrada

El recomp corregido compila y completa el replay de 3651 frames con presentación
inmediata, sin limitador y con huellas gráficas activas. Conserva los 23 campos
por frame frente al control anterior, los 19 archivos binarios (16 RAM/CPU,
WAV, flash final e inicial AMD) y las huellas de los 3360 renders. Incluye
RAM/CPU al frame 3650. Tarda 88,68 s; no es un control sin instrumentación y no
se usa para atribuir un cambio de rendimiento. Hashes y resultado están en el
JSON enlazado. Esta igualdad no demuestra que la partida ejercite la dirección
P4 defectuosa: esa cobertura la aporta el verificador dirigido.

## Rutinas calientes revisadas

La unidad emitida de `8c03c6e4` contiene guardado/restauración de contexto,
registros banco/FPU, operaciones de caché y store queues. No se puede sustituir
por un memcpy: las escrituras tienen orden y PC observables, y hay semántica de
interrupción y retorno no local que conservar. El símbolo emitido no establece
por sí solo un nuevo límite Ghidra.

`8c022ee8` recorre 16 entradas de 8 bytes desde `8c13d48c`, llama al callback
no nulo con el segundo word como argumento y acumula retornos con OR. Usa stack
guest, llamada indirecta y polling en el backedge. Recuperarlo requiere contratos
de callbacks y de estado completo; convertir el bucle a una llamada host sin
esas observaciones no constituye una decompilación aceptada.
