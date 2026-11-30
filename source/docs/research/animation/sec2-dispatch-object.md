# Sec2: selector de byte y objeto común en los consumidores

Fecha: 2026-09-21. Continúa [los lectores del flag](sec2-flag-consumers.md).

## Reproducción

```sh
python3 scripts/trace_sec2_flag_consumers.py decrypted/ax3201p01.fmem1.dec --json /tmp/sec2-flags.json
python3 scripts/sh4_disasm.py 8c0e27ac 220
python3 scripts/sh4_disasm.py 8c0e4df4 164
python3 scripts/sh4_disasm.py 8c0e46c4 76
python3 -m unittest discover -s scripts -p 'test_*sec2*.py' -q
```

El JSON ampliado conserva el hash de imagen, bytes de las ventanas inspeccionadas,
las tablas leídas mediante sus pools y las 256 rutas de byte. Los tests comprueban
fronteras inclusivas, partición completa y rechazo de tablas fuera del layout
observado. Pasan 15 tests Sec2. No hay capturas runtime nuevas.

## Objeto común: cerrado en una cadena concreta

La función **0x8C0E24E4** guarda su argumento r4 en SP+32 (E24E8). Ese slot
no recibe otra escritura directa en el cuerpo inspeccionado. En la ruta que
alcanza E27AC, lo propaga así:

| Llamada | Argumento objeto | Destino y continuación |
|---|---|---|
| E27B0 → E6290 | r4 = SP+32 | comparación EC/24C y escritura bit 4000 |
| E2800 → E4660 | r5 = SP+32 | primera tabla → E806C o E82D0 |
| E280E → E46C4 | r5 = SP+32 | segunda tabla → E8962 para categorías 9/10 |

E4660 conserva r5 en SP+8 y lo pasa como r5 en E46B2 a la primera tabla.
E806C guarda ese r5 en SP+20; E82D0 lo guarda en SP+72 y lo vuelve a pasar
como r5 a E806C en E8478/E84C4. Por tanto las escrituras +24C/+248/+24A
corresponden al mismo puntero que la comparación de E6290 en esta cadena.

E46C4 conserva su r5 en SP+12 y lo pasa como **r6** en E46F4 a la segunda
tabla. E8962 guarda r6 en SP+16: también queda enlazado el segundo lector del
bit 4000. No se deduce que el contenido de todos los campos sea invariante
entre llamadas, ni que el flag lo haya producido necesariamente la comparación
de esa misma actualización.

El retorno 2 de la segunda llamada tiene ahora un consumidor conocido:
E2834–E283A lo compara con 2 y marca SP+16; E2858–E285C usa esa marca
para volver al bucle. Si obj+208 es no nulo, E2822–E282A avanza ese puntero
un byte. Esto describe control del procesamiento del flujo de bytes, sin dar
al retorno un nombre de combate. Hay otras condiciones de salida en la rutina.

## Selector resuelto: rangos inclusivos del byte

E27E8–E27F4 copia `byte[*dword(obj+0x208)]` a obj+0x21C. Si +0x208 es
nulo, escribe 0xFF. E2800 y E280E reciben ese byte en r4.

E4DF4 trunca a byte sin signo y encuentra el primer límite superior que lo
contiene. Tabla de 20 límites s32 en **0x8C113468**, obtenida del pool E4E20:

```
9, 15, 35, 47, 62, 73, 79, 121, 127, 175,
191, 193, 200, 208, 215, 229, 237, 242, 253, 255
```

E4E4A calcula el índice relativo restando el límite anterior más uno (o deja
el byte intacto en categoría 0). E4660 y E46C4 consultan respectivamente las
tablas **0x8C131D38** y **0x8C131D88**, ambas de 20 punteros.

| Byte | Categoría | Índice relativo | Primera tabla | Segunda tabla |
|---|---:|---:|---|---|
| 128..175 | 9 | 0..47 | E806C | E8962 |
| 176..191 | 10 | 0..15 | E82D0 | E8962 |

Esto explica por qué las dos funciones anteriores comparten el lector del
flag. No se confunden tres valores: el byte del flujo, su índice relativo y el
word leído de Sec2. La coincidencia del byte 176 con el actionID candidato
176 observado en Sec2 no es una relación demostrada.

E71B0 ofrece otra ruta: conserva su argumento objeto en SP+32, llama E6FD0
para obtener categoría y despacha con el mismo puntero como r5 en E722C.
No se ha reconstruido aquí toda la máquina de estados de E6FD0.

## Ruta auxiliar de registros de 8 bytes

La rutina **0x8C0E82D0** añade una ruta estática relevante para Sec18 y el
cursor que aparece en `object+0x208`. Obtiene una tabla mediante
**0x8C0BCD48**, cuyo base/descriptor se resuelve en **0x8C0BCBC8**, usando
campos del objeto en `+0xDC`, `+0xEA`, `+0xF7` y el selector de tabla `2`.
La lectura no consume palabras sueltas: el registro seleccionado tiene stride
de **8 bytes**.

Para elegir el registro, la rutina suma los bytes bajos de hasta cuatro words
hasta alcanzar el límite runtime. Luego usa el byte alto del word encontrado
para despachar cinco familias: `<2` llama a `0x8C0E7690` con `high*5+10`,
`2..7` y `8..9` llaman a `0x8C0E79FC` con `high-2` o `high+1`, `10..19`
llama a `0x8C0E7D7E` con `high-9`, y `>=20` llega a `0x8C0E806C` con
`high-20`.

La cadena común pasa por **0x8C0E24E4** y **0x8C0E27AC**; esta última itera
hasta 11 entradas y trata el retorno `2` como una condición para continuar el
procesamiento. Esto confirma el consumidor estático de la tabla runtime, pero
todavía no asigna cada registro a una de las seis subtablas, a una acción o a
un cue concreto de Sec18. Falta una lectura positiva en runtime para cerrar
esa asociación. El detalle reproducible queda también en
`ghidra_evidence.sec18_runtime_consumer` de los sidecars.

La tabla primaria no vive en `0x8C0E46C0`: esa dirección pertenece al código
de `0x8C0E4660`. El puntero que usa su indirect call es la tabla de 20
entradas en **0x8C131D38**. Su índice es la categoría inclusiva calculada por
`0x8C0E4DF4`; las entradas 0–19 son las familias que procesa el primer
dispatcher y la entrada 10 apunta a **0x8C0E82D0**. El segundo dispatcher usa
la tabla paralela **0x8C131D88** desde `0x8C0E46C4`. Esta distinción deja
identificadas las tablas reales y evita confundirlas con sus funciones
consumidoras.

El getter tiene además una fórmula de direccionamiento reproducible. Los
literales `0x8C0BCC28` y `0x8C0BCC2C` apuntan respectivamente a una tabla de
selectores y a una tabla de punteros de filas; el stride de fila es `0x98` y
el sentinel de offset es `0xFFFF`. Para un descriptor y un `charID`, la ruta
selecciona la fila, usa el offset de ese personaje con fallback a la primera
palabra si encuentra el sentinel, y finalmente suma el offset de la palabra
`table_selector=2`. Los contenidos de esas filas son runtime data, así que la
fórmula cierra el direccionamiento, pero aún no prueba qué subtabla del UNI
corresponde a cada fila.

## Origen exterior y límite con el escritor de acción

El caller adyacente encontrado para E24E4 está en **0x8C074588**. En la función
744E0, el objeto que llega ahí procede de A3866 (llamada 0x8C074502, guardado en
SP+24). El argumento de A3866 es el word inicial del bloque apuntado por
`dword(argumento_744E0+16)`.

A3866 llama A37E2 y devuelve `dword(resultado+16)` si resultado no es nulo.
A37E2 calcula un acceso a una tabla global:

```
registro_a = dword(0x8C27CBF8 + 0x1F8 * indice);
objeto_consumidores = dword(registro_a + 16);
```

En cambio, E3A8 (escritor de EC/EE/F0) usa A377A, cuyo argumento es
`dword(argumento_E3A8+0xDC)`. A377A calcula:

```
grupo = (descriptor & 0x0C) >> 2;
slot  = (descriptor & 0x30) >> 4;
registro_b = dword(0x8C27CC0C + 0x1F8 * grupo + 4 * slot);
objeto_accion = dword(registro_b + 16);
```

Los pools A37B0/A37F8 contienen 0x1F8, A37B4 contiene 8C27CC0C y
A37FC contiene 8C27CBF8. La diferencia de bases es 0x14. **Acceder al mismo
registro global con distinta selección no demuestra igualdad de objetos.**
Puede haber relación entre esos slots, pero falta seguir sus escritores o
contrastar punteros en runtime. No se cierra el alias con E3A8 por semejanza
de offsets EC/F0 ni por pertenecer al mismo subsistema.

## Próxima prueba acotada

Seguir quién llena el puntero en fila+0 y los punteros fila+0x14+4*slot del
registro global, y cómo asigna el descriptor +0xDC a sus objetos. Esto permite
resolver si el objeto procesado por E24E4 es el mismo que modifica E3A8 para
un descriptor dado. Alternativamente, una captura simultánea de ambos getters
puede resolver el caso observado, conservando el límite de generalización.
