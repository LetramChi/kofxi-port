# Sec2: llamada indirecta y vínculo candidato desde Sec3

## Reproducción

```sh
python3 scripts/trace_sec2_indirect.py decrypted/ax3201p01.fmem1.dec fs_extracted --json /tmp/sec2-indirect.json
python3 -m unittest discover -s scripts -p 'test_trace_sec2_indirect.py' -v
```

Imagen SHA256: `6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657`.
Segmento examinado: 0x8C010000, tamaño 0x122820. El script decodifica pares
adyacentes SH-4 `mov.l @(disp,pc),Rn; jsr @Rn` directamente desde bytes.
El barrido lineal produce candidatos, no demuestra alcanzabilidad ni recupera
llamadas cuyo destino se carga mucho antes, mediante tablas o por cálculo.

## Cadena inspeccionada en el desensamblado

`0x8C07D114` guarda el argumento de salida r6 en stack+16. En la rama para
salida.byte[33] igual a 1 o 3 (`0x8C07D3E4`), llama a `0x8C0BD30E` en D42C:
r4 = slot, r5 = 1, r6 = salida.word[+2]. BD30E selecciona Sec3 subtabla 4
y devuelve su base + 6 × u8(r6). Si el puntero devuelto es nulo, escribe cero
en salida.word[+0]. Si no es nulo:

1. D436 lee el primer word del registro de Sec3.
2. D442 extrae su byte alto.
3. D444 carga el literal u16 0x00FF desde D488 y D446 lo suma al byte alto.
4. D448 fija r5=1 (bloque Sec2); D450 llama a BC848 mediante literal D490.
5. BC848 trunca r6 a byte: índice = (byte_alto + 255) & 255.
6. Devuelve el word con signo en Sec2 + 104 + 6 × índice + 2.
7. D454 almacena sus 16 bits en salida.word[+0].

No es una escritura demostrada en velocidad o posición: aún falta identificar
la estructura de salida y sus consumidores. El literal BC848 aparece una vez
en el segmento; BC890 no aparece como literal absoluto de cuatro bytes. Esto
no demuestra que BC890 sea código muerto.

## Cruce sobre el corpus

Se segmentó de manera candidata la subtabla 4 de Sec3 en registros de seis
bytes, para los 40 UNI con Sec2 de 256 bytes. Resultado: 640 registros, 16 por
archivo. 101 tienen byte alto entre 1 y 16 y seleccionan dentro del bloque 1.
Los 539 restantes tienen byte alto cero: el índice calculado sería 255, fuera
del bloque. No se desreferencian en el análisis offline ni se descartan del
informe; se conservan como evidencia de que falta filtrar por alcanzabilidad.

Distribución del byte alto: 0→539, 1→40, 2→40, 3→10, 4→2, 6→1, 7→2,
8→1, 9→1, 10→1, 11→1, 12→1, 13→1. No aparecen valores altos distintos de
cero fuera del rango 1..16. Esto apoya una referencia de base uno cuando el
registro se usa, sin demostrar el significado del word seleccionado.

## Próximo paso

Seguir los callers de 0x8C07D114 e identificar el destino de su tercer argumento.
Cruzar el campo tipo en salida+33 y el selector salida+2 con los registros
realmente elegidos. Esa condición es necesaria antes de interpretar los ceros
como ausencia o atribuir física al word de Sec2. La mejora del webapp debe
presentar estas rutas como candidatas hasta resolver esa condición.

## Continuación: filtro Sec1 y callers de D114

Se amplió el experimento para aplicar la rama que faltaba. D114 llama a BCE94
con subíndice 4, lee un conteo u16 y avanza 22 bytes por registro de Sec1.
El primer word del registro es el selector; los dos bits bajos del tercer word
se copian a salida+33 (D1C2–D1D0). Sólo tipo 1 o 3 llega a D418. En esa rama,
el selector se copia a salida+2 y BD30E usa su byte bajo como índice de Sec3.

Resultado del nuevo cruce Sec1→Sec3→Sec2: **173 rutas en 40 archivos**, todas
dentro del bloque 1 de Sec2, **0 referencias ausentes y 0 fuera de bloque**.
Representan 92 pares distintos (archivo, registro Sec3). Los 539 registros
con byte alto cero del barrido anterior no son seleccionados por este filtro
en el corpus examinado. Esto resuelve el problema estructural de esa ruta;
no prueba qué registros se ejecutan durante una pelea ni otros consumidores.

| Call site a D114 | Forma | Puntero de salida (SP del caller en la llamada) |
|---|---|---|
| 0x8C07CE94 | bsr directo | SP |
| 0x8C080EC6 | literal 0x8C080F30 | SP+40 |
| 0x8C08143E | literal 0x8C081468 | SP |
| 0x8C0BB0B6 | literal 0x8C0BB170 | SP+32 |
| 0x8C0BB1C0 | literal 0x8C0BB244 | SP+32 |

La estructura es temporal en pila en esos cinco sitios. El wrapper 0x8C081424
expone campos concretos: según su cuarto argumento, 0 devuelve word de salida+8,
1 devuelve word de salida+10 y 2 devuelve word de salida+0, todos mediante
mov.w con extensión de signo. Así, la rama 2 puede propagar el valor de Sec2
resuelto por D114, aunque el significado final aún depende de sus callers.

El documento `uni-animations.md` §3.8 ya registra capturas de CE94/CE98
invariantes entre personajes/ataques. Esa evidencia impide identificar esta
estructura automáticamente como propiedades de golpe. El siguiente punto
acotado de investigación es el selector 2 de 0x8C081424 y su destino.

El JSON conserva cada ruta filtrada, su tipo, selector y referencia. Los tests
incluyen un tipo 0 que se excluye y un tipo 3 que selecciona un registro inválido:
el analizador conserva ese fallo, no fuerza que todas las rutas sean válidas.

## Continuación: destinos del wrapper 0x8C081424

El barrido de literales del segmento descubre dos pools y tres llamadas:

| Call site | Pool | r7 (selector) | Destino del word retornado |
|---|---|---:|---|
| 0x8C0E8164 | 0x8C0E81D4 | 2 | objeto + 0x24C (store E8168) |
| 0x8C0E8292 | 0x8C0E82CC | 0 | objeto + 0x248 (store E8296) |
| 0x8C0E82B0 | 0x8C0E82CC | 1 | objeto + 0x24A (store E82B4) |

El objeto procede de stack+20 del caller. El slot pasado en r5 se lee como
word en objeto+0xEA; r6 se obtiene del byte en stack+11. Los desplazamientos
destino se verificaron en los literales E81B8=0x24C, E82C6=0x248 y
E82CA=0x24A. El escáner reproducible incluye ahora el wrapper como target.

Esto conecta el valor de Sec2, cuando D114 toma la rama correspondiente, con
un campo persistente respecto a su salida temporal de pila. No establece la
vida total del objeto ni su significado físico. No trasladar nombres de offsets
PS2 al objeto Atomiswave sólo por coincidencia numérica.

Próximo paso: identificar la función que contiene E8164 y el origen del objeto;
seguir las lecturas de +0x24C (y los vecinos +0x248/+0x24A) y comprobar si se
usan como recurso, contador, coordenada u otra propiedad.

## Continuación: comparación y limpieza de +0x24C

Se añadió al script un barrido de `mov.w @(disp,pc),Rn` cuyo literal es 0x24C.
Produce 18 candidatos en este segmento. Cinco en 0x8C069xxx acceden a la pila,
no al campo buscado; la coincidencia numérica de un offset no identifica objetos.
Los accesos de 0x8C08xxxx incluyen stores de 32 bits y requieren comprobar el
tipo del objeto. El barrido no cubre direcciones construidas aritméticamente.

El bloque 0x8C0E6388–0x8C0E6412 proporciona lecturas claras del word de un
objeto en stack+4, además de una limpieza del mismo campo. Literales leídos
directamente de la imagen: E6418=0xEC, E641A=0x24C, E641C=0x1000,
E641E=0x23C, E6420=0x238, E6422=0x4000, E6424=0x224, E6426=0x25F.

Comportamiento local, condicionado a alcanzar este bloque desde las ramas
anteriores (no es pseudocódigo de toda la función):

```c
if (word(obj + 0xEC) == word(obj + 0x24C) || word(obj + 0x24C) == 0) {
    if (!(dword(obj + 0x23C) & 0x1000)) {
        dword(obj + 0x238) |= 0x4000;
        word(obj + 0x224) = word(obj + 0xEC);
        word(obj + 0x24C) = 0;
        dword(obj + 0x23C) &= 0xFFFDFFFF;
    }
} else if (word(obj + 0xEC) != 0) {
    if (byte(obj + 0x25F) > 10)
        dword(obj + 0x208) = 0;
    byte(obj + 0x25F)++; // almacenamiento de 8 bits
}
dword(obj + 0x23C) |= 0x1000;
```

Lecturas en E6392/E639C, comparación en E6394, limpieza en E63CC. El word
proveniente de Sec2 participa potencialmente en una condición de coincidencia
con +0xEC y usa cero como caso especial en este consumidor. Eso favorece una
hipótesis de selector/valor esperado para transición frente a una integración
aritmética de movimiento en este bloque; no confirma el nombre del campo ni
descarta otros usos. Tampoco prueba por sí solo que ambos callers reciban la
misma clase de objeto en todas las ejecuciones.

Siguiente paso acotado: identificar quién escribe +0xEC y quién consume el bit
0x4000 de +0x238 / el word +0x224. Mantener nombres neutrales hasta conectar
esos campos con una operación de juego observada. El test del nuevo escáner
verifica que mov.w PC-relative no alinea como mov.l y rechaza pools truncados.

## Continuación: conexión con actionID

`docs/architecture/runtime/runtime-globals.md` §6 identifica +0xEC como
actionID en la cadena Atomiswave. `uni-animations.md` §3.9 documenta que el timer
de estado cambia con ese actionID. Es evidencia previa del repo, no una captura
nueva ni una transferencia automática de offsets PS2.

La rutina que empieza en 0x8C06E3A8 aporta evidencia estática compatible:

- E400–E406 lee word +0xF0 del objeto y lo conserva en stack+42.
- E524–E52E copia el word +0xEC a +0xEE del objeto en stack+48.
- E530–E538 escribe el valor de stack+42 en +0xEC.
- E53A–E540 escribe en +0xF0 el literal 0xFFFF (pool E5AC).

Los desplazamientos se comprobaron en pools: E41E=0xF0, E592=0xEC,
E594=0xEE, E596=0xF0. Esto sostiene los nombres de trabajo acción actual,
acción anterior y acción solicitada para EC/EE/F0 de esta estructura; falta
seguir el origen de los punteros para cerrar identidad entre todas las rutas.

También se siguió +0x224 dentro del consumidor ya visto: E633E lee ese word,
E6344 lee +0xEC y E6346 los compara. Cuando difieren, E6350–E6354 aplica
una máscara a flags +0x23C. Más adelante E63C4 actualiza +0x224 con +0xEC.
Por tanto +0x224 funciona aquí como valor conservado para detectar cambios,
no como una constante independiente extraída del UNI.

El barrido reproducible ahora exporta 235 candidatos de cargas del literal
0xEC y 27 de 0x224, además de los 18 de 0x24C. Incluye coincidencias de pila,
VBR y otros objetos: no equivale a 235 accesos a actionID. El filtro manual
que motivó esta lectura sólo prioriza accesos, no prueba flujo de datos.

Conclusión provisional: la ruta Sec2→+0x24C parece aportar una condición de
coincidencia con una acción, con cero como caso especial. Todavía no llamarla
cancel, hitstun o destino de transición: ninguna de esas semánticas se ha
demostrado. Próxima prueba: cruzar los valores referenciados de Sec2 con el
dominio de IDs de acción del mismo personaje y confirmar el origen común de
los objetos en E3A8/E6388/E8164. Coincidencia numérica sólo sería apoyo, no prueba.
