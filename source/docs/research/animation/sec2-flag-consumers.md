# Sec2: consumidores del bit 0x4000 y procedencia de objetos

Fecha: 2026-09-21. Continúa [el contraste de acciones](sec2-action-domain.md).

## Reproducción

```sh
python3 scripts/trace_sec2_flag_consumers.py decrypted/ax3201p01.fmem1.dec --json /tmp/sec2-flags.json
python3 scripts/sh4_disasm.py 8c0e8244 140
python3 scripts/sh4_disasm.py 8c0e8a72 98
python3 -m unittest discover -s scripts -p 'test_*sec2*.py' -q
```

Imagen SHA256: `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
El JSON conserva ventanas de bytes, llamadas BSR y llamadas por literal
adyacente. El barrido de cargas word 0x4000 a menos de 40 bytes de una carga
word 0x238 encuentra tres candidatos: el escritor E63B2 y dos lectores.
Se inspeccionaron las instrucciones de estos dos lectores; la proximidad sola
no demuestra que compartan objeto. No se cubren constantes construidas por
aritmética, cargas long ni llamadas separadas de su carga por otras instrucciones.

## Lector 1: habilita los campos vecinos del mismo wrapper

En la función 0x8C0E806C, el argumento r5 se guarda en SP+20 (E8074).
Ese mismo slot se usa tanto para el store Sec2→+0x24C (E8168) como para
las escrituras +0x248 y +0x24A (E8296/E82B4).

Al llegar a E8244, el byte del registro seleccionado se divide en un selector
bajo de siete bits y una bandera alta. Si la bandera alta es cero, sale. Si
no, E8268–E826C comprueba el bit 0x4000 de dword(obj+0x238). Sólo si está
activo continúa con:

```c
flags238 |= 0x2000;
word(obj + 0x248) = wrapper(context, word(obj + 0xEA), selector7, 0);
word(obj + 0x24A) = wrapper(context, word(obj + 0xEA), selector7, 1);
```

Pools: E82C0=4000, E82C2=0238, E82C4=2000, E82C6=0248,
E82C8=00EA, E82CA=024A, E82CC=8C081424. Este pseudocódigo es local:
la ruta de entrada tiene condiciones adicionales (incluido el test de 0x2000
antes de este bloque). No demuestra que el selector sea el mismo en llamadas
de distintas actualizaciones, ni atribuye unidades físicas a los words.

Esto conecta la condición de coincidencia de acción con la habilitación de
otros dos resultados de D114. No es un bit sin consumidores conocidos.

## Lector 2: cambia control y conserva un contador candidato

La función 0x8C0E8962 recibe el objeto en r6 y lo guarda en SP+16 (E896A).
En el bloque E8A72, si el resultado local en SP+12 es 1, devuelve 0.
En la ruta restante, E8A82–E8A96 exige ambos bits 0x80 y 0x4000 de +0x238.
Si se cumplen:

```c
dword(obj + 0x210) = 0;
dword(obj + 0x220) = 1;
word(obj + 0x22A) = word(obj + 0x228);
word(obj + 0x228) = 0;
return 2;
```

Pools E8AC8=0238, E8ACA=0210, E8ACC=0220, E8ACE=4000,
E8AD0=0228 y E8AD2=022A. La palabra +0x228 se incrementa en E81DC–E81E4,
por lo que es compatible con un contador conservado al cambiar de fase. No
se ha demostrado su frecuencia de actualización, unidades o nombre de juego.
El `return 2` no se interpreta aún como un resultado de combate.

## Procedencia del objeto: avance y límite

| Función | Origen comprobado localmente |
|---|---|
| E6290, comparación +0x24C | argumento r4 → SP+4 |
| E806C, escritura +0x24C y vecinos | argumento r5 → SP+20 |
| E82D0, caller de E806C | argumento r5 → SP+72 → r5 en E8478/E84C4 |
| E8962, segundo lector | argumento r6 → SP+16 |
| E3A8, cambio de acción | retorno de A377A → lectura de puntero +16 → SP+48 |

E6290 recibe r4 desde SP+32 en el caller E27B0. E3A8 obtiene el argumento
de A377A desde dword(argumento_original+0xDC). **No está cerrado todavía el
alias entre ese puntero y los argumentos de las otras funciones.**

Se resolvió además una ruta que el escáner de llamadas adyacentes no veía:
la tabla en 0x8C131D38 contiene E806C en índice 9 (131D5C) y E82D0 en
índice 10 (131D60). E46AA–E46B2 y E7224–E722C leen un puntero indexado
de esa tabla y ejecutan `jsr @r3`. En la primera ruta el argumento objeto r5
se conserva desde el r5 de entrada a E4660; en la segunda procede de SP+32.
La existencia de entradas y dispatch no prueba qué índice se elige en runtime.

## Próximo paso

Seguir el selector de la tabla 131D38 y el argumento objeto de E4660 / del
caller de E722C, hasta enlazarlos con E27B0 y con el objeto de acción E3A8.
Luego observar conjuntamente +0xEC/+0x24C, flags +0x238 y words +0x228/+0x22A.
La evidencia actual permite hablar de comparación de acción y habilitación
condicional de procesamiento; todavía no permite nombrar cancel o hitstun.

Validación: 12 tests offline Sec2 pasan, incluidos controles nuevos de BSR
con desplazamiento negativo, sesgo PC+4 y rechazo de BRA / bytes truncados.
