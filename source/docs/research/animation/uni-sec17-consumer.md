# Consumidor estático de Sec17

El desensamblado `disasm/ax3201p01_full.txt` permite seguir una cadena
completa de dos niveles:

1. `0x8C0BC748` remapea el selector mediante una tabla de bytes, multiplica
   el índice físico por `0x98` y carga el puntero del descriptor en el campo
   `+0x38`, que corresponde a Sec17.
2. Su caller directo `0x8C0BD2D0` conserva el selector, llama al getter y,
   si el resultado no es nulo, calcula `base + (subíndice << 1)`.
3. Lee un `u16` en esa dirección y vuelve a calcular `base + offset`, dejando
   la dirección del registro interno como resultado.

Esto prueba el mecanismo `Character Descriptor +0x38 → Sec17 → tabla de
offsets → registro`, pero no el significado de los registros ni qué función
consume el puntero final. La prueba runtime anterior de Sec1/Sec3 no alcanza a
Sec17; el siguiente experimento debe observar el getter o la segunda lectura
con un player activo.

La inspección Ghidra del lector común `0x8C0BD116` cerró entretanto la forma
del consumidor: existen cuatro rutas (subíndices `0`, `1`, `2` y `3`), y cada
ruta devuelve un byte signed del registro seleccionado. La rutina
`0x8C06EAE4` lo usa durante la preparación de parámetros/efectos de combate.
Esto confirma el tipo de acceso, pero no asigna todavía nombres de gameplay.
La evidencia detallada está en
[uni-sec17-ghidra-2026-09-23.md](uni-sec17-ghidra-2026-09-23.md).
