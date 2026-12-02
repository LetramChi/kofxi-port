# F4: heap 0x8C079CD8

C recuperado `uni_8c079cd8`, sin integrar aún a creación de tareas.
Pasan 24582 controles: todos los tamaños0..4096 y seis layouts de uno/dos
bloques, incluidos ocupado, exacto, división y agotamiento. Compara r0,
accesos externos ordenados y todos los bytes del heap fixture. Evidencia:
`f4-heap-allocation-2026-10-10.json`.

## Contrato SH-4

Suma3 al tamaño con wrap32; si ese resultado es negativo, suma3 otra vez.
Aplica dos shifts aritméticos para obtener words. Words0 retorna0 antes
de leer el heap. Necesita words*4+8 bytes y lee root de 0x8C213C50.

Compara needed y tamaño del bloque como signed. Exacto: marca tamaño
como -needed y retorna bloque+8. Si no es exacto, compara needed+8 con
capacidad como unsigned para exigir espacio de cabecera en el remanente.
Divide en bloque+needed, copia next (con relectura cuando next no es cero),
escribe capacidad restante y marca bloque original ocupado. Retorna +8.
Si no cabe, comprueba next; cero retorna0, distinto de cero se relee y
continúa. No se agregan límites a recorridos ni guards de lista corrupta.

La implementación conserva relecturas de next usadas por un contador
diagnóstico privado aunque no cambien el resultado: son accesos externos
observables. El Ghidra export omite esas relecturas; se contrastó el ASM.

## Límites

La matriz no demuestra tamaños signed negativos/overflow, listas
arbitrarias/cíclicas, free/coalescing ni ABI/ciclos/IRQ. Creación de tareas
sigue llamando el heap nativo; debe probarse el incremento al conectarlo.
Esto reduce la dependencia por recuperar, pero no acredita vida de objetos
ni cierre de F4.
