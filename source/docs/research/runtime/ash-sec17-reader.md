# Lector runtime de Sec17 de Ash

Con `kofxi_2.state`, la copia viva de Sec17 de Ash comenzó en
`0x8CDBDFA0`. La entrada observada coincidió byte a byte:
`08 00 1e 05 2c 05`.

Durante un normal `BTN_NORTH`, el watchpoint sobre los primeros cuatro bytes
produjo 8 lecturas. Todos los stops ocurrieron en `0x8C0BD2E6`, que corresponde
a `mov.w @r0,r0` dentro del caller estático `0x8C0BD2D0`.

Repitiendo la prueba sobre el rango que contiene el offset `+8`, hubo otros 8
hits en `0x8C0BD166`, con `r0 = 0x8CDBDFA8`. La primera sonda había armado el
watchpoint en `+0`; la segunda cubrió `+6..+9`, y el registro SH-4 identifica
la lectura real en `+8`. En conjunto, los dos PCs muestran los dos niveles de
la misma cadena: el primer lector obtiene el offset `8` desde Sec17 y el
consumidor posterior lee el registro resultante en `base+8`. El segundo PC
pertenece a la función que comienza en `0x8C0BD116`.

Una tercera sonda sobre el rango que empieza en `+12` no produjo hits; esos
bytes son `FF` en la copia de Ash observada.

Esto confirma en vivo la primera lectura de la cadena
`Character Descriptor +0x38 → Sec17`, y valida el caller identificado por
desensamblado. También demuestra en vivo el doble nivel de offsets de Sec17.
Todavía no determina qué estado produce la llamada ni qué significan las
palabras/records devueltos por Sec17.
